#pragma once
#include <abi.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * the hardware, as craftos sees it: all of it belongs to the kernel, and
 * these ask the kernel through system calls (os/system/kernel.c).
 */

uint32_t timer_ticks(void);
uint32_t timer_hz(void);

/*
 * keyboard_getchar waits for a key; keyboard_poll gives up straight away and
 * returns 0 if there isn't one. the special keys' codes are in abi.h.
 */
char keyboard_getchar(void);
int keyboard_poll(char *c);

/*
 * where the mouse is, and which buttons are down. wheel is how far the wheel
 * has turned since you last asked (towards you counts as positive), and it's
 * always 0 on a mouse that doesn't have one. mouse_peek leaves the wheel
 * movement there for the next mouse_get.
 */
bool mouse_has_wheel(void);
void mouse_get(int *x, int *y, uint8_t *buttons, int *wheel);
void mouse_peek(int *x, int *y, uint8_t *buttons, int *wheel);

void rtc_time(int *hour, int *minute, int *second);
void rtc_date(int *year, int *month, int *day);

/* machine_poweroff only comes back if the machine didn't actually turn off. */
void machine_reboot(void) __attribute__((noreturn));
void machine_poweroff(void);

/* how much memory there is above 1 mib, as the bootloader told the kernel. */
uint32_t system_mem_kib(void);
void system_mem_info(struct mem_info *out);

/* the pci devices, one per line, for lspci. */
int pci_describe(char *buf, int size);

/* craftos can't go on: the kernel stops it, says why, and starts it again. */
void panic(const char *msg) __attribute__((noreturn));
