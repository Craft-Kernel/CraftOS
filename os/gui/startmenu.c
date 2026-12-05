#include "desktop.h"

/*
 * the start menu: a cream panel with a green band down its left side and the
 * logo at its foot. it lists every app, then text mode, restart and shut down
 * under a line.
 */

static const struct {
    const char *label;
    int action;
    struct window *win;
} menu_items[] = {
    { "Craft Explorer", ACT_OPEN, &files_window },
    { "Terminal", ACT_OPEN, &terminal_window },
    { "Notepad", ACT_OPEN, &notepad_window },
    { "Paint", ACT_OPEN, &paint_window },
    { "Calculator", ACT_OPEN, &calc_window },
    { "Minesweeper", ACT_OPEN, &mines_window },
    { "Solitaire", ACT_OPEN, &solitaire_window },
    { "Tetris", ACT_OPEN, &tetris_window },
    { "Snake", ACT_OPEN, &snake_window },
    { "Recycle Bin", ACT_OPEN, &recycle_window },
    { "Task Manager", ACT_OPEN, &taskman_window },
    { "System", ACT_OPEN, &gui_system_window },
    { "Welcome", ACT_OPEN, &gui_welcome_window },
    { 0, ACT_SEPARATOR, 0 },
    { "Text Mode", ACT_TEXT_MODE, 0 },
    { "Restart", ACT_RESTART, 0 },
    { "Shut Down", ACT_SHUTDOWN, 0 },
};

#define MENU_COUNT ((int)(sizeof(menu_items) / sizeof(menu_items[0])))

bool gui_menu_open;
int gui_menu_hover = -1;

static int menu_height(void)
{
    int h = 6;
    for (int i = 0; i < MENU_COUNT; i++)
        h += menu_items[i].action == ACT_SEPARATOR ? SEP_H : ITEM_H;
    return h;
}

static int menu_y(void)
{
    return DESK_H - menu_height() + 2;
}

bool gui_menu_inside(int px, int py)
{
    return gui_inside(px, py, 2, menu_y(), MENU_W, menu_height());
}

/* the item under (px, py), or -1 for none or the line */
int gui_menu_hit(int px, int py)
{
    int y = menu_y() + 3;
    if (!gui_inside(px, py, 2 + 3 + BAND_W, y, MENU_W - 6 - BAND_W, menu_height() - 6))
        return -1;
    for (int i = 0; i < MENU_COUNT; i++) {
        bool sep = menu_items[i].action == ACT_SEPARATOR;
        int h = sep ? SEP_H : ITEM_H;
        if (py < y + h)
            return sep ? -1 : i;
        y += h;
    }
    return -1;
}

int gui_menu_action(int i)
{
    return menu_items[i].action;
}

struct window *gui_menu_app(int i)
{
    return menu_items[i].win;
}

/*
 * draws the menu: the panel and its band first, then each item with its icon,
 * and the one under the pointer lit up in green.
 */
void gui_draw_menu(void)
{
    int x = 2, y = menu_y(), h = menu_height();
    struct grad body = { 1, { 0 }, { C_FACE } };
    struct grad band = { 2, { 0, 1000 }, { 0x3FA865, 0x17703E } };

    gui_shape_fill(x, y, MENU_W, h, 4, 0, &body);
    gui_shape_fill(x + 3, y + 3, BAND_W, h - 6, 2, 0, &band);
    gui_shape_outline(x, y, MENU_W, h, 4, 0, C_INK);
    ui_logo(x + 3 + (BAND_W - 16) / 2, y + h - 3 - 22, 16);

    int iy = y + 3;
    int ix = x + 3 + BAND_W;
    int iw = MENU_W - 6 - BAND_W;
    for (int i = 0; i < MENU_COUNT; i++) {
        if (menu_items[i].action == ACT_SEPARATOR) {
            gfx_fill(ix + 2, iy + 3, iw - 4, 1, 0xCFCAB8);
            gfx_fill(ix + 2, iy + 4, iw - 4, 1, C_WHITE);
            iy += SEP_H;
            continue;
        }
        bool hot = i == gui_menu_hover;
        if (hot)
            gfx_fill(ix, iy, iw, ITEM_H, C_SELECT);
        if (menu_items[i].win)
            ui_app_icon(menu_items[i].win->icon, ix + 8, iy + 5, 16);
        ui_text(ix + 32, iy + 5, menu_items[i].label, hot ? C_WHITE : C_BLACK);
        iy += ITEM_H;
    }
}
