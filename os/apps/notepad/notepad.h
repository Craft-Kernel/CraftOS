#pragma once

#include <apps.h>
#include <fs.h>
#include <gfx.h>
#include <string.h>

/*
 * notepad edits a copy of a file in a buffer of its own, and only writes it
 * back when you save. a star after the name in the title bar means you've
 * made changes that haven't been saved yet.
 *
 * the toolbar has new, save and save as. save writes back to the file you
 * opened. for a brand new document, or a file that can't be written to
 * (system files and live files open read-only), it asks for a name instead.
 * names are taken to be in your home folder unless they start with / or ~.
 *
 * if you've got unsaved changes, closing the window, starting a new document
 * or opening a different file all ask you first.
 */

#define NOTE_MAX   16384
#define TOOLBAR_H  28
#define BUTTON_H   22

enum { BTN_NEW, BTN_SAVE, BTN_SAVE_AS, BTN_COUNT };

struct buttons_entry {
    const char *label;
    int x, w;
};

struct draw_ctx {
    int x, y, first, rows;
};

/* notepad.c */
extern char note_text[NOTE_MAX + 1];
extern int note_text_len;
extern bool note_dirty;
extern int note_file;
extern uint32_t note_file_id;
extern struct scrollbar note_sb;
extern bool note_follow;
extern struct window notepad_window;
extern const struct buttons_entry note_buttons[BTN_COUNT];
bool note_has_file(void);
void note_update_title(void);
void note_load_asking(int node);

/*
 * AI Contribution (Bug Fix): note_too_big refuses (with a message) a file
 * bigger than notepad holds. note_ask_about writes down which file a question
 * is about, and note_still_asked checks it's still that file when the answer
 * comes.
 */
bool note_too_big(int node);
void note_ask_about(int node);
bool note_still_asked(int node);

/* file.c */
void note_save_as(void);
void note_save(void);
bool note_can_close(struct window *win);

/* draw.c */
void note_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool note_key(struct window *win, char c);
bool note_click(struct window *win, int x, int y, bool double_click);
bool note_drag(struct window *win, int x, int y);
bool note_scroll(struct window *win, int rows);
