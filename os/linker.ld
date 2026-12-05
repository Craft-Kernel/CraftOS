/*
 * craftos runs at 32 mib, at the bottom of its own memory (USER_BASE in
 * abi.h), well above the kernel. os_end marks where it finishes, which is
 * where its heap begins.
 */

ENTRY(_start)

SECTIONS
{
    . = 0x02000000;

    .text BLOCK(4K) : ALIGN(4K) { *(.text*) }
    .rodata BLOCK(4K) : ALIGN(4K) { *(.rodata*) }
    .data   BLOCK(4K) : ALIGN(4K) { *(.data*) }
    .bss    BLOCK(4K) : ALIGN(4K) { *(COMMON) *(.bss*) }

    os_end = .;

    /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) }
}
