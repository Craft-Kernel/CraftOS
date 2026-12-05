#include "snake.h"

/*
 * the game and help menus, pausing, and what each menu item does.
 */

static const struct menu_item game_items[] = {
    { "New Game", "N", M_NEW }, { "Pause", "P", M_PAUSE }, { 0, 0, M_SEP }, { "Exit", 0, M_EXIT },
};
static const struct menu_item help_items[] = {
    { "Controls", 0, M_KEYS }, { "About Snake", 0, M_ABOUT },
};

const struct menu snk_menus[2] = {
    { "Game", 4, 46, game_items, sizeof(game_items) / sizeof(game_items[0]) },
    { "Help", 50, 40, help_items, sizeof(help_items) / sizeof(help_items[0]) },
};

int snk_item_y(int m, int index)
{
    int y = MENU_H + 3;
    for (int i = 0; i < index; i++)
        y += snk_menus[m].items[i].action == M_SEP ? SEP_H : ITEM_H;
    return y;
}

int snk_menu_height(int m)
{
    return snk_item_y(m, snk_menus[m].count) - MENU_H + 3;
}

int snk_menu_at(int x, int y)
{
    if (y < 0 || y >= MENU_H)
        return -1;
    for (int m = 0; m < 2; m++)
        if (x >= snk_menus[m].x && x < snk_menus[m].x + snk_menus[m].w)
            return m;
    return -1;
}

int snk_item_at(int x, int y)
{
    if (snk_open_menu < 0)
        return -1;
    int mx = snk_menus[snk_open_menu].x;
    if (x < mx || x >= mx + DROP_W)
        return -1;
    for (int i = 0; i < snk_menus[snk_open_menu].count; i++) {
        int iy = snk_item_y(snk_open_menu, i), h = snk_menus[snk_open_menu].items[i].action == M_SEP ? SEP_H : ITEM_H;
        if (y >= iy && y < iy + h)
            return snk_menus[snk_open_menu].items[i].action == M_SEP ? -1 : i;
    }
    return -1;
}

bool snk_item_checked(int action)
{
    return action == M_PAUSE && snk_paused;
}

bool snk_item_enabled(int action)
{
    return action != M_PAUSE || !snk_over;
}

/*
 * pausing stops the clock on the snake. coming back gives it a full step's
 * worth of time, so it doesn't lurch forward the moment you unpause.
 */
void snk_set_paused(bool on)
{
    if (snk_over || snk_paused == on)
        return;
    snk_paused = on;
    if (!snk_paused)
        snk_step_at = timer_ticks() + snk_step_ticks();
}

void snk_do_action(int action)
{
    switch (action) {
    case M_NEW:
        snk_new_game();
        break;
    case M_PAUSE:
        snk_set_paused(!snk_paused);
        break;
    case M_EXIT:
        gui_close(&snake_window);
        break;
    case M_KEYS:
        snk_set_paused(true);
        gui_message(ICON_INFO, "Controls",
                    "The arrow keys steer, and pressing one starts a new game moving. "
                    "P pauses and N starts a new game.");
        break;
    case M_ABOUT:
        snk_set_paused(true);
        gui_message(ICON_INFO, "About Snake",
                    "Snake for CraftOS, with sprites from the CraftOS Snake design. "
                    "Every apple is 10 points and one cell longer, and every 3 apples "
                    "you speed up. Don't hit the walls or yourself.");
        break;
    }
}
