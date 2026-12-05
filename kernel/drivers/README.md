# drivers

The hardware drivers. Only the kernel can talk to hardware; CraftOS asks it through system
calls. (Switching the graphics card's mode is in [`core/screen.c`](../core/screen.c).)

| File         | What it is |
| ------------ | --- |
| `keyboard.c` | The PS/2 keyboard, with a US layout, shift, caps lock and the arrow keys |
| `mouse.c`    | The PS/2 mouse, with wheel support |
| `pci.c`      | Scanning the PCI bus for devices |
| `rtc.c`      | The CMOS real-time clock |
| `rtl8139.c`  | The RTL8139 network card |
| `sb16.c`     | The Sound Blaster 16: 16-bit sound through ISA DMA, and the boot, desktop and dialog chimes |
