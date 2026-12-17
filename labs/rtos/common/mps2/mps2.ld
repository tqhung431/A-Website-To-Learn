/*
 * Linker script for QEMU mps2-an385 (Cortex-M3): code in the 4 MiB SSRAM at
 * 0x00000000 (playing the role of flash), data in the 4 MiB SRAM at 0x20000000.
 */
ENTRY(Reset_Handler)

MEMORY
{
	FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
	RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

_estack = ORIGIN(RAM) + LENGTH(RAM); /* the stack grows down from the end of RAM */

SECTIONS
{
	.text : {
		KEEP(*(.vectors))  /* must be first: initial SP and reset vector at address 0 */
		*(.text*)
		*(.rodata*)
		. = ALIGN(4);
	} > FLASH

	/* .data runs from RAM (VMA) but its initial values are stored in flash (LMA). */
	.data : {
		_sdata = .;
		*(.data*)
		. = ALIGN(4);
		_edata = .;
	} > RAM AT > FLASH
	_sidata = LOADADDR(.data);

	.bss (NOLOAD) : {
		_sbss = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_ebss = .;
	} > RAM

	_end = .;
}
