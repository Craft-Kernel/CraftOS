#include <console.h>
#include <cpu.h>
#include <io.h>
#include <net.h>
#include <os.h>
#include <screen.h>
#include <string.h>
#include <task.h>

/*
 * starting craftos. the os is its own program, craftos.elf, and the build puts
 * a copy of it right inside the kernel (os_image.S). to start it, we copy its
 * pieces to where it was linked to run (32 mib and up, in its own memory),
 * then start its first thread in ring 3 at its entry point, with its stack at
 * the very top of its memory.
 *
 * after that, pid 1 (that's us) just keeps an eye on it. if craftos crashes,
 * the kernel is still fine: we say what happened on the text screen, wait a
 * moment, and start a fresh copy, the same way it started at boot.
 */

extern const uint8_t os_image_start[], os_image_end[];

/* just the bits of the elf format we need: the file header and the program headers. */
struct elf_header {
    uint8_t ident[16];
    uint16_t type, machine;
    uint32_t version, entry, phoff, shoff, flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

struct elf_segment {
    uint32_t type, offset, vaddr, paddr, filesz, memsz, flags, align;
};

#define PT_LOAD 1

/*
 * copies craftos into its memory and says where it starts, or gives back 0
 * if the copy built into us doesn't look like a program we can run. every
 * loadable segment gets its bytes copied in, and the rest of its size (that's
 * the zeroed variables, .bss) gets cleared, so a restart really is fresh.
 */
static uint32_t load(void)
{
    const struct elf_header *h = (const void *)os_image_start;
    uint32_t size = os_image_end - os_image_start;
    if (size < sizeof(*h) || memcmp(h->ident, "\x7f" "ELF", 4) != 0 || h->machine != 3)
        return 0;

    for (int i = 0; i < h->phnum; i++) {
        const struct elf_segment *seg = (const void *)(os_image_start + h->phoff + i * h->phentsize);
        if (seg->type != PT_LOAD || seg->memsz == 0)
            continue;
        if (!user_range_ok((void *)seg->vaddr, seg->memsz) || seg->offset + seg->filesz > size)
            return 0;
        memcpy((void *)seg->vaddr, os_image_start + seg->offset, seg->filesz);
        memset((void *)(seg->vaddr + seg->filesz), 0, seg->memsz - seg->filesz);
    }
    return h->entry;
}

/* ---- noticing when craftos stops ---- */

static volatile bool stopped;
static char stop_reason[64];
static uint32_t stop_eip, stop_addr;
static int main_pid;

void os_fault(const char *reason, uint32_t eip, uint32_t addr)
{
    uint32_t flags = irq_save();
    if (!stopped) {
        strlcpy(stop_reason, reason, sizeof(stop_reason));
        stop_eip = eip;
        stop_addr = addr;
        stopped = true;
    }
    task_kill_user();
    irq_restore(flags);
}

/* craftos's first thread is the one that matters: when it's gone, so is the os. */
static bool main_alive(void)
{
    struct task *t = task_by_pid(main_pid);
    return t && t->state != TASK_DEAD && t->state != TASK_FREE;
}

/*
 * tidying up after craftos: every one of its threads gets stopped, then we
 * wait for the scheduler to hand their slots back, close any connections it
 * left open, throw away any keys it never read (so they don't turn up in the
 * next craftos), and put the screen back in text mode so the message shows.
 * the desktop's pixels scribbled all over the text screen's memory, so it
 * gets wiped clean as well.
 */
static void clean_up(void)
{
    task_kill_user();
    while (task_user_alive())
        task_sleep(1);
    tcp_close_all();
    char c;
    while (keyboard_poll(&c))
        ;
    if (screen_is_graphics()) {
        screen_text();
        console_clear();
    }
}

/*
 * what you see when craftos stops: a yellow line saying so, why, and where
 * (if it was a crash), then a moment's pause before it starts again.
 */
static void report(void)
{
    console_set_color(VGA_YELLOW, VGA_BLACK);
    kprintf("\nCraftOS stopped: %s\n", stop_reason);
    console_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    if (stop_eip)
        kprintf("It was running the code at %08x", stop_eip);
    if (stop_addr)
        kprintf(", and touched %08x", stop_addr);
    if (stop_eip)
        kprintf(".\n");
    kprintf("The kernel is fine. Starting CraftOS again...\n\n");
    task_sleep(3 * TIMER_HZ);
}

void os_run(void)
{
    for (;;) {
        stopped = false;
        stop_eip = stop_addr = 0;
        uint32_t entry = load();
        if (!entry)
            panic("the copy of CraftOS built into the kernel is damaged");

        main_pid = task_spawn_user("craftos", entry, paging_user_end() - 16);
        if (main_pid < 0)
            panic("no room to start CraftOS");

        while (!stopped && main_alive())
            task_sleep(TIMER_HZ / 10);
        if (!stopped)
            strlcpy(stop_reason, "its main thread ended", sizeof(stop_reason));

        clean_up();
        report();
    }
}
