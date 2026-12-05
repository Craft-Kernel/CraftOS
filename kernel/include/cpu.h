#pragma once
#include <abi.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * the segments. the kernel's code and data are ring 0, craftos's are ring 3
 * (the 3 on the end of their selectors says so), and the tss tells the cpu
 * which stack to switch to when something in ring 3 gets interrupted.
 */
#define KERNEL_CS 0x08
#define KERNEL_DS 0x10
#define USER_CS   0x1B
#define USER_DS   0x23
#define TSS_SEL   0x28

/*
 * everything the interrupt stub (isr_common) saves on the stack, in memory
 * order. the cpu pushes eip, cs and eflags itself before the stub even
 * starts, and when the interrupt came from ring 3 it also pushes the ring 3
 * stack (useresp and ss), since it's just switched to the kernel's.
 */
struct regs {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags;
    uint32_t useresp, ss;
};

static inline bool from_user(const struct regs *r)
{
    return (r->cs & 3) == 3;
}

typedef void (*irq_handler_t)(struct regs *r);

void gdt_init(void);
void idt_init(void);

/* which stack the cpu jumps to when ring 3 code gets interrupted. */
void tss_set_kernel_stack(uint32_t esp0);

/*
 * memory protection (paging.c). the kernel's own memory is off limits to
 * ring 3, craftos's memory and the screen's pixels aren't.
 */
void paging_init(uint32_t mem_upper_kib);
void paging_map_user(uint32_t addr, uint32_t size);
uint32_t paging_user_end(void);

/* true if [p, p + len) is all inside craftos's memory. */
bool user_range_ok(const void *p, uint32_t len);
bool user_string_ok(const char *s, uint32_t max);

void syscall_handler(struct regs *r);

void pic_init(void);
void pic_unmask(uint8_t irq);
void pic_send_eoi(uint8_t irq);
void irq_register(uint8_t irq, irq_handler_t handler);

void timer_init(uint32_t hz);
uint32_t timer_ticks(void);
uint32_t timer_hz(void);

/*
 * keyboard_getchar waits for a key; keyboard_poll gives up straight away and
 * returns 0 if there isn't one. the special keys' codes are in abi.h.
 */

void keyboard_init(void);
char keyboard_getchar(void);
int keyboard_poll(char *c);

/*
 * the mouse keeps its own position, somewhere inside the width and height
 * given to mouse_init. wheel is how far the wheel has turned since you last
 * asked (towards you counts as positive), and it's always 0 on a mouse that
 * doesn't have one.
 */
void mouse_init(int width, int height);
bool mouse_has_wheel(void);
void mouse_get(int *x, int *y, uint8_t *buttons, int *wheel);

/* the same, but leaves the wheel movement there for the next mouse_get. */
void mouse_peek(int *x, int *y, uint8_t *buttons, int *wheel);

void rtc_time(int *hour, int *minute, int *second);
void rtc_date(int *year, int *month, int *day);

/* machine_poweroff only comes back if the machine didn't actually turn off. */
void machine_reboot(void) __attribute__((noreturn));
void machine_poweroff(void);

/* how much memory there is above 1 mib, as the bootloader told us. */
uint32_t system_mem_kib(void);

void panic(const char *msg) __attribute__((noreturn));
