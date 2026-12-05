#include "solitaire.h"

/*
 * the game and help menus: where they are, what's in them, and what each
 * item does.
 */

static const struct menu_item game_items[] = {
    { "New Game", "N", M_NEW }, { 0, 0, M_SEP }, { "Undo", "U", M_UNDO }, { 0, 0, M_SEP },
    { "Draw One", 0, M_DRAW1 }, { "Draw Three", 0, M_DRAW3 }, { 0, 0, M_SEP },
    { "Green Card Back", 0, M_GREEN }, { "Blue Card Back", 0, M_BLUE }, { 0, 0, M_SEP },
    { "Exit", 0, M_EXIT },
};
static const struct menu_item help_items[] = {
    { "How to Play", 0, M_HOWTO }, { "About Solitaire", 0, M_ABOUT },
};

const struct menu sol_menus[2] = {
    { "Game", 4, 46, game_items, sizeof(game_items) / sizeof(game_items[0]) },
    { "Help", 50, 40, help_items, sizeof(help_items) / sizeof(help_items[0]) },
};

int sol_item_y(int m, int index)
{
    int y = MENU_H + 3;
    for (int i = 0; i < index; i++)
        y += sol_menus[m].items[i].action == M_SEP ? SEP_H : ITEM_H;
    return y;
}

int sol_menu_height(int m)
{
    return sol_item_y(m, sol_menus[m].count) - MENU_H + 3;
}

int sol_menu_at(int x, int y)
{
    if (y < 0 || y >= MENU_H)
        return -1;
    for (int m = 0; m < 2; m++)
        if (x >= sol_menus[m].x && x < sol_menus[m].x + sol_menus[m].w)
            return m;
    return -1;
}

int sol_item_at(int x, int y)
{
    if (sol_open_menu < 0)
        return -1;
    int mx = sol_menus[sol_open_menu].x;
    if (x < mx || x >= mx + DROP_W)
        return -1;
    for (int i = 0; i < sol_menus[sol_open_menu].count; i++) {
        int iy = sol_item_y(sol_open_menu, i), h = sol_menus[sol_open_menu].items[i].action == M_SEP ? SEP_H : ITEM_H;
        if (y >= iy && y < iy + h)
            return sol_menus[sol_open_menu].items[i].action == M_SEP ? -1 : i;
    }
    return -1;
}

bool sol_item_checked(int action)
{
    return (action == M_DRAW1 && sol_draw_count == 1) || (action == M_DRAW3 && sol_draw_count == 3) ||
           (action == M_GREEN && sol_back == BACK_GREEN) || (action == M_BLUE && sol_back == BACK_BLUE);
}

bool sol_item_enabled(int action)
{
    return action != M_UNDO || (sol_undo_count && !sol_won);
}

static int wanted_draw;

static void switch_draw(void *ctx)
{
    (void)ctx;
    sol_draw_count = wanted_draw;
    sol_new_game();
    gui_poke();
}

/*
 * carries out a menu item: new game, undo, switching between drawing one and
 * three cards, picking the colour of the card backs, closing the game, or
 * showing the how to play and about boxes.
 */
void sol_do_action(int action)
{
    switch (action) {
    case M_NEW:
        sol_new_game();
        break;
    case M_UNDO:
        sol_undo();
        break;
    case M_DRAW1:
    case M_DRAW3:
        wanted_draw = action == M_DRAW1 ? 1 : 3;
        if (wanted_draw == sol_draw_count)
            break;
        /*
         * changing the draw changes the whole game, so it means starting over
         */
        if (!sol_g.started || sol_won) {
            switch_draw(0);
        } else {
            gui_confirm(ICON_QUESTION, "Solitaire",
                        wanted_draw == 3 ? "Start a new game, drawing three cards at a time?"
                                         : "Start a new game, drawing one card at a time?",
                        switch_draw, 0);
        }
        break;
    case M_GREEN:
        sol_back = BACK_GREEN;
        break;
    case M_BLUE:
        sol_back = BACK_BLUE;
        break;
    case M_EXIT:
        gui_close(&solitaire_window);
        break;
    case M_HOWTO:
        gui_message(ICON_INFO, "How to Play",
                    "Put every card on the four piles at the top right, ace up to king in each suit. "
                    "Build the seven columns down in alternating colors; only a king goes in an empty one. "
                    "Click the deck to deal. Drag cards to move them, double-click to send one up, "
                    "and right-click to send up everything that can go.");
        break;
    case M_ABOUT:
        gui_message(ICON_INFO, "About Solitaire",
                    "Solitaire for CraftOS, with cards from the CraftOS Solitaire design. "
                    "Scoring: 10 for each card to the top, 5 for a card from the deck to a column, "
                    "5 for turning one over, and a bonus for winning quickly.");
        break;
    }
}
