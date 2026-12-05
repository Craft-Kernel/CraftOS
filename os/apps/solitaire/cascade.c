#include "solitaire.h"

/*
 * the show when you win: every card bounces off the foundations one at a
 * time, leaving a trail behind it, like the windows game.
 */

   /* the game itself is left alone while this plays */
static int bounce_x, bounce_y, bounce_vx, bounce_vy;

/* ---- the winning cascade ---- */

/* draws a card into the trail picture, blending in its rounded corners */
static void trail_blit(const struct image *img, int x, int y)
{
    if (!sol_trail || !img)
        return;
    for (int py = 0; py < img->height; py++) {
        int ty = y + py;
        if (ty < 0 || ty >= sol_trail_h)
            continue;
        for (int px = 0; px < img->width; px++) {
            int tx = x + px;
            if (tx < 0 || tx >= sol_trail_w)
                continue;
            uint32_t s = img->pixels[py * img->width + px], a = s >> 24;
            if (!a)
                continue;
            uint32_t *d = &sol_trail[ty * sol_trail_w + tx];
            if (a == 255) {
                *d = s;
                continue;
            }
            uint32_t out = 0xFF000000u;
            for (int sh = 0; sh < 24; sh += 8) {
                uint32_t sc = (s >> sh) & 0xFF, dc = (*d >> sh) & 0xFF;
                out |= ((sc * a + dc * (255 - a)) / 255) << sh;
            }
            *d = out;
        }
    }
}

uint32_t sol_felt_color(int y, int ch)
{
    return ui_mix(0x2C9A55, 0x0F5A2C, y, ch);
}

/*
 * the winning show: the cards leave the foundations one at a time, kings
 * first, and bounce off across the table, each one leaving a trail of copies
 * of itself behind.
 */
void sol_start_cascade(void)
{
    int cw = solitaire_window.cw, ch = solitaire_window.ch;
    sol_trail_w = cw;
    sol_trail_h = ch - MENU_H - STATUS_H;
    if (sol_trail_w <= 0 || sol_trail_h <= 0)
        return;
    sol_trail = kmalloc((size_t)sol_trail_w * sol_trail_h * 4);
    if (!sol_trail)
        return;
    for (int y = 0; y < sol_trail_h; y++)
        for (int x = 0; x < sol_trail_w; x++)
            sol_trail[y * sol_trail_w + x] = 0xFF000000u | sol_felt_color(y + MENU_H, ch);
    /* the table as it is now: the empty stock and the full foundations */
    int x, y;
    sol_pile_origin(cw, STOCK, &x, &y);
    trail_blit(sol_extras[SLOT_STOCK], x, y - MENU_H);
    for (int f = FOUND; f < TAB; f++) {
        sol_pile_origin(cw, f, &x, &y);
        trail_blit(sol_faces[CARD(sol_top(f))], x, y - MENU_H);
    }
    for (int col = TAB; col < PILES; col++) {
        sol_pile_origin(cw, col, &x, &y);
        trail_blit(sol_extras[SLOT_EMPTY], x, y - MENU_H);
    }
    sol_cascading = true;
    sol_cascade_slot = 0;
    sol_cascade_card = -1;
    for (int i = 0; i < 4; i++)
        sol_cascade_left[i] = 13;
}

/*
 * sends the next card off on its bounce. it goes round the foundations from
 * left to right taking the top card off each, gives it a random speed and
 * direction, and stops the show once every foundation is empty.
 */
static void launch_next(void)
{
    /*
     * the next card: go round the foundations from left to right, taking the
     * top card of each
     */
    int tries = 0;
    while (tries < 4 && !sol_cascade_left[sol_cascade_slot]) {
        sol_cascade_slot = (sol_cascade_slot + 1) % 4;
        tries++;
    }
    if (!sol_cascade_left[sol_cascade_slot]) {
        sol_cascading = false;
        sol_cascade_done = true;
        return;
    }
    int x, y;
    sol_pile_origin(sol_trail_w, FOUND + sol_cascade_slot, &x, &y);
    sol_cascade_card = CARD(sol_pile(FOUND + sol_cascade_slot)->c[--sol_cascade_left[sol_cascade_slot]]);
    /* the foundation shows the card underneath from now on */
    if (sol_cascade_left[sol_cascade_slot])
        trail_blit(sol_faces[CARD(sol_pile(FOUND + sol_cascade_slot)->c[sol_cascade_left[sol_cascade_slot] - 1])], x, y - MENU_H);
    else
        trail_blit(sol_extras[SLOT_CLUBS + sol_slot_suit[sol_cascade_slot]], x, y - MENU_H);
    bounce_x = x;
    bounce_y = y - MENU_H;
    int speed = 3 + sol_next_random() % 6;
    bounce_vx = (sol_next_random() & 1) ? speed : -speed;
    bounce_vy = -(int)(sol_next_random() % 9);
    sol_cascade_slot = (sol_cascade_slot + 1) % 4;
}

void sol_cascade_step(void)
{
    if (sol_cascade_card < 0)
        launch_next();
    if (sol_cascade_card < 0)
        return;
    bounce_x += bounce_vx;
    bounce_vy += 1;
    bounce_y += bounce_vy;
    if (bounce_y + CARD_H > sol_trail_h) {
        bounce_y = sol_trail_h - CARD_H;
        bounce_vy = -bounce_vy * 3 / 4;
    }
    trail_blit(sol_faces[sol_cascade_card], bounce_x, bounce_y);
    if (bounce_x + CARD_W < 0 || bounce_x > sol_trail_w)
        sol_cascade_card = -1;
}

void sol_show_win(void)
{
    char msg[128];
    uint32_t secs = sol_elapsed();
    ksnprintf(msg, sizeof(msg), "You won! Score: %d, in %u:%02u. Choose New Game from the Game menu to play again.",
              sol_g.score, secs / 60, secs % 60);
    gui_message(ICON_INFO, "Solitaire", msg);
}
