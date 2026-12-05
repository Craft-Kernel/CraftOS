#include "paint.h"

/*
 * opening pictures and exporting the painting as a .cimg.
 */

/* ---- open and export ---- */

static int home_folder(void)
{
    int home = fs_resolve(FS_ROOT, FS_HOME);
    return home >= 0 ? home : FS_ROOT;
}

/*
 * a cimg that's run-length coded: the header, then runs of (count, colour).
 * the worst case is no two neighbouring pixels being the same, which takes
 * five bytes a pixel.
 */
static uint8_t export_buf[10 + CANVAS_W * CANVAS_H * 5];

/*
 * packs the canvas up as a cimg in export_buf: the "cimg" magic, the size,
 * and then runs of up to 255 matching pixels, each written as a count and the
 * colour. gives back how many bytes it came to.
 */
static int encode(void)
{
    uint8_t *p = export_buf;
    memcpy(p, "CIMG", 4);
    p[4] = CANVAS_W & 0xFF;
    p[5] = CANVAS_W >> 8;
    p[6] = CANVAS_H & 0xFF;
    p[7] = CANVAS_H >> 8;
    p[8] = 0;
    p[9] = 0;
    p += 10;

    int total = CANVAS_W * CANVAS_H;
    for (int i = 0; i < total;) {
        uint32_t c = paint_pixels[i];
        int run = 1;
        while (i + run < total && run < 255 && paint_pixels[i + run] == c)
            run++;
        p[0] = run;
        p[1] = c;
        p[2] = c >> 8;
        p[3] = c >> 16;
        p[4] = c >> 24;
        p += 5;
        i += run;
    }
    return p - export_buf;
}

static void write_export(int node)
{
    int len = encode();
    int err = fs_write(node, (const char *)export_buf, len, false);
    char msg[128];
    if (err < 0) {
        ksnprintf(msg, sizeof(msg), "Couldn't export %s: %s.", fs_node(node)->name, fs_error(err));
        gui_message(ICON_FAIL, "Paint", msg);
    } else {
        ksnprintf(msg, sizeof(msg), "Saved %s (%d bytes). Open it from Craft Explorer to see it in the Image Viewer.",
                  fs_node(node)->name, len);
        gui_message(ICON_INFO, "Paint", msg);
    }
}

static void replace_yes(void *ctx)
{
    write_export((int)(intptr_t)ctx);
}

/*
 * called with the name typed into the export dialog. it adds .cimg if it's
 * missing, then either says no (if the name is a folder), asks before
 * replacing a file that's already there, or makes a new file and writes the
 * picture into it.
 */
void paint_export_named(const char *name, void *ctx)
{
    (void)ctx;
    char path[80], msg[128];
    int len = strlen(name);
    if (len < 5 || strcmp(name + len - 5, ".cimg") != 0)
        ksnprintf(path, sizeof(path), "%s.cimg", name);
    else
        strlcpy(path, name, sizeof(path));

    int n = fs_resolve(home_folder(), path);
    if (n >= 0 && fs_node(n)->is_dir) {
        ksnprintf(msg, sizeof(msg), "%s is a folder. Pick a file name instead.", path);
        gui_message(ICON_FAIL, "Paint", msg);
    } else if (n >= 0) {
        ksnprintf(msg, sizeof(msg), "%s already exists. Do you want to replace it?", fs_node(n)->name);
        gui_confirm(ICON_QUESTION, "Export", msg, replace_yes, (void *)(intptr_t)n);
    } else if ((n = fs_create(home_folder(), path, false)) < 0) {
        ksnprintf(msg, sizeof(msg), "Couldn't create %s: %s.", path, fs_error(n));
        gui_message(ICON_FAIL, "Paint", msg);
    } else {
        write_export(n);
    }
}

/*
 * an opened picture gets drawn onto a white canvas from the top left, and cut
 * off if it's bigger than the canvas.
 */
void paint_open_named(const char *name, void *ctx)
{
    (void)ctx;
    char msg[128];
    int n = fs_resolve(home_folder(), name);
    int size;
    const uint8_t *data = n >= 0 ? fs_blob(n, &size) : 0;
    struct image *img = data ? image_decode(data, size) : 0;
    if (!img) {
        ksnprintf(msg, sizeof(msg), "%s isn't an image CraftOS can open.", name);
        gui_message(ICON_FAIL, "Paint", msg);
        return;
    }

    paint_clear_canvas();
    for (int y = 0; y < img->height && y < CANVAS_H; y++) {
        for (int x = 0; x < img->width && x < CANVAS_W; x++) {
            uint32_t p = img->pixels[y * img->width + x], a = p >> 24;
            uint32_t r = ((p >> 16 & 0xFF) * a + 255 * (255 - a)) / 255;
            uint32_t g = ((p >> 8 & 0xFF) * a + 255 * (255 - a)) / 255;
            uint32_t b = ((p & 0xFF) * a + 255 * (255 - a)) / 255;
            paint_pixels[y * CANVAS_W + x] = 0xFF000000 | r << 16 | g << 8 | b;
        }
    }
}
