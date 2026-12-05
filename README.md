# CraftOS (Craft Release 3)

CraftOS 0.3, on Craft Kernel 0.3. On top of Craft Release 2 it adds:

- **Tetris** and **Snake**
- **Paint** and the **Calculator**
- **Craft Explorer**, the file manager, with its own icon and a home folder with `images`,
  `videos`, `music`, `documents` and `downloads` folders in it
- **720p**: the desktop is 1280x720 now (it was 640x480), and only the parts of the screen
  that change get redrawn
- **Ring 3**: CraftOS is now its own program, running in user mode on top of the Craft Kernel,
  which protects its memory from it and starts it again if it crashes
- the AI bug fixes (see "AI Contribution (Bug Fix)" below)

Nothing else from newer versions of CraftOS is in this release: there's still no web browser
(no HTML, CSS or JavaScript), no HTTPS, no saving to a disk, no Run app, and only CraftOS's own
`.cimg` pictures. The Start menu is Release 2's. The kernel on its own is next to it in
`../Craft Kernel`.

CraftOS runs on the Craft Kernel, a hobby x86 (32-bit) kernel written from scratch in C with a
little assembly. It boots through Multiboot, so QEMU can load it directly without a disk image.

CraftOS always boots into a text-mode shell. Type `ui` to start the desktop, a simple one in
the style of mid-90s operating systems, and use Start > Text Mode (or `ui exit` in its
terminal) to come back. Underneath both is the Craft Kernel, a preemptive multitasking kernel
with memory protection, and CraftOS runs on top of it as a separate program, in user mode.
CraftOS brings a task manager and a RAM disk laid out like a Linux system, the CraftOS way.

![The desktop](screenies/screenshot-desktop.png)

![The Start menu](screenies/screenshot-start-menu.png)

![Tetris](screenies/screenshot-tetris.png)

![Snake](screenies/screenshot-snake.png)

![Paint](screenies/screenshot-paint.png)

![The Calculator](screenies/screenshot-calc.png)

![Craft Explorer](screenies/screenshot-explorer.png)

![The terminal](screenies/screenshot-terminal.png)

![Booting in text mode](screenies/screenshot-text-mode.png)

![CraftOS crashing, and the kernel starting it again](screenies/screenshot-crash.png)

## How it fits together

Craft starts in four steps:

1. **Boot starts.** A Multiboot bootloader (GRUB, or QEMU's `-kernel`) loads the kernel at 1 MiB.
2. **The kernel starts.** It brings up the CPU tables, the drivers, memory protection, the
   scheduler and the network, printing `[ OK ]` as each one works.
3. **The kernel starts CraftOS.** CraftOS is its own program (`craftos.elf`), and a copy of it
   is built into the kernel. The kernel copies it into CraftOS's own memory and starts its
   first thread in ring 3.
4. **CraftOS is ready.** CraftOS sets up its own things (its heap, the RAM disk, the shell) and
   prints its own `[ OK ]` lines, and the shell takes over.

The kernel only does what needs the hardware or has to be protected. CraftOS does
everything you see and use, and it can only reach the kernel through system calls:

| The Craft Kernel (`kernel/`, ring 0) | CraftOS (`os/`, ring 3) |
| --- | --- |
| Booting, the GDT, TSS and interrupts | The shell and all its commands |
| Paging: memory below 32 MiB is the kernel's, and ring 3 can't touch it | The desktop, its windows and every app |
| The scheduler, for kernel threads and CraftOS's threads | The RAM disk and the folder layout |
| Drivers: timer, keyboard, mouse, clock, PCI, the network card, the SB16 sound card, screen modes, power | Drawing, fonts and pictures |
| The network stack, from Ethernet up to TCP, DHCP and DNS | HTTP |
| System calls (`int 0x80`) and loading CraftOS | Its own heap, in its own memory |

If CraftOS crashes (a page fault, a divide by zero, anything), the kernel isn't hurt: it
says what happened on the text screen, closes anything CraftOS left open, and starts a fresh
copy. `crash` and `crash kernel` (which tries to write over the kernel's memory) show it.
The list of system calls, and everything else both sides have to agree on, is in
`common/include/abi.h`.

## What it does

- Sets up its own stack and calls `kernel_main` (`kernel/core/boot.S`)
- Flat GDT with ring 0 and ring 3 segments and a TSS, an IDT with all 32 CPU exceptions and a
  system call gate, and the 8259 PIC remapped to vectors 32-47
- Paging with 4 MiB pages: the kernel's memory is supervisor-only, CraftOS's memory and the
  screen are open to ring 3, and the kernel checks every pointer a system call hands it
- PIT timer at 100 Hz, PS/2 keyboard and wheel mouse drivers, and the CMOS real-time clock
- Preemptive multitasking: kernel threads and CraftOS's ring 3 threads, each with its own
  kernel stack, switched round robin on every timer tick, plus an idle thread, sleeping,
  waiting for input, and per-task CPU use
- A shell that runs both on the text console and in the desktop's Terminal app. Every command
  gets saved to `~/cmd-history`, and the up and down keys bring earlier ones back. Commands
  live in `/bin`, so `help` lists that folder:
  - files: `ls`, `cd`, `pwd`, `cat`, `echo ... > file`, `mkdir`, `touch`, `rm`, `mv`, `trash`
  - tasks: `ps`, `kill`, `pause`, `resume`, `sleep`, `taskman`, plus the background programs
    `spin`, `primes` and `ticker`
  - system: `ui`, `uname`, `whoami`, `hostname`, `date`, `uptime`, `free`, `clear`, `crash`,
    `reboot`, `shutdown`
  - network: `ifconfig`, `dhcp`, `ping`, `host` (DNS lookup) and `wget` (saves an `http://`
    page to a file). In the desktop's Terminal these run as a background job, so the desktop
    keeps going while they wait
  - desktop only: `edit`, `files`, `view`, `paint`, `calc`, `mines`, `solitaire`, `tetris`,
    `snake`, `exit`
- 1280x720 32-bit graphics through the Bochs VGA interface, double-buffered and clipped, and a
  clean switch back to 80x25 text mode (VGA registers and font restored). The kernel switches
  modes and lets CraftOS at the pixels; CraftOS does all the drawing. Only the parts of the
  screen that changed get redrawn: an app's animation redraws its own window, and the clock
  just the taskbar
- A desktop with:
  - a grid of 48 px app icons that open windows on double-click, followed by the files in
    `~/Desktop`, which open the same way
  - drag and drop for files: pick up a file on the desktop or in Craft Explorer and drop it on
    a folder to move it inside, on a Craft Explorer window to move it into the folder it's
    showing, on the empty desktop to move it to `~/Desktop`, or on the Recycle Bin icon or
    window to bin it. A chip next to the pointer shows the file and what letting go will do,
    the spot it would land on lights up, and Escape cancels
  - windows you can drag, resize from the right or bottom edge (or the corner), minimize to
    the taskbar, maximize (button or double-click the title bar) and close
  - F11 full screen for the focused window, covering the taskbar
  - scrollbars with arrow buttons, page clicks and a draggable thumb, plus the mouse wheel and
    the Up, Down, PgUp and PgDn keys
  - a glassy see-through taskbar with a round Start orb, pinned Craft Explorer, Terminal,
    System and Minesweeper buttons (a green light under one means it's running), one button
    per open window, and a clock
  - a Start menu listing every app with its icon, then Text Mode, Restart, and Shut Down, which
    powers off QEMU, Bochs and VirtualBox
- Apps:
  - **Task Manager** (Ctrl+Alt+Del): every task with its PID, state, CPU use, CPU time and
    status, and buttons to end, pause or resume one, or start a background program
  - **Terminal**: the shell, with a `crafter@craftbox:~$` prompt and scrollback
  - **Craft Explorer** (the file manager, `files` in the terminal): browse folders, make new
    folders and files, delete (to the Recycle Bin), double-click to open, and drag files onto
    folders, other windows, the desktop or the Recycle Bin
  - **Notepad**: edits a copy of a file with New, Save and Save As (a star in the title means
    unsaved changes), and asks before closing or opening something else over unsaved work
  - **Paint**: a 320x224 canvas with pencil, brush, eraser and fill, a 16 color palette, Open
    for any `.cimg`, and Export, which saves the painting as a `.cimg` the Image Viewer opens
  - **Calculator**: add, subtract, multiply, divide, percent, +/- and backspace, with a green
    seven-segment display, = repeating the last operation, and keyboard input (digits, `.`,
    `+ - * /`, Enter, Backspace, Esc to clear). CraftOS keeps clear of floating point there, so
    it works in fixed point: 12 digits before the point and 6 after; bigger results and
    dividing by zero show Error
  - **Tetris**: the blocks, icon and window from the CraftOS Tetris design. Left and Right
    move, Up or X turns clockwise, Z turns the other way, Down pulls the piece down and Space
    drops it. A ghost shows where it'll land, pieces come from a shuffled bag of seven, and
    every 10 lines is a faster level. Scoring is 100, 300, 500 or 800 times the level for 1 to
    4 lines, plus 1 a row for pulling down and 2 a row for dropping. P pauses (so does
    minimizing), N starts over
  - **Snake**: the sprites, icon and window from the CraftOS Snake design. The arrows steer
    (pressing one starts the game), and two quick presses between steps both count. Every
    apple is 10 points and a cell longer, and every 3 apples is a little faster. P pauses (so
    does switching to another window), N starts over
  - **Solitaire**: Klondike, with the cards, backs and table from the CraftOS Solitaire
    design. Drag cards between piles, click the deck to deal one or three at a time,
    double-click a card to send it to its foundation, and right-click to send up everything
    that can go. Once every card is face up the rest play themselves, and a win ends with the
    bouncing-card cascade. The Game menu has New Game (N), Undo (U or Backspace), draw one or
    three, and a green or blue card back, with Windows-style scoring and a timer
  - **Minesweeper**: Beginner (9x9) and Intermediate (16x16), a safe first click, right-click
    flags, double-click a number to clear around it, a mine counter, a timer and a face to restart
  - **Recycle Bin**: deleting in Craft Explorer, dragging onto the bin (its desktop icon or its
    window), or `trash` in the shell moves things to `~/.trash`; the Recycle Bin lists them
    with where they came from, and can restore them, delete them for good, or empty the bin
    (both ask first)
  - **Image Viewer** (`view`, or double-click a `.cimg`), **System** (memory, uptime) and
    **Welcome**
- Networking: a PCI bus scan, an RTL8139 ethernet driver, and an IPv4 stack with ARP, ICMP
  (ping, and answering pings), UDP, a DHCP client (run at boot), a DNS resolver with a small
  cache, client-side TCP and an HTTP/1.1 client for plain `http://` (redirects, chunked bodies)
- A RAM disk (256 entries; files keep their first 4 KiB in place and can grow to 1 MiB) with
  read-only files, live files that are generated each time they're read, and blobs (read-only
  files of any size, like images)
- A look based on the CraftOS Status Icons and App Icons designs: glossy green title bars with a
  red close button, cream window bodies, rounded buttons, and app icons on the desktop, title
  bars, taskbar and Start menu
- Smooth, proportional UI text in DejaVu Sans (10 and 12 px, regular and bold, plus 20 px for
  Snake's messages); the Terminal and Notepad keep the fixed-width VGA font
- Status icons (info, question, warning, fail) in dialogs: the Stop CraftOS warning, Restart and
  Shut Down confirmations, and error messages from Craft Explorer, the Task Manager and the
  Image Viewer
- Images: the CraftOS wallpaper, the Craft cube icon, the status icons, the app icons and the
  game sprites are built into CraftOS as `.cimg` files under `/usr/share`, decoded at runtime
  and drawn with alpha blending
- A kernel panic screen: the whole text screen turns red with a Craft Kernel banner, "KERNEL
  PANIC!" and the reason, plus the registers for a CPU exception, then the CPU halts. If the
  desktop was up, it switches back to text mode first. Only a fault in the kernel itself
  gets here now; when CraftOS crashes, the kernel restarts it instead

## Sound

The kernel drives a Sound Blaster 16 (`kernel/drivers/sb16.c`), and CraftOS plays three soft
chimes on it: one when it starts, one when the desktop opens, and one when a dialog pops up.
Each is a few bell-like notes mixed by the driver itself, played in the background so nothing
waits for them. `make run` gives QEMU the card through PulseAudio, which WSLg has; use
`make run AUDIO=sdl` or `AUDIO=none` if that doesn't work for you. Without a card, boot says so
and everything stays quiet.

## The network

QEMU's `-nic user,model=rtl8139` (already in `make run`) gives CraftOS its network card and a
private network with a DHCP server. At boot it gets an address (10.0.2.15 under QEMU); `dhcp`
asks again. Then, for example:

```
ifconfig
ping 10.0.2.2
host example.com
wget example.com
cat index.html
```

`wget` follows redirects and names the file after the last part of the address (or
`index.html`); `wget URL FILE` picks the name. Pages come back as they are, since there's no
HTML here. `https://` addresses are refused: HTTPS isn't in this release. QEMU's own address,
10.0.2.2, is the computer running it, so a web server there (`python -m http.server`) can be
fetched with `wget 10.0.2.2:8000`.

## Tasks

`ps` (or `cat /proc/tasks`) shows something like:

```
  PID  SIDE    STATE     CPU   TIME  NAME        INFO
    0  kernel  ready      0%   0:43  idle
    1  kernel  sleeping   0%   0:00  kernel
    2  craftos running    0%   0:01  desktop
    7  craftos app         -      -  terminal
    8  craftos sleeping   0%   0:00  ticker      3 ticks, see /tmp/ticker.log
    9  craftos ready    100%   0:03  spin        1281100k loops
```

- Pid 0 is the kernel's idle thread, and pid 1 is the kernel's own thread, which starts
  CraftOS and keeps an eye on it. CraftOS can see them but can't pause or kill them.
- The first CraftOS thread (`craftos`, renamed `shell` or `desktop` while it runs them) is
  CraftOS itself. Killing it brings up a warning first (a dialog in the desktop, a y/n
  question on the text console); saying yes stops CraftOS, and the kernel starts it again.
- `spin`, `primes` and `ticker` are background programs: typing the name starts one as a
  CraftOS thread, running in ring 3.
- Open desktop windows are listed as `app` tasks. They run inside the desktop's thread, so
  they can't be paused, but ending one closes its window.
- `kill`, `pause` and `resume` take PIDs or names.

## The file system

| Folder           | What's in it                                                          |
| ---------------- | --------------------------------------------------------------------- |
| `/bin`           | One read-only file per command and program, holding its usage line    |
| `/boot`          | `craft-kernel.info`: where the kernel was loaded, and where its memory ends and CraftOS's begins |
| `/dev`           | `null` (swallows writes), plus live `clock` and `mouse`              |
| `/etc`           | `hostname` (edit it to rename the machine), `motd`, `os-release`      |
| `/home/crafter`  | Your home folder, `~`: `readme.txt`, `notes.txt`, `projects/`, `images/`, `videos/`, `music/`, `documents/`, `downloads/`, `Desktop/` (shown on the desktop), and `.trash/` (the Recycle Bin) |
| `/proc`          | Live `version`, `uptime`, `meminfo`, `cpuinfo`, `tasks`, `net` and `pci` |
| `/tmp`           | Scratch space (`ticker` writes its log here)                          |
| `/usr/share/doc` | `keys.txt` and `layout.txt`                                           |
| `/usr/share/solitaire` | Solitaire's card sheets: `cards.cimg` (the 52 faces) and `extras.cimg` (backs and empty slots) |
| `/usr/share/tetris` | Tetris's block sheet: `blocks.cimg` (blue, green, orange, red, ghost and empty, 16 px each) |
| `/usr/share/snake` | Snake's sprite sheet: `sprites.cimg` (head, body, turn, tail, apple and two field tiles, 28 px each) |
| `/var/log`       | `boot.log`, the real messages from this boot                          |

Everything outside `/home/crafter`, `/etc`, `/tmp` and `/var` is read-only. It all lives in
RAM, so it resets on every boot (and whenever CraftOS restarts).

### Your own files

To have your own pictures, music, videos or documents waiting in your home folder at boot,
put them in the matching folder under `home/` (`home/images`, `home/videos`, `home/music`,
`home/documents` or `home/downloads`), add a line for each to `os/fs/files.S`, and rebuild:

```
HOME_FILE "images/photo.cimg", "home/images/photo.cimg"
```

The first part is where it goes inside `/home/crafter`, the second is the real file. Names
can be up to 23 characters. These files can be moved, renamed and deleted like any of yours,
but not edited. `.cimg` pictures open in the Image Viewer (convert others with
`tools/assets/img2cimg.py` first); music and videos can't be played yet, so opening one just
says so. Everything listed is built into CraftOS (and so into the kernel's copy of it), so big
files make both big too. `home/images/craft-explorer.cimg` is there as an example.

## Images

The images come from `../Craft Assets` and are converted ahead of time into CraftOS's own
`.cimg` format (in `assets/`), which `os/fs/assets.S` builds into CraftOS. To change one,
convert it again and rebuild:

```sh
python tools/assets/img2cimg.py "../Craft Assets/CraftOS Wallpaper.png" assets/wallpapers/wallpaper.cimg --size 1280x720 --fit cover --format rgb
python tools/assets/img2cimg.py "../Craft Assets/craft-block-1x1.png" assets/icons/craft/craft-32.cimg --size 32x32 --trim
```

The status icons and app icons were rendered from the CraftOS Status Icons and App Icons
designs, then converted the same way. Craft Explorer's icon (the folder with a magnifying
glass) comes from the CraftOS File Manager Icon design, and the Calculator's is the blue
calculator tile. Tetris's blocks and Snake's sprites come from the CraftOS Tetris and Snake
designs, whose PNGs are in `../Craft Assets/tetris` and `../Craft Assets/snake`.

Solitaire's cards come from the CraftOS Solitaire design, whose PNGs are in
`../Craft Assets/solitaire`. `tools/assets/make-solitaire-cards.sh` shrinks them to 71 x 99
and packs them into `assets/games/solitaire/sol-cards.cimg` and
`assets/games/solitaire/sol-extras.cimg` (it needs ImageMagick).

The UI font is DejaVu Sans, from `../Craft Assets/fonts` (its license is
`DejaVu-LICENSE.txt` there). Its glyphs were drawn by a browser's text renderer with grayscale
smoothing and packed into `.cfnt` files in `assets/fonts`: a small table of glyph widths plus a
0-255 coverage value per pixel, which CraftOS blends over whatever is underneath.

The converter only needs Python's standard library. `--format rgb` suits photos and gradients,
and the default run-length format suits icons.

## AI Contribution (Bug Fix)

Bug fixes in CraftOS made by an AI, the same ones that went into Craft Release 2, moved to
where the code lives now. Every one is marked in the code with a comment starting
`AI Contribution (Bug Fix)`, so they're easy to find with a search. The Craft Kernel got the
ones that apply to it too (TCP, networking, the network card and the heap); its README lists
them.

Stability:

- **Killed network commands**: killing a `wget` or `ping` running in the Terminal used to leave
  the Terminal ignoring every key, and kept its connection open forever (after eight, nothing
  could connect). Now the Terminal prints `[stopped]` and carries on, the kernel closes a
  killed thread's connections (and all of CraftOS's when it restarts), and the next fetch frees
  the download buffer a killed one left behind (`os/shell/network.c`,
  `os/apps/terminal/window.c`, `os/net/http.c`, `kernel/core/task.c`, `kernel/net/tcp.c`)
- **The RAM disk and two threads**: the desktop and a background `wget` could both be partway
  through changing the RAM disk at once. Each file system call now runs without being swapped
  out partway (`os/fs/fs.c`)
- **Kernel stacks**: the network's interrupt code no longer borrows 3 KiB of whatever stack it
  lands on, and running out of stack now panics with the task's name instead of quietly
  breaking the next thread (`kernel/core/task.c`, `kernel/net/net.c`, `kernel/net/tcp.c`)
- **Interrupts off for too long**: a download no longer copies megabytes around with
  interrupts off (TCP now uses one fixed 64 KiB buffer and tells the server how much room is
  left), and the network card gives up on a stuck send after about 2 ms instead of 100 ms
  (`kernel/net/tcp.c`, `kernel/drivers/rtl8139.c`)

Other bugs:

- **TCP** acknowledged data it had thrown away, so downloads could come out with holes
- **Notepad** opened only the first 16 KiB of a bigger file, and saving deleted the rest. Now
  it says the file is too big. It also double checks the file a question was about
- **Solitaire**: undo in the middle of a drag could crash the game
- **Networking**: packets with a broken IP header, and stale handlers left on port 0
- **Recycle Bin**: restoring from deep folders, and binning a second file with a long name
- **File system**: oversized writes are refused instead of cut short, and bad paths are refused
- **Clock**: noon and midnight were swapped when the CMOS clock runs in 12 hour mode
- **Craft Explorer / Recycle Bin** checked the wrong file ids before dragging or deleting
- **Heap**: more checks against corrupted or bogus blocks

## Building

One-time setup, on Ubuntu (or WSL Ubuntu):

```sh
sudo apt update && sudo apt install -y build-essential gcc-multilib qemu-system-x86
```

or on Fedora, where the 32-bit C headers (`gnu/stubs-32.h`) are their own package:

```sh
sudo dnf install -y gcc make binutils glibc-devel.i686 libgcc.i686 qemu-system-x86
```

ImageMagick (`imagemagick` / `ImageMagick`) is only needed to rebuild the Solitaire cards.

Then, from this folder:

```sh
make          # builds build/craftos.elf, then build/craft-kernel.elf with CraftOS inside
make run      # boots it in a QEMU window, with the network card
```

If no QEMU window shows up from WSL, install QEMU for Windows and run
`qemu-system-i386 -m 256M -kernel build/craft-kernel.elf -rtc base=localtime -nic user,model=rtl8139`
from this folder. The `-nic` part gives CraftOS its network card; without it everything else
still works, offline. CraftOS needs at least 64 MiB of memory.

## Layout

Everything is sorted into folders, and each folder has a README saying what's in it.

| Path | What it is |
| --- | --- |
| [`kernel/`](kernel) | The Craft Kernel: [`core`](kernel/core) (booting, interrupts, paging, tasks, system calls, starting CraftOS), [`drivers`](kernel/drivers), [`net`](kernel/net) (Ethernet up to TCP) and [`include`](kernel/include) |
| [`os/`](os) | CraftOS: [`system`](os/system) (startup and the system call wrappers), [`graphics`](os/graphics), [`images`](os/images), [`fs`](os/fs), [`net`](os/net) (HTTP), [`shell`](os/shell), [`gui`](os/gui), [`apps`](os/apps) (one folder per app) and [`include`](os/include) |
| [`common/`](common) | Code both sides build in (strings, `ksnprintf`, the heap, IP addresses) and the headers they share, including `abi.h` |
| [`assets/`](assets) | The pictures and fonts built into CraftOS |
| [`home/`](home) | Your own files, to be built into `/home/crafter` |
| [`tools/`](tools) | Scripts for making assets |
| [`screenies/`](screenies) | The screenshots |
| `kernel/linker.ld` | Places the kernel at 1 MiB |
| `os/linker.ld` | Places CraftOS at 32 MiB |
| `Makefile` | Builds `os/` into `build/craftos.elf`, then `kernel/` (with that inside) into `build/craft-kernel.elf` |

## AI Use in Craft.

AI was used in the following:

- commenting - im lazy
- README writing - im also lazy
