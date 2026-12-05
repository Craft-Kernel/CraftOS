#pragma once
#include <stdint.h>

enum vga_color {
    VGA_BLACK, VGA_BLUE, VGA_GREEN, VGA_CYAN, VGA_RED, VGA_MAGENTA, VGA_BROWN,
    VGA_LIGHT_GREY, VGA_DARK_GREY, VGA_LIGHT_BLUE, VGA_LIGHT_GREEN,
    VGA_LIGHT_CYAN, VGA_LIGHT_RED, VGA_LIGHT_MAGENTA, VGA_YELLOW, VGA_WHITE,
};

/*
 * the text screen. the kernel owns it (and copies everything to the com1
 * serial port too), so these all go through system calls.
 */
void console_clear(void);
void console_set_color(enum vga_color fg, enum vga_color bg);
void console_putc(char c);
void console_write(const char *s);
/* straight to the com1 serial port, without showing on the screen. */
void serial_write(const char *s, int len);
void kprintf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/*
 * everything printed since boot (the first 4 kib, anyway), for
 * /var/log/boot.log. it's copied into buf, and the length comes back.
 */
int console_log(char *buf, int size);
