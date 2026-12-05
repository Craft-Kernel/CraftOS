#pragma once

#include <apps.h>
#include <cpu.h>
#include <gfx.h>
#include <heap.h>
#include <image.h>
#include <random.h>
#include <string.h>

/*
 * solitaire: klondike, drawn with the cards from the user's solitaire design.
 * seven columns (the tableau) are dealt out with the top card of each one
 * face up, and the rest of the cards go in the stock, which deals one or
 * three at a time onto the waste. you build the columns downwards in
 * alternating colours (only a king can go in an empty column), and the four
 * foundations upwards from ace to king, one suit each. fill all four
 * foundations and you've won.
 *
 * you drag cards around with the mouse. double clicking a card sends it up to
 * its foundation, and a right click sends up everything that can go. once
 * every card is face up, the rest of the game plays itself. scoring works
 * like windows solitaire: points for moving cards up and turning them over, a
 * penalty for going through the deck again, and a time bonus if you win
 * quickly.
 *
 * the card pictures come in two sheets (see tools/assets/make-solitaire-cards.sh),
 * which get cut up into separate cards in memory the first time the game
 * opens.
 */

#define CARD_W     71
#define CARD_H     99
#define MENU_H     20
#define STATUS_H   20
#define TOP_PAD    10
#define ROW_GAP    12
#define WASTE_FAN  14
#define DOWN_GAP   8
#define UP_GAP     18
#define MIN_DOWN   3
#define MIN_UP     9

#define FACE_UP    0x80
#define CARD(c)    ((c) & 0x3F)
#define SUIT(c)    (CARD(c) / 13)       /* clubs, diamonds, hearts, spades: the rows of the sheet */
#define RANK(c)    (CARD(c) % 13)       /* 0 is the ace and 12 is the king */
#define RED(c)     (SUIT(c) == 1 || SUIT(c) == 2)

enum { STOCK, WASTE, FOUND, TAB = FOUND + 4, PILES = TAB + 7 };

/* what's on the extras sheet */
enum { BACK_GREEN, BACK_BLUE, SLOT_EMPTY, SLOT_STOCK, SLOT_CLUBS };

struct pile {
    int n;
    uint8_t c[52];
};

struct game {
    struct pile p[PILES];
    int score;
    int fan;            /* how many waste cards are fanned out (from the last deal) */
    int passes;         /* how many times we've been through the stock */
    bool started;       /* the clock starts on the first move */
};
#define UNDO_MAX 64

enum { M_NEW, M_UNDO, M_DRAW1, M_DRAW3, M_GREEN, M_BLUE, M_EXIT, M_HOWTO, M_ABOUT, M_SEP };

struct menu_item {
    const char *label, *shortcut;
    int action;
};

struct menu {
    const char *title;
    int x, w;
    const struct menu_item *items;
    int count;
};

#define DROP_W   172
#define ITEM_H   22
#define SEP_H    7

/* solitaire.c */
extern const int sol_slot_suit[4];
extern struct game sol_g;
extern int sol_undo_count;
extern bool sol_ready, sol_won, sol_autofinish;
extern int sol_draw_count;
extern int sol_back;
extern int sol_penalized_tens;
extern struct image *sol_faces[52], *sol_extras[8];
extern int sol_drag_pile, sol_drag_index, sol_drag_dx, sol_drag_dy, sol_drag_x, sol_drag_y, sol_press_x, sol_press_y;
extern bool sol_dragging;
extern int sol_open_menu, sol_hover_item;
extern uint32_t *sol_trail;
extern int sol_trail_w, sol_trail_h;
extern int sol_cascade_slot, sol_cascade_card, sol_cascade_left[4];
extern bool sol_cascading, sol_cascade_done;
extern struct window solitaire_window;
uint32_t sol_next_random(void);
void sol_stop_cascade(void);
void sol_new_game(void);
uint32_t sol_elapsed(void);
void sol_add_score(int points);
void sol_save_undo(void);
void sol_undo(void);
struct pile *sol_pile(int i);
int sol_top(int i);
bool sol_can_lift(int src, int index);
bool sol_can_place(int card, int count, int dst);
void sol_flip_top(int col);
void sol_move_cards(int src, int index, int dst);
int sol_foundation_for(int card);
bool sol_send_up(int src);
void sol_deal(void);
bool sol_all_face_up(void);

/* cards.c */
void sol_pile_origin(int cw, int i, int *x, int *y);
void sol_card_pos(int cw, int ch, int i, int index, int *x, int *y);
bool sol_hit(int cw, int ch, int x, int y, int *pi, int *index);
void sol_draw(struct window *win, int cx, int cy, int cw, int ch);

/* menus.c */
extern const struct menu sol_menus[2];
int sol_item_y(int m, int index);
int sol_menu_height(int m);
int sol_menu_at(int x, int y);
int sol_item_at(int x, int y);
bool sol_item_checked(int action);
bool sol_item_enabled(int action);
void sol_do_action(int action);

/* cascade.c */
uint32_t sol_felt_color(int y, int ch);
void sol_start_cascade(void);
void sol_cascade_step(void);
void sol_show_win(void);

/* input.c */
bool sol_click(struct window *win, int x, int y, bool double_click);
bool sol_drag(struct window *win, int x, int y);
bool sol_release(struct window *win);
bool sol_hover(struct window *win, int x, int y);
bool sol_right_click(struct window *win, int x, int y);
bool sol_key(struct window *win, char c);
bool sol_tick(struct window *win);
