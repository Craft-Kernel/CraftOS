#pragma once

#include <abi.h>
#include <apps.h>
#include <gfx.h>
#include <shell.h>
#include <string.h>

/*
 * the terminal: a black window running the craftos shell (shell.c), the very
 * same one that runs on the text screen. this file is only the window part.
 *
 * the scrollback is a list of lines, kept just as they were printed. they
 * only get wrapped to the window's width when they're drawn, so resizing the
 * window rewraps everything for free. output and typing both go on the end of
 * the last line, and the line you're typing is kept in input[] as well, so it
 * can be run when you press enter.
 */

#define LINE_CHARS 200
#define TERM_LINES 300

#define C_TERM_TEXT 0xC0C0C0

/* terminal.c */
extern char term_lines[TERM_LINES][LINE_CHARS + 1];
extern int term_line_count;
extern int term_cur_len;
extern struct window terminal_window;
void term_put_char(char c);
void term_clear_text(void);
void term_erase_char(void);
extern struct shell term_sh;

/* window.c */
void term_draw(struct window *win, int cx, int cy, int cw, int ch);
bool term_key(struct window *win, char c);
bool term_click(struct window *win, int x, int y, bool double_click);
bool term_drag(struct window *win, int x, int y);
bool term_scroll(struct window *win, int rows);
