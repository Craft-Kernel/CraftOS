#include "paint.h"

/*
 * the paint window and the canvas you draw on.
 */

#define TOOLBAR_H 30

uint32_t paint_pixels[CANVAS_W * CANVAS_H];

int paint_tool = TOOL_PENCIL;
uint32_t paint_color = 0x000000;

struct window paint_window = {
    .title = "Paint", .proc = "paint", .icon = "paint", .x = 100, .y = 40, .w = 420, .h = 322,
    .draw = paint_draw, .click = paint_click, .drag = paint_drag,
};

/* ---- the canvas ---- */

void paint_clear_canvas(void)
{
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
        paint_pixels[i] = 0xFFFFFFFF;
}

static void put(int x, int y, uint32_t c)
{
    if (x >= 0 && y >= 0 && x < CANVAS_W && y < CANVAS_H)
        paint_pixels[y * CANVAS_W + x] = 0xFF000000 | c;
}

/*
 * the pencil is one pixel, the brush is a 3x3 block, and the eraser is a
 * white 8x8 block.
 */
void paint_stamp(int x, int y)
{
    if (paint_tool == TOOL_PENCIL) {
        put(x, y, paint_color);
    } else if (paint_tool == TOOL_BRUSH) {
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
                put(x + dx, y + dy, paint_color);
    } else if (paint_tool == TOOL_ERASER) {
        for (int dy = -4; dy < 4; dy++)
            for (int dx = -4; dx < 4; dx++)
                put(x + dx, y + dy, 0xFFFFFF);
    }
}

/* bresenham's line, stamping the current tool at every point along the way. */
void paint_line(int x0, int y0, int x1, int y1)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        paint_stamp(x0, y0);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/*
 * a scanline flood fill. from each starting point, fill left and right for as
 * long as the old colour goes, then add a new starting point for each run of
 * the old colour in the rows just above and below. each pixel only ever gets
 * added once, so a stack the size of the canvas is always big enough.
 */
static uint32_t fill_stack[CANVAS_W * CANVAS_H];

/*
 * fills the area of matching colour around (x, y) with the current colour,
 * the way the comment above describes. if it's already that colour, there's
 * nothing to do (and trying would go round in circles).
 */
void paint_fill(int x, int y)
{
    uint32_t target = paint_pixels[y * CANVAS_W + x], with = 0xFF000000 | paint_color;
    if (target == with)
        return;

    int top = 0;
    fill_stack[top++] = y * CANVAS_W + x;
    while (top) {
        int p = fill_stack[--top];
        int py = p / CANVAS_W, px = p % CANVAS_W;
        if (paint_pixels[p] != target)
            continue;

        int left = px, right = px;
        while (left > 0 && paint_pixels[py * CANVAS_W + left - 1] == target)
            left--;
        while (right < CANVAS_W - 1 && paint_pixels[py * CANVAS_W + right + 1] == target)
            right++;

        for (int i = left; i <= right; i++)
            paint_pixels[py * CANVAS_W + i] = with;

        for (int ny = py - 1; ny <= py + 1; ny += 2) {
            if (ny < 0 || ny >= CANVAS_H)
                continue;
            bool in_run = false;
            for (int i = left; i <= right; i++) {
                bool match = paint_pixels[ny * CANVAS_W + i] == target;
                if (match && !in_run && top < CANVAS_W * CANVAS_H)
                    fill_stack[top++] = ny * CANVAS_W + i;
                in_run = match;
            }
        }
    }
}
