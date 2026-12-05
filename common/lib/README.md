# lib

Small helpers the kernel and CraftOS both build in, since there's no C library underneath.

| File       | What it is |
| ---------- | --- |
| `string.c` | `strlen`, `memcpy`, `strcmp` and the rest of the string and memory functions |
| `format.c` | `ksnprintf`, used by everything that formats text |
| `heap.c`   | `kmalloc` and `kfree`. The kernel and CraftOS each have a heap of their own, built from this |
| `ip.c`     | Writing and reading IP addresses, and what each network error means |
