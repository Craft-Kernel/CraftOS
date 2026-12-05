#include "solitaire.h"

/*
 * everything you see: cutting up the card sheets, working out where every
 * pile and card sits, and drawing the table, the cards and the status bar.
 */

static bool images_tried;

/* ---- the card pictures ---- */

/* copies a card sized piece out of a sheet into a picture of its own */
static struct image *cut(const struct image *sheet, int col, int row)
{
    struct image *img = kmalloc(sizeof(*img));
    uint32_t *px = kmalloc(CARD_W * CARD_H * 4);
    if (!img || !px || (col + 1) * CARD_W > sheet->width || (row + 1) * CARD_H > sheet->height) {
        kfree(img);
        kfree(px);
        return 0;
    }
    for (int y = 0; y < CARD_H; y++)
        memcpy(px + y * CARD_W, sheet->pixels + (row * CARD_H + y) * sheet->width + col * CARD_W, CARD_W * 4);
    img->width = CARD_W;
    img->height = CARD_H;
    img->pixels = px;
    return img;
}

static void load_cards(void)
{
    if (images_tried)
        return;
    images_tried = true;
    struct image *sheet = image_load("/usr/share/solitaire/cards.cimg");
    if (sheet) {
        for (int i = 0; i < 52; i++)
            sol_faces[i] = cut(sheet, i % 13, i / 13);
        image_free(sheet);
    }
    sheet = image_load("/usr/share/solitaire/extras.cimg");
    if (sheet) {
        for (int i = 0; i < 8; i++)
            sol_extras[i] = cut(sheet, i, 0);
        image_free(sheet);
    }
}

/* ---- layout ---- */

static int gap_x(int cw)
{
    int gap = (cw - 7 * CARD_W) / 8;
    return gap < 4 ? 4 : gap;
}

static int col_x(int cw, int col)
{
    int gap = gap_x(cw);
    return gap + col * (CARD_W + gap);
}

static int top_y(void)
{
    return MENU_H + TOP_PAD;
}

static int tab_y(void)
{
    return top_y() + CARD_H + ROW_GAP;
}

/*
 * where a pile sits: the stock and waste on the left, the foundations in
 * columns 3 to 6, then the tableau underneath
 */
void sol_pile_origin(int cw, int i, int *x, int *y)
{
    if (i == STOCK) {
        *x = col_x(cw, 0);
        *y = top_y();
    } else if (i == WASTE) {
        *x = col_x(cw, 1);
        *y = top_y();
    } else if (i < TAB) {
        *x = col_x(cw, 3 + i - FOUND);
        *y = top_y();
    } else {
        *x = col_x(cw, i - TAB);
        *y = tab_y();
    }
}

/*
 * the spacing between cards in a column, squeezed up if needed so the column
 * fits above the status bar
 */
static void column_gaps(int ch, int col, int *down, int *up)
{
    struct pile *p = sol_pile(col);
    int ndown = 0, nup = 0;
    for (int i = 0; i + 1 < p->n; i++) {
        if (!(p->c[i] & FACE_UP))
            ndown++;
        else
            nup++;
    }
    int room = ch - STATUS_H - 6 - tab_y() - CARD_H;
    *down = DOWN_GAP;
    *up = UP_GAP;
    if (ndown * *down + nup * *up <= room)
        return;
    if (nup) {
        *up = (room - ndown * *down) / nup;
        if (*up >= MIN_UP)
            return;
        *up = MIN_UP;
    }
    if (ndown) {
        *down = (room - nup * *up) / ndown;
        if (*down < MIN_DOWN)
            *down = MIN_DOWN;
    }
}

/* the top left corner of card number index in a pile */
void sol_card_pos(int cw, int ch, int i, int index, int *x, int *y)
{
    sol_pile_origin(cw, i, x, y);
    struct pile *p = sol_pile(i);
    if (i == WASTE) {
        int shown = sol_g.fan < 1 ? 1 : sol_g.fan;
        if (shown > p->n)
            shown = p->n;
        int first = p->n - shown;
        if (index > first)
            *x += (index - first) * WASTE_FAN;
    } else if (i >= TAB) {
        int down, up;
        column_gaps(ch, i, &down, &up);
        for (int k = 0; k < index; k++)
            *y += (p->c[k] & FACE_UP) ? up : down;
    }
}

/*
 * the card under a point: which pile and which card (-1 for an empty pile's
 * slot). false if there's nothing there.
 */
bool sol_hit(int cw, int ch, int x, int y, int *pi, int *index)
{
    for (int i = 0; i < PILES; i++) {
        struct pile *p = sol_pile(i);
        int first = 0;
        if (i == STOCK || (i >= FOUND && i < TAB))
            first = p->n ? p->n - 1 : 0;
        if (i == WASTE)
            first = p->n ? p->n - 1 : 0;
        /* the top card is drawn last, so it gets checked first */
        for (int k = p->n - 1; k >= first; k--) {
            int px, py;
            sol_card_pos(cw, ch, i, k, &px, &py);
            if (x >= px && x < px + CARD_W && y >= py && y < py + CARD_H) {
                *pi = i;
                *index = k;
                return true;
            }
        }
        if (!p->n) {
            int px, py;
            sol_pile_origin(cw, i, &px, &py);
            if (x >= px && x < px + CARD_W && y >= py && y < py + CARD_H) {
                *pi = i;
                *index = -1;
                return true;
            }
        }
    }
    return false;
}

/* ---- drawing ---- */

static void draw_card(int x, int y, int card)
{
    const struct image *img = (card & FACE_UP) ? sol_faces[CARD(card)] : sol_extras[sol_back];
    if (img) {
        gfx_blit(x, y, img);
        return;
    }
    /* no pictures: just a plain card with its rank and suit on it */
    static const char ranks[] = "A23456789TJQK", suits[] = "CDHS";
    gfx_fill(x, y, CARD_W, CARD_H, (card & FACE_UP) ? C_WHITE : 0x2A6EB0);
    gfx_rect(x, y, CARD_W, CARD_H, C_INK);
    if (card & FACE_UP) {
        char label[3] = { ranks[RANK(card)], suits[SUIT(card)], 0 };
        ui_text_bold(x + 4, y + 2, label, RED(card) ? 0xC8201C : C_BLACK);
    }
}

static void draw_slot(int x, int y, int which)
{
    if (sol_extras[which])
        gfx_blit(x, y, sol_extras[which]);
    else
        gfx_rect(x, y, CARD_W, CARD_H, 0x6FB487);
}

/*
 * draws the menu bar along the top, and whichever menu is open, with a shadow
 * under it. items that can't be used right now (like undo with nothing to
 * undo) are greyed out.
 */
static void draw_menus(int cx, int cy, int cw)
{
    gfx_fill(cx, cy, cw, MENU_H, C_FACE);
    gfx_fill(cx, cy + MENU_H - 1, cw, 1, C_SHADOW);
    for (int m = 0; m < 2; m++) {
        if (m == sol_open_menu)
            gfx_fill(cx + sol_menus[m].x, cy + 1, sol_menus[m].w, MENU_H - 2, C_SELECT);
        ui_text(cx + sol_menus[m].x + 8, cy + 2, sol_menus[m].title, m == sol_open_menu ? C_WHITE : C_INK);
    }
    if (sol_open_menu < 0)
        return;
    int x = cx + sol_menus[sol_open_menu].x, y = cy + MENU_H, h = sol_menu_height(sol_open_menu);
    gfx_fill_alpha(x + 3, y + 3, DROP_W, h, 0x50000000);
    gfx_fill(x, y, DROP_W, h, C_LIGHT);
    gfx_rect(x, y, DROP_W, h, C_SHADOW);
    for (int i = 0; i < sol_menus[sol_open_menu].count; i++) {
        const struct menu_item *it = &sol_menus[sol_open_menu].items[i];
        int iy = cy + sol_item_y(sol_open_menu, i);
        if (it->action == M_SEP) {
            gfx_fill(x + 6, iy + 3, DROP_W - 12, 1, C_SHADOW);
            continue;
        }
        bool enabled = sol_item_enabled(it->action), lit = i == sol_hover_item && enabled;
        if (lit)
            gfx_fill(x + 2, iy, DROP_W - 4, ITEM_H, C_SELECT);
        uint32_t ink = !enabled ? C_SHADOW : lit ? C_WHITE : C_INK;
        if (sol_item_checked(it->action))
            gfx_fill(x + 10, iy + 9, 5, 5, ink);
        ui_text(x + 22, iy + 3, it->label, ink);
        if (it->shortcut)
            ui_text(x + DROP_W - 12 - ui_text_width(it->shortcut, false), iy + 3, it->shortcut, lit ? C_WHITE : C_SHADOW);
    }
}

/*
 * draws the whole game: the felt (or the cascade's trail picture, during the
 * winning show), every pile, any cards being dragged on top of everything,
 * the menu bar, and the status bar with the score and the time.
 */
void sol_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    load_cards();
    if (!sol_ready)
        sol_new_game();

    /* the felt, a little lighter at the top */
    int felt_h = ch - MENU_H - STATUS_H;
    if (sol_trail && (sol_trail_w != cw || sol_trail_h != felt_h))
        sol_stop_cascade();     /* the window changed size, so go back to the plain table */
    if (sol_trail) {
        struct image view = { sol_trail_w, sol_trail_h, sol_trail };
        gfx_blit(cx, cy + MENU_H, &view);
    }
    if (!sol_trail) {
        for (int y = 0; y < felt_h; y++)
            gfx_fill(cx, cy + MENU_H + y, cw, 1, sol_felt_color(MENU_H + y, ch));

        for (int i = 0; i < PILES; i++) {
            struct pile *p = sol_pile(i);
            int x, y;
            sol_pile_origin(cw, i, &x, &y);
            if (i == STOCK) {
                if (p->n)
                    draw_card(cx + x, cy + y, p->c[p->n - 1] & ~FACE_UP);
                else
                    draw_slot(cx + x, cy + y, SLOT_STOCK);
                continue;
            }
            if (i >= FOUND && i < TAB) {
                int shown = p->n;
                if (sol_drag_pile == i && sol_dragging)
                    shown--;
                if (shown > 0)
                    draw_card(cx + x, cy + y, p->c[shown - 1]);
                else
                    draw_slot(cx + x, cy + y, SLOT_CLUBS + sol_slot_suit[i - FOUND]);
                continue;
            }
            if (i >= TAB && !p->n) {
                draw_slot(cx + x, cy + y, SLOT_EMPTY);
                continue;
            }
            int first = 0;
            if (i == WASTE) {
                int fan = sol_g.fan < 1 ? 1 : sol_g.fan;
                first = p->n > fan ? p->n - fan : 0;
                /*
                 * the card underneath the fan, so the pile still looks like a
                 * pile
                 */
                if (first > 0)
                    draw_card(cx + x, cy + y, p->c[first - 1]);
            }
            int last = (sol_dragging && sol_drag_pile == i) ? sol_drag_index : p->n;
            for (int k = first; k < last; k++) {
                int px, py;
                sol_card_pos(cw, ch, i, k, &px, &py);
                draw_card(cx + px, cy + py, p->c[k]);
            }
        }

        /* the cards being dragged, on top of everything */
        if (sol_dragging && sol_drag_pile >= 0) {
            struct pile *p = sol_pile(sol_drag_pile);
            for (int k = sol_drag_index; k < p->n; k++)
                draw_card(cx + sol_drag_x - sol_drag_dx, cy + sol_drag_y - sol_drag_dy + (k - sol_drag_index) * UP_GAP, p->c[k]);
        }
    }

    /* the status bar */
    int sy = cy + ch - STATUS_H;
    gfx_fill(cx, sy, cw, STATUS_H, C_FACE);
    gfx_fill(cx, sy, cw, 1, C_SHADOW);
    char score[32], time[32];
    uint32_t secs = sol_elapsed();
    ksnprintf(score, sizeof(score), "Score: %d", sol_g.score);
    ksnprintf(time, sizeof(time), "Time: %u:%02u", secs / 60, secs % 60);
    int tw = ui_text_width(time, false);
    ui_text(cx + cw - 10 - tw, sy + 2, time, C_INK);
    ui_text(cx + cw - 30 - tw - ui_text_width(score, false), sy + 2, score, C_INK);
    ui_text(cx + 8, sy + 2, sol_won ? "You won!" : sol_draw_count == 1 ? "Draw one" : "Draw three", C_SHADOW);

    draw_menus(cx, cy, cw);
}
