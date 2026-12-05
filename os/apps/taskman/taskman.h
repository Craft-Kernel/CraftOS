#pragma once

#include <apps.h>
#include <cpu.h>
#include <gfx.h>
#include <programs.h>
#include <string.h>
#include <task.h>

/*
 * the task manager. every task goes in a table (its pid, name, state, how
 * much of the cpu it's using, how much cpu time it's had, and its status
 * line), which refreshes once a second along with the rest of the desktop.
 * underneath are buttons to end, pause or resume whichever task is selected,
 * and one to start each of the background programs.
 *
 * ctrl+alt+del opens it from anywhere on the desktop.
 */

#define HEADER_H 18
#define ROW_H    18
#define BUTTON_H 22
#define STATUS_H 20
#define BOTTOM_H (BUTTON_H + 6 + STATUS_H)

struct columns_entry {
    const char *label;
    int x;
};

#define COLUMN_COUNT ((int)(sizeof(tm_columns) / sizeof(tm_columns[0])))

enum { BTN_END, BTN_PAUSE, BTN_RESUME, BTN_FIRST_PROGRAM };

struct buttons_entry {
    const char *label;
    int x, w;
};

#define BUTTON_COUNT ((int)(sizeof(tm_buttons) / sizeof(tm_buttons[0])))

/* taskman.c */
extern int tm_selected_pid;
extern char tm_status[64];
extern struct scrollbar tm_sb;
extern const struct columns_entry tm_columns[6];
extern const struct buttons_entry tm_buttons[6];
void tm_press_button(int b);

/* draw.c */
int tm_list_h(int ch);
void tm_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool tm_click(struct window *win, int x, int y, bool double_click);
bool tm_drag(struct window *win, int x, int y);
bool tm_scroll(struct window *win, int rows);
bool tm_key(struct window *win, char c);
