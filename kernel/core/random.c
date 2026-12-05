#include <io.h>
#include <random.h>

/*
 * the entropy pool: 32 words of randomness, built up from the exact timing of
 * interrupts. new values go into the words in turn, and each one gets mixed
 * with what was already there and the word before it, so the pool keeps a bit
 * of everything it's ever been fed rather than just the latest values.
 */

#define POOL 32

static uint32_t pool[POOL] = { 0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A };
static unsigned next;

static uint32_t rotl(uint32_t x, int n)
{
    return x << n | x >> (32 - n);
}

void random_add(uint32_t value)
{
    unsigned i = next++ % POOL;
    uint32_t prev = pool[(i + POOL - 1) % POOL];
    pool[i] = rotl(pool[i], 7) ^ value ^ (prev * 0x9E3779B1u);
}

void random_pool(uint32_t *out, int words)
{
    uint32_t flags = irq_save();
    random_add(rdtsc_low());
    for (int i = 0; i < words; i++)
        out[i] = pool[i % POOL];
    irq_restore(flags);
}
