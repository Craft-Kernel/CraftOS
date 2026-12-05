# system

Where CraftOS starts, and how it talks to the kernel. CraftOS runs in ring 3, so anything that
needs the hardware is a system call (`int 0x80`, with the numbers in `common/include/abi.h`).
The files here wrap those calls up so the rest of CraftOS can use plain functions like
`timer_ticks()` and `task_spawn()`.

| File         | What it is |
| ------------ | --- |
| `start.S`    | The first CraftOS code that runs, in ring 3, which calls `os_main` |
| `main.c`     | `os_main`: CraftOS's heap, the RAM disk and the shell, then the text console's side of the shell |
| `kernel.c`   | The hardware, through the kernel: the clock, keyboard, mouse, text screen, power, memory and the chimes |
| `tasks.c`    | Tasks, through the kernel: starting threads (and their stacks), the task list, and closing apps |
| `programs.c` | The background programs you can start: spin, primes and ticker |
