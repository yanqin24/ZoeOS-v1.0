/* ZoeOS linker script — place the kernel at physical address 0x1000 */
ENTRY(_start)

SECTIONS
{
    . = 0x1000;

    .text : {
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    _bss_start = .;
    .bss : {
        *(COMMON)
        *(.bss*)
    }
    _bss_end = .;
}
