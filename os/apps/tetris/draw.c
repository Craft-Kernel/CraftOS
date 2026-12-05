#include "tetris.h"

/*
 * everything you see: the block pictures, the backdrop, the well, the next
 * piece, the score boxes and the status bar.
 */

     /* which rows, one bit each */

static struct image *blocks[BK_COUNT];
static bool images_tried;

/* the dark backdrop behind the well, worked out once for each size the window has been */
static struct image backdrop;

/* ---- the block pictures ---- */

static void load_blocks(void)
{
    if (images_tried)
        return;
    images_tried = true;
    struct image *sheet = image_load("/usr/share/tetris/blocks.cimg");
    if (!sheet)
        return;
    for (int i = 0; i < BK_COUNT && (i + 1) * CELL <= sheet->width && CELL <= sheet->height; i++) {
        struct image *img = kmalloc(sizeof(*img));
        uint32_t *px = kmalloc(CELL * CELL * 4);
        if (!img || !px) {
            kfree(img);
            kfree(px);
            break;
        }
        for (int y = 0; y < CELL; y++)
            memcpy(px + y * CELL, sheet->pixels + y * sheet->width + i * CELL, CELL * 4);
        img->width = CELL;
        img->height = CELL;
        img->pixels = px;
        blocks[i] = img;
    }
    image_free(sheet);
}

/*
 * draws one block. if the sheet never loaded, it makes do with a flat square
 * with a lighter top edge, in roughly the same colours.
 */
static void draw_block(int x, int y, int which)
{
    if (blocks[which]) {
        gfx_blit(x, y, blocks[which]);
        return;
    }
    static const uint32_t flat[BK_COUNT] = { 0x2A7FE0, 0x22A24A, 0xF28A12, 0xD8281A, 0, 0x15191C };
    if (which == BK_GHOST) {
        gfx_rect(x + 1, y + 1, CELL - 2, CELL - 2, 0x8C9096);
        return;
    }
    gfx_fill(x, y, CELL, CELL, flat[which]);
    if (which != BK_EMPTY) {
        gfx_fill(x, y, CELL, 2, ui_mix(flat[which], C_WHITE, 1, 2));
        gfx_rect(x, y, CELL, CELL, ui_mix(flat[which], C_BLACK, 1, 2));
    } else {
        gfx_rect(x, y, CELL, CELL, 0x262C31);
    }
}

/* ---- drawing ---- */

static uint32_t isqrt(uint32_t n)
{
    uint32_t r = 0, bit = 1u << 30;
    while (bit > n)
        bit >>= 2;
    while (bit) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/*
 * paints the backdrop behind the well into a picture of its own: a soft oval
 * of light a little above the middle, fading through the slate grey to nearly
 * black at the edges, like the design. it only gets worked out again when the
 * window changes size, since doing it every frame would be slow.
 */
static void make_backdrop(int w, int h)
{
    if (backdrop.pixels && backdrop.width == w && backdrop.height == h)
        return;
    kfree(backdrop.pixels);
    backdrop.pixels = kmalloc(w * h * 4);
    backdrop.width = backdrop.pixels ? w : 0;
    backdrop.height = backdrop.pixels ? h : 0;
    if (!backdrop.pixels)
        return;
    int rx = w * 8 / 10, ry = h * 7 / 10, ox = w / 2, oy = h * 3 / 10;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            /* how far out along the oval this pixel is, in thousandths */
            int dx = (x - ox) * 1000 / rx, dy = (y - oy) * 1000 / ry;
            int t = isqrt(dx * dx + dy * dy);
            uint32_t c = t < 600 ? ui_mix(0x3A454D, 0x22272C, t, 600)
                       : t < 1000 ? ui_mix(0x22272C, 0x121518, t - 600, 400)
                       : 0x121518;
            backdrop.pixels[y * w + x] = 0xFF000000 | c;
        }
    }
}

/* one of the cream boxes down the side, with its label in the corner */
static void panel_box(int x, int y, int h, const char *label)
{
    gfx_fill(x, y, PANEL_W, h, C_FACE);
    gfx_rect(x, y, PANEL_W, h, 0xA7A39A);
    ui_text_bold(x + 8, y + 5, label, C_BLACK);
}

static void draw_menus(int cx, int cy, int cw)
{
    gfx_fill(cx, cy, cw, MENU_H, C_FACE);
    gfx_fill(cx, cy + MENU_H - 1, cw, 1, 0xA7A39A);
    for (int m = 0; m < 2; m++) {
        if (m == tet_open_menu)
            gfx_fill(cx + tet_menus[m].x, cy + 1, tet_menus[m].w, MENU_H - 2, C_SELECT);
        ui_text(cx + tet_menus[m].x + 8, cy + 2, tet_menus[m].title, m == tet_open_menu ? C_WHITE : C_BLACK);
    }
    if (tet_open_menu < 0)
        return;
    int x = cx + tet_menus[tet_open_menu].x, y = cy + MENU_H, h = tet_menu_height(tet_open_menu);
    gfx_fill_alpha(x + 3, y + 3, DROP_W, h, 0x50000000);
    gfx_fill(x, y, DROP_W, h, C_LIGHT);
    gfx_rect(x, y, DROP_W, h, C_SHADOW);
    for (int i = 0; i < tet_menus[tet_open_menu].count; i++) {
        const struct menu_item *it = &tet_menus[tet_open_menu].items[i];
        int iy = cy + tet_item_y(tet_open_menu, i);
        if (it->action == M_SEP) {
            gfx_fill(x + 6, iy + 3, DROP_W - 12, 1, C_SHADOW);
            continue;
        }
        bool enabled = tet_item_enabled(it->action), lit = i == tet_hover_item && enabled;
        if (lit)
            gfx_fill(x + 2, iy, DROP_W - 4, ITEM_H, C_SELECT);
        uint32_t ink = !enabled ? C_SHADOW : lit ? C_WHITE : C_INK;
        if (tet_item_checked(it->action))
            gfx_fill(x + 10, iy + 9, 5, 5, ink);
        ui_text(x + 22, iy + 3, it->label, ink);
        if (it->shortcut)
            ui_text(x + DROP_W - 12 - ui_text_width(it->shortcut, false), iy + 3, it->shortcut, lit ? C_WHITE : C_SHADOW);
    }
}

/* a dark band across the middle of the well with a couple of lines of text, for paused and game over */
static void well_banner(int wx, int wy, const char *big, const char *small)
{
    int by = wy + WELL_H / 2 - 26;
    gfx_fill_alpha(wx + WELL_EDGE, by, COLS * CELL, 52, 0xC0000000);
    ui_text_bold(wx + (WELL_W - ui_text_width(big, true)) / 2, by + 8, big, C_WHITE);
    ui_text(wx + (WELL_W - ui_text_width(small, false)) / 2, by + 28, small, 0xB7B7BA);
}

/*
 * draws the whole game: the menu bar, the backdrop, the well with its frame,
 * the blocks already in it, the ghost and the falling piece, the next piece
 * and the score boxes down the side, and the status bar along the bottom.
 * everything's centred, so it still looks right full screen.
 */
void tet_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    load_blocks();
    if (!tet_ready)
        tet_new_game();

    int ph = ch - MENU_H - STATUS_H;
    make_backdrop(cw, ph);
    if (backdrop.pixels)
        gfx_blit(cx, cy + MENU_H, &backdrop);
    else
        gfx_fill(cx, cy + MENU_H, cw, ph, 0x22272C);

    int wx = cx + (cw - WELL_W - PANEL_GAP - PANEL_W) / 2;
    int wy = cy + MENU_H + (ph - WELL_H) / 2;

    /* the well's frame: a light outer line, then a thick near-black one */
    gfx_rect(wx - 1, wy - 1, WELL_W + 2, WELL_H + 2, 0x5C646D);
    gfx_fill(wx, wy, WELL_W, WELL_H, 0x0A0C0D);
    gfx_rect(wx + 2, wy + 2, WELL_W - 4, WELL_H - 4, C_BLACK);
    int gx = wx + WELL_EDGE, gy = wy + WELL_EDGE;

    bool flashing = tet_flash_rows && ((tet_flash_until - timer_ticks()) / 6) % 2 == 0;
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            int px = gx + x * CELL, py = gy + y * CELL;
            draw_block(px, py, BK_EMPTY);
            if (tet_well[y][x])
                draw_block(px, py, tet_well[y][x] - 1);
        }
        if (flashing && (tet_flash_rows & (1u << y)))
            gfx_fill_alpha(gx, gy + y * CELL, COLS * CELL, CELL, 0xB0FFFFFF);
    }

    if (tet_ready && !tet_over && tet_cur.kind >= 0) {
        gfx_clip(gx, gy, COLS * CELL, ROWS * CELL);
        int land = tet_landing_y();
        if (tet_show_ghost && land != tet_cur.y && !tet_paused)
            for (int i = 0; i < 4; i++)
                draw_block(gx + (tet_cur.x + tet_cur.cells[i][0]) * CELL, gy + (land + tet_cur.cells[i][1]) * CELL, BK_GHOST);
        if (!tet_paused)
            for (int i = 0; i < 4; i++)
                draw_block(gx + (tet_cur.x + tet_cur.cells[i][0]) * CELL, gy + (tet_cur.y + tet_cur.cells[i][1]) * CELL,
                           tet_shapes[tet_cur.kind].color);
        gfx_unclip();
    }

    if (tet_over)
        well_banner(wx, wy, "Game Over", "Press N to play again");
    else if (tet_paused)
        well_banner(wx, wy, "Paused", "Press P to carry on");

    /* the side panel: what's coming next, then the score, lines and level */
    int px = wx + WELL_W + PANEL_GAP, py = wy;
    int next_h = 8 + 16 + 6 + NEXT_H + 8;
    panel_box(px, py, next_h, "Next");
    int nx = px + 8, ny = py + 30, nw = PANEL_W - 16;
    gfx_fill(nx, ny, nw, NEXT_H, 0x15191C);
    gfx_rect(nx, ny, nw, NEXT_H, 0x0A0C0D);
    if (!tet_paused) {
        /* centre the next piece in its box by the space its cells really take up */
        int minx = 9, maxx = 0, miny = 9, maxy = 0;
        for (int i = 0; i < 4; i++) {
            int x = tet_shapes[tet_next_kind].cells[i][0], y = tet_shapes[tet_next_kind].cells[i][1];
            minx = x < minx ? x : minx;
            maxx = x > maxx ? x : maxx;
            miny = y < miny ? y : miny;
            maxy = y > maxy ? y : maxy;
        }
        int ox = nx + (nw - (maxx - minx + 1) * CELL) / 2 - minx * CELL;
        int oy = ny + (NEXT_H - (maxy - miny + 1) * CELL) / 2 - miny * CELL;
        for (int i = 0; i < 4; i++)
            draw_block(ox + tet_shapes[tet_next_kind].cells[i][0] * CELL, oy + tet_shapes[tet_next_kind].cells[i][1] * CELL,
                       tet_shapes[tet_next_kind].color);
    }

    struct { const char *label; int value; } stats[] = {
        { "Score", tet_score }, { "Lines", tet_lines }, { "Level", tet_level }, { "Best", tet_best > tet_score ? tet_best : tet_score },
    };
    int sy = py + next_h + BOX_GAP;
    for (unsigned i = 0; i < sizeof(stats) / sizeof(stats[0]); i++) {
        int bh = (WELL_H - next_h - BOX_GAP * 4) / 4;
        panel_box(px, sy, bh, stats[i].label);
        char num[16];
        ksnprintf(num, sizeof(num), "%d", stats[i].value);
        /* commas every three digits, like the design's 4,820 */
        char pretty[20];
        int len = strlen(num), o = 0;
        for (int k = 0; k < len; k++) {
            if (k && (len - k) % 3 == 0)
                pretty[o++] = ',';
            pretty[o++] = num[k];
        }
        pretty[o] = 0;
        ui_text_bold(px + PANEL_W - 10 - ui_text_width(pretty, true), sy + bh - 22, pretty, 0x1F7340);
        sy += bh + BOX_GAP;
    }

    /* the status bar */
    int by = cy + ch - STATUS_H;
    gfx_fill(cx, by, cw, STATUS_H, C_FACE);
    gfx_fill(cx, by, cw, 1, 0xA7A39A);
    const char *hint = tet_over ? "Press N for a new game" : tet_paused ? "Press P to carry on" : "Press P to pause";
    ui_text(cx + cw - 12 - ui_text_width(hint, false), by + 2, hint, C_BLACK);

    draw_menus(cx, cy, cw);
}
