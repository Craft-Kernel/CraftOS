#include "desktop.h"

/*
 * the mouse and keyboard: pressing, moving, clicking, keys and the wheel.
 */

int gui_hold;
struct window *gui_held;
static int hold_edges;
static int press_x, press_y, start_w, start_h;
static int icon_press_node;

/* ---- the mouse and keyboard ---- */

/*
 * two clicks count as a double click when they come within half a second and
 * a few pixels of each other. the second click of a pair starts things over,
 * so a triple click doesn't turn into two double clicks.
 */
static uint32_t last_click_tick;
static int last_click_x, last_click_y;
static bool last_click_valid;

static bool is_double_click(int px, int py)
{
    uint32_t now = timer_ticks();
    int dx = px - last_click_x, dy = py - last_click_y;
    bool dbl = last_click_valid && now - last_click_tick < timer_hz() / 2 &&
               dx > -5 && dx < 5 && dy > -5 && dy < 5;

    last_click_valid = !dbl;
    last_click_tick = now;
    last_click_x = px;
    last_click_y = py;
    return dbl;
}

/*
 * the start menu asks before restarting or shutting down, and these run if
 * you say yes.
 */
static void restart_yes(void *ctx)
{
    (void)ctx;
    machine_reboot();
}

static void shut_down_yes(void *ctx)
{
    (void)ctx;
    gui_shut_down();
}

static void run_menu_item(int i)
{
    switch (gui_menu_action(i)) {
    case ACT_OPEN:
        gui_open(gui_menu_app(i));
        break;
    case ACT_TEXT_MODE:
        gui_request_exit();
        break;
    case ACT_RESTART:
        gui_confirm(ICON_QUESTION, "Restart", "Restart CraftOS now? Anything not saved will be lost.", restart_yes, 0);
        break;
    case ACT_SHUTDOWN:
        gui_confirm(ICON_QUESTION, "Shut Down", "Shut down CraftOS now? Anything not saved will be lost.", shut_down_yes, 0);
        break;
    }
}

static void open_start_menu(void)
{
    gui_menu_open = true;
    gui_menu_hover = -1;
}

void gui_close_start_menu(void)
{
    gui_menu_open = false;
}

static bool menu_point(int item)
{
    if (item == gui_menu_hover)
        return false;
    gui_menu_hover = item;
    return true;
}

/* a click while the menu is open. true if it landed on the menu. */
static bool start_menu_click(int px, int py)
{
    if (!gui_menu_inside(px, py))
        return false;
    int item = gui_menu_hit(px, py);
    if (item >= 0) {
        gui_close_start_menu();
        run_menu_item(item);
    }
    return true;
}

static void click_content(struct window *win, int px, int py, bool dbl)
{
    int cx, cy, cw, ch;
    gui_content_rect(win, &cx, &cy, &cw, &ch);
    if (!gui_inside(px, py, cx, cy, cw, ch))
        return;
    gui_hold = HOLD_CONTENT;
    gui_held = win;
    if (win->click)
        win->click(win, px - cx, py - cy, dbl);
}

/*
 * works out what a click on a window hit: the close, maximize or minimize
 * button, a resize edge, the title bar, or else the content inside.
 */
static void click_window(struct window *win, int px, int py, bool dbl)
{
    gui_open(win);
    if (win->fullscreen) {
        click_content(win, px, py, dbl);
        return;
    }

    int bx, by;
    gui_close_box(win, &bx, &by);
    if (gui_inside(px, py, bx, by, TB_SIZE, TB_SIZE)) {
        if (!win->can_close || win->can_close(win))
            gui_close(win);
        return;
    }
    if (win->resizable) {
        gui_max_box(win, &bx, &by);
        if (gui_inside(px, py, bx, by, TB_SIZE, TB_SIZE)) {
            gui_toggle_maximize(win);
            return;
        }
    }
    gui_min_box(win, &bx, &by);
    if (!win->modal && gui_inside(px, py, bx, by, TB_SIZE, TB_SIZE)) {
        win->minimized = true;
        return;
    }

    int edges = gui_resize_edges(win, px, py);
    if (edges) {
        gui_hold = HOLD_RESIZE;
        gui_held = win;
        hold_edges = edges;
        press_x = px;
        press_y = py;
        start_w = win->w;
        start_h = win->h;
        return;
    }

    if (gui_inside(px, py, win->x, win->y, win->w, TITLE_H + 1)) {
        if (dbl) {
            gui_toggle_maximize(win);
        } else if (!win->maximized) {
            gui_hold = HOLD_MOVE;
            gui_held = win;
            press_x = px - win->x;
            press_y = py - win->y;
        }
        return;
    }

    click_content(win, px, py, dbl);
}

/*
 * a left click goes to the first thing it hits, from the front to the back: a
 * full screen window, the start menu, the taskbar, the windows from the top
 * down, and finally the desktop icons. returns whether anything changed on
 * screen.
 */
bool gui_on_press(int px, int py)
{
    gui_pointer_x = px;
    gui_pointer_y = py;
    bool dbl = is_double_click(px, py);
    struct window *top = gui_focused();

    /* while a dialog is up, it's the only thing you can click */
    if (top && top->modal) {
        if (!gui_inside(px, py, top->x, top->y, top->w, top->h))
            return false;
        click_window(top, px, py, dbl);
        return true;
    }

    if (top && top->fullscreen) {
        click_window(top, px, py, dbl);
        return true;
    }

    if (gui_menu_open) {
        if (start_menu_click(px, py))
            return true;
        gui_close_start_menu();
        if (gui_inside(px, py, 0, DESK_H, START_W, TASKBAR_H))
            return true;
    }

    if (py >= DESK_H) {
        if (gui_inside(px, py, 0, DESK_H, START_W, TASKBAR_H)) {
            open_start_menu();
            return true;
        }

        int pin = gui_pin_hit(px, py);
        if (pin >= 0) {
            gui_open(gui_pinned[pin]);
            return true;
        }

        /*
         * the focused window's button minimizes it, and any other button
         * brings that window up.
         */
        struct window *win = gui_taskbar_hit(px, py);
        if (win && win == top)
            win->minimized = true;
        else if (win)
            gui_open(win);
        return true;
    }

    struct window *win = gui_window_at(px, py);
    if (win) {
        click_window(win, px, py, dbl);
        return true;
    }

    /*
     * an app icon opens on a double click. a file icon opens the same way,
     * and a press on one might also be the start of dragging it.
     */
    int i = gui_icon_at(px, py);
    if (i >= 0) {
        gui_selected_icon = i;
        int node = gui_desktop_node(i);
        if (node < 0) {
            if (dbl)
                gui_open(gui_icons[i].win);
        } else if (dbl) {
            gui_open_file(node);
        } else {
            gui_hold = HOLD_ICON;
            icon_press_node = node;
            press_x = px;
            press_y = py;
        }
        return true;
    }

    gui_selected_icon = -1;
    return true;
}

/*
 * when you move a window, enough of it stays on screen that you can always
 * grab the title bar again. resizing stops at the window's smallest size and
 * at the edges of the desktop.
 */
bool gui_on_move(int px, int py)
{
    gui_pointer_x = px;
    gui_pointer_y = py;

    if (gui_hold == HOLD_FILE) {
        if (!fs_alive(gui_drag_node, gui_drag_id)) {
            gui_finish_drag(true);
            gui_hold = HOLD_NONE;
        } else {
            gui_find_drop(px, py);
        }
        return true;
    }

    /* a desktop file becomes a drag once the pointer has moved a few pixels */
    if (gui_hold == HOLD_ICON) {
        int dx = px - press_x, dy = py - press_y;
        if ((dx > 4 || dx < -4 || dy > 4 || dy < -4) && !fs_node(icon_press_node)->readonly)
            gui_start_drag(icon_press_node);
        return gui_hold == HOLD_FILE;
    }

    if (gui_hold == HOLD_MOVE) {
        int x = px - press_x, y = py - press_y;
        if (x < 40 - gui_held->w) x = 40 - gui_held->w;
        if (x > GFX_WIDTH - 40) x = GFX_WIDTH - 40;
        if (y < 0) y = 0;
        if (y > DESK_H - TITLE_H) y = DESK_H - TITLE_H;
        gui_held->x = x;
        gui_held->y = y;
        return true;
    }

    if (gui_hold == HOLD_RESIZE) {
        if (hold_edges & EDGE_RIGHT) {
            int w = start_w + px - press_x;
            if (w < gui_held->min_w) w = gui_held->min_w;
            if (w > GFX_WIDTH - gui_held->x) w = GFX_WIDTH - gui_held->x;
            gui_held->w = w;
        }
        if (hold_edges & EDGE_BOTTOM) {
            int h = start_h + py - press_y;
            if (h < gui_held->min_h) h = gui_held->min_h;
            if (h > DESK_H - gui_held->y) h = DESK_H - gui_held->y;
            gui_held->h = h;
        }
        return true;
    }

    if (gui_hold == HOLD_CONTENT) {
        if (!gui_held->drag)
            return false;
        int cx, cy, cw, ch;
        gui_content_rect(gui_held, &cx, &cy, &cw, &ch);
        return gui_held->drag(gui_held, px - cx, py - cy);
    }

    struct window *win = gui_window_at(px, py);
    gfx_set_cursor(win ? gui_edge_cursor(gui_resize_edges(win, px, py)) : CURSOR_ARROW);

    if (gui_menu_open)
        return menu_point(gui_menu_hit(px, py));

    /*
     * tell the window under the pointer where it is, for things like showing
     * a link's address
     */
    if (win && win->hover) {
        int cx, cy, cw, ch;
        gui_content_rect(win, &cx, &cy, &cw, &ch);
        if (gui_inside(px, py, cx, cy, cw, ch))
            return win->hover(win, px - cx, py - cy);
    }
    return false;
}

/*
 * a key press. a dialog gets every key while it's up. otherwise ctrl+alt+del
 * always opens the task manager, escape closes the start menu, f11 flips the
 * focused window in and out of full screen, and anything else goes to the
 * focused window.
 */
bool gui_on_key(char c)
{
    if (gui_hold == HOLD_FILE && c == 27) {
        gui_finish_drag(true);
        gui_hold = HOLD_NONE;
        return true;
    }

    struct window *win = gui_focused();
    if (win && win->modal)
        return win->key && win->key(win, c);

    if (c == KEY_CTRL_ALT_DEL) {
        gui_open(&taskman_window);
        return true;
    }
    if (gui_menu_open && c == 27) {
        gui_close_start_menu();
        return true;
    }
    if (!win)
        return false;
    if (c == KEY_F11) {
        gui_toggle_fullscreen(win);
        return true;
    }
    return win->key && win->key(win, c);
}

/* the wheel scrolls whatever's under the pointer, three rows per notch. */
/* the right button only does anything inside a window that wants it. */
bool gui_on_right_press(int px, int py)
{
    struct window *top = gui_focused();
    if (top && top->modal)
        return false;
    if (gui_menu_open) {
        gui_close_start_menu();
        return true;
    }

    struct window *win = gui_window_at(px, py);
    if (!win)
        return false;
    gui_open(win);
    int cx, cy, cw, ch;
    gui_content_rect(win, &cx, &cy, &cw, &ch);
    if (win->right_click && px >= cx && py >= cy && px < cx + cw && py < cy + ch)
        win->right_click(win, px - cx, py - cy);
    return true;
}

bool gui_on_wheel(int px, int py, int notches)
{
    struct window *top = gui_focused();
    if (top && top->modal)
        return false;
    struct window *win = gui_window_at(px, py);
    return win && win->scroll && win->scroll(win, notches * 3);
}
