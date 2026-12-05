#include "mines.h"

/*
 * drawing the board, the counters and the face.
 */

/* ---- drawing ---- */

static void disc(int cx, int cy, int r, uint32_t color)
{
    for (int dy = -r; dy <= r; dy++) {
        int half = 0;
        while ((half + 1) * (half + 1) + dy * dy <= r * r)
            half++;
        gfx_fill(cx - half, cy + dy, half * 2 + 1, 1, color);
    }
}

static void draw_mine(int x, int y)
{
    int cx = x + CELL / 2, cy = y + CELL / 2;
    gfx_fill(cx - 6, cy, 13, 1, C_BLACK);
    gfx_fill(cx, cy - 6, 1, 13, C_BLACK);
    for (int i = -4; i <= 4; i += 8) {
        gfx_fill(cx + i, cy + i, 1, 1, C_BLACK);
        gfx_fill(cx + i, cy - i, 1, 1, C_BLACK);
    }
    disc(cx, cy, 4, C_BLACK);
    gfx_fill(cx - 2, cy - 2, 2, 2, C_WHITE);
}

static void draw_flag(int x, int y)
{
    gfx_fill(x + 7, y + 3, 1, 9, C_BLACK);
    gfx_fill(x + 4, y + 12, 7, 1, C_BLACK);
    gfx_fill(x + 3, y + 13, 9, 1, C_BLACK);
    for (int i = 0; i < 4; i++)
        gfx_fill(x + 7 - (4 - i), y + 3 + i, 4 - i, 1, 0xE01010);
    for (int i = 0; i < 3; i++)
        gfx_fill(x + 7 - (i + 2), y + 7 + i - 1, i + 2, 1, 0xE01010);
}

static const uint32_t number_colors[9] = {
    0, 0x1040E0, 0x108020, 0xE01010, 0x102080, 0x801010, 0x108080, 0x101010, 0x707070,
};

/*
 * draws one square. a covered one is a raised button, maybe with a flag (and
 * when you've lost, a red cross on any flag that was wrong). an uncovered one
 * is flat and shows a mine, a coloured number, or nothing at all. the mine
 * that went off gets a red background.
 */
static void draw_cell(int i, int x, int y)
{
    bool show_mine = mines_state != PLAYING && mines_mine[i] && !mines_flag[i];
    if (!mines_open[i] && !show_mine) {
        gfx_fill(x, y, CELL, CELL, C_FACE);
        gfx_bevel(x, y, CELL, CELL, true);
        if (mines_flag[i]) {
            draw_flag(x, y);
            if (mines_state == LOST && !mines_mine[i]) {
                for (int k = 2; k < 14; k++) {
                    gfx_fill(x + k, y + k, 1, 1, 0xE01010);
                    gfx_fill(x + 15 - k, y + k, 1, 1, 0xE01010);
                }
            }
        }
        return;
    }

    gfx_fill(x, y, CELL, CELL, i == mines_boom ? 0xF04030 : 0xDCD8C8);
    gfx_fill(x + CELL - 1, y, 1, CELL, 0xB4AF9C);
    gfx_fill(x, y + CELL - 1, CELL, 1, 0xB4AF9C);
    if (mines_mine[i]) {
        draw_mine(x, y);
    } else if (mines_near[i]) {
        char s[2] = { '0' + mines_near[i], 0 };
        ui_text_bold(x + (CELL - ui_text_width(s, true)) / 2, y, s, number_colors[mines_near[i]]);
    }
}

/*
 * a little smiley face, a happier one when you win, and one with crossed out
 * eyes when you lose.
 */
static void draw_face(int x, int y)
{
    ui_button(x, y, FACE, FACE, "", false);
    int cx = x + FACE / 2, cy = y + FACE / 2;
    disc(cx, cy, 9, C_BLACK);
    disc(cx, cy, 8, 0xFFD000);

    if (mines_state == LOST) {
        for (int k = -1; k <= 1; k++) {
            gfx_fill(cx - 4 + k, cy - 3 + k, 1, 1, C_BLACK);
            gfx_fill(cx - 4 + k, cy - 3 - k, 1, 1, C_BLACK);
            gfx_fill(cx + 3 + k, cy - 3 + k, 1, 1, C_BLACK);
            gfx_fill(cx + 3 + k, cy - 3 - k, 1, 1, C_BLACK);
        }
        gfx_fill(cx - 3, cy + 4, 7, 1, C_BLACK);
        gfx_fill(cx - 4, cy + 5, 1, 1, C_BLACK);
        gfx_fill(cx + 4, cy + 5, 1, 1, C_BLACK);
        return;
    }

    if (mines_state == WON) {
        gfx_fill(cx - 6, cy - 4, 13, 2, C_BLACK);
        gfx_fill(cx - 5, cy - 2, 4, 2, C_BLACK);
        gfx_fill(cx + 2, cy - 2, 4, 2, C_BLACK);
    } else {
        gfx_fill(cx - 4, cy - 3, 2, 2, C_BLACK);
        gfx_fill(cx + 3, cy - 3, 2, 2, C_BLACK);
    }
    gfx_fill(cx - 4, cy + 3, 1, 1, C_BLACK);
    gfx_fill(cx + 4, cy + 3, 1, 1, C_BLACK);
    gfx_fill(cx - 3, cy + 4, 7, 1, C_BLACK);
}

/* a dark box with three red digits, for the mine count and the timer. */
static void draw_counter(int x, int y, int value)
{
    if (value < 0)
        value = 0;
    if (value > 999)
        value = 999;
    char s[4];
    ksnprintf(s, sizeof(s), "%03d", value);
    gfx_fill(x, y, 40, 22, 0x200808);
    gfx_bevel(x, y, 40, 22, false);
    ui_text_bold(x + (40 - ui_text_width(s, true)) / 2, y + 3, s, 0xFF3020);
}

void mines_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win, (void)ch;
    if (!mines_cols)
        mines_new_game(0);

    for (int i = 0; i < 2; i++)
        ui_button(cx + mines_levels[i].button_x, cy + LEVEL_Y, mines_levels[i].button_w, BUTTON_H, mines_levels[i].label, i == mines_level);

    int bx = cx + mines_grid_x(), bw = mines_cols * CELL;
    gfx_bevel(bx - 2, cy + BAR_Y, bw + 4, BAR_H, false);
    draw_counter(bx + 2, cy + BAR_Y + 4, mines_mine_count - mines_flags_placed);
    draw_face(cx + (cw - FACE) / 2, cy + BAR_Y + 2);
    draw_counter(bx + bw - 42, cy + BAR_Y + 4, mines_elapsed());

    gfx_bevel(bx - 2, cy + GRID_Y - 2, bw + 4, mines_rows * CELL + 4, false);
    for (int i = 0; i < mines_cols * mines_rows; i++)
        draw_cell(i, bx + i % mines_cols * CELL, cy + GRID_Y + i / mines_cols * CELL);
}
