#pragma once
#include <stdint.h>

/*
 * an entropy pool, for when we need numbers nobody can guess. every interrupt
 * stirs in the cpu's cycle counter (rdtsc), and its low bits depend on
 * exactly when keys, the mouse, the network and the timer happen to go off.
 * tls hashes the pool to make the random numbers its secret keys come from.
 *
 * it isn't a proper hardware random source, but real interrupt timing (and
 * qemu's) is unpredictable enough for a hobby system.
 */

void random_add(uint32_t value);

/* copies words of the pool out, with a fresh cycle count stirred in first. */
void random_pool(uint32_t *out, int words);

static inline uint32_t rdtsc_low(void)
{
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return lo ^ (hi << 16);
}
