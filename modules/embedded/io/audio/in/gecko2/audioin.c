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
	ICS-43434 on a Series 2 USART in I2S master mode. The microphone puts
	24-bit audio in a 32-bit stereo frame. W32D16 keeps the top 16 bits.
	DMA split delivers the left sample on RXDATAV and the right sample on
	RXDATAVRIGHT. USART0 is the debugger, so the target manifest selects
	another USART and routes it onto the microphone pins.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "mc.defines.h"
#include "builtinCommon.h"
#include "geckoPins.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"

#ifndef MODDEF_AUDIOIN_USART
	#define MODDEF_AUDIOIN_USART		(1)
#endif
#ifndef MODDEF_AUDIOIN_CLOCK
	#define MODDEF_AUDIOIN_CLOCK		(-1)
#endif
#ifndef MODDEF_AUDIOIN_DATA
	#define MODDEF_AUDIOIN_DATA			(-1)
#endif
#ifndef MODDEF_AUDIOIN_WORDSELECT
	#define MODDEF_AUDIOIN_WORDSELECT	(-1)
#endif
#ifndef MODDEF_AUDIOIN_ENABLE
	#define MODDEF_AUDIOIN_ENABLE		(-1)
#endif
#ifndef MODDEF_AUDIOIN_SAMPLERATE
	#define MODDEF_AUDIOIN_SAMPLERATE	(16000)
#endif
#ifndef MODDEF_AUDIOIN_NUMCHANNELS
	#define MODDEF_AUDIOIN_NUMCHANNELS	(1)
#endif
#ifndef MODDEF_AUDIOIN_BITSPERSAMPLE
	#define MODDEF_AUDIOIN_BITSPERSAMPLE (16)
#endif

#if MODDEF_AUDIOIN_USART == 1
	#define AUDIOIN_USART		USART1
	#define AUDIOIN_CLOCK		cmuClock_USART1
	#define AUDIOIN_RX_IRQ		USART1_RX_IRQn
	#define AUDIOIN_RX_HANDLER	USART1_RX_IRQHandler
#elif MODDEF_AUDIOIN_USART == 2
	#define AUDIOIN_USART		USART2
	#define AUDIOIN_CLOCK		cmuClock_USART2
	#define AUDIOIN_RX_IRQ		USART2_RX_IRQn
	#define AUDIOIN_RX_HANDLER	USART2_RX_IRQHandler
#else
	#error audio in USART must be 1 or 2 (USART0 is the debugger)
#endif

#define kSamples		(2048)
#define kSamplesMask	(kSamples - 1)
#define kNotifySamples	(256)

typedef struct AudioInputRecord AudioInputRecord;
typedef struct AudioInputRecord *AudioInput;

struct AudioInputRecord {
	xsMachine		*the;
	xsSlot			object;
	xsSlot			*onReadable;
	uint8_t			pending;
	uint8_t			running;
	uint8_t			closed;
	uint8_t			channels;
	uint8_t			bitsPerSample;
	uint32_t		sampleRate;
	int16_t			samples[kSamples];
	volatile uint16_t head;
	volatile uint16_t tail;
};

static AudioInput gInput;

static void xs_audioin_mark(xsMachine *the, void *it, xsMarkRoot markRoot);
static void audioInDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength);
static void audioInHardwareStop(AudioInput input);
static void audioInPush(AudioInput input, int16_t sample);

static const xsHostHooks xsAudioInHooks = {
	xs_audioin_destructor,
	xs_audioin_mark,
	C_NULL
};

static uint16_t audioInCount(AudioInput input)
{
	return (uint16_t)((input->head - input->tail) & kSamplesMask);
}

static void audioInPush(AudioInput input, int16_t sample)
{
	uint16_t next = (uint16_t)((input->head + 1) & kSamplesMask);

	if (next == input->tail)
		return;
	input->samples[input->head] = sample;
	input->head = next;
}

static void audioInPost(AudioInput input)
{
	if (input->pending || !input->onReadable || (audioInCount(input) < kNotifySamples))
		return;
	input->pending = 1;
	if (modMessagePostToMachineFromPool(input->the, audioInDeliver, input))
		input->pending = 0;
}

void AUDIOIN_RX_HANDLER(void)
{
	AudioInput input = gInput;
	USART_TypeDef *usart = AUDIOIN_USART;

	if (!input || !input->running) {
		USART_IntClear(usart, USART_IF_RXDATAV);
		return;
	}

	while (usart->STATUS & USART_STATUS_RXDATAV) {
		int16_t sample = (int16_t)usart->RXDOUBLE;
		audioInPush(input, sample);
		if ((input->channels == 1) && (usart->STATUS & USART_STATUS_RXDATAVRIGHT))
			(void)usart->RXDOUBLE;
		else if ((input->channels == 2) && (usart->STATUS & USART_STATUS_RXDATAVRIGHT))
			audioInPush(input, (int16_t)usart->RXDOUBLE);
	}
	if (usart->STATUS & USART_STATUS_RXDATAVRIGHT)
		(void)usart->RXDOUBLE;

	audioInPost(input);
}

static void audioInRoute(int pin, volatile uint32_t *route)
{
	*route = ((uint32_t)geckoPort(pin) << _GPIO_USART_RXROUTE_PORT_SHIFT)
		| ((uint32_t)geckoIndex(pin) << _GPIO_USART_RXROUTE_PIN_SHIFT);
}

static void audioInHardwareStop(AudioInput input)
{
	USART_TypeDef *usart = AUDIOIN_USART;

	(void)input;
	USART_IntDisable(usart, USART_IEN_RXDATAV);
	NVIC_DisableIRQ(AUDIOIN_RX_IRQ);
	USART_Enable(usart, usartDisable);
}

static void audioInHardwareFree(void)
{
	USART_Reset(AUDIOIN_USART);
	GPIO->USARTROUTE[MODDEF_AUDIOIN_USART].ROUTEEN = _GPIO_USART_ROUTEEN_RESETVALUE;
	CMU_ClockEnable(AUDIOIN_CLOCK, false);
	geckoReleaseUsart(MODDEF_AUDIOIN_USART);
	if (MODDEF_AUDIOIN_ENABLE >= 0) {
		GPIO_PinOutClear(geckoPort(MODDEF_AUDIOIN_ENABLE), geckoIndex(MODDEF_AUDIOIN_ENABLE));
		builtinFreePin(MODDEF_AUDIOIN_ENABLE);
	}
	builtinFreePin(MODDEF_AUDIOIN_CLOCK);
	builtinFreePin(MODDEF_AUDIOIN_DATA);
	builtinFreePin(MODDEF_AUDIOIN_WORDSELECT);
	gInput = C_NULL;
}

void xs_audioin_constructor(xsMachine *the)
{
	uint8_t format = kIOFormatBuffer;
	int bitsPerSample = MODDEF_AUDIOIN_BITSPERSAMPLE;
	int channels = MODDEF_AUDIOIN_NUMCHANNELS;
	int sampleRate = MODDEF_AUDIOIN_SAMPLERATE;
	USART_InitI2s_TypeDef i2s = USART_INITI2S_DEFAULT;
	AudioInput input;

	if (!xsmcArgc)
		xsRangeError("options required");
	if ((MODDEF_AUDIOIN_CLOCK < 0) || (MODDEF_AUDIOIN_DATA < 0) || (MODDEF_AUDIOIN_WORDSELECT < 0))
		xsUnknownError("microphone not configured");
	if (geckoUsartClaimed(MODDEF_AUDIOIN_USART) || gInput)
		xsUnknownError("in use");

	xsmcVars(1);
	format = builtinInitializeFormat(the, format);
	if (kIOFormatBuffer != format)
		xsRangeError("invalid format");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_bitsPerSample))
		bitsPerSample = xsmcToInteger(xsVar(0));
	if (xsmcGet(xsVar(0), xsArg(0), xsID_channels))
		channels = xsmcToInteger(xsVar(0));
	if (xsmcGet(xsVar(0), xsArg(0), xsID_sampleRate))
		sampleRate = xsmcToInteger(xsVar(0));
	if (16 != bitsPerSample)
		xsRangeError("invalid bits per sample");
	if ((1 != channels) && (2 != channels))
		xsRangeError("invalid number of channels");
	if ((sampleRate < 8000) || (sampleRate > 48000))
		xsRangeError("invalid sample rate");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_audioType)) {
		if (c_strcmp(xsmcToString(xsVar(0)), "LPCM"))
			xsRangeError("invalid audioType");
	}

	builtinUsePin(MODDEF_AUDIOIN_CLOCK);
	builtinUsePin(MODDEF_AUDIOIN_DATA);
	builtinUsePin(MODDEF_AUDIOIN_WORDSELECT);
	if (MODDEF_AUDIOIN_ENABLE >= 0)
		builtinUsePin(MODDEF_AUDIOIN_ENABLE);
	geckoClaimUsart(MODDEF_AUDIOIN_USART);

	input = c_calloc(1, sizeof(AudioInputRecord));
	if (!input) {
		geckoReleaseUsart(MODDEF_AUDIOIN_USART);
		if (MODDEF_AUDIOIN_ENABLE >= 0)
			builtinFreePin(MODDEF_AUDIOIN_ENABLE);
		builtinFreePin(MODDEF_AUDIOIN_CLOCK);
		builtinFreePin(MODDEF_AUDIOIN_DATA);
		builtinFreePin(MODDEF_AUDIOIN_WORDSELECT);
		xsUnknownError("not enough memory");
	}
	gInput = input;
	input->the = the;
	input->object = xsThis;
	input->onReadable = builtinGetCallback(the, xsID_onReadable);
	input->channels = (uint8_t)channels;
	input->bitsPerSample = (uint8_t)bitsPerSample;
	input->sampleRate = (uint32_t)sampleRate;

	xsmcSetHostData(xsThis, input);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsAudioInHooks);
	xsRemember(input->object);
	builtinInitializeTarget(the);

	if (MODDEF_AUDIOIN_ENABLE >= 0) {
		GPIO_PinModeSet(geckoPort(MODDEF_AUDIOIN_ENABLE), geckoIndex(MODDEF_AUDIOIN_ENABLE), gpioModePushPull, 1);
		gecko_delay(10);
	}
	GPIO_PinModeSet(geckoPort(MODDEF_AUDIOIN_DATA), geckoIndex(MODDEF_AUDIOIN_DATA), gpioModeInput, 0);
	GPIO_PinModeSet(geckoPort(MODDEF_AUDIOIN_CLOCK), geckoIndex(MODDEF_AUDIOIN_CLOCK), gpioModePushPull, 0);
	GPIO_PinModeSet(geckoPort(MODDEF_AUDIOIN_WORDSELECT), geckoIndex(MODDEF_AUDIOIN_WORDSELECT), gpioModePushPull, 0);

	CMU_ClockEnable(cmuClock_GPIO, true);
	CMU_ClockEnable(AUDIOIN_CLOCK, true);

	i2s.sync.enable = usartDisable;
	i2s.sync.baudrate = (uint32_t)sampleRate * 64;
	i2s.sync.databits = usartDatabits16;
	i2s.sync.master = true;
	i2s.sync.msbf = true;
	i2s.sync.autoTx = true;
	i2s.format = usartI2sFormatW32D16;
	i2s.delay = true;
	i2s.dmaSplit = true;
	i2s.justify = usartI2sJustifyLeft;
	i2s.mono = false;
	USART_InitI2s(AUDIOIN_USART, &i2s);

	audioInRoute(MODDEF_AUDIOIN_DATA, &GPIO->USARTROUTE[MODDEF_AUDIOIN_USART].RXROUTE);
	audioInRoute(MODDEF_AUDIOIN_CLOCK, &GPIO->USARTROUTE[MODDEF_AUDIOIN_USART].CLKROUTE);
	audioInRoute(MODDEF_AUDIOIN_WORDSELECT, &GPIO->USARTROUTE[MODDEF_AUDIOIN_USART].CSROUTE);
	GPIO->USARTROUTE[MODDEF_AUDIOIN_USART].ROUTEEN = GPIO_USART_ROUTEEN_RXPEN | GPIO_USART_ROUTEEN_CLKPEN | GPIO_USART_ROUTEEN_CSPEN;
}

void xs_audioin_destructor(void *it)
{
	AudioInput input = it;

	if (!input)
		return;
	input->running = 0;
	audioInHardwareStop(input);
	if (input->pending) {
		input->closed = 1;
		return;
	}
	audioInHardwareFree();
	c_free(input);
}

void xs_audioin_close(xsMachine *the)
{
	AudioInput input = xsmcGetHostData(xsThis);

	if (!input || !xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks))
		return;
	xsmcSetHostData(xsThis, C_NULL);
	xsmcSetHostDestructor(xsThis, C_NULL);
	xsForget(input->object);
	xs_audioin_destructor(input);
}

static void xs_audioin_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	AudioInput input = it;

	if (input->onReadable)
		(*markRoot)(the, input->onReadable);
}

void xs_audioin_start(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);

	input->running = 1;
	USART_IntClear(AUDIOIN_USART, _USART_IF_MASK);
	USART_IntEnable(AUDIOIN_USART, USART_IEN_RXDATAV);
	NVIC_ClearPendingIRQ(AUDIOIN_RX_IRQ);
	NVIC_EnableIRQ(AUDIOIN_RX_IRQ);
	USART_Enable(AUDIOIN_USART, usartEnable);
}

void xs_audioin_stop(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);

	input->running = 0;
	audioInHardwareStop(input);
}

void xs_audioin_read(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	uint16_t available;
	xsUnsignedValue requested;
	uint8_t *buffer;
	int16_t *samples;
	uint8_t allocate = 1;

	NVIC_DisableIRQ(AUDIOIN_RX_IRQ);
	available = audioInCount(input);
	if (input->running)
		NVIC_EnableIRQ(AUDIOIN_RX_IRQ);
	available = (uint16_t)(available * 2);
	if (!available)
		return;

	if (!xsmcArgc)
		requested = available;
	else if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
		xsResult = xsArg(0);
		xsmcGetBufferWritable(xsResult, (void **)&buffer, &requested);
		allocate = 0;
	}
	else
		requested = (xsUnsignedValue)xsmcToInteger(xsArg(0));

	if (!requested || (requested > available) || (requested & 1))
		xsUnknownError("invalid size");

	if (allocate)
		buffer = xsmcSetArrayBuffer(xsResult, C_NULL, requested);
	samples = (int16_t *)buffer;
	requested /= 2;

	NVIC_DisableIRQ(AUDIOIN_RX_IRQ);
	while (requested--) {
		*samples++ = input->samples[input->tail];
		input->tail = (uint16_t)((input->tail + 1) & kSamplesMask);
	}
	if (input->running)
		NVIC_EnableIRQ(AUDIOIN_RX_IRQ);

	if (!allocate)
		xsmcSetInteger(xsResult, (int)(samples - (int16_t *)buffer) * 2);
}

void xs_audioin_level(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsUnsignedValue count;
	int16_t *samples;
	uint32_t i;
	int32_t total = 0;

	(void)input;
	xsResult = xsArg(0);
	xsmcGetBufferReadable(xsResult, (void **)&samples, &count);
	count /= 2;
	if (!count)
		xsUnknownError("invalid size");
	for (i = 0; i < count; i++) {
		int16_t sample = samples[i];
		if (sample < 0)
			sample = (int16_t)-sample;
		total += sample;
	}
	xsmcSetInteger(xsResult, (int)(total / (int32_t)count));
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

void xs_audioin_get_bitsPerSample(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetInteger(xsResult, input->bitsPerSample);
}

void xs_audioin_get_channels(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetInteger(xsResult, input->channels);
}

void xs_audioin_get_sampleRate(xsMachine *the)
{
	AudioInput input = xsmcGetHostDataValidate(xsThis, (void *)&xsAudioInHooks);
	xsmcSetInteger(xsResult, (int)input->sampleRate);
}

static void audioInDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength)
{
	AudioInput input = refcon;
	uint16_t bytes;

	(void)the;
	(void)message;
	(void)messageLength;
	if (input->closed) {
		audioInHardwareFree();
		c_free(input);
		return;
	}

	NVIC_DisableIRQ(AUDIOIN_RX_IRQ);
	bytes = (uint16_t)(audioInCount(input) * 2);
	if (input->running)
		NVIC_EnableIRQ(AUDIOIN_RX_IRQ);

	xsBeginHost(input->the);
	if (bytes && input->onReadable) {
		xsResult = xsAccess(input->object);
		xsCallFunction1(xsReference(input->onReadable), xsResult, xsInteger(bytes));
	}
	xsEndHost(input->the);

	/* The message just delivered is still checked out of the pool. Post the
	   next one with the receive interrupt off so the ISR cannot post too. */
	NVIC_DisableIRQ(AUDIOIN_RX_IRQ);
	input->pending = 0;
	if (input->running && !input->closed)
		audioInPost(input);
	if (input->running && !input->closed)
		NVIC_EnableIRQ(AUDIOIN_RX_IRQ);
}
