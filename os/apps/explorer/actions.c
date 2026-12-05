#include "explorer.h"

/*
 * the toolbar buttons: up, new folder, new file and delete, and opening
 * things.
 */

/* ---- actions ---- */

/* errors go in the status line, and in a dialog too so you can't miss them. */
void files_report(const char *what, int err)
{
    ksnprintf(files_status, sizeof(files_status), "%s: %s", what, fs_error(err));
    gui_message(ICON_FAIL, "Craft Explorer", files_status);
}

/*
 * picks the first name nobody's using yet: the plain name first, then "name
 * 2", "name 3" and so on.
 */
static void create_new(bool is_dir)
{
    const char *base = is_dir ? "New Folder" : "new";
    const char *ext = is_dir ? "" : ".txt";
    char name[FS_NAME_MAX];

    for (int i = 1; i < 100; i++) {
        if (i == 1)
            ksnprintf(name, sizeof(name), "%s%s", base, ext);
        else
            ksnprintf(name, sizeof(name), is_dir ? "%s %d%s" : "%s%d%s", base, i, ext);

        int n = fs_create(files_dir, name, is_dir);
        if (n >= 0) {
            files_select_node(n);
            ksnprintf(files_status, sizeof(files_status), "Created %s", name);
            return;
        }
        if (n != FS_ERR_EXISTS) {
            files_report("Can't create", n);
            return;
        }
    }
}

void files_open_node(int n)
{
    if (fs_node(n)->is_dir)
        files_set_dir(n);
    else if (is_image_name(fs_node(n)->name))
        imgview_open(n);
    else if (is_media_name(fs_node(n)->name))
        media_open(n);
    else
        notepad_open_file(n);
}

/*
 * what each toolbar button does: up goes to the parent folder, the new
 * buttons make a folder or a file, and delete sends the selection to the
 * recycle bin.
 */
void files_press_button(int b)
{
    switch (b) {
    case BTN_UP:
        if (files_dir != FS_ROOT)
            files_set_dir(fs_node(files_dir)->parent);
        break;
    case BTN_NEW_FOLDER:
        create_new(true);
        break;
    case BTN_NEW_FILE:
        create_new(false);
        break;
    case BTN_DELETE:
        if (files_selected < 0) {
            strlcpy(files_status, "Select something to delete.", sizeof(files_status));
        } else {
            char name[FS_NAME_MAX];
            strlcpy(name, fs_node(files_selected)->name, sizeof(name));
            int err = trash_put(files_selected);
            if (err < 0) {
                files_report("Can't delete", err);
            } else {
                ksnprintf(files_status, sizeof(files_status), "Moved %s to the Recycle Bin", name);
                files_selected = -1;
            }
        }
        break;
    }
}
