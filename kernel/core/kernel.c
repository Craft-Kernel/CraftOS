#include <console.h>
#include <cpu.h>
#include <net.h>
#include <os.h>
#include <heap.h>
#include <sb16.h>
#include <string.h>
#include <task.h>
#include <version.h>

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

extern char kernel_end[];

/*
 * just the start of the multiboot info the bootloader hands us. mem_lower and
 * mem_upper are how many kib of ram there are below and above 1 mib; they're
 * only filled in if bit 0 of flags is set.
 */
struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
};

static uint32_t mem_upper_kb;

uint32_t system_mem_kib(void)
{
    return mem_upper_kb;
}

static void ok(const char *what)
{
    console_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprintf("[ OK ] ");
    console_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    kprintf("%s\n", what);
}

static void fail_line(const char *what)
{
    console_set_color(VGA_LIGHT_RED, VGA_BLACK);
    kprintf("[FAIL] ");
    console_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    kprintf("%s\n", what);
}

/*
 * this is where everything starts, called from the little assembly entry
 * point. craft boots in four steps, and this is the middle two:
 *
 *   1. the bootloader starts the kernel
 *   2. the kernel starts: it brings up the cpu tables, the drivers, memory
 *      protection, the scheduler and the network, saying ok as each one works
 *   3. the kernel starts craftos, in ring 3, as a program of its own
 *   4. craftos sets itself up (its files, its shell) and it's ready
 *
 * the kernel only does what needs the hardware. everything you see and use
 * (the shell, the desktop, the apps) is craftos, and it can only reach the
 * kernel through system calls.
 */
void kernel_main(uint32_t magic, struct multiboot_info *mbi)
{
    console_init();

    console_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    kprintf("%s %s, %s\n\n", KERNEL_NAME, OS_VERSION, RELEASE);
    console_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
        panic("not loaded by a Multiboot bootloader");
    if (mbi->flags & 1)
        mem_upper_kb = mbi->mem_upper;
    if (0x100000 + mem_upper_kb * 1024 < USER_BASE + 32 * 1024 * 1024)
        panic("CraftOS needs at least 64 MiB of memory");
    if ((uint32_t)kernel_end > USER_BASE - 1024 * 1024)
        panic("the kernel is too big to fit below CraftOS");

    gdt_init();
    ok("GDT and TSS loaded");
    idt_init();
    ok("IDT loaded, system calls on int 0x80");
    pic_init();
    ok("PIC remapped to vectors 32-47");
    timer_init(TIMER_HZ);
    ok("PIT timer at 100 Hz");
    keyboard_init();
    ok("PS/2 keyboard");
    mouse_init(GFX_WIDTH, GFX_HEIGHT);
    ok(mouse_has_wheel() ? "PS/2 mouse with wheel" : "PS/2 mouse");
    heap_init((uintptr_t)kernel_end, USER_BASE);
    paging_init(mem_upper_kb);
    ok("Paging on, kernel memory protected");
    tasks_init();
    ok("Task scheduler");

    __asm__ volatile("sti");
    ok("Interrupts enabled");

    if (sb16_init())
        ok("SB16 sound card");
    else
        fail_line("No sound card; no chimes (QEMU: -device sb16)");

    /*
     * the network needs interrupts working, so it comes up last. dhcp waits a
     * few seconds at most for an answer
     */
    if (net_init()) {
        ok("RTL8139 network card");
        if (net_dhcp()) {
            char ip[16], line[48];
            net_format_ip(net.ip, ip);
            ksnprintf(line, sizeof(line), "Network address %s (DHCP)", ip);
            ok(line);
        } else {
            fail_line("No DHCP answer; the network is offline (try 'dhcp')");
        }
    } else {
        fail_line("No network card (QEMU: -nic user,model=rtl8139)");
    }

    char line[64];
    ksnprintf(line, sizeof(line), "Starting %s %s", OS_NAME, OS_VERSION);
    ok(line);
    kprintf("\n");
    os_run();
}
