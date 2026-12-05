#include "snake.h"

/*
 * everything you see: the sprites, the field, the score boxes and the status
 * bar.
 */

#define C_LINE 0xA7A39A

/* each sprite turned each way: 0, 90, 180 and 270 degrees clockwise */
static struct image *sprites[SP_COUNT][4];
static struct font *big_font;
static bool images_tried;

/* ---- the sprites ---- */

/* copies a square out of the sheet and turns it, or leaves it null if there's no memory */
static struct image *cut_sprite(const struct image *sheet, int index, int quarters)
{
    struct image *img = kmalloc(sizeof(*img));
    uint32_t *px = kmalloc(CELL * CELL * 4);
    if (!img || !px) {
        kfree(img);
        kfree(px);
        return 0;
    }
    for (int y = 0; y < CELL; y++) {
        for (int x = 0; x < CELL; x++) {
            int sx = x, sy = y;
            for (int i = 0; i < quarters; i++) {
                int t = sx;
                sx = sy;
                sy = CELL - 1 - t;
            }
            px[y * CELL + x] = sheet->pixels[sy * sheet->width + index * CELL + sx];
        }
    }
    img->width = CELL;
    img->height = CELL;
    img->pixels = px;
    return img;
}

static void load_sprites(void)
{
    if (images_tried)
        return;
    images_tried = true;
    big_font = font_load("/usr/share/fonts/sans-bold-20.cfnt");
    struct image *sheet = image_load("/usr/share/snake/sprites.cimg");
    if (!sheet)
        return;
    for (int i = 0; i < SP_COUNT && (i + 1) * CELL <= sheet->width && CELL <= sheet->height; i++)
        for (int r = 0; r < (i <= SP_TAIL ? 4 : 1); r++)
            sprites[i][r] = cut_sprite(sheet, i, r);
    image_free(sheet);
}

/*
 * draws one sprite. if the sheet never loaded, it makes do with flat squares
 * in the same colours, which are still plenty to play with.
 */
static void draw_sprite(int x, int y, int which, int quarters)
{
    if (sprites[which][quarters]) {
        gfx_blit(x, y, sprites[which][quarters]);
        return;
    }
    static const uint32_t flat[SP_COUNT] = { 0x1F7340, 0x2FAE4A, 0x2FAE4A, 0x2FAE4A, 0xD8281A, 0x2C5A3E, 0x25503A };
    if (which == SP_APPLE || which <= SP_TAIL)
        gfx_fill(x + 3, y + 3, CELL - 6, CELL - 6, flat[which]);
    else
        gfx_fill(x, y, CELL, CELL, flat[which]);
}

/* which way one cell lies from another that's right next to it */
static int toward(struct cell from, struct cell to)
{
    return to.x > from.x ? EAST : to.x < from.x ? WEST : to.y > from.y ? SOUTH : NORTH;
}

/*
 * draws one piece of the snake, picking the sprite by who it joins up with.
 * a straight bit is the body sprite, flat or stood on end. anything else is
 * the turn, which comes joining west and south, so it gets spun until those
 * two line up with the cells on either side.
 */
static void draw_piece(int gx, int gy, int i)
{
    struct cell c = snk_body[i];
    int px = gx + c.x * CELL, py = gy + c.y * CELL;
    if (i == 0) {
        draw_sprite(px, py, SP_HEAD, snk_len > 1 ? toward(snk_body[1], c) : snk_heading);
        return;
    }
    if (i == snk_len - 1) {
        draw_sprite(px, py, SP_TAIL, toward(c, snk_body[i - 1]));
        return;
    }
    int a = toward(c, snk_body[i - 1]), b = toward(c, snk_body[i + 1]);
    if ((a + 2) % 4 == b) {
        draw_sprite(px, py, SP_BODY, a % 2 ? 1 : 0);
        return;
    }
    /* of the two ends, the one a quarter turn clockwise of the other is the sprite's west */
    int west = (a + 1) % 4 == b ? b : a;
    draw_sprite(px, py, SP_TURN, (west + 2) % 4);
}

static void draw_menus(int cx, int cy, int cw)
{
    gfx_fill(cx, cy, cw, MENU_H, C_FACE);
    gfx_fill(cx, cy + MENU_H - 1, cw, 1, C_LINE);
    for (int m = 0; m < 2; m++) {
        if (m == snk_open_menu)
            gfx_fill(cx + snk_menus[m].x, cy + 1, snk_menus[m].w, MENU_H - 2, C_SELECT);
        ui_text(cx + snk_menus[m].x + 8, cy + 4, snk_menus[m].title, m == snk_open_menu ? C_WHITE : C_BLACK);
    }
    if (snk_open_menu < 0)
        return;
    int x = cx + snk_menus[snk_open_menu].x, y = cy + MENU_H, h = snk_menu_height(snk_open_menu);
    gfx_fill_alpha(x + 3, y + 3, DROP_W, h, 0x50000000);
    gfx_fill(x, y, DROP_W, h, C_LIGHT);
    gfx_rect(x, y, DROP_W, h, C_SHADOW);
    for (int i = 0; i < snk_menus[snk_open_menu].count; i++) {
        const struct menu_item *it = &snk_menus[snk_open_menu].items[i];
        int iy = cy + snk_item_y(snk_open_menu, i);
        if (it->action == M_SEP) {
            gfx_fill(x + 6, iy + 3, DROP_W - 12, 1, C_SHADOW);
            continue;
        }
        bool enabled = snk_item_enabled(it->action), lit = i == snk_hover_item && enabled;
        if (lit)
            gfx_fill(x + 2, iy, DROP_W - 4, ITEM_H, C_SELECT);
        uint32_t ink = !enabled ? C_SHADOW : lit ? C_WHITE : C_INK;
        if (snk_item_checked(it->action))
            gfx_fill(x + 10, iy + 9, 5, 5, ink);
        ui_text(x + 22, iy + 3, it->label, ink);
        if (it->shortcut)
            ui_text(x + DROP_W - 12 - ui_text_width(it->shortcut, false), iy + 3, it->shortcut, lit ? C_WHITE : C_SHADOW);
    }
}

/* a dark band across the middle of the field with a couple of lines of text */
static void field_banner(int fx, int fy, const char *big, const char *small)
{
    int by = fy + FIELD_H / 2 - 26;
    gfx_fill_alpha(fx + FIELD_EDGE, by, COLS * CELL, 52, 0xC0000000);
    ui_text_bold(fx + (FIELD_W - ui_text_width(big, true)) / 2, by + 8, big, C_WHITE);
    ui_text(fx + (FIELD_W - ui_text_width(small, false)) / 2, by + 28, small, 0xB7B7BA);
}

/* one of the white boxes down the side: its label, then its number on the right */
static void stat_box(int x, int y, const char *label, int value)
{
    gfx_fill(x, y, PANEL_W, BOX_H, C_WHITE);
    gfx_rect(x, y, PANEL_W, BOX_H, C_LINE);
    ui_text_bold(x + 10, y + 8, label, C_BLACK);
    char num[16];
    ksnprintf(num, sizeof(num), "%d", value);
    if (big_font)
        gfx_font_text(big_font, x + PANEL_W - 10 - gfx_font_width(big_font, num), y + 32, num, PANEL_W, 0x1F7340);
    else
        ui_text_bold(x + PANEL_W - 10 - ui_text_width(num, true), y + 36, num, 0x1F7340);
}

/*
 * draws the whole game: the menu bar, the field with its frame, the apple and
 * the snake, the score boxes down the side and the status bar along the
 * bottom. it's all centred, so it still looks right full screen.
 */
void snk_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    load_sprites();
    if (!snk_ready)
        snk_new_game();

    gfx_fill(cx, cy + MENU_H, cw, ch - MENU_H - STATUS_H, C_FACE);

    int fx = cx + (cw - FIELD_W - PAD - PANEL_W) / 2;
    int fy = cy + MENU_H + (ch - MENU_H - STATUS_H - FIELD_H) / 2;

    /* the field's frame: a grey outer line, then a dark green one */
    gfx_rect(fx - 1, fy - 1, FIELD_W + 2, FIELD_H + 2, 0x5C646D);
    gfx_rect(fx, fy, FIELD_W, FIELD_H, 0x0A2A18);
    gfx_rect(fx + 1, fy + 1, FIELD_W - 2, FIELD_H - 2, 0x0A2A18);
    int gx = fx + FIELD_EDGE, gy = fy + FIELD_EDGE;

    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++)
            draw_sprite(gx + x * CELL, gy + y * CELL, (x + y) % 2 ? SP_TILE_B : SP_TILE_A, 0);

    /* pausing hides the field, so it can't be used to plan your next move */
    if (!snk_paused) {
        if (!snk_won)
            draw_sprite(gx + snk_apple.x * CELL, gy + snk_apple.y * CELL, SP_APPLE, 0);
        for (int i = snk_len - 1; i >= 0; i--)
            draw_piece(gx, gy, i);
    }

    if (snk_won)
        field_banner(fx, fy, "You Win!", "Press N to play again");
    else if (snk_over)
        field_banner(fx, fy, "Game Over", "Press N to play again");
    else if (snk_paused)
        field_banner(fx, fy, "Paused", "Press P to carry on");
    else if (snk_waiting)
        field_banner(fx, fy, "Ready?", "Press an arrow key to start");

    /* the side panel: the score, how long you are, and the best so far */
    int px = fx + FIELD_W + PAD, py = fy;
    stat_box(px, py, "Score", snk_score);
    stat_box(px, py + BOX_H + BOX_GAP, "Length", snk_len);
    stat_box(px, py + (BOX_H + BOX_GAP) * 2, "Best", snk_best > snk_score ? snk_best : snk_score);

    /* the status bar */
    int by = cy + ch - STATUS_H;
    gfx_fill(cx, by, cw, STATUS_H, C_FACE);
    gfx_fill(cx, by, cw, 1, C_LINE);
    const char *hint = snk_over ? "Press N for a new game" : snk_paused ? "Press P to carry on" : "Arrow keys to steer - P to pause";
    ui_text(cx + cw - 12 - ui_text_width(hint, false), by + 4, hint, C_BLACK);

    draw_menus(cx, cy, cw);
}
