#include "calc.h"

/*
 * the fixed-point numbers the calculator works in, and turning them into
 * text.
 */

/*
 * long division in binary, shifting and subtracting one bit at a time, for
 * the spots where gcc would otherwise want libgcc.
 */
static uint64_t udiv(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    for (int i = 63; i >= 0; i--) {
        r = r << 1 | (n >> i & 1);
        if (r >= d) {
            r -= d;
            q |= 1ull << i;
        }
    }
    if (rem)
        *rem = r;
    return q;
}

bool calc_error;

/* anything that won't fit on the display turns into an error. */
static struct num checked(bool neg, uint64_t mag)
{
    if (mag >= LIMIT) {
        calc_error = true;
        mag = 0;
    }
    return (struct num){ neg && mag != 0, mag };
}

struct num calc_add(struct num a, struct num b)
{
    if (a.neg == b.neg)
        return checked(a.neg, a.mag + b.mag);
    if (a.mag >= b.mag)
        return checked(a.neg, a.mag - b.mag);
    return checked(b.neg, b.mag - a.mag);
}

/*
 * a * b / scale without needing a 128-bit answer: split both into whole
 * numbers and millionths, so every piece multiplied together stays inside 64
 * bits.
 */
struct num calc_mul(struct num a, struct num b)
{
    uint64_t al, bl;
    uint64_t ah = udiv(a.mag, SCALE, &al), bh = udiv(b.mag, SCALE, &bl);
    if (ah && b.mag > udiv(LIMIT, ah, 0))
        return checked(false, LIMIT);
    uint64_t r = ah * b.mag + al * bh + udiv(al * bl, SCALE, 0);
    return checked(a.neg != b.neg, r);
}

/*
 * long division: the whole part first, then the six decimal places one digit
 * at a time.
 */
struct num calc_divide(struct num a, struct num b)
{
    if (b.mag == 0)
        return checked(false, LIMIT);
    uint64_t r;
    uint64_t q = udiv(a.mag, b.mag, &r);
    if (q >= LIMIT / SCALE)
        return checked(false, LIMIT);
    uint64_t mag = q;
    for (int i = 0; i < FRAC_DIGITS; i++) {
        uint64_t digit = udiv(r * 10, b.mag, &r);
        mag = mag * 10 + digit;
    }
    return checked(a.neg != b.neg, mag);
}

/* text like "-1234.5", with any zeros at the end after the point dropped. */
void calc_format(struct num n, char *out)
{
    uint64_t frac;
    uint64_t whole = udiv(n.mag, SCALE, &frac);
    char digits[24];
    int len = 0;
    do {
        uint64_t d;
        whole = udiv(whole, 10, &d);
        digits[len++] = '0' + (char)d;
    } while (whole);

    char *p = out;
    if (n.neg)
        *p++ = '-';
    while (len)
        *p++ = digits[--len];
    if (frac) {
        *p++ = '.';
        char f[FRAC_DIGITS];
        for (int i = FRAC_DIGITS - 1; i >= 0; i--) {
            uint64_t d;
            frac = udiv(frac, 10, &d);
            f[i] = '0' + (char)d;
        }
        int last = FRAC_DIGITS;
        while (f[last - 1] == '0')
            last--;
        for (int i = 0; i < last; i++)
            *p++ = f[i];
    }
    *p = 0;
}

struct num calc_parse(const char *s)
{
    struct num n = { false, 0 };
    if (*s == '-') {
        n.neg = true;
        s++;
    }
    uint64_t whole = 0, frac = 0, place = SCALE;
    for (; *s && *s != '.'; s++)
        whole = whole * 10 + (uint64_t)(*s - '0');
    if (*s == '.')
        for (s++; *s && place > 1; s++) {
            place = udiv(place, 10, 0);
            frac += (uint64_t)(*s - '0') * place;
        }
    return checked(n.neg, whole * SCALE + frac);
}
