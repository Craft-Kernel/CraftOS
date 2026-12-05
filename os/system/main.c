#include <console.h>
#include <cpu.h>
#include <fs.h>
#include <heap.h>
#include <shell.h>
#include <sound.h>
#include <string.h>
#include <sys.h>
#include <sysfiles.h>
#include <task.h>
#include <version.h>

/*
 * craftos starts here, once the kernel has loaded it and dropped its first
 * thread into ring 3 (see start.S). by now the kernel has done everything
 * that needs the hardware, so all that's left is craftos's own stuff: its
 * memory, its files, its shell. then it's ready, and the shell takes over the
 * text screen. typing `ui` at the shell starts the desktop.
 */

extern char os_end[];

/* the main thread's stack sits at the very top of our memory; the heap stops this far short of it. */
#define MAIN_STACK (1024 * 1024)

static void ok(const char *what)
{
    console_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprintf("[ OK ] ");
    console_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    kprintf("%s\n", what);
}

/*
 * the text console's side of the shell. output goes to the kernel's text
 * screen, and lines are typed at the keyboard with the simplest editing there
 * is (backspace, and that's it).
 */

static void console_write_n(const char *s, int len)
{
    syscall2(SYS_CONSOLE_WRITE, (uint32_t)s, len);
}

static struct shell console_shell = { .write = console_write_n, .clear = console_clear };

/*
 * reads a line from the keyboard into buf, echoing it as it's typed, until
 * enter is pressed. only printable characters go in, backspace rubs out the
 * last one, and up and down swap the line for an earlier command from the
 * history (rubbing out what's there and typing the new one in its place).
 */
static void read_line(char *buf, int max)
{
    struct shell_recall recall = { 0 };
    int len = 0;
    for (;;) {
        char c = keyboard_getchar();
        if (c == KEY_UP || c == KEY_DOWN) {
            int old = len;
            if (shell_history_step(&recall, c == KEY_UP ? -1 : 1, buf, &len)) {
                while (old--)
                    console_putc('\b');
                for (int i = 0; i < len; i++)
                    console_putc(buf[i]);
            }
            continue;
        }
        if (c == '\n') {
            console_putc('\n');
            buf[len] = '\0';
            return;
        }
        if (c == '\b') {
            if (len > 0) {
                len--;
                console_putc('\b');
            }
        } else if (c >= ' ' && c <= '~' && len < max - 1) {
            buf[len++] = c;
            console_putc(c);
        }
    }
}

void os_main(void)
{
    tasks_init();

    struct mem_info m;
    system_mem_info(&m);
    heap_init((uintptr_t)os_end, m.user_end - MAIN_STACK);
    ok("CraftOS loaded in ring 3");

    fs_init();
    sysfiles_init(m.total_kib);
    shell_install();
    ok("RAM disk with the CraftOS layout");
    sound_chime(CHIME_BOOT);

    char line[64];
    ksnprintf(line, sizeof(line), "%s %s ready", OS_NAME, OS_VERSION);
    ok(line);
    kprintf("\n%u MiB of memory, %u MiB of it for CraftOS.\n\n",
            (m.total_kib + 1024) / 1024, (m.user_end - m.user_start) / (1024 * 1024));

    shell_start(&console_shell);
    char cmd[SHELL_LINE_MAX + 1];
    for (;;) {
        shell_prompt(&console_shell);
        read_line(cmd, sizeof(cmd));
        shell_run(&console_shell, cmd);
    }
}
