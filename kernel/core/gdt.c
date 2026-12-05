#include <cpu.h>

/*
 * x86 won't let you switch memory segments off completely, so we do the next
 * best thing: set up code and data segments that all start at address 0 and
 * cover all 4 gib. after that, every address just means what it says, and we
 * can forget segments exist. (paging is what actually keeps craftos out of
 * the kernel's memory.)
 *
 * there are two of each: 0x08 and 0x10 for the kernel in ring 0, and 0x18
 * and 0x20 for craftos in ring 3 (used as 0x1b and 0x23, with the ring in
 * the bottom two bits). the last entry is the tss, which isn't a segment at
 * all: it's where the cpu looks for the kernel stack when an interrupt
 * arrives while ring 3 code is running.
 */

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

/*
 * the task state segment. the cpu has a lot of room in here for hardware task
 * switching, which nobody uses; all we fill in is ss0 and esp0, the stack to
 * switch to on the way into the kernel from ring 3. iomap_base pointing past
 * the end means there's no i/o permission map, so ring 3 can't use any port.
 */
struct tss {
    uint32_t prev, esp0, ss0, esp1, ss1, esp2, ss2;
    uint32_t cr3, eip, eflags, eax, ecx, edx, ebx, esp, ebp, esi, edi;
    uint32_t es, cs, ss, ds, fs, gs, ldt;
    uint16_t trap, iomap_base;
} __attribute__((packed));

static struct gdt_entry gdt[6];
static struct gdt_ptr gdtr;
static struct tss tss;

extern void gdt_flush(struct gdt_ptr *ptr);

static void gdt_set(int i, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran)
{
    gdt[i].base_low = base & 0xFFFF;
    gdt[i].base_mid = (base >> 16) & 0xFF;
    gdt[i].base_high = (base >> 24) & 0xFF;
    gdt[i].limit_low = limit & 0xFFFF;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[i].access = access;
}

void tss_set_kernel_stack(uint32_t esp0)
{
    tss.esp0 = esp0;
}

void gdt_init(void)
{
    gdt_set(0, 0, 0, 0, 0);
    gdt_set(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);
    gdt_set(2, 0, 0xFFFFFFFF, 0x92, 0xCF);
    gdt_set(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
    gdt_set(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    tss.ss0 = KERNEL_DS;
    tss.iomap_base = sizeof(tss);
    gdt_set(5, (uint32_t)&tss, sizeof(tss) - 1, 0x89, 0x00);

    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base = (uint32_t)&gdt;
    gdt_flush(&gdtr);
    __asm__ volatile("ltr %w0" : : "r"(TSS_SEL));
}
