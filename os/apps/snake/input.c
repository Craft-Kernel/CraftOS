#include "snake.h"

/*
 * the mouse and keyboard, and the tick that moves the snake.
 */

/* ---- input ---- */

static bool menu_click(int x, int y)
{
    int m = snk_menu_at(x, y);
    if (m >= 0) {
        snk_open_menu = snk_open_menu == m ? -1 : m;
        snk_hover_item = -1;
        return true;
    }
    if (snk_open_menu < 0)
        return false;
    int i = snk_item_at(x, y);
    int action = i >= 0 ? snk_menus[snk_open_menu].items[i].action : -1;
    snk_open_menu = -1;
    snk_hover_item = -1;
    if (action >= 0 && snk_item_enabled(action))
        snk_do_action(action);
    return true;
}

bool snk_click(struct window *win, int x, int y, bool double_click)
{
    (void)win, (void)double_click;
    return menu_click(x, y);
}

bool snk_hover(struct window *win, int x, int y)
{
    (void)win;
    if (snk_open_menu < 0)
        return false;
    int m = snk_menu_at(x, y);
    if (m >= 0 && m != snk_open_menu) {
        snk_open_menu = m;
        snk_hover_item = -1;
        return true;
    }
    int i = snk_item_at(x, y);
    if (i != snk_hover_item) {
        snk_hover_item = i;
        return true;
    }
    return false;
}

/*
 * the keys. n, p and escape work any time. an arrow steers, and it's also what
 * gets a new game moving, so long as it isn't pointing back into the snake.
 */
bool snk_key(struct window *win, char c)
{
    (void)win;
    if (c == 27) {
        if (snk_open_menu >= 0)
            snk_open_menu = -1;
        else
            snk_set_paused(true);
        return true;
    }
    if (c == 'n' || c == 'N') {
        snk_open_menu = -1;
        snk_new_game();
        return true;
    }
    if (c == 'p' || c == 'P') {
        snk_open_menu = -1;
        snk_set_paused(!snk_paused);
        return true;
    }

    int heading;
    switch (c) {
    case KEY_RIGHT:
        heading = EAST;
        break;
    case KEY_DOWN:
        heading = SOUTH;
        break;
    case KEY_LEFT:
        heading = WEST;
        break;
    case KEY_UP:
        heading = NORTH;
        break;
    default:
        return false;
    }
    if (snk_waiting && snk_open_menu < 0 && !snk_paused && heading != (snk_heading + 2) % 4) {
        snk_waiting = false;
        snk_step_at = timer_ticks() + snk_step_ticks();
    }
    if (snk_playing())
        snk_steer(heading);
    return true;
}

/*
 * runs on every trip round the desktop's loop, and moves the snake when its
 * time's up. the snake can't stop by itself, so a game that's under way pauses
 * as soon as you leave it for another window. the desktop stops ticking
 * minimized windows, but minimizing takes the focus too, so that's caught on
 * the way out.
 */
bool snk_tick(struct window *win)
{
    if (!snk_ready || snk_over || snk_waiting)
        return false;
    if (!snk_paused && gui_focused() != win) {
        snk_set_paused(true);
        return true;
    }
    if (!snk_playing())
        return false;
    uint32_t now = timer_ticks();
    if ((int32_t)(now - snk_step_at) < 0)
        return false;
    snk_step_at = now + snk_step_ticks();
    snk_step();
    return true;
}
