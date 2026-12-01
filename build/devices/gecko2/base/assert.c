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

#include <stdint.h>
#include "em_device.h"
#include "em_cmu.h"
#include "em_usart.h"

extern void *gThe;

/*
	Debug and instrument builds define DEBUG_EFM_USER. The SDK's own
	assertEFM is a silent loop, which on the VCOM console is indistinguishable
	from a hard fault: the instruments key is already printed, then nothing.
	Print on USART0 when that transmitter is already up, then stop.
*/

static void consolePuts(const char *s)
{
	if (0 == (CMU->CLKEN0 & CMU_CLKEN0_USART0))
		return;
	if (0 == (USART0->STATUS & USART_STATUS_TXENS))
		return;
	while (0 != *s) {
		if ('\n' == *s)
			USART_Tx(USART0, '\r');
		USART_Tx(USART0, (uint8_t)*s++);
	}
}

static void consoleHex(uint32_t value)
{
	char buf[9];
	int shift;

	for (shift = 28; shift >= 0; shift -= 4) {
		uint32_t nibble = (value >> shift) & 0xF;
		buf[(28 - shift) / 4] = (char)((nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10));
	}
	buf[8] = 0;
	consolePuts(buf);
}

static void consoleUnsigned(unsigned value)
{
	char digits[11];
	int n = 0;

	if (0 == (CMU->CLKEN0 & CMU_CLKEN0_USART0))
		return;
	if (0 == (USART0->STATUS & USART_STATUS_TXENS))
		return;
	if (0 == value)
		digits[n++] = '0';
	while ((0 != value) && (n < 10)) {
		digits[n++] = (char)('0' + (value % 10));
		value /= 10;
	}
	while (n > 0)
		USART_Tx(USART0, (uint8_t)digits[--n]);
}

static int faultChannel(void)
{
	return gThe
		&& (CMU->CLKEN0 & CMU_CLKEN0_USART0)
		&& (USART0->STATUS & USART_STATUS_TXENS);
}

static void faultBegin(void)
{
	if (!faultChannel())
		return;
	consolePuts("\r\n<?xs.");
	consoleHex((uint32_t)(uintptr_t)gThe);
	consolePuts("?>\r\n<xsbug><log>");
}

static void faultEnd(void)
{
	if (!faultChannel())
		return;
	consolePuts("&#10;</log></xsbug>\r\n");
}

void HardFault_Handler(void)
{
	faultBegin();
	consolePuts("fault: CFSR ");
	consoleHex(SCB->CFSR);
	faultEnd();
	for (;;)
		;
}

void assertEFM(const char *file, int line)
{
	const char *name = file ? file : "?";
	const char *scan;

	for (scan = name; 0 != *scan; scan++) {
		if (('/' == *scan) || ('\\' == *scan))
			name = scan + 1;
	}
	faultBegin();
	consolePuts("assert: ");
	consolePuts(name);
	consolePuts(":");
	consoleUnsigned(line < 0 ? 0 : (unsigned)line);
	faultEnd();
	for (;;)
		;
}
