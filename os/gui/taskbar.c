#include "desktop.h"

/*
 * the glassy taskbar: the start orb, pinned apps, window buttons and the
 * clock.
 */

struct window *const gui_pinned[] = { &files_window, &terminal_window, &gui_system_window, &mines_window };

/*
 * dialogs belong to whatever opened them, so they don't get a button of their
 * own.
 */
static bool on_taskbar(struct window *win)
{
    return win->open && !win->modal;
}

static int task_button_w(void)
{
    int open = 0;
    for (int i = 0; i < WIN_COUNT; i++)
        open += on_taskbar(gui_windows[i]);
    if (!open)
        return 0;
    int w = (GFX_WIDTH - CLOCK_W - 8 - TASK_X) / open - 4;
    return w > 140 ? 140 : w;
}

/*
 * a see-through box with its corners nipped off, which is what every button
 * on the glass taskbar is made of. light is how much white goes into it, from
 * 0 to 255.
 */
static void glass_box(int x, int y, int w, int h, int light)
{
    gfx_fill_alpha(x + 1, y, w - 2, 1, (uint32_t)(light + 48) << 24 | 0xFFFFFF);
    gfx_fill_alpha(x, y + 1, w, h - 2, (uint32_t)light << 24 | 0xFFFFFF);
    gfx_fill_alpha(x + 1, y + h - 1, w - 2, 1, 0x50000000);
}

/*
 * the start orb: a green ball lit from the top left, with a shine across its
 * top half and the white craft cube in the middle. every pixel checks 16
 * points inside itself (4 by 4) to see how much of it the circle covers, so
 * the edge comes out smooth instead of jagged.
 */
static void draw_orb(int x, int y, bool pressed)
{
    struct grad ball = { 3, { 0, 450, 1000 }, { 0x9BE15D, 0x1F9A45, 0x0A5A26 } };
    int c = ORB_D * 4;                         /* the centre and radius, in eighths of a pixel */
    int hx = ORB_D * 4 - ORB_D, hy = ORB_D * 4 - ORB_D * 2;
    int reach = ORB_D * 7;

    for (int py = 0; py < ORB_D; py++) {
        for (int px = 0; px < ORB_D; px++) {
            int cover = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    int dx = px * 8 + sx * 2 + 1 - c, dy = py * 8 + sy * 2 + 1 - c;
                    cover += dx * dx + dy * dy <= c * c;
                }
            if (!cover)
                continue;

            int mx = px * 8 + 4, my = py * 8 + 4;
            int lx = mx - hx, ly = my - hy;
            int t = gui_isqrt(lx * lx + ly * ly) * 1000 / reach;
            uint32_t color = gui_grad_at(&ball, t > 1000 ? 1000 : t);
            if (pressed)
                color = gui_mix(color, 0x000000, 1, 4);

            /* a darker rim, about a pixel and a half wide */
            int ex = mx - c, ey = my - c;
            int d = gui_isqrt(ex * ex + ey * ey);
            if (d > c - 12)
                color = gui_mix(color, 0x064018, d - (c - 12), 12);
            gfx_fill_alpha(x + px, y + py, 1, 1, (uint32_t)(cover * 255 / 16) << 24 | color);
        }
    }

    /* the shine: a pale ellipse across the top, fading out as it goes down */
    int sw = ORB_D * 7 / 10, sh = ORB_D * 4 / 10;
    for (int row = 0; row < sh; row++) {
        int dy = row * 2 - sh + 1;
        int half = sw / 2 * gui_isqrt(sh * sh - dy * dy) / sh;
        int alpha = 0x80 - row * 0x68 / sh;
        gfx_fill_alpha(x + ORB_D / 2 - half, y + 2 + row, half * 2, 1, (uint32_t)alpha << 24 | 0xFFFFFF);
    }

    if (gui_start_cube)
        gfx_blit(x + (ORB_D - 22) / 2, y + (ORB_D - 22) / 2 + 1, gui_start_cube);
    else
        ui_logo(x + (ORB_D - 16) / 2, y + (ORB_D - 16) / 2, 16);
}

/*
 * the taskbar is dark green glass over the wallpaper: lighter and more
 * see-through at the top, a hard line halfway down, and a faint white edge
 * along the top.
 */
void gui_draw_taskbar(void)
{
    int y = DESK_H, half = TASKBAR_H / 2;
    for (int row = 0; row < TASKBAR_H; row++) {
        uint32_t color, alpha;
        if (row < half) {
            color = gui_mix(0x3C8C5A, 0x0A321E, row, half - 1);
            alpha = 191 + 26 * row / (half - 1);
        } else {
            color = gui_mix(0x052314, 0x0F3C23, row - half, TASKBAR_H - half - 1);
            alpha = 230 - 13 * (row - half) / (TASKBAR_H - half - 1);
        }
        gfx_fill_alpha(0, y + row, GFX_WIDTH, 1, alpha << 24 | color);
    }
    gfx_fill_alpha(0, y, GFX_WIDTH, 1, 0x66FFFFFF);

    draw_orb(ORB_X, y + (TASKBAR_H - ORB_D) / 2, gui_menu_open);

    int py = y + (TASKBAR_H - PIN_H) / 2;
    for (int i = 0; i < PIN_COUNT; i++) {
        int px = PIN_X + i * (PIN_W + 2);
        if (gui_pinned[i]->open) {
            glass_box(px, py, PIN_W, PIN_H, 0x24);
            gfx_fill(px + PIN_W / 2 - 6, py + PIN_H - 3, 12, 2, 0x9BE15D);
        }
        ui_app_icon(gui_pinned[i]->icon, px + (PIN_W - 28) / 2, py + (PIN_H - 28) / 2, 28);
    }
    gfx_fill_alpha(TASK_X - 5, y + 6, 1, TASKBAR_H - 12, 0x60000000);
    gfx_fill_alpha(TASK_X - 4, y + 6, 1, TASKBAR_H - 12, 0x30FFFFFF);

    struct window *top = gui_focused();
    int bw = task_button_w(), bx = TASK_X, by = y + (TASKBAR_H - TASK_H) / 2;
    for (int i = 0; i < WIN_COUNT; i++) {
        struct window *win = gui_windows[i];
        if (!on_taskbar(win))
            continue;
        glass_box(bx, by, bw, TASK_H, win == top ? 0x48 : 0x18);

        /*
         * with lots of windows open the buttons get narrow, so everything is
         * kept inside its own button. once there's no room left for the
         * name, the button just shows the icon, in the middle.
         */
        gfx_clip(bx, by, bw, TASK_H);
        int tx = bx + 8;
        if (win->icon) {
            tx += 20;
            bool room = bx + bw - tx - 6 >= 12;
            ui_app_icon(win->icon, room ? bx + 6 : bx + (bw - 16) / 2, by + (TASK_H - 16) / 2, 16);
        }
        int room_w = bx + bw - tx - 6;
        if (room_w >= 12) {
            ui_text_fit(tx + 1, by + 8, win->title, room_w, 0x0A2414, false);
            ui_text_fit(tx, by + 7, win->title, room_w, C_WHITE, false);
        }
        gfx_unclip();
        bx += bw + 4;
    }

    int hour, minute, second;
    rtc_time(&hour, &minute, &second);
    char clock[8];
    ksnprintf(clock, sizeof(clock), "%02u:%02u", hour, minute);

    int cx = GFX_WIDTH - CLOCK_W;
    gfx_fill_alpha(cx, y + 6, 1, TASKBAR_H - 12, 0x60000000);
    gfx_fill_alpha(cx + 1, y + 6, 1, TASKBAR_H - 12, 0x30FFFFFF);
    int tx = cx + (CLOCK_W - ui_text_width(clock, true)) / 2;
    gui_text_shadowed(tx, y + (TASKBAR_H - 15) / 2, clock, 0, C_WHITE, 0x0A2414);
}

int gui_pin_hit(int px, int py)
{
    for (int i = 0; i < PIN_COUNT; i++)
        if (gui_inside(px, py, PIN_X + i * (PIN_W + 2), DESK_H + (TASKBAR_H - PIN_H) / 2, PIN_W, PIN_H))
            return i;
    return -1;
}

struct window *gui_taskbar_hit(int px, int py)
{
    int bw = task_button_w(), bx = TASK_X;
    for (int i = 0; i < WIN_COUNT; i++) {
        if (!on_taskbar(gui_windows[i]))
            continue;
        if (gui_inside(px, py, bx, DESK_H + (TASKBAR_H - TASK_H) / 2, bw, TASK_H))
            return gui_windows[i];
        bx += bw + 4;
    }
    return 0;
}
