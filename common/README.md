# common

The little that the kernel and CraftOS share. The code here gets built twice, once into each
of them, since they're separate programs.

| Path | What it is |
| --- | --- |
| [`lib/`](lib) | String functions, `ksnprintf`, the heap and IP address helpers |
| `include/abi.h` | Everything both sides have to agree on: the system call numbers, where CraftOS's memory starts, the screen size, key codes, and the shapes of the things passed back and forth |
| `include/string.h`, `heap.h`, `ip.h`, `version.h` | The headers for `lib/`, and the version numbers |
