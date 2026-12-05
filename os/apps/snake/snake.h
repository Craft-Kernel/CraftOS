#pragma once

#include <apps.h>
#include <cpu.h>
#include <font.h>
#include <gfx.h>
#include <heap.h>
#include <image.h>
#include <random.h>
#include <string.h>

/*
 * snake, drawn with the sprites from the craftos snake design. you steer a
 * snake round a field sixteen cells wide and twelve tall, eating apples. each
 * one makes you a cell longer and worth ten more points, and every three of
 * them speeds you up a little. run into the walls or yourself and it's over.
 * fill the whole field and you've won, which takes some doing.
 *
 * the arrows steer, p pauses and n starts over. a new game waits for you to
 * press an arrow before it sets off, so it never runs into a wall while
 * you're still finding the keys.
 *
 * the sprites come as one little sheet (head, body, turn, tail, apple and the
 * two field tiles, 28 pixels each), cut up the first time the game opens. the
 * head, body, turn and tail only come facing one way, so they get turned in
 * 90 degree steps for all the others.
 */

#define COLS       16
#define ROWS       12
#define CELL       28
#define MENU_H     24
#define STATUS_H   24
#define PAD        20       /* the space round the field and the side panel */
#define FIELD_EDGE 2        /* the dark frame round the field */
#define FIELD_W    (COLS * CELL + FIELD_EDGE * 2)
#define FIELD_H    (ROWS * CELL + FIELD_EDGE * 2)
#define PANEL_W    120
#define BOX_GAP    12
#define BOX_H      64

#define START_LEN  3
#define MAX_LEN    (COLS * ROWS)
#define TURNS_MAX  2        /* how many key presses it remembers between steps */

/* the sprite sheet, left to right */
enum { SP_HEAD, SP_BODY, SP_TURN, SP_TAIL, SP_APPLE, SP_TILE_A, SP_TILE_B, SP_COUNT };

/* which way something's heading, in the order the sprites turn: a quarter turn clockwise each */
enum { EAST, SOUTH, WEST, NORTH };

struct cell {
    int8_t x, y;
};

enum { M_NEW, M_PAUSE, M_EXIT, M_KEYS, M_ABOUT, M_SEP };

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

/* snake.c */
extern struct cell snk_body[MAX_LEN];
extern struct cell snk_apple;
extern int snk_len, snk_score, snk_best;
extern int snk_heading;
extern bool snk_ready, snk_waiting, snk_paused, snk_over, snk_won;
extern uint32_t snk_step_at;
extern int snk_open_menu, snk_hover_item;
extern struct window snake_window;
int snk_step_ticks(void);
void snk_new_game(void);
void snk_steer(int heading);
void snk_step(void);
bool snk_playing(void);

/* menus.c */
extern const struct menu snk_menus[2];
int snk_item_y(int m, int index);
int snk_menu_height(int m);
int snk_menu_at(int x, int y);
int snk_item_at(int x, int y);
bool snk_item_checked(int action);
bool snk_item_enabled(int action);
void snk_set_paused(bool on);
void snk_do_action(int action);

/* draw.c */
void snk_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool snk_click(struct window *win, int x, int y, bool double_click);
bool snk_hover(struct window *win, int x, int y);
bool snk_key(struct window *win, char c);
bool snk_tick(struct window *win);
