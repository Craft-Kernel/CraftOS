#include "calc.h"

/*
 * the calculator itself: the window, what's on the display, and what each
 * key does to it.
 */

#define BODY_W   (PAD * 2 + KEY_W * 4 + GAP * 3)
#define BODY_H   (KEYS_Y + KEY_H * 5 + GAP * 4 + PAD)

struct window calc_window = {
    .title = "Calculator", .proc = "calc", .icon = "calc", .x = 380, .y = 50,
    .w = BODY_W + 8, .h = BODY_H + TITLE_H + 7,
    .draw = calc_draw, .key = calc_key, .click = calc_click, .release = calc_release,
};

/* ---- the calculator ---- */

/*
 * acc is the running total. while you're typing a number, it lives in entry
 * as text, so the display shows exactly what you typed (a dot on the end,
 * zeros after it). pending is the operator waiting for its second number, and
 * last_op and last_arg are what = repeats.
 */
struct num calc_acc;
char calc_entry[24] = "0";
bool calc_entering;
char calc_pending, calc_last_op;
static struct num last_arg;
int calc_pressed = -1;

/* adds s onto the end of dst, never going past size. */
void calc_append(char *dst, size_t size, const char *s)
{
    size_t len = strlen(dst);
    if (len < size)
        strlcpy(dst + len, s, size - len);
}

static struct num current(void)
{
    return calc_entering ? calc_parse(calc_entry) : calc_acc;
}

static struct num apply(struct num a, char op, struct num b)
{
    switch (op) {
    case '+': return calc_add(a, b);
    case '-': b.neg = !b.neg && b.mag; return calc_add(a, b);
    case '*': return calc_mul(a, b);
    case '/': return calc_divide(a, b);
    }
    return b;
}

static void clear_all(void)
{
    calc_acc = (struct num){ false, 0 };
    strlcpy(calc_entry, "0", sizeof(calc_entry));
    calc_entering = false;
    calc_pending = calc_last_op = 0;
    calc_error = false;
}

static int entry_digits(void)
{
    int count = 0;
    for (const char *s = calc_entry; *s; s++)
        count += *s >= '0' && *s <= '9';
    return count;
}

static void type_digit(char c)
{
    if (!calc_entering) {
        strlcpy(calc_entry, "0", sizeof(calc_entry));
        calc_entering = true;
    }
    char *dot = strchr(calc_entry, '.');
    if (dot ? (int)strlen(dot + 1) >= FRAC_DIGITS : entry_digits() >= INT_DIGITS)
        return;

    /* a lone zero gets replaced instead of added to */
    int len = strlen(calc_entry);
    bool lone_zero = (len == 1 && calc_entry[0] == '0') || (len == 2 && calc_entry[0] == '-' && calc_entry[1] == '0');
    if (lone_zero)
        calc_entry[len - 1] = c;
    else {
        calc_entry[len] = c;
        calc_entry[len + 1] = 0;
    }
}

static void type_dot(void)
{
    if (!calc_entering) {
        strlcpy(calc_entry, "0", sizeof(calc_entry));
        calc_entering = true;
    }
    if (!strchr(calc_entry, '.'))
        calc_append(calc_entry, sizeof(calc_entry), ".");
}

static void backspace(void)
{
    if (!calc_entering)
        return;
    int len = strlen(calc_entry);
    calc_entry[--len] = 0;
    if (len == 0 || (len == 1 && calc_entry[0] == '-'))
        strlcpy(calc_entry, "0", sizeof(calc_entry));
}

static void negate(void)
{
    if (calc_entering) {
        if (calc_entry[0] == '-')
            memmove(calc_entry, calc_entry + 1, strlen(calc_entry));
        else if (strcmp(calc_entry, "0") != 0) {
            memmove(calc_entry + 1, calc_entry, strlen(calc_entry) + 1);
            calc_entry[0] = '-';
        }
    } else if (calc_acc.mag) {
        calc_acc.neg = !calc_acc.neg;
    }
}

/* percent turns the number on show into hundredths. */
static void percent(void)
{
    struct num n = calc_divide(current(), (struct num){ false, 100 * SCALE });
    if (calc_pending) {
        /*
         * keep the total, and put the percentage up as the number being typed
         */
        calc_format(n, calc_entry);
        calc_entering = true;
    } else {
        calc_acc = n;
        calc_entering = false;
    }
}

static void operator(char op)
{
    if (calc_pending && calc_entering)
        calc_acc = apply(calc_acc, calc_pending, calc_parse(calc_entry));
    else if (!calc_pending)
        calc_acc = current();
    calc_pending = op;
    calc_entering = false;
}

static void equals(void)
{
    if (calc_pending) {
        last_arg = current();
        calc_last_op = calc_pending;
        calc_acc = apply(calc_acc, calc_pending, last_arg);
        calc_pending = 0;
    } else if (calc_last_op) {
        calc_acc = apply(current(), calc_last_op, last_arg);
    } else {
        calc_acc = current();
    }
    calc_entering = false;
}

/* everything goes through here, the keys on screen and the keyboard alike. */
void calc_press(char c)
{
    if (calc_error && c != 'C')
        return;
    if (c >= '0' && c <= '9')
        type_digit(c);
    else if (c == '.')
        type_dot();
    else if (c == '+' || c == '-' || c == '*' || c == '/')
        operator(c);
    else if (c == '=')
        equals();
    else if (c == 'C')
        clear_all();
    else if (c == '<')
        backspace();
    else if (c == '~')
        negate();
    else if (c == '%')
        percent();
}
