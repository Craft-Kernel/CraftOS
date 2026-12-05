#include "explorer.h"

/*
 * the mouse and keyboard, and dragging files in and out.
 */

/*
 * a press on a row that might turn into a drag (-1 for none), where it
 * happened, and the folder row a dragged file is hovering over right now
 * (-2 for the folder that's showing, -1 when nothing's being dragged here).
 */
static int press_node = -1;
static uint32_t press_id;    /* AI Contribution (Bug Fix): press_node's id when it was pressed */
static int press_x, press_y;

/* ---- input ---- */

/*
 * a click in the file manager: the toolbar buttons, the scrollbar, or the
 * list. clicking an entry selects it, and double clicking opens it.
 */
bool files_click(struct window *win, int x, int y, bool double_click)
{
    files_check_state();
    files_sb.grab = -1;
    press_node = -1;

    if (y >= TOOLBAR_Y && y < TOOLBAR_Y + BUTTON_H) {
        for (int i = 0; i < BTN_COUNT; i++)
            if (x >= files_buttons[i].x && x < files_buttons[i].x + files_buttons[i].w)
                files_press_button(i);
        return true;
    }

    int lh = files_list_h(win->ch);
    if (y < LIST_Y || y >= LIST_Y + lh)
        return false;

    if (x >= win->cw - SCROLLBAR_W)
        return ui_scrollbar_click(&files_sb, y - LIST_Y, lh);

    int children[FS_MAX_NODES];
    int count = fs_list(files_dir, children, FS_MAX_NODES);
    int row = (y - LIST_Y - 2) / ROW_H;
    int index = files_sb.offset + row;

    files_status[0] = '\0';
    if (y < LIST_Y + 2 || row >= files_list_rows(win->ch) || index >= count) {
        files_selected = -1;
        return true;
    }
    if (double_click && children[index] == files_selected) {
        files_open_node(children[index]);
    } else {
        files_select_node(children[index]);
        press_node = children[index];
        press_id = fs_node(children[index])->id;
        press_x = x;
        press_y = y;
    }
    return true;
}

/*
 * dragging: the scrollbar's thumb if that's what was grabbed, or else a file
 * picked up from the list once the pointer has moved a few pixels, which the
 * desktop then carries from there.
 */
bool files_drag(struct window *win, int x, int y)
{
    if (files_sb.grab >= 0 || press_node < 0)
        return ui_scrollbar_drag(&files_sb, y - LIST_Y, files_list_h(win->ch));
    int dx = x - press_x, dy = y - press_y;
    if (dx <= 4 && dx >= -4 && dy <= 4 && dy >= -4)
        return false;
    int node = press_node;
    press_node = -1;
    /*
     * AI Contribution (Bug Fix): checked against the id from when the button
     * went down. checking the node against its own current id always passed,
     * so a file deleted and replaced in between got dragged instead.
     */
    if (!fs_alive(node, press_id))
        return true;
    if (!gui_drag_file(node)) {
        ksnprintf(files_status, sizeof(files_status), "%s is read-only, so it can't be moved.", fs_node(node)->name);
        return true;
    }
    return true;
}

/* the folder row under (x, y) in the list, or -1 if it isn't on a folder. */
static int folder_at(struct window *win, int x, int y)
{
    int lh = files_list_h(win->ch);
    if (y < LIST_Y + 2 || y >= LIST_Y + lh || x >= win->cw - SCROLLBAR_W)
        return -1;
    int children[FS_MAX_NODES];
    int count = fs_list(files_dir, children, FS_MAX_NODES);
    int row = (y - LIST_Y - 2) / ROW_H, index = files_sb.offset + row;
    if (row >= files_list_rows(win->ch) || index >= count || !fs_node(children[index])->is_dir)
        return -1;
    return children[index];
}

/*
 * a file dragged over the window. over a folder in the list (other than the
 * file itself), it would go inside that folder; anywhere else, into the
 * folder that's showing. it's only worth taking if that's somewhere new.
 * dropping onto the bin's own folder (.trash) goes through the recycle bin
 * properly, so it remembers where the file came from.
 */
bool files_drop(struct window *win, int x, int y, int node, bool really)
{
    if (x < 0) {
        files_drop_row = -1;
        return false;
    }
    files_check_state();
    int target = folder_at(win, x, y);
    if (target == node)
        target = -1;
    files_drop_row = target >= 0 ? target : -2;
    int folder = target >= 0 ? target : files_dir;
    bool to_bin = folder == fs_resolve(FS_ROOT, TRASH_DIR);
    bool ok = fs_node(node)->parent != folder && !fs_node(folder)->readonly;
    if (!ok)
        files_drop_row = -1;
    if (!really || !ok) {
        char hint[48];
        if (to_bin)
            strlcpy(hint, "Move to the Recycle Bin", sizeof(hint));
        else
            ksnprintf(hint, sizeof(hint), "Move to %s", fs_node(folder)->name);
        gui_drag_hint(hint);
        return ok;
    }

    char name[FS_NAME_MAX];
    strlcpy(name, fs_node(node)->name, sizeof(name));
    if (to_bin) {
        int err = trash_put(node);
        if (err < 0)
            files_report("Can't delete", err);
        else
            ksnprintf(files_status, sizeof(files_status), "Moved %s to the Recycle Bin", name);
    } else if (gui_move_file(node, folder)) {
        ksnprintf(files_status, sizeof(files_status), "Moved %s to %s", name, fs_node(folder)->name);
        files_select_node(target >= 0 ? -1 : node);
    }
    return true;
}

bool files_scroll(struct window *win, int rows)
{
    (void)win;
    ui_scroll_by(&files_sb, rows);
    return true;
}

bool files_key(struct window *win, char c)
{
    (void)win;
    return ui_scroll_key(&files_sb, c);
}
