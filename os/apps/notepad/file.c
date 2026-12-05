#include "notepad.h"

/*
 * opening, saving and saving as, and asking about unsaved changes when
 * closing.
 */

/* ---- saving ---- */

static void write_to(int node)
{
    int err = fs_write(node, note_text, note_text_len, false);
    if (err < 0) {
        char msg[96];
        ksnprintf(msg, sizeof(msg), "Couldn't save %s: %s.", fs_node(node)->name, fs_error(err));
        gui_message(ICON_FAIL, "Notepad", msg);
        return;
    }
    note_file = node;
    note_file_id = fs_node(node)->id;
    note_dirty = false;
    note_update_title();
}

static void replace_yes(void *ctx)
{
    int node = (int)(intptr_t)ctx;
    if (note_still_asked(node))    /* AI Contribution (Bug Fix) */
        write_to(node);
}

static int home_folder(void)
{
    int home = fs_resolve(FS_ROOT, FS_HOME);
    return home >= 0 ? home : FS_ROOT;
}

static void save_as_named(const char *name, void *ctx)
{
    (void)ctx;
    char msg[128];
    int n = fs_resolve(home_folder(), name);

    if (n >= 0 && fs_node(n)->is_dir) {
        ksnprintf(msg, sizeof(msg), "%s is a folder. Pick a file name instead.", name);
        gui_message(ICON_FAIL, "Notepad", msg);
    } else if (n >= 0) {
        ksnprintf(msg, sizeof(msg), "%s already exists. Do you want to replace it?", fs_node(n)->name);
        note_ask_about(n);    /* AI Contribution (Bug Fix) */
        gui_confirm(ICON_QUESTION, "Save As", msg, replace_yes, (void *)(intptr_t)n);
    } else if ((n = fs_create(home_folder(), name, false)) < 0) {
        ksnprintf(msg, sizeof(msg), "Couldn't create %s: %s.", name, fs_error(n));
        gui_message(ICON_FAIL, "Notepad", msg);
    } else {
        write_to(n);
    }
}

void note_save_as(void)
{
    gui_prompt("Save As", "Save the document as:", note_has_file() ? fs_node(note_file)->name : "untitled.txt",
               save_as_named, 0);
}

void note_save(void)
{
    if (note_has_file() && fs_editable(note_file))
        write_to(note_file);
    else
        note_save_as();
}

/* ---- closing ---- */

static void close_anyway(void *ctx)
{
    (void)ctx;
    note_dirty = false;
    gui_close(&notepad_window);
}

bool note_can_close(struct window *win)
{
    (void)win;
    if (!note_dirty)
        return true;
    gui_confirm(ICON_WARNING, "Notepad",
                "You have unsaved changes. If you close this window, your changes will be lost.",
                close_anyway, 0);
    return false;
}
