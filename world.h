/*
 * world.h - small helpers every part of the ocean shares: the world wraps
 * round sideways, so distances and positions along it are taken the short
 * way round; and a tiny random number generator each module keeps its own
 * copy of.
 */
#ifndef OCEAN_WORLD_H
#define OCEAN_WORLD_H

#include <stdint.h>

#include "aquarium_const.h"

/* x brought into 0 .. WORLD_W - 1 */
static inline int wrap_x(int x)
{
    x %= WORLD_W;
    return x < 0 ? x + WORLD_W : x;
}

/* the way from a to b along the world, the short way round (negative: left) */
static inline int wrap_dx(int a, int b)
{
    int d = wrap_x(b - a);

    return d > WORLD_W / 2 ? d - WORLD_W : d;
}

/* the same in 1/256 pixel */
static inline int32_t wrap_x256(int32_t x)
{
    const int32_t w = (int32_t)WORLD_W * 256;

    x %= w;
    return x < 0 ? x + w : x;
}

/* xorshift: a seed of 0 is turned into 1 */
static inline uint32_t rng_next(uint32_t *s)
{
    uint32_t v = *s ? *s : 1u;

    v ^= v << 13;
    v ^= v >> 17;
    v ^= v << 5;
    *s = v;
    return v;
}

static inline int rng_range(uint32_t *s, int lo, int hi)
{
    return hi <= lo ? lo : lo + (int)(rng_next(s) % (uint32_t)(hi - lo + 1));
}

#endif /* OCEAN_WORLD_H */
