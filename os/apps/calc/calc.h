#pragma once

#include <apps.h>
#include <cpu.h>
#include <gfx.h>
#include <string.h>

/*
 * the calculator. its icon is the blue calculator tile (craft assets,
 * app-icons/calc-tile.png), and the keys are styled to match it: glossy blue
 * operators and equals, light number keys and grey function keys, all on a
 * dark body with a green lcd showing seven segment digits.
 *
 * it works like a desk calculator: type a number, an operator, another
 * number, then = (or another operator, which works out what's waiting first).
 * pressing = again repeats the last thing it did. the keyboard works too: the
 * digits, the dot, + - * /, enter or = for equals, backspace, and escape or c
 * to clear.
 *
 * the kernel is built without floating point, and 32-bit x86 has no 64-bit
 * divide that gcc can use here without libgcc, so numbers are fixed point: a
 * 64-bit count of millionths, with the sign kept separately, and dividing is
 * done by hand further down. that gives 12 digits before the point and 6
 * after. anything bigger, or dividing by zero, shows error.
 */

#define SCALE     1000000ull
#define LIMIT     (1000000000000ull * SCALE)   /* the first number too big to show */
#define INT_DIGITS 12
#define FRAC_DIGITS 6

#define PAD      9
#define LCD_H    58
#define KEY_W    48
#define KEY_H    36
#define GAP      6
#define KEYS_Y   (PAD + LCD_H + 10)

struct num {
    bool neg;
    uint64_t mag;   /* in millionths */
};

enum { K_DIGIT, K_FUNC, K_OP, K_EQUALS };

struct keys_entry {
    char code;
    const char *label;
    int kind;
};

/* calc.c */
extern struct num calc_acc;
extern char calc_entry[24];
extern bool calc_entering;
extern char calc_pending, calc_last_op;
extern int calc_pressed;
void calc_append(char *dst, size_t size, const char *s);
void calc_press(char c);

/* numbers.c */
extern bool calc_error;
struct num calc_add(struct num a, struct num b);
struct num calc_mul(struct num a, struct num b);
struct num calc_divide(struct num a, struct num b);
void calc_format(struct num n, char *out);
struct num calc_parse(const char *s);

/* draw.c */
extern const struct keys_entry calc_keys[20];
void calc_key_rect(int i, int *x, int *y);
void calc_draw(struct window *win, int cx, int cy, int cw, int ch);

/* input.c */
bool calc_click(struct window *win, int x, int y, bool double_click);
bool calc_release(struct window *win);
bool calc_key(struct window *win, char c);
