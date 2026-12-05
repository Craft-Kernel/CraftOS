#include <console.h>
#include <cpu.h>
#include <os.h>
#include <screen.h>
#include <io.h>
#include <random.h>
#include <string.h>
#include <task.h>

/*
 * the interrupt table: one entry for every way the cpu can get interrupted.
 * the first 32 are the cpu's own complaints (divide by zero, page fault and
 * so on), 32-47 are hardware like the timer and keyboard coming through the
 * pic, 48 is how a task politely gives up its turn, and 0x80 is how craftos
 * makes a system call. every entry points at a tiny assembly stub, and all
 * the stubs end up in interrupt_handler() further down.
 */

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#define IDT_VECTORS 49

static struct idt_entry idt[256];
static struct idt_ptr idtr;
static irq_handler_t irq_handlers[16];

extern const uint32_t isr_stub_table[IDT_VECTORS];
extern void isr128(void);
extern void idt_load(struct idt_ptr *ptr);

static const char *const exception_names[32] = {
    "Divide by zero", "Debug", "Non-maskable interrupt", "Breakpoint",
    "Overflow", "Bound range exceeded", "Invalid opcode", "Device not available",
    "Double fault", "Coprocessor segment overrun", "Invalid TSS", "Segment not present",
    "Stack-segment fault", "General protection fault", "Page fault", "Reserved",
    "x87 floating-point exception", "Alignment check", "Machine check", "SIMD floating-point exception",
    "Virtualization exception", "Control protection exception", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Hypervisor injection exception", "VMM communication exception", "Security exception", "Reserved",
};

static void idt_set(int i, uint32_t addr, uint8_t type_attr)
{
    idt[i].offset_low = addr & 0xFFFF;
    idt[i].offset_high = addr >> 16;
    idt[i].selector = KERNEL_CS;
    idt[i].zero = 0;
    idt[i].type_attr = type_attr;
}

/*
 * point every entry at its stub, in the kernel's code segment. the 0x8e flag
 * means "this entry is real, kernel only, and a 32-bit interrupt gate", which
 * also keeps interrupts switched off while the handler runs.
 *
 * the system call entry is different: 0xef makes it a trap gate that ring 3
 * is allowed to use. a trap gate leaves interrupts on, so a system call that
 * takes a while (waiting for a key, or for the network) can be swapped out
 * like any other thread.
 */
void idt_init(void)
{
    for (int i = 0; i < IDT_VECTORS; i++)
        idt_set(i, isr_stub_table[i], 0x8E);
    idt_set(SYSCALL_VECTOR, (uint32_t)isr128, 0xEF);
    idtr.limit = sizeof(idt) - 1;
    idtr.base = (uint32_t)&idt;
    idt_load(&idtr);
}

void irq_register(uint8_t irq, irq_handler_t handler)
{
    irq_handlers[irq] = handler;
    pic_unmask(irq);
}

/*
 * the panic screen, for when something goes wrong that we can't recover from.
 * the whole text screen turns red with the craft kernel banner and the reason
 * in the middle, and then the cpu stops for good. if the desktop was showing,
 * we drop back to text mode first, or nobody would ever see it. when it was a
 * cpu exception, the registers go underneath too, since they're the best clue
 * to where things went wrong.
 */
static void __attribute__((noreturn)) panic_screen(const char *reason, struct regs *r)
{
    __asm__ volatile("cli");
    if (screen_is_graphics())
        screen_text();
    console_set_color(VGA_WHITE, VGA_RED);
    console_clear();

    kprintf("-------------- Craft Kernel --------------\n\n");
    kprintf("               KERNEL PANIC!\n\n");
    kprintf("        the kernel fucked off sorry\n\n");
    kprintf("      %s\n\n", reason);
    kprintf("-------------- Craft Kernel --------------\n\n\n");

    if (r) {
        kprintf("eip=%p  cs=%04x  eflags=%08x  err=%08x\n", (void *)r->eip, r->cs, r->eflags, r->err_code);
        kprintf("eax=%08x ebx=%08x ecx=%08x edx=%08x\n", r->eax, r->ebx, r->ecx, r->edx);
        kprintf("esi=%08x edi=%08x ebp=%08x\n", r->esi, r->edi, r->ebp);
        if (r->int_no == 14) {
            uint32_t cr2;
            __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
            kprintf("faulting address (cr2)=%08x\n", cr2);
        }
    }
    halt_forever();
}

/*
 * a cpu exception in the kernel itself can't be recovered from, so it ends up
 * on the panic screen. but if it happened in ring 3, it was craftos that went
 * wrong, and the kernel is fine: craftos gets stopped, and the kernel starts
 * it again. the faulting thread never runs again, so we carry on as whoever
 * the scheduler picks next.
 */
static uint32_t exception(struct regs *r)
{
    char reason[64];
    ksnprintf(reason, sizeof(reason), "cpu exception %u: %s", r->int_no, exception_names[r->int_no]);
    if (from_user(r)) {
        uint32_t cr2 = 0;
        if (r->int_no == 14)
            __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
        os_fault(reason, r->eip, cr2);
        return task_schedule((uint32_t)r, false);
    }
    panic_screen(reason, r);
}

/*
 * every interrupt comes through here. it returns the stack to carry on with,
 * which is how task switching works: on a timer tick, or when a task gives up
 * its turn, the scheduler can hand back a different task's stack. any other
 * hardware interrupt just wakes up the tasks that were waiting for something
 * to happen.
 */
uint32_t interrupt_handler(struct regs *r)
{
    if (r->int_no < 32)
        return exception(r);

    /*
     * exactly when an interrupt arrives is a little random, which makes it
     * good food for the entropy pool
     */
    random_add(rdtsc_low() ^ r->int_no << 24);

    if (r->int_no == TASK_YIELD_VECTOR)
        return task_schedule((uint32_t)r, false);
    if (r->int_no == SYSCALL_VECTOR) {
        syscall_handler(r);
        return (uint32_t)r;
    }

    uint8_t irq = r->int_no - 32;
    if (irq_handlers[irq])
        irq_handlers[irq](r);
    pic_send_eoi(irq);

    task_wake_waiting();
    if (irq == 0)
        return task_schedule((uint32_t)r, true);
    return (uint32_t)r;
}

void panic(const char *msg)
{
    panic_screen(msg, 0);
}
