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
	Silicon Labs sl_bt peripheral. One GATT server, one connection.
	The stack is pumped by sl_bt_step on the run loop. Do not link this
	file with the central: each image supplies one sl_bt_on_event.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "sl_bluetooth.h"

#include <stdio.h>
#include <string.h>

#define kValueMax 244
#define kAdvMax 31
#define kAttErrorUnlikely 0x0e

#define kPropRead (1 << 1)
#define kPropWriteNoRsp (1 << 2)
#define kPropWrite (1 << 3)
#define kPropNotify (1 << 4)
#define kPropIndicate (1 << 5)
#define kPropAuthSign (1 << 6)
#define kPropReliable (1 << 7)
#define kPropReadEncrypted (1 << 9)
#define kPropReadAuthenticated (1 << 10)
#define kPropWriteEncrypted (1 << 12)
#define kPropWriteAuthenticated (1 << 13)
#define kPropSubscribeEncrypted (1 << 15)
#define kPropSubscribeAuthenticated (1 << 16)

typedef struct {
	uint8_t len;
	uint8_t bytes[16];
} UUIDRecord;

typedef struct {
	UUIDRecord uuid;
	uint16_t handle;
	uint16_t byteLength;
	uint8_t userManaged;
	uint8_t *bytes;
	xsSlot *onRead;
	xsSlot *onWrite;
} DescriptorRecord;

typedef struct {
	UUIDRecord uuid;
	uint16_t valueHandle;
	uint16_t byteLength;
	int properties;
	uint8_t userManaged;
	uint8_t notify;
	uint8_t indicate;
	uint8_t *bytes;
	xsSlot *onRead;
	xsSlot *onWrite;
	xsSlot *onSubscribe;
	xsSlot *onUnsubscribe;
	xsSlot *obj;
	int descriptorsLength;
	DescriptorRecord *descriptors;
} CharacteristicRecord;

typedef struct ServiceRecord {
	struct ServiceRecord *next;
	UUIDRecord uuid;
	uint16_t handle;
	int characteristicsLength;
	CharacteristicRecord characteristics[];
} ServiceRecord;

typedef struct ConnectionRecord {
	struct ConnectionRecord *next;
	struct ServerRecord *server;
	xsSlot *obj;
	uint8_t handle;
	uint16_t maximumWrite;
	uint8_t secured;
	uint8_t bonding;		// bonding handle of the peer when the connection opened
	char remoteAddress[24];
} ConnectionRecord;

typedef struct IndicationRecord {
	struct IndicationRecord *next;
	xsSlot *callback;
	uint8_t connection;
	uint16_t handle;
	uint16_t length;
	uint8_t data[];
} IndicationRecord;

typedef struct ServerRecord {
	xsMachine *the;
	xsSlot obj;
	ServiceRecord *services;
	xsSlot *onReady;
	xsSlot *onConnect;
	xsSlot *onDisconnect;
	xsSlot *onPasskey;
	xsSlot *onSecured;
	xsSlot *connectionPrototype;
	xsSlot *characteristicPrototype;
	ConnectionRecord *connections;
	IndicationRecord *indications;
	uint8_t *name;
	uint16_t nameLength;
	uint8_t *appearance;
	uint16_t appearanceLength;
	uint8_t *adv;
	uint16_t advLength;
	uint8_t *scanResponse;
	uint16_t scanResponseLength;
	uint8_t advSet;
	uint8_t haveSet;
	uint8_t advOn;
	uint8_t ready;
	uint8_t advertising;
	uint8_t secure;
	uint8_t authenticate;
	uint8_t bond;
	uint8_t display;
	uint8_t keyboard;
	uint8_t immediate;
	uint8_t indicating;
	uint8_t connectionCount;
	uint16_t mtu;
	uint16_t gapService;		// GATT database handle of the GAP service, 0 if none
} ServerRecord;

typedef struct ServerRecord *BLEServer;
typedef struct ConnectionRecord *BLEConnection;

static BLEServer gServer = C_NULL;
static uint8_t gBooted = 0;

static void freeService(ServiceRecord *service);
static void commitDatabase(BLEServer server);
static void ensureAdvertising(BLEServer server);
static void applySecurity(BLEServer server);
static void unlinkConnection(BLEConnection connection);

static void expand32(const uint8_t le[4], uint8_t out[16])
{
	uint8_t msb[16];
	int i;

	msb[0] = le[3];
	msb[1] = le[2];
	msb[2] = le[1];
	msb[3] = le[0];
	msb[4] = 0x00;
	msb[5] = 0x00;
	msb[6] = 0x10;
	msb[7] = 0x00;
	msb[8] = 0x80;
	msb[9] = 0x00;
	msb[10] = 0x00;
	msb[11] = 0x80;
	msb[12] = 0x5F;
	msb[13] = 0x9B;
	msb[14] = 0x34;
	msb[15] = 0xFB;
	for (i = 0; i < 16; i++)
		out[i] = msb[15 - i];
}

static void mapSecurity(int properties, uint16_t *property, uint16_t *security)
{
	*property = (uint16_t)(properties & 0xff);
	if (properties & kPropReliable)
		*property |= SL_BT_GATTDB_CHARACTERISTIC_RELIABLE_WRITE;
	*security = 0;
	if (properties & kPropReadAuthenticated)
		*security |= SL_BT_GATTDB_AUTHENTICATED_READ;
	else if (properties & kPropReadEncrypted)
		*security |= SL_BT_GATTDB_ENCRYPTED_READ;
	if (properties & kPropWriteAuthenticated)
		*security |= SL_BT_GATTDB_AUTHENTICATED_WRITE;
	else if (properties & kPropWriteEncrypted)
		*security |= SL_BT_GATTDB_ENCRYPTED_WRITE;
	if (properties & kPropSubscribeAuthenticated)
		*security |= SL_BT_GATTDB_AUTHENTICATED_NOTIFY;
	else if (properties & kPropSubscribeEncrypted)
		*security |= SL_BT_GATTDB_ENCRYPTED_NOTIFY;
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

static void hostFail(xsMachine *the, const char *message)
{
	xsBeginHost(the);
		xsUnknownError((char *)message);
	xsEndHost(the);
}

static void freeService(ServiceRecord *service)
{
	int i, j;

	if (!service)
		return;
	for (i = 0; i < service->characteristicsLength; i++) {
		CharacteristicRecord *gsc = &service->characteristics[i];
		if (gsc->bytes)
			c_free(gsc->bytes);
		if (!gsc->descriptors)
			continue;
		for (j = 0; j < gsc->descriptorsLength; j++) {
			if (gsc->descriptors[j].bytes)
				c_free(gsc->descriptors[j].bytes);
		}
		c_free(gsc->descriptors);
	}
	c_free(service);
}

static uint8_t *takeBytes(xsMachine *the, xsSlot *slot, uint16_t *length)
{
	void *data;
	xsUnsignedValue count;
	uint8_t *bytes;

	xsmcGetBufferReadable(*slot, &data, &count);
	if (count > kValueMax)
		xsRangeError("value too big");
	*length = (uint16_t)count;
	if (!count)
		return C_NULL;
	bytes = c_malloc(count);
	if (!bytes)
		xsUnknownError("no memory");
	c_memmove(bytes, data, count);
	return bytes;
}

static void replaceBuffer(uint8_t **slot, uint16_t *length, const void *data, uint16_t count)
{
	uint8_t *bytes = C_NULL;

	if (count) {
		bytes = c_malloc(count);
		if (!bytes)
			return;
		c_memmove(bytes, data, count);
	}
	if (*slot)
		c_free(*slot);
	*slot = bytes;
	*length = count;
}

static CharacteristicRecord *findCharacteristic(BLEServer server, uint16_t handle)
{
	ServiceRecord *service;
	int i;

	for (service = server->services; service; service = service->next) {
		for (i = 0; i < service->characteristicsLength; i++) {
			if (service->characteristics[i].valueHandle == handle)
				return &service->characteristics[i];
		}
	}
	return C_NULL;
}

static int findAttribute(BLEServer server, uint16_t handle, CharacteristicRecord **characteristic, DescriptorRecord **descriptor)
{
	ServiceRecord *service;
	int i, j;

	*characteristic = C_NULL;
	*descriptor = C_NULL;
	for (service = server->services; service; service = service->next) {
		for (i = 0; i < service->characteristicsLength; i++) {
			CharacteristicRecord *gsc = &service->characteristics[i];
			if (gsc->valueHandle == handle) {
				*characteristic = gsc;
				return 1;
			}
			for (j = 0; j < gsc->descriptorsLength; j++) {
				if (gsc->descriptors[j].handle == handle) {
					*characteristic = gsc;
					*descriptor = &gsc->descriptors[j];
					return 1;
				}
			}
		}
	}
	return 0;
}

static BLEConnection findConnection(BLEServer server, uint8_t handle)
{
	BLEConnection connection;

	for (connection = server->connections; connection; connection = connection->next) {
		if (connection->handle == handle)
			return connection;
	}
	return C_NULL;
}

static void unlinkConnection(BLEConnection connection)
{
	BLEServer server = connection->server;
	BLEConnection walker;

	if (!server)
		return;
	if (connection == server->connections)
		server->connections = connection->next;
	else {
		for (walker = server->connections; walker; walker = walker->next) {
			if (walker->next == connection) {
				walker->next = connection->next;
				break;
			}
		}
	}
	if (server->connectionCount)
		server->connectionCount -= 1;
	connection->server = C_NULL;
}

static sl_status_t addOneCharacteristic(uint16_t session, uint16_t service, CharacteristicRecord *gsc)
{
	uint16_t property, security;
	uint8_t valueType;
	const uint8_t *value;
	size_t valueLen;
	uint16_t maxlen;
	uint8_t expanded[16];
	sl_status_t status;
	int j;

	mapSecurity(gsc->properties, &property, &security);
	if (gsc->userManaged) {
		valueType = sl_bt_gattdb_user_managed_value;
		value = C_NULL;
		valueLen = 0;
		maxlen = 0;
	}
	else {
		valueType = sl_bt_gattdb_variable_length_value;
		value = gsc->bytes;
		valueLen = gsc->byteLength;
		maxlen = gsc->byteLength ? gsc->byteLength : 1;
	}

	if (2 == gsc->uuid.len) {
		sl_bt_uuid_16_t uuid;
		uuid.data[0] = gsc->uuid.bytes[0];
		uuid.data[1] = gsc->uuid.bytes[1];
		status = sl_bt_gattdb_add_uuid16_characteristic(session, service, property, security, 0, uuid, valueType, maxlen, valueLen, value, &gsc->valueHandle);
	}
	else {
		uuid_128 uuid;
		if (4 == gsc->uuid.len)
			expand32(gsc->uuid.bytes, expanded);
		else
			c_memmove(expanded, gsc->uuid.bytes, 16);
		c_memmove(uuid.data, expanded, 16);
		status = sl_bt_gattdb_add_uuid128_characteristic(session, service, property, security, 0, uuid, valueType, maxlen, valueLen, value, &gsc->valueHandle);
	}
	if (status)
		return status;

	for (j = 0; j < gsc->descriptorsLength; j++) {
		DescriptorRecord *gsd = &gsc->descriptors[j];
		uint16_t dProperty = 0;
		uint8_t dType;
		const uint8_t *dValue;
		size_t dLen;
		uint16_t dMax;

		if (!gsd->userManaged || gsd->onRead)
			dProperty |= SL_BT_GATTDB_DESCRIPTOR_READ;
		if (gsd->userManaged && gsd->onWrite)
			dProperty |= SL_BT_GATTDB_DESCRIPTOR_WRITE;
		if (gsd->userManaged) {
			dType = sl_bt_gattdb_user_managed_value;
			dValue = C_NULL;
			dLen = 0;
			dMax = 0;
		}
		else {
			dType = sl_bt_gattdb_variable_length_value;
			dValue = gsd->bytes;
			dLen = gsd->byteLength;
			dMax = gsd->byteLength ? gsd->byteLength : 1;
		}
		if (2 == gsd->uuid.len) {
			sl_bt_uuid_16_t uuid;
			uuid.data[0] = gsd->uuid.bytes[0];
			uuid.data[1] = gsd->uuid.bytes[1];
			status = sl_bt_gattdb_add_uuid16_descriptor(session, gsc->valueHandle, dProperty, 0, uuid, dType, dMax, dLen, dValue, &gsd->handle);
		}
		else {
			uuid_128 uuid;
			if (4 == gsd->uuid.len)
				expand32(gsd->uuid.bytes, expanded);
			else
				c_memmove(expanded, gsd->uuid.bytes, 16);
			c_memmove(uuid.data, expanded, 16);
			status = sl_bt_gattdb_add_uuid128_descriptor(session, gsc->valueHandle, dProperty, 0, uuid, dType, dMax, dLen, dValue, &gsd->handle);
		}
		if (status)
			return status;
	}
	return SL_STATUS_OK;
}

static sl_status_t addOneService(uint16_t session, ServiceRecord *service)
{
	uint16_t handle;
	sl_status_t status;
	int i;

	if (4 == service->uuid.len) {
		uint8_t expanded[16];
		expand32(service->uuid.bytes, expanded);
		status = sl_bt_gattdb_add_service(session, sl_bt_gattdb_primary_service, 0, sizeof(expanded), expanded, &handle);
	}
	else
		status = sl_bt_gattdb_add_service(session, sl_bt_gattdb_primary_service, 0, service->uuid.len, service->uuid.bytes, &handle);
	if (status)
		return status;
	service->handle = handle;
	for (i = 0; i < service->characteristicsLength; i++) {
		status = addOneCharacteristic(session, handle, &service->characteristics[i]);
		if (status)
			return status;
	}
	return sl_bt_gattdb_start_service(session, handle);
}

static sl_status_t addGapService(uint16_t session, BLEServer server)
{
	static const uint8_t gapUUID[] = {0x00, 0x18};
	static const uint8_t unknownAppearance[2] = {0x00, 0x00};
	uint16_t service, handle;
	sl_bt_uuid_16_t uuid;
	sl_status_t status;

	// Always first in the database. The GAP service is mandatory, and the stack refuses descriptors (SL_STATUS_INVALID_PARAMETER)
	// on a characteristic declared at handle 2, which is where an application's first characteristic lands without it.
	status = sl_bt_gattdb_add_service(session, sl_bt_gattdb_primary_service, 0, sizeof(gapUUID), gapUUID, &service);
	if (status)
		return status;
	server->gapService = service;

	uuid.data[0] = 0x00;
	uuid.data[1] = 0x2a;
	status = sl_bt_gattdb_add_uuid16_characteristic(session, service, SL_BT_GATTDB_CHARACTERISTIC_READ, 0, 0, uuid,
		sl_bt_gattdb_variable_length_value, server->nameLength ? server->nameLength : 1,
		server->nameLength, server->name, &handle);
	if (status)
		return status;

	uuid.data[0] = 0x01;
	uuid.data[1] = 0x2a;
	status = sl_bt_gattdb_add_uuid16_characteristic(session, service, SL_BT_GATTDB_CHARACTERISTIC_READ, 0, 0, uuid,
		sl_bt_gattdb_variable_length_value, 2, 2, (server->appearance && (2 == server->appearanceLength)) ? server->appearance : unknownAppearance, &handle);
	if (status)
		return status;

	return sl_bt_gattdb_start_service(session, service);
}

static void commitDatabase(BLEServer server)
{
	uint16_t session;
	uint16_t mtuOut;
	sl_status_t status;
	ServiceRecord *service;

	status = sl_bt_gattdb_new_session(&session);
	if (status) {
		hostFail(server->the, "bluetooth init failed");
		return;
	}
	status = addGapService(session, server);
	for (service = server->services; (SL_STATUS_OK == status) && service; service = service->next)
		status = addOneService(session, service);
	if (SL_STATUS_OK == status)
		status = sl_bt_gattdb_commit(session);
	else
		sl_bt_gattdb_abort(session);
	if (status) {
		hostFail(server->the, "bluetooth init failed");
		return;
	}

	server->ready = 1;
	if (server->mtu) {
		uint16_t mtu = server->mtu;
		if (mtu > 247)
			mtu = 247;
		if (mtu < 23)
			mtu = 23;
		sl_bt_gatt_set_max_mtu(mtu, &mtuOut);
	}
	applySecurity(server);

	if (server->onReady) {
		xsBeginHost(server->the);
			xsCallFunction0(xsReference(server->onReady), server->obj);
		xsEndHost(server->the);
	}
	ensureAdvertising(server);
}

static void applySecurity(BLEServer server)
{
	uint8_t flags;

	if (!server->secure)
		return;
	flags = SL_BT_SM_CONFIGURATION_SC_ONLY;
	if (server->authenticate)
		flags |= SL_BT_SM_CONFIGURATION_MITM_REQUIRED;
	if (server->bond)
		flags |= SL_BT_SM_CONFIGURATION_BONDING_REQUIRED;
	if (SL_STATUS_OK != sl_bt_sm_configure(flags, ioCapability(server->keyboard, server->display)))
		return;
	if (server->bond)
		sl_bt_sm_set_bondable_mode(1);
}

static void ensureAdvertising(BLEServer server)
{
	sl_status_t status;

	if (!server->advertising || !server->ready || !gBooted)
		return;
	if (server->connectionCount)
		return;
	if (!server->haveSet) {
		status = sl_bt_advertiser_create_set(&server->advSet);
		if (status)
			return;
		server->haveSet = 1;
	}
	if (server->advOn) {
		sl_bt_advertiser_stop(server->advSet);
		server->advOn = 0;
	}
	if (server->adv && server->advLength) {
		status = sl_bt_legacy_advertiser_set_data(server->advSet, sl_bt_advertiser_advertising_data_packet, server->advLength, server->adv);
		if (status)
			return;
	}
	if (server->scanResponse && server->scanResponseLength) {
		status = sl_bt_legacy_advertiser_set_data(server->advSet, sl_bt_advertiser_scan_response_packet, server->scanResponseLength, server->scanResponse);
		if (status)
			return;
	}
	status = sl_bt_legacy_advertiser_start(server->advSet, sl_bt_legacy_advertiser_connectable);
	if (SL_STATUS_OK == status)
		server->advOn = 1;
}

static void sendNextIndication(BLEServer server, int fromEvent);

static void formatAddress(char *out, size_t size, bd_addr address, uint8_t type)
{
	snprintf(out, size, "%02X:%02X:%02X:%02X:%02X:%02X/%02X",
		address.addr[5], address.addr[4], address.addr[3],
		address.addr[2], address.addr[1], address.addr[0], type);
}

static void completeIndication(BLEServer server, int error, int fromEvent)
{
	IndicationRecord *note;
	xsSlot *callback;

	note = server->indications;
	if (!note)
		return;
	server->indications = note->next;
	server->indicating = 0;
	callback = note->callback;
	if (callback) {
		if (fromEvent) {
			xsBeginHost(server->the);
				xsmcSetInteger(xsResult, error);
				xsCallFunction1(xsReference(callback), xsGlobal, xsResult);
			xsEndHost(server->the);
		}
		else {
			xsMachine *the = server->the;
			xsmcSetInteger(xsResult, error);
			xsCallFunction1(xsReference(callback), xsGlobal, xsResult);
		}
	}
	c_free(note);
	sendNextIndication(server, fromEvent);
}

static void sendNextIndication(BLEServer server, int fromEvent)
{
	IndicationRecord *note;
	sl_status_t status;

	note = server->indications;
	if (!note || server->indicating)
		return;
	status = sl_bt_gatt_server_send_indication(note->connection, note->handle, note->length, note->data);
	if (status)
		completeIndication(server, (int)status, fromEvent);
	else
		server->indicating = 1;
}

static void deliverSecured(BLEServer server, uint8_t handle, uint8_t encrypted, uint8_t authenticated, uint8_t bonded)
{
	BLEConnection connection;

	connection = findConnection(server, handle);
	if (!connection || connection->secured)
		return;
	connection->secured = 1;
	if (!server->onSecured)
		return;
	xsBeginHost(server->the);
		xsSlot tmp;
		xsmcSetNewObject(xsResult);
		xsmcSetBoolean(tmp, encrypted);
		xsmcSet(xsResult, xsID_encrypted, tmp);
		xsmcSetBoolean(tmp, authenticated);
		xsmcSet(xsResult, xsID_authenticated, tmp);
		xsmcSetBoolean(tmp, bonded);
		xsmcSet(xsResult, xsID_bonded, tmp);
		xsmcSetInteger(tmp, 16 * 8);	// bits
		xsmcSet(xsResult, xsID_keySize, tmp);
		xsCallFunction2(xsReference(server->onSecured), server->obj, xsReference(connection->obj), xsResult);
	xsEndHost(server->the);
}

static void callRead(xsMachine *the, xsSlot *callback, xsSlot *receiver, xsSlot *connection, uint16_t offset, uint8_t *error, const uint8_t **data, uint16_t *length)
{
	void *buffer;
	xsUnsignedValue count;

	*error = 0;
	*data = C_NULL;
	*length = 0;
	xsTry {
		xsResult = xsCallFunction1(xsReference(callback), receiver ? xsReference(receiver) : xsGlobal, xsReference(connection));
		xsmcGetBufferReadable(xsResult, &buffer, &count);
		if (offset >= count)
			count = 0;
		else {
			buffer = (uint8_t *)buffer + offset;
			count -= offset;
		}
		*data = buffer;
		*length = (uint16_t)count;
	}
	xsCatch {
		*error = kAttErrorUnlikely;
	}
}

static void callWrite(xsMachine *the, xsSlot *callback, xsSlot *receiver, xsSlot *connection, const uint8_t *data, uint16_t length, uint8_t *error)
{
	*error = 0;
	xsTry {
		xsmcSetArrayBuffer(xsResult, (void *)data, length);
		xsCallFunction2(xsReference(callback), receiver ? xsReference(receiver) : xsGlobal, xsResult, xsReference(connection));
	}
	xsCatch {
		*error = kAttErrorUnlikely;
	}
}

static void onUserRead(BLEServer server, sl_bt_evt_gatt_server_user_read_request_t *event)
{
	CharacteristicRecord *gsc = C_NULL;
	DescriptorRecord *gsd = C_NULL;
	BLEConnection connection;
	uint16_t sent = 0;
	uint8_t error = kAttErrorUnlikely;
	const uint8_t *data = C_NULL;
	uint16_t length = 0;

	connection = findConnection(server, event->connection);
	if (!connection || !findAttribute(server, event->characteristic, &gsc, &gsd)) {
		sl_bt_gatt_server_send_user_read_response(event->connection, event->characteristic, kAttErrorUnlikely, 0, C_NULL, &sent);
		return;
	}
	if (gsd) {
		if (!gsd->userManaged) {
			sl_bt_gatt_server_send_user_read_response(event->connection, event->characteristic, kAttErrorUnlikely, 0, C_NULL, &sent);
			return;
		}
		xsBeginHost(server->the);
			callRead(the, gsd->onRead, C_NULL, connection->obj, event->offset, &error, &data, &length);
			sl_bt_gatt_server_send_user_read_response(event->connection, event->characteristic, error, error ? 0 : length, error ? C_NULL : data, &sent);
		xsEndHost(server->the);
		return;
	}
	if (!gsc->userManaged) {
		sl_bt_gatt_server_send_user_read_response(event->connection, event->characteristic, kAttErrorUnlikely, 0, C_NULL, &sent);
		return;
	}
	xsBeginHost(server->the);
		callRead(the, gsc->onRead, gsc->obj, connection->obj, event->offset, &error, &data, &length);
		sl_bt_gatt_server_send_user_read_response(event->connection, event->characteristic, error, error ? 0 : length, error ? C_NULL : data, &sent);
	xsEndHost(server->the);
}

static void onUserWrite(BLEServer server, sl_bt_evt_gatt_server_user_write_request_t *event)
{
	CharacteristicRecord *gsc = C_NULL;
	DescriptorRecord *gsd = C_NULL;
	BLEConnection connection;
	uint8_t error = 0;
	xsSlot *callback = C_NULL;
	xsSlot *receiver = C_NULL;
	int respond = 0;
	int prepare = 0;

	if (sl_bt_gatt_execute_write_request == event->att_opcode) {
		sl_bt_gatt_server_send_user_write_response(event->connection, event->characteristic, 0);
		return;
	}
	if (sl_bt_gatt_write_request == event->att_opcode)
		respond = 1;
	else if (sl_bt_gatt_prepare_write_request == event->att_opcode)
		prepare = 1;
	else if (sl_bt_gatt_write_command != event->att_opcode)
		return;

	connection = findConnection(server, event->connection);
	if (!connection || !findAttribute(server, event->characteristic, &gsc, &gsd)) {
		error = kAttErrorUnlikely;
	}
	else if (gsd && gsd->userManaged && gsd->onWrite) {
		callback = gsd->onWrite;
	}
	else if (gsc && gsc->userManaged && gsc->onWrite) {
		callback = gsc->onWrite;
		receiver = gsc->obj;
	}

	if (callback) {
		xsBeginHost(server->the);
			callWrite(the, callback, receiver, connection->obj, event->value.data, event->value.len, &error);
			if (respond)
				sl_bt_gatt_server_send_user_write_response(event->connection, event->characteristic, error);
			else if (prepare)
				sl_bt_gatt_server_send_user_prepare_write_response(event->connection, event->characteristic, error, event->offset, error ? 0 : event->value.len, error ? C_NULL : event->value.data);
		xsEndHost(server->the);
		return;
	}
	if (respond)
		sl_bt_gatt_server_send_user_write_response(event->connection, event->characteristic, error ? error : kAttErrorUnlikely);
	else if (prepare)
		sl_bt_gatt_server_send_user_prepare_write_response(event->connection, event->characteristic, kAttErrorUnlikely, event->offset, 0, C_NULL);
}

static void onCharacteristicStatus(BLEServer server, sl_bt_evt_gatt_server_characteristic_status_t *event)
{
	CharacteristicRecord *gsc;
	BLEConnection connection;
	uint8_t enable, enabled;

	if (event->status_flags & sl_bt_gatt_server_confirmation)
		completeIndication(server, 0, 1);
	if (!(event->status_flags & sl_bt_gatt_server_client_config))
		return;
	gsc = findCharacteristic(server, event->characteristic);
	connection = findConnection(server, event->connection);
	if (!gsc || !connection)
		return;
	enabled = gsc->notify || gsc->indicate;
	gsc->notify = (event->client_config_flags & sl_bt_gatt_server_notification) ? 1 : 0;
	gsc->indicate = (event->client_config_flags & sl_bt_gatt_server_indication) ? 1 : 0;
	enable = gsc->notify || gsc->indicate;
	if (enable == enabled)		// unchanged: for a bonded client, the stack restores the configuration when the connection opens, then the client writes it again
		return;
	if (enable && gsc->onSubscribe) {
		xsBeginHost(server->the);
			xsCallFunction1(xsReference(gsc->onSubscribe), xsReference(gsc->obj), xsReference(connection->obj));
		xsEndHost(server->the);
	}
	else if (!enable && gsc->onUnsubscribe) {
		xsBeginHost(server->the);
			xsCallFunction1(xsReference(gsc->onUnsubscribe), xsReference(gsc->obj), xsReference(connection->obj));
		xsEndHost(server->the);
	}
}

// The connection is ending, so its subscriptions end. With callback, onUnsubscribe is invoked for each, as NimBLE does before it reports the disconnect.
// One connection at a time (no advertising while connected), so the characteristic's notify and indicate are the connection's.
static void endSubscriptions(BLEServer server, uint8_t handle, uint8_t callback)
{
	ServiceRecord *service;
	int i;

	for (service = server->services; service; service = service->next) {
		for (i = 0; i < service->characteristicsLength; i++) {
			CharacteristicRecord *gsc = &service->characteristics[i];
			BLEConnection connection;

			if (!gsc->notify && !gsc->indicate)
				continue;
			gsc->notify = 0;
			gsc->indicate = 0;
			if (!callback || !gsc->onUnsubscribe)
				continue;
			connection = findConnection(server, handle);		// a callback may have closed it
			if (!connection)
				continue;
			xsBeginHost(server->the);
				xsCallFunction1(xsReference(gsc->onUnsubscribe), xsReference(gsc->obj), xsReference(connection->obj));
			xsEndHost(server->the);
			if (server != gServer)		// a callback closed the server
				return;
		}
	}
}

static void onOpened(BLEServer server, sl_bt_evt_connection_opened_t *event)
{
	BLEConnection connection;

	server->advOn = 0;
	xsBeginHost(server->the);
		xsResult = xsNewHostInstance(xsReference(server->connectionPrototype));
		connection = c_calloc(1, sizeof(ConnectionRecord));
		if (!connection)
			xsUnknownError("no memory");
		connection->next = server->connections;
		connection->server = server;
		connection->obj = xsmcToReference(xsResult);
		connection->handle = event->connection;
		connection->maximumWrite = 20;
		connection->bonding = event->bonding;
		formatAddress(connection->remoteAddress, sizeof(connection->remoteAddress), event->address, event->address_type);
		xsmcSetHostData(xsResult, connection);
		server->connections = connection;
		server->connectionCount += 1;
		if (server->onConnect)
			xsCallFunction1(xsReference(server->onConnect), server->obj, xsResult);
	xsEndHost(server->the);

	if (server->secure && server->immediate)
		sl_bt_sm_increase_security(event->connection);
}

static void onClosed(BLEServer server, sl_bt_evt_connection_closed_t *event)
{
	BLEConnection connection;

	if (SL_STATUS_BT_CTRL_ADVERTISING_TIMEOUT == event->reason) {
		server->advOn = 0;
		ensureAdvertising(server);
		return;
	}
	connection = findConnection(server, event->connection);
	if (!connection) {
		ensureAdvertising(server);
		return;
	}
	endSubscriptions(server, event->connection, 1);
	if (server != gServer)		// a callback closed the server
		return;
	connection = findConnection(server, event->connection);		// a callback may have closed the connection
	if (connection && server->onDisconnect) {
		xsBeginHost(server->the);
			xsCallFunction1(xsReference(server->onDisconnect), server->obj, xsReference(connection->obj));
		xsEndHost(server->the);

		// onDisconnect may have called connection.close(), which unlinks and frees the record
		connection = findConnection(server, event->connection);
	}
	if (connection) {
		unlinkConnection(connection);
		xsBeginHost(server->the);
			// connection->obj is the instance. xsmcSetHostData needs a slot that references it.
			the->scratch = xsReference(connection->obj);
			xsmcSetHostData(the->scratch, C_NULL);
			xsmcSetHostDestructor(the->scratch, C_NULL);
		xsEndHost(server->the);
		c_free(connection);
	}
	ensureAdvertising(server);
}

void sl_bt_on_event(sl_bt_msg_t *evt)
{
	uint32_t id = SL_BT_MSG_ID(evt->header);
	BLEServer server = gServer;

	if (sl_bt_evt_system_boot_id == id) {
		gBooted = 1;
		if (server)
			commitDatabase(server);
		return;
	}
	if (!server)
		return;

	switch (id) {
		case sl_bt_evt_connection_opened_id:
			onOpened(server, &evt->data.evt_connection_opened);
			break;
		case sl_bt_evt_connection_closed_id:
			onClosed(server, &evt->data.evt_connection_closed);
			break;
		case sl_bt_evt_gatt_mtu_exchanged_id: {
			BLEConnection connection = findConnection(server, evt->data.evt_gatt_mtu_exchanged.connection);
			if (connection && (evt->data.evt_gatt_mtu_exchanged.mtu >= 3))
				connection->maximumWrite = evt->data.evt_gatt_mtu_exchanged.mtu - 3;
			} break;
		case sl_bt_evt_gatt_server_user_read_request_id:
			onUserRead(server, &evt->data.evt_gatt_server_user_read_request);
			break;
		case sl_bt_evt_gatt_server_user_write_request_id:
			onUserWrite(server, &evt->data.evt_gatt_server_user_write_request);
			break;
		case sl_bt_evt_gatt_server_characteristic_status_id:
			onCharacteristicStatus(server, &evt->data.evt_gatt_server_characteristic_status);
			break;
		case sl_bt_evt_gatt_server_indication_timeout_id:
			completeIndication(server, (int)SL_STATUS_TIMEOUT, 1);
			break;
		case sl_bt_evt_sm_passkey_display_id:
			if (server->onPasskey) {
				BLEConnection connection = findConnection(server, evt->data.evt_sm_passkey_display.connection);
				if (connection) {
					xsBeginHost(server->the);
						xsmcVars(2);
						xsmcSetStringX(xsVar(0), "display");
						xsmcSetInteger(xsVar(1), (xsIntegerValue)evt->data.evt_sm_passkey_display.passkey);
						xsCallFunction3(xsReference(server->onPasskey), server->obj, xsReference(connection->obj), xsVar(0), xsVar(1));
					xsEndHost(server->the);
				}
			}
			break;
		case sl_bt_evt_sm_passkey_request_id:
			if (server->onPasskey) {
				BLEConnection connection = findConnection(server, evt->data.evt_sm_passkey_request.connection);
				if (connection) {
					xsBeginHost(server->the);
						xsmcVars(2);
						xsmcSetStringX(xsVar(0), "input");
						xsmcSetUndefined(xsVar(1));
						xsCallFunction3(xsReference(server->onPasskey), server->obj, xsReference(connection->obj), xsVar(0), xsVar(1));
					xsEndHost(server->the);
				}
			}
			break;
		case sl_bt_evt_sm_confirm_passkey_id:
			if (server->onPasskey) {
				BLEConnection connection = findConnection(server, evt->data.evt_sm_confirm_passkey.connection);
				if (connection) {
					xsBeginHost(server->the);
						xsmcVars(2);
						xsmcSetStringX(xsVar(0), "compareNumber");
						xsmcSetInteger(xsVar(1), (xsIntegerValue)evt->data.evt_sm_confirm_passkey.passkey);
						xsCallFunction3(xsReference(server->onPasskey), server->obj, xsReference(connection->obj), xsVar(0), xsVar(1));
					xsEndHost(server->the);
				}
			}
			break;
		case sl_bt_evt_sm_bonded_id: {
			sl_bt_evt_sm_bonded_t *bonded = &evt->data.evt_sm_bonded;
			deliverSecured(server, bonded->connection,
				bonded->security_mode >= sl_bt_connection_mode1_level2,
				bonded->security_mode >= sl_bt_connection_mode1_level3,
				bonded->bonding != SL_BT_INVALID_BONDING_HANDLE);
			} break;
		case sl_bt_evt_connection_parameters_id: {
			// a bonded peer re-encrypts with the stored keys: no sm_bonded event. Pairing reports from sm_bonded, which follows this event.
			sl_bt_evt_connection_parameters_t *parameters = &evt->data.evt_connection_parameters;
			BLEConnection connection = findConnection(server, parameters->connection);
			if (connection && (SL_BT_INVALID_BONDING_HANDLE != connection->bonding) && (parameters->security_mode >= sl_bt_connection_mode1_level2))
				deliverSecured(server, parameters->connection, 1, parameters->security_mode >= sl_bt_connection_mode1_level3, 1);
			} break;
		case sl_bt_evt_sm_bonding_failed_id:
			if (server->secure)
				sl_bt_connection_close(evt->data.evt_sm_bonding_failed.connection);
			break;
		default:
			break;
	}
}

static void xs_gattserver_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	BLEServer server = it;
	ServiceRecord *service;
	BLEConnection connection;
	IndicationRecord *note;
	int i, j;

	if (server->onReady)
		(*markRoot)(the, server->onReady);
	if (server->onConnect)
		(*markRoot)(the, server->onConnect);
	if (server->onDisconnect)
		(*markRoot)(the, server->onDisconnect);
	if (server->onPasskey)
		(*markRoot)(the, server->onPasskey);
	if (server->onSecured)
		(*markRoot)(the, server->onSecured);
	(*markRoot)(the, server->connectionPrototype);
	(*markRoot)(the, server->characteristicPrototype);

	for (service = server->services; service; service = service->next) {
		for (i = 0; i < service->characteristicsLength; i++) {
			CharacteristicRecord *gsc = &service->characteristics[i];
			if (gsc->userManaged) {
				if (gsc->onRead)
					(*markRoot)(the, gsc->onRead);
				if (gsc->onWrite)
					(*markRoot)(the, gsc->onWrite);
				if (gsc->onSubscribe)
					(*markRoot)(the, gsc->onSubscribe);
				if (gsc->onUnsubscribe)
					(*markRoot)(the, gsc->onUnsubscribe);
				if (gsc->obj)
					(*markRoot)(the, gsc->obj);
			}
			for (j = 0; j < gsc->descriptorsLength; j++) {
				DescriptorRecord *gsd = &gsc->descriptors[j];
				if (!gsd->userManaged)
					continue;
				if (gsd->onRead)
					(*markRoot)(the, gsd->onRead);
				if (gsd->onWrite)
					(*markRoot)(the, gsd->onWrite);
			}
		}
	}
	for (connection = server->connections; connection; connection = connection->next)
		(*markRoot)(the, connection->obj);
	for (note = server->indications; note; note = note->next) {
		if (note->callback)
			(*markRoot)(the, note->callback);
	}
}

/* Remove this server's services from the GATT database, so a GATTServer
   created later does not find them. commitDatabase only adds. */
static void removeDatabase(BLEServer server)
{
	ServiceRecord *service;
	uint16_t session;
	sl_status_t status;

	if (!server->ready)
		return;
	if (sl_bt_gattdb_new_session(&session))
		return;
	status = SL_STATUS_OK;
	if (server->gapService)
		status = sl_bt_gattdb_remove_service(session, server->gapService);
	for (service = server->services; (SL_STATUS_OK == status) && service; service = service->next) {
		if (service->handle)
			status = sl_bt_gattdb_remove_service(session, service->handle);
	}
	if (SL_STATUS_OK == status)
		sl_bt_gattdb_commit(session);
	else
		sl_bt_gattdb_abort(session);
	server->ready = 0;
}

void xs_gattserver_destructor(void *data);

static const xsHostHooks xsBLEServerHooks = {
	xs_gattserver_destructor,
	xs_gattserver_mark,
	C_NULL
};

void xs_gattserver_destructor(void *data)
{
	BLEServer server = data;
	BLEConnection connection;
	IndicationRecord *note;

	if (!server)
		return;
	if (gServer == server)
		gServer = C_NULL;

	// a new GATTServer creates its own advertising set
	if (server->haveSet) {
		sl_bt_advertiser_stop(server->advSet);
		sl_bt_advertiser_delete_set(server->advSet);
		server->haveSet = 0;
	}

	// end the connections. close() has already detached and freed them; at machine teardown the connection instances' destructors free the records.
	for (connection = server->connections; connection; connection = connection->next) {
		sl_bt_connection_close(connection->handle);
		connection->server = C_NULL;
	}
	server->connections = C_NULL;
	server->connectionCount = 0;

	removeDatabase(server);
	while (server->services) {
		ServiceRecord *next = server->services->next;
		freeService(server->services);
		server->services = next;
	}
	while (server->indications) {
		note = server->indications;
		server->indications = note->next;
		c_free(note);
	}
	if (server->name)
		c_free(server->name);
	if (server->appearance)
		c_free(server->appearance);
	if (server->adv)
		c_free(server->adv);
	if (server->scanResponse)
		c_free(server->scanResponse);
	c_free(server);
}

static void deferredCommit(void *the, void *refcon, uint8_t *message, uint16_t messageLength)
{
	BLEServer server = refcon;

	if ((server == gServer) && !server->ready)		// not closed in the meantime
		commitDatabase(server);
}

void xs_gattserver_build(xsMachine *the)
{
	BLEServer server;
	uint8_t secure = 0, authenticate = 0, immediate = 0, bond = 0, display = 0, keyboard = 0;
	int mtu = 0;
	xsSlot tmp;

	if (gServer)
		xsUnknownError("only one");
	if (SL_STATUS_OK != gecko2_bt_ensure())
		xsUnknownError("bluetooth init failed");

	xsmcVars(2);
	if (xsmcGet(xsVar(0), xsArg(0), xsID_security)) {
		xsmcGet(xsVar(1), xsVar(0), xsID_authenticate);
		authenticate = xsmcTest(xsVar(1));
		xsmcGet(xsVar(1), xsVar(0), xsID_immediate);
		immediate = xsmcTest(xsVar(1));
		xsmcGet(xsVar(1), xsVar(0), xsID_bond);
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

	builtinInitializeTarget(the);
	if (xsmcGet(tmp, xsArg(0), xsID_mtu)) {
		mtu = xsmcToInteger(tmp);
		if (mtu > 247)
			mtu = 247;
		else if (mtu < 23)
			mtu = 23;
	}

	server = c_calloc(1, sizeof(ServerRecord));
	if (!server)
		xsRangeError("no memory");
	xsmcSetHostData(xsThis, server);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsBLEServerHooks);
	server->obj = xsThis;
	server->the = the;
	xsRemember(server->obj);
	server->onReady = builtinGetCallback(the, xsID_onReady);
	server->onConnect = builtinGetCallback(the, xsID_onConnect);
	server->onDisconnect = builtinGetCallback(the, xsID_onDisconnect);
	server->onPasskey = builtinGetCallback(the, xsID_onPasskey);
	server->onSecured = builtinGetCallback(the, xsID_onSecured);
	server->connectionPrototype = xsmcToReference(xsArg(1));
	server->characteristicPrototype = xsmcToReference(xsArg(2));
	server->mtu = (uint16_t)mtu;
	server->secure = secure;
	server->authenticate = authenticate;
	server->bond = bond;
	server->display = display;
	server->keyboard = keyboard;
	server->immediate = immediate;
	gServer = server;

	// The constructor adds services after build returns. When the stack has
	// already booted (a GATTServer created later, or re-opened), commit on the
	// next turn, as the boot event does for the first one.
	if (gBooted)
		modMessagePostToMachine(the, C_NULL, 0, deferredCommit, server);
}

void xs_gattserver_close(xsMachine *the)
{
	BLEServer server = xsmcGetHostData(xsThis);
	if (server && xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks)) {
		BLEConnection connection;
		ServiceRecord *service;
		int i;

		/* Detach the instances the records reference, so none keeps host data
		   that is freed here or a connection handle the stack may reuse. */
		xsmcVars(1);
		while ((connection = server->connections)) {
			server->connections = connection->next;
			sl_bt_connection_close(connection->handle);
			xsVar(0) = xsReference(connection->obj);
			xsmcSetHostData(xsVar(0), C_NULL);
			xsmcSetHostDestructor(xsVar(0), C_NULL);
			c_free(connection);
		}
		server->connectionCount = 0;
		for (service = server->services; service; service = service->next) {
			for (i = 0; i < service->characteristicsLength; i++) {
				CharacteristicRecord *gsc = &service->characteristics[i];
				if (gsc->obj) {
					xsVar(0) = xsReference(gsc->obj);
					xsmcSetHostData(xsVar(0), C_NULL);
					xsmcSetHostDestructor(xsVar(0), C_NULL);
				}
			}
		}

		xsForget(server->obj);
		xs_gattserver_destructor(server);
		xsmcSetHostData(xsThis, C_NULL);
		xsmcSetHostDestructor(xsThis, C_NULL);
	}
}

void xs_gattserver_configure(xsMachine *the)
{
	BLEServer server = xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks);
	void *data;
	xsUnsignedValue count;

	if (server->ready)
		return;
	if (xsmcTest(xsArg(0))) {
		xsmcGetBufferReadable(xsArg(0), &data, &count);
		replaceBuffer(&server->name, &server->nameLength, data, (uint16_t)count);
		if (count && !server->name)
			xsUnknownError("no memory");
	}
	if (xsmcTest(xsArg(1))) {
		xsmcGetBufferReadable(xsArg(1), &data, &count);
		if (2 == count)
			replaceBuffer(&server->appearance, &server->appearanceLength, data, 2);
	}
}

void xs_gattserver_addService(xsMachine *the)
{
	BLEServer server = xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks);
	UUIDRecord uuid;
	int characteristicsLength;
	int i;
	ServiceRecord *service;

	if (server->ready)
		xsUnknownError("can't add service now");

	xsmcVars(5);
	xsmcGet(xsVar(0), xsArg(0), xsID_uuid);
	if (modParseUUID(xsmcToString(xsVar(0)), uuid.bytes, &uuid.len))
		xsRangeError("bad uuid");
	characteristicsLength = 0;
	if (xsmcGet(xsVar(0), xsArg(0), xsID_characteristics)) {
		xsmcGet(xsVar(1), xsVar(0), xsID_length);
		characteristicsLength = xsmcToInteger(xsVar(1));
		if (characteristicsLength < 0)
			xsRangeError("invalid characteristics");
	}

	service = c_calloc(1, sizeof(ServiceRecord) + (characteristicsLength * sizeof(CharacteristicRecord)));
	if (!service)
		xsUnknownError("no memory");
	service->uuid = uuid;
	service->characteristicsLength = characteristicsLength;

	xsTry {
		for (i = 0; i < characteristicsLength; i++) {
			CharacteristicRecord *gsc = &service->characteristics[i];
			xsmcGetIndex(xsVar(1), xsVar(0), i);
			xsmcGet(xsVar(2), xsVar(1), xsID_uuid);
			if (modParseUUID(xsmcToString(xsVar(2)), gsc->uuid.bytes, &gsc->uuid.len))
				xsRangeError("bad uuid");
			if (xsmcGet(xsVar(2), xsVar(1), xsID_properties))
				gsc->properties = xsmcToInteger(xsVar(2));
			if (xsmcGet(xsVar(2), xsVar(1), xsID_value))
				gsc->bytes = takeBytes(the, &xsVar(2), &gsc->byteLength);
			else {
				gsc->userManaged = 1;
				xsmcGet(xsVar(2), xsVar(1), xsID_onRead);
				gsc->onRead = xsmcToReference(xsVar(2));
				xsmcGet(xsVar(2), xsVar(1), xsID_onWrite);
				gsc->onWrite = xsmcToReference(xsVar(2));
				xsmcGet(xsVar(2), xsVar(1), xsID_onSubscribe);
				gsc->onSubscribe = xsmcToReference(xsVar(2));
				xsmcGet(xsVar(2), xsVar(1), xsID_onUnsubscribe);
				gsc->onUnsubscribe = xsmcToReference(xsVar(2));
				if ((C_NULL == gsc->onRead) != !(gsc->properties & kPropRead))
					xsUnknownError("inconsistent read");
				if ((C_NULL == gsc->onWrite) != !(gsc->properties & (kPropWriteNoRsp | kPropWrite | kPropAuthSign)))
					xsUnknownError("inconsistent write");
				if (!!gsc->onUnsubscribe != !!(gsc->properties & (kPropNotify | kPropIndicate)))
					xsUnknownError("inconsistent onSubscribe");
				xsVar(3) = xsNewHostInstance(xsReference(server->characteristicPrototype));
				gsc->obj = xsmcToReference(xsVar(3));
				xsmcSetHostData(xsVar(3), gsc);
			}

			xsmcGet(xsVar(2), xsVar(1), xsID_descriptors);
			if (!xsmcTest(xsVar(2)))
				continue;
			xsmcGet(xsVar(3), xsVar(2), xsID_length);
			gsc->descriptorsLength = xsmcToInteger(xsVar(3));
			if (gsc->descriptorsLength <= 0)
				xsRangeError("invalid descriptors");
			gsc->descriptors = c_calloc(gsc->descriptorsLength, sizeof(DescriptorRecord));
			if (!gsc->descriptors)
				xsUnknownError("no memory");
			for (int j = 0; j < gsc->descriptorsLength; j++) {
				DescriptorRecord *gsd = &gsc->descriptors[j];
				xsmcGetIndex(xsVar(3), xsVar(2), j);
				xsmcGet(xsVar(4), xsVar(3), xsID_uuid);
				if (modParseUUID(xsmcToString(xsVar(4)), gsd->uuid.bytes, &gsd->uuid.len))
					xsRangeError("bad uuid");
				if (xsmcGet(xsVar(4), xsVar(3), xsID_value)) {
					if (xsmcHas(xsVar(3), xsID_onRead) || xsmcHas(xsVar(3), xsID_onWrite))
						xsUnknownError("invalid - no callbacks with value");
					gsd->bytes = takeBytes(the, &xsVar(4), &gsd->byteLength);
				}
				else {
					gsd->userManaged = 1;
					xsmcGet(xsVar(4), xsVar(3), xsID_onRead);
					gsd->onRead = xsmcToReference(xsVar(4));
					xsmcGet(xsVar(4), xsVar(3), xsID_onWrite);
					gsd->onWrite = xsmcToReference(xsVar(4));
					if (!gsd->onRead && !gsd->onWrite)
						xsUnknownError("invalid - no onRead, onWrite, or value");
				}
			}
		}
	}
	xsCatch {
		freeService(service);
		xsThrow(xsException);
	}

	if (C_NULL == server->services)
		server->services = service;
	else {
		ServiceRecord *walker = server->services;
		while (walker->next)
			walker = walker->next;
		walker->next = service;
	}
}

void xs_gattserver_deleteService(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks);
}

void xs_gattserver_startAdvertising(xsMachine *the)
{
	BLEServer server = xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks);
	void *data;
	xsUnsignedValue count;
	uint8_t *bytes;

	xsmcGetBufferReadable(xsArg(0), &data, &count);
	if (count > kAdvMax)
		xsUnknownError("invalid adv");
	bytes = C_NULL;
	if (count) {
		bytes = c_malloc(count);
		if (!bytes)
			xsUnknownError("no memory");
		c_memmove(bytes, data, count);
	}
	if (server->adv)
		c_free(server->adv);
	server->adv = bytes;
	server->advLength = (uint16_t)count;

	if (xsmcArgc > 1) {
		xsmcGetBufferReadable(xsArg(1), &data, &count);
		if (count > kAdvMax)
			xsUnknownError("invalid adv");
		bytes = C_NULL;
		if (count) {
			bytes = c_malloc(count);
			if (!bytes)
				xsUnknownError("no memory");
			c_memmove(bytes, data, count);
		}
		if (server->scanResponse)
			c_free(server->scanResponse);
		server->scanResponse = bytes;
		server->scanResponseLength = (uint16_t)count;
	}
	else if (server->scanResponse) {
		c_free(server->scanResponse);
		server->scanResponse = C_NULL;
		server->scanResponseLength = 0;
	}

	server->advertising = 1;
	ensureAdvertising(server);
}

void xs_gattserver_stopAdvertising(xsMachine *the)
{
	BLEServer server = xsmcGetHostDataValidate(xsThis, (void *)&xsBLEServerHooks);
	server->advertising = 0;
	if (server->haveSet && server->advOn)
		sl_bt_advertiser_stop(server->advSet);
	server->advOn = 0;
}

void xs_gattserverconnection_destructor(void *data)
{
	BLEConnection connection = data;
	if (!connection)
		return;
	sl_bt_connection_close(connection->handle);
	unlinkConnection(connection);
	c_free(connection);
}

uint16_t xs_ble_server_get_conn_handle(xsMachine *the, xsSlot *slot)
{
	BLEConnection connection = xsmcGetHostDataValidate(*slot, xs_gattserverconnection_destructor);
	return connection->handle;
}

void xs_gattserverconnection_notify(xsMachine *the)
{
	BLEConnection connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	BLEServer server = connection->server;
	CharacteristicRecord *gsc = xsmcGetHostDataValidate(xsArg(0), xs_gattservercharacteristic_destructor);
	void *data;
	xsUnsignedValue count;
	xsSlot *callback = C_NULL;
	sl_status_t status;

	if (!server)
		xsUnknownError("closed");
	if (!gsc->indicate && !gsc->notify)
		xsUnknownError("disabled");
	if (xsmcArgc > 2)
		callback = xsmcToReference(xsArg(2));
	xsmcGetBufferReadable(xsArg(1), &data, &count);

	if (gsc->indicate) {
		IndicationRecord *note = c_malloc(sizeof(IndicationRecord) + count);
		IndicationRecord *walker;
		if (!note)
			xsUnknownError("no memory");
		note->next = C_NULL;
		note->callback = callback;
		note->connection = connection->handle;
		note->handle = gsc->valueHandle;
		note->length = (uint16_t)count;
		if (count)
			c_memmove(note->data, data, count);
		if (C_NULL == server->indications)
			server->indications = note;
		else {
			for (walker = server->indications; walker->next; walker = walker->next)
				;
			walker->next = note;
		}
		sendNextIndication(server, 0);
		return;
	}

	status = sl_bt_gatt_server_send_notification(connection->handle, gsc->valueHandle, count, data);
	if (callback) {
		xsmcSetInteger(xsResult, (xsIntegerValue)status);
		xsCallFunction1(xsReference(callback), xsGlobal, xsResult);
	}
}

void xs_gattserverconnection_close(xsMachine *the)
{
	BLEConnection connection;

	if (C_NULL == xsmcGetHostData(xsThis))
		return;
	connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	sl_bt_connection_close(connection->handle);
	if (connection->server)
		endSubscriptions(connection->server, connection->handle, 0);
	xsmcSetHostData(xsThis, C_NULL);
	xsmcSetHostDestructor(xsThis, C_NULL);
	unlinkConnection(connection);
	c_free(connection);
	if (gServer)
		ensureAdvertising(gServer);
}

void xs_gattserverconnection_get_maximumWrite(xsMachine *the)
{
	BLEConnection connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	xsmcSetInteger(xsResult, connection->maximumWrite);
}

void xs_gattserverconnection_get_remoteAddress(xsMachine *the)
{
	BLEConnection connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	xsmcSetString(xsResult, connection->remoteAddress);
}

void xs_gattserverconnection_replyToPasskey(xsMachine *the)
{
	BLEConnection connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	const char *action = xsmcToString(xsArg(0));

	if (0 == c_strcmp(action, "display"))
		return;
	if (0 == c_strcmp(action, "input")) {
		int32_t passkey = (xsmcArgc > 1) ? (int32_t)xsmcToInteger(xsArg(1)) : 0;
		if (sl_bt_sm_enter_passkey(connection->handle, passkey))
			xsUnknownError("failed");
		return;
	}
	if (0 == c_strcmp(action, "compareNumber")) {
		if (sl_bt_sm_passkey_confirm(connection->handle, xsmcToBoolean(xsArg(1)) ? 1 : 0))
			xsUnknownError("failed");
		return;
	}
	xsUnknownError("invalid action");
}

void xs_gattserverconnection_disconnect(xsMachine *the)
{
	BLEConnection connection = xsmcGetHostDataValidate(xsThis, xs_gattserverconnection_destructor);
	sl_bt_connection_close(connection->handle);
}

void xs_gattservercharacteristic_destructor(void *data)
{
	(void)data;
}

void xs_gattservercharacteristic_get_uuid(xsMachine *the)
{
	CharacteristicRecord *gsc = xsmcGetHostDataValidate(xsThis, xs_gattservercharacteristic_destructor);
	char buffer[37];

	if (!gsc)
		xsUnknownError("closed");
	modFormatUUID(gsc->uuid.bytes, gsc->uuid.len, buffer);
	xsmcSetString(xsResult, buffer);
}
