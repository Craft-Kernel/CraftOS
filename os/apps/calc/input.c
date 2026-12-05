#include "calc.h"

/*
 * the mouse and keyboard.
 */

/* ---- input ---- */

bool calc_click(struct window *win, int x, int y, bool double_click)
{
    (void)win;
    (void)double_click;
    for (int i = 0; i < 20; i++) {
        int kx, ky;
        calc_key_rect(i, &kx, &ky);
        if (x >= kx && y >= ky && x < kx + KEY_W && y < ky + KEY_H) {
            calc_pressed = i;
            calc_press(calc_keys[i].code);
            return true;
        }
    }
    return false;
}

bool calc_release(struct window *win)
{
    (void)win;
    bool was = calc_pressed >= 0;
    calc_pressed = -1;
    return was;
}

bool calc_key(struct window *win, char c)
{
    (void)win;
    if (c == '\n' || c == '=')
        c = '=';
    else if (c == '\b')
        c = '<';
    else if (c == 27 || c == 'c' || c == 'C')
        c = 'C';
    else if (c == 'x' || c == 'X')
        c = '*';
    else if (!((c >= '0' && c <= '9') || c == '.' || c == '+' || c == '-' || c == '*' || c == '/' || c == '%'))
        return false;
    calc_press(c);
    return true;
}
