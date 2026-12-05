#include "desktop.h"
#include <sound.h>

/*
 * the windows themselves: their frames, title bars and buttons, stacking
 * them, and the loop that keeps the desktop going.
 */

bool gui_inside(int px, int py, int x, int y, int w, int h)
{
    return px >= x && py >= y && px < x + w && py < y + h;
}

/* ---- windows ---- */

/*
 * windows[] is every window in a fixed order, and it's what the taskbar goes
 * by. order[] is how they're stacked, from the back to the front. the
 * frontmost window that's open and not minimized is the one with the focus.
 */

struct window *const gui_windows[] = {
    &files_window, &terminal_window, &notepad_window, &paint_window, &mines_window, &solitaire_window, &tetris_window, &snake_window,
    &calc_window, &taskman_window, &recycle_window, &gui_system_window, &gui_welcome_window, &imgview_window, &dialog_window,
};

static struct window *order[WIN_COUNT] = {
    &dialog_window, &imgview_window, &recycle_window, &paint_window, &mines_window, &solitaire_window, &tetris_window, &snake_window, &calc_window, &gui_system_window, &taskman_window, &notepad_window, &terminal_window, &files_window,
    &gui_welcome_window,
};

static bool visible(struct window *win)
{
    return win->open && !win->minimized;
}

struct window *gui_focused(void)
{
    for (int i = WIN_COUNT - 1; i >= 0; i--)
        if (visible(order[i]))
            return order[i];
    return 0;
}

/*
 * goes up by one whenever windows open, close or change places, so the main
 * loop can tell when something it asked about changed more than its own
 * window.
 */
static uint32_t layout_gen;

static void raise(struct window *win)
{
    layout_gen++;
    int i = 0;
    while (order[i] != win)
        i++;
    for (; i < WIN_COUNT - 1; i++)
        order[i] = order[i + 1];
    order[WIN_COUNT - 1] = win;
}

/*
 * opening a window also adds it as a task, so it shows up in ps and the task
 * manager. closing it, whether from its close button or with kill from the
 * shell or task manager, takes it off the list again.
 */
static void close_from_task(void *ctx)
{
    gui_close(ctx);
}

void gui_open(struct window *win)
{
    raise(win);
    if (!win->open) {
        int pid = task_add_app(win->proc, close_from_task, win);
        win->pid = pid > 0 ? pid : 0;
    }
    win->open = true;
    win->minimized = false;
}

void gui_close(struct window *win)
{
    layout_gen++;
    if (win->pid)
        task_remove(win->pid);
    win->pid = 0;
    win->open = false;
    win->fullscreen = false;
}

/*
 * maximizing remembers where the window was, so restoring it can put it back
 * exactly where it came from. full screen is a separate thing: it covers the
 * taskbar too and hides the window's frame, but doesn't touch the window's
 * own position at all.
 */
void gui_toggle_maximize(struct window *win)
{
    if (!win->resizable)
        return;
    if (win->maximized) {
        win->x = win->normal_x;
        win->y = win->normal_y;
        win->w = win->normal_w;
        win->h = win->normal_h;
        win->maximized = false;
    } else {
        win->normal_x = win->x;
        win->normal_y = win->y;
        win->normal_w = win->w;
        win->normal_h = win->h;
        win->x = 0;
        win->y = 0;
        win->w = GFX_WIDTH;
        win->h = DESK_H;
        win->maximized = true;
    }
}

static uint32_t fullscreen_since;

void gui_toggle_fullscreen(struct window *win)
{
    if (!win->resizable)
        return;
    win->fullscreen = !win->fullscreen;
    fullscreen_since = timer_ticks();
}
#define FRAME_R   6

void gui_close_box(struct window *win, int *x, int *y)
{
    *x = win->x + win->w - TB_SIZE - 4;
    *y = win->y + 3;
}

void gui_max_box(struct window *win, int *x, int *y)
{
    *x = win->x + win->w - TB_SIZE * 2 - 6;
    *y = win->y + 3;
}

void gui_min_box(struct window *win, int *x, int *y)
{
    *x = win->x + win->w - TB_SIZE * (win->resizable ? 3 : 2) - (win->resizable ? 8 : 6);
    *y = win->y + 3;
}

void gui_content_rect(struct window *win, int *x, int *y, int *w, int *h)
{
    if (win->fullscreen) {
        *x = 0;
        *y = 0;
        *w = GFX_WIDTH;
        *h = GFX_HEIGHT;
    } else {
        *x = win->x + 4;
        *y = win->y + TITLE_H + 3;
        *w = win->w - 8;
        *h = win->h - TITLE_H - 7;
    }
    win->cw = *w;
    win->ch = *h;
}

static void title_button(int x, int y, bool close)
{
    struct grad red = gui_gloss(0xF08A7A, 0xC8321F, 0xA8200F, 0xD04A30);
    struct grad green = gui_gloss(0x8FDCA6, 0x3FA363, 0x2E8A50, 0x46A86A);
    gui_shape_fill(x, y, TB_SIZE, TB_SIZE, 3, 3, close ? &red : &green);
    gui_shape_outline(x, y, TB_SIZE, TB_SIZE, 3, 3, close ? 0x6A0F08 : 0x144D2B);
}

/*
 * draws the buttons on a window's title bar, each with its symbol in white.
 * the maximize button shows two overlapping boxes while the window is
 * maximized (meaning "restore"), and one big box otherwise. dialogs only get
 * a close button.
 */
static void draw_title_buttons(struct window *win)
{
    int bx, by;

    /* close: a white x, three pixels thick */
    gui_close_box(win, &bx, &by);
    title_button(bx, by, true);
    for (int i = 0; i < 8; i++) {
        gfx_fill(bx + 4 + i, by + 5 + i, 3, 1, C_WHITE);
        gfx_fill(bx + 11 - i, by + 5 + i, 3, 1, C_WHITE);
    }

    if (win->resizable) {
        gui_max_box(win, &bx, &by);
        title_button(bx, by, false);
        if (win->maximized) {
            gfx_rect(bx + 7, by + 4, 7, 6, C_WHITE);
            gfx_fill(bx + 7, by + 5, 7, 1, C_WHITE);
            gui_shape_fill(bx + 4, by + 8, 7, 6, 0, 0, &(struct grad){ 1, { 0 }, { 0x3FA363 } });
            gfx_rect(bx + 4, by + 8, 7, 6, C_WHITE);
            gfx_fill(bx + 4, by + 9, 7, 1, C_WHITE);
        } else {
            gfx_rect(bx + 4, by + 4, 10, 10, C_WHITE);
            gfx_fill(bx + 4, by + 5, 10, 1, C_WHITE);
        }
    }

    if (win->modal)
        return;
    gui_min_box(win, &bx, &by);
    title_button(bx, by, false);
    gfx_fill(bx + 5, by + 11, 7, 2, C_WHITE);
}

/*
 * draws one window: the frame and the title bar (with its icon, title and
 * buttons), then the app's own content. the title gets cut short so it never
 * runs under the buttons. everything is clipped, first to the window and then
 * to its content area, so an app can't scribble outside its own space. a full
 * screen window skips the frame and just draws its content over the whole
 * screen.
 */
static void draw_window(struct window *win, bool active)
{
    int cx, cy, cw, ch;
    gui_content_rect(win, &cx, &cy, &cw, &ch);

    if (!win->fullscreen) {
        int x = win->x, y = win->y, w = win->w, h = win->h;
        gfx_clip(x, y, w, h);

        struct grad title = active ? gui_gloss(0x5FBF7A, 0x2E8B4F, 0x1F7340, 0x2A8A4C)
                                   : gui_gloss(0xB9CFC1, 0x92B09D, 0x86A392, 0x95AF9F);
        struct grad body = { 1, { 0 }, { C_FACE } };
        gui_shape_fill(x, y, w, TITLE_H + 1, FRAME_R, 0, &title);
        gui_shape_fill(x, y + TITLE_H + 1, w, h - TITLE_H - 1, 0, 2, &body);
        gfx_fill(x + 1, y + TITLE_H, w - 2, 1, active ? 0x144D2B : 0x6F8A7A);
        gui_shape_outline(x, y, w, h, FRAME_R, 2, C_INK);

        int buttons = win->modal ? 1 : win->resizable ? 3 : 2;
        int max_w = w - 16 - buttons * (TB_SIZE + 2);
        int tx = x + 8;
        if (win->icon) {
            ui_app_icon(win->icon, x + 6, y + 3, 16);
            tx += 18;
            max_w -= 18;
        }
        gui_text_shadowed(tx, y + 3, win->title, max_w,
                      active ? C_WHITE : 0xEEF3EF, active ? 0x0D3B20 : 0x5D7466);
        draw_title_buttons(win);
    }

    gfx_clip(cx, cy, cw, ch);
    win->draw(win, cx, cy, cw, ch);
    gfx_unclip();
}

int gui_resize_edges(struct window *win, int px, int py)
{
    if (!win->resizable || win->maximized || win->fullscreen)
        return 0;
    if (!gui_inside(px, py, win->x, win->y, win->w, win->h))
        return 0;

    int right = win->x + win->w, bottom = win->y + win->h;
    if (px >= right - 12 && py >= bottom - 12)
        return EDGE_RIGHT | EDGE_BOTTOM;
    int edges = 0;
    if (px >= right - 4)
        edges |= EDGE_RIGHT;
    if (py >= bottom - 4)
        edges |= EDGE_BOTTOM;
    return edges;
}

int gui_edge_cursor(int edges)
{
    switch (edges) {
    case EDGE_RIGHT:               return CURSOR_RESIZE_H;
    case EDGE_BOTTOM:              return CURSOR_RESIZE_V;
    case EDGE_RIGHT | EDGE_BOTTOM: return CURSOR_RESIZE_D;
    default:                       return CURSOR_ARROW;
    }
}

/* the frontmost window that's showing under a point, if there is one. */
struct window *gui_window_at(int px, int py)
{
    struct window *top = gui_focused();
    if (top && top->fullscreen)
        return top;
    for (int i = WIN_COUNT - 1; i >= 0; i--)
        if (visible(order[i]) && gui_inside(px, py, order[i]->x, order[i]->y, order[i]->w, order[i]->h))
            return order[i];
    return 0;
}

/* ---- drawing everything ---- */

/*
 * draws the whole desktop from the back to the front: the wallpaper, the
 * icons, the windows, the taskbar and the start menu. a full screen window
 * gets drawn last, over the taskbar, and for its first two seconds there's a
 * little note saying how to get back out.
 */
static void draw_all(void)
{
    gfx_unclip();
    if (gui_wallpaper)
        gfx_blit(0, 0, gui_wallpaper);
    else
        gfx_fill(0, 0, GFX_WIDTH, GFX_HEIGHT, C_DESKTOP);
    gui_draw_icons();

    struct window *top = gui_focused();
    bool fullscreen = top && top->fullscreen;
    for (int i = 0; i < WIN_COUNT; i++)
        if (visible(order[i]) && !(fullscreen && order[i] == top))
            draw_window(order[i], order[i] == top);

    gui_draw_taskbar();
    if (gui_menu_open)
        gui_draw_menu();

    if (fullscreen) {
        draw_window(top, true);
        if (timer_ticks() - fullscreen_since < 2 * timer_hz()) {
            const char *hint = "Full screen. Press F11 to exit.";
            int w = ui_text_width(hint, false) + 16;
            int x = (GFX_WIDTH - w) / 2;
            gfx_fill(x, 8, w, 24, 0xFFFFE1);
            gfx_rect(x, 8, w, 24, C_BLACK);
            ui_text(x + 8, 12, hint, C_BLACK);
        }
    }
    gui_draw_drag();
}

/*
 * shutting down: say goodbye, then ask the emulator to turn the power off. on
 * real hardware that might not work, so the message just stays up and the cpu
 * stops.
 */
void gui_shut_down(void)
{
    gfx_unclip();
    gfx_fill(0, 0, GFX_WIDTH, GFX_HEIGHT, C_BLACK);
    const char *l1 = "CraftOS has shut down.";
    const char *l2 = "You can turn off your computer now.";
    ui_text_bold((GFX_WIDTH - ui_text_width(l1, true)) / 2, 210, l1, 0xFF9020);
    ui_text((GFX_WIDTH - ui_text_width(l2, false)) / 2, 234, l2, 0xFF9020);
    gfx_present(GFX_WIDTH, GFX_HEIGHT);

    machine_poweroff();
    halt_forever();
}

/* ---- running the desktop ---- */

static bool exit_requested;
static volatile bool poked;

void gui_poke(void)
{
    poked = true;
}

void gui_request_exit(void)
{
    exit_requested = true;
}

/* ---- redrawing only what changed ---- */

/*
 * the patches of the screen that need drawing again before the next present.
 * there's room for a handful; if more pile up than that, they all get merged
 * into one big rectangle around the lot, which is never wrong, just slower.
 */

#define DAMAGE_MAX 8

struct patch {
    int x0, y0, x1, y1;
};

static struct patch damage[DAMAGE_MAX];
static int damage_count;

static void damage_rect(int x, int y, int w, int h)
{
    struct patch p = { x, y, x + w, y + h };
    if (p.x0 < 0) p.x0 = 0;
    if (p.y0 < 0) p.y0 = 0;
    if (p.x1 > GFX_WIDTH) p.x1 = GFX_WIDTH;
    if (p.y1 > GFX_HEIGHT) p.y1 = GFX_HEIGHT;
    if (p.x0 >= p.x1 || p.y0 >= p.y1)
        return;

    for (int i = 0; i < damage_count; i++) {
        struct patch *d = &damage[i];
        if (p.x0 >= d->x0 && p.y0 >= d->y0 && p.x1 <= d->x1 && p.y1 <= d->y1)
            return;
    }
    if (damage_count < DAMAGE_MAX) {
        damage[damage_count++] = p;
        return;
    }
    struct patch *all = &damage[0];
    for (int i = 1; i < damage_count; i++) {
        if (damage[i].x0 < all->x0) all->x0 = damage[i].x0;
        if (damage[i].y0 < all->y0) all->y0 = damage[i].y0;
        if (damage[i].x1 > all->x1) all->x1 = damage[i].x1;
        if (damage[i].y1 > all->y1) all->y1 = damage[i].y1;
    }
    damage_count = 1;
    damage_rect(p.x0, p.y0, p.x1 - p.x0, p.y1 - p.y0);
}

static void damage_all(void)
{
    damage[0] = (struct patch){ 0, 0, GFX_WIDTH, GFX_HEIGHT };
    damage_count = 1;
}

/*
 * draws every patch that changed and copies just those to the screen. each
 * patch gets the whole desktop drawn again, back to front, but with the limit
 * set to the patch, so all the drawing outside it is skipped.
 */
static void redraw_damage(int mx, int my)
{
    for (int i = 0; i < damage_count; i++) {
        struct patch *d = &damage[i];
        gfx_limit(d->x0, d->y0, d->x1 - d->x0, d->y1 - d->y0);
        draw_all();
        gfx_unlimit();
        gfx_present_rect(d->x0, d->y0, d->x1 - d->x0, d->y1 - d->y0, mx, my);
    }
    damage_count = 0;
}

/*
 * an app's tick said its window changed. usually that only means its own
 * window and its taskbar button (in case the title changed). but if the
 * window moved, or windows opened, closed or swapped places along the way,
 * it's safer to redraw the lot.
 */
static void damage_window(struct window *win, int x, int y, int w, int h, uint32_t gen)
{
    struct window *top = gui_focused();
    if (gen != layout_gen || win->x != x || win->y != y || win->w != w || win->h != h ||
        (top && top->fullscreen)) {
        damage_all();
        return;
    }
    damage_rect(x, y, w, h);
    damage_rect(0, DESK_H, GFX_WIDTH, TASKBAR_H);
}

/*
 * the desktop's main loop. it waits for the next interrupt (which lets other
 * tasks have a go), then looks at what's changed: keys, the mouse, apps
 * asking to be redrawn, and the clock ticking over to a new second.
 *
 * anything you do with the keyboard or mouse redraws the whole screen, since
 * a click can change just about anything. but the things that happen on
 * their own all the time are kept small: an app's tick only redraws its own
 * window (and the taskbar), and the clock only redraws the taskbar. if only
 * the mouse moved, just the pointer gets drawn again.
 */
static void gui_run(void)
{
    int mx = 0, my = 0, last_mx = -1, last_my = -1, wheel;
    uint8_t buttons, last_buttons = 0;
    uint32_t last_second = (uint32_t)-1;
    bool dirty = true;

    damage_all();
    while (!exit_requested) {
        char c;
        while (keyboard_poll(&c))
            dirty |= gui_on_key(c);

        mouse_get(&mx, &my, &buttons, &wheel);
        bool moved = mx != last_mx || my != last_my;
        if (moved)
            dirty |= gui_on_move(mx, my);
        if ((buttons & 1) && !(last_buttons & 1))
            dirty |= gui_on_press(mx, my);
        if (!(buttons & 1)) {
            if (gui_hold == HOLD_FILE)
                dirty |= gui_finish_drag(false);
            else if (gui_hold == HOLD_CONTENT && gui_held && gui_held->release)
                dirty |= gui_held->release(gui_held);
            gui_hold = HOLD_NONE;
        }
        if ((buttons & 2) && !(last_buttons & 2))
            dirty |= gui_on_right_press(mx, my);
        if (wheel)
            dirty |= gui_on_wheel(mx, my, wheel);
        last_buttons = buttons;

        if (poked) {
            poked = false;
            dirty = true;
        }
        if (dirty) {
            damage_all();
            dirty = false;
        }

        for (int i = 0; i < WIN_COUNT; i++) {
            struct window *win = gui_windows[i];
            if (!win->tick || !win->open || win->minimized)
                continue;
            int x = win->x, y = win->y, w = win->w, h = win->h;
            uint32_t gen = layout_gen;
            if (win->tick(win))
                damage_window(win, x, y, w, h, gen);
        }

        /*
         * the clock lives in the taskbar. a full screen window covers the
         * taskbar, but its "press f11" note goes away after two seconds, so
         * then it's the whole screen
         */
        uint32_t second = timer_ticks() / timer_hz();
        if (second != last_second) {
            last_second = second;
            struct window *top = gui_focused();
            if (top && top->fullscreen)
                damage_all();
            else
                damage_rect(0, DESK_H, GFX_WIDTH, TASKBAR_H);
        }

        /*
         * the pointer moves first, so its old spot gets tidied up even when
         * the patches being redrawn are somewhere else entirely
         */
        if (moved)
            gfx_move_cursor(mx, my);
        if (damage_count)
            redraw_damage(mx, my);
        last_mx = mx;
        last_my = my;

        task_wait();
    }
}

/*
 * the desktop always opens on a fresh welcome window, and leaving it closes
 * every app, so nothing gets left behind in the task list while you're back
 * on the text screen. the terminal's shell keeps going between visits, so
 * your current folder is still there when you come back.
 */
bool gui_start(void)
{
    static bool terminal_ready;

    if (!gfx_init())
        return false;
    gui_load_images();
    if (!terminal_ready) {
        terminal_init();
        terminal_ready = true;
    }

    task_rename(task_main_pid(), "desktop");
    exit_requested = false;
    gui_close_start_menu();
    gui_hold = HOLD_NONE;
    gui_open(&gui_welcome_window);
    sound_chime(CHIME_DESKTOP);

    gui_run();

    for (int i = 0; i < WIN_COUNT; i++)
        if (gui_windows[i]->open)
            gui_close(gui_windows[i]);
    gfx_exit();
    console_clear();
    task_rename(task_main_pid(), "shell");
    return true;
}
