#include "desktop.h"

/*
 * the desktop icons: the apps, and the files in ~/Desktop.
 */

const struct icons_entry gui_icons[] = {
    { "Craft Explorer", &files_window, "files" },
    { "Terminal", &terminal_window, "term" },
    { "Notepad", &notepad_window, "notes" },
    { "Paint", &paint_window, "paint" },
    { "Mines", &mines_window, "mines" },
    { "Solitaire", &solitaire_window, "solitaire" },
    { "Tetris", &tetris_window, "tetris" },
    { "Snake", &snake_window, "snake" },
    { "Calculator", &calc_window, "calc" },
    { "Recycle Bin", &recycle_window, "trash" },
    { "Tasks", &taskman_window, "tasks" },
    { "System", &gui_system_window, "settings" },
    { "Welcome", &gui_welcome_window, "craft" },
};

int gui_selected_icon = -1;
int gui_drag_node = -1;
uint32_t gui_drag_id;
int gui_drop_kind, gui_drop_folder;
bool gui_drop_ok;
struct window *gui_drop_win;
char gui_drop_hint[48];      /* what a window says letting go would do */
int gui_pointer_x, gui_pointer_y;

void gui_drag_hint(const char *text)
{
    strlcpy(gui_drop_hint, text, sizeof(gui_drop_hint));
}

/* five icons to a column, then a new column starts to the right. */
static void icon_pos(int i, int *x, int *y)
{
    *x = 8 + i / ICON_ROWS * ICON_W;
    *y = 8 + i % ICON_ROWS * ICON_H;
}

int gui_desktop_folder(void)
{
    int home = fs_resolve(FS_ROOT, FS_HOME);
    if (home < 0)
        return -1;
    int dir = fs_resolve(home, "Desktop");
    if (dir < 0)
        dir = fs_create(home, "Desktop", true);
    return dir >= 0 && fs_node(dir)->is_dir ? dir : -1;
}

/* what's in the desktop folder, folders first, as many as fit on the screen. */
static int desktop_files(int *out)
{
    int dir = gui_desktop_folder();
    return dir < 0 ? 0 : fs_list(dir, out, DESK_FILES_MAX);
}

/* the file behind desktop icon i, or -1 if it's an app (or nothing). */
int gui_desktop_node(int i)
{
    int files[DESK_FILES_MAX];
    int n = desktop_files(files);
    return i >= ICON_COUNT && i - ICON_COUNT < n ? files[i - ICON_COUNT] : -1;
}

/* which desktop icon is under (px, py), apps and files alike, or -1. */
int gui_icon_at(int px, int py)
{
    int files[DESK_FILES_MAX];
    int total = ICON_COUNT + desktop_files(files);
    for (int i = 0; i < total; i++) {
        int x, y;
        icon_pos(i, &x, &y);
        if (gui_inside(px, py, x + 4, y, ICON_W - 8, ICON_H - 6))
            return i;
    }
    return -1;
}

/* folders get the original folder icon, pictures look like photos, and the rest like notepad. */
static const char *file_icon(int node)
{
    struct fs_node *n = fs_node(node);
    return n->is_dir ? "folder" : is_image_name(n->name) ? "photos" : "notes";
}

/* opens a file the way the file manager does on a double click. */
void gui_open_file(int node)
{
    if (fs_node(node)->is_dir)
        files_open_at(node);
    else if (is_image_name(fs_node(node)->name))
        imgview_open(node);
    else if (is_media_name(fs_node(node)->name))
        media_open(node);
    else
        notepad_open_file(node);
}

/*
 * one desktop icon: a 48 pixel picture with its name in white underneath,
 * with a soft shadow behind the text so it reads on any wallpaper. a lit
 * icon (the selected one, or the one a dragged file is over) sits in a pale
 * glass box. a name too wide for the usual font, like craft explorer, is
 * written in the smaller 10 pixel one instead. if it still doesn't fit, it
 * breaks at a space onto two lines (the picture moves up a little to make
 * room), and anything still too long gets cut short to fit under the icon.
 */
static int label_width(struct font *f, const char *s)
{
    return f ? gfx_font_width(f, s) : ui_text_width(s, false);
}

static void icon_label_line(struct font *f, int x, int y, const char *s, int max_w)
{
    int lw = label_width(f, s);
    if (lw > max_w)
        lw = max_w;
    int tx = x + (ICON_W - lw) / 2;
    if (f) {
        gfx_font_text(f, tx + 1, y + 2, s, max_w, 0x0A2414);
        gfx_font_text(f, tx, y + 1, s, max_w, C_WHITE);
    } else {
        ui_text_fit(tx + 1, y + 1, s, max_w, 0x0A2414, false);
        ui_text_fit(tx, y, s, max_w, C_WHITE, false);
    }
}

static void draw_icon(int x, int y, const char *icon, const char *label, bool lit)
{
    int max_w = ICON_W - 6;

    /* the usual font if the name fits, otherwise the small one (null means the usual one) */
    struct font *f = 0;
    if (ui_text_width(label, false) > max_w && ui_font_small)
        f = ui_font_small;

    /* the last space that leaves a first line short enough, if the name still needs breaking */
    char first[64];
    int split = -1;
    if (label_width(f, label) > max_w) {
        for (int i = 0; label[i] && i < (int)sizeof(first) - 1; i++) {
            if (label[i] != ' ')
                continue;
            memcpy(first, label, i);
            first[i] = 0;
            if (label_width(f, first) <= max_w)
                split = i;
        }
    }

    if (lit) {
        gfx_fill_alpha(x + 4, y, ICON_W - 8, split >= 0 ? ICON_H - 2 : ICON_H - 6, 0x40FFFFFF);
        gfx_fill_alpha(x + 4, y, ICON_W - 8, 1, 0x60FFFFFF);
    }
    if (split < 0) {
        ui_app_icon(icon, x + (ICON_W - 48) / 2, y + 4, 48);
        icon_label_line(f, x, f ? y + 57 : y + 56, label, max_w);
        return;
    }
    ui_app_icon(icon, x + (ICON_W - 48) / 2, y + 2, 48);
    memcpy(first, label, split);
    first[split] = 0;
    icon_label_line(f, x, y + 51, first, max_w);
    icon_label_line(f, x, y + (f ? 63 : 65), label + split + 1, max_w);
}

void gui_draw_icons(void)
{
    bool dragging = gui_drag_node >= 0 && gui_drop_ok;
    for (int i = 0; i < ICON_COUNT; i++) {
        int x, y;
        icon_pos(i, &x, &y);
        bool over_bin = dragging && gui_drop_kind == DROP_TRASH && gui_icons[i].win == &recycle_window;
        draw_icon(x, y, gui_icons[i].icon, gui_icons[i].label, i == gui_selected_icon || over_bin);
    }

    int files[DESK_FILES_MAX];
    int n = desktop_files(files);
    for (int k = 0; k < n; k++) {
        int x, y;
        icon_pos(ICON_COUNT + k, &x, &y);
        bool over = dragging && gui_drop_kind == DROP_FOLDER && files[k] == gui_drop_folder;
        draw_icon(x, y, file_icon(files[k]), fs_node(files[k])->name, ICON_COUNT + k == gui_selected_icon || over);
    }
}

/*
 * the file being dragged, drawn just below and to the right of the pointer:
 * its icon and name in a glass chip, green when letting go would do
 * something, with a line under the name saying what.
 */
void gui_draw_drag(void)
{
    if (gui_drag_node < 0)
        return;
    const char *name = fs_node(gui_drag_node)->name;
    char hint[48] = "";
    if (gui_drop_ok && gui_drop_kind == DROP_TRASH)
        strlcpy(hint, "Move to the Recycle Bin", sizeof(hint));
    else if (gui_drop_ok && gui_drop_kind == DROP_FOLDER)
        ksnprintf(hint, sizeof(hint), "Move to %s", fs_node(gui_drop_folder)->name);
    else if (gui_drop_ok && gui_drop_kind == DROP_DESKTOP)
        strlcpy(hint, "Move to the desktop", sizeof(hint));
    else if (gui_drop_ok)
        strlcpy(hint, gui_drop_hint[0] ? gui_drop_hint : "Move here", sizeof(hint));

    int x = gui_pointer_x + 12, y = gui_pointer_y + 14;
    int tw = ui_text_width(name, false), hw = ui_text_width(hint, false);
    int w = 32 + 14 + (tw > hw ? tw : hw) + 10, h = 40;
    if (x + w > GFX_WIDTH)
        x = GFX_WIDTH - w;
    if (y + h > GFX_HEIGHT)
        y = GFX_HEIGHT - h;
    gfx_fill_alpha(x, y, w, h, gui_drop_ok ? 0xC02E8B4F : 0xB0303A34);
    gfx_fill_alpha(x, y, w, 1, 0x60FFFFFF);
    ui_app_icon(file_icon(gui_drag_node), x + 4, y + 4, 32);
    ui_text(x + 44, y + (hint[0] ? 3 : 12), name, C_WHITE);
    if (hint[0])
        ui_text(x + 44, y + 20, hint, 0xD4F0DC);
}
