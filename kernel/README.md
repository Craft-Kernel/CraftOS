# kernel

The Craft Kernel. It runs in ring 0, owns the hardware, and keeps its own memory (everything
below 32 MiB) out of CraftOS's reach. Once it's up, it loads CraftOS and starts it in ring 3,
and from then on CraftOS can only reach it through system calls. See the main README's "How it
fits together".

| Folder | What's in it |
| --- | --- |
| [`core/`](core) | Booting, interrupts, paging, tasks, system calls, and starting CraftOS |
| [`drivers/`](drivers) | The keyboard, mouse, PCI bus, clock, network card and sound card |
| [`net/`](net) | The network stack, from Ethernet up to TCP |
| [`include/`](include) | The kernel's headers (CraftOS never sees these) |
| `linker.ld` | Places the kernel at 1 MiB |
