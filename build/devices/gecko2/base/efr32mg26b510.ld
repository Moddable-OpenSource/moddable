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
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 0x00320000
  RAM (rwx)   : ORIGIN = 0x20000000, LENGTH = 0x00080000
}

__HEAP_SIZE = DEFINED(__HEAP_SIZE) ? __HEAP_SIZE : 0x7B800;
__STACK_SIZE = DEFINED(__STACK_SIZE) ? __STACK_SIZE : 0x2000;

ENTRY(Reset_Handler)

SECTIONS
{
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
  /* Tail of flash, 8 KB pages: NVM3 40 KB (key-value, Bluetooth bonds, PSA ITS), xs_test 32 KB, littlefs storage 128 KB, 16 KB unused. */
  __FlashTop = ORIGIN(FLASH) + LENGTH(FLASH);
  linker_nvm_begin = ORIGIN(FLASH) + LENGTH(FLASH) - 0x36000;		/* NVM3_DEFAULT_NVM_SIZE in nvm3_default_config.h */
  .simee linker_nvm_begin (NOLOAD) :
  {
    KEEP(*(.simee))
  } > FLASH
  _XSTEST_start = ORIGIN(FLASH) + LENGTH(FLASH) - 0x2C000;
  _STORAGE_start = ORIGIN(FLASH) + LENGTH(FLASH) - 0x24000;
  _MODPREF_start = ORIGIN(FLASH) + LENGTH(FLASH) - 0x4000;
  ASSERT(SIZEOF(.simee) <= 0xA000, "NVM3 section exceeds the reserved pages")
  ASSERT(__zero_table_end__ <= linker_nvm_begin, "FLASH overflowed into NVM3 pages")
}
