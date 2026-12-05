#pragma once

#include <apps.h>
#include <fs.h>
#include <gfx.h>
#include <string.h>
#include <trash.h>

/*
 * the file manager. it shows one folder at a time, as a list with the folders
 * first. there's a toolbar across the top, the current path under it, the
 * list with a scrollbar, and a status line along the bottom.
 *
 * a click selects something and a double click opens it: folders open right
 * there, pictures open in the image viewer, and other files open in notepad.
 * delete moves whatever's selected to the recycle bin. new folders and files
 * get made up names for now (you can rename them with mv in the terminal).
 *
 * files can be dragged too: pick one up from the list and drop it on a
 * folder in the list to move it inside, on another part of the list to move
 * it into the folder that's showing, or out onto the desktop or the recycle
 * bin. files dragged in from the desktop land here the same way.
 */

#define TOOLBAR_Y 2
#define BUTTON_H  22
#define PATH_Y    28
#define PATH_H    20
#define LIST_Y    52
#define ROW_H     18
#define STATUS_H  20

enum { BTN_UP, BTN_NEW_FOLDER, BTN_NEW_FILE, BTN_DELETE, BTN_COUNT };

struct buttons_entry {
    const char *label;
    int x, w;
};

/* explorer.c */
extern int files_dir;
extern int files_selected;
extern char files_status[64];
extern struct scrollbar files_sb;
extern int files_drop_row;
extern const struct buttons_entry files_buttons[BTN_COUNT];
void files_set_dir(int n);
void files_select_node(int n);
void files_check_state(void);

/* actions.c */
void files_report(const char *what, int err);
void files_open_node(int n);
void files_press_button(int b);

/* draw.c */
int files_list_h(int ch);
int files_list_rows(int ch);
void files_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool files_click(struct window *win, int x, int y, bool double_click);
bool files_drag(struct window *win, int x, int y);
bool files_drop(struct window *win, int x, int y, int node, bool really);
bool files_scroll(struct window *win, int rows);
bool files_key(struct window *win, char c);
