#include "taskman.h"

/*
 * the mouse and keyboard.
 */

/* ---- input ---- */

/*
 * a click: one of the buttons along the bottom, the scrollbar, or a row in
 * the table, which selects that task.
 */
bool tm_click(struct window *win, int x, int y, bool double_click)
{
    (void)double_click;
    int ch = win->ch, lw = win->cw - SCROLLBAR_W;
    int ly = HEADER_H, lh = tm_list_h(ch);
    tm_sb.grab = -1;

    int by = ch - BOTTOM_H;
    if (y >= by && y < by + BUTTON_H) {
        for (int i = 0; i < BUTTON_COUNT; i++)
            if (x >= tm_buttons[i].x && x < tm_buttons[i].x + tm_buttons[i].w)
                tm_press_button(i);
        return true;
    }

    if (y < ly || y >= ly + lh)
        return false;
    if (x >= lw)
        return ui_scrollbar_click(&tm_sb, y - ly, lh);

    struct task *list[MAX_TASKS];
    int count = task_snapshot(list, MAX_TASKS);
    int index = tm_sb.offset + (y - ly - 2) / ROW_H;
    tm_status[0] = '\0';
    tm_selected_pid = y >= ly + 2 && index < count ? list[index]->pid : -1;
    return true;
}

bool tm_drag(struct window *win, int x, int y)
{
    (void)x;
    return ui_scrollbar_drag(&tm_sb, y - HEADER_H, tm_list_h(win->ch));
}

bool tm_scroll(struct window *win, int rows)
{
    (void)win;
    ui_scroll_by(&tm_sb, rows);
    return true;
}

bool tm_key(struct window *win, char c)
{
    (void)win;
    return ui_scroll_key(&tm_sb, c);
}
