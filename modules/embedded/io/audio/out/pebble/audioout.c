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
	ECMA-419 Audio Out for the PebbleOS speaker.

	The speaker plays 8 or 16 kHz, 8 or 16-bit (signed), mono.

	PebbleOS takes samples into its own buffer (8 KB). A write to it returns how many
	bytes it took, but an app cannot ask how much room it has and is not told when
	room opens. So write gives PebbleOS what it will take and keeps the rest on a
	queue here, a timer moves the queue to PebbleOS as it accepts more, and onWritable
	reports the room on the queue. The queue uses memory only for samples that are
	waiting. write may be called at any time; onWritable is optional.

	Opening the speaker takes time, so it is kept open between sounds. It is opened
	when there are samples to play, and released half a second after stop (in case
	start follows) or after five seconds with nothing to play. Another sound may take
	the speaker: playback continues when that sound ends.

	stop with flush silences the speaker at once and discards everything unplayed.
	stop without flush keeps the queue here for the next start. PebbleOS cannot pause:
	the samples it holds (up to 1/4 second) can only be discarded or played, so they
	are played.

	With audioType "audio/speex" write takes Speex packets as Audio In makes them:
	wideband (16 kHz), mode 3, one frame of 20 ms in each 25 byte packet. Packets of
	any other kind are refused. The queue holds the packets, and the timer decodes
	one at a time as PebbleOS takes the samples of the one before. The decoder uses
	memory only while there is something left to play.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"      // for xsID_ values
#include "builtinCommon.h"
#include "modTimer.h"

#include <pebble/applib/ui/speaker.h>
#ifdef CONFIG_SPEEX
	#include <speex/speex.h>
#endif

#define kQueueBytes (8192)				// most bytes to keep waiting. also the most PebbleOS allows in one write.
#define kSpeexPacketBytes (25)			// a wideband frame at mode 3 is 196 bits
#define kSpeexFrameSamples (320)
#define kTimerInterval (50)				// ms
#define kStopTicks (10)					// release the speaker this many ticks after stop
#define kIdleTicks (100)				// while started, release the speaker after this many ticks with nothing to play

typedef struct AudioOutputBufferRecord AudioOutputBufferRecord, *AudioOutputBuffer;
struct AudioOutputBufferRecord {
	AudioOutputBuffer	next;
	uint16_t			length;			// bytes
	uint16_t			offset;			// bytes PebbleOS has taken
	uint8_t				data[];
};

#ifdef CONFIG_SPEEX
typedef struct {
	void		*state;
	uint16_t	offset;					// bytes of samples PebbleOS has taken
	uint16_t	length;					// bytes of samples waiting
	int16_t		samples[kSpeexFrameSamples];		// the frame decoded last
} AudioOutputDecoderRecord, *AudioOutputDecoder;
#endif

typedef struct {
	xsMachine	*the;
	xsSlot		obj;

	xsSlot		*onWritable;

	modTimer	timer;					// runs while there are samples waiting or the speaker is open

	uint16_t	sampleRate;
	uint8_t		bitsPerSample;
	uint8_t		volume;					// 0 to 100
	uint8_t		running;
	uint8_t		open;					// PebbleOS stream is open
	uint8_t		idle;					// ticks stopped, or with nothing to play
	uint8_t		speex;					// audioType is audio/speex
	uint16_t	queued;					// bytes waiting
	uint16_t	reported;				// free bytes the script has been told about
	AudioOutputBuffer	buffers;
	AudioOutputBuffer	lastBuffer;
#ifdef CONFIG_SPEEX
	AudioOutputDecoder	decoder;
#endif
} AudioOutputRecord, *AudioOutput;

static void xs_audioout_mark(xsMachine *the, void *it, xsMarkRoot markRoot);
static void audioOutFlush(AudioOutput output);
static uint32_t audioOutSend(AudioOutput output, const uint8_t *data, uint32_t length);
static void audioOutTimer(modTimer timer, void *refcon, int refconSize);

static const xsHostHooks ICACHE_RODATA_ATTR xsAudioOutHooks = {
	xs_audioout_destructor,
	xs_audioout_mark,
	NULL
};

void xs_audioout_destructor(void *data)
{
	AudioOutput output = data;
	if (!output)
		return;

	if (output->timer)
		modTimerRemove(output->timer);
	if (output->open)
		speaker_stop();
	audioOutFlush(output);
	c_free(output);
}

void xs_audioout_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	AudioOutput output = it;

	if (output->onWritable)
		(*markRoot)(the, output->onWritable);
}

void xs_audioout_constructor(xsMachine *the)
{
	int bitsPerSample = 16, sampleRate = 16000;
	uint8_t speex = 0;

#ifndef CONFIG_SPEAKER
	xsUnknownError("no speaker");
#endif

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
	if (!speex && xsmcGet(xsVar(0), xsArg(0), xsID_bitsPerSample))		// the Speex decoder makes 16-bit samples
		bitsPerSample = xsmcToInteger(xsVar(0));
	if ((8 != bitsPerSample) && (16 != bitsPerSample))
		xsRangeError("invalid bitsPerSample");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_channels) && (1 != xsmcToInteger(xsVar(0))))
		xsRangeError("invalid channels");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_sampleRate))
		sampleRate = xsmcToInteger(xsVar(0));
	if ((16000 != sampleRate) && ((8000 != sampleRate) || speex))
		xsRangeError("invalid sampleRate");
	xsSlot *onWritable = builtinGetCallback(the, xsID_onWritable);

	AudioOutput output = c_calloc(1, sizeof(AudioOutputRecord));
	if (!output)
		xsUnknownError("no memory");

	output->the = the;
	output->obj = xsThis;
	output->onWritable = onWritable;
	output->bitsPerSample = bitsPerSample;
	output->sampleRate = sampleRate;
	output->speex = speex;
	output->volume = 100;
	xsmcSetHostData(xsThis, output);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsAudioOutHooks);

	builtinInitializeTarget(the);

	xsRemember(output->obj);
}

void xs_audioout_close(xsMachine *the)
{
	AudioOutput output = xsmcGetHostData(xsThis);
	if (output && xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks)) {
		xsForget(output->obj);
		xs_audioout_destructor(output);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_audioout_start(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);

	if (output->running)
		return;

	output->running = 1;
	output->reported = 0;
	output->idle = 0;
	if (!output->timer)
		output->timer = modTimerAdd(1, kTimerInterval, audioOutTimer, &output, sizeof(output));
}

void xs_audioout_stop(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	uint8_t flush = 0;

	if (xsmcArgc) {
		xsSlot tmp;
		if (xsmcGet(tmp, xsArg(0), xsID_flush))
			flush = xsmcTest(tmp);
	}

	// without flush, PebbleOS plays the samples it holds and the queue waits for the next start.
	// the timer releases the speaker if start does not follow.
	output->running = 0;
	output->idle = 0;

	if (flush) {
		speaker_stop();						// silent at once
		output->open = 0;
		audioOutFlush(output);
		if (output->timer) {
			modTimerRemove(output->timer);
			output->timer = NULL;
		}
	}
}

void xs_audioout_write(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	void *data;
	uint8_t *buffer;
	xsUnsignedValue length;

	xsmcGetBufferReadable(xsArg(0), &data, &length);
	if (length > (xsUnsignedValue)(kQueueBytes - output->queued))
		xsUnknownError("insufficient space");
	buffer = data;
	if (output->speex) {
		// the first bits of each part of a frame give its mode: narrowband 3, then wideband 1
		xsUnsignedValue i;
		if (length % kSpeexPacketBytes)
			xsUnknownError("full packets only");
		for (i = 0; i < length; i += kSpeexPacketBytes) {
			if ((0x18 != (buffer[i] & 0xF8)) || (0x90 != (buffer[i + 20] & 0xF0)))
				xsUnknownError("unsupported speex mode");
		}
	}
	else if ((16 == output->bitsPerSample) && (length & 1))
		xsUnknownError("full samples only");

	output->reported = (length < output->reported) ? (output->reported - length) : 0;
	output->idle = 0;

	if (output->running) {
		int interval = kTimerInterval;
		if (!output->buffers) {
			if (output->speex)
				interval = 1;			// nothing is waiting: decode these right away
			else {
				// nothing is waiting: PebbleOS may take these directly
				uint32_t count = audioOutSend(output, buffer, length);
				buffer += count;
				length -= count;
			}
		}
		if (!output->timer)
			output->timer = modTimerAdd(interval, kTimerInterval, audioOutTimer, &output, sizeof(output));
		else if (1 == interval)
			modTimerReschedule(output->timer, interval, kTimerInterval);
	}

	if (length) {
		AudioOutputBuffer b = c_malloc(sizeof(AudioOutputBufferRecord) + length);
		if (!b)
			xsUnknownError("no memory");
		b->next = NULL;
		b->length = length;
		b->offset = 0;
		c_memcpy(b->data, buffer, length);
		if (output->lastBuffer)
			output->lastBuffer->next = b;
		else
			output->buffers = b;
		output->lastBuffer = b;
		output->queued += length;
	}
}

void xs_audioout_get_format(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	builtinGetFormat(the, kIOFormatBuffer);
}

void xs_audioout_set_format(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	if (kIOFormatBuffer != builtinSetFormat(the))
		xsRangeError("invalid format");
}

void xs_audioout_get_audioType(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	xsmcSetString(xsResult, output->speex ? "audio/speex" : "LPCM");
}

void xs_audioout_get_bitsPerSample(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	if (!output->speex)			// only uncompressed audio has bits per sample
		xsmcSetInteger(xsResult, output->bitsPerSample);
}

void xs_audioout_get_channels(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	xsmcSetInteger(xsResult, 1);
}

void xs_audioout_get_sampleRate(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	xsmcSetInteger(xsResult, output->sampleRate);
}

void xs_audioout_get_volume(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	xsmcSetNumber(xsResult, output->volume / 100.0);
}

void xs_audioout_set_volume(xsMachine *the)
{
	AudioOutput output = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioOutHooks);
	xsNumberValue volume = xsmcToNumber(xsArg(0));

	if (!((volume >= 0) && (volume <= 1)))
		xsRangeError("invalid volume");

	output->volume = (uint8_t)c_round(volume * 100);
	if (output->open)
		speaker_set_volume(output->volume);
}

void audioOutFlush(AudioOutput output)
{
	while (output->buffers) {
		AudioOutputBuffer b = output->buffers;
		output->buffers = b->next;
		c_free(b);
	}
	output->lastBuffer = NULL;
	output->queued = 0;
#ifdef CONFIG_SPEEX
	if (output->decoder) {
		speex_decoder_destroy(output->decoder->state);
		c_free(output->decoder);
		output->decoder = NULL;
	}
#endif
}

// give samples to PebbleOS, opening the speaker if needed. returns the number of bytes it took.
uint32_t audioOutSend(AudioOutput output, const uint8_t *data, uint32_t length)
{
	// when another sound takes the speaker, PebbleOS ends this stream: open it again once the speaker is free
	if (output->open && (SpeakerStatusIdle == speaker_get_status()))
		output->open = 0;

	if (!output->open) {
		SpeakerPcmFormat format;
		if (16 == output->bitsPerSample)
			format = (16000 == output->sampleRate) ? SpeakerPcmFormat_16kHz_16bit : SpeakerPcmFormat_8kHz_16bit;
		else
			format = (16000 == output->sampleRate) ? SpeakerPcmFormat_16kHz_8bit : SpeakerPcmFormat_8kHz_8bit;
		output->open = speaker_stream_open(format, output->volume);
		if (!output->open)
			return 0;
	}

	return speaker_stream_write(data, length);
}

void audioOutTimer(modTimer timer, void *refcon, int refconSize)
{
	AudioOutput output = *(AudioOutput *)refcon;
	xsMachine *the = output->the;
	uint16_t available;
	uint8_t waiting;					// there are samples PebbleOS has not taken

#ifdef CONFIG_SPEEX
	if (output->speex) {
		// decode a packet when PebbleOS has taken all the samples of the one before
		while (output->running) {
			AudioOutputDecoder decoder = output->decoder;
			AudioOutputBuffer b = output->buffers;
			SpeexBits bits;

			if (decoder && decoder->length) {
				uint32_t count = audioOutSend(output, (uint8_t *)decoder->samples + decoder->offset, decoder->length);
				decoder->offset += count;
				decoder->length -= count;
				if (decoder->length)
					break;			// PebbleOS is full
			}
			if (!b)
				break;

			if (!decoder) {
				decoder = c_calloc(1, sizeof(AudioOutputDecoderRecord));
				if (!decoder)
					break;
				decoder->state = speex_decoder_init(&speex_wb_mode);
				output->decoder = decoder;
			}
			speex_bits_set_bit_buffer(&bits, b->data + b->offset, kSpeexPacketBytes);
			if (0 == speex_decode_int(decoder->state, &bits, decoder->samples)) {
				decoder->offset = 0;
				decoder->length = sizeof(decoder->samples);
			}
			b->offset += kSpeexPacketBytes;
			output->queued -= kSpeexPacketBytes;
			if (b->offset == b->length) {
				output->buffers = b->next;
				if (!output->buffers)
					output->lastBuffer = NULL;
				c_free(b);
			}
		}
	}
	else
#endif
	while (output->running && output->buffers) {
		AudioOutputBuffer b = output->buffers;
		uint32_t count = audioOutSend(output, b->data + b->offset, b->length - b->offset);
		b->offset += count;
		output->queued -= count;
		if (b->offset < b->length)
			break;			// PebbleOS is full
		output->buffers = b->next;
		if (!output->buffers)
			output->lastBuffer = NULL;
		c_free(b);
	}

	waiting = NULL != output->buffers;
#ifdef CONFIG_SPEEX
	if (output->decoder && output->decoder->length)
		waiting = 1;
#endif
	if (!output->running || !waiting) {
		// nothing to play: release the speaker after a while, then there is nothing to do until the next write or start
		if (output->open && (++output->idle >= (output->running ? kIdleTicks : kStopTicks))) {
			speaker_stream_close();
			output->open = 0;
		}
		if (!output->open) {
			modTimerRemove(output->timer);
			output->timer = NULL;
#ifdef CONFIG_SPEEX
			if (!waiting && output->decoder) {
				speex_decoder_destroy(output->decoder->state);
				c_free(output->decoder);
				output->decoder = NULL;
			}
#endif
		}
	}

	// report when at least half the queue is free, to keep callbacks few
	available = kQueueBytes - output->queued;
	if (!output->running || !output->onWritable || (available <= output->reported) || (available < (kQueueBytes >> 1)))
		return;
	output->reported = available;

	// the callback may close this instance: don't use output after the call
	xsBeginHost(the);
		xsCallFunction2(xsReference(output->onWritable), output->obj, xsInteger(available),
			xsInteger(output->speex ? ((available / kSpeexPacketBytes) * kSpeexFrameSamples) : ((16 == output->bitsPerSample) ? (available >> 1) : available)));
	xsEndHost(the);
}
