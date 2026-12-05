#include "solitaire.h"

/*
 * the mouse and keyboard: clicks, dragging cards, letting go of them, the
 * keys, and the tick that keeps the clock and the cascade going.
 */

/* ---- input ---- */

static bool menu_click(int x, int y)
{
    int m = sol_menu_at(x, y);
    if (m >= 0) {
        sol_open_menu = sol_open_menu == m ? -1 : m;
        sol_hover_item = -1;
        return true;
    }
    if (sol_open_menu < 0)
        return false;
    int i = sol_item_at(x, y);
    int action = i >= 0 ? sol_menus[sol_open_menu].items[i].action : -1;
    sol_open_menu = -1;
    sol_hover_item = -1;
    if (action >= 0 && sol_item_enabled(action))
        sol_do_action(action);
    return true;
}

/*
 * a click. the menus come first, and during the winning show a click just
 * skips to the end. otherwise it deals from the stock, sends a double clicked
 * card up to its foundation, turns over a face down card, or picks up cards
 * ready to drag.
 */
bool sol_click(struct window *win, int x, int y, bool double_click)
{
    if (menu_click(x, y))
        return true;
    if (sol_cascading || (sol_won && sol_cascade_done)) {
        /* a click ends the show */
        if (sol_cascading) {
            sol_cascading = false;
            sol_cascade_done = true;
            sol_show_win();
        }
        return true;
    }
    if (sol_won)
        return false;
    int pi, index;
    if (!sol_hit(win->cw, win->ch, x, y, &pi, &index))
        return false;
    if (pi == STOCK) {
        sol_deal();
        return true;
    }
    if (double_click && index >= 0 && index == sol_pile(pi)->n - 1 && pi != STOCK) {
        sol_dragging = false;
        sol_drag_pile = -1;
        return sol_send_up(pi);
    }
    if (index >= 0 && pi >= TAB && !(sol_pile(pi)->c[index] & FACE_UP) && index == sol_pile(pi)->n - 1) {
        sol_save_undo();
        sol_flip_top(pi);
        return true;
    }
    if (index >= 0 && sol_can_lift(pi, index)) {
        int px, py;
        sol_card_pos(win->cw, win->ch, pi, index, &px, &py);
        sol_drag_pile = pi;
        sol_drag_index = index;
        sol_drag_dx = x - px;
        sol_drag_dy = y - py;
        sol_drag_x = sol_press_x = x;
        sol_drag_y = sol_press_y = y;
        sol_dragging = false;
    }
    return false;
}

bool sol_drag(struct window *win, int x, int y)
{
    (void)win;
    if (sol_drag_pile < 0)
        return false;
    sol_drag_x = x;
    sol_drag_y = y;
    int dx = x - sol_press_x, dy = y - sol_press_y;
    if (!sol_dragging && dx * dx + dy * dy > 9)
        sol_dragging = true;
    return sol_dragging;
}

/* how much two cards overlap, for working out where a dropped card goes */
static int overlap(int ax, int ay, int bx, int by)
{
    int w = CARD_W - (ax > bx ? ax - bx : bx - ax), h = CARD_H - (ay > by ? ay - by : by - ay);
    return w > 0 && h > 0 ? w * h : 0;
}

/*
 * letting go of the mouse. if cards were being dragged, they go to whichever
 * pile they cover the most that will take them, as one step you can undo.
 * if nothing will take them, they just go back where they came from.
 */
bool sol_release(struct window *win)
{
    if (sol_drag_pile < 0)
        return false;
    bool was_dragging = sol_dragging;
    int src = sol_drag_pile, index = sol_drag_index;
    sol_dragging = false;
    sol_drag_pile = -1;
    if (!was_dragging)
        return true;
    /*
     * the pile the dropped card covers the most, out of the ones that will
     * take it
     */
    int x = sol_drag_x - sol_drag_dx, y = sol_drag_y - sol_drag_dy;
    /*
     * AI Contribution (Bug Fix): if the pile changed while the cards were in
     * the air, the index can point past its end, and reading the card there
     * (and moving that many) runs off the pile
     */
    if (src < 0 || index < 0 || index >= sol_pile(src)->n)
        return true;
    int card = sol_pile(src)->c[index], count = sol_pile(src)->n - index;
    int best = -1, best_area = 0;
    for (int i = FOUND; i < PILES; i++) {
        if (i == src || !sol_can_place(card, count, i))
            continue;
        int px, py;
        int n = sol_pile(i)->n;
        if (n && i >= TAB)
            sol_card_pos(win->cw, win->ch, i, n - 1, &px, &py);
        else
            sol_pile_origin(win->cw, i, &px, &py);
        int area = overlap(x, y, px, py);
        if (area > best_area) {
            best_area = area;
            best = i;
        }
    }
    if (best >= 0) {
        sol_save_undo();
        sol_move_cards(src, index, best);
    }
    return true;
}

bool sol_hover(struct window *win, int x, int y)
{
    (void)win;
    if (sol_open_menu < 0)
        return false;
    int m = sol_menu_at(x, y);
    if (m >= 0 && m != sol_open_menu) {
        sol_open_menu = m;
        sol_hover_item = -1;
        return true;
    }
    int i = sol_item_at(x, y);
    if (i != sol_hover_item) {
        sol_hover_item = i;
        return true;
    }
    return false;
}

/* the waste or column pile whose top card can go up right now, or -1 */
static int playable_up(void)
{
    for (int i = WASTE; i < PILES; i++) {
        if (i >= FOUND && i < TAB)
            continue;
        int t = sol_top(i);
        if (t >= 0 && (t & FACE_UP) && sol_foundation_for(t) >= 0)
            return i;
    }
    return -1;
}

/*
 * a right click sends everything that can go up to the foundations, as one
 * step to undo
 */
bool sol_right_click(struct window *win, int x, int y)
{
    (void)win;
    (void)x;
    (void)y;
    if (sol_won || sol_open_menu >= 0 || sol_cascade_done || playable_up() < 0)
        return false;
    sol_save_undo();
    for (int i; !sol_won && (i = playable_up()) >= 0;)
        sol_move_cards(i, sol_pile(i)->n - 1, sol_foundation_for(sol_top(i)));
    return true;
}

bool sol_key(struct window *win, char c)
{
    (void)win;
    if (c == 27 && sol_open_menu >= 0) {
        sol_open_menu = -1;
        return true;
    }
    if (c == 'n' || c == 'N') {
        sol_new_game();
        return true;
    }
    if (c == 'u' || c == 'U' || c == '\b') {
        sol_undo();
        return true;
    }
    return false;
}

/*
 * runs on every trip round the desktop's loop: it ticks the clock and the
 * time penalty along, moves the bouncing cards in the winning show, and plays
 * the next card up when the game's finishing itself.
 */
bool sol_tick(struct window *win)
{
    (void)win;
    if (!sol_ready)
        return false;
    bool redraw = false;

    /* the clock, and 2 points off every 10 seconds */
    static uint32_t last_secs = 0xFFFFFFFF;
    uint32_t secs = sol_elapsed();
    if (secs != last_secs) {
        last_secs = secs;
        redraw = true;
        if (sol_g.started && !sol_won && (int)(secs / 10) > sol_penalized_tens) {
            sol_penalized_tens = secs / 10;
            sol_add_score(-2);
        }
    }

    static uint32_t last_step;
    uint32_t now = timer_ticks();
    if (sol_cascading && now - last_step >= 2) {
        last_step = now;
        for (int i = 0; i < 3 && sol_cascading; i++)
            sol_cascade_step();
        if (!sol_cascading && sol_cascade_done)
            sol_show_win();
        return true;
    }

    /*
     * every card is face up, so play the rest automatically, one every few
     * ticks
     */
    if (!sol_won && !sol_dragging && sol_open_menu < 0 && sol_all_face_up())
        sol_autofinish = true;
    if (sol_autofinish && !sol_won && !sol_dragging && now - last_step >= 6) {    /* AI Contribution (Bug Fix): not mid-drag */
        last_step = now;
        int best = -1, best_rank = 99;
        for (int i = TAB; i < PILES; i++) {
            int t = sol_top(i);
            if (t >= 0 && sol_foundation_for(t) >= 0 && RANK(t) < best_rank) {
                best_rank = RANK(t);
                best = i;
            }
        }
        if (best >= 0) {
            sol_save_undo();
            sol_move_cards(best, sol_pile(best)->n - 1, sol_foundation_for(sol_top(best)));
        } else {
            sol_autofinish = false;
        }
        return true;
    }
    return redraw;
}
