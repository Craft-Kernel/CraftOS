#include "mines.h"

/*
 * the mouse and keyboard.
 */

/* ---- input ---- */

static int cell_at(int x, int y)
{
    int gx = x - mines_grid_x(), gy = y - GRID_Y;
    if (gx < 0 || gy < 0 || gx >= mines_cols * CELL || gy >= mines_rows * CELL)
        return -1;
    return gy / CELL * mines_cols + gx / CELL;
}

/*
 * a click: the level buttons and the face both start a new game, and a click
 * on the board lays the mines (on the first click) and uncovers a square, or
 * uncovers the neighbours if you double clicked a number.
 */
bool mines_click(struct window *win, int x, int y, bool double_click)
{
    if (y >= LEVEL_Y && y < LEVEL_Y + BUTTON_H) {
        for (int i = 0; i < 2; i++)
            if (x >= mines_levels[i].button_x && x < mines_levels[i].button_x + mines_levels[i].button_w)
                mines_new_game(i);
        return true;
    }

    int fx = (win->cw - FACE) / 2;
    if (x >= fx && x < fx + FACE && y >= BAR_Y + 2 && y < BAR_Y + 2 + FACE) {
        mines_new_game(mines_level);
        return true;
    }

    int i = cell_at(x, y);
    if (i < 0 || mines_state != PLAYING)
        return false;
    if (!mines_laid)
        mines_lay_mines(i);
    if (mines_open[i] && double_click)
        mines_chord(i);
    else
        mines_uncover(i);
    return true;
}

bool mines_right_click(struct window *win, int x, int y)
{
    (void)win;
    int i = cell_at(x, y);
    if (i < 0 || mines_state != PLAYING || mines_open[i])
        return false;
    mines_flag[i] = !mines_flag[i];
    mines_flags_placed += mines_flag[i] ? 1 : -1;
    return true;
}
