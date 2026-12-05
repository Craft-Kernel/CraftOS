#pragma once
#include <stdint.h>

/*
 * numbers nobody can guess, for tls's secret keys. the kernel keeps the
 * entropy pool, stirring in the exact timing of every interrupt, and this
 * asks it for a copy (with a fresh cycle count stirred in first).
 */
void random_pool(uint32_t *out, int words);

static inline uint32_t rdtsc_low(void)
{
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return lo ^ (hi << 16);
}
