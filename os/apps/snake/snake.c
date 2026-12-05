#include "snake.h"

/*
 * the game itself: the snake, the apple, steering and moving a step at a time.
 */

#define APPLE_POINTS 10
#define SLOWEST      18     /* hundredths of a second a step takes at the start */
#define FASTEST      7      /* and the quickest it ever gets */
#define SPEED_EVERY  3      /* how many apples it takes to speed up */

/* the snake, head first */
struct cell snk_body[MAX_LEN];
struct cell snk_apple;
int snk_len, snk_score, snk_best;

int snk_heading;             /* which way the snake last moved */
static int turns[TURNS_MAX]; /* the turns waiting for their step */
static int turn_count;

bool snk_ready, snk_waiting, snk_paused, snk_over, snk_won;
uint32_t snk_step_at;        /* the tick the snake next moves */

/* the menus */
int snk_open_menu = -1, snk_hover_item = -1;

struct window snake_window = {
    .title = "Snake", .proc = "snake", .icon = "snake", .x = 320, .y = 110, .w = 640, .h = 459,
    .draw = snk_draw, .key = snk_key, .click = snk_click, .hover = snk_hover, .tick = snk_tick,
};

static uint32_t rng;

static uint32_t next_random(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

static bool on_snake(int x, int y, int len)
{
    for (int i = 0; i < len; i++)
        if (snk_body[i].x == x && snk_body[i].y == y)
            return true;
    return false;
}

/*
 * puts the apple on a free cell, every one as likely as the next. it counts
 * the free cells and picks one by number rather than guessing until it finds
 * a gap, since a long snake leaves hardly any. no free cells means the snake
 * fills the whole field, and that's the game won.
 */
static void place_apple(void)
{
    int free = MAX_LEN - snk_len;
    if (free <= 0) {
        snk_won = true;
        snk_over = true;
        return;
    }
    int pick = next_random() % free;
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            if (on_snake(x, y, snk_len))
                continue;
            if (!pick--) {
                snk_apple.x = x;
                snk_apple.y = y;
                return;
            }
        }
    }
}

int snk_step_ticks(void)
{
    int eaten = snk_len - START_LEN, speed = SLOWEST - eaten / SPEED_EVERY;
    if (speed < FASTEST)
        speed = FASTEST;
    return speed * timer_hz() / 100;
}

void snk_new_game(void)
{
    uint32_t seed[2];
    random_pool(seed, 2);
    rng = (seed[0] ^ timer_ticks() ^ seed[1]) | 1;
    snk_len = START_LEN;
    for (int i = 0; i < snk_len; i++) {
        snk_body[i].x = COLS / 4 - i + 1;
        snk_body[i].y = ROWS * 2 / 3;      /* below the banner, so you can see where you are */
    }
    snk_heading = EAST;
    turn_count = 0;
    snk_score = 0;
    snk_waiting = true;
    snk_paused = false;
    snk_over = false;
    snk_won = false;
    place_apple();
    snk_ready = true;
}

/*
 * takes a turn from the keyboard. they queue up, so two quick presses between
 * steps (up then left, to double back) both count. each one's checked against
 * the turn before it: going the way you already are does nothing, and neither
 * does doubling straight back, which would only bite your own neck.
 */
void snk_steer(int heading)
{
    int last = turn_count ? turns[turn_count - 1] : snk_heading;
    if (heading == last || heading == (last + 2) % 4 || turn_count == TURNS_MAX)
        return;
    turns[turn_count++] = heading;
}

static void game_over(void)
{
    snk_over = true;
    if (snk_score > snk_best)
        snk_best = snk_score;
}

/*
 * moves the snake on a cell: the head goes forward and everything else
 * follows, with the tail staying put when there's an apple to grow on. the
 * tail's own cell is fair game to move into, since it's leaving as you arrive.
 */
void snk_step(void)
{
    if (turn_count) {
        snk_heading = turns[0];
        turn_count--;
        memmove(turns, turns + 1, turn_count * sizeof(turns[0]));
    }
    static const int8_t moves[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
    int x = snk_body[0].x + moves[snk_heading][0], y = snk_body[0].y + moves[snk_heading][1];
    bool ate = x == snk_apple.x && y == snk_apple.y;

    if (x < 0 || x >= COLS || y < 0 || y >= ROWS || on_snake(x, y, ate ? snk_len : snk_len - 1)) {
        game_over();
        return;
    }

    if (ate)
        snk_len++;
    memmove(snk_body + 1, snk_body, (snk_len - 1) * sizeof(snk_body[0]));
    snk_body[0].x = x;
    snk_body[0].y = y;
    if (ate) {
        snk_score += APPLE_POINTS;
        place_apple();
        if (snk_won)
            game_over();
    }
}

bool snk_playing(void)
{
    return snk_ready && !snk_waiting && !snk_paused && !snk_over && snk_open_menu < 0;
}
