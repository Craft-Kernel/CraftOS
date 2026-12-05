#pragma once

#include <apps.h>
#include <cpu.h>
#include <gfx.h>
#include <heap.h>
#include <image.h>
#include <random.h>
#include <string.h>

/*
 * tetris, drawn with the blocks from the craftos tetris design. pieces fall
 * into a well ten cells wide and twenty tall. you slide and turn them as they
 * come down, and any row you fill all the way across disappears, letting
 * everything above it drop. the game's over once a new piece has nowhere to
 * go.
 *
 * the arrows move the piece left and right, up turns it, down pulls it down
 * faster and space drops it all the way. z and x turn it the other way and
 * the same way, p pauses and n starts over. every ten lines takes you up a
 * level, and each level falls a bit quicker than the one before.
 *
 * scoring is the usual sort: 100, 300, 500 or 800 points for one to four
 * lines at once, times the level, plus a point for every row you pull a piece
 * down and two for every row it drops.
 *
 * the blocks come as one little sheet (blue, green, orange, red, the ghost
 * outline and an empty cell, 16 pixels each), cut up the first time the game
 * opens.
 */

#define COLS       10
#define ROWS       20
#define CELL       16
#define MENU_H     20
#define STATUS_H   20
#define WELL_EDGE  3        /* the frame round the well: an outer line, then a thick dark one */
#define WELL_W     (COLS * CELL + WELL_EDGE * 2)
#define WELL_H     (ROWS * CELL + WELL_EDGE * 2)
#define PANEL_W    120
#define PANEL_GAP  16
#define BOX_GAP    10
#define NEXT_H     56

#define LOCK_TICKS 50       /* how long a piece can sit on the floor before it sticks (half a second) */
#define FLASH_TICKS 24      /* how long full rows flash before they go */

/* the block sheet, left to right */
enum { BK_BLUE, BK_GREEN, BK_ORANGE, BK_RED, BK_GHOST, BK_EMPTY, BK_COUNT };

/*
 * the seven pieces, each one as four cells inside a little box, the way it
 * first appears. they're the same shapes and colours as the design: the t
 * starts with its flat side up, like the one falling in the mock-up.
 */
enum { P_I, P_O, P_T, P_S, P_Z, P_J, P_L, PIECES };

struct shape {
    char name;
    int box;
    int color;
    int8_t cells[4][2];
};

/* the piece that's falling: which one, where its box is, and its four cells as they're turned now */
struct piece {
    int kind;
    int x, y;
    int8_t cells[4][2];
};

enum { M_NEW, M_PAUSE, M_GHOST, M_EXIT, M_KEYS, M_ABOUT, M_SEP };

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

#define DROP_W   164
#define ITEM_H   22
#define SEP_H    7

/* tetris.c */
extern const struct shape tet_shapes[PIECES];
extern uint8_t tet_well[ROWS][COLS];
extern struct piece tet_cur;
extern int tet_next_kind;
extern int tet_score, tet_lines, tet_level, tet_best;
extern bool tet_ready, tet_paused, tet_over, tet_show_ghost;
extern uint32_t tet_fall_at;
extern uint32_t tet_lock_at;
extern uint32_t tet_flash_until;
extern uint32_t tet_flash_rows;
extern int tet_open_menu, tet_hover_item;
extern struct window tetris_window;
int tet_fall_ticks(void);
void tet_new_game(void);
bool tet_grounded(void);
bool tet_shift(int dx);
bool tet_turn(bool clockwise);
void tet_lock_piece(void);
void tet_clear_rows(void);
bool tet_step_down(void);
void tet_hard_drop(void);
int tet_landing_y(void);
bool tet_playing(void);

/* menus.c */
extern const struct menu tet_menus[2];
int tet_item_y(int m, int index);
int tet_menu_height(int m);
int tet_menu_at(int x, int y);
int tet_item_at(int x, int y);
bool tet_item_checked(int action);
bool tet_item_enabled(int action);
void tet_set_paused(bool on);
void tet_do_action(int action);

/* draw.c */
void tet_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool tet_click(struct window *win, int x, int y, bool double_click);
bool tet_hover(struct window *win, int x, int y);
bool tet_key(struct window *win, char c);
bool tet_tick(struct window *win);
