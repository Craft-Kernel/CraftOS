# graphics

Getting pixels on the screen.

| File     | What it is |
| -------- | --- |
| `gfx.c`  | Asking the kernel for 1280x720 graphics mode (and back), the back buffer, redrawing only what changed, clipped drawing, blending pictures, drawing text, and the mouse cursors |
| `font.c` | Loading the smooth `.cfnt` fonts (drawing them is in `gfx.c`) |
