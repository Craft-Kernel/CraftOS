#include <cpu.h>
#include <io.h>
#include <screen.h>
#include <string.h>

/*
 * graphics, through the bochs vga interface (bga), which qemu, bochs and
 * virtualbox all pretend to have. it's refreshingly simple: a handful of
 * registers behind two i/o ports. tell it the resolution and colour depth,
 * flip the enable bit, and the card hands us one big flat block of memory
 * where every pixel lives. no bios calls, no mode tables.
 */

#define BGA_INDEX 0x01CE
#define BGA_DATA  0x01CF

enum { BGA_ID, BGA_XRES, BGA_YRES, BGA_BPP, BGA_ENABLE };

#define BGA_ENABLED  0x01
#define BGA_LFB      0x40
#define BGA_MIN_ID   0xB0C0

static uint32_t framebuffer;
static uint8_t font[256 * FONT_H];

static void bga_write(uint16_t reg, uint16_t val)
{
    outw(BGA_INDEX, reg);
    outw(BGA_DATA, val);
}

static uint16_t bga_read(uint16_t reg)
{
    outw(BGA_INDEX, reg);
    return inw(BGA_DATA);
}

/*
 * we need to know where that block of pixel memory is, and the card says so
 * in the first address slot (bar0) of its pci settings. we only look on bus
 * 0, since that's where qemu always puts it.
 */
static uint32_t pci_read(uint8_t dev, uint8_t offset)
{
    outl(0xCF8, 0x80000000 | dev << 11 | (offset & 0xFC));
    return inl(0xCFC);
}

static uint32_t find_framebuffer(void)
{
    for (uint8_t dev = 0; dev < 32; dev++) {
        if ((pci_read(dev, 0x00) & 0xFFFF) == 0xFFFF)
            continue;
        if (pci_read(dev, 0x08) >> 24 == 0x03)
            return pci_read(dev, 0x10) & 0xFFFFFFF0;
    }
    return 0;
}

/*
 * in text mode, the vga card keeps its 8x16 font in its own memory (plane 2),
 * one letter every 32 bytes. if we point the card's graphics controller at
 * that plane before switching modes, we can copy the whole font out, which
 * gives us a full set of letters without having to bring our own. then the
 * registers go back to their text mode settings.
 */
static void save_vga_font(void)
{
    volatile uint8_t *vram = (volatile uint8_t *)0xA0000;

    outb(0x3CE, 4); outb(0x3CF, 2);
    outb(0x3CE, 5); outb(0x3CF, 0x00);
    outb(0x3CE, 6); outb(0x3CF, 0x04);

    for (int c = 0; c < 256; c++)
        for (int y = 0; y < FONT_H; y++)
            font[c * FONT_H + y] = vram[c * 32 + y];

    outb(0x3CE, 4); outb(0x3CF, 0);
    outb(0x3CE, 5); outb(0x3CF, 0x10);
    outb(0x3CE, 6); outb(0x3CF, 0x0E);
}

static bool font_saved, active;

bool screen_is_graphics(void)
{
    return active;
}

/* a copy of the text font, so craftos can draw the same letters. */
void screen_font(uint8_t *out)
{
    memcpy(out, font, sizeof(font));
}

/*
 * switches into graphics mode: checks there's a bga card at all, finds its
 * pixel memory, saves the text font the first time, then sets 1280x720 with 32
 * bits per pixel and turns it on. it gives back where the pixels are, after
 * letting ring 3 at them so craftos can draw straight onto them, or 0 if
 * there's no card to use.
 */
uint32_t screen_graphics(void)
{
    if (active)
        return framebuffer;
    if (bga_read(BGA_ID) < BGA_MIN_ID)
        return 0;
    uint32_t fb = find_framebuffer();
    if (!fb)
        return 0;

    if (!font_saved) {
        save_vga_font();
        font_saved = true;
    }

    bga_write(BGA_ENABLE, 0);
    bga_write(BGA_XRES, GFX_WIDTH);
    bga_write(BGA_YRES, GFX_HEIGHT);
    bga_write(BGA_BPP, 32);
    bga_write(BGA_ENABLE, BGA_ENABLED | BGA_LFB);

    framebuffer = fb;
    paging_map_user(fb, GFX_WIDTH * GFX_HEIGHT * 4);
    active = true;
    return fb;
}

/*
 * going back to text mode. switching the bga off isn't enough on its own:
 * turning it on scribbled graphics settings over the card's standard vga
 * registers, and the pixel memory overlaps where the text font lives, so both
 * have to be put back by hand.
 *
 * these are the register values for the standard 80x25 text mode (the one the
 * bios starts in): the misc output register first, then the sequencer, the
 * crt controller, the graphics controller and the attribute controller, in
 * that order.
 */
static const uint8_t text_mode_regs[] = {
    0x67,
    0x03, 0x00, 0x03, 0x00, 0x02,
    0x5F, 0x4F, 0x50, 0x82, 0x55, 0x81, 0xBF, 0x1F,
    0x00, 0x4F, 0x0D, 0x0E, 0x00, 0x00, 0x00, 0x50,
    0x9C, 0x0E, 0x8F, 0x28, 0x1F, 0x96, 0xB9, 0xA3, 0xFF,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0E, 0x00, 0xFF,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x14, 0x07,
    0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x0C, 0x00, 0x0F, 0x08, 0x00,
};

/*
 * writes all the register values back. the crt controller locks its first
 * eight registers with a bit in register 0x11, so that bit gets cleared
 * before we start, and kept clear while we write them. (it has to come
 * first: graphics mode leaves the lock on, and the screen's width lives in
 * those first eight. at 640x480 the old width happened to match text mode's
 * 80 columns, so nobody noticed; at 1280x720 it's 160, and the text screen
 * came back twice as wide.) the attribute controller uses one port for both
 * the register number and its value, and reading 0x3da tells it to expect a
 * number next.
 */
static void write_vga_regs(const uint8_t *r)
{
    outb(0x3C2, *r++);

    for (uint8_t i = 0; i < 5; i++) {
        outb(0x3C4, i);
        outb(0x3C5, *r++);
    }

    outb(0x3D4, 0x11);
    outb(0x3D5, inb(0x3D5) & ~0x80);

    for (uint8_t i = 0; i < 25; i++) {
        uint8_t v = *r++;
        if (i == 0x03)
            v |= 0x80;
        if (i == 0x11)
            v &= ~0x80;
        outb(0x3D4, i);
        outb(0x3D5, v);
    }

    for (uint8_t i = 0; i < 9; i++) {
        outb(0x3CE, i);
        outb(0x3CF, *r++);
    }

    for (uint8_t i = 0; i < 21; i++) {
        inb(0x3DA);
        outb(0x3C0, i);
        outb(0x3C0, *r++);
    }
    inb(0x3DA);
    outb(0x3C0, 0x20);
}

/*
 * the opposite of save_vga_font: open plane 2 for writing, copy all the
 * letters back in, and close it again.
 */
static void restore_vga_font(void)
{
    volatile uint8_t *vram = (volatile uint8_t *)0xA0000;

    outb(0x3C4, 2); outb(0x3C5, 0x04);
    outb(0x3C4, 4); outb(0x3C5, 0x06);
    outb(0x3CE, 4); outb(0x3CF, 0x02);
    outb(0x3CE, 5); outb(0x3CF, 0x00);
    outb(0x3CE, 6); outb(0x3CF, 0x04);

    for (int c = 0; c < 256; c++)
        for (int y = 0; y < 32; y++)
            vram[c * 32 + y] = y < FONT_H ? font[c * FONT_H + y] : 0;

    outb(0x3C4, 2); outb(0x3C5, 0x03);
    outb(0x3C4, 4); outb(0x3C5, 0x02);
    outb(0x3CE, 4); outb(0x3CF, 0x00);
    outb(0x3CE, 5); outb(0x3CF, 0x10);
    outb(0x3CE, 6); outb(0x3CF, 0x0E);
}

void screen_text(void)
{
    if (!active)
        return;
    bga_write(BGA_ENABLE, 0);
    write_vga_regs(text_mode_regs);
    if (font_saved)
        restore_vga_font();
    active = false;
}
