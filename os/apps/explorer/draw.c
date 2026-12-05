#include "explorer.h"

/*
 * drawing the toolbar, the path, the file list and the status bar.
 */

/* ---- drawing ---- */

/* how tall the list is, worked out from the content height. */
int files_list_h(int ch)
{
    return ch - LIST_Y - STATUS_H - 2;
}

int files_list_rows(int ch)
{
    int rows = (files_list_h(ch) - 4) / ROW_H;
    return rows < 1 ? 1 : rows;
}

/*
 * draws the file manager: the toolbar buttons, the path box, the list of
 * what's in the folder (each with an icon, and the selected one highlighted),
 * its scrollbar, and the status line at the bottom.
 */
void files_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    files_check_state();

    for (int i = 0; i < BTN_COUNT; i++)
        ui_button(cx + files_buttons[i].x, cy + TOOLBAR_Y, files_buttons[i].w, BUTTON_H, files_buttons[i].label, false);

    char path[128];
    fs_path(files_dir, path, sizeof(path));
    gfx_fill(cx, cy + PATH_Y, cw, PATH_H, C_WHITE);
    gfx_bevel(cx, cy + PATH_Y, cw, PATH_H, false);
    ui_text_fit(cx + 4, cy + PATH_Y + 2, path, cw - 8, C_BLACK, false);

    int lw = cw - SCROLLBAR_W, lh = files_list_h(ch);
    gfx_fill(cx, cy + LIST_Y, lw, lh, files_drop_row == -2 ? 0xE6F5EA : C_WHITE);
    gfx_bevel(cx, cy + LIST_Y, lw, lh, false);

    int children[FS_MAX_NODES];
    int count = fs_list(files_dir, children, FS_MAX_NODES);
    int rows = files_list_rows(ch);
    files_sb.total = count;
    files_sb.visible = rows;
    ui_scroll_by(&files_sb, 0);

    gfx_clip(cx + 2, cy + LIST_Y + 2, lw - 4, lh - 4);
    for (int i = 0; i < rows && files_sb.offset + i < count; i++) {
        int node = children[files_sb.offset + i];
        struct fs_node *n = fs_node(node);
        int ry = cy + LIST_Y + 2 + i * ROW_H;
        bool sel = node == files_selected;
        uint32_t text = sel ? C_WHITE : C_BLACK;

        if (sel)
            gfx_fill(cx + 22, ry, lw - 26, ROW_H, C_SELECT);
        if (node == files_drop_row) {
            gfx_rect(cx + 3, ry, lw - 7, ROW_H, C_SELECT);
            gfx_rect(cx + 4, ry + 1, lw - 9, ROW_H - 2, C_SELECT);
        }
        if (n->is_dir)
            ui_folder_icon(cx + 4, ry + 2);
        else if (is_image_name(n->name))
            ui_image_icon(cx + 4, ry + 2);
        else
            ui_file_icon(cx + 4, ry + 2);
        ui_text(cx + 26, ry + 1, n->name, text);

        if (!n->is_dir) {
            char size[16];
            ksnprintf(size, sizeof(size), "%u B", fs_size(node));
            ui_text(cx + lw - 8 - ui_text_width(size, false), ry + 1, size, text);
        }
    }
    gfx_clip(cx, cy, cw, ch);

    ui_scrollbar(cx + lw, cy + LIST_Y, lh, &files_sb);

    /*
     * the status line shows the last thing that happened, or else what's in
     * this folder
     */
    char info[64];
    if (files_status[0])
        strlcpy(info, files_status, sizeof(info));
    else
        ksnprintf(info, sizeof(info), "%d item%s%s", count, count == 1 ? "" : "s",
                  fs_node(files_dir)->readonly ? " (read-only folder)" : "");
    int sy = cy + ch - STATUS_H;
    gfx_bevel(cx, sy, cw, STATUS_H, false);
    ui_text_fit(cx + 6, sy + 2, info, cw - 12, C_BLACK, false);
}
