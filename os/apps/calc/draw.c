#include "calc.h"

/*
 * drawing the keypad and the lcd display.
 */

const struct keys_entry calc_keys[20] = {
    { 'C', "C", K_FUNC }, { '<', 0, K_FUNC }, { '%', "%", K_FUNC }, { '/', 0, K_OP },
    { '7', "7", K_DIGIT }, { '8', "8", K_DIGIT }, { '9', "9", K_DIGIT }, { '*', 0, K_OP },
    { '4', "4", K_DIGIT }, { '5', "5", K_DIGIT }, { '6', "6", K_DIGIT }, { '-', 0, K_OP },
    { '1', "1", K_DIGIT }, { '2', "2", K_DIGIT }, { '3', "3", K_DIGIT }, { '+', 0, K_OP },
    { '~', "+/-", K_FUNC }, { '0', "0", K_DIGIT }, { '.', ".", K_DIGIT }, { '=', 0, K_EQUALS },
};

void calc_key_rect(int i, int *x, int *y)
{
    *x = PAD + i % 4 * (KEY_W + GAP);
    *y = KEYS_Y + i / 4 * (KEY_H + GAP);
}

/*
 * a rounded gloss: a light top half, a darker bottom half, and a one pixel
 * edge.
 */
static void key_face(int x, int y, uint32_t top0, uint32_t top1, uint32_t bot0, uint32_t bot1, uint32_t edge)
{
    for (int row = 0; row < KEY_H; row++) {
        int in = row == 0 || row == KEY_H - 1 ? 3 : row == 1 || row == KEY_H - 2 ? 1 : 0;
        int half = KEY_H / 2;
        uint32_t c = row < half ? ui_mix(top0, top1, row, half - 1) : ui_mix(bot0, bot1, row - half, KEY_H - half - 1);
        gfx_fill(x + in, y + row, KEY_W - in * 2, 1, c);
    }
    gfx_fill(x + 3, y, KEY_W - 6, 1, edge);
    gfx_fill(x + 3, y + KEY_H - 1, KEY_W - 6, 1, edge);
    gfx_fill(x, y + 3, 1, KEY_H - 6, edge);
    gfx_fill(x + KEY_W - 1, y + 3, 1, KEY_H - 6, edge);
    gfx_fill(x + 1, y + 1, 2, 1, edge);
    gfx_fill(x + 1, y + 2, 1, 1, edge);
    gfx_fill(x + KEY_W - 3, y + 1, 2, 1, edge);
    gfx_fill(x + KEY_W - 2, y + 2, 1, 1, edge);
    gfx_fill(x + 1, y + KEY_H - 2, 2, 1, edge);
    gfx_fill(x + 1, y + KEY_H - 3, 1, 1, edge);
    gfx_fill(x + KEY_W - 3, y + KEY_H - 2, 2, 1, edge);
    gfx_fill(x + KEY_W - 2, y + KEY_H - 3, 1, 1, edge);
}

/*
 * the operator symbols and the backspace arrow are drawn by hand, since the
 * desktop's font only has ascii.
 */
static void key_symbol(char code, int cx, int cy, uint32_t color)
{
    switch (code) {
    case '+':
        gfx_fill(cx - 6, cy - 1, 13, 3, color);
        gfx_fill(cx - 1, cy - 6, 3, 13, color);
        break;
    case '-':
        gfx_fill(cx - 6, cy - 1, 13, 3, color);
        break;
    case '*':
        for (int i = -5; i <= 5; i++) {
            gfx_fill(cx + i - 1, cy + i, 3, 1, color);
            gfx_fill(cx - i - 1, cy + i, 3, 1, color);
        }
        break;
    case '/':
        gfx_fill(cx - 6, cy - 1, 13, 3, color);
        gfx_fill(cx - 1, cy - 6, 3, 3, color);
        gfx_fill(cx - 1, cy + 4, 3, 3, color);
        break;
    case '=':
        gfx_fill(cx - 6, cy - 4, 13, 3, color);
        gfx_fill(cx - 6, cy + 2, 13, 3, color);
        break;
    case '<':
        /* a tag pointing left with an x cut out of it */
        for (int row = -6; row <= 6; row++) {
            int tip = row < 0 ? -row : row;
            gfx_fill(cx - 9 + tip, cy + row, 17 - tip, 1, color);
        }
        for (int i = -3; i <= 3; i++) {
            gfx_fill(cx + 1 + i, cy + i, 2, 1, C_WHITE);
            gfx_fill(cx + 1 - i, cy + i, 2, 1, C_WHITE);
        }
        break;
    }
}

/*
 * draws one key, coloured by what kind of key it is (number, function,
 * operator or equals), and darker while it's pressed. then the label or
 * symbol goes on top, shifted down a pixel when pressed so it looks pushed
 * in.
 */
static void draw_key(int i, int ox, int oy)
{
    int x, y;
    calc_key_rect(i, &x, &y);
    x += ox;
    y += oy;
    bool down = i == calc_pressed;

    uint32_t ink;
    switch (calc_keys[i].kind) {
    case K_DIGIT:
        if (down)
            key_face(x, y, 0xC9CCC8, 0xD6D8D4, 0xCDD0CB, 0xDADCD8, 0x141715);
        else
            key_face(x, y, 0xFFFFFF, 0xF0F0EC, 0xE2E3DE, 0xD2D4CE, 0x141715);
        ink = 0x1F2421;
        break;
    case K_FUNC:
        if (down)
            key_face(x, y, 0x7E8581, 0x878E8A, 0x7C837F, 0x8A918D, 0x141715);
        else
            key_face(x, y, 0xC9CFCB, 0xAEB5B1, 0x9AA29D, 0x8C948F, 0x141715);
        ink = 0x1F2421;
        break;
    case K_OP:
        if (down)
            key_face(x, y, 0x1E4FA8, 0x2357B5, 0x1A49A0, 0x2052AE, 0x0A1F5C);
        else
            key_face(x, y, 0xA9C8F5, 0x5C8FE0, 0x2A62C8, 0x3A73D6, 0x0A1F5C);
        ink = C_WHITE;
        break;
    default:
        if (down)
            key_face(x, y, 0x123A80, 0x16428C, 0x103878, 0x154088, 0x061445);
        else
            key_face(x, y, 0x7FA8EA, 0x3468C8, 0x1B4BA6, 0x2558B8, 0x061445);
        ink = C_WHITE;
        break;
    }

    int cx = x + KEY_W / 2, cy = y + KEY_H / 2 + down;
    if (calc_keys[i].label) {
        int w = ui_text_width(calc_keys[i].label, true);
        ui_text_bold(cx - w / 2, cy - 8, calc_keys[i].label, ink);
    } else {
        key_symbol(calc_keys[i].code, cx, cy, ink);
    }
}

/* ---- the lcd ---- */

/*
 * seven segment digits. bit 0 is the top bar, then it goes round clockwise
 * (top right, bottom right, bottom, bottom left, top left), and bit 6 is the
 * middle bar. segments that aren't lit still get drawn faintly, just like a
 * real lcd.
 */
#define SEG_W   12
#define SEG_H   26
#define SEG_T   3
#define CELL_W  15
#define DOT_W   5

static uint8_t segments(char c)
{
    static const uint8_t digit[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    if (c >= '0' && c <= '9')
        return digit[c - '0'];
    switch (c) {
    case '-': return 0x40;
    case 'E': return 0x79;
    case 'r': return 0x50;
    case 'o': return 0x5C;
    }
    return 0;
}

static void seg_h(int x, int y, uint32_t color)
{
    gfx_fill(x + 2, y, SEG_W - 4, 1, color);
    gfx_fill(x + 1, y + 1, SEG_W - 2, 1, color);
    gfx_fill(x + 2, y + 2, SEG_W - 4, 1, color);
}

static void seg_v(int x, int y, int len, uint32_t color)
{
    gfx_fill(x + 1, y, 1, len, color);
    gfx_fill(x, y + 1, 3, len - 2, color);
    gfx_fill(x + 1, y + 1, 1, len - 2, color);
}

static void draw_segments(int x, int y, uint8_t on, uint32_t lit, uint32_t ghost)
{
    int half = SEG_H / 2;
    uint32_t c;
    c = on & 0x01 ? lit : ghost; seg_h(x, y, c);
    c = on & 0x02 ? lit : ghost; seg_v(x + SEG_W - SEG_T, y + 2, half - 3, c);
    c = on & 0x04 ? lit : ghost; seg_v(x + SEG_W - SEG_T, y + half + 1, half - 3, c);
    c = on & 0x08 ? lit : ghost; seg_h(x, y + SEG_H - SEG_T, c);
    c = on & 0x10 ? lit : ghost; seg_v(x, y + half + 1, half - 3, c);
    c = on & 0x20 ? lit : ghost; seg_v(x, y + 2, half - 3, c);
    c = on & 0x40 ? lit : ghost; seg_h(x, y + half - 1, c);
}

/*
 * the text on show, lined up on the right in 12 cells. a dot shares a cell
 * with the digit before it.
 */
static void draw_lcd_text(const char *s, int right, int y)
{
    const uint32_t lit = 0x1B2E1C, ghost = 0xA9CC96;
    int cells = 0;
    bool dot = false;
    for (const char *p = s; *p; p++) {
        cells += *p != '.';
        dot |= *p == '.';
    }

    /*
     * a dot gets a few pixels of its own, borrowed from the spare room on the
     * left
     */
    int slots = INT_DIGITS + 1;
    int x = right - slots * CELL_W - (dot ? DOT_W : 0);

    /* every unused cell shows a faint 8, the way real lcds do */
    for (int i = dot; i < slots - cells; i++)    /* with a dot, the first one would run into the bezel */
        draw_segments(x + i * CELL_W, y, 0, lit, ghost);
    x += (slots - cells) * CELL_W;

    for (const char *p = s; *p; p++) {
        if (*p == '.') {
            gfx_fill(x, y + SEG_H - 3, 3, 3, lit);
            x += DOT_W;
            continue;
        }
        draw_segments(x, y, segments(*p), lit, ghost);
        x += CELL_W;
    }
}

static const char *op_name(char op)
{
    switch (op) {
    case '+': return "+";
    case '-': return "-";
    case '*': return "x";
    case '/': return "/";
    }
    return "";
}

/*
 * draws the display: a dark bezel around green glass, the little line along
 * the top with the running total and the operator waiting on it, and the big
 * seven segment number.
 */
static void draw_lcd(int x, int y, int w)
{
    /* a dark bezel, then the green glass, lit a little brighter at the top */
    gfx_fill(x + 2, y, w - 4, LCD_H, 0x101311);
    gfx_fill(x, y + 2, w, LCD_H - 4, 0x101311);
    gfx_fill(x + 1, y + 1, w - 2, LCD_H - 2, 0x101311);
    for (int row = 3; row < LCD_H - 3; row++)
        gfx_fill(x + 3, y + row, w - 6, 1, ui_mix(0xD3EDBE, 0xA8D191, row - 3, LCD_H - 7));
    gfx_fill(x + 3, y + 3, w - 6, 1, 0x86AE72);

    /*
     * the little line along the top: the total, and the operator waiting on
     * it
     */
    char small[40] = "";
    if (calc_pending && !calc_error) {
        calc_format(calc_acc, small);
        calc_append(small, sizeof(small), " ");
        calc_append(small, sizeof(small), op_name(calc_pending));
    }
    int sw = ui_text_width(small, false);
    ui_text(x + w - 9 - sw, y + 5, small, 0x2F4A2F);

    char text[32];
    if (calc_error)
        strlcpy(text, "Error", sizeof(text));   /* spelled out in segments, letter by letter */
    else if (calc_entering)
        strlcpy(text, calc_entry, sizeof(text));
    else
        calc_format(calc_acc, text);
    draw_lcd_text(text, x + w - 8, y + LCD_H - SEG_H - 8);
}

void calc_draw(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win;
    /* the dark body, like the icon */
    for (int row = 0; row < ch; row++)
        gfx_fill(cx, cy + row, cw, 1, ui_mix(0x464C48, 0x262A28, row, ch - 1));
    draw_lcd(cx + PAD, cy + PAD, cw - PAD * 2);
    for (int i = 0; i < 20; i++)
        draw_key(i, cx, cy);
}
