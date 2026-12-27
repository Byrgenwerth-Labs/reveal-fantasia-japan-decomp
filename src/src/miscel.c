// miscel.c -- colour conversion, hexadecimal numbers and changes to menu fields

#include "common.h"

/*
================
MISC_hsv24

Uses the low 12 bits of hue, saturation and brightness to make a 24-bit colour.
The bytes from low to high are red, green and blue, leaving the top byte free for alpha.
================
*/
UINT32 MISC_hsv24(int h, int s, int v)
{
    int r;
    int g;
    int b;

    h &= 0xFFF;
    s &= 0xFFF;
    v &= 0xFFF;

    // In each sixth of the hue circle one component varies between the other two.
    if (h < 0x2AB) {
        h -= 0x155;
        g = 0x800 + h * s / 0x2AB;
        s >>= 1;
        r = 0x800 + s;
        b = 0x7FF - s;
    } else if (h < 0x555) {
        h -= 0x400;
        r = 0x800 - h * s / 0x2AA;
        s >>= 1;
        g = 0x800 + s;
        b = 0x7FF - s;
    } else if (h < 0x800) {
        h -= 0x6AA;
        b = 0x800 + h * s / 0x2AB;
        s >>= 1;
        g = 0x800 + s;
        r = 0x7FF - s;
    } else if (h < 0xAAB) {
        h -= 0x955;
        g = 0x800 - h * s / 0x2AB;
        s >>= 1;
        b = 0x800 + s;
        r = 0x7FF - s;
    } else if (h < 0xD55) {
        h -= 0xC00;
        r = 0x800 + h * s / 0x2AA;
        s >>= 1;
        b = 0x800 + s;
        g = 0x7FF - s;
    } else {
        h -= 0xEAA;
        b = 0x800 - h * s / 0x2AB;
        s >>= 1;
        r = 0x800 + s;
        g = 0x7FF - s;
    }

    if (v < 0x800) {
        r = (r * v) >> 11;
        g = (g * v) >> 11;
        b = (b * v) >> 11;
    } else {
        v -= 0x800;
        r += ((0xFFF - r) * v) >> 11;
        g += ((0xFFF - g) * v) >> 11;
        b += ((0xFFF - b) * v) >> 11;
    }

    return ((((r >> 4) & 0xFF) | (((g >> 4) & 0xFF) << 8)) & 0xFFFF) | (((b >> 4) & 0xFF) << 16);
}

/*
================
MISC_hex2uint

Reads len hexadecimal digits in either case. Returns their value, zero if len is zero or -1 for an invalid digit.
================
*/
int MISC_hex2uint(UINT8 *c, int len)
{
    int i;
    int n;

    for (n = 0; len != 0; c++, len--) {
        if (*c >= '0' && *c <= '9') {
            i = *c - '0';
        } else if (*c >= 'A' && *c <= 'F') {
            i = *c - 'A' + 10;
        } else if (*c >= 'a' && *c <= 'f') {
            i = *c - 'a' + 10;
        } else {
            return -1;
        }
        n = n * 16 + i;
    }
    return n;
}

/*
================
MISC_CompareFLD

Compares a menu field with its saved copy and updates the saved position and colour.
The low byte of the result tells menus when to update their vertices and bits 28 to 31 flag changes to red, green, blue and alpha.
If supplied, flgp accumulates the same bits.
================
*/
UINT32 MISC_CompareFLD(void *now, void *last, void *flgp)
{
    MISCFLD *nt = now;
    MISCFLD *lt = last;
    int f = 0;

    if (nt->x != lt->x) {
        lt->x = nt->x;
        f |= 0x1;
    }
    if (nt->y != lt->y) {
        lt->y = nt->y;
        f |= 0x2;
    }
    // BUG: Both size changes copy x, leaving the saved width and height unchanged.
    if (nt->w != lt->w) {
        lt->x = nt->x;
        f |= 0x1;
    }
    if (nt->h != lt->h) {
        lt->x = nt->x;
        f |= 0x2;
    }
    // BUG: The depth test compares y with the saved z.
    if (nt->y != lt->z) {
        lt->z = nt->z;
        f |= 0x80;
    }

    if (nt->r != lt->r) {
        lt->r = nt->r;
        f |= 0x10000000;
    }
    if (nt->g != lt->g) {
        lt->g = nt->g;
        f |= 0x20000000;
    }
    if (nt->b != lt->b) {
        lt->b = nt->b;
        f |= 0x40000000;
    }
    if (nt->a != lt->a) {
        lt->a = nt->a;
        f |= 0x80000000;
    }

    if (flgp) {
        *(UINT32 *) flgp |= f;
    }
    return f;
}
