#include "tetris.h"

/*
 * the mouse and keyboard, and the tick that makes pieces fall.
 */

/* ---- input ---- */

static bool menu_click(int x, int y)
{
    int m = tet_menu_at(x, y);
    if (m >= 0) {
        tet_open_menu = tet_open_menu == m ? -1 : m;
        tet_hover_item = -1;
        return true;
    }
    if (tet_open_menu < 0)
        return false;
    int i = tet_item_at(x, y);
    int action = i >= 0 ? tet_menus[tet_open_menu].items[i].action : -1;
    tet_open_menu = -1;
    tet_hover_item = -1;
    if (action >= 0 && tet_item_enabled(action))
        tet_do_action(action);
    return true;
}

bool tet_click(struct window *win, int x, int y, bool double_click)
{
    (void)win, (void)double_click;
    return menu_click(x, y);
}

bool tet_hover(struct window *win, int x, int y)
{
    (void)win;
    if (tet_open_menu < 0)
        return false;
    int m = tet_menu_at(x, y);
    if (m >= 0 && m != tet_open_menu) {
        tet_open_menu = m;
        tet_hover_item = -1;
        return true;
    }
    int i = tet_item_at(x, y);
    if (i != tet_hover_item) {
        tet_hover_item = i;
        return true;
    }
    return false;
}

/*
 * the keys. n, p and escape work any time; the ones that move the piece only
 * do anything while it's actually falling.
 */
bool tet_key(struct window *win, char c)
{
    (void)win;
    if (c == 27) {
        if (tet_open_menu >= 0)
            tet_open_menu = -1;
        else
            tet_set_paused(true);
        return true;
    }
    if (c == 'n' || c == 'N') {
        tet_open_menu = -1;
        tet_new_game();
        return true;
    }
    if (c == 'p' || c == 'P') {
        tet_open_menu = -1;
        tet_set_paused(!tet_paused);
        return true;
    }
    if (!tet_playing())
        return false;
    switch (c) {
    case KEY_LEFT:
        return tet_shift(-1);
    case KEY_RIGHT:
        return tet_shift(1);
    case KEY_UP:
    case 'x':
    case 'X':
        return tet_turn(true);
    case 'z':
    case 'Z':
        return tet_turn(false);
    case KEY_DOWN:
        if (tet_step_down()) {
            tet_score++;
            tet_fall_at = timer_ticks() + tet_fall_ticks();
        }
        return true;
    case ' ':
        tet_hard_drop();
        return true;
    }
    return false;
}

/*
 * runs on every trip round the desktop's loop. it drops the piece a row when
 * its time's up, sticks it once it's been sitting on something long enough,
 * and finishes off full rows once they've flashed. minimizing the window
 * pauses the game, so it isn't carrying on without you.
 */
bool tet_tick(struct window *win)
{
    if (!tet_ready || tet_over)
        return false;
    if (win->minimized && !tet_paused) {
        tet_set_paused(true);
        return true;
    }
    uint32_t now = timer_ticks();
    if (tet_flash_rows) {
        if ((int32_t)(now - tet_flash_until) >= 0)
            tet_clear_rows();
        return true;
    }
    if (!tet_playing())
        return false;
    if (tet_lock_at && (int32_t)(now - tet_lock_at) >= 0) {
        if (tet_grounded()) {
            tet_lock_piece();
            return true;
        }
        tet_lock_at = 0;
    }
    if ((int32_t)(now - tet_fall_at) >= 0) {
        tet_fall_at = now + tet_fall_ticks();
        tet_step_down();
        return true;
    }
    return false;
}
