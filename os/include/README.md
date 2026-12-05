# include

CraftOS's headers, sorted into folders. Every folder here (and `common/include`) is on
CraftOS's include path, so code just writes `#include <fs.h>` or `#include <gui.h>` without
naming the folder. The kernel's headers are separate, in `kernel/include`, and CraftOS never
sees them.

| Folder | Headers |
| --- | --- |
| `system/` | `sys.h` (making system calls), `cpu.h` (the clock, keyboard, mouse, power), `task.h`, `io.h` (`irq_save`, which in CraftOS just asks not to be swapped out), `console.h`, `random.h`, `programs.h`, `sound.h` (the chimes) |
| `fs/` | `fs.h`, `sysfiles.h`, `trash.h` |
| `net/` | `net.h` (the kernel's network calls), `http.h` |
| `graphics/` | `gfx.h`, `font.h`, `image.h` |
| `shell/` | `shell.h` |
| `gui/` | `gui.h` (windows and the drawing pieces apps use), `apps.h` (every app's window) |

Headers that only one part of the code needs, like an app's private header, live next to
that code instead.
