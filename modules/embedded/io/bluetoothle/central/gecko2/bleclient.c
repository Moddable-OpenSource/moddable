/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK Runtime.
 *
 *   The Moddable SDK Runtime is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU Lesser General Public License as published by
 *   the Free Software Foundation, either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   The Moddable SDK Runtime is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public License
 *   along with the Moddable SDK Runtime.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
	Silicon Labs sl_bt central. One scanner, one GATT client.
	The stack is pumped by sl_bt_step on the run loop. Do not link this
	file with the peripheral: each image supplies one sl_bt_on_event.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "sl_bluetooth.h"

#include <stdio.h>
#include <string.h>

#define kAdvDirected 0x4
#define kRssiUnavailable 127
#define kMtuMin 23
#define kMtuMax 247
#define kOpNone 0
#define kOpServices 1
#define kOpCharacteristics 2
#define kOpDescriptors 3
#define kOpRead 4
#define kOpWrite 5
#define kPropWriteNoRsp (1 << 2)

extern uint16_t xs_ble_server_get_conn_handle(xsMachine *the, xsSlot *slot) __attribute__((weak));

typedef struct {
	uint8_t len;
	uint8_t bytes[16];
} UUIDRecord;

typedef struct AdvertisingPacketRecord {
	struct AdvertisingPacketRecord *next;
	bd_addr address;
	uint8_t addressType;
	int8_t rssi;
	uint16_t byteLength;
	uint8_t payload[];
} AdvertisingPacketRecord;

typedef struct {
	xsMachine *the;
	xsSlot obj;
	xsSlot *onReadable;
	xsSlot *onError;
	xsSlot *advertisementConstructor;
	AdvertisingPacketRecord *packets;
	UUIDRecord *filters;
	int filterCount;
	uint8_t active;
	uint8_t pending;
	uint8_t closed;
	uint8_t inCallback;
	uint8_t inflight;
	int error;
} BLEScannerRecord, *BLEScanner;

typedef struct ValueRecord {
	struct ValueRecord *next;
	uint16_t handle;
	uint16_t byteLength;
	uint8_t payload[];
} ValueRecord;

typedef struct {
	uint32_t handle;
	uint8_t uuidLen;
	uint8_t uuid[16];
} ServiceChunk;

typedef struct {
	uint32_t service;
	uint16_t handle;
	uint16_t cccd;
	uint8_t properties;
	uint8_t uuidLen;
	uint8_t uuid[16];
} CharacteristicChunk;

typedef struct {
	uint16_t handle;
	uint8_t uuidLen;
	uint8_t uuid[16];
} DescriptorChunk;

typedef struct {
	xsMachine *the;
	xsSlot obj;
	xsSlot *onReadable;
	xsSlot *onError;
	xsSlot *onSecured;
	xsSlot *onPasskey;
	xsSlot *request;
	xsSlot *responsePrototype;
	bd_addr address;
	uint8_t addressType;
	uint8_t conn;
	uint8_t connected;
	uint8_t connecting;
	uint8_t pendingConnect;
	uint8_t awaitMtu;
	uint8_t secure;
	uint8_t authenticate;
	uint8_t bond;
	uint8_t display;
	uint8_t keyboard;
	uint8_t immediate;
	uint8_t attached;
	uint8_t securityApplied;
	uint8_t secured;
	uint8_t bonding;		// bonding handle of the peer when the connection opened
	uint8_t isClose;
	uint8_t op;
	uint8_t stopDescriptors;
	uint16_t mtu;
	ServiceChunk *services;
	int serviceCount;
	CharacteristicChunk *characteristics;
	int characteristicCount;
	uint32_t requestService;
	DescriptorChunk *descriptors;
	int descriptorCount;
	UUIDRecord *uuidFilter;
	int uuidFilterCount;
	uint8_t *readBytes;
	uint16_t readLength;
	ValueRecord *values;
} GATTClientRecord, *GATTClient;

static BLEScanner gScanner = C_NULL;
static GATTClient gClient = C_NULL;
static uint8_t gBooted = 0;
static uint8_t gReadablePosted = 0;

static void startScan(BLEScanner scan, int fromEvent);
static void queueScanReadable(BLEScanner scan);
static void applySecurity(GATTClient gc);
static void openConnection(GATTClient gc, int fromEvent);
static void finish(GATTClient gc, int result, int fromEvent);
static void freeClient(GATTClient gc);

void xs_gattclient_destructor(void *data);
void xs_gattclientservice_destructor(void *data);
void xs_gattclientcharacteristic_destructor(void *data);
void xs_gattclientdescriptor_destructor(void *data);

static int hexNibble(int c)
{
	if ((c >= '0') && (c <= '9'))
		return c - '0';
	if ((c >= 'a') && (c <= 'f'))
		return c - 'a' + 10;
	if ((c >= 'A') && (c <= 'F'))
		return c - 'A' + 10;
	return -1;
}

/* 4 hex digits → 2 LE bytes. 8 → 4 LE. 32 → 16 LE. 32-bit UUIDs stay 4 bytes here. */
static int parseUUID(const char *text, UUIDRecord *uuid)
{
	char compact[33];
	int n = 0;
	int i;
	const char *p = text;

	if (('0' == p[0]) && (('x' == p[1]) || ('X' == p[1])))
		p += 2;
	for (; *p && (n < 32); p++) {
		if ('-' == *p)
			continue;
		if (hexNibble(*p) < 0)
			return -1;
		compact[n++] = *p;
	}
	if (*p || ((4 != n) && (8 != n) && (32 != n)))
		return -1;
	c_memset(uuid, 0, sizeof(*uuid));
	if (4 == n) {
		uuid->len = 2;
		uuid->bytes[1] = (uint8_t)((hexNibble(compact[0]) << 4) | hexNibble(compact[1]));
		uuid->bytes[0] = (uint8_t)((hexNibble(compact[2]) << 4) | hexNibble(compact[3]));
		return 0;
	}
	if (8 == n) {
		uuid->len = 4;
		for (i = 0; i < 4; i++)
			uuid->bytes[3 - i] = (uint8_t)((hexNibble(compact[i * 2]) << 4) | hexNibble(compact[i * 2 + 1]));
		return 0;
	}
	uuid->len = 16;
	for (i = 0; i < 16; i++)
		uuid->bytes[15 - i] = (uint8_t)((hexNibble(compact[i * 2]) << 4) | hexNibble(compact[i * 2 + 1]));
	return 0;
}

static void formatUUID(const uint8_t *bytes, uint8_t len, char *out)
{
	int i;

	if (len > 16)
		len = 16;
	for (i = 0; i < len; i++) {
		if ((16 == len) && ((4 == i) || (6 == i) || (8 == i) || (10 == i)))
			*out++ = '-';
		snprintf(out, 3, "%02x", bytes[len - 1 - i]);
		out += 2;
	}
	*out = 0;
}

static int sameUUID(const UUIDRecord *uuid, uint8_t len, const uint8_t *bytes)
{
	if (uuid->len != len)
		return 0;
	return 0 == c_memcmp(uuid->bytes, bytes, len);
}

static int getUUIDList(xsMachine *the, xsSlot *items, UUIDRecord **uuids, int *count)
{
	xsSlot tmp;
	int length;
	int i;

	xsTry {
		*uuids = C_NULL;
		if (!xsmcGet(tmp, *items, xsID_length))
			goto done;
		length = xsmcToInteger(tmp);
		*count = length;
		if (!length)
			goto done;
		*uuids = c_malloc(sizeof(UUIDRecord) * length);
		if (!*uuids)
			return -1;
		for (i = 0; i < length; i++) {
			xsmcGetIndex(tmp, *items, i);
			if (parseUUID(xsmcToString(tmp), &(*uuids)[i])) {
				c_free(*uuids);
				*uuids = C_NULL;
				goto done;
			}
		}
		done:
			;
	}
	xsCatch {
		if (*uuids)
			c_free(*uuids);
		*uuids = C_NULL;
	}
	return *uuids ? 0 : -1;
}

// ATT is 16-bit and 128-bit UUIDs: promote 32-bit UUID to 128
static int getATTUUIDList(xsMachine *the, xsSlot *items, UUIDRecord **uuids, int *count)
{
	static const uint8_t base[12] = {0xFB, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00};
	int i;

	if (getUUIDList(the, items, uuids, count))
		return -1;
	for (i = 0; i < *count; i++) {
		UUIDRecord *uuid = &(*uuids)[i];
		if (4 == uuid->len) {
			c_memmove(&uuid->bytes[12], uuid->bytes, 4);
			c_memmove(uuid->bytes, base, sizeof(base));
			uuid->len = 16;
		}
	}
	return 0;
}

static int uuidInList(uint8_t len, const uint8_t *bytes, const UUIDRecord *uuids, int count)
{
	int i;

	if (!count)
		return 1;
	for (i = 0; i < count; i++) {
		if (sameUUID(&uuids[i], len, bytes))
			return 1;
	}
	return 0;
}

static int advHasService(const uint8_t *data, int length, const UUIDRecord *filters, int filterCount)
{
	int offset = 0;

	if (!filterCount)
		return 1;
	while ((offset + 1) < length) {
		int size = data[offset];
		uint8_t type;
		const uint8_t *payload;
		int payloadLen;
		int stride = 0;
		int i;

		if ((size < 1) || ((offset + 1 + size) > length))
			break;
		type = data[offset + 1];
		payload = data + offset + 2;
		payloadLen = size - 1;
		if (((0x02 == type) || (0x03 == type)))
			stride = 2;
		else if (((0x04 == type) || (0x05 == type)))
			stride = 4;
		else if (((0x06 == type) || (0x07 == type)))
			stride = 16;
		if (stride) {
			for (i = 0; (i + stride) <= payloadLen; i += stride) {
				int f;
				for (f = 0; f < filterCount; f++) {
					if ((filters[f].len == stride) && (0 == c_memcmp(payload + i, filters[f].bytes, stride)))
						return 1;
				}
			}
		}
		offset += 1 + size;
	}
	return 0;
}

static uint8_t ioCapability(uint8_t keyboard, uint8_t display)
{
	if (keyboard && display)
		return (2 == keyboard) ? sl_bt_sm_io_capability_displayyesno : sl_bt_sm_io_capability_keyboarddisplay;
	if (keyboard)
		return sl_bt_sm_io_capability_keyboardonly;
	if (display)
		return sl_bt_sm_io_capability_displayonly;
	return sl_bt_sm_io_capability_noinputnooutput;
}

static void clearOp(GATTClient gc)
{
	gc->op = kOpNone;
	gc->stopDescriptors = 0;
	if (gc->services) {
		c_free(gc->services);
		gc->services = C_NULL;
	}
	gc->serviceCount = 0;
	if (gc->characteristics) {
		c_free(gc->characteristics);
		gc->characteristics = C_NULL;
	}
	gc->characteristicCount = 0;
	if (gc->descriptors) {
		c_free(gc->descriptors);
		gc->descriptors = C_NULL;
	}
	gc->descriptorCount = 0;
	if (gc->uuidFilter) {
		c_free(gc->uuidFilter);
		gc->uuidFilter = C_NULL;
	}
	gc->uuidFilterCount = 0;
	if (gc->readBytes) {
		c_free(gc->readBytes);
		gc->readBytes = C_NULL;
	}
	gc->readLength = 0;
}

static void appendRead(GATTClient gc, uint16_t offset, const uint8_t *data, uint16_t length)
{
	uint32_t need = (uint32_t)offset + length;
	uint8_t *grown;

	if (need > 0xffff) {
		gc->readLength = 0;
		return;
	}
	if (need > gc->readLength) {
		grown = c_realloc(gc->readBytes, need);
		if (!grown) {
			gc->readLength = 0;
			return;
		}
		if (need > gc->readLength)
			c_memset(grown + gc->readLength, 0, need - gc->readLength);
		gc->readBytes = grown;
		gc->readLength = (uint16_t)need;
	}
	if (length)
		c_memmove(gc->readBytes + offset, data, length);
}

/* Call onReadable with the number of queued values. The caller is in host
   scope (xsBeginHost or a host function). */
static void callReadable(GATTClient gc)
{
	xsMachine *the = gc->the;
	ValueRecord *walker;
	int count = 0;

	for (walker = gc->values; walker; walker = walker->next)
		count++;
	xsmcSetInteger(xsResult, count);
	xsCallFunction1(xsReference(gc->onReadable), gc->obj, xsResult);
}

/* At most one client exists, so the message carries no pointer: the delivery
   uses gClient, which may by then be gone or replaced. */
static void deliverReadable(void *machine, void *refcon, uint8_t *message, uint16_t messageLength)
{
	GATTClient gc = gClient;

	(void)machine;
	(void)refcon;
	(void)message;
	(void)messageLength;
	gReadablePosted = 0;
	if (!gc || !gc->connected || !gc->values || !gc->onReadable)		// after a disconnect, onClosed delivers what remains
		return;
	xsBeginHost(gc->the);
		callReadable(gc);
	xsEndHost(gc->the);
}

/* Runs inside sl_bt_on_event. Copy the value and return, so the stack drains
   its event queue while JavaScript runs. Queued events share the stack's
   buffer pool with incoming data, and when that pool runs out the stack
   discards queued events (system_resource_exhausted, num_buffers_discarded)
   rather than holding off the peer. onReadable runs on the run loop. */
static void queueValue(GATTClient gc, uint16_t handle, const uint8_t *data, uint16_t length)
{
	ValueRecord *value;
	ValueRecord *walker;

	value = c_malloc(sizeof(ValueRecord) + length);
	if (!value)
		return;
	value->next = C_NULL;
	value->handle = handle;
	value->byteLength = length;
	if (length)
		c_memmove(value->payload, data, length);
	if (!gc->values)
		gc->values = value;
	else {
		for (walker = gc->values; walker->next; walker = walker->next)
			;
		walker->next = value;
	}
	if (gReadablePosted || !gc->onReadable)
		return;
	gReadablePosted = 1;
	if (modMessagePostToMachine(gc->the, C_NULL, 0, deliverReadable, C_NULL))
		gReadablePosted = 0;
}

static void deliverScan(BLEScanner scan)
{
	AdvertisingPacketRecord *packet;
	int count = 0;

	if (!scan->onReadable || scan->closed)
		return;
	for (packet = scan->packets; packet; packet = packet->next)
		count++;
	scan->inCallback = 1;
	xsBeginHost(scan->the);
		xsmcSetInteger(xsResult, count);
		xsCallFunction1(xsReference(scan->onReadable), scan->obj, xsResult);
	xsEndHost(scan->the);
	scan->inCallback = 0;
}

/* sl_bt_on_event runs inside the stack. A debugger trace from that call
   blocks the link layer. Deliver the readable callback on the run loop. */
static void deliverScanReadable(void *machine, void *refcon, uint8_t *message, uint16_t messageLength)
{
	BLEScanner scan = refcon;

	(void)machine;
	(void)message;
	(void)messageLength;
	if (!scan)
		return;
	scan->inflight = 0;
	if (scan->closed) {
		c_free(scan);
		return;
	}
	deliverScan(scan);
	if (scan->closed) {
		c_free(scan);
		return;
	}
	if (scan->packets)
		queueScanReadable(scan);
}

static void queueScanReadable(BLEScanner scan)
{
	if (!scan->onReadable || scan->closed || scan->inflight)
		return;
	scan->inflight = 1;
	if (modMessagePostToMachine(scan->the, NULL, 0, deliverScanReadable, scan))
		scan->inflight = 0;
}

static void callScanError(BLEScanner scan, int error)
{
	xsMachine *the = scan->the;

	scan->error = error;
	if (!scan->onError || scan->closed)
		return;
	xsmcSetInteger(xsResult, error);
	xsCallFunction1(xsReference(scan->onError), scan->obj, xsResult);
}

static void deliverScanError(BLEScanner scan, int error, int fromEvent)
{
	if (!fromEvent) {
		callScanError(scan, error);
		return;
	}
	scan->inCallback = 1;
	xsBeginHost(scan->the);
		callScanError(scan, error);
	xsEndHost(scan->the);
	scan->inCallback = 0;
	if (scan->closed)
		c_free(scan);
}

static void startScan(BLEScanner scan, int fromEvent)
{
	sl_status_t status;

	scan->pending = 0;
	status = sl_bt_scanner_set_parameters(sl_bt_scanner_scan_mode_active, 16, 16);
	if (!status)
		status = sl_bt_scanner_start(sl_bt_scanner_scan_phy_1m, sl_bt_scanner_discover_generic);
	if (status) {
		deliverScanError(scan, (int)status, fromEvent);
		return;
	}
	scan->active = 1;
}

static void onAdvertisement(BLEScanner scan, sl_bt_evt_scanner_legacy_advertisement_report_t *report)
{
	AdvertisingPacketRecord *packet;
	AdvertisingPacketRecord **walker;
	uint8_t notify;

	if (!scan || scan->closed)
		return;
	if (report->event_flags & kAdvDirected)
		return;
	if (scan->filterCount && !advHasService(report->data.data, report->data.len, scan->filters, scan->filterCount))
		return;
	packet = c_malloc(sizeof(AdvertisingPacketRecord) + report->data.len);
	if (!packet)
		return;
	packet->next = C_NULL;
	packet->address = report->address;
	packet->addressType = report->address_type;
	packet->rssi = report->rssi;
	packet->byteLength = report->data.len;
	if (report->data.len)
		c_memmove(packet->payload, report->data.data, report->data.len);
	walker = &scan->packets;
	while (*walker)
		walker = &(*walker)->next;
	*walker = packet;
	notify = !scan->inCallback;
	if (notify)
		queueScanReadable(scan);
}

static void applySecurity(GATTClient gc)
{
	uint8_t flags;

	if (!gc || !gc->secure || gc->securityApplied)
		return;
	flags = SL_BT_SM_CONFIGURATION_SC_ONLY;
	if (gc->authenticate)
		flags |= SL_BT_SM_CONFIGURATION_MITM_REQUIRED;
	if (gc->bond)
		flags |= SL_BT_SM_CONFIGURATION_BONDING_REQUIRED;
	sl_bt_sm_configure(flags, ioCapability(gc->keyboard, gc->display));
	if (gc->bond)
		sl_bt_sm_set_bondable_mode(1);
	gc->securityApplied = 1;
}

static void completeConnect(GATTClient gc, int fromEvent)
{
	if (gc->secure && gc->immediate)
		sl_bt_sm_increase_security(gc->conn);
	finish(gc, 0, fromEvent);
}

static void openConnection(GATTClient gc, int fromEvent)
{
	sl_status_t status;
	uint8_t handle = 0;
	uint16_t selected = 0;

	gc->pendingConnect = 0;
	applySecurity(gc);
	if (gc->awaitMtu) {
		status = sl_bt_gatt_set_max_mtu(gc->mtu, &selected);
		if (status) {
			finish(gc, (int)status, fromEvent);
			return;
		}
	}
	status = sl_bt_connection_open(gc->address, gc->addressType, sl_bt_gap_phy_1m, &handle);
	if (status) {
		finish(gc, (int)status, fromEvent);
		return;
	}
	gc->conn = handle;
	gc->connecting = 1;
}

static int isDeclaration(uint8_t len, const uint8_t *bytes)
{
	return (2 == len) && (0x03 == bytes[0]) && (0x28 == bytes[1]);
}

static int isCCCD(uint8_t len, const uint8_t *bytes)
{
	return (2 == len) && (0x02 == bytes[0]) && (0x29 == bytes[1]);
}

static void onService(GATTClient gc, sl_bt_evt_gatt_service_t *evt)
{
	ServiceChunk *grown;
	uint8_t len;

	if ((gc->op != kOpServices) || (evt->connection != gc->conn))
		return;
	len = evt->uuid.len;
	if (len > 16)
		len = 16;
	if (!uuidInList(len, evt->uuid.data, gc->uuidFilter, gc->uuidFilterCount))
		return;
	grown = c_realloc(gc->services, (gc->serviceCount + 1) * sizeof(ServiceChunk));
	if (!grown)
		return;
	gc->services = grown;
	c_memset(&gc->services[gc->serviceCount], 0, sizeof(ServiceChunk));
	gc->services[gc->serviceCount].handle = evt->service;
	gc->services[gc->serviceCount].uuidLen = len;
	if (len)
		c_memmove(gc->services[gc->serviceCount].uuid, evt->uuid.data, len);
	gc->serviceCount++;
}

static void onCharacteristic(GATTClient gc, sl_bt_evt_gatt_characteristic_t *evt)
{
	CharacteristicChunk *grown;
	uint8_t len;

	if ((gc->op != kOpCharacteristics) || (evt->connection != gc->conn))
		return;
	len = evt->uuid.len;
	if (len > 16)
		len = 16;
	if (!uuidInList(len, evt->uuid.data, gc->uuidFilter, gc->uuidFilterCount))
		return;
	grown = c_realloc(gc->characteristics, (gc->characteristicCount + 1) * sizeof(CharacteristicChunk));
	if (!grown)
		return;
	gc->characteristics = grown;
	c_memset(&gc->characteristics[gc->characteristicCount], 0, sizeof(CharacteristicChunk));
	gc->characteristics[gc->characteristicCount].service = gc->requestService;
	gc->characteristics[gc->characteristicCount].handle = evt->characteristic;
	gc->characteristics[gc->characteristicCount].properties = evt->properties;
	gc->characteristics[gc->characteristicCount].uuidLen = (len > 16) ? 16 : len;
	if (gc->characteristics[gc->characteristicCount].uuidLen)
		c_memmove(gc->characteristics[gc->characteristicCount].uuid, evt->uuid.data, gc->characteristics[gc->characteristicCount].uuidLen);
	gc->characteristicCount++;
}

static void onDescriptor(GATTClient gc, sl_bt_evt_gatt_descriptor_t *evt)
{
	DescriptorChunk *grown;
	uint8_t len;

	if ((gc->op != kOpDescriptors) || (evt->connection != gc->conn) || gc->stopDescriptors)
		return;
	len = evt->uuid.len;
	if (len > 16)
		len = 16;
	if (isDeclaration(len, evt->uuid.data)) {
		gc->stopDescriptors = 1;
		return;
	}
	if (!uuidInList(len, evt->uuid.data, gc->uuidFilter, gc->uuidFilterCount))
		return;
	grown = c_realloc(gc->descriptors, (gc->descriptorCount + 1) * sizeof(DescriptorChunk));
	if (!grown)
		return;
	gc->descriptors = grown;
	c_memset(&gc->descriptors[gc->descriptorCount], 0, sizeof(DescriptorChunk));
	gc->descriptors[gc->descriptorCount].handle = evt->descriptor;
	gc->descriptors[gc->descriptorCount].uuidLen = (len > 16) ? 16 : len;
	if (gc->descriptors[gc->descriptorCount].uuidLen)
		c_memmove(gc->descriptors[gc->descriptorCount].uuid, evt->uuid.data, gc->descriptors[gc->descriptorCount].uuidLen);
	gc->descriptorCount++;
}

static void noteCCCD(GATTClient gc, DescriptorChunk *dsc)
{
	xsSlot params;
	CharacteristicChunk *gcc;

	xsMachine *the;

	if (!gc->request || !isCCCD(dsc->uuidLen, dsc->uuid))
		return;
	the = gc->the;
	params = xsReference(gc->request);
	if (!xsmcGet(params, params, xsID_params))
		return;
	if (!xsmcGetIndex(params, params, 0))
		return;
	gcc = xsmcGetHostChunkValidate(params, xs_gattclientcharacteristic_destructor);
	gcc->cccd = dsc->handle;
}

static void deliverSecured(GATTClient gc, uint8_t mode, uint8_t bonding)
{
	if (gc->secured)
		return;
	gc->secured = 1;
	if (!gc->onSecured)
		return;
	xsBeginHost(gc->the);
		xsSlot tmp;
		xsmcSetNewObject(xsResult);
		xsmcSetBoolean(tmp, mode >= sl_bt_connection_mode1_level2);
		xsmcSet(xsResult, xsID_encrypted, tmp);
		xsmcSetBoolean(tmp, mode >= sl_bt_connection_mode1_level3);
		xsmcSet(xsResult, xsID_authenticated, tmp);
		xsmcSetBoolean(tmp, bonding != 0xff);
		xsmcSet(xsResult, xsID_bonded, tmp);
		xsmcSetInteger(tmp, 16 * 8);		// bits
		xsmcSet(xsResult, xsID_keySize, tmp);
		xsCallFunction1(xsReference(gc->onSecured), gc->obj, xsResult);
	xsEndHost(gc->the);
}

static void deliverPasskey(GATTClient gc, const char *action, int hasValue, uint32_t value)
{
	if (!gc->onPasskey)
		return;
	xsBeginHost(gc->the);
		xsmcVars(2);
		xsmcSetString(xsVar(0), action);
		if (hasValue)
			xsmcSetInteger(xsVar(1), (xsIntegerValue)value);
		else
			xsmcSetUndefined(xsVar(1));
		xsCallFunction2(xsReference(gc->onPasskey), gc->obj, xsVar(0), xsVar(1));
	xsEndHost(gc->the);
}

static void onClosed(GATTClient gc, uint16_t reason)
{
	gc->connected = 0;
	gc->connecting = 0;
	gc->pendingConnect = 0;
	if (gc->isClose) {
		finish(gc, 0, 1);
		return;
	}
	if (gc->values && gc->onReadable) {
		// values received before the disconnect are delivered before it is reported
		xsBeginHost(gc->the);
			callReadable(gc);
		xsEndHost(gc->the);
		if (gClient != gc)		// closed from onReadable
			return;
	}
	if (gc->request)
		finish(gc, (int)reason, 1);
	else if (gc->onError) {
		xsBeginHost(gc->the);
			xsCallFunction0(xsReference(gc->onError), gc->obj);
		xsEndHost(gc->the);
	}
}

void sl_bt_on_event(sl_bt_msg_t *evt)
{
	uint32_t id = SL_BT_MSG_ID(evt->header);
	GATTClient gc = gClient;

	switch (id) {
		case sl_bt_evt_system_boot_id:
			gBooted = 1;
			applySecurity(gc);
			if (gScanner && gScanner->pending)
				startScan(gScanner, 1);
			if (gc && gc->pendingConnect)
				openConnection(gc, 1);
			break;
		case sl_bt_evt_scanner_legacy_advertisement_report_id:
			onAdvertisement(gScanner, &evt->data.evt_scanner_legacy_advertisement_report);
			break;
		case sl_bt_evt_connection_opened_id:
			if (!gc || (evt->data.evt_connection_opened.connection != gc->conn))
				break;
			gc->connecting = 0;
			gc->connected = 1;
			gc->conn = evt->data.evt_connection_opened.connection;
			gc->bonding = evt->data.evt_connection_opened.bonding;
			if (gc->awaitMtu)
				break;
			gc->mtu = kMtuMin;
			completeConnect(gc, 1);
			break;
		case sl_bt_evt_connection_closed_id:
			if (SL_STATUS_BT_CTRL_ADVERTISING_TIMEOUT == evt->data.evt_connection_closed.reason)
				break;
			if (!gc || (evt->data.evt_connection_closed.connection != gc->conn))
				break;
			onClosed(gc, evt->data.evt_connection_closed.reason);
			break;
		case sl_bt_evt_gatt_mtu_exchanged_id:
			if (!gc || (evt->data.evt_gatt_mtu_exchanged.connection != gc->conn))
				break;
			gc->mtu = evt->data.evt_gatt_mtu_exchanged.mtu;
			if (gc->awaitMtu && gc->request) {
				gc->awaitMtu = 0;
				completeConnect(gc, 1);
			}
			break;
		case sl_bt_evt_gatt_service_id:
			if (gc)
				onService(gc, &evt->data.evt_gatt_service);
			break;
		case sl_bt_evt_gatt_characteristic_id:
			if (gc)
				onCharacteristic(gc, &evt->data.evt_gatt_characteristic);
			break;
		case sl_bt_evt_gatt_descriptor_id:
			if (gc)
				onDescriptor(gc, &evt->data.evt_gatt_descriptor);
			break;
		case sl_bt_evt_gatt_characteristic_value_id: {
			sl_bt_evt_gatt_characteristic_value_t *value;
			if (!gc || (evt->data.evt_gatt_characteristic_value.connection != gc->conn))
				break;
			value = &evt->data.evt_gatt_characteristic_value;
			if ((sl_bt_gatt_handle_value_indication == value->att_opcode) || (sl_bt_gatt_handle_value_notification == value->att_opcode)) {
				if (sl_bt_gatt_handle_value_indication == value->att_opcode)
					sl_bt_gatt_send_characteristic_confirmation(gc->conn);
				queueValue(gc, value->characteristic, value->value.data, value->value.len);
				break;
			}
			if (kOpRead == gc->op)
				appendRead(gc, value->offset, value->value.data, value->value.len);
			} break;
		case sl_bt_evt_gatt_descriptor_value_id:
			if (!gc || (evt->data.evt_gatt_descriptor_value.connection != gc->conn))
				break;
			if (kOpRead == gc->op)
				appendRead(gc, evt->data.evt_gatt_descriptor_value.offset, evt->data.evt_gatt_descriptor_value.value.data, evt->data.evt_gatt_descriptor_value.value.len);
			break;
		case sl_bt_evt_gatt_procedure_completed_id:
			if (!gc || (evt->data.evt_gatt_procedure_completed.connection != gc->conn))
				break;
			if (kOpNone == gc->op)
				break;
			finish(gc, (int)evt->data.evt_gatt_procedure_completed.result, 1);
			break;
		case sl_bt_evt_sm_passkey_display_id:
			if (gc && (evt->data.evt_sm_passkey_display.connection == gc->conn))
				deliverPasskey(gc, "display", 1, evt->data.evt_sm_passkey_display.passkey);
			break;
		case sl_bt_evt_sm_passkey_request_id:
			if (gc && (evt->data.evt_sm_passkey_request.connection == gc->conn))
				deliverPasskey(gc, "input", 0, 0);
			break;
		case sl_bt_evt_sm_confirm_passkey_id:
			if (gc && (evt->data.evt_sm_confirm_passkey.connection == gc->conn))
				deliverPasskey(gc, "compareNumber", 1, evt->data.evt_sm_confirm_passkey.passkey);
			break;
		case sl_bt_evt_connection_parameters_id:
			// re-encrypted with the keys of an existing bond: no sm_bonded event. Pairing reports from sm_bonded, which follows this event.
			if (gc && (evt->data.evt_connection_parameters.connection == gc->conn) && (SL_BT_INVALID_BONDING_HANDLE != gc->bonding) && (evt->data.evt_connection_parameters.security_mode >= sl_bt_connection_mode1_level2))
				deliverSecured(gc, evt->data.evt_connection_parameters.security_mode, gc->bonding);
			break;
		case sl_bt_evt_sm_bonded_id:
			if (gc && (evt->data.evt_sm_bonded.connection == gc->conn))
				deliverSecured(gc, evt->data.evt_sm_bonded.security_mode, evt->data.evt_sm_bonded.bonding);
			break;
		default:
			break;
	}
}

static void finishNow(GATTClient gc, int result)
{
	uint8_t isClose = gc->isClose;
	uint8_t op = gc->op;
	xsSlot *request = gc->request;
	xsMachine *the = gc->the;
	int i;

	xsmcVars(5);
	xsmcSetUndefined(xsVar(0));
	if (result) {
		xsmcSetInteger(xsResult, result);
		xsResult = xsNew1(xsGlobal, xsID_Error, xsResult);
	}
	else {
		xsmcSetNull(xsResult);
		if (kOpServices == op) {
			xsVar(0) = xsNew0(xsGlobal, xsID_Array);
			for (i = 0; i < gc->serviceCount; i++) {
				xsVar(1) = xsNewHostInstance(xsReference(gc->responsePrototype));
				xsmcSetHostChunk(xsVar(1), &gc->services[i], sizeof(gc->services[i]));
				xsmcSetIndex(xsVar(0), i, xsVar(1));
			}
		}
		else if (kOpCharacteristics == op) {
			xsVar(0) = xsNew0(xsGlobal, xsID_Array);
			for (i = 0; i < gc->characteristicCount; i++) {
				xsVar(1) = xsNewHostInstance(xsReference(gc->responsePrototype));
				xsmcSetHostChunk(xsVar(1), &gc->characteristics[i], sizeof(gc->characteristics[i]));
				xsmcSetIndex(xsVar(0), i, xsVar(1));
			}
		}
		else if (kOpDescriptors == op) {
			xsVar(0) = xsNew0(xsGlobal, xsID_Array);
			for (i = 0; i < gc->descriptorCount; i++) {
				xsVar(1) = xsNewHostInstance(xsReference(gc->responsePrototype));
				xsmcSetHostChunk(xsVar(1), &gc->descriptors[i], sizeof(gc->descriptors[i]));
				xsmcSetIndex(xsVar(0), i, xsVar(1));
				noteCCCD(gc, &gc->descriptors[i]);
			}
		}
		else if (kOpRead == op)
			xsmcSetArrayBuffer(xsVar(0), gc->readBytes, gc->readLength);
	}

	clearOp(gc);
	gc->request = C_NULL;
	gc->responsePrototype = C_NULL;
	gc->isClose = 0;
	if (request)
		xsCall2(xsReference(request), xsID_executed, xsResult, xsVar(0));
	if (isClose && (gClient == gc)) {
		xsmcSetHostData(gc->obj, C_NULL);
		xsmcSetHostDestructor(gc->obj, C_NULL);
		xsForget(gc->obj);
		freeClient(gc);
	}
}

static void finish(GATTClient gc, int result, int fromEvent)
{
	if (!gc)
		return;
	if (fromEvent) {
		xsBeginHost(gc->the);
			finishNow(gc, result);
		xsEndHost(gc->the);
	}
	else
		finishNow(gc, result);
}

static void freeClient(GATTClient gc)
{
	if (!gc)
		return;
	if (gClient == gc)
		gClient = C_NULL;
	while (gc->values) {
		ValueRecord *next = gc->values->next;
		c_free(gc->values);
		gc->values = next;
	}
	clearOp(gc);
	c_free(gc);
}

void xs_gapclient_destructor(void *data)
{
	BLEScanner scan = data;

	if (!scan)
		return;
	scan->closed = 1;
	if (gScanner == scan)
		gScanner = C_NULL;
	if (scan->active) {
		sl_bt_scanner_stop();
		scan->active = 0;
	}
	while (scan->packets) {
		AdvertisingPacketRecord *next = scan->packets->next;
		c_free(scan->packets);
		scan->packets = next;
	}
	if (scan->filters)
		c_free(scan->filters);
	scan->filters = C_NULL;
	if (!scan->inCallback && !scan->inflight)
		c_free(scan);
}

void xs_gapclient_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	BLEScanner scan = it;

	if (scan->onReadable)
		(*markRoot)(the, scan->onReadable);
	if (scan->onError)
		(*markRoot)(the, scan->onError);
	if (scan->advertisementConstructor)
		(*markRoot)(the, scan->advertisementConstructor);
}

static const xsHostHooks xsBLEScannerHooks = {
	xs_gapclient_destructor,
	xs_gapclient_mark,
	C_NULL
};

void xs_gapclient_build(xsMachine *the)
{
	if (SL_STATUS_OK != gecko2_bt_ensure())
		xsUnknownError("bluetooth init failed");
	if (gScanner)
		xsUnknownError("only one");

	builtinInitializeTarget(the);
	xsSlot *onReadable = builtinGetCallback(the, xsID_onReadable);
	xsSlot *onError = builtinGetCallback(the, xsID_onError);

	UUIDRecord *filters = C_NULL;
	int filterCount = 0;
	xsmcVars(1);
	if (xsmcGet(xsVar(0), xsArg(0), xsID_services)) {
		if (getUUIDList(the, &xsVar(0), &filters, &filterCount))
			xsUnknownError("invalid uuid");
	}

	BLEScanner scan = c_calloc(1, sizeof(BLEScannerRecord));
	if (!scan) {
		if (filters)
			c_free(filters);
		xsUnknownError("no memory");
	}

	xsmcSetHostData(xsThis, scan);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsBLEScannerHooks);
	scan->obj = xsThis;
	scan->the = the;
	xsRemember(scan->obj);
	scan->onReadable = onReadable;
	scan->onError = onError;
	scan->advertisementConstructor = xsmcToReference(xsArg(1));
	scan->filters = filters;
	scan->filterCount = filterCount;
	gScanner = scan;
	if (gBooted)
		startScan(scan, 0);
	else
		scan->pending = 1;
}

void xs_gapclient_close(xsMachine *the)
{
	BLEScanner scan = xsmcGetHostData(xsThis);

	if (scan && xsmcGetHostDataValidate(xsThis, (void *)&xsBLEScannerHooks)) {
		xsForget(scan->obj);
		xs_gapclient_destructor(scan);
		xsmcSetHostData(xsThis, C_NULL);
		xsmcSetHostDestructor(xsThis, C_NULL);
	}
}

void xs_gapclient_read(xsMachine *the)
{
	BLEScanner scan = xsmcGetHostDataValidate(xsThis, (void *)&xsBLEScannerHooks);
	AdvertisingPacketRecord *packet;
	char address[24];

	if (!scan->packets)
		return;
	packet = scan->packets;
	scan->packets = packet->next;
	xsmcVars(1);
	xsmcSetInteger(xsVar(0), packet->byteLength);
	xsResult = xsNewFunction1(xsReference(scan->advertisementConstructor), xsVar(0));
	if (packet->byteLength)
		c_memmove(xsmcToArrayBuffer(xsResult), packet->payload, packet->byteLength);
	snprintf(address, sizeof(address), "%02X:%02X:%02X:%02X:%02X:%02X/%02X",
		packet->address.addr[5], packet->address.addr[4], packet->address.addr[3],
		packet->address.addr[2], packet->address.addr[1], packet->address.addr[0],
		packet->addressType);
	xsmcSetString(xsVar(0), address);
	xsmcSet(xsResult, xsID_address, xsVar(0));
	if (kRssiUnavailable != packet->rssi) {
		xsmcSetInteger(xsVar(0), packet->rssi);
		xsmcSet(xsResult, xsID_rssi, xsVar(0));
	}
	c_free(packet);
}

void xs_advertisement_get(xsMachine *the)
{
	uint8_t *data;
	xsUnsignedValue count;
	int type = xsmcToInteger(xsArg(0));
	int offset;

	if ((type < 0) || (type > 255))
		xsUnknownError("invalid");
	xsmcGetBufferReadable(xsThis, (void **)&data, &count);
	for (offset = 0; offset < (int)count - 1; offset += 1 + data[offset]) {
		int size = data[offset];
		if ((size < 1) || ((offset + 1 + size) > (int)count))
			break;
		if (data[offset + 1] != type)
			continue;
		xsmcSetArrayBuffer(xsResult, C_NULL, size - 1);
		xsmcGetBufferReadable(xsThis, (void **)&data, &count);
		if (size > 1)
			c_memmove(xsmcToArrayBuffer(xsResult), data + offset + 2, size - 1);
		break;
	}
}

static void xs_gattclient_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	GATTClient gc = it;

	if (gc->onReadable)
		(*markRoot)(the, gc->onReadable);
	if (gc->onError)
		(*markRoot)(the, gc->onError);
	if (gc->onSecured)
		(*markRoot)(the, gc->onSecured);
	if (gc->onPasskey)
		(*markRoot)(the, gc->onPasskey);
	if (gc->request)
		(*markRoot)(the, gc->request);
	if (gc->responsePrototype)
		(*markRoot)(the, gc->responsePrototype);
}

static const xsHostHooks xsGATTClientHooks = {
	xs_gattclient_destructor,
	xs_gattclient_mark,
	C_NULL
};

void xs_gattclient_destructor(void *data)
{
	freeClient(data);
}

void xs_gattclient_constructor(xsMachine *the)
{
	GATTClient gc;
	uint8_t attached = 0;
	uint16_t attachedHandle = 0;
	uint8_t secure = 0, authenticate = 0, bond = 0, display = 0, keyboard = 0, immediate = 0;
	uint16_t mtu = kMtuMin;
	uint8_t awaitMtu = 0;
	bd_addr address;
	uint8_t addressType = 0;
	xsSlot *onReadable, *onError, *onSecured, *onPasskey;

	c_memset(&address, 0, sizeof(address));
	if (SL_STATUS_OK != gecko2_bt_ensure())
		xsUnknownError("bluetooth init failed");
	if (gClient)
		xsUnknownError("only one");

	xsmcVars(2);
	if (xsmcGet(xsVar(0), xsArg(0), xsID_mtu)) {
		int requested = xsmcToInteger(xsVar(0));
		if (requested > kMtuMax)
			requested = kMtuMax;
		else if (requested < kMtuMin)
			requested = kMtuMin;
		mtu = (uint16_t)requested;
		if (mtu > kMtuMin)
			awaitMtu = 1;
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_from)) {
		if (!xs_ble_server_get_conn_handle)
			xsUnknownError("no peripheral module");
		attachedHandle = xs_ble_server_get_conn_handle(the, &xsVar(0));
		attached = 1;
	}
	else if (xsmcGet(xsVar(0), xsArg(0), xsID_address)) {
		unsigned b5, b4, b3, b2, b1, b0, type;
		if (sscanf(xsmcToString(xsVar(0)), "%2x:%2x:%2x:%2x:%2x:%2x/%2x", &b5, &b4, &b3, &b2, &b1, &b0, &type) != 7)
			xsUnknownError("invalid address");
		address.addr[5] = (uint8_t)b5;
		address.addr[4] = (uint8_t)b4;
		address.addr[3] = (uint8_t)b3;
		address.addr[2] = (uint8_t)b2;
		address.addr[1] = (uint8_t)b1;
		address.addr[0] = (uint8_t)b0;
		addressType = (uint8_t)type;
	}
	else
		xsUnknownError("invalid address");

	onReadable = builtinGetCallback(the, xsID_onReadable);
	onError = builtinGetCallback(the, xsID_onError);
	onSecured = builtinGetCallback(the, xsID_onSecured);
	onPasskey = builtinGetCallback(the, xsID_onPasskey);

	if (!attached && xsmcGet(xsVar(0), xsArg(0), xsID_security)) {
		if (xsmcGet(xsVar(1), xsVar(0), xsID_authenticate))
			authenticate = xsmcTest(xsVar(1));
		if (xsmcGet(xsVar(1), xsVar(0), xsID_immediate))
			immediate = xsmcTest(xsVar(1));
		if (xsmcGet(xsVar(1), xsVar(0), xsID_bond))
			bond = xsmcTest(xsVar(1));
		if (xsmcGet(xsVar(1), xsVar(0), xsID_ioCapabilities)) {
			char *ioCap = xsmcToString(xsVar(1));
			if (0 == c_strcmp(ioCap, "display"))
				display = 1;
			else if (0 == c_strcmp(ioCap, "numbers"))
				keyboard = 1;
			else if (0 == c_strcmp(ioCap, "display+numbers")) {
				display = 1;
				keyboard = 1;
			}
			else if (0 == c_strcmp(ioCap, "display+confirm")) {
				display = 1;
				keyboard = 2;
			}
		}
		if (authenticate && !(keyboard || display))
			xsUnknownError("authenticate requires keyboard and/or display");
		secure = 1;
	}

	gc = c_calloc(1, sizeof(GATTClientRecord));
	if (!gc)
		xsUnknownError("no memory");
	gc->the = the;
	gc->obj = xsThis;
	xsRemember(gc->obj);
	gc->onReadable = onReadable;
	gc->onError = onError;
	gc->onSecured = onSecured;
	gc->onPasskey = onPasskey;
	gc->mtu = mtu;
	gc->awaitMtu = awaitMtu;
	gc->secure = secure;
	gc->authenticate = authenticate;
	gc->bond = bond;
	gc->display = display;
	gc->keyboard = keyboard;
	gc->immediate = immediate;
	gc->address = address;
	gc->addressType = addressType;
	xsmcSetHostData(xsThis, gc);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsGATTClientHooks);
	gClient = gc;

	if (attached) {
		uint16_t current = kMtuMin;
		gc->attached = 1;
		gc->connected = 1;
		gc->conn = (uint8_t)attachedHandle;
		gc->awaitMtu = 0;
		if (SL_STATUS_OK == sl_bt_gatt_get_mtu(gc->conn, &current))
			gc->mtu = current;
		return;
	}
	if (gBooted)
		applySecurity(gc);
}

void xs_gattclient_close(xsMachine *the)
{
	GATTClient gc;

	if (!xsmcGetHostData(xsThis))
		return;
	gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	if (xsmcArgc) {
		gc->request = xsmcToReference(xsArg(0));
		gc->isClose = 1;
		gc->pendingConnect = 0;
		if (gc->attached) {
			gc->connected = 0;
			finish(gc, 0, 0);
		}
		else if (gc->connected || gc->connecting) {
			if (sl_bt_connection_close(gc->conn))
				finish(gc, 0, 0);
		}
		else
			finish(gc, 0, 0);
	}
	else if (gc->connecting || gc->pendingConnect) {
		gc->pendingConnect = 0;
		if (gc->connecting)
			sl_bt_connection_close(gc->conn);
	}
}

void xs_gattclient_connect(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);

	gc->request = xsmcToReference(xsArg(0));
	if (gc->attached) {
		finish(gc, 0, 0);
		return;
	}
	if (!gBooted) {
		gc->pendingConnect = 1;
		return;
	}
	openConnection(gc, 0);
}

void xs_gattclient_getPrimaryServices(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	sl_status_t status;

	gc->request = xsmcToReference(xsArg(0));
	gc->responsePrototype = xsmcToReference(xsArg(2));
	clearOp(gc);
	gc->op = kOpServices;
	if (xsmcTest(xsArg(1)) && getATTUUIDList(the, &xsArg(1), &gc->uuidFilter, &gc->uuidFilterCount)) {
		finish(gc, (int)SL_STATUS_INVALID_PARAMETER, 0);
		return;
	}
	if (1 == gc->uuidFilterCount) {
		UUIDRecord uuid = gc->uuidFilter[0];
		c_free(gc->uuidFilter);
		gc->uuidFilter = C_NULL;
		gc->uuidFilterCount = 0;
		status = sl_bt_gatt_discover_primary_services_by_uuid(gc->conn, uuid.len, uuid.bytes);
	}
	else
		status = sl_bt_gatt_discover_primary_services(gc->conn);
	if (status)
		finish(gc, (int)status, 0);
}

void xs_gattclient_getCharacteristics(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	ServiceChunk *service = xsmcGetHostChunkValidate(xsArg(1), xs_gattclientservice_destructor);
	sl_status_t status;

	gc->request = xsmcToReference(xsArg(0));
	gc->responsePrototype = xsmcToReference(xsArg(3));
	gc->requestService = service->handle;
	clearOp(gc);
	gc->op = kOpCharacteristics;
	gc->requestService = service->handle;
	if (xsmcTest(xsArg(2)) && getATTUUIDList(the, &xsArg(2), &gc->uuidFilter, &gc->uuidFilterCount)) {
		finish(gc, (int)SL_STATUS_INVALID_PARAMETER, 0);
		return;
	}
	if (1 == gc->uuidFilterCount) {
		UUIDRecord uuid = gc->uuidFilter[0];
		c_free(gc->uuidFilter);
		gc->uuidFilter = C_NULL;
		gc->uuidFilterCount = 0;
		status = sl_bt_gatt_discover_characteristics_by_uuid(gc->conn, gc->requestService, uuid.len, uuid.bytes);
	}
	else
		status = sl_bt_gatt_discover_characteristics(gc->conn, gc->requestService);
	if (status)
		finish(gc, (int)status, 0);
}

void xs_gattclient_getDescriptors(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	CharacteristicChunk *gcc = xsmcGetHostChunkValidate(xsArg(1), xs_gattclientcharacteristic_destructor);
	uint16_t handle = gcc->handle;

	gc->request = xsmcToReference(xsArg(0));
	gc->responsePrototype = xsmcToReference(xsArg(3));
	clearOp(gc);
	gc->op = kOpDescriptors;
	if (xsmcTest(xsArg(2)) && getATTUUIDList(the, &xsArg(2), &gc->uuidFilter, &gc->uuidFilterCount)) {
		finish(gc, (int)SL_STATUS_INVALID_PARAMETER, 0);
		return;
	}
	sl_status_t status = sl_bt_gatt_discover_descriptors(gc->conn, handle);
	if (status)
		finish(gc, (int)status, 0);
}

void xs_gattclient_read(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	xsDestructor destructor = xsGetHostDestructor(xsArg(1));
	uint16_t handle;
	sl_status_t status;

	gc->request = xsmcToReference(xsArg(0));
	clearOp(gc);
	gc->op = kOpRead;
	if (destructor == xs_gattclientcharacteristic_destructor)
		handle = ((CharacteristicChunk *)xsmcGetHostChunk(xsArg(1)))->handle;
	else if (destructor == xs_gattclientdescriptor_destructor)
		handle = ((DescriptorChunk *)xsmcGetHostChunk(xsArg(1)))->handle;
	else
		xsUnknownError("not characteristic or descriptor");
	if (destructor == xs_gattclientcharacteristic_destructor)
		status = sl_bt_gatt_read_characteristic_value(gc->conn, handle);
	else
		status = sl_bt_gatt_read_descriptor_value(gc->conn, handle);
	if (status)
		finish(gc, (int)status, 0);
}

void xs_gattclient_readValue(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	ValueRecord *value = gc->values;
	xsSlot tmp;

	if (!value)
		return;
	gc->values = value->next;
	xsmcSetArrayBuffer(xsResult, value->payload, value->byteLength);
	xsmcSetInteger(tmp, value->handle);
	xsmcSet(xsResult, xsID_handle, tmp);
	c_free(value);
}

void xs_gattclient_write(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	xsDestructor destructor = xsGetHostDestructor(xsArg(1));
	uint16_t handle;
	uint8_t withResponse = 1;
	void *data;
	xsUnsignedValue count;
	sl_status_t status;
	uint16_t sent = 0;

	gc->request = xsmcToReference(xsArg(0));
	clearOp(gc);
	if (destructor == xs_gattclientcharacteristic_destructor) {
		CharacteristicChunk *gcc = xsmcGetHostChunk(xsArg(1));
		xsSlot tmp;
		handle = gcc->handle;
		if ((gcc->properties & kPropWriteNoRsp) && (xsmcArgc > 3) && xsmcTest(xsArg(3)) && xsmcGet(tmp, xsArg(3), xsID_response))
			withResponse = xsmcTest(tmp);
	}
	else if (destructor == xs_gattclientdescriptor_destructor)
		handle = ((DescriptorChunk *)xsmcGetHostChunk(xsArg(1)))->handle;
	else
		xsUnknownError("not characteristic or descriptor");

	xsmcGetBufferReadable(xsArg(2), &data, &count);
	if (withResponse) {
		gc->op = kOpWrite;
		if (destructor == xs_gattclientdescriptor_destructor)
			status = sl_bt_gatt_write_descriptor_value(gc->conn, handle, count, data);
		else
			status = sl_bt_gatt_write_characteristic_value(gc->conn, handle, count, data);
		if (status)
			finish(gc, (int)status, 0);
	}
	else {
		status = sl_bt_gatt_write_characteristic_value_without_response(gc->conn, handle, count, data, &sent);
		finish(gc, (int)status, 0);
	}
}

void xs_gattclient_get_maximumWrite(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	uint16_t mtu = gc->mtu ? gc->mtu : kMtuMin;

	xsmcSetInteger(xsResult, (mtu > 3) ? (mtu - 3) : 0);
}

void xs_gattclient_store(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	xsDestructor destructor = xsGetHostDestructor(xsArg(0));
	uint8_t *result;
	uint16_t magic;
	uint16_t size;

	(void)gc;
	if (xs_gattclientservice_destructor == destructor) {
		magic = 0x7370;
		size = sizeof(ServiceChunk);
	}
	else if (xs_gattclientcharacteristic_destructor == destructor) {
		magic = 0x6863;
		size = sizeof(CharacteristicChunk);
	}
	else if (xs_gattclientdescriptor_destructor == destructor) {
		magic = 0x7364;
		size = sizeof(DescriptorChunk);
	}
	else
		xsUnknownError("unrecognized");
	result = xsmcSetArrayBuffer(xsResult, C_NULL, sizeof(magic) + size);
	*(uint16_t *)result = magic;
	c_memmove(result + sizeof(magic), xsmcGetHostChunk(xsArg(0)), size);
}

void xs_gattclient_restore(xsMachine *the)
{
	void *data;
	xsUnsignedValue count;
	uint16_t magic;
	uint16_t size;
	void *chunk;
	xsSlot prototype;

	xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	xsmcGetBufferReadable(xsArg(0), &data, &count);
	if (count <= sizeof(magic))
		xsUnknownError("bad data");
	magic = *(uint16_t *)data;
	if (0x7370 == magic) {
		size = sizeof(ServiceChunk);
		prototype = xsArg(1);
	}
	else if (0x6863 == magic) {
		size = sizeof(CharacteristicChunk);
		prototype = xsArg(2);
	}
	else if (0x7364 == magic) {
		size = sizeof(DescriptorChunk);
		prototype = xsArg(3);
	}
	else
		xsUnknownError("bad data");
	if (count != (sizeof(magic) + size))
		xsUnknownError("bad data");
	xsResult = xsNewHostInstance(prototype);
	chunk = xsmcSetHostChunk(xsResult, C_NULL, size);
	xsmcGetBufferReadable(xsArg(0), &data, &count);
	c_memmove(chunk, (uint8_t *)data + sizeof(magic), size);
}

void xs_gattclient_getCCCD(xsMachine *the)
{
	CharacteristicChunk *gcc = xsmcGetHostChunkValidate(xsArg(0), xs_gattclientcharacteristic_destructor);
	DescriptorChunk dsc;

	if (!gcc->cccd)
		return;
	c_memset(&dsc, 0, sizeof(dsc));
	dsc.handle = gcc->cccd;
	dsc.uuidLen = 2;
	dsc.uuid[0] = 0x02;
	dsc.uuid[1] = 0x29;
	xsResult = xsNewHostInstance(xsArg(1));
	xsmcSetHostChunk(xsResult, &dsc, sizeof(dsc));
}

void xs_gattclient_replyToPasskey(xsMachine *the)
{
	GATTClient gc = xsmcGetHostDataValidate(xsThis, (void *)&xsGATTClientHooks);
	const char *action = xsmcToString(xsArg(0));
	sl_status_t status = SL_STATUS_OK;

	if (0 == c_strcmp(action, "display"))
		return;
	if (0 == c_strcmp(action, "input")) {
		int32_t passkey = (xsmcArgc > 1) ? (int32_t)xsmcToInteger(xsArg(1)) : 0;
		status = sl_bt_sm_enter_passkey(gc->conn, passkey);
	}
	else if (0 == c_strcmp(action, "compareNumber")) {
		uint8_t accept = (xsmcArgc > 1) && xsmcToBoolean(xsArg(1));
		status = sl_bt_sm_passkey_confirm(gc->conn, accept);
	}
	else
		xsUnknownError("invalid action");
	if (status)
		xsUnknownError("failed");
}

void xs_gattclientservice_destructor(void *data)
{
	(void)data;
}

void xs_gattclientservice_get_uuid(xsMachine *the)
{
	ServiceChunk *svc = xsmcGetHostChunkValidate(xsThis, xs_gattclientservice_destructor);
	char buffer[37];

	formatUUID(svc->uuid, svc->uuidLen, buffer);
	xsmcSetString(xsResult, buffer);
}

void xs_gattclientcharacteristic_destructor(void *data)
{
	(void)data;
}

void xs_gattclientcharacteristic_get_uuid(xsMachine *the)
{
	CharacteristicChunk *gcc = xsmcGetHostChunkValidate(xsThis, xs_gattclientcharacteristic_destructor);
	char buffer[37];

	formatUUID(gcc->uuid, gcc->uuidLen, buffer);
	xsmcSetString(xsResult, buffer);
}

void xs_gattclientcharacteristic_get_handle(xsMachine *the)
{
	CharacteristicChunk *gcc = xsmcGetHostChunkValidate(xsThis, xs_gattclientcharacteristic_destructor);
	xsmcSetInteger(xsResult, gcc->handle);
}

void xs_gattclientcharacteristic_get_properties(xsMachine *the)
{
	CharacteristicChunk *gcc = xsmcGetHostChunkValidate(xsThis, xs_gattclientcharacteristic_destructor);
	xsmcSetInteger(xsResult, gcc->properties);
}

void xs_gattclientdescriptor_destructor(void *data)
{
	(void)data;
}

void xs_gattclientdescriptor_get_uuid(xsMachine *the)
{
	DescriptorChunk *dsc = xsmcGetHostChunkValidate(xsThis, xs_gattclientdescriptor_destructor);
	char buffer[37];

	formatUUID(dsc->uuid, dsc->uuidLen, buffer);
	xsmcSetString(xsResult, buffer);
}
