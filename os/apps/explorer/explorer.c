#include "explorer.h"

/*
 * craft explorer's window and the folder it's showing.
 */

int files_dir = -1;
static uint32_t dir_id;
int files_selected = -1;
static uint32_t selected_id;
char files_status[64];
struct scrollbar files_sb = { .grab = -1 };
int files_drop_row = -1;

struct window files_window = {
    .title = "Craft Explorer", .proc = "files", .icon = "files", .x = 170, .y = 70, .w = 420, .h = 320,
    .min_w = 320, .min_h = 180, .resizable = true,
    .draw = files_draw, .key = files_key, .click = files_click, .drag = files_drag, .scroll = files_scroll, .drop = files_drop,
};

const struct buttons_entry files_buttons[BTN_COUNT] = {
    [BTN_UP] = { "Up", 2, 44 },
    [BTN_NEW_FOLDER] = { "New Folder", 50, 96 },
    [BTN_NEW_FILE] = { "New File", 150, 80 },
    [BTN_DELETE] = { "Delete", 234, 64 },
};

/* ---- the folder ---- */

void files_set_dir(int n)
{
    files_dir = n;
    dir_id = fs_node(n)->id;
    files_selected = -1;
    files_status[0] = '\0';
    files_sb.offset = 0;
}

void files_select_node(int n)
{
    files_selected = n;
    selected_id = n >= 0 ? fs_node(n)->id : 0;
}

/*
 * the folder, or whatever's selected, might have been deleted from the
 * terminal since we last looked, so check before using them.
 */
void files_check_state(void)
{
    if (!fs_alive(files_dir, dir_id)) {
        int home = fs_resolve(FS_ROOT, FS_HOME);
        files_set_dir(home >= 0 ? home : FS_ROOT);
    }
    if (files_selected >= 0 && !fs_alive(files_selected, selected_id))
        files_selected = -1;
}

void files_open_at(int n)
{
    files_set_dir(n);
    gui_open(&files_window);
}
