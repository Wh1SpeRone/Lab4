/*
 * solver.c - Probe cache geometry and replacement behavior.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

enum { MAX_SET_BITS = 9, MAX_WAYS = 16, POLICY_TRIALS = 40 };

/* After a cold fill, every address must still be resident to pass. */
static int fits(uint32_t stride, int blocks)
{
    cache_flush();
    for (int i = 0; i < blocks; ++i)
        cache_load(i * stride);
    for (int i = 0; i < blocks; ++i) {
        if (!cache_load(i * stride))
            return 0;
    }
    return 1;
}

/* Touch the first resident block before introducing a new one. */
static int survives(uint32_t stride, int ways, uint32_t addr)
{
    cache_flush();
    for (int i = 0; i < ways; ++i)
        cache_load(i * stride);
    cache_load(0);
    cache_load(ways * stride);
    return cache_load(addr);
}

static int replacement_policy(uint32_t stride, int ways)
{
    if (ways == 1)
        return POLICY_LRU;

    int lru = 1;
    int fifo = 1;
    for (int trial = 0; trial < POLICY_TRIALS && (lru || fifo); ++trial) {
        int first = survives(stride, ways, 0);
        int second = survives(stride, ways, stride);
        lru = lru && first && !second;
        fifo = fifo && !first && second;
    }
    if (lru)
        return POLICY_LRU;
    if (fifo)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    uint32_t stride = 1u << (b + MAX_SET_BITS);
    int ways = 1;
    while (ways < MAX_WAYS && fits(stride, ways + 1))
        ++ways;

    int s = 1;
    while (s < MAX_SET_BITS && fits(1u << (b + s), ways + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = replacement_policy(1u << (b + s), ways);
    report(b, s, ways, policy, write_allocate);
}
