// padut.c -- button repeat and analog-to-digital input helpers

#include "common.h"

/*
================
PAD_trig_repeat

Returns a bitmask of the buttons in key that have been held long enough to repeat, and rewinds their hold
counters so they fire again at a steady rate
================
*/
UINT32 PAD_trig_repeat(PADdata *pad, UINT32 key)
{
    UINT32 ret = 0;
    UINT32 i;
    UINT32 j;

    for (i = 0, j = 1; i < 16; i++, j <<= 1) {
        if (j & key) {
            if (pad->hold[i] >= 13U) {
                ret |= j;
                pad->hold[i] = 7;
            }
        }
    }
    return ret;
}

/*
================
PAD_dir_a2d

Turns the left stick and, when f is non-zero, button pressure into 16.16 repeat counters in tbl: entries 0 to 3
are up, right, down and left, 4 to 7 the face buttons and 8 to 11 the shoulder buttons. Returns 1 while the
left stick or directional pressure is active, and 0 otherwise.
================
*/
int PAD_dir_a2d(PADdata *pad, INT32 *tbl, int f)
{
    int x;
    int y;
    int n;
    UINT32 bp0;
    UINT32 bp1;
    UINT32 bp2;

    x = pad->l3h;
    y = pad->l3v;

    bp0 = ((UINT32 *) pad->button_pressure)[0];
    bp1 = ((UINT32 *) pad->button_pressure)[1];
    bp2 = ((UINT32 *) pad->button_pressure)[2];

    if (x >= 64) {
        x -= 64;
    } else if (x <= -64) {
        x += 64;
    } else {
        x = 0;
    }
    if (y >= 64) {
        y -= 64;
    } else if (y <= -64) {
        y += 64;
    } else {
        y = 0;
    }

    if (bp1 && f) {
        n = bp1 & 0xFF;
        if (n) {
            tbl[5] += n * 30000 / 255;
        } else {
            tbl[5] = 0xFFFF;
        }
        n = (bp1 >> 8) & 0xFF;
        if (n) {
            tbl[7] += n * 30000 / 255;
        } else {
            tbl[7] = 0xFFFF;
        }
        n = (bp1 >> 16) & 0xFF;
        if (n) {
            tbl[4] += n * 30000 / 255;
        } else {
            tbl[4] = 0xFFFF;
        }
        n = bp1 >> 24;
        if (n) {
            tbl[6] += n * 30000 / 255;
        } else {
            tbl[6] = 0xFFFF;
        }
    } else if (bp2 && f) {
        n = bp2 & 0xFF;
        if (n) {
            tbl[9] += n * 30000 / 255;
        } else {
            tbl[9] = 0xFFFF;
        }
        n = (bp2 >> 8) & 0xFF;
        if (n) {
            tbl[11] += n * 30000 / 255;
        } else {
            tbl[11] = 0xFFFF;
        }
        n = (bp2 >> 16) & 0xFF;
        if (n) {
            tbl[8] += n * 30000 / 255;
        } else {
            tbl[8] = 0xFFFF;
        }
        n = bp2 >> 24;
        if (n) {
            tbl[10] += n * 30000 / 255;
        } else {
            tbl[10] = 0xFFFF;
        }
    } else {
        tbl[4] = tbl[5] = tbl[6] = tbl[7] = 0xFFFF;
        tbl[8] = tbl[9] = tbl[10] = tbl[11] = 0xFFFF;
    }

    if (x | y) {
        if (x > 0) {
            tbl[1] += x * 20000 / 87;
        } else if (x < 0) {
            tbl[3] += -x * 20000 / 88;
        } else {
            tbl[1] = tbl[3] = 0xFFFF;
        }
        if (y > 0) {
            tbl[2] += y * 20000 / 87;
        } else if (y < 0) {
            tbl[0] += -y * 20000 / 88;
        } else {
            tbl[0] = tbl[2] = 0xFFFF;
        }
        return 1;
    }

    if (bp0 && f) {
        x = bp0 & 0xFF;
        if (x) {
            tbl[1] += x * 30000 / 255;
        } else {
            tbl[1] = 0xFFFF;
        }
        x = (bp0 >> 8) & 0xFF;
        if (x) {
            tbl[3] += x * 30000 / 255;
        } else {
            tbl[3] = 0xFFFF;
        }
        x = (bp0 >> 16) & 0xFF;
        if (x) {
            tbl[0] += x * 30000 / 255;
        } else {
            tbl[0] = 0xFFFF;
        }
        x = bp0 >> 24;
        if (x) {
            tbl[2] += x * 30000 / 255;
        } else {
            tbl[2] = 0xFFFF;
        }
        return 1;
    }

    tbl[0] = tbl[1] = tbl[2] = tbl[3] = 0xFFFF;
    return 0;
}
