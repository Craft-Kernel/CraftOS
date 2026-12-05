#include "terminal.h"

/*
 * the terminal window: drawing the text and the prompt, and the keyboard,
 * mouse and scrolling.
 */

static char input[SHELL_LINE_MAX + 1];
static int input_len;
static struct shell_recall recall;

/*
 * the view sticks to the bottom while new output comes in. scrolling up lets
 * go of it, and scrolling back down to the end grabs it again.
 */
static struct scrollbar sb = { .grab = -1 };
static bool follow = true;

/* ---- the window ---- */

/*
 * how many rows on screen one scrollback line takes up at this width. the
 * last line has room for the caret too.
 */
static int rows_for(int i, int cols)
{
    if (i == term_line_count - 1)
        return term_cur_len / cols + 1;
    int len = strlen(term_lines[i]);
    return len ? (len + cols - 1) / cols : 1;
}

/*
 * draws the terminal. first it works out how many screen rows all the wrapped
 * lines add up to, so the scrollbar knows how big things are (and jumps to
 * the bottom if we're following the output). then it draws just the rows that
 * fit in the window, wrapping each line as it goes, with a caret at the end
 * of the last one.
 */
void term_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    shell_check_job(&term_sh);    /* AI Contribution (Bug Fix): notice a killed job */
    (void)win;
    int tw = cw - SCROLLBAR_W;
    gfx_fill(cx, cy, tw, ch, C_BLACK);
    gfx_bevel(cx, cy, tw, ch, false);

    int cols = (tw - 8) / FONT_W, rows = (ch - 8) / FONT_H;
    if (cols < 1)
        cols = 1;
    if (rows < 1)
        rows = 1;

    int total = 0;
    for (int i = 0; i < term_line_count; i++)
        total += rows_for(i, cols);
    sb.total = total;
    sb.visible = rows;
    if (follow)
        sb.offset = ui_scroll_max(&sb);
    ui_scroll_by(&sb, 0);

    int row = 0;
    for (int i = 0; i < term_line_count && row < sb.offset + rows; i++) {
        int n = rows_for(i, cols);
        int len = i == term_line_count - 1 ? term_cur_len : (int)strlen(term_lines[i]);
        for (int r = 0; r < n; r++, row++) {
            int screen_row = row - sb.offset;
            int start = r * cols;
            if (screen_row >= 0 && screen_row < rows && start < len)
                gfx_textn(cx + 4, cy + 4 + screen_row * FONT_H, term_lines[i] + start, cols, C_TERM_TEXT);
        }
    }

    int caret_row = total - 1 - sb.offset;
    if (caret_row >= 0 && caret_row < rows)
        gfx_fill(cx + 4 + term_cur_len % cols * FONT_W, cy + 4 + caret_row * FONT_H + 13, FONT_W, 2, C_TERM_TEXT);

    ui_scrollbar(cx + tw, cy, ch, &sb);
}

static void update_follow(void)
{
    follow = sb.offset == ui_scroll_max(&sb);
}

/*
 * typing in the terminal. up and down bring back earlier commands from the
 * history, page up and page down scroll, enter runs the line you typed
 * through the shell, backspace rubs out a letter, and anything printable
 * gets added to the line. while a background job (like ping) is still going,
 * typing is ignored, but scrolling still works.
 */
bool term_key(struct window *win, char c)
{
    (void)win;
    shell_check_job(&term_sh);    /* AI Contribution (Bug Fix): notice a killed job */
    if ((c == KEY_UP || c == KEY_DOWN) && !term_sh.busy) {
        int old = input_len;
        if (!shell_history_step(&recall, c == KEY_UP ? -1 : 1, input, &input_len))
            return false;
        while (old--)
            term_erase_char();
        for (int i = 0; i < input_len; i++)
            term_put_char(input[i]);
        follow = true;
        return true;
    }
    if (ui_scroll_key(&sb, c)) {
        update_follow();
        return true;
    }
    if (term_sh.busy)
        return false;

    if (c == '\n') {
        term_put_char('\n');
        input[input_len] = '\0';
        shell_run(&term_sh, input);
        input_len = 0;
        recall.back = 0;
        /* after exit, start the next session on a clean screen */
        if (!terminal_window.open)
            term_clear_text();
        /* a background job prints the prompt itself when it's finished */
        if (!term_sh.busy)
            shell_prompt(&term_sh);
    } else if (c == '\b') {
        if (!input_len)
            return false;
        input_len--;
        term_erase_char();
    } else if (c >= ' ' && c <= '~' && input_len < SHELL_LINE_MAX) {
        input[input_len++] = c;
        term_put_char(c);
    } else {
        return false;
    }
    follow = true;
    return true;
}

bool term_click(struct window *win, int x, int y, bool double_click)
{
    (void)double_click;
    if (x < win->cw - SCROLLBAR_W)
        return false;
    ui_scrollbar_click(&sb, y, win->ch);
    update_follow();
    return true;
}

bool term_drag(struct window *win, int x, int y)
{
    (void)x;
    if (!ui_scrollbar_drag(&sb, y, win->ch))
        return false;
    update_follow();
    return true;
}

bool term_scroll(struct window *win, int rows)
{
    (void)win;
    ui_scroll_by(&sb, rows);
    update_follow();
    return true;
}
