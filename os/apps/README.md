# apps

The desktop apps, one folder each. Most are split into a few files the same way:

- the main file (named after the app) holds the window and the app's state,
- `draw.c` draws it,
- `input.c` handles the mouse and keyboard,
- and a private header (also named after the app) lists what those files share.

Things only one file uses stay `static` in that file. Anything shared between an app's files
gets the app's prefix (`sol_` for Solitaire, `tet_` for Tetris and so on), so two apps can
both have, say, a `draw` without getting in each other's way.

| Folder | App |
| --- | --- |
| [`calc/`](calc) | Calculator |
| [`explorer/`](explorer) | Craft Explorer, the file manager |
| [`imgview/`](imgview) | Image Viewer |
| [`mines/`](mines) | Minesweeper |
| [`notepad/`](notepad) | Notepad |
| [`paint/`](paint) | Paint |
| [`recycle/`](recycle) | Recycle Bin |
| [`snake/`](snake) | Snake |
| [`solitaire/`](solitaire) | Solitaire |
| [`taskman/`](taskman) | Task Manager |
| [`terminal/`](terminal) | Terminal |
| [`tetris/`](tetris) | Tetris |

To add an app: make a folder here, fill out a `struct window`, declare it in
`os/include/gui/apps.h`, and add it to the lists in `os/gui` (the windows, the desktop icons and
the Start menu).
