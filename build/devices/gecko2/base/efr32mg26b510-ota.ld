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
 * Hand-written GCC script for EFR32MG26B510F3200IM68.
 * Flash 0x08000000 / 3200 KB, RAM 0x20000000 / 512 KB.
 * No bootloader. The image replaces the factory demo.
 * Pass heap and stack with --defsym=__HEAP_SIZE and --defsym=__STACK_SIZE.
 * SL_LEGACY_LINKER skips the ramfuncs copy. CMSIS __cmsis_start copies
 * .data and zeros .bss from the tables below, then enters newlib.
 */

MEMORY
{
  /* Used only when GECKO2_OTA=1. 8 KB stub, then two equal slots.
     Usable flash below NVM3, after the stub, is 372 pages. Equal
     slots take 186 pages (0x174000) each. NVM3 is the 40 KB region
     at the same address as the non-OTA script. */
  STUB (rx)   : ORIGIN = 0x08000000, LENGTH = 0x2000
  FLASH (rx)  : ORIGIN = 0x08002000, LENGTH = 0x174000
  NVM (rx)    : ORIGIN = 0x082EA000, LENGTH = 0xA000
  RAM (rwx)   : ORIGIN = 0x20000000, LENGTH = 0x00080000
}

__HEAP_SIZE = DEFINED(__HEAP_SIZE) ? __HEAP_SIZE : 0x7B800;
__STACK_SIZE = DEFINED(__STACK_SIZE) ? __STACK_SIZE : 0x2000;

ENTRY(Reset_Handler)

SECTIONS
{
  .ota_stub : {
    KEEP(*(.ota_stub_vectors))
    KEEP(*(.ota_stub_text))
    . = ALIGN(8);
  } > STUB
  ASSERT(SIZEOF(.ota_stub) <= LENGTH(STUB), "OTA stub overflowed its 8 KB page")

  .text :
  {
    KEEP(*(.vectors))
    *(.text*)
    KEEP(*(.init))
    KEEP(*(.fini))
    *(.rodata*)
    KEEP(*(.eh_frame*))

    . = ALIGN(4);
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array))
    PROVIDE_HIDDEN(__preinit_array_end = .);

    . = ALIGN(4);
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array))
    PROVIDE_HIDDEN(__init_array_end = .);

    . = ALIGN(4);
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array))
    PROVIDE_HIDDEN(__fini_array_end = .);

    . = ALIGN(4);
  } > FLASH

  .ARM.extab :
  {
    *(.ARM.extab* .gnu.linkonce.armextab.*)
  } > FLASH

  __exidx_start = .;
  .ARM.exidx :
  {
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
  } > FLASH
  __exidx_end = .;

  /* AT> FLASH reserves the load image so the tables that follow do not overlap it.
     __cmsis_start copies .data and zeros .bss from those tables, then enters newlib. */
  .data :
  {
    __data_start__ = .;
    *(.data*)
    . = ALIGN(4);
    __data_end__ = .;
  } > RAM AT> FLASH

  __etext = LOADADDR(.data);

  .bss :
  {
    . = ALIGN(4);
    __bss_start__ = .;
    *(.bss)
    *(.bss.*)
    *(COMMON)
    . = ALIGN(8);
    __bss_end__ = .;
  } > RAM

  .copy.table :
  {
    . = ALIGN(4);
    __copy_table_start__ = .;
    LONG(__etext)
    LONG(__data_start__)
    LONG((__data_end__ - __data_start__) / 4)
    __copy_table_end__ = .;
  } > FLASH

  .zero.table :
  {
    . = ALIGN(4);
    __zero_table_start__ = .;
    LONG(__bss_start__)
    LONG((__bss_end__ - __bss_start__) / 4)
    __zero_table_end__ = .;
  } > FLASH

  .heap (NOLOAD) :
  {
    . = ALIGN(8);
    __HeapBase = .;
    __end__ = .;
    end = __end__;
    _end = __end__;
    . = . + __HEAP_SIZE;
    __HeapLimit = .;
  } > RAM

  __StackTop = ORIGIN(RAM) + LENGTH(RAM);
  __INITIAL_SP = __StackTop;
  __STACK_LIMIT = __StackTop - __STACK_SIZE;
  __StackLimit = __STACK_LIMIT;
  PROVIDE(__stack = __StackTop);

  ASSERT(__STACK_LIMIT >= __HeapLimit, "RAM overflowed: heap plus stack exceeds SRAM")
  /* Tail addresses are from the start of the chip, not from slot A.
     NVM3 is 40 KB (NVM3_DEFAULT_NVM_SIZE), then xs_test, storage, and 16 KB unused. */
  .simee ORIGIN(NVM) (NOLOAD) :
  {
    linker_nvm_begin = .;
    KEEP(*(.simee))
  } > NVM
  __FlashTop = 0x08000000 + 0x00320000;
  PROVIDE(_XSTEST_start = 0x08000000 + 0x00320000 - 0x2C000);
  PROVIDE(_STORAGE_start = 0x08000000 + 0x00320000 - 0x24000);
  PROVIDE(_MODPREF_start = 0x08000000 + 0x00320000 - 0x4000);
  __ota_stub_start = ADDR(.ota_stub);
  PROVIDE(_OTA_SLOT_A = ORIGIN(FLASH));
  PROVIDE(_OTA_SLOT_B = ORIGIN(FLASH) + LENGTH(FLASH));
  PROVIDE(_OTA_SLOT_SIZE = LENGTH(FLASH));
  ASSERT(__ota_stub_start == ORIGIN(STUB), "OTA stub is not at the start of flash")
  ASSERT((LENGTH(FLASH) & 8191) == 0, "OTA slot is not a multiple of the flash page")
  ASSERT(SIZEOF(.simee) <= LENGTH(NVM), "NVM3 section exceeds the reserved pages")
  ASSERT(__zero_table_end__ <= ORIGIN(FLASH) + LENGTH(FLASH), "FLASH overflowed slot A")
  ASSERT(_OTA_SLOT_B + _OTA_SLOT_SIZE <= linker_nvm_begin, "OTA slot B overflowed into NVM3")
}
