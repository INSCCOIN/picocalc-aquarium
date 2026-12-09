/*
 * fixmath.h - the few integer helpers the tank and the fish share. All
 * arithmetic in this program is integer (the RP2040 has no floating point).
 *
 * Author: Thomas Dzubin
 */
#ifndef FIXMATH_H
#define FIXMATH_H

/* A sine of phase 0..255 (a full cycle) as -256..256, from two parabolas. */
static inline int sin_q8(int ph)
{
    ph &= 255;
    int h = ph & 127;
    int v = (h * (128 - h)) >> 4;
    return ph < 128 ? v : -v;
}

/* The half width of a rounded mound of half width rx and height h, at height r
 * above its foot (0 to h): an ellipse, rounded to whole pixels. */
static inline int dome_half(int rx, int h, int r)
{
    int w2 = rx * rx * (h * h - r * r) / (h * h);
    int w = 0;

    while ((2 * w + 1) * (2 * w + 1) <= 4 * w2)
        w++;
    return w;
}

static inline int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int iabs(int v)
{
    return v < 0 ? -v : v;
}

#endif /* FIXMATH_H */
