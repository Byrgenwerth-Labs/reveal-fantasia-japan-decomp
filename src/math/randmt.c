// randmt.c -- Mersenne Twister random number generator

#include "common.h"

static UINT32 reloadMT(void);
static MTwork t = { NULL, -1, { 0 } };

/*
================
MT_seed

Seeds the generator. The same seed always gives the same sequence of random numbers.
================
*/
void MT_seed(UINT32 seed)
{
    UINT32 x = seed | 1;
    UINT32 *s = t.state;
    int j;

    t.left = 0;
    *s++ = x;
    for (j = 624; --j; ) {
        x *= 69069;
        *s++ = x;
    }
}

/*
================
reloadMT

Refills the state table for the next 624 numbers and returns the first one. Seeds the generator with 4357 first if MT_seed has not been called.
================
*/
static UINT32 reloadMT(void)
{
    UINT32 *p0 = t.state;
    UINT32 *p2 = t.state + 2;
    UINT32 *pM = t.state + 397;
    UINT32 s0;
    UINT32 s1;
    int j;

    if (t.left < -1) {
        MT_seed(4357);
    }

    t.left = 623;
    t.next = t.state + 1;

    for (s0 = t.state[0], s1 = t.state[1], j = 228; --j; s0 = s1, s1 = *p2++) {
        *p0++ = *pM++ ^ (((s0 & 0x80000000) | (s1 & 0x7FFFFFFF)) >> 1) ^ ((s1 & 1) ? 0x9908B0DF : 0);
    }

    for (pM = t.state, j = 397; --j; s0 = s1, s1 = *p2++) {
        *p0++ = *pM++ ^ (((s0 & 0x80000000) | (s1 & 0x7FFFFFFF)) >> 1) ^ ((s1 & 1) ? 0x9908B0DF : 0);
    }

    s1 = t.state[0];
    *p0 = *pM ^ (((s0 & 0x80000000) | (s1 & 0x7FFFFFFF)) >> 1) ^ ((s1 & 1) ? 0x9908B0DF : 0);
    s1 ^= s1 >> 11;
    s1 ^= (s1 << 7) & 0x9D2C5680;
    s1 ^= (s1 << 15) & 0xEFC60000;
    return s1 ^ (s1 >> 18);
}

/*
================
MT_rand32

Returns a random 32-bit unsigned integer
================
*/
UINT32 MT_rand32(void)
{
    UINT32 y;

    if (--t.left < 0) {
        return reloadMT();
    }

    y = *t.next++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    return y ^ (y >> 18);
}

/*
================
MT_rand

Returns a random integer from 0 to 32767
================
*/
UINT32 MT_rand(void)
{
    UINT32 y;

    if (--t.left < 0) {
        return reloadMT() & 0x7FFF;
    }

    y = *t.next++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    return (y ^ (y >> 18)) & 0x7FFF;
}

/*
================
MT_randf

Returns a random float from 0 to 1
================
*/
float MT_randf(void)
{
    UINT32 y;

    if (--t.left < 0) {
        return reloadMT() * (1.0f / 4294967296.0f);
    }

    y = *t.next++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    return (y ^ (y >> 18)) * (1.0f / 4294967296.0f);
}
