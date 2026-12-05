#include "taskman.h"

/*
 * drawing the task list and the buttons.
 */

/* ---- drawing ---- */

int tm_list_h(int ch)
{
    return ch - HEADER_H - BOTTOM_H - 4;
}

static int list_rows(int ch)
{
    int rows = (tm_list_h(ch) - 4) / ROW_H;
    return rows < 1 ? 1 : rows;
}

/*
 * draws the task manager: the column headings, then a row for each task (the
 * selected one highlighted), the scrollbar, the buttons along the bottom, and
 * the status line. the cpu column is worked out from how much time each task
 * got since the last look.
 */
void tm_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    struct task *list[MAX_TASKS];
    int count = task_snapshot(list, MAX_TASKS);

    int lw = cw - SCROLLBAR_W;
    int ly = cy + HEADER_H, lh = tm_list_h(ch);

    /* the column headings, drawn as a row of raised buttons */
    for (int i = 0; i < COLUMN_COUNT; i++) {
        int x = cx + tm_columns[i].x;
        int w = (i + 1 < COLUMN_COUNT ? tm_columns[i + 1].x : lw) - tm_columns[i].x;
        gfx_fill(x, cy, w, HEADER_H, C_FACE);
        gfx_bevel(x, cy, w, HEADER_H, true);
        ui_text_bold(x + 5, cy + 1, tm_columns[i].label, C_BLACK);
    }

    gfx_fill(cx, ly, lw, lh, C_WHITE);
    gfx_bevel(cx, ly, lw, lh, false);

    int rows = list_rows(ch);
    tm_sb.total = count;
    tm_sb.visible = rows;
    ui_scroll_by(&tm_sb, 0);

    gfx_clip(cx + 2, ly + 2, lw - 4, lh - 4);
    uint32_t hz = timer_hz();
    for (int i = 0; i < rows && tm_sb.offset + i < count; i++) {
        struct task *t = list[tm_sb.offset + i];
        int ry = ly + 2 + i * ROW_H;
        bool sel = t->pid == tm_selected_pid;
        uint32_t text = sel ? C_WHITE : C_BLACK;
        char buf[16];

        if (sel)
            gfx_fill(cx + 2, ry, lw - 4, ROW_H, C_SELECT);

        ksnprintf(buf, sizeof(buf), "%d", t->pid);
        ui_text(cx + tm_columns[0].x + 5, ry + 1, buf, text);
        ui_text(cx + tm_columns[1].x + 5, ry + 1, t->name, text);
        ui_text(cx + tm_columns[2].x + 5, ry + 1, task_state_name(t), text);

        if (t->kind == TASK_THREAD) {
            ksnprintf(buf, sizeof(buf), "%3u%%", t->cpu_percent);
            ui_text(cx + tm_columns[3].x + 5, ry + 1, buf, text);
            uint32_t secs = t->ticks / hz;
            ksnprintf(buf, sizeof(buf), "%u:%02u", secs / 60, secs % 60);
            ui_text(cx + tm_columns[4].x + 5, ry + 1, buf, text);
        }
        ui_text_fit(cx + tm_columns[5].x + 5, ry + 1, t->info, lw - tm_columns[5].x - 9, text, false);
    }
    gfx_clip(cx, cy, cw, ch);

    ui_scrollbar(cx + lw, ly, lh, &tm_sb);

    int by = cy + ch - BOTTOM_H;
    for (int i = 0; i < BUTTON_COUNT; i++)
        ui_button(cx + tm_buttons[i].x, by, tm_buttons[i].w, BUTTON_H, tm_buttons[i].label, false);
    ui_text(cx + 238, by + 3, "Start:", C_BLACK);

    /* the idle task's share is whatever cpu nobody else wanted */
    uint32_t idle = 0;
    for (int i = 0; i < count; i++)
        if (list[i]->pid == 0)
            idle = list[i]->cpu_percent;
    char info[64];
    if (tm_status[0])
        strlcpy(info, tm_status, sizeof(info));
    else
        ksnprintf(info, sizeof(info), "%d tasks    CPU in use: %u%%", count, idle > 100 ? 0 : 100 - idle);
    int sy = cy + ch - STATUS_H;
    gfx_bevel(cx, sy, cw, STATUS_H, false);
    ui_text_fit(cx + 6, sy + 2, info, cw - 12, C_BLACK, false);
}
