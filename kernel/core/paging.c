#include <cpu.h>
#include <string.h>

/*
 * memory protection. paging lets every 4 mib chunk of the address space say
 * who's allowed to touch it, and that's what keeps craftos (in ring 3) out of
 * the kernel's memory: one stray pointer in the os can't scribble over the
 * kernel any more, it just stops the os.
 *
 * we keep it as simple as paging gets. there's a single page directory, every
 * address maps straight onto the same physical address (so pointers mean the
 * same thing on both sides), and every entry is a whole 4 mib page, so there
 * are no page tables at all. the only thing that differs between entries is
 * the user bit:
 *
 *   0 to 32 mib       the kernel: its code, stacks, heap, and the copy of
 *                     craftos it loads from. ring 0 only.
 *   32 mib to the top craftos's memory. ring 3 can use it.
 *   the screen        the graphics card's pixels, so craftos can draw on
 *                     them directly. ring 3 can use it too.
 *
 * anything else isn't mapped at all, so touching it is a page fault.
 */

#define PAGE_4M   0x400000u
#define PDE_PRESENT 0x01
#define PDE_WRITE   0x02
#define PDE_USER    0x04
#define PDE_NOCACHE 0x10
#define PDE_HUGE    0x80

static uint32_t page_dir[1024] __attribute__((aligned(4096)));
static uint32_t user_end;

/*
 * maps the 4 mib chunks covering [addr, addr + size) straight onto
 * themselves, and flushes the old mappings out of the cpu's cache of them.
 */
static void map(uint32_t addr, uint32_t size, uint32_t flags)
{
    uint32_t first = addr / PAGE_4M;
    uint32_t last = (addr + size - 1) / PAGE_4M;
    for (uint32_t i = first; i <= last && i < 1024; i++)
        page_dir[i] = i * PAGE_4M | flags | PDE_PRESENT | PDE_WRITE | PDE_HUGE;
    uint32_t cr3;
    __asm__ volatile("mov %%cr3, %0; mov %0, %%cr3" : "=r"(cr3) : : "memory");
}

/*
 * turns paging on: the kernel's chunks first, then craftos's, then cr4's pse
 * bit (which allows 4 mib pages), cr3 (where the page directory is), and
 * finally the paging bit in cr0. since every address maps onto itself,
 * nothing moves when it comes on, and we carry on as if nothing happened.
 */
void paging_init(uint32_t mem_upper_kib)
{
    uint32_t top = 0x100000 + mem_upper_kib * 1024;
    user_end = top & ~(PAGE_4M - 1);

    memset(page_dir, 0, sizeof(page_dir));
    for (uint32_t a = 0; a < USER_BASE; a += PAGE_4M)
        page_dir[a / PAGE_4M] = a | PDE_PRESENT | PDE_WRITE | PDE_HUGE;
    for (uint32_t a = USER_BASE; a < user_end; a += PAGE_4M)
        page_dir[a / PAGE_4M] = a | PDE_PRESENT | PDE_WRITE | PDE_USER | PDE_HUGE;

    uint32_t cr4, cr0;
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    __asm__ volatile("mov %0, %%cr4" : : "r"(cr4 | 0x10));
    __asm__ volatile("mov %0, %%cr3" : : "r"(page_dir));
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0 | 0x80000000u) : "memory");
}

/*
 * lets ring 3 at some memory that isn't ram, which is just the screen's
 * pixels for now. it's device memory, so the cpu is told not to cache it.
 */
void paging_map_user(uint32_t addr, uint32_t size)
{
    map(addr, size, PDE_USER | PDE_NOCACHE);
}

uint32_t paging_user_end(void)
{
    return user_end;
}

/*
 * system calls get handed pointers by craftos, and the kernel has to check
 * them before it reads or writes through them: anything outside craftos's
 * memory (like the kernel's own) gets turned away.
 */
bool user_range_ok(const void *p, uint32_t len)
{
    uint32_t a = (uint32_t)p;
    return a >= USER_BASE && a <= user_end && len <= user_end - a;
}

bool user_string_ok(const char *s, uint32_t max)
{
    for (uint32_t i = 0; i < max; i++) {
        if (!user_range_ok(s + i, 1))
            return false;
        if (s[i] == '\0')
            return true;
    }
    return false;
}
