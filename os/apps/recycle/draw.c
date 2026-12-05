#include "recycle.h"

/*
 * drawing the toolbar and the list of binned files.
 */

/* ---- drawing ---- */

int bin_list_h(int ch)
{
    return ch - LIST_Y - STATUS_H - 2;
}

int bin_list_rows(int ch)
{
    int rows = (bin_list_h(ch) - 4) / ROW_H;
    return rows < 1 ? 1 : rows;
}

void bin_check_state(void)
{
    if (bin_selected >= 0 && !fs_alive(bin_selected, bin_selected_id))
        bin_selected = -1;
}

/*
 * draws the bin: the toolbar, the column headings, a row for each thing in
 * the bin (its icon, its name, and the folder it was deleted from), the
 * scrollbar and the status line.
 */
void bin_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    bin_check_state();

    for (int i = 0; i < BTN_COUNT; i++)
        ui_button(cx + bin_buttons[i].x, cy + TOOLBAR_Y, bin_buttons[i].w, BUTTON_H, bin_buttons[i].label, false);

    int lw = cw - SCROLLBAR_W, lh = bin_list_h(ch);
    int name_w = lw / 2;

    /* the column headings */
    gfx_bevel(cx, cy + HEAD_Y, name_w, HEAD_H, true);
    gfx_bevel(cx + name_w, cy + HEAD_Y, cw - name_w, HEAD_H, true);
    ui_text(cx + 26, cy + HEAD_Y + 1, "Name", C_BLACK);
    ui_text(cx + name_w + 6, cy + HEAD_Y + 1, "Deleted from", C_BLACK);

    gfx_fill(cx, cy + LIST_Y, lw, lh, bin_drop_over ? 0xE6F5EA : C_WHITE);
    gfx_bevel(cx, cy + LIST_Y, lw, lh, false);

    int items[FS_MAX_NODES];
    int count = trash_list(items, FS_MAX_NODES);
    int rows = bin_list_rows(ch);
    bin_sb.total = count;
    bin_sb.visible = rows;
    ui_scroll_by(&bin_sb, 0);

    gfx_clip(cx + 2, cy + LIST_Y + 2, lw - 4, lh - 4);
    if (!count)
        ui_text(cx + 26, cy + LIST_Y + 6, "The Recycle Bin is empty.", 0x707070);
    for (int i = 0; i < rows && bin_sb.offset + i < count; i++) {
        int node = items[bin_sb.offset + i];
        struct fs_node *n = fs_node(node);
        int ry = cy + LIST_Y + 2 + i * ROW_H;
        bool sel = node == bin_selected;
        uint32_t text = sel ? C_WHITE : C_BLACK;

        if (sel)
            gfx_fill(cx + 22, ry, lw - 26, ROW_H, C_SELECT);
        if (n->is_dir)
            ui_folder_icon(cx + 4, ry + 2);
        else if (is_image_name(n->name))
            ui_image_icon(cx + 4, ry + 2);
        else
            ui_file_icon(cx + 4, ry + 2);
        ui_text_fit(cx + 26, ry + 1, n->name, name_w - 30, text, false);
        const char *from = trash_origin(node);
        ui_text_fit(cx + name_w + 6, ry + 1, from[0] ? from : "(unknown)", lw - name_w - 12, text, false);
    }
    gfx_clip(cx, cy, cw, ch);
    ui_scrollbar(cx + lw, cy + LIST_Y, lh, &bin_sb);

    char info[64];
    if (bin_status[0])
        strlcpy(info, bin_status, sizeof(info));
    else
        ksnprintf(info, sizeof(info), "%d item%s", count, count == 1 ? "" : "s");
    int sy = cy + ch - STATUS_H;
    gfx_bevel(cx, sy, cw, STATUS_H, false);
    ui_text_fit(cx + 6, sy + 2, info, cw - 12, C_BLACK, false);
}
