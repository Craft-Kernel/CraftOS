#pragma once
#include <stdint.h>

/*
 * starting craftos, and starting it again when it stops.
 *
 * craftos is built as its own program (craftos.elf), and a copy of it is
 * built into the kernel. os_run loads it into its own memory and starts its
 * first thread in ring 3, then sits and watches: if craftos crashes, or asks
 * to be stopped, or all its threads end, the kernel says what happened and
 * starts a fresh copy. it never comes back.
 */
void os_run(void) __attribute__((noreturn));

/*
 * craftos went wrong: a cpu exception in ring 3, or it gave up on its own
 * (with eip and the faulting address both 0). every craftos thread gets
 * stopped straight away, and os_run takes it from there.
 */
void os_fault(const char *reason, uint32_t eip, uint32_t addr);
