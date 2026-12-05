#include "mines.h"

/*
 * the game itself: the window, laying the mines, opening squares and flags.
 */

const struct levels_entry mines_levels[] = {
    { "Beginner", 9, 9, 10, 2, 84 },
    { "Intermediate", 16, 16, 40, 90, 104 },
};

int mines_level;
int mines_cols, mines_rows, mines_mine_count;

bool mines_mine[MAX_COLS * MAX_ROWS];
bool mines_open[MAX_COLS * MAX_ROWS];
bool mines_flag[MAX_COLS * MAX_ROWS];
uint8_t mines_near[MAX_COLS * MAX_ROWS];

int mines_state, mines_flags_placed, mines_opened;
bool mines_laid;
int mines_boom = -1;
static uint32_t start_tick, end_tick;
static bool timing;

struct window mines_window = {
    .title = "Minesweeper", .proc = "mines", .icon = "mines", .x = 220, .y = 60, .w = 208, .h = 247,
    .draw = mines_draw, .click = mines_click, .right_click = mines_right_click,
};

/*
 * a small xorshift random number generator, seeded from the clock when the
 * mines get laid.
 */
static uint32_t rng_state = 2463534242u;

static uint32_t random(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* ---- the game ---- */

static int content_w(void)
{
    int grid = mines_cols * CELL + 12;
    return grid > 200 ? grid : 200;
}

int mines_grid_x(void)
{
    return (content_w() - mines_cols * CELL) / 2;
}

/* starting a game also resizes the window to fit the board. */
void mines_new_game(int lvl)
{
    mines_level = lvl;
    mines_cols = mines_levels[lvl].cols;
    mines_rows = mines_levels[lvl].rows;
    mines_mine_count = mines_levels[lvl].mines;
    memset(mines_mine, 0, sizeof(mines_mine));
    memset(mines_open, 0, sizeof(mines_open));
    memset(mines_flag, 0, sizeof(mines_flag));
    memset(mines_near, 0, sizeof(mines_near));
    mines_state = PLAYING;
    mines_flags_placed = mines_opened = 0;
    mines_laid = timing = false;
    mines_boom = -1;

    mines_window.w = content_w() + 8;
    mines_window.h = GRID_Y + mines_rows * CELL + 8 + 29;
}

static bool neighbour(int i, int d, int *out)
{
    int x = i % mines_cols + d % 3 - 1, y = i / mines_cols + d / 3 - 1;
    if (d == 4 || x < 0 || y < 0 || x >= mines_cols || y >= mines_rows)
        return false;
    *out = y * mines_cols + x;
    return true;
}

/*
 * lays the mines anywhere except the first square you clicked and the squares
 * around it.
 */
void mines_lay_mines(int safe)
{
    rng_state ^= timer_ticks() * 2654435761u + 1;
    int sx = safe % mines_cols, sy = safe / mines_cols;
    for (int placed = 0; placed < mines_mine_count;) {
        int i = random() % (mines_cols * mines_rows);
        int dx = i % mines_cols - sx, dy = i / mines_cols - sy;
        if (mines_mine[i] || (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1))
            continue;
        mines_mine[i] = true;
        placed++;
    }
    for (int i = 0; i < mines_cols * mines_rows; i++) {
        int n;
        for (int d = 0; d < 9; d++)
            if (neighbour(i, d, &n) && mines_mine[n])
                mines_near[i]++;
    }
    mines_laid = true;
    timing = true;
    start_tick = timer_ticks();
}

uint32_t mines_elapsed(void)
{
    if (!mines_laid)
        return 0;
    uint32_t end = timing ? timer_ticks() : end_tick;
    return (end - start_tick) / timer_hz();
}

static void finish(int how)
{
    mines_state = how;
    timing = false;
    end_tick = timer_ticks();
    char msg[96];
    if (how == WON) {
        for (int i = 0; i < mines_cols * mines_rows; i++)
            if (mines_mine[i])
                mines_flag[i] = true;
        mines_flags_placed = mines_mine_count;
        ksnprintf(msg, sizeof(msg), "You cleared the field in %u seconds!", mines_elapsed());
        gui_message(ICON_INFO, "Minesweeper", msg);
    } else {
        gui_message(ICON_FAIL, "Minesweeper", "Boom! That one was a mine. Click the face to try again.");
    }
}

/*
 * uncovers a square. one with no mines around it opens its neighbours too,
 * and that can spread a long way, so it keeps a list of squares still to do
 * instead of calling itself over and over.
 */
void mines_uncover(int start)
{
    if (mines_open[start] || mines_flag[start])
        return;
    if (mines_mine[start]) {
        mines_open[start] = true;
        mines_boom = start;
        finish(LOST);
        return;
    }

    static int stack[MAX_COLS * MAX_ROWS];
    int top = 0;
    stack[top++] = start;
    mines_open[start] = true;
    mines_opened++;
    while (top) {
        int i = stack[--top], n;
        if (mines_near[i])
            continue;
        for (int d = 0; d < 9; d++) {
            if (neighbour(i, d, &n) && !mines_open[n] && !mines_flag[n] && !mines_mine[n]) {
                mines_open[n] = true;
                mines_opened++;
                stack[top++] = n;
            }
        }
    }
    if (mines_opened == mines_cols * mines_rows - mines_mine_count)
        finish(WON);
}

/*
 * a number with exactly that many flags around it uncovers the rest of its
 * neighbours.
 */
void mines_chord(int i)
{
    int n, flagged = 0;
    for (int d = 0; d < 9; d++)
        if (neighbour(i, d, &n) && mines_flag[n])
            flagged++;
    if (flagged != mines_near[i])
        return;
    for (int d = 0; d < 9 && mines_state == PLAYING; d++)
        if (neighbour(i, d, &n) && !mines_open[n] && !mines_flag[n])
            mines_uncover(n);
}
