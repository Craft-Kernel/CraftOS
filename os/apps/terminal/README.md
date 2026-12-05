# Terminal

The shell in a window. The commands themselves are in [`os/shell`](../../shell). Shared names start with `term_`.

| File         | What it is |
| ------------ | --- |
| `terminal.h` | What the Terminal's files share |
| `terminal.c` | The text the shell writes, line by line |
| `window.c`   | Drawing the text and the prompt, and the keyboard, mouse and scrolling |
