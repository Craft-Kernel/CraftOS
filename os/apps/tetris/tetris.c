#include "tetris.h"

/*
 * the game itself: the well, the falling piece, the bag the pieces come out
 * of, moving and turning, sticking pieces down and clearing full rows.
 */

#define LOCK_MOVES 15       /* and how many times moving it can put that off */

const struct shape tet_shapes[PIECES] = {
    { 'I', 4, BK_BLUE,   { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } },
    { 'O', 2, BK_ORANGE, { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } } },
    { 'T', 3, BK_RED,    { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 1, 1 } } },
    { 'S', 3, BK_GREEN,  { { 1, 0 }, { 2, 0 }, { 0, 1 }, { 1, 1 } } },
    { 'Z', 3, BK_RED,    { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 2, 1 } } },
    { 'J', 3, BK_BLUE,   { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 } } },
    { 'L', 3, BK_ORANGE, { { 2, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 } } },
};

/* each cell of the well holds a block colour plus one, so 0 is empty */
uint8_t tet_well[ROWS][COLS];
struct piece tet_cur;
int tet_next_kind;
static int bag[PIECES], bag_left;

int tet_score, tet_lines, tet_level, tet_best;
bool tet_ready, tet_paused, tet_over, tet_show_ghost = true;

uint32_t tet_fall_at;        /* the tick the piece next drops a row on its own */
uint32_t tet_lock_at;        /* the tick a piece on the floor sticks, or 0 while it's in the air */
static int lock_moves;
uint32_t tet_flash_until;    /* full rows flash until this tick, then go */
uint32_t tet_flash_rows;

/* the menus */
int tet_open_menu = -1, tet_hover_item = -1;

struct window tetris_window = {
    .title = "Tetris", .proc = "tetris", .icon = "tetris", .x = 149, .y = 8, .w = 342, .h = 423,
    .draw = tet_draw, .key = tet_key, .click = tet_click, .hover = tet_hover, .tick = tet_tick,
};

/* ---- the pieces ---- */

static uint32_t rng;

static uint32_t next_random(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

/*
 * picks what comes next the fair way: all seven pieces go in a bag, get
 * shaken up, and come out one at a time until the bag's empty, then it's
 * refilled. that way you never wait too long for a long bar.
 */
static int from_bag(void)
{
    if (!bag_left) {
        for (int i = 0; i < PIECES; i++)
            bag[i] = i;
        for (int i = PIECES - 1; i > 0; i--) {
            int j = next_random() % (i + 1);
            int t = bag[i];
            bag[i] = bag[j];
            bag[j] = t;
        }
        bag_left = PIECES;
    }
    return bag[--bag_left];
}

/*
 * whether a piece fits where it is: every cell inside the walls and above the
 * floor, and not on top of a block. cells poking out above the top are fine,
 * since pieces come in from up there.
 */
static bool fits(const struct piece *p)
{
    for (int i = 0; i < 4; i++) {
        int x = p->x + p->cells[i][0], y = p->y + p->cells[i][1];
        if (x < 0 || x >= COLS || y >= ROWS)
            return false;
        if (y >= 0 && tet_well[y][x])
            return false;
    }
    return true;
}

int tet_fall_ticks(void)
{
    /* how many hundredths of a second a row takes, level by level */
    static const uint8_t speed[] = { 80, 72, 63, 55, 47, 38, 30, 22, 13, 10, 8, 8, 8, 7, 7, 7, 5, 5, 5, 3 };
    int i = tet_level - 1;
    if (i >= (int)sizeof(speed))
        i = sizeof(speed) - 1;
    return speed[i] * timer_hz() / 100;
}

/*
 * brings the next piece in at the top, in the middle, and picks the one after
 * it. if it doesn't fit, the well's full and the game is over.
 */
static void spawn(void)
{
    memset(&tet_cur, 0, sizeof(tet_cur));
    tet_cur.kind = tet_next_kind;
    tet_next_kind = from_bag();
    memcpy(tet_cur.cells, tet_shapes[tet_cur.kind].cells, sizeof(tet_cur.cells));
    tet_cur.x = (COLS - tet_shapes[tet_cur.kind].box) / 2;
    tet_cur.y = tet_cur.kind == P_I ? -1 : 0;
    tet_lock_at = 0;
    lock_moves = 0;
    tet_fall_at = timer_ticks() + tet_fall_ticks();
    if (!fits(&tet_cur)) {
        tet_over = true;
        if (tet_score > tet_best)
            tet_best = tet_score;
    }
}

void tet_new_game(void)
{
    memset(tet_well, 0, sizeof(tet_well));
    uint32_t seed[2];
    random_pool(seed, 2);
    rng = (seed[0] ^ timer_ticks() ^ seed[1]) | 1;
    bag_left = 0;
    tet_score = 0;
    tet_lines = 0;
    tet_level = 1;
    tet_paused = false;
    tet_over = false;
    tet_flash_rows = 0;
    tet_next_kind = from_bag();
    spawn();
    tet_ready = true;
}

bool tet_grounded(void)
{
    struct piece p = tet_cur;
    p.y++;
    return !fits(&p);
}

/*
 * a successful move or turn while the piece is sitting on something gives it
 * a little longer before it sticks, so you can still slide it into a gap. but
 * only so many times, or you could keep it up forever.
 */
static void moved(void)
{
    if (tet_lock_at && lock_moves < LOCK_MOVES) {
        lock_moves++;
        tet_lock_at = tet_grounded() ? timer_ticks() + LOCK_TICKS : 0;
    }
}

bool tet_shift(int dx)
{
    struct piece p = tet_cur;
    p.x += dx;
    if (!fits(&p))
        return false;
    tet_cur = p;
    moved();
    return true;
}

/*
 * turns the piece a quarter round inside its box, clockwise or not. if that
 * runs it into a wall or another block, it tries nudging it a cell or two
 * sideways, then one up, before giving up (the o never turns at all, being
 * a square).
 */
bool tet_turn(bool clockwise)
{
    if (tet_cur.kind == P_O)
        return false;
    int n = tet_shapes[tet_cur.kind].box;
    struct piece p = tet_cur;
    for (int i = 0; i < 4; i++) {
        int x = tet_cur.cells[i][0], y = tet_cur.cells[i][1];
        p.cells[i][0] = clockwise ? n - 1 - y : y;
        p.cells[i][1] = clockwise ? x : n - 1 - x;
    }
    static const int8_t kicks[][2] = { { 0, 0 }, { -1, 0 }, { 1, 0 }, { -2, 0 }, { 2, 0 }, { 0, -1 }, { -1, -1 }, { 1, -1 } };
    for (unsigned k = 0; k < sizeof(kicks) / sizeof(kicks[0]); k++) {
        struct piece t = p;
        t.x += kicks[k][0];
        t.y += kicks[k][1];
        if (fits(&t)) {
            tet_cur = t;
            moved();
            return true;
        }
    }
    return false;
}

/*
 * sticks the piece into the well where it is. any rows it filled start
 * flashing, and they get cleared (and the next piece comes in) once that's
 * done. a piece that sticks with part of itself still above the top ends the
 * game.
 */
void tet_lock_piece(void)
{
    bool above = false;
    for (int i = 0; i < 4; i++) {
        int x = tet_cur.x + tet_cur.cells[i][0], y = tet_cur.y + tet_cur.cells[i][1];
        if (y < 0)
            above = true;
        else
            tet_well[y][x] = tet_shapes[tet_cur.kind].color + 1;
    }
    tet_cur.kind = -1;
    if (above) {
        tet_over = true;
        if (tet_score > tet_best)
            tet_best = tet_score;
        return;
    }

    tet_flash_rows = 0;
    for (int y = 0; y < ROWS; y++) {
        bool full = true;
        for (int x = 0; x < COLS && full; x++)
            full = tet_well[y][x] != 0;
        if (full)
            tet_flash_rows |= 1u << y;
    }
    if (tet_flash_rows)
        tet_flash_until = timer_ticks() + FLASH_TICKS;
    else
        spawn();
}

/* takes the flashing rows out, drops everything above them, and scores them */
void tet_clear_rows(void)
{
    static const int points[5] = { 0, 100, 300, 500, 800 };
    int cleared = 0;
    for (int y = 0; y < ROWS; y++) {
        if (!(tet_flash_rows & (1u << y)))
            continue;
        memmove(tet_well[1], tet_well[0], y * COLS);
        memset(tet_well[0], 0, COLS);
        cleared++;
    }
    tet_flash_rows = 0;
    tet_score += points[cleared] * tet_level;
    tet_lines += cleared;
    tet_level = tet_lines / 10 + 1;
    spawn();
}

/* moves the piece down a row, or gets it ready to stick if it can't go */
bool tet_step_down(void)
{
    struct piece p = tet_cur;
    p.y++;
    if (fits(&p)) {
        tet_cur = p;
        tet_lock_at = tet_grounded() ? timer_ticks() + LOCK_TICKS : 0;
        return true;
    }
    if (!tet_lock_at)
        tet_lock_at = timer_ticks() + LOCK_TICKS;
    return false;
}

void tet_hard_drop(void)
{
    for (;;) {
        struct piece p = tet_cur;
        p.y++;
        if (!fits(&p))
            break;
        tet_cur = p;
        tet_score += 2;
    }
    tet_lock_piece();
}

/* where the piece would land if you dropped it now, for the ghost outline */
int tet_landing_y(void)
{
    struct piece p = tet_cur;
    while (1) {
        p.y++;
        if (!fits(&p))
            return p.y - 1;
    }
}

bool tet_playing(void)
{
    return tet_ready && !tet_paused && !tet_over && tet_open_menu < 0 && !tet_flash_rows && tet_cur.kind >= 0;
}
