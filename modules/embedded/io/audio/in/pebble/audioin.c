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
	ECMA-419 Audio In for the PebbleOS microphone.

	The microphone captures 16 kHz, 16-bit, mono. PebbleOS delivers it to the app task
	in frames of 320 samples (20 ms) that are valid only during the call, so each frame
	is copied to a buffer on a queue here. read takes from the queue at any time;
	onReadable is optional. The queue uses memory only for unread samples. Frames that
	arrive when it holds 16,000 bytes are dropped.

	With bitsPerSample 8 each sample is queued as its high 8 bits (signed), so the
	queue and the script handle half the bytes.

	PebbleOS gives the microphone to an app when capture starts, not before. start
	throws if it cannot (permission denied, in use, watchface). If PebbleOS takes the
	microphone away (the app loses focus, the user revokes permission), capture stops
	and onError is called with an Error whose message says why. start may be called
	again.

	A buffer that read returns has a level property: the RMS of the samples in the
	frames it came from, from 0 for silence to 1 for full scale. It is measured as the
	audio arrives, before any conversion, so it is there for Speex too.

	With audioType "audio/speex" each frame is encoded with Speex as it arrives and the
	queue holds the result: one packet for each 20 ms, 25 bytes in place of 640. A
	packet is one Speex frame padded to a whole number of bytes, the audio/speex
	payload of RFC 5574 with one frame in a packet. Because the packets are all the
	same size they need no framing, and read returns whole packets. The encoder is
	wideband (16 kHz) at mode 3, 9.8 kbit/s, complexity 1: the setting PebbleOS uses
	for dictation, and the one it sized the scratch memory of its Speex library for.
	The encoder uses memory only between start and stop.

	AudioIn.Phone is a second class in this module. It sends the microphone to the app's
	PebbleKit JS instead of the script: PebbleOS encodes the audio and the phone
	delivers 16 kHz, 16-bit, mono LPCM in audiostream events. There is nothing to read
	here, so it has start, stop and onError only. The phone can refuse or end the
	stream, and PebbleOS ends it when the app loses focus: onError is called for each,
	with an Error whose message says why.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"      // for xsID_ values
#include "builtinCommon.h"

#include <pebble/applib/mic_capture.h>
#include <pebble/applib/mic_stream.h>
#ifdef CONFIG_SPEEX
	#include <speex/speex.h>
#endif

#define kSampleRate (MIC_CAPTURE_SAMPLE_RATE)
#define kFrameSamples (320)				// samples PebbleOS delivers at a time, and in a wideband Speex frame
#define kQueueBytes (25 * 640)			// most unread bytes to keep: half a second of 16-bit LPCM (25 frames)
#define kSpeexMode (3)
#define kSpeexComplexity (1)

typedef struct AudioInputBufferRecord AudioInputBufferRecord, *AudioInputBuffer;
struct AudioInputBufferRecord {
	AudioInputBuffer	next;
	uint16_t			length;			// bytes
	uint16_t			offset;			// bytes already read
	uint32_t			power;			// mean of the frame's samples squared
	uint8_t				data[];
};

#ifdef CONFIG_SPEEX
typedef struct {
	void		*state;
	SpeexBits	bits;
	char		packet[32];				// where libspeex builds a packet
	int16_t		samples[kFrameSamples];	// libspeex changes the samples it encodes, so it is given a copy
} AudioInputEncoderRecord, *AudioInputEncoder;
#endif

typedef struct {
	xsMachine	*the;
	xsSlot		obj;

	xsSlot		*onReadable;
	xsSlot		*onError;

	uint8_t		running;
	uint8_t		bitsPerSample;			// 8 or 16
	uint8_t		speex;					// audioType is audio/speex
	uint8_t		packetBytes;			// size of a Speex packet
	uint16_t	queued;					// unread bytes
	AudioInputBuffer	buffers;
	AudioInputBuffer	lastBuffer;
#ifdef CONFIG_SPEEX
	AudioInputEncoder	encoder;		// while capturing
#endif
} AudioInputRecord, *AudioInput;

static void xs_audioin_mark(xsMachine *the, void *it, xsMarkRoot markRoot);
static void audioInFlush(AudioInput input);
static void audioInReleaseEncoder(AudioInput input);
static void audioInData(const int16_t *samples, size_t count, void *refcon);
static void audioInStopped(MicCaptureStopReason reason, void *refcon);

static const xsHostHooks ICACHE_RODATA_ATTR xsAudioInHooks = {
	xs_audioin_destructor,
	xs_audioin_mark,
	NULL
};

void xs_audioin_destructor(void *data)
{
	AudioInput input = data;
	if (!input)
		return;

	if (input->running)
		mic_capture_stop();
	audioInReleaseEncoder(input);
	audioInFlush(input);
	c_free(input);
}

void xs_audioin_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	AudioInput input = it;

	if (input->onReadable)
		(*markRoot)(the, input->onReadable);
	if (input->onError)
		(*markRoot)(the, input->onError);
}

void xs_audioin_constructor(xsMachine *the)
{
#ifndef CONFIG_SERVICE_MIC_CAPTURE
	xsUnknownError("no microphone");
#endif

	int bitsPerSample = 16;
	uint8_t speex = 0;

	xsmcVars(1);
	if (kIOFormatBuffer != builtinInitializeFormat(the, kIOFormatBuffer))
		xsRangeError("invalid format");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_audioType)) {
		char *audioType = xsmcToString(xsVar(0));
#ifdef CONFIG_SPEEX
		if (!c_strcmp(audioType, "audio/speex"))
			speex = 1;
		else
#endif
		if (c_strcmp(audioType, "LPCM"))
			xsRangeError("invalid audioType");
	}
	if (!speex && xsmcGet(xsVar(0), xsArg(0), xsID_bitsPerSample))		// the Speex encoder takes 16-bit samples
		bitsPerSample = xsmcToInteger(xsVar(0));
	if ((8 != bitsPerSample) && (16 != bitsPerSample))
		xsRangeError("invalid bitsPerSample");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_channels) && (1 != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid channels");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_sampleRate) && (kSampleRate != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid sampleRate");
	xsSlot *onReadable = builtinGetCallback(the, xsID_onReadable);
	xsSlot *onError = builtinGetCallback(the, xsID_onError);

	AudioInput input = c_calloc(1, sizeof(AudioInputRecord));
	if (!input)
		xsUnknownError("no memory");

	input->the = the;
	input->obj = xsThis;
	input->onReadable = onReadable;
	input->onError = onError;
	input->bitsPerSample = bitsPerSample;
	input->speex = speex;
	xsmcSetHostData(xsThis, input);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsAudioInHooks);

	builtinInitializeTarget(the);

	xsRemember(input->obj);
}

void xs_audioin_close(xsMachine *the)
{
	AudioInput input = xsmcGetHostData(xsThis);
	if (input && xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks)) {
		xsForget(input->obj);
		xs_audioin_destructor(input);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_audioin_start(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);

	if (input->running)
		return;

	MicCaptureStartResult result = mic_capture_start((MicCaptureHandlers){.data = audioInData, .stopped = audioInStopped}, input);
	switch (result) {
		case MicCaptureStartOk:					break;
		case MicCaptureStartErrBusy:			xsUnknownError("microphone in use");
		case MicCaptureStartErrPermissionDenied:	xsUnknownError("microphone permission denied");
		case MicCaptureStartErrWatchface:		xsUnknownError("no microphone for watchface");
		case MicCaptureStartErrUnavailable:		xsUnknownError("no microphone");
		case MicCaptureStartErrNoMemory:		xsUnknownError("no memory");
		default:								xsUnknownError("start failed %d", (int)result);
	}

#ifdef CONFIG_SPEEX
	if (input->speex) {
		AudioInputEncoder encoder = c_calloc(1, sizeof(AudioInputEncoderRecord));
		int value;
		if (!encoder) {
			mic_capture_stop();
			xsUnknownError("no memory");
		}
		encoder->state = speex_encoder_init(&speex_wb_mode);
		value = kSpeexMode;
		speex_encoder_ctl(encoder->state, SPEEX_SET_QUALITY, &value);
		value = kSpeexComplexity;
		speex_encoder_ctl(encoder->state, SPEEX_SET_COMPLEXITY, &value);
		value = kSampleRate;
		speex_encoder_ctl(encoder->state, SPEEX_SET_SAMPLING_RATE, &value);
		speex_encoder_ctl(encoder->state, SPEEX_GET_BITRATE, &value);
		input->packetBytes = ((value / 50) + 7) >> 3;		// 50 frames a second
		speex_bits_init_buffer(&encoder->bits, encoder->packet, sizeof(encoder->packet));
		input->encoder = encoder;
	}
#endif

	input->running = 1;
}

void xs_audioin_stop(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	uint8_t flush = 0;

	if (xsmcArgc) {
		xsSlot tmp;
		if (xsmcGet(tmp, xsArg(0), xsID_flush))
			flush = xsmcTest(tmp);
	}

	if (input->running) {
		mic_capture_stop();
		input->running = 0;
	}
	audioInReleaseEncoder(input);
	if (flush)
		audioInFlush(input);
}

void xs_audioin_read(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsUnsignedValue available = input->queued, requested;
	void *data;
	uint8_t *buffer, allocate = 1;
	uint64_t power = 0;
	uint32_t frames = 0;

	if (!available)
		return;

	if (!xsmcArgc)
		requested = available;
	else if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
		xsmcGetBufferWritable(xsArg(0), &data, &requested);
		allocate = 0;
	}
	else {
		int value = xsmcToInteger(xsArg(0));
		if (value <= 0)
			xsUnknownError("invalid size");
		requested = value;
	}

	if (requested > available)
		requested = available;
	if (input->speex) {
		if (requested % input->packetBytes)
			xsUnknownError("full packets only");
	}
	else if ((16 == input->bitsPerSample) && (requested & 1))
		xsUnknownError("full samples only");

	if (allocate)
		data = xsmcSetArrayBuffer(xsResult, NULL, requested);
	else
		xsmcSetInteger(xsResult, requested);

	buffer = data;
	input->queued -= requested;
	while (requested) {
		AudioInputBuffer b = input->buffers;
		xsUnsignedValue use = b->length - b->offset;
		if (use > requested)
			use = requested;
		c_memcpy(buffer, b->data + b->offset, use);
		power += b->power;
		frames += 1;
		buffer += use;
		requested -= use;
		b->offset += use;
		if (b->offset == b->length) {
			input->buffers = b->next;
			if (!input->buffers)
				input->lastBuffer = NULL;
			c_free(b);
		}
	}

	if (allocate) {
		xsSlot tmp;
		xsmcSetNumber(tmp, c_sqrt((double)(power / frames)) / 32768.0);		// RMS
		xsmcSet(xsResult, xsID_level, tmp);
	}
}

void xs_audioin_get_format(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	builtinGetFormat(the, kIOFormatBuffer);
}

void xs_audioin_set_format(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	if (kIOFormatBuffer != builtinSetFormat(the))
		xsRangeError("invalid format");
}

void xs_audioin_get_audioType(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetString(xsResult, input->speex ? "audio/speex" : "LPCM");
}

void xs_audioin_get_bitsPerSample(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	if (!input->speex)			// only uncompressed audio has bits per sample
		xsmcSetInteger(xsResult, input->bitsPerSample);
}

void xs_audioin_get_channels(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetInteger(xsResult, 1);
}

void xs_audioin_get_sampleRate(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetInteger(xsResult, kSampleRate);
}

void audioInFlush(AudioInput input)
{
	while (input->buffers) {
		AudioInputBuffer b = input->buffers;
		input->buffers = b->next;
		c_free(b);
	}
	input->lastBuffer = NULL;
	input->queued = 0;
}

void audioInReleaseEncoder(AudioInput input)
{
#ifdef CONFIG_SPEEX
	if (input->encoder) {
		speex_encoder_destroy(input->encoder->state);
		c_free(input->encoder);
		input->encoder = NULL;
	}
#endif
}

void audioInData(const int16_t *samples, size_t count, void *refcon)
{
	AudioInput input = refcon;
	xsMachine *the = input->the;
	size_t length = (8 == input->bitsPerSample) ? count : (count << 1);
	AudioInputBuffer b;

#ifdef CONFIG_SPEEX
	if (input->speex) {
		if (!input->encoder || (kFrameSamples != count))
			return;
		length = input->packetBytes;
	}
#endif

	if (!length || ((input->queued + length) > kQueueBytes))
		return;			// the script is not reading: drop the frame
	b = c_malloc(sizeof(AudioInputBufferRecord) + length);
	if (!b)
		return;
	b->next = NULL;
	b->length = length;
	b->offset = 0;
	{
		uint64_t sum = 0;
		size_t i;
		for (i = 0; i < count; i++)
			sum += (int32_t)samples[i] * samples[i];
		b->power = (uint32_t)(sum / count);
	}
#ifdef CONFIG_SPEEX
	if (input->speex) {
		AudioInputEncoder encoder = input->encoder;
		c_memcpy(encoder->samples, samples, sizeof(encoder->samples));
		speex_bits_reset(&encoder->bits);
		speex_encode_int(encoder->state, encoder->samples, &encoder->bits);
		speex_bits_write(&encoder->bits, (char *)b->data, length);
	}
	else
#endif
	if (8 == input->bitsPerSample) {
		int8_t *data = (int8_t *)b->data;
		size_t i;
		for (i = 0; i < count; i++)
			data[i] = samples[i] >> 8;
	}
	else
		c_memcpy(b->data, samples, length);
	if (input->lastBuffer)
		input->lastBuffer->next = b;
	else
		input->buffers = b;
	input->lastBuffer = b;
	input->queued += length;

	if (!input->onReadable)
		return;

	// the callback may close this instance: don't use input after the call
	xsBeginHost(the);
		xsCallFunction2(xsReference(input->onReadable), input->obj, xsInteger(input->queued),
			xsInteger(input->speex ? ((input->queued / input->packetBytes) * kFrameSamples) : ((16 == input->bitsPerSample) ? (input->queued >> 1) : input->queued)));
	xsEndHost(the);
}

void audioInStopped(MicCaptureStopReason reason, void *refcon)
{
	AudioInput input = refcon;
	xsMachine *the = input->the;

	input->running = 0;
	audioInReleaseEncoder(input);
	if (!input->onError)
		return;

	xsBeginHost(the);
		switch (reason) {
			case MicCaptureStopReasonFocusLost:
				xsmcSetStringX(xsResult, "app lost focus");
				break;
			case MicCaptureStopReasonInterrupted:
				xsmcSetStringX(xsResult, "microphone taken by system");
				break;
			case MicCaptureStopReasonPermissionRevoked:
				xsmcSetStringX(xsResult, "microphone permission revoked");
				break;
			default:
				xsmcSetStringX(xsResult, "capture failed");
				break;
		}
		xsResult = xsNew1(xsGlobal, xsID_Error, xsResult);
		xsCallFunction1(xsReference(input->onError), input->obj, xsResult);
	xsEndHost(the);
}

typedef struct {
	xsMachine	*the;
	xsSlot		obj;
	xsSlot		*onError;
	uint8_t		running;
} AudioInputPhoneRecord, *AudioInputPhone;

static void xs_audioin_phone_mark(xsMachine *the, void *it, xsMarkRoot markRoot);
static void audioInPhoneStopped(MicStreamStopReason reason, void *refcon);

static const xsHostHooks ICACHE_RODATA_ATTR xsAudioInPhoneHooks = {
	xs_audioin_phone_destructor,
	xs_audioin_phone_mark,
	NULL
};

void xs_audioin_phone_destructor(void *data)
{
	AudioInputPhone phone = data;
	if (!phone)
		return;

	if (phone->running)
		mic_stream_to_phone_stop();
	c_free(phone);
}

void xs_audioin_phone_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	AudioInputPhone phone = it;

	if (phone->onError)
		(*markRoot)(the, phone->onError);
}

void xs_audioin_phone_constructor(xsMachine *the)
{
#ifndef CONFIG_SERVICE_MIC_STREAM
	xsUnknownError("no microphone");
#endif

	// one format: what the phone delivers
	xsmcVars(1);
	if (xsmcGet(xsVar(0), xsArg(0), xsID_audioType) && c_strcmp(xsmcToString(xsVar(0)), "LPCM"))
		xsRangeError("invalid audioType");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_bitsPerSample) && (16 != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid bitsPerSample");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_channels) && (1 != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid channels");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_sampleRate) && (kSampleRate != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid sampleRate");
	xsSlot *onError = builtinGetCallback(the, xsID_onError);

	AudioInputPhone phone = c_calloc(1, sizeof(AudioInputPhoneRecord));
	if (!phone)
		xsUnknownError("no memory");

	phone->the = the;
	phone->obj = xsThis;
	phone->onError = onError;
	xsmcSetHostData(xsThis, phone);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsAudioInPhoneHooks);

	builtinInitializeTarget(the);

	xsRemember(phone->obj);
}

void xs_audioin_phone_close(xsMachine *the)
{
	AudioInputPhone phone = xsmcGetHostData(xsThis);
	if (phone && xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInPhoneHooks)) {
		xsForget(phone->obj);
		xs_audioin_phone_destructor(phone);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_audioin_phone_start(xsMachine *the)
{
	AudioInputPhone phone = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInPhoneHooks);

	if (phone->running)
		return;

	MicStreamStartResult result = mic_stream_to_phone_start((MicStreamHandlers){.stopped = audioInPhoneStopped}, phone);
	switch (result) {
		case MicStreamStartOk:					break;
		case MicStreamStartErrBusy:				xsUnknownError("microphone in use");
		case MicStreamStartErrNotForeground:	xsUnknownError("app not in foreground");
		case MicStreamStartErrWatchface:		xsUnknownError("no microphone for watchface");
		case MicStreamStartErrUnavailable:		xsUnknownError("no microphone");
		case MicStreamStartErrNoMemory:			xsUnknownError("no memory");
		default:								xsUnknownError("start failed %d", (int)result);
	}

	phone->running = 1;
}

void xs_audioin_phone_stop(xsMachine *the)
{
	AudioInputPhone phone = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInPhoneHooks);

	if (phone->running) {
		mic_stream_to_phone_stop();
		phone->running = 0;
	}
}

void audioInPhoneStopped(MicStreamStopReason reason, void *refcon)
{
	AudioInputPhone phone = refcon;
	xsMachine *the = phone->the;

	phone->running = 0;
	if (!phone->onError)
		return;

	xsBeginHost(the);
		switch (reason) {
			case MicStreamStopReasonFocusLost:
				xsmcSetStringX(xsResult, "app lost focus");
				break;
			case MicStreamStopReasonInterrupted:
				xsmcSetStringX(xsResult, "microphone taken by system");
				break;
			case MicStreamStopReasonPhone:
				xsmcSetStringX(xsResult, "phone refused or ended stream");
				break;
			default:
				xsmcSetStringX(xsResult, "stream failed");
				break;
		}
		xsResult = xsNew1(xsGlobal, xsID_Error, xsResult);
		xsCallFunction1(xsReference(phone->onError), phone->obj, xsResult);
	xsEndHost(the);
}
