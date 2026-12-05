#pragma once

#include <apps.h>
#include <cpu.h>
#include <gfx.h>
#include <string.h>

/*
 * minesweeper. it's a grid of covered squares, and some of them are hiding
 * mines. uncovering a square shows how many of its eight neighbours are
 * mines, and a square with none around it opens up its neighbours too. right
 * click puts a flag on a square you think is a mine. double click a number
 * once all its flags are down to uncover the rest of its neighbours in one
 * go. uncover every square that isn't a mine and you win.
 *
 * the mines are only laid after your first click, and never near it, so the
 * first click is always safe. the face button starts a new game.
 */

#define CELL     16
#define MAX_COLS 16
#define MAX_ROWS 16
#define LEVEL_Y  2
#define BUTTON_H 22
#define BAR_Y    30
#define BAR_H    30
#define GRID_Y   (BAR_Y + BAR_H + 6)
#define FACE     26

enum { PLAYING, WON, LOST };

struct levels_entry {
    const char *label;
    int cols, rows, mines, button_x, button_w;
};

/* mines.c */
extern const struct levels_entry mines_levels[2];
extern int mines_level;
extern int mines_cols, mines_rows, mines_mine_count;
extern bool mines_mine[MAX_COLS * MAX_ROWS];
extern bool mines_open[MAX_COLS * MAX_ROWS];
extern bool mines_flag[MAX_COLS * MAX_ROWS];
extern uint8_t mines_near[MAX_COLS * MAX_ROWS];
extern int mines_state, mines_flags_placed, mines_opened;
extern bool mines_laid;
extern int mines_boom;
int mines_grid_x(void);
void mines_new_game(int lvl);
void mines_lay_mines(int safe);
uint32_t mines_elapsed(void);
void mines_uncover(int start);
void mines_chord(int i);

/* draw.c */
void mines_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool mines_click(struct window *win, int x, int y, bool double_click);
bool mines_right_click(struct window *win, int x, int y);
