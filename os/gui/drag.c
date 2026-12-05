#include "desktop.h"

/*
 * dragging files around the desktop, into folders and onto the recycle bin.
 */

/* ---- dragging files ---- */

/* true if node is the recycle bin itself, or anything inside it. */
static bool in_bin(int node)
{
    int bin = fs_resolve(FS_ROOT, TRASH_DIR);
    for (int n = node; bin >= 0 && n != FS_ROOT; n = fs_node(n)->parent)
        if (n == bin)
            return true;
    return bin >= 0 && node == bin;
}

bool gui_move_file(int node, int folder)
{
    if (fs_node(node)->parent == folder)
        return true;
    char path[128], msg[128];
    fs_path(folder, path, sizeof(path));
    int err = fs_move(node, FS_ROOT, path);
    if (err < 0) {
        ksnprintf(msg, sizeof(msg), "Couldn't move %s into %s: %s.", fs_node(node)->name, path, fs_error(err));
        gui_message(ICON_FAIL, "Move", msg);
        return false;
    }
    return true;
}

/*
 * works out what the dragged file is over: a window that takes drops (which
 * gets asked, so it can highlight the spot), the recycle bin icon, a folder
 * on the desktop, or the empty desktop. the taskbar, title bars and windows
 * that don't take files are nothing. a window the file just left gets told,
 * so it can clear its highlight.
 */
void gui_find_drop(int px, int py)
{
    struct window *old = gui_drop_win;
    gui_drop_kind = DROP_NONE;
    gui_drop_ok = false;
    gui_drop_win = 0;
    gui_drop_hint[0] = '\0';

    if (gui_drag_node >= 0 && py < DESK_H) {
        struct window *win = gui_window_at(px, py);
        if (win) {
            int cx, cy, cw, ch;
            gui_content_rect(win, &cx, &cy, &cw, &ch);
            if (win->drop && gui_inside(px, py, cx, cy, cw, ch)) {
                gui_drop_kind = DROP_WINDOW;
                gui_drop_win = win;
                gui_drop_ok = win->drop(win, px - cx, py - cy, gui_drag_node, false);
            }
        } else {
            int i = gui_icon_at(px, py), node = gui_desktop_node(i);
            int parent = fs_node(gui_drag_node)->parent;
            if (i >= 0 && i < ICON_COUNT && gui_icons[i].win == &recycle_window) {
                gui_drop_kind = DROP_TRASH;
                gui_drop_ok = !in_bin(gui_drag_node);
            } else if (node >= 0 && node != gui_drag_node && fs_node(node)->is_dir) {
                gui_drop_kind = DROP_FOLDER;
                gui_drop_folder = node;
                gui_drop_ok = parent != node;
            } else {
                gui_drop_kind = DROP_DESKTOP;
                gui_drop_ok = parent != gui_desktop_folder();
            }
        }
    }
    if (old && old != gui_drop_win && old->drop)
        old->drop(old, -1, -1, gui_drag_node, false);
}

void gui_start_drag(int node)
{
    gui_drag_node = node;
    gui_drag_id = fs_node(node)->id;
    gui_hold = HOLD_FILE;
    gui_held = 0;
    gfx_set_cursor(CURSOR_ARROW);
    gui_find_drop(gui_pointer_x, gui_pointer_y);
}

bool gui_drag_file(int node)
{
    if (gui_hold != HOLD_CONTENT || node < 0 || fs_node(node)->readonly)
        return false;
    gui_start_drag(node);
    return true;
}

/*
 * letting go of a dragged file (or escape, which cancels). if where it
 * landed would take it, it gets moved there or into the recycle bin, and
 * any problem shows up as a dialog. either way the window it was over gets
 * told to clear its highlight.
 */
bool gui_finish_drag(bool cancel)
{
    if (gui_drag_node < 0)
        return false;
    int node = gui_drag_node;
    if (!fs_alive(node, gui_drag_id))
        cancel = true;
    if (!cancel)
        gui_find_drop(gui_pointer_x, gui_pointer_y);
    gui_drag_node = -1;

    if (!cancel && gui_drop_ok) {
        if (gui_drop_kind == DROP_WINDOW) {
            int cx, cy, cw, ch;
            gui_content_rect(gui_drop_win, &cx, &cy, &cw, &ch);
            gui_drop_win->drop(gui_drop_win, gui_pointer_x - cx, gui_pointer_y - cy, node, true);
        } else if (gui_drop_kind == DROP_TRASH) {
            char name[FS_NAME_MAX], msg[128];
            strlcpy(name, fs_node(node)->name, sizeof(name));
            int err = trash_put(node);
            if (err < 0) {
                ksnprintf(msg, sizeof(msg), "Couldn't move %s to the Recycle Bin: %s.", name, fs_error(err));
                gui_message(ICON_FAIL, "Recycle Bin", msg);
            }
        } else if (gui_drop_kind == DROP_FOLDER) {
            gui_move_file(node, gui_drop_folder);
        } else if (gui_drop_kind == DROP_DESKTOP) {
            int desk = gui_desktop_folder();
            if (desk >= 0)
                gui_move_file(node, desk);
        }
    }
    if (gui_drop_win && gui_drop_win->drop)
        gui_drop_win->drop(gui_drop_win, -1, -1, node, false);
    gui_drop_win = 0;
    gui_drop_kind = DROP_NONE;
    gui_drop_ok = false;
    gui_selected_icon = -1;
    return true;
}
