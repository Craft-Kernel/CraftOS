# os

CraftOS itself: everything you see and use. It's built as its own program, `craftos.elf`,
which the kernel loads at 32 MiB and runs in ring 3. It can't touch the hardware or the
kernel's memory; anything like that goes through a system call (see [`system/`](system)).
Each folder has its own README.

| Folder | What's in it |
| --- | --- |
| [`system/`](system) | Where CraftOS starts, and the wrappers around the kernel's system calls |
| [`graphics/`](graphics) | Drawing, redrawing only what changed, and the smooth fonts |
| [`images/`](images) | Loading `.cimg` pictures |
| [`fs/`](fs) | The RAM disk, the folder layout, the Recycle Bin, and the files built into CraftOS |
| [`net/`](net) | Plain HTTP, on top of the kernel's TCP |
| [`shell/`](shell) | The shell and its commands |
| [`gui/`](gui) | The desktop: windows, icons, the taskbar, the Start menu and dialogs |
| [`apps/`](apps) | The apps, one folder each |
| [`include/`](include) | CraftOS's headers |
| `linker.ld` | Places CraftOS at 32 MiB |

The Makefile builds every `.c` and `.S` it finds under here, so a new file just needs to be
put in the right folder.
