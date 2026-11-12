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

#include "em_gpio.h"
#include "geckoPins.h"
#include "modGPIO.h"

#define kUninitializedPin (255)

int modGPIOInit(modGPIOConfiguration config, const char *port, uint8_t pin, uint32_t mode)
{
	(void)port;
	config->pin = pin;
	if (modGPIOSetMode(config, mode)) {
		config->pin = kUninitializedPin;
		return -1;
	}
	return 0;
}

void modGPIOUninit(modGPIOConfiguration config)
{
	if (kUninitializedPin == config->pin)
		return;
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(config->pin), geckoIndex(config->pin), gpioModeDisabled, 0);
	config->pin = kUninitializedPin;
}

int modGPIOSetMode(modGPIOConfiguration config, uint32_t mode)
{
	GPIO_Mode_TypeDef gpioMode;
	unsigned int out = 0;

	if (kUninitializedPin == config->pin)
		return -1;

	switch (mode) {
		case kModGPIOInput:
			gpioMode = gpioModeInput;
			break;
		case kModGPIOInputPullUp:
			gpioMode = gpioModeInputPull;
			out = 1;
			break;
		case kModGPIOInputPullDown:
			gpioMode = gpioModeInputPull;
			break;
		case kModGPIOOutput:
			gpioMode = gpioModePushPull;
			break;
		case kModGPIOOutputOpenDrain:
			gpioMode = gpioModeWiredAnd;
			out = 1;
			break;
		default:
			return -1;
	}

	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(config->pin), geckoIndex(config->pin), gpioMode, out);
	return 0;
}

uint8_t modGPIORead(modGPIOConfiguration config)
{
	if (kUninitializedPin == config->pin)
		return kModGPIOReadError;
	return (uint8_t)GPIO_PinInGet((GPIO_Port_TypeDef)geckoPort(config->pin), geckoIndex(config->pin));
}

void modGPIOWrite(modGPIOConfiguration config, uint8_t value)
{
	if (kUninitializedPin == config->pin)
		return;
	if (value)
		GPIO_PinOutSet((GPIO_Port_TypeDef)geckoPort(config->pin), geckoIndex(config->pin));
	else
		GPIO_PinOutClear((GPIO_Port_TypeDef)geckoPort(config->pin), geckoIndex(config->pin));
}
