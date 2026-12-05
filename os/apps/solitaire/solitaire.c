#include "solitaire.h"

/*
 * the game itself: the window, the state of the table, dealing a new game,
 * undo, and the rules for what can go where.
 */

static void check_won(void);

/*
 * the foundations from left to right, the same as the design: spades, hearts,
 * diamonds, clubs
 */
const int sol_slot_suit[4] = { 3, 2, 1, 0 };

struct game sol_g;
static struct game undo_stack[UNDO_MAX];
int sol_undo_count;

bool sol_ready, sol_won, sol_autofinish;
int sol_draw_count = 1;
int sol_back = BACK_GREEN;
static uint32_t start_tick, end_tick;
int sol_penalized_tens;      /* how many 10 second time penalties we've taken so far */

struct image *sol_faces[52], *sol_extras[8];

/* dragging */
int sol_drag_pile = -1, sol_drag_index, sol_drag_dx, sol_drag_dy, sol_drag_x, sol_drag_y, sol_press_x, sol_press_y;
bool sol_dragging;

/* the menus */
int sol_open_menu = -1, sol_hover_item = -1;

/* the winning cascade */
uint32_t *sol_trail;
int sol_trail_w, sol_trail_h;
int sol_cascade_slot, sol_cascade_card = -1, sol_cascade_left[4];
bool sol_cascading, sol_cascade_done;

struct window solitaire_window = {
    .title = "Solitaire", .proc = "solitaire", .icon = "solitaire", .x = 16, .y = 4, .w = 608, .h = 434,
    .min_w = 568, .min_h = 380, .resizable = true,
    .draw = sol_draw, .key = sol_key, .click = sol_click, .drag = sol_drag, .release = sol_release, .hover = sol_hover,
    .right_click = sol_right_click, .tick = sol_tick,
};

/* ---- dealing ---- */

static uint32_t rng;

uint32_t sol_next_random(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

void sol_stop_cascade(void)
{
    sol_cascading = false;
    sol_cascade_done = false;
    sol_cascade_card = -1;
    kfree(sol_trail);
    sol_trail = 0;
}

/*
 * deals a new game. the deck gets shuffled (fisher-yates, seeded from the
 * entropy pool and the clock), then dealt into the seven columns, one card in
 * the first up to seven in the last with only the top one face up, and the
 * rest go in the stock.
 */
void sol_new_game(void)
{
    sol_stop_cascade();
    memset(&sol_g, 0, sizeof(sol_g));
    uint32_t seed[2];
    random_pool(seed, 2);
    rng = (seed[0] ^ timer_ticks() ^ seed[1]) | 1;
    uint8_t deck[52];
    for (int i = 0; i < 52; i++)
        deck[i] = i;
    for (int i = 51; i > 0; i--) {
        int j = sol_next_random() % (i + 1);
        uint8_t t = deck[i];
        deck[i] = deck[j];
        deck[j] = t;
    }
    int k = 0;
    for (int col = 0; col < 7; col++) {
        struct pile *p = &sol_g.p[TAB + col];
        for (int i = 0; i <= col; i++)
            p->c[p->n++] = deck[k++] | (i == col ? FACE_UP : 0);
    }
    while (k < 52)
        sol_g.p[STOCK].c[sol_g.p[STOCK].n++] = deck[k++];
    sol_undo_count = 0;
    sol_won = sol_autofinish = sol_cascade_done = false;
    sol_penalized_tens = 0;
    sol_drag_pile = -1;
    sol_dragging = false;
    sol_ready = true;
}

uint32_t sol_elapsed(void)
{
    if (!sol_g.started)
        return 0;
    return ((sol_won ? end_tick : timer_ticks()) - start_tick) / timer_hz();
}

void sol_add_score(int points)
{
    sol_g.score += points;
    if (sol_g.score < 0)
        sol_g.score = 0;
}

void sol_save_undo(void)
{
    if (sol_undo_count == UNDO_MAX) {
        memmove(undo_stack, undo_stack + 1, sizeof(struct game) * (UNDO_MAX - 1));
        sol_undo_count--;
    }
    undo_stack[sol_undo_count++] = sol_g;
    if (!sol_g.started) {
        sol_g.started = true;
        start_tick = timer_ticks();
    }
}

void sol_undo(void)
{
    if (!sol_undo_count || sol_won)
        return;
    bool started = sol_g.started;
    sol_g = undo_stack[--sol_undo_count];
    sol_g.started = started;    /* the clock keeps going */
    sol_autofinish = false;
    /*
     * AI Contribution (Bug Fix): the board just changed under any cards being
     * held, so let go of them. otherwise letting go of the mouse later used a
     * pile and position from before the undo.
     */
    sol_dragging = false;
    sol_drag_pile = -1;
}

/* ---- the rules ---- */

struct pile *sol_pile(int i)
{
    return &sol_g.p[i];
}

int sol_top(int i)
{
    struct pile *p = sol_pile(i);
    return p->n ? p->c[p->n - 1] : -1;
}

/* whether the cards from index onwards in pile src can be picked up together */
bool sol_can_lift(int src, int index)
{
    struct pile *p = sol_pile(src);
    if (index < 0 || index >= p->n || !(p->c[index] & FACE_UP))
        return false;
    if (src == STOCK)
        return false;
    if (src < TAB)
        return index == p->n - 1;
    for (int i = index; i + 1 < p->n; i++) {
        int a = p->c[i], b = p->c[i + 1];
        if (!(b & FACE_UP) || RED(a) == RED(b) || RANK(a) != RANK(b) + 1)
            return false;
    }
    return true;
}

/* whether card (the first of count cards) can go on pile dst */
bool sol_can_place(int card, int count, int dst)
{
    if (dst >= FOUND && dst < TAB) {
        int suit = sol_slot_suit[dst - FOUND];
        return count == 1 && SUIT(card) == suit && RANK(card) == sol_pile(dst)->n;
    }
    if (dst >= TAB) {
        int t = sol_top(dst);
        if (t < 0)
            return RANK(card) == 12;
        return (t & FACE_UP) && RED(t) != RED(card) && RANK(t) == RANK(card) + 1;
    }
    return false;
}

/* turns the top card of a column over, if it's face down */
void sol_flip_top(int col)
{
    struct pile *p = sol_pile(col);
    if (col >= TAB && p->n && !(p->c[p->n - 1] & FACE_UP)) {
        p->c[p->n - 1] |= FACE_UP;
        sol_add_score(5);
    }
}

void sol_move_cards(int src, int index, int dst)
{
    struct pile *s = sol_pile(src), *d = sol_pile(dst);
    int count = s->n - index;
    for (int i = 0; i < count; i++)
        d->c[d->n++] = s->c[index + i];
    s->n = index;

    if (dst >= FOUND && dst < TAB && (src == WASTE || src >= TAB))
        sol_add_score(10);
    else if (src == WASTE && dst >= TAB)
        sol_add_score(5);
    else if (src >= FOUND && src < TAB && dst >= TAB)
        sol_add_score(-15);
    if (src == WASTE && sol_g.fan > 1)
        sol_g.fan--;
    sol_flip_top(src);
    check_won();
}

/* the foundation a card can go to right now, or -1 */
int sol_foundation_for(int card)
{
    for (int f = FOUND; f < TAB; f++)
        if (sol_can_place(card, 1, f))
            return f;
    return -1;
}

bool sol_send_up(int src)
{
    int t = sol_top(src);
    if (t < 0 || !(t & FACE_UP))
        return false;
    int f = sol_foundation_for(t);
    if (f < 0 || src == f)
        return false;
    sol_save_undo();
    sol_move_cards(src, sol_pile(src)->n - 1, f);
    return true;
}

/* deals from the stock, or turns the waste back over when the stock runs out */
void sol_deal(void)
{
    struct pile *s = sol_pile(STOCK), *w = sol_pile(WASTE);
    if (!s->n && !w->n)
        return;
    sol_save_undo();
    if (!s->n) {
        while (w->n)
            s->c[s->n++] = CARD(w->c[--w->n]);
        sol_g.fan = 0;
        sol_g.passes++;
        sol_add_score(sol_draw_count == 1 ? -100 : -20);
        return;
    }
    int k = s->n < sol_draw_count ? s->n : sol_draw_count;
    for (int i = 0; i < k; i++)
        w->c[w->n++] = s->c[--s->n] | FACE_UP;
    sol_g.fan = k;
}

bool sol_all_face_up(void)
{
    if (sol_pile(STOCK)->n || sol_pile(WASTE)->n)
        return false;
    for (int col = TAB; col < PILES; col++)
        for (int i = 0; i < sol_pile(col)->n; i++)
            if (!(sol_pile(col)->c[i] & FACE_UP))
                return false;
    return true;
}

static void check_won(void)
{
    for (int f = FOUND; f < TAB; f++)
        if (sol_pile(f)->n != 13)
            return;
    sol_won = true;
    sol_autofinish = false;
    end_tick = timer_ticks();
    uint32_t secs = sol_elapsed();
    if (secs >= 30)
        sol_add_score(700000 / secs);
    sol_start_cascade();
}
