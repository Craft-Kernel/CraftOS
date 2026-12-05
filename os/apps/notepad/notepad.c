#include "notepad.h"

/*
 * the notepad window and the text being edited.
 */

char note_text[NOTE_MAX + 1];
int note_text_len;
bool note_dirty;

int note_file = -1;
uint32_t note_file_id;

/*
 * the view follows the caret (which is always at the end of the text) while
 * you type. scrolling up lets go of it, and scrolling back to the bottom
 * grabs it again.
 */
struct scrollbar note_sb = { .grab = -1 };
bool note_follow = true;

struct window notepad_window = {
    .title = "Notepad", .proc = "notepad", .icon = "notes", .x = 120, .y = 90, .w = 420, .h = 280,
    .min_w = 260, .min_h = 140, .resizable = true,
    .draw = note_draw, .key = note_key, .click = note_click, .drag = note_drag, .scroll = note_scroll,
    .can_close = note_can_close,
};

const struct buttons_entry note_buttons[BTN_COUNT] = {
    [BTN_NEW] = { "New", 2, 52 },
    [BTN_SAVE] = { "Save", 58, 52 },
    [BTN_SAVE_AS] = { "Save As...", 114, 86 },
};

/* ---- the document ---- */

bool note_has_file(void)
{
    if (note_file >= 0 && !fs_alive(note_file, note_file_id)) {
        note_file = -1;
        note_dirty = true;
    }
    return note_file >= 0;
}

void note_update_title(void)
{
    const char *name = note_has_file() ? fs_node(note_file)->name : "untitled";
    ksnprintf(notepad_window.title, sizeof(notepad_window.title), "Notepad - %s%s", name, note_dirty ? "*" : "");
}

/*
 * AI Contribution (Bug Fix): notepad holds 16 kib, and a bigger file used to
 * open with just the first 16 kib in it. saving then wrote that back over the
 * whole file, and the rest was gone. now a file that's too big is refused,
 * with a message saying so.
 */
bool note_too_big(int node)
{
    if (node < 0 || fs_size(node) <= NOTE_MAX)
        return false;
    char msg[128];
    ksnprintf(msg, sizeof(msg), "%s is too big for Notepad (%d bytes; it holds %d).",
              fs_node(node)->name, fs_size(node), NOTE_MAX);
    gui_message(ICON_FAIL, "Notepad", msg);
    return true;
}

/*
 * AI Contribution (Bug Fix): a question is about one particular file, so the
 * file's node and id get written down when it's asked. if that slot got
 * reused by something else before the answer came, the answer is dropped
 * instead of opening or overwriting a different file.
 */
static int asked_node = -1;
static uint32_t asked_id;

void note_ask_about(int node)
{
    asked_node = node;
    asked_id = node >= 0 ? fs_node(node)->id : 0;
}

bool note_still_asked(int node)
{
    return node == asked_node && (node < 0 || fs_alive(node, asked_id));
}

static void load(int node)
{
    if (note_too_big(node))
        return;
    if (node >= 0) {
        int len = fs_read(node, note_text, sizeof(note_text));
        note_text_len = len < 0 ? 0 : len;
        note_file = node;
        note_file_id = fs_node(node)->id;
    } else {
        note_text_len = 0;
        note_file = -1;
    }
    note_dirty = false;
    note_follow = true;
    note_sb.offset = 0;
    note_update_title();
}

/*
 * opening a file or starting fresh with unsaved changes asks first. the node
 * waiting to be opened (-1 for a new document) gets passed along as the
 * dialog's context, so we know what to open if you say yes.
 */
static void discard_and_load(void *ctx)
{
    int node = (int)(intptr_t)ctx;
    if (note_still_asked(node))    /* AI Contribution (Bug Fix) */
        load(node);
}

void note_load_asking(int node)
{
    if (!note_dirty) {
        load(node);
        return;
    }
    if (note_too_big(node))    /* AI Contribution (Bug Fix): before asking, not after */
        return;
    note_ask_about(node);
    gui_confirm(ICON_WARNING, "Notepad",
                "You have unsaved changes. If you open another document, your changes will be lost.",
                discard_and_load, (void *)(intptr_t)node);
}

void notepad_open_file(int node)
{
    if (note_too_big(node))    /* AI Contribution (Bug Fix): don't even open the window */
        return;
    gui_open(&notepad_window);
    note_load_asking(node);
}
