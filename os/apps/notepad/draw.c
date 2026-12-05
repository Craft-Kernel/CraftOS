#include "notepad.h"

/*
 * drawing the toolbar, the text and the cursor.
 */

/* ---- drawing ---- */

/*
 * text wraps at the edge of the window. this walks through it once, calling
 * each() for every character with the row and column it ends up on, and hands
 * back the row and column just past the end, which is where the caret goes.
 */
static void layout(int cols, void (*each)(int row, int col, char c, void *ctx), void *ctx,
                   int *end_row, int *end_col)
{
    int row = 0, col = 0;
    for (int i = 0; i < note_text_len; i++) {
        if (note_text[i] == '\n' || col == cols) {
            row++;
            col = 0;
        }
        if (note_text[i] == '\n')
            continue;
        if (each)
            each(row, col, note_text[i], ctx);
        col++;
    }
    if (col == cols) {
        row++;
        col = 0;
    }
    *end_row = row;
    *end_col = col;
}

static void draw_char(int row, int col, char c, void *p)
{
    struct draw_ctx *d = p;
    if (row >= d->first && row < d->first + d->rows)
        gfx_char(d->x + col * FONT_W, d->y + (row - d->first) * FONT_H, c, C_BLACK);
}

/*
 * draws notepad: the toolbar, then the text in a white box with the caret on
 * the end. it lays the text out once first just to count the rows, so the
 * scrollbar knows how tall everything is, then again to actually draw the
 * rows that are showing.
 */
void note_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    note_has_file();
    note_update_title();

    for (int i = 0; i < BTN_COUNT; i++)
        ui_button(cx + note_buttons[i].x, cy + 2, note_buttons[i].w, BUTTON_H, note_buttons[i].label, false);

    int ty = cy + TOOLBAR_H, th = ch - TOOLBAR_H, tw = cw - SCROLLBAR_W;
    gfx_fill(cx, ty, tw, th, C_WHITE);
    gfx_bevel(cx, ty, tw, th, false);

    int cols = (tw - 8) / FONT_W, rows = (th - 8) / FONT_H;
    if (cols < 1)
        cols = 1;
    if (rows < 1)
        rows = 1;

    int end_row, end_col;
    layout(cols, 0, 0, &end_row, &end_col);
    note_sb.total = end_row + 1;
    note_sb.visible = rows;
    if (note_follow)
        note_sb.offset = ui_scroll_max(&note_sb);
    ui_scroll_by(&note_sb, 0);

    struct draw_ctx d = { cx + 4, ty + 4, note_sb.offset, rows };
    gfx_clip(cx + 2, ty + 2, tw - 4, th - 4);
    layout(cols, draw_char, &d, &end_row, &end_col);
    if (end_row >= note_sb.offset && end_row < note_sb.offset + rows)
        gfx_fill(cx + 4 + end_col * FONT_W, ty + 5 + (end_row - note_sb.offset) * FONT_H, 1, FONT_H - 2, C_BLACK);
    gfx_clip(cx, cy, cw, ch);

    ui_scrollbar(cx + tw, ty, th, &note_sb);
}
