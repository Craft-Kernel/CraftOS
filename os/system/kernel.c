#include <console.h>
#include <cpu.h>
#include <random.h>
#include <sound.h>
#include <stdarg.h>
#include <string.h>
#include <sys.h>

/*
 * the hardware, through the kernel. craftos runs in ring 3, where it can't
 * touch a single i/o port, so the keyboard, the mouse, the clock, the text
 * screen and the power switch are all the kernel's, and every function in
 * here is a system call asking it for something.
 */

/* ---- time ---- */

uint32_t timer_ticks(void)
{
    return syscall0(SYS_TICKS);
}

uint32_t timer_hz(void)
{
    return TIMER_HZ;
}

void rtc_time(int *hour, int *minute, int *second)
{
    int t[6];
    syscall1(SYS_RTC, (uint32_t)t);
    *hour = t[0];
    *minute = t[1];
    *second = t[2];
}

void rtc_date(int *year, int *month, int *day)
{
    int t[6];
    syscall1(SYS_RTC, (uint32_t)t);
    *year = t[3];
    *month = t[4];
    *day = t[5];
}

/* ---- the keyboard and mouse ---- */

char keyboard_getchar(void)
{
    return syscall1(SYS_KEY, 1);
}

int keyboard_poll(char *c)
{
    char k = syscall1(SYS_KEY, 0);
    if (!k)
        return 0;
    *c = k;
    return 1;
}

static void mouse_read(int *x, int *y, uint8_t *buttons, int *wheel, bool peek)
{
    struct mouse_state m;
    syscall2(SYS_MOUSE, (uint32_t)&m, peek);
    *x = m.x;
    *y = m.y;
    *buttons = m.buttons;
    *wheel = m.wheel;
}

void mouse_get(int *x, int *y, uint8_t *buttons, int *wheel)
{
    mouse_read(x, y, buttons, wheel, false);
}

void mouse_peek(int *x, int *y, uint8_t *buttons, int *wheel)
{
    mouse_read(x, y, buttons, wheel, true);
}

bool mouse_has_wheel(void)
{
    struct mouse_state m;
    syscall2(SYS_MOUSE, (uint32_t)&m, 1);
    return m.has_wheel;
}

/* ---- the text screen ---- */

void console_clear(void)
{
    syscall0(SYS_CONSOLE_CLEAR);
}

void console_set_color(enum vga_color fg, enum vga_color bg)
{
    syscall2(SYS_CONSOLE_COLOR, fg, bg);
}

void console_putc(char c)
{
    syscall2(SYS_CONSOLE_WRITE, (uint32_t)&c, 1);
}

void console_write(const char *s)
{
    syscall2(SYS_CONSOLE_WRITE, (uint32_t)s, strlen(s));
}

/* formats the whole thing first, so it goes across in one system call. */
void kprintf(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int len = kvsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (len > (int)sizeof(buf) - 1)
        len = sizeof(buf) - 1;
    syscall2(SYS_CONSOLE_WRITE, (uint32_t)buf, len);
}

void serial_write(const char *s, int len)
{
    syscall2(SYS_SERIAL_WRITE, (uint32_t)s, len);
}

int console_log(char *buf, int size)
{
    return syscall2(SYS_CONSOLE_LOG, (uint32_t)buf, size);
}

/* ---- the machine ---- */

void machine_reboot(void)
{
    syscall1(SYS_POWER, POWER_RESTART);
    os_fail("the machine didn't restart");
}

void machine_poweroff(void)
{
    syscall1(SYS_POWER, POWER_OFF);
}

void system_mem_info(struct mem_info *out)
{
    syscall1(SYS_MEM_INFO, (uint32_t)out);
}

uint32_t system_mem_kib(void)
{
    struct mem_info m;
    system_mem_info(&m);
    return m.total_kib;
}

int pci_describe(char *buf, int size)
{
    return syscall2(SYS_PCI_DESCRIBE, (uint32_t)buf, size);
}

void random_pool(uint32_t *out, int words)
{
    syscall2(SYS_RANDOM, (uint32_t)out, words);
}

/* ---- sound ---- */

bool sound_present(void)
{
    return syscall0(SYS_SOUND_INFO) != 0;
}

void sound_chime(int which)
{
    syscall1(SYS_SOUND_CHIME, which);
}

/* ---- giving up ---- */

/*
 * when craftos finds something so wrong it can't carry on, it tells the
 * kernel, which stops every craftos thread, says why on the text screen, and
 * starts a fresh craftos. the kernel itself is never in any danger.
 */
void os_fail(const char *reason)
{
    for (;;)
        syscall1(SYS_OS_FAIL, (uint32_t)reason);
}

void panic(const char *msg)
{
    os_fail(msg);
}
