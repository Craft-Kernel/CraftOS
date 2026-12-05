#include "recycle.h"

/*
 * the recycle bin window, and restoring, deleting and emptying.
 */

int bin_selected = -1;
uint32_t bin_selected_id;
char bin_status[64];
struct scrollbar bin_sb = { .grab = -1 };
bool bin_drop_over;

struct window recycle_window = {
    .title = "Recycle Bin", .proc = "recycle", .icon = "trash", .x = 200, .y = 80, .w = 420, .h = 280,
    .min_w = 320, .min_h = 180, .resizable = true,
    .draw = bin_draw, .key = bin_key, .click = bin_click, .drag = bin_drag, .scroll = bin_scroll, .drop = bin_drop,
};

const struct buttons_entry bin_buttons[BTN_COUNT] = {
    [BTN_RESTORE] = { "Restore", 2, 72 },
    [BTN_DELETE] = { "Delete", 78, 64 },
    [BTN_EMPTY] = { "Empty Bin", 146, 84 },
};

/* ---- actions ---- */

/*
 * AI Contribution (Bug Fix): the node and id the question is about, kept
 * together. the answer used to be checked against bin_selected_id, which
 * moves on if you click another row while the question's up, and then "yes"
 * quietly did nothing.
 */
static int delete_node = -1;
static uint32_t delete_id;

static void delete_yes(void *ctx)
{
    int node = (int)(intptr_t)ctx;
    if (node != delete_node || !fs_alive(node, delete_id))
        return;
    char name[FS_NAME_MAX];
    strlcpy(name, fs_node(node)->name, sizeof(name));
    int err = trash_delete(node);
    if (err < 0)
        ksnprintf(bin_status, sizeof(bin_status), "Can't delete %s: %s", name, fs_error(err));
    else
        ksnprintf(bin_status, sizeof(bin_status), "Deleted %s for good", name);
    bin_selected = -1;
}

static void empty_yes(void *ctx)
{
    (void)ctx;
    int n = trash_empty();
    ksnprintf(bin_status, sizeof(bin_status), "Emptied the Recycle Bin (%d item%s)", n, n == 1 ? "" : "s");
    bin_selected = -1;
}

void bin_restore(int node)
{
    char name[FS_NAME_MAX];
    strlcpy(name, fs_node(node)->name, sizeof(name));
    int err = trash_restore(node);
    if (err == FS_ERR_EXISTS) {
        ksnprintf(bin_status, sizeof(bin_status), "Can't restore %s: something there has its name", name);
        gui_message(ICON_FAIL, "Recycle Bin", bin_status);
    } else if (err < 0) {
        ksnprintf(bin_status, sizeof(bin_status), "Can't restore %s: %s", name, fs_error(err));
        gui_message(ICON_FAIL, "Recycle Bin", bin_status);
    } else {
        ksnprintf(bin_status, sizeof(bin_status), "Restored %s", name);
        bin_selected = -1;
    }
}

/*
 * what each toolbar button does. restore puts the selection back, and delete
 * and empty bin both ask before getting rid of anything, since there's no
 * getting it back after that.
 */
void bin_press_button(int b)
{
    int items[FS_MAX_NODES];
    int count = trash_list(items, FS_MAX_NODES);
    switch (b) {
    case BTN_RESTORE:
        if (bin_selected < 0)
            strlcpy(bin_status, "Select something to restore.", sizeof(bin_status));
        else
            bin_restore(bin_selected);
        break;
    case BTN_DELETE:
        if (bin_selected < 0) {
            strlcpy(bin_status, "Select something to delete.", sizeof(bin_status));
        } else {
            static char msg[96];
            ksnprintf(msg, sizeof(msg), "Delete \"%s\" for good? This can't be undone.", fs_node(bin_selected)->name);
            delete_node = bin_selected;
            delete_id = fs_node(bin_selected)->id;
            gui_confirm(ICON_WARNING, "Recycle Bin", msg, delete_yes, (void *)(intptr_t)bin_selected);
        }
        break;
    case BTN_EMPTY:
        if (!count)
            strlcpy(bin_status, "The Recycle Bin is already empty.", sizeof(bin_status));
        else
            gui_confirm(ICON_WARNING, "Recycle Bin", "Delete everything in the Recycle Bin for good? This can't be undone.",
                        empty_yes, 0);
        break;
    }
}
