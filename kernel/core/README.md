# core

The core of the kernel: getting from the bootloader to a running system, starting CraftOS, and
keeping it all running.

| File           | What it is |
| -------------- | --- |
| `boot.S`       | The Multiboot header and the entry point the bootloader jumps to |
| `interrupts.S` | Loading the GDT and IDT, the interrupt entry stubs (system calls included), and switching task stacks |
| `kernel.c`     | `kernel_main`, which starts everything up, then hands over to `os.c` |
| `gdt.c`        | Segment descriptors for ring 0 and ring 3, and the TSS |
| `idt.c`        | The interrupt table, the exception handler (a fault in ring 3 stops CraftOS, not the kernel), IRQ dispatch and the panic screen |
| `paging.c`     | Memory protection, with 4 MiB pages, and checking the pointers system calls are handed |
| `syscall.c`    | The system calls: every way CraftOS can ask the kernel for something |
| `os.c`         | Loading CraftOS, starting its first thread in ring 3, and starting it again if it stops |
| `os_image.S`   | The copy of `craftos.elf` built into the kernel |
| `screen.c`     | Switching the graphics card between 80x25 text and 1280x720 |
| `pic.c`        | Setting up the 8259 interrupt controller |
| `timer.c`      | The PIT timer, ticking 100 times a second |
| `task.c`       | The scheduler and the task table, for kernel threads and CraftOS's threads |
| `random.c`     | The entropy pool, stirred by interrupt timing |
| `power.c`      | Rebooting and powering off |
| `console.c`    | VGA text and serial output, `kprintf`, and the boot log |
