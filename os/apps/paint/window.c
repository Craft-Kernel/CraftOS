#include "paint.h"

/*
 * drawing the toolbox, the palette and the canvas, and the mouse and
 * keyboard.
 */

static struct image canvas = { CANVAS_W, CANVAS_H, paint_pixels };
static int last_x = -1, last_y = -1;
static bool started;

static const uint32_t palette[16] = {
    0x000000, 0x808080, 0xC0C0C0, 0xFFFFFF,
    0x800000, 0xFF0000, 0xFF8000, 0xFFFF00,
    0x008000, 0x00E000, 0x2E8B4F, 0x00FFFF,
    0x000080, 0x0000FF, 0x800080, 0x8B4513,
};

static const struct {
    const char *label;
    int x, w;
} buttons[BTN_COUNT] = {
    [BTN_PENCIL] = { "Pencil", 2, 56 },
    [BTN_BRUSH] = { "Brush", 60, 50 },
    [BTN_ERASER] = { "Eraser", 112, 56 },
    [BTN_FILL] = { "Fill", 170, 40 },
    [BTN_CLEAR] = { "Clear", 218, 50 },
    [BTN_OPEN] = { "Open...", 270, 62 },
    [BTN_EXPORT] = { "Export...", 334, 74 },
};

/* ---- the window ---- */

static int canvas_x(int cw)
{
    return (cw - CANVAS_W) / 2;
}

/*
 * draws paint: the toolbar (with the current tool pressed in), the canvas in
 * a sunken frame, and the current colour and the palette along the bottom.
 */
void paint_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    if (!started) {
        paint_clear_canvas();
        started = true;
    }

    for (int i = 0; i < BTN_COUNT; i++)
        ui_button(cx + buttons[i].x, cy + 2, buttons[i].w, BUTTON_H, buttons[i].label, i == paint_tool);

    int x0 = cx + canvas_x(cw), y0 = cy + CANVAS_Y;
    gfx_bevel(x0 - 2, y0 - 2, CANVAS_W + 4, CANVAS_H + 4, false);
    gfx_blit(x0, y0, &canvas);

    /* the current colour, then the palette, along the bottom */
    int py = cy + ch - SWATCH - 4;
    gfx_fill(cx + 4, py - 2, 26, SWATCH + 4, paint_color);
    gfx_bevel(cx + 4, py - 2, 26, SWATCH + 4, false);
    for (int i = 0; i < 16; i++) {
        int sx = cx + 38 + i * (SWATCH + 2);
        gfx_fill(sx, py, SWATCH, SWATCH, palette[i]);
        gfx_bevel(sx, py, SWATCH, SWATCH, false);
    }
    ui_text(cx + 38 + 16 * (SWATCH + 2) + 6, py + 1, "320 x 224", C_BLACK);
}

/*
 * a click: a toolbar button (pick a tool, clear, open or export), a colour in
 * the palette, or the canvas itself, where it starts drawing with the current
 * tool.
 */
bool paint_click(struct window *win, int x, int y, bool double_click)
{
    (void)double_click;
    last_x = -1;

    if (y >= 2 && y < 2 + BUTTON_H) {
        for (int i = 0; i < BTN_COUNT; i++) {
            if (x < buttons[i].x || x >= buttons[i].x + buttons[i].w)
                continue;
            if (i <= BTN_FILL)
                paint_tool = i;
            else if (i == BTN_CLEAR)
                paint_clear_canvas();
            else if (i == BTN_OPEN)
                gui_prompt("Open", "Open which picture?", "painting.cimg", paint_open_named, 0);
            else
                gui_prompt("Export", "Export the painting as:", "painting.cimg", paint_export_named, 0);
        }
        return true;
    }

    int py = win->ch - SWATCH - 4;
    if (y >= py && y < py + SWATCH) {
        int i = (x - 38) / (SWATCH + 2);
        if (x >= 38 && i < 16 && (x - 38) % (SWATCH + 2) < SWATCH)
            paint_color = palette[i];
        return true;
    }

    int px = x - canvas_x(win->cw), py2 = y - CANVAS_Y;
    if (px < 0 || py2 < 0 || px >= CANVAS_W || py2 >= CANVAS_H)
        return false;
    if (paint_tool == TOOL_FILL) {
        paint_fill(px, py2);
        return true;
    }
    paint_stamp(px, py2);
    last_x = px;
    last_y = py2;
    return true;
}

bool paint_drag(struct window *win, int x, int y)
{
    if (last_x < 0)
        return false;
    int px = x - canvas_x(win->cw), py = y - CANVAS_Y;
    paint_line(last_x, last_y, px, py);
    last_x = px;
    last_y = py;
    return true;
}
