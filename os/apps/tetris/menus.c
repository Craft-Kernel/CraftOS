#include "tetris.h"

/*
 * the game and help menus, pausing, and what each menu item does.
 */

static const struct menu_item game_items[] = {
    { "New Game", "N", M_NEW }, { "Pause", "P", M_PAUSE }, { 0, 0, M_SEP },
    { "Show Ghost Piece", 0, M_GHOST }, { 0, 0, M_SEP }, { "Exit", 0, M_EXIT },
};
static const struct menu_item help_items[] = {
    { "Controls", 0, M_KEYS }, { "About Tetris", 0, M_ABOUT },
};

const struct menu tet_menus[2] = {
    { "Game", 4, 46, game_items, sizeof(game_items) / sizeof(game_items[0]) },
    { "Help", 50, 40, help_items, sizeof(help_items) / sizeof(help_items[0]) },
};

int tet_item_y(int m, int index)
{
    int y = MENU_H + 3;
    for (int i = 0; i < index; i++)
        y += tet_menus[m].items[i].action == M_SEP ? SEP_H : ITEM_H;
    return y;
}

int tet_menu_height(int m)
{
    return tet_item_y(m, tet_menus[m].count) - MENU_H + 3;
}

int tet_menu_at(int x, int y)
{
    if (y < 0 || y >= MENU_H)
        return -1;
    for (int m = 0; m < 2; m++)
        if (x >= tet_menus[m].x && x < tet_menus[m].x + tet_menus[m].w)
            return m;
    return -1;
}

int tet_item_at(int x, int y)
{
    if (tet_open_menu < 0)
        return -1;
    int mx = tet_menus[tet_open_menu].x;
    if (x < mx || x >= mx + DROP_W)
        return -1;
    for (int i = 0; i < tet_menus[tet_open_menu].count; i++) {
        int iy = tet_item_y(tet_open_menu, i), h = tet_menus[tet_open_menu].items[i].action == M_SEP ? SEP_H : ITEM_H;
        if (y >= iy && y < iy + h)
            return tet_menus[tet_open_menu].items[i].action == M_SEP ? -1 : i;
    }
    return -1;
}

bool tet_item_checked(int action)
{
    return (action == M_PAUSE && tet_paused) || (action == M_GHOST && tet_show_ghost);
}

bool tet_item_enabled(int action)
{
    return action != M_PAUSE || !tet_over;
}

/*
 * pausing stops the clock on the falling piece. coming back gives it a fresh
 * full row's worth of time, so it doesn't drop the moment you unpause.
 */
void tet_set_paused(bool on)
{
    if (tet_over || tet_paused == on)
        return;
    tet_paused = on;
    if (!tet_paused) {
        tet_fall_at = timer_ticks() + tet_fall_ticks();
        if (tet_lock_at)
            tet_lock_at = timer_ticks() + LOCK_TICKS;
    }
}

void tet_do_action(int action)
{
    switch (action) {
    case M_NEW:
        tet_new_game();
        break;
    case M_PAUSE:
        tet_set_paused(!tet_paused);
        break;
    case M_GHOST:
        tet_show_ghost = !tet_show_ghost;
        break;
    case M_EXIT:
        gui_close(&tetris_window);
        break;
    case M_KEYS:
        tet_set_paused(true);
        gui_message(ICON_INFO, "Controls",
                    "Left and Right move the piece. Up or X turns it clockwise, Z turns it the other way. "
                    "Down pulls it down faster and Space drops it straight to the bottom. "
                    "P pauses and N starts a new game.");
        break;
    case M_ABOUT:
        tet_set_paused(true);
        gui_message(ICON_INFO, "About Tetris",
                    "Tetris for CraftOS, with blocks from the CraftOS Tetris design. "
                    "Clear 1, 2, 3 or 4 lines at once for 100, 300, 500 or 800 points times the level. "
                    "Every 10 lines is a new level, and a little faster.");
        break;
    }
}
