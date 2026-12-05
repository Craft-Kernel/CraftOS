# gui

The CraftOS desktop. Apps plug in by filling out a `struct window` (see `os/include/gui/gui.h`),
and everything else, from window frames to the Start menu, is done here.

| File          | What it is |
| ------------- | --- |
| `desktop.h`   | What the desktop's files share |
| `gui.c`       | The windows: frames, title bars and their buttons, stacking, focus, and the loop that runs the desktop |
| `widgets.c`   | The drawing pieces every app uses: text, buttons, icons, gradients and scrollbars |
| `icons.c`     | The desktop icons: the apps, and the files in `~/Desktop` |
| `startmenu.c` | The Start menu: what's in it, and drawing it |
| `taskbar.c`   | The glassy taskbar: the Start orb, pinned apps, window buttons and the clock |
| `drag.c`      | Dragging files onto folders, windows, the desktop and the Recycle Bin |
| `input.c`     | The mouse and keyboard: pressing, dragging, double clicks, keys and the wheel |
| `welcome.c`   | The Welcome and System windows |
| `dialog.c`    | Dialogs: yes/no questions, messages and text prompts, with the status icons |
