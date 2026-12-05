#include "desktop.h"

/*
 * the little drawing pieces every app shares: text, buttons, icons,
 * gradients and scrollbars.
 */

/* ---- shared drawing pieces ---- */

/*
 * the desktop's font, loaded along with the pictures the first time the
 * desktop starts. its lines are 15 pixels tall with the baseline at 11, so
 * text gets drawn one pixel lower than asked, which lines it up with where
 * the old 16 pixel vga font used to sit. if the font files are missing,
 * everything quietly falls back to the vga font.
 */
static struct font *ui_font, *ui_font_bold;

/* a 10 pixel version, for desktop icon names that are too long for the usual one */
struct font *ui_font_small;

int ui_text_fit(int x, int y, const char *s, int max_w, uint32_t color, bool bold)
{
    struct font *f = bold ? ui_font_bold : ui_font;
    if (f)
        return gfx_font_text(f, x, y + 1, s, max_w, color);

    int max_chars = max_w > 0 ? max_w / FONT_W : 1 << 30;
    gfx_textn(x, y, s, max_chars, color);
    if (bold)
        gfx_textn(x + 1, y, s, max_chars, color);
    int len = strlen(s);
    return (len < max_chars ? len : max_chars) * FONT_W;
}

int ui_text_width(const char *s, bool bold)
{
    struct font *f = bold ? ui_font_bold : ui_font;
    return f ? gfx_font_width(f, s) : (int)strlen(s) * FONT_W;
}

void ui_text(int x, int y, const char *s, uint32_t color)
{
    ui_text_fit(x, y, s, 0, color, false);
}

void ui_text_bold(int x, int y, const char *s, uint32_t color)
{
    ui_text_fit(x, y, s, 0, color, true);
}

/*
 * gradients and rounded shapes. pretty much the whole look of the desktop is
 * built out of these two things.
 *
 * a gradient is a short list of colours, each pinned to a spot from 0 (the
 * top of the shape) to 1000 (the bottom). the glossy title bars and buttons
 * use four of them, with the middle two almost on top of each other, which
 * gives that hard shiny line halfway down.
 */

uint32_t gui_mix(uint32_t a, uint32_t b, int t, int n)
{
    if (n <= 0)
        return a;
    uint32_t r = ((a >> 16 & 0xFF) * (n - t) + (b >> 16 & 0xFF) * t) / n;
    uint32_t g = ((a >> 8 & 0xFF) * (n - t) + (b >> 8 & 0xFF) * t) / n;
    uint32_t bl = ((a & 0xFF) * (n - t) + (b & 0xFF) * t) / n;
    return r << 16 | g << 8 | bl;
}

uint32_t ui_mix(uint32_t a, uint32_t b, int t, int n)
{
    return gui_mix(a, b, t, n);
}

uint32_t gui_grad_at(const struct grad *g, int t)
{
    if (t <= g->pos[0])
        return g->color[0];
    for (int i = 1; i < g->count; i++)
        if (t <= g->pos[i])
            return gui_mix(g->color[i - 1], g->color[i], t - g->pos[i - 1], g->pos[i] - g->pos[i - 1]);
    return g->color[g->count - 1];
}

struct grad gui_gloss(uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3)
{
    return (struct grad){ 4, { 0, 500, 510, 1000 }, { c0, c1, c2, c3 } };
}

/*
 * rounded corners. for a corner of radius r, corner_inset says how many
 * pixels to leave off the end of each row so the edge follows a curve, where
 * row 0 is the very top (or bottom) row. shape_inset does that for a shape
 * whose top and bottom corners can be rounded differently.
 */
int gui_isqrt(int v)
{
    int r = 0;
    while ((r + 1) * (r + 1) <= v)
        r++;
    return r;
}

static int corner_inset(int r, int row)
{
    if (row >= r)
        return 0;
    int dy = r - row - 1;
    return r - gui_isqrt(r * r - dy * dy);
}

static int shape_inset(int h, int rt, int rb, int row)
{
    int top = corner_inset(rt, row), bottom = corner_inset(rb, h - 1 - row);
    return top > bottom ? top : bottom;
}

/*
 * fills a box with a gradient running top to bottom, rounding its top corners
 * by rt and its bottom corners by rb.
 */
void gui_shape_fill(int x, int y, int w, int h, int rt, int rb, const struct grad *g)
{
    for (int row = 0; row < h; row++) {
        int in = shape_inset(h, rt, rb, row);
        gfx_fill(x + in, y + row, w - in * 2, 1, gui_grad_at(g, h > 1 ? row * 1000 / (h - 1) : 0));
    }
}

/* a one pixel outline around the same rounded shape. */
void gui_shape_outline(int x, int y, int w, int h, int rt, int rb, uint32_t color)
{
    for (int row = 0; row < h; row++) {
        int in = shape_inset(h, rt, rb, row);
        int prev = row > 0 ? shape_inset(h, rt, rb, row - 1) : in;
        int next = row < h - 1 ? shape_inset(h, rt, rb, row + 1) : in;
        if (row == 0 || row == h - 1) {
            gfx_fill(x + in, y + row, w - in * 2, 1, color);
            continue;
        }
        /*
         * on a curve, the edge jumps sideways from one row to the next, so
         * stretch each row's edge out far enough to meet its neighbour and
         * leave no gaps
         */
        int reach = prev > next ? prev : next;
        int len = reach > in ? reach - in : 1;
        gfx_fill(x + in, y + row, len, 1, color);
        gfx_fill(x + w - in - len, y + row, len, 1, color);
    }
}

/*
 * bold text with a dark copy one pixel down and to the right behind it, so
 * titles stay readable on green.
 */
void gui_text_shadowed(int x, int y, const char *s, int max_w, uint32_t color, uint32_t shadow)
{
    ui_text_fit(x + 1, y + 1, s, max_w, shadow, true);
    ui_text_fit(x, y, s, max_w, color, true);
}

/*
 * buttons: rounded, white fading to cream, with a dark blue edge. the default
 * button (the one that enter presses) gets an orange ring just inside the
 * edge too, so you can tell which one it is.
 */
void ui_button_ex(int x, int y, int w, int h, const char *label, bool pressed, bool is_default)
{
    struct grad up = { 3, { 0, 850, 1000, 0 }, { 0xFFFFFF, 0xECE9D8, 0xD6D0C0, 0 } };
    struct grad down = { 3, { 0, 150, 1000, 0 }, { 0xD6D0C0, 0xE2DED0, 0xF2F0E8, 0 } };
    gui_shape_fill(x, y, w, h, 3, 3, pressed ? &down : &up);
    gui_shape_outline(x, y, w, h, 3, 3, 0x003C74);
    if (is_default)
        gui_shape_outline(x + 1, y + 1, w - 2, h - 2, 2, 2, 0xF8B33A);

    int tx = x + (w - ui_text_width(label, false)) / 2 + pressed;
    int ty = y + (h - FONT_H) / 2 + pressed;
    ui_text(tx, ty, label, C_BLACK);
}

void ui_button(int x, int y, int w, int h, const char *label, bool pressed)
{
    ui_button_ex(x, y, w, h, label, pressed, false);
}

/*
 * pictures the desktop loads off the ram disk the first time it starts. any
 * that are missing just stay null, and whatever wanted them draws something
 * simple instead, so the desktop still works without them.
 */
struct image *gui_wallpaper, *gui_logo_16, *gui_logo_32, *gui_logo_48;

static const char *const status_names[] = { "info", "question", "warning", "fail" };
static const int status_sizes[] = { 16, 32, 40, 48 };
static struct image *status_icons[4][4];

/*
 * the app icons, from the craftos app icons design, each in four sizes. a few
 * of them don't belong to an app yet, but they get loaded anyway so they're
 * ready when one turns up.
 */
static const char *const app_names[] = {
    "files", "term", "tasks", "settings", "calc", "notes",
    "photos", "clock", "mines", "trash", "paint", "solitaire", "tetris", "snake",
    "folder",
};
static const int app_sizes[] = { 16, 28, 32, 48 };
static struct image *app_icons[APP_ICONS][4];
struct image *gui_start_cube;

/*
 * loads every picture and font the desktop uses, but only once: after the
 * first time, the desktop keeps them around between visits. the status and
 * app icons are found by name and size, like /usr/share/icons/apps/files-32.
 */
void gui_load_images(void)
{
    static bool loaded;
    if (loaded)
        return;
    loaded = true;
    gui_wallpaper = image_load("/usr/share/wallpapers/craft.cimg");
    gui_logo_16 = image_load("/usr/share/icons/craft-16.cimg");
    gui_logo_32 = image_load("/usr/share/icons/craft-32.cimg");
    gui_logo_48 = image_load("/usr/share/icons/craft-48.cimg");
    ui_font = font_load("/usr/share/fonts/sans-12.cfnt");
    ui_font_bold = font_load("/usr/share/fonts/sans-bold-12.cfnt");
    ui_font_small = font_load("/usr/share/fonts/sans-10.cfnt");

    char path[64];
    for (int i = 0; i < 4; i++) {
        for (int s = 0; s < 4; s++) {
            ksnprintf(path, sizeof(path), "/usr/share/icons/status/%s-%d.cimg", status_names[i], status_sizes[s]);
            status_icons[i][s] = image_load(path);
        }
    }
    for (int i = 0; i < APP_ICONS; i++) {
        for (int s = 0; s < 4; s++) {
            ksnprintf(path, sizeof(path), "/usr/share/icons/apps/%s-%d.cimg", app_names[i], app_sizes[s]);
            app_icons[i][s] = image_load(path);
        }
    }
    gui_start_cube = image_load("/usr/share/icons/apps/start-22.cimg");
}

/*
 * draws a status icon (info, question, warning or fail). if its picture is
 * missing, it draws a plain coloured circle with a letter on it instead.
 */
void ui_status_icon(int icon, int x, int y, int size)
{
    for (int s = 0; s < 4; s++) {
        if (status_sizes[s] == size && status_icons[icon][s]) {
            gfx_blit(x, y, status_icons[icon][s]);
            return;
        }
    }
    static const uint32_t colors[] = { 0x1F9A45, 0x1D5FD0, 0xFFD000, 0xD01F12 };
    static const char marks[] = "i?!x";
    struct grad g = { 1, { 0 }, { colors[icon] } };
    gui_shape_fill(x, y, size, size, size / 2, size / 2, &g);
    gfx_char(x + (size - FONT_W) / 2, y + (size - FONT_H) / 2, marks[icon], icon == ICON_WARNING ? C_BLACK : C_WHITE);
}

/*
 * the craftos logo, which is the green craft cube, at 16, 32 or 48 pixels. it
 * turns up on the start button, in the start menu and on the welcome window.
 * if the icon files are missing, it draws a little 3x3 crafting grid instead.
 */
void ui_logo(int x, int y, int size)
{
    struct image *img = size == 16 ? gui_logo_16 : size == 32 ? gui_logo_32 : size == 48 ? gui_logo_48 : 0;
    if (img) {
        gfx_blit(x, y, img);
        return;
    }
    gfx_fill(x, y, size, size, C_LOGO_WOOD);
    gfx_rect(x, y, size, size, C_LOGO_DARK);
    for (int i = 1; i < 3; i++) {
        gfx_fill(x + size * i / 3, y, 1, size, C_LOGO_DARK);
        gfx_fill(x, y + size * i / 3, size, 1, C_LOGO_DARK);
    }
}

/*
 * draws an app's icon by name. "craft" is a special case: it's the craftos
 * logo rather than an app icon, for the welcome window, and since the logo
 * doesn't come in 28 pixels, that size is the 32 pixel one shrunk down.
 */
void ui_app_icon(const char *name, int x, int y, int size)
{
    if (!name)
        return;
    if (strcmp(name, "craft") == 0) {
        if (size == 28 && gui_logo_32)
            gfx_blit_scaled(x, y, 28, 28, gui_logo_32);
        else
            ui_logo(x, y, size);
        return;
    }
    for (int i = 0; i < APP_ICONS; i++) {
        if (strcmp(app_names[i], name) != 0)
            continue;
        for (int s = 0; s < 4; s++)
            if (app_sizes[s] == size && app_icons[i][s])
                gfx_blit(x, y, app_icons[i][s]);
        return;
    }
}

/* the little 16x14 icons used in folder and file lists. */
void ui_folder_icon(int x, int y)
{
    gfx_fill(x, y + 1, 7, 3, 0xE0B030);
    gfx_fill(x, y + 3, 16, 11, 0xFFD84A);
    gfx_rect(x, y + 3, 16, 11, 0x8A6A10);
}

/* a tiny framed picture: blue sky, a sun and a green hill. */
void ui_image_icon(int x, int y)
{
    gfx_fill(x + 1, y + 1, 14, 12, 0x80C8FF);
    gfx_fill(x + 9, y + 3, 3, 3, 0xFFE040);
    gfx_fill(x + 2, y + 9, 12, 3, 0x40A040);
    gfx_fill(x + 5, y + 7, 6, 2, 0x40A040);
    gfx_rect(x + 1, y + 1, 14, 12, C_BLACK);
}

void ui_file_icon(int x, int y)
{
    gfx_fill(x + 2, y, 12, 14, C_WHITE);
    gfx_rect(x + 2, y, 12, 14, C_BLACK);
    for (int ly = y + 3; ly < y + 12; ly += 3)
        gfx_fill(x + 4, ly, 8, 1, C_SHADOW);
}

/* ---- scrollbars ---- */

/*
 * scrollbars have an arrow button at each end and a track in between. the
 * thumb's length shows how much of the content fits on screen at once, and
 * where it sits in the track shows how far down you've scrolled.
 */

int ui_scroll_max(const struct scrollbar *sb)
{
    return sb->total > sb->visible ? sb->total - sb->visible : 0;
}

void ui_scroll_by(struct scrollbar *sb, int rows)
{
    int max = ui_scroll_max(sb);
    sb->offset += rows;
    if (sb->offset > max)
        sb->offset = max;
    if (sb->offset < 0)
        sb->offset = 0;
}

static int thumb_len(const struct scrollbar *sb, int track)
{
    int len = sb->total ? track * sb->visible / sb->total : track;
    if (len < 10)
        len = 10;
    return len > track ? track : len;
}

static int thumb_pos(const struct scrollbar *sb, int track)
{
    int max = ui_scroll_max(sb);
    return SCROLLBAR_W + (max ? (track - thumb_len(sb, track)) * sb->offset / max : 0);
}

static void arrow(int cx, int cy, bool up, uint32_t color)
{
    for (int i = 0; i < 4; i++) {
        int row = up ? cy - 2 + i : cy + 1 - i;
        gfx_fill(cx - i, row, 1 + 2 * i, 1, color);
    }
}

/*
 * draws a scrollbar h pixels tall at (x, y): the track, the two arrow
 * buttons, and the thumb. when everything already fits, the arrows go grey
 * and there's no thumb at all, since there's nowhere to scroll to.
 */
void ui_scrollbar(int x, int y, int h, struct scrollbar *sb)
{
    bool active = ui_scroll_max(sb) > 0;
    uint32_t arrow_color = active ? C_BLACK : C_SHADOW;
    int track = h - 2 * SCROLLBAR_W;

    gfx_fill(x, y, SCROLLBAR_W, h, 0xE8E8E8);

    gfx_fill(x, y, SCROLLBAR_W, SCROLLBAR_W, C_FACE);
    gfx_bevel(x, y, SCROLLBAR_W, SCROLLBAR_W, true);
    arrow(x + 7, y + 7, true, arrow_color);

    gfx_fill(x, y + h - SCROLLBAR_W, SCROLLBAR_W, SCROLLBAR_W, C_FACE);
    gfx_bevel(x, y + h - SCROLLBAR_W, SCROLLBAR_W, SCROLLBAR_W, true);
    arrow(x + 7, y + h - SCROLLBAR_W + 7, false, arrow_color);

    if (active && track > 0) {
        int ty = y + thumb_pos(sb, track);
        int tl = thumb_len(sb, track);
        gfx_fill(x, ty, SCROLLBAR_W, tl, C_FACE);
        gfx_bevel(x, ty, SCROLLBAR_W, tl, true);
    }
}

bool ui_scrollbar_click(struct scrollbar *sb, int y, int h)
{
    int track = h - 2 * SCROLLBAR_W;
    sb->grab = -1;

    if (y < SCROLLBAR_W) {
        ui_scroll_by(sb, -1);
    } else if (y >= h - SCROLLBAR_W) {
        ui_scroll_by(sb, 1);
    } else if (ui_scroll_max(sb) > 0) {
        int pos = thumb_pos(sb, track);
        if (y < pos)
            ui_scroll_by(sb, -sb->visible);
        else if (y >= pos + thumb_len(sb, track))
            ui_scroll_by(sb, sb->visible);
        else
            sb->grab = y - pos;
    }
    return true;
}

bool ui_scrollbar_drag(struct scrollbar *sb, int y, int h)
{
    if (sb->grab < 0)
        return false;
    int track = h - 2 * SCROLLBAR_W;
    int room = track - thumb_len(sb, track);
    if (room <= 0)
        return false;
    sb->offset = (y - sb->grab - SCROLLBAR_W) * ui_scroll_max(sb) / room;
    ui_scroll_by(sb, 0);
    return true;
}

bool ui_scroll_key(struct scrollbar *sb, char c)
{
    switch (c) {
    case KEY_UP:   ui_scroll_by(sb, -1); return true;
    case KEY_DOWN: ui_scroll_by(sb, 1); return true;
    case KEY_PGUP: ui_scroll_by(sb, -sb->visible); return true;
    case KEY_PGDN: ui_scroll_by(sb, sb->visible); return true;
    default:       return false;
    }
}
