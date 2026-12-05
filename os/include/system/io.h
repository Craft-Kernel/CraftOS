#pragma once
#include <sys.h>

/*
 * craftos runs in ring 3, so it can't touch i/o ports or switch interrupts
 * off; only the kernel can. what it can do is ask the kernel not to swap the
 * current thread out for a moment, which is all it ever needed interrupts off
 * for: so another craftos thread can't cut in halfway through changing
 * something they share.
 *
 * irq_save asks for that and remembers whether swapping was allowed to begin
 * with, and irq_restore puts it back exactly how it was, so they nest just
 * like the kernel's versions. (interrupts themselves keep coming the whole
 * time; the kernel deals with those.)
 */
static inline uint32_t irq_save(void)
{
    return syscall1(SYS_PREEMPT, 0);
}

static inline void irq_restore(uint32_t allowed)
{
    if (allowed)
        syscall1(SYS_PREEMPT, 1);
}

/* stops this thread for good. */
__attribute__((noreturn)) static inline void halt_forever(void)
{
    for (;;)
        syscall0(SYS_THREAD_EXIT);
}
