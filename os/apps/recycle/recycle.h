#pragma once

#include <apps.h>
#include <fs.h>
#include <gfx.h>
#include <string.h>
#include <trash.h>

/*
 * the recycle bin window. it lists what's in ~/.trash, along with where each
 * thing came from. restore puts the selected thing back where it was. delete
 * gets rid of it for good, and empty bin gets rid of everything, and both of
 * those ask first. files dragged onto the window go into the bin, just like
 * dropping them on the recycle bin icon on the desktop.
 */

#define TOOLBAR_Y 2
#define BUTTON_H  22
#define HEAD_Y    28
#define HEAD_H    18
#define LIST_Y    (HEAD_Y + HEAD_H)
#define ROW_H     18
#define STATUS_H  20

enum { BTN_RESTORE, BTN_DELETE, BTN_EMPTY, BTN_COUNT };

struct buttons_entry {
    const char *label;
    int x, w;
};

/* recycle.c */
extern int bin_selected;
extern uint32_t bin_selected_id;
extern char bin_status[64];
extern struct scrollbar bin_sb;
extern bool bin_drop_over;
extern const struct buttons_entry bin_buttons[BTN_COUNT];
void bin_restore(int node);
void bin_press_button(int b);

/* draw.c */
int bin_list_h(int ch);
int bin_list_rows(int ch);
void bin_check_state(void);
void bin_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool bin_click(struct window *win, int x, int y, bool double_click);
bool bin_drag(struct window *win, int x, int y);
bool bin_scroll(struct window *win, int rows);
bool bin_key(struct window *win, char c);
bool bin_drop(struct window *win, int x, int y, int node, bool really);
