#include "terminal.h"

/*
 * the terminal's text: what the shell writes to it, line by line.
 */

char term_lines[TERM_LINES][LINE_CHARS + 1];
int term_line_count = 1;
int term_cur_len;

struct window terminal_window = {
    .title = "Terminal", .proc = "terminal", .icon = "term", .x = 60, .y = 36, .w = 520, .h = 320,
    .min_w = 240, .min_h = 140, .resizable = true,
    .draw = term_draw, .key = term_key, .click = term_click, .drag = term_drag, .scroll = term_scroll,
};

/* ---- output ---- */

/* when the scrollback is full, the oldest line drops off the top. */
static void new_line(void)
{
    if (term_line_count == TERM_LINES) {
        memmove(term_lines[0], term_lines[1], sizeof(term_lines) - sizeof(term_lines[0]));
        memset(term_lines[TERM_LINES - 1], 0, sizeof(term_lines[0]));
    } else {
        term_line_count++;
    }
    term_cur_len = 0;
}

void term_put_char(char c)
{
    if (c == '\n') {
        new_line();
        return;
    }
    if (term_cur_len == LINE_CHARS)
        new_line();
    term_lines[term_line_count - 1][term_cur_len++] = c;
    term_lines[term_line_count - 1][term_cur_len] = '\0';
}

static void write_text(const char *s, int len)
{
    for (int i = 0; i < len; i++)
        term_put_char(s[i]);
}

void term_clear_text(void)
{
    memset(term_lines, 0, sizeof(term_lines));
    term_line_count = 1;
    term_cur_len = 0;
}

void term_erase_char(void)
{
    if (term_cur_len == 0 && term_line_count > 1) {
        term_line_count--;
        term_cur_len = strlen(term_lines[term_line_count - 1]);
    }
    if (term_cur_len > 0)
        term_lines[term_line_count - 1][--term_cur_len] = '\0';
}

struct shell term_sh = { .write = write_text, .clear = term_clear_text, .in_desktop = true };

void terminal_init(void)
{
    shell_start(&term_sh);
    shell_prompt(&term_sh);
}
