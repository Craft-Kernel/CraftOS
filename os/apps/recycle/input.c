#include "recycle.h"

/*
 * the mouse and keyboard, and files dropped onto the window.
 */

/* ---- input ---- */

/*
 * a click: the toolbar, the scrollbar, or a row in the list, which selects
 * it. double clicking the selected row restores it.
 */
bool bin_click(struct window *win, int x, int y, bool double_click)
{
    bin_check_state();
    bin_sb.grab = -1;

    if (y >= TOOLBAR_Y && y < TOOLBAR_Y + BUTTON_H) {
        for (int i = 0; i < BTN_COUNT; i++)
            if (x >= bin_buttons[i].x && x < bin_buttons[i].x + bin_buttons[i].w)
                bin_press_button(i);
        return true;
    }

    int lh = bin_list_h(win->ch);
    if (y < LIST_Y || y >= LIST_Y + lh)
        return false;
    if (x >= win->cw - SCROLLBAR_W)
        return ui_scrollbar_click(&bin_sb, y - LIST_Y, lh);

    int items[FS_MAX_NODES];
    int count = trash_list(items, FS_MAX_NODES);
    int row = (y - LIST_Y - 2) / ROW_H;
    int index = bin_sb.offset + row;
    bin_status[0] = '\0';
    if (y < LIST_Y + 2 || row >= bin_list_rows(win->ch) || index >= count) {
        bin_selected = -1;
        return true;
    }
    /* a double click puts it back */
    if (double_click && items[index] == bin_selected) {
        bin_restore(bin_selected);
        return true;
    }
    bin_selected = items[index];
    bin_selected_id = fs_node(bin_selected)->id;
    return true;
}

bool bin_drag(struct window *win, int x, int y)
{
    (void)x;
    return ui_scrollbar_drag(&bin_sb, y - LIST_Y, bin_list_h(win->ch));
}

bool bin_scroll(struct window *win, int rows)
{
    (void)win;
    ui_scroll_by(&bin_sb, rows);
    return true;
}

bool bin_key(struct window *win, char c)
{
    (void)win;
    return ui_scroll_key(&bin_sb, c);
}

/*
 * a file dragged over the bin goes into it when it's let go, unless it's
 * already in there.
 */
bool bin_drop(struct window *win, int x, int y, int node, bool really)
{
    (void)win, (void)y;
    int bin = fs_resolve(FS_ROOT, TRASH_DIR);
    bin_drop_over = x >= 0 && fs_node(node)->parent != bin && node != bin;
    if (bin_drop_over)
        gui_drag_hint("Move to the Recycle Bin");
    if (!really || !bin_drop_over)
        return bin_drop_over;
    bin_drop_over = false;

    char name[FS_NAME_MAX];
    strlcpy(name, fs_node(node)->name, sizeof(name));
    int err = trash_put(node);
    if (err < 0) {
        ksnprintf(bin_status, sizeof(bin_status), "Can't move %s here: %s", name, fs_error(err));
        gui_message(ICON_FAIL, "Recycle Bin", bin_status);
    } else {
        ksnprintf(bin_status, sizeof(bin_status), "Moved %s to the Recycle Bin", name);
    }
    return true;
}
