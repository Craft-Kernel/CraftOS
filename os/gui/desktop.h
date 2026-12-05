#pragma once

#include <apps.h>
#include <console.h>
#include <cpu.h>
#include <font.h>
#include <fs.h>
#include <gfx.h>
#include <gui.h>
#include <image.h>
#include <io.h>
#include <string.h>
#include <task.h>
#include <trash.h>
#include <version.h>

/*
 * the craftos desktop. this is the wallpaper with its grid of app icons, the
 * overlapping windows, and the glassy taskbar along the bottom with the start
 * orb, the pinned apps, a button for each open window and a clock. the apps
 * themselves each live in their own file, and plug in here by filling out a
 * struct window.
 *
 * you can drag a window around by its title bar, resize it from the right and
 * bottom edges, minimize it down to the taskbar, maximize it to fill the
 * desktop, or press f11 to make it full screen.
 *
 * there's no clever tracking of which bits of the screen changed. whenever
 * anything changes, the screen is marked dirty, the whole lot is redrawn into
 * the back buffer, and the back buffer gets copied to the screen. even at 1280x720
 * that's cheap enough that nobody notices.
 */

#define C_LOGO_WOOD 0xD9A35B
#define C_LOGO_DARK 0x6B3E1E

struct grad {
    int count;
    int pos[4];
    uint32_t color[4];
};
#define APP_ICONS ((int)(sizeof(app_names) / sizeof(app_names[0])))

#define WIN_COUNT ((int)(sizeof(gui_windows) / sizeof(gui_windows[0])))

/*
 * the window frame: a dark outline with rounded top corners, a glossy green
 * title bar (a muted grey-green when the window doesn't have the focus), and
 * a cream body for the app to draw in.
 *
 * the buttons on the title bar go from right to left: a red close button,
 * then maximize (only if the window can be resized), then minimize.
 */

#define TB_SIZE   18

/*
 * which edges of a window a point is on, for resizing: bit 0 means the right
 * edge and bit 1 the bottom. the bottom right corner counts as both, and it
 * gets a bigger area to grab since it's the handiest one to use.
 */
enum { EDGE_RIGHT = 1, EDGE_BOTTOM = 2 };

/*
 * the desktop icons sit in columns down the left side. a single click selects
 * one, and a double click opens its window. after the apps come the files in
 * the desktop folder in your home folder, in the same grid, and those can be
 * dragged around: onto the recycle bin, into a folder, or into a files window.
 */

#define ICON_W    80
#define ICON_H    80
#define ICON_ROWS ((DESK_H - 8) / ICON_H)
#define ICON_COLS (GFX_WIDTH / ICON_W)

struct icons_entry {
    const char *label;
    struct window *win;
    const char *icon;
};

#define ICON_COUNT ((int)(sizeof(gui_icons) / sizeof(gui_icons[0])))

/* there's only room for so many desktop files; the rest still show in the file manager */
#define DESK_FILES_MAX (ICON_ROWS * ICON_COLS - ICON_COUNT)

/*
 * a file being dragged: which one (or -1 for none), and what's under the
 * pointer right now. drop_ok says whether letting go there would do
 * anything, which is what the highlight and the little label go by.
 */
enum { DROP_NONE, DROP_WINDOW, DROP_TRASH, DROP_FOLDER, DROP_DESKTOP };

/*
 * the start menu: a cream panel with a green band down its left side, listing
 * every app, then text mode, restart and shut down under a line.
 */

#define MENU_W  190
#define ITEM_H  26
#define SEP_H   8
#define BAND_W  24

enum { ACT_OPEN, ACT_SEPARATOR, ACT_TEXT_MODE, ACT_RESTART, ACT_SHUTDOWN };

/*
 * the taskbar, from the left: the round start orb, the pinned apps (one click
 * opens them, and a little light under one means it's running), a button for
 * each open window sharing whatever space is left, and the clock. the window
 * buttons get narrower when there are lots of windows open.
 */

#define ORB_D    34
#define ORB_X    6
#define START_W  (ORB_X + ORB_D + 4)
#define PIN_X    (START_W + 4)
#define PIN_W    40
#define PIN_H    32
#define TASK_H   30
#define CLOCK_W  64

#define PIN_COUNT ((int)(sizeof(gui_pinned) / sizeof(gui_pinned[0])))
#define TASK_X    (PIN_X + PIN_COUNT * (PIN_W + 2) + 8)

/*
 * what a held down left button is doing: moving a window, resizing one,
 * dragging inside one (which gets passed on to the app), pressing on a
 * desktop file (which turns into dragging it once the pointer moves a few
 * pixels), or carrying a file around. press_x, press_y, start_w and start_h
 * remember where a move, resize or press began.
 */
enum { HOLD_NONE, HOLD_MOVE, HOLD_RESIZE, HOLD_CONTENT, HOLD_ICON, HOLD_FILE };

/* gui.c */
bool gui_inside(int px, int py, int x, int y, int w, int h);
extern struct window *const gui_windows[15];
void gui_open(struct window *win);
void gui_close(struct window *win);
void gui_toggle_maximize(struct window *win);
void gui_toggle_fullscreen(struct window *win);
void gui_close_box(struct window *win, int *x, int *y);
void gui_max_box(struct window *win, int *x, int *y);
void gui_min_box(struct window *win, int *x, int *y);
void gui_content_rect(struct window *win, int *x, int *y, int *w, int *h);
int gui_resize_edges(struct window *win, int px, int py);
int gui_edge_cursor(int edges);
struct window *gui_window_at(int px, int py);
void gui_shut_down(void);
void gui_request_exit(void);

/* widgets.c */
extern struct font *ui_font_small;
int ui_text_fit(int x, int y, const char *s, int max_w, uint32_t color, bool bold);
int ui_text_width(const char *s, bool bold);
void ui_text(int x, int y, const char *s, uint32_t color);
void ui_text_bold(int x, int y, const char *s, uint32_t color);
uint32_t gui_mix(uint32_t a, uint32_t b, int t, int n);
uint32_t ui_mix(uint32_t a, uint32_t b, int t, int n);
uint32_t gui_grad_at(const struct grad *g, int t);
struct grad gui_gloss(uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3);
int gui_isqrt(int v);
void gui_shape_fill(int x, int y, int w, int h, int rt, int rb, const struct grad *g);
void gui_shape_outline(int x, int y, int w, int h, int rt, int rb, uint32_t color);
void gui_text_shadowed(int x, int y, const char *s, int max_w, uint32_t color, uint32_t shadow);
extern struct image *gui_wallpaper, *gui_logo_16, *gui_logo_32, *gui_logo_48;
extern struct image *gui_start_cube;
void gui_load_images(void);
void ui_status_icon(int icon, int x, int y, int size);
void ui_logo(int x, int y, int size);
void ui_app_icon(const char *name, int x, int y, int size);
void ui_folder_icon(int x, int y);

/* welcome.c */
extern struct window gui_welcome_window;
extern struct window gui_system_window;

/* icons.c */
extern const struct icons_entry gui_icons[13];
extern int gui_selected_icon;
extern int gui_drag_node;
extern uint32_t gui_drag_id;
extern int gui_drop_kind, gui_drop_folder;
extern bool gui_drop_ok;
extern struct window *gui_drop_win;
extern char gui_drop_hint[48];
extern int gui_pointer_x, gui_pointer_y;
int gui_desktop_folder(void);
int gui_desktop_node(int i);
int gui_icon_at(int px, int py);
void gui_open_file(int node);
void gui_draw_icons(void);
void gui_draw_drag(void);

/* startmenu.c */
extern bool gui_menu_open;
extern int gui_menu_hover;
bool gui_menu_inside(int px, int py);
int gui_menu_hit(int px, int py);
int gui_menu_action(int i);
struct window *gui_menu_app(int i);
void gui_draw_menu(void);

/* taskbar.c */
extern struct window *const gui_pinned[4];
void gui_draw_taskbar(void);
int gui_pin_hit(int px, int py);
struct window *gui_taskbar_hit(int px, int py);

/* drag.c */
void gui_find_drop(int px, int py);
void gui_start_drag(int node);
bool gui_finish_drag(bool cancel);

/* input.c */
extern int gui_hold;
extern struct window *gui_held;
void gui_close_start_menu(void);
bool gui_on_press(int px, int py);
bool gui_on_move(int px, int py);
bool gui_on_key(char c);
bool gui_on_right_press(int px, int py);
bool gui_on_wheel(int px, int py, int notches);
