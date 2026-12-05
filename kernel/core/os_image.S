# the copy of craftos that the kernel loads at boot (see os.c). it's the
# whole of craftos.elf, copied in byte for byte, so the kernel is still one
# file that any multiboot bootloader can start.

.section .rodata
.balign 16
.global os_image_start
.global os_image_end
os_image_start:
    .incbin "build/craftos.elf"
os_image_end:
