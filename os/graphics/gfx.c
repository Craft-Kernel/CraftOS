#include <font.h>
#include <gfx.h>
#include <image.h>
#include <sys.h>
#include <stddef.h>

/*
 * graphics. the kernel does the part that needs the hardware: switching the
 * card into 1280x720 and back to text mode, which takes a pile of i/o port
 * writes. it hands us the address of the card's pixel memory, which it has
 * let ring 3 at, so after that we draw everything ourselves, straight into
 * our own back buffer, and copy it across to the screen.
 */

static volatile uint32_t *screen;
static uint32_t back[GFX_WIDTH * GFX_HEIGHT];
static uint8_t font[256 * FONT_H];
static bool font_fetched, active;

bool gfx_active(void)
{
    return active;
}

bool gfx_init(void)
{
    if (active)
        return true;
    uint32_t fb = syscall0(SYS_SCREEN_GRAPHICS);
    if (!fb)
        return false;
    if (!font_fetched) {
        syscall1(SYS_SCREEN_FONT, (uint32_t)font);
        font_fetched = true;
    }
    screen = (volatile uint32_t *)fb;
    active = true;
    return true;
}

void gfx_exit(void)
{
    if (!active)
        return;
    syscall0(SYS_SCREEN_TEXT);
    active = false;
}

/*
 * drawing into the back buffer. everything gets clipped to the current clip
 * rectangle, which is the whole screen unless gfx_clip() made it smaller. the
 * desktop uses that to keep each window's drawing inside its own window.
 *
 * underneath the clip there's a limit, which is normally the whole screen
 * too. when the desktop only needs to redraw one patch, it sets the limit to
 * that patch, and every clip after that gets cut down to fit inside it. so
 * the windows can clip themselves the way they always do, and still nothing
 * outside the patch gets touched.
 */

static int clip_x0, clip_y0, clip_x1 = GFX_WIDTH, clip_y1 = GFX_HEIGHT;
static int lim_x0, lim_y0, lim_x1 = GFX_WIDTH, lim_y1 = GFX_HEIGHT;

void gfx_clip(int x, int y, int w, int h)
{
    clip_x0 = x < lim_x0 ? lim_x0 : x;
    clip_y0 = y < lim_y0 ? lim_y0 : y;
    clip_x1 = x + w > lim_x1 ? lim_x1 : x + w;
    clip_y1 = y + h > lim_y1 ? lim_y1 : y + h;
}

void gfx_unclip(void)
{
    clip_x0 = lim_x0;
    clip_y0 = lim_y0;
    clip_x1 = lim_x1;
    clip_y1 = lim_y1;
}

void gfx_limit(int x, int y, int w, int h)
{
    lim_x0 = x < 0 ? 0 : x;
    lim_y0 = y < 0 ? 0 : y;
    lim_x1 = x + w > GFX_WIDTH ? GFX_WIDTH : x + w;
    lim_y1 = y + h > GFX_HEIGHT ? GFX_HEIGHT : y + h;
    gfx_unclip();
}

void gfx_unlimit(void)
{
    gfx_limit(0, 0, GFX_WIDTH, GFX_HEIGHT);
}

void gfx_fill(int x, int y, int w, int h, uint32_t color)
{
    int x1 = x + w, y1 = y + h;
    if (x < clip_x0) x = clip_x0;
    if (y < clip_y0) y = clip_y0;
    if (x1 > clip_x1) x1 = clip_x1;
    if (y1 > clip_y1) y1 = clip_y1;

    for (int py = y; py < y1; py++) {
        uint32_t *row = back + py * GFX_WIDTH;
        for (int px = x; px < x1; px++)
            row[px] = color;
    }
}

static uint32_t blend(uint32_t under, uint32_t over);

/*
 * like gfx_fill, but the colour carries an alpha in its top byte, so it's
 * mixed over whatever's already there instead of covering it. that's how the
 * glassy taskbar lets the wallpaper show through.
 */
void gfx_fill_alpha(int x, int y, int w, int h, uint32_t argb)
{
    int x1 = x + w, y1 = y + h;
    if (x < clip_x0) x = clip_x0;
    if (y < clip_y0) y = clip_y0;
    if (x1 > clip_x1) x1 = clip_x1;
    if (y1 > clip_y1) y1 = clip_y1;

    for (int py = y; py < y1; py++) {
        uint32_t *row = back + py * GFX_WIDTH;
        for (int px = x; px < x1; px++)
            row[px] = blend(row[px], argb);
    }
}

void gfx_rect(int x, int y, int w, int h, uint32_t color)
{
    gfx_fill(x, y, w, 1, color);
    gfx_fill(x, y + h - 1, w, 1, color);
    gfx_fill(x, y, 1, h, color);
    gfx_fill(x + w - 1, y, 1, h, color);
}

void gfx_char(int x, int y, char c, uint32_t color)
{
    if (x >= clip_x1 || y >= clip_y1 || x + FONT_W <= clip_x0 || y + FONT_H <= clip_y0)
        return;

    const uint8_t *glyph = font + (uint8_t)c * FONT_H;
    for (int gy = 0; gy < FONT_H; gy++) {
        int py = y + gy;
        if (py < clip_y0 || py >= clip_y1)
            continue;
        for (int gx = 0; gx < FONT_W; gx++) {
            int px = x + gx;
            if (px >= clip_x0 && px < clip_x1 && glyph[gy] & (0x80 >> gx))
                back[py * GFX_WIDTH + px] = color;
        }
    }
}

void gfx_textn(int x, int y, const char *s, int max_chars, uint32_t color)
{
    for (int i = 0; s[i] && i < max_chars; i++)
        gfx_char(x + i * FONT_W, y, s[i], color);
}

void gfx_text(int x, int y, const char *s, uint32_t color)
{
    gfx_textn(x, y, s, 1 << 30, color);
}

/*
 * the classic 3d border, two pixels thick. raised has light edges on the top
 * and left and dark ones on the bottom and right, as if a light is shining
 * from the top left; sunken swaps them round.
 */
void gfx_bevel(int x, int y, int w, int h, bool raised)
{
    uint32_t outer_tl = raised ? 0xFFFFFF : 0x808080;
    uint32_t outer_br = raised ? 0x000000 : 0xFFFFFF;
    uint32_t inner_tl = raised ? 0xDFDFDF : 0x000000;
    uint32_t inner_br = raised ? 0x808080 : 0xDFDFDF;

    gfx_fill(x, y, w, 1, outer_tl);
    gfx_fill(x, y, 1, h, outer_tl);
    gfx_fill(x, y + h - 1, w, 1, outer_br);
    gfx_fill(x + w - 1, y, 1, h, outer_br);

    gfx_fill(x + 1, y + 1, w - 2, 1, inner_tl);
    gfx_fill(x + 1, y + 1, 1, h - 2, inner_tl);
    gfx_fill(x + 1, y + h - 2, w - 2, 1, inner_br);
    gfx_fill(x + w - 2, y + 1, 1, h - 2, inner_br);
}

/*
 * pictures. a solid pixel just gets copied, a completely clear one gets
 * skipped, and anything in between is mixed with the pixel underneath by how
 * see-through it is, one colour channel at a time.
 */

static uint32_t blend(uint32_t under, uint32_t over)
{
    uint32_t a = over >> 24;
    if (a == 255)
        return over & 0xFFFFFF;
    if (a == 0)
        return under;
    uint32_t r = ((over >> 16 & 0xFF) * a + (under >> 16 & 0xFF) * (255 - a)) / 255;
    uint32_t g = ((over >> 8 & 0xFF) * a + (under >> 8 & 0xFF) * (255 - a)) / 255;
    uint32_t b = ((over & 0xFF) * a + (under & 0xFF) * (255 - a)) / 255;
    return r << 16 | g << 8 | b;
}

void gfx_blit(int x, int y, const struct image *img)
{
    gfx_blit_scaled(x, y, img->width, img->height, img);
}

/*
 * for every pixel on the screen, this picks the nearest pixel in the picture,
 * so it works for shrinking and stretching alike. at the picture's own size
 * it's just an ordinary copy.
 */
void gfx_blit_scaled(int x, int y, int w, int h, const struct image *img)
{
    if (w <= 0 || h <= 0)
        return;
    int x0 = x < clip_x0 ? clip_x0 : x;
    int y0 = y < clip_y0 ? clip_y0 : y;
    int x1 = x + w > clip_x1 ? clip_x1 : x + w;
    int y1 = y + h > clip_y1 ? clip_y1 : y + h;

    for (int py = y0; py < y1; py++) {
        const uint32_t *src = img->pixels + (py - y) * img->height / h * img->width;
        uint32_t *dst = back + py * GFX_WIDTH;
        for (int px = x0; px < x1; px++)
            dst[px] = blend(dst[px], src[(px - x) * img->width / w]);
    }
}

/*
 * smooth text. each letter is a little grid of coverage values (0 to 255)
 * saying how much of each pixel the letter covers, and that's how much of the
 * text colour gets mixed into the pixel underneath, the same way pictures use
 * their alpha.
 */
int gfx_font_text(const struct font *f, int x, int y, const char *s, int max_w, uint32_t color)
{
    int start = x;
    color &= 0xFFFFFF;
    for (; *s; s++) {
        const struct font_glyph *g = font_glyph(f, *s);
        if (max_w > 0 && x + g->advance - start > max_w)
            break;
        const uint8_t *cov = f->coverage + g->offset;
        int gx0 = x + g->left;
        for (int row = 0; row < f->height; row++) {
            int py = y + row;
            if (py < clip_y0 || py >= clip_y1)
                continue;
            uint32_t *dst = back + py * GFX_WIDTH;
            for (int col = 0; col < g->width; col++) {
                int px = gx0 + col;
                uint8_t a = cov[row * g->width + col];
                if (a && px >= clip_x0 && px < clip_x1)
                    dst[px] = blend(dst[px], (uint32_t)a << 24 | color);
            }
        }
        x += g->advance;
    }
    return x - start;
}

int gfx_font_width(const struct font *f, const char *s)
{
    int w = 0;
    for (; *s; s++)
        w += font_glyph(f, *s)->advance;
    return w;
}

/*
 * the mouse pointers, drawn as black outlines (#) filled with white (.). they
 * go straight onto the real screen and never into the back buffer, so moving
 * the pointer just means repainting the spot it left from the back buffer,
 * and drawing it again somewhere else.
 *
 * the hot spot is the pixel that does the pointing: the tip of the arrow, or
 * the middle of a resize arrow.
 */

struct cursor {
    int w, h, hot_x, hot_y;
    const char *const *rows;
};

static const char *const arrow_rows[] = {
    "#           ",
    "##          ",
    "#.#         ",
    "#..#        ",
    "#...#       ",
    "#....#      ",
    "#.....#     ",
    "#......#    ",
    "#.......#   ",
    "#........#  ",
    "#.........# ",
    "#......#####",
    "#...#..#    ",
    "#..##..#    ",
    "#.# #..#    ",
    "##   #..#   ",
    "#    #..#   ",
    "      #..#  ",
    "      ####  ",
};

static const char *const resize_h_rows[] = {
    "   #       #   ",
    "  ##       ##  ",
    " #.#########.# ",
    "#.............#",
    " #.#########.# ",
    "  ##       ##  ",
    "   #       #   ",
};

static const char *const resize_v_rows[] = {
    "   #   ",
    "  #.#  ",
    " #...# ",
    "###.###",
    "  #.#  ",
    "  #.#  ",
    "  #.#  ",
    "  #.#  ",
    "  #.#  ",
    "  #.#  ",
    "  #.#  ",
    "###.###",
    " #...# ",
    "  #.#  ",
    "   #   ",
};

static const char *const resize_d_rows[] = {
    "#####       ",
    "#...#       ",
    "#..#        ",
    "#.#.#       ",
    "## #.#      ",
    "    #.#     ",
    "     #.#    ",
    "      #.#  #",
    "       #.#.#",
    "        #..#",
    "       #...#",
    "       #####",
};

static const struct cursor cursors[] = {
    [CURSOR_ARROW]    = { 12, 19, 0, 0, arrow_rows },
    [CURSOR_RESIZE_H] = { 15, 7, 7, 3, resize_h_rows },
    [CURSOR_RESIZE_V] = { 7, 15, 3, 7, resize_v_rows },
    [CURSOR_RESIZE_D] = { 12, 12, 6, 6, resize_d_rows },
};

static int cursor_x, cursor_y, cursor_shape;
static int drawn_x, drawn_y, drawn_w, drawn_h;

static void restore_under_cursor(void)
{
    for (int y = drawn_y; y < drawn_y + drawn_h; y++)
        for (int x = drawn_x; x < drawn_x + drawn_w; x++)
            if (x >= 0 && y >= 0 && x < GFX_WIDTH && y < GFX_HEIGHT)
                screen[y * GFX_WIDTH + x] = back[y * GFX_WIDTH + x];
}

static void draw_cursor(void)
{
    const struct cursor *c = &cursors[cursor_shape];
    drawn_x = cursor_x - c->hot_x;
    drawn_y = cursor_y - c->hot_y;
    drawn_w = c->w;
    drawn_h = c->h;

    for (int cy = 0; cy < c->h; cy++) {
        for (int cx = 0; cx < c->w; cx++) {
            int x = drawn_x + cx, y = drawn_y + cy;
            char p = c->rows[cy][cx];
            if (p != ' ' && x >= 0 && y >= 0 && x < GFX_WIDTH && y < GFX_HEIGHT)
                screen[y * GFX_WIDTH + x] = p == '#' ? 0x000000 : 0xFFFFFF;
        }
    }
}

void gfx_move_cursor(int x, int y)
{
    restore_under_cursor();
    cursor_x = x;
    cursor_y = y;
    draw_cursor();
}

void gfx_set_cursor(int shape)
{
    if (shape == cursor_shape)
        return;
    restore_under_cursor();
    cursor_shape = shape;
    draw_cursor();
}

/*
 * copies part of the finished picture to the screen, a row at a time. rep
 * movsl copies four bytes per step, which is far quicker than going pixel by
 * pixel. the pointer goes back on top afterwards, in case the copy went over
 * it.
 */
void gfx_present_rect(int x, int y, int w, int h, int cx, int cy)
{
    int x1 = x + w > GFX_WIDTH ? GFX_WIDTH : x + w;
    int y1 = y + h > GFX_HEIGHT ? GFX_HEIGHT : y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;

    for (int py = y; py < y1 && x < x1; py++) {
        size_t n = x1 - x;
        const uint32_t *src = back + py * GFX_WIDTH + x;
        volatile uint32_t *dst = screen + py * GFX_WIDTH + x;
        __asm__ volatile("rep movsl" : "+D"(dst), "+S"(src), "+c"(n) : : "memory");
    }

    cursor_x = cx;
    cursor_y = cy;
    draw_cursor();
}

/* the whole screen, all 3.6 mb of it. */
void gfx_present(int cx, int cy)
{
    gfx_present_rect(0, 0, GFX_WIDTH, GFX_HEIGHT, cx, cy);
}
