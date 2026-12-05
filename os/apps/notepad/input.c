#include "notepad.h"

/*
 * the mouse and keyboard.
 */

/* ---- input ---- */

static void update_follow(void)
{
    note_follow = note_sb.offset == ui_scroll_max(&note_sb);
}

/*
 * typing. the scrolling keys scroll, backspace rubs out the last letter, and
 * enter or anything printable goes on the end. any change marks the document
 * as unsaved and jumps the view back down to the caret.
 */
bool note_key(struct window *win, char c)
{
    (void)win;
    if (ui_scroll_key(&note_sb, c)) {
        update_follow();
        return true;
    }

    if (c == '\b') {
        if (note_text_len == 0)
            return false;
        note_text_len--;
    } else if ((c == '\n' || (c >= ' ' && c <= '~')) && note_text_len < NOTE_MAX) {
        note_text[note_text_len++] = c;
    } else {
        return false;
    }
    note_dirty = true;
    note_follow = true;
    note_update_title();
    return true;
}

/*
 * a click: one of the toolbar buttons (new, save or save as), or the
 * scrollbar. clicks on the text itself don't do anything, since the caret
 * always lives at the end.
 */
bool note_click(struct window *win, int x, int y, bool double_click)
{
    (void)double_click;
    note_sb.grab = -1;

    if (y >= 2 && y < 2 + BUTTON_H) {
        for (int i = 0; i < BTN_COUNT; i++) {
            if (x < note_buttons[i].x || x >= note_buttons[i].x + note_buttons[i].w)
                continue;
            if (i == BTN_NEW)
                note_load_asking(-1);
            else if (i == BTN_SAVE)
                note_save();
            else
                note_save_as();
        }
        return true;
    }

    if (y < TOOLBAR_H || x < win->cw - SCROLLBAR_W)
        return false;
    ui_scrollbar_click(&note_sb, y - TOOLBAR_H, win->ch - TOOLBAR_H);
    update_follow();
    return true;
}

bool note_drag(struct window *win, int x, int y)
{
    (void)x;
    if (!ui_scrollbar_drag(&note_sb, y - TOOLBAR_H, win->ch - TOOLBAR_H))
        return false;
    update_follow();
    return true;
}

bool note_scroll(struct window *win, int rows)
{
    (void)win;
    ui_scroll_by(&note_sb, rows);
    update_follow();
    return true;
}
