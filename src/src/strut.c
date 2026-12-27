// strut.c -- formats numbers, converts Japanese character codes and measures strings

#include "common.h"

static void *STR_dec2str_f(UINT8 *s, UINT32 n, INT32 l, UINT32 f, int sgn);

// The integer conversions write backwards from the terminator at s[31]. The digits, sign, padding and prefix must fit in 31 bytes.
// The width l sets the minimum field size. With 0x04 in f, a nonzero width also limits the digits and sign.
// The other flags request a plus sign (0x01), zero padding (0x02), uppercase hex digits (0x08) and a leading 0 or 0x (0x10).

/*
================
STR_udec2str

Returns the start of the unsigned decimal string in s. If the number is too large for the field, each digit becomes a nine.
================
*/
void *STR_udec2str(UINT8 *s, UINT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int cs = (f & 0x04) && l ? l : 31;

    if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n /= 10, cs--) {
            // This never holds: the loop has just tested n. The game tests it twice in all these functions.
            if (!n) {
                break;
            }
            c--;
            nl++;
            *c = '0' + n % 10;
        }
    }
    if (n) {
        char *d = (char *) c;

        while (*d) {
            *d++ = '9';
        }
    }

    if (f & 0x02) {
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_dec2str

Returns the start of the signed decimal string in s. The sign counts toward the width and precedes any padding zeros.
================
*/
void *STR_dec2str(UINT8 *s, INT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int sgn = n < 0;
    int cs = (f & 0x04) && l ? l : 31;

    if (sgn) {
        n = -n;
        l--;
        cs--;
    } else if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n /= 10, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            *c = '0' + n % 10;
        }
    }
    if (n) {
        char *d = (char *) c;

        while (*d) {
            *d++ = '9';
        }
    }

    if (f & 0x02) {
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_uoct2str

Returns the start of the octal string in s. A negative number or one too large for the field fills the available digits with sevens.
================
*/
void *STR_uoct2str(UINT8 *s, INT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int cs = (f & 0x04) && l ? l : 31;

    if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n >>= 3, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            *c = '0' + (n & 0x07);
        }
    }
    if (n) {
        char *d = (char *) c;

        while (*d) {
            *d++ = '7';
        }
    }

    if (f & 0x02) {
        if (f & 0x10) {
            *--c = '0';
            nl++;
        }
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (f & 0x10) {
            *--c = '0';
        }
        if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_oct2str

Returns the start of the signed octal string in s. The optional leading zero counts toward the width only with zero padding.
================
*/
void *STR_oct2str(UINT8 *s, INT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int sgn = n < 0;
    int cs = (f & 0x04) && l ? l : 31;

    if (sgn) {
        n = -n;
        l--;
        cs--;
    } else if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n >>= 3, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            *c = '0' + (n & 0x07);
        }
    }
    if (n) {
        char *d = (char *) c;

        while (*d) {
            *d++ = '7';
        }
    }

    if (f & 0x02) {
        if (f & 0x10) {
            *--c = '0';
            nl++;
        }
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (f & 0x10) {
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_uhex2str

Returns the start of the unsigned hexadecimal string in s. The optional prefix is 0x even with uppercase digits.
================
*/
void *STR_uhex2str(UINT8 *s, UINT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int cs = (f & 0x04) && l ? l : 31;
    int upf;
    int i;

    upf = (f & 0x08) != 0;
    if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n >>= 4, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            i = n & 0x0F;
            if (i < 10) {
                *c = '0' + i;
            } else if (upf) {
                *c = 'A' + i - 10;
            } else {
                *c = 'a' + i - 10;
            }
        }
    }
    if (n) {
        char *d = (char *) c;

        for (; *d; d++) {
            if (upf) {
                *d = 'F';
            } else {
                *d = 'f';
            }
        }
    }

    if (f & 0x02) {
        if (f & 0x10) {
            *--c = 'x';
            *--c = '0';
            nl += 2;
        }
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (f & 0x10) {
            *--c = 'x';
            *--c = '0';
        }
        if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_hex2str

Returns the start of the signed hexadecimal string in s. A minus sign precedes any padding zeros and the optional 0x prefix.
================
*/
void *STR_hex2str(UINT8 *s, INT32 n, INT32 l, UINT32 f)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int sgn = n < 0;
    int cs = (f & 0x04) && l ? l : 31;
    int upf;
    int i;

    upf = (f & 0x08) != 0;
    if (sgn) {
        n = -n;
        l--;
        cs--;
    } else if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n >>= 4, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            i = n & 0x0F;
            if (i < 10) {
                *c = '0' + i;
            } else if (upf) {
                *c = 'A' + i - 10;
            } else {
                *c = 'a' + i - 10;
            }
        }
    }
    if (n) {
        char *d = (char *) c;

        for (; *d; d++) {
            if (upf) {
                *d = 'F';
            } else {
                *d = 'f';
            }
        }
    }

    if (f & 0x02) {
        if (f & 0x10) {
            *--c = 'x';
            *--c = '0';
            nl += 2;
        }
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (f & 0x10) {
            *--c = 'x';
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_dec2str_f

Returns the start of the whole part of a float in s, leaving s[31] for the decimal point.
The caller passes the magnitude in n and the sign separately in sgn.
Only the plus flag reserves a column for the sign, even for negative numbers.
================
*/
static void *STR_dec2str_f(UINT8 *s, UINT32 n, INT32 l, UINT32 f, int sgn)
{
    UINT8 *c = s + 31;
    int nl = 0;
    int cs = (f & 0x04) && l ? l : 31;

    if (f & 0x01) {
        l--;
        cs--;
    }

    *c = 0;
    if (!n) {
        *--c = '0';
        if (!l) {
            return c;
        }
        nl = 1;
    } else {
        for (; n && cs; n /= 10, cs--) {
            if (!n) {
                break;
            }
            c--;
            nl++;
            *c = '0' + n % 10;
        }
    }
    if (n) {
        char *d = (char *) c;

        while (*d) {
            *d++ = '9';
        }
    }

    if (f & 0x02) {
        for (; nl < l; nl++) {
            *--c = '0';
        }
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
    } else {
        if (sgn) {
            *--c = '-';
        } else if (f & 0x01) {
            *--c = '+';
        }
        for (; nl < l; nl++) {
            *--c = ' ';
        }
    }
    return c;
}

/*
================
STR_float2str

Returns the start of the decimal string in s. The low 16 bits of l give the width of the whole part and the high 16 give the
number of fractional digits. Leave room after s[31] for those digits and the terminating zero.
================
*/
void *STR_float2str(UINT8 *s, float n, INT32 l, UINT32 f)
{
    UINT8 *c;
    UINT8 *d = s + 31;
    UINT32 l2 = l >> 16;
    float fn;
    int sgn;
    int dn;

    l &= 0xFFFF;

    // The bits of n as a whole number are negative for every negative n, even for -0.
    __asm__("mfc1 %0, %1" : "=r"(sgn) : "f"(n));
    if (sgn < 0) {
        n = -n;
    } else {
        sgn = 0;
    }

    // dn gets the whole part of n, and fn the same as a float.
    __asm__(
            "cvt.w.s $f0, %2\n"
            "mfc1 %0, $f0\n"
            "cvt.s.w %1, $f0" : "=r"(dn), "=f"(fn) : "f"(n) : "$f0");
    n -= fn;

    c = STR_dec2str_f(s, abs(dn), l, f, sgn);

    // A nonzero fraction gets a decimal point even when no digits follow it.
    if (n == 0.0f && !l2) {
        return c;
    }

    *d = '.';
    for (; l2; l2--) {
        n *= 10.0f;
        __asm__(
                "cvt.w.s $f0, %2\n"
                "mfc1 %0, $f0\n"
                "cvt.s.w %1, $f0" : "=r"(dn), "=f"(fn) : "f"(n) : "$f0");
        n -= fn;
        *++d = '0' + abs(dn);
    }
    *++d = 0;
    return c;
}

/*
================
STR_jis2ktn

Returns the font position for a JIS character, with the row in the high byte and the column in the low byte.
Rows and columns both start at one.
================
*/
int STR_jis2ktn(int c)
{
    return c - 0x2020;
}

/*
================
STR_ktn2jis

Returns the JIS code for a font position with the row in the high byte and the column in the low byte
================
*/
int STR_ktn2jis(int c)
{
    return c + 0x2020;
}

/*
================
STR_jis2sjis

Returns the two-byte Shift-JIS code for a JIS character, with the lead byte in bits 8 through 15
================
*/
int STR_jis2sjis(int c)
{
    int r;
    int ch = c >> 8;
    int cl = c & 0xFF;

    // Two JIS rows share a lead byte. The first row skips 0x7F.
    if (ch & 1) {
        if (cl >= 0x60) {
            r = cl + 0x20;
        } else {
            r = cl + 0x1F;
        }
    } else {
        r = cl + 0x7E;
    }

    ch = (ch - 1) >> 1;
    if (ch < 0x2F) {
        r += (ch + 0x71) << 8;
    } else {
        r += (ch + 0xB1) << 8;
    }

    return r;
}

/*
================
STR_ktn2sjis

Returns the two-byte Shift-JIS code for a font position with the row in the high byte and the column in the low byte
================
*/
int STR_ktn2sjis(int c)
{
    int r;
    int ch = c >> 8;
    int cl = c & 0xFF;

    ch += 0x20;
    cl += 0x20;

    if (ch & 1) {
        if (cl >= 0x60) {
            r = cl + 0x20;
        } else {
            r = cl + 0x1F;
        }
    } else {
        r = cl + 0x7E;
    }

    ch = (ch - 1) >> 1;
    if (ch < 0x2F) {
        r += (ch + 0x71) << 8;
    } else {
        r += (ch + 0xB1) << 8;
    }

    return r;
}

/*
================
STR_sjis2jis

Returns the JIS code for a two-byte Shift-JIS character with the lead byte in bits 8 through 15
================
*/
int STR_sjis2jis(int c)
{
    int r;
    int ch = c >> 8;
    int cl = c & 0xFF;

    r = (ch < 0xA0 ? ch - 0x71 : ch - 0xB1) << 9;

    // Close the gap at 0x7F before choosing the row.
    if (cl >= 0x80) {
        cl--;
    }
    r += 0x0100;
    if (cl < 0x9E) {
        r -= 0x1F;
        r += cl;
    } else {
        r += 0x83;
        r += cl;
    }

    return r;
}

/*
================
STR_sjis2ktn

Returns the font position for a two-byte Shift-JIS character, with the row in the high byte and the column in the low byte
================
*/
int STR_sjis2ktn(int c)
{
    int r;
    int ch = c >> 8;
    int cl = c & 0xFF;

    r = (ch < 0xA0 ? ch - 0x71 : ch - 0xB1) << 9;

    if (cl >= 0x80) {
        cl--;
    }
    r += 0x0100;
    if (cl < 0x9E) {
        r -= 0x1F;
    } else {
        r += 0x83;
    }
    r += cl;

    return r - 0x2020;
}

/*
================
STR_ank2ktn

Returns the packed row and column for a single-byte character, or c1 unchanged if it has no mapping.
Pass the following byte in c2, or zero at the end of the string.
A negative result means the kana combines with the following mark, so use the absolute value and consume both bytes.
================
*/
int STR_ank2ktn(int c1, int c2)
{
    switch (c1) {
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
    case 'G': case 'H': case 'I': case 'J': case 'K': case 'L':
    case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R':
    case 'S': case 'T': case 'U': case 'V': case 'W': case 'X':
    case 'Y': case 'Z':
    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
    case 'g': case 'h': case 'i': case 'j': case 'k': case 'l':
    case 'm': case 'n': case 'o': case 'p': case 'q': case 'r':
    case 's': case 't': case 'u': case 'v': case 'w': case 'x':
    case 'y': case 'z':
        return c1 + 0x02E0;

    case ' ':  return 0x0101;
    case '!':  return 0x010A;
    case '"':  return 0x0129;
    case '#':  return 0x0154;
    case '$':  return 0x0150;
    case '%':  return 0x0153;
    case '&':  return 0x0155;
    case '\'': return 0x0127;
    case '(':  return 0x012A;
    case ')':  return 0x012B;
    case '*':  return 0x0156;
    case '+':  return 0x013C;
    case ',':  return 0x0104;
    case '-':  return 0x013D;
    case '.':  return 0x0105;
    case '/':  return 0x011F;
    case ':':  return 0x0107;
    case ';':  return 0x0108;
    case '<':  return 0x0143;
    case '=':  return 0x0141;
    case '>':  return 0x0144;
    case '?':  return 0x0109;
    case '@':  return 0x0157;
    case '[':  return 0x012E;
    case '\\': return 0x0120;
    case ']':  return 0x012F;
    case '^':  return 0x0110;
    case '_':  return 0x0112;
    case '`':  return 0x0126;
    case '{':  return 0x0130;
    case '|':  return 0x0123;
    case '}':  return 0x0131;
    case '~':  return 0x0121;

    // Half-width punctuation and katakana. The voicing marks are 0xDE and 0xDF.
    case 0xA1: return 0x0103;
    case 0xA2: return 0x0136;
    case 0xA3: return 0x0137;
    case 0xA4: return 0x0102;
    case 0xA5: return 0x0106;
    case 0xA6: return 0x0552;
    case 0xA7: return 0x0501;
    case 0xA8: return 0x0503;
    case 0xA9: return 0x0505;
    case 0xAA: return 0x0507;
    case 0xAB: return 0x0509;
    case 0xAC: return 0x0543;
    case 0xAD: return 0x0545;
    case 0xAE: return 0x0547;
    case 0xAF: return 0x0523;
    case 0xB0: return 0x011C;
    case 0xB1: return 0x0502;
    case 0xB2: return 0x0504;
    case 0xB3: return c2 == 0xDE ? -0x0554 : 0x0506;
    case 0xB4: return 0x0508;
    case 0xB5: return 0x050A;
    case 0xB6: return c2 == 0xDE ? -0x050C : 0x050B;
    case 0xB7: return c2 == 0xDE ? -0x050E : 0x050D;
    case 0xB8: return c2 == 0xDE ? -0x0510 : 0x050F;
    case 0xB9: return c2 == 0xDE ? -0x0512 : 0x0511;
    case 0xBA: return c2 == 0xDE ? -0x0514 : 0x0513;
    case 0xBB: return c2 == 0xDE ? -0x0516 : 0x0515;
    case 0xBC: return c2 == 0xDE ? -0x0518 : 0x0517;
    case 0xBD: return c2 == 0xDE ? -0x051A : 0x0519;
    case 0xBE: return c2 == 0xDE ? -0x051C : 0x051B;
    case 0xBF: return c2 == 0xDE ? -0x051E : 0x051D;
    case 0xC0: return c2 == 0xDE ? -0x0520 : 0x051F;
    case 0xC1: return c2 == 0xDE ? -0x0522 : 0x0521;
    case 0xC2: return c2 == 0xDE ? -0x0525 : 0x0524;
    case 0xC3: return c2 == 0xDE ? -0x0527 : 0x0526;
    case 0xC4: return c2 == 0xDE ? -0x0529 : 0x0528;
    case 0xC5: return 0x052A;
    case 0xC6: return 0x052B;
    case 0xC7: return 0x052C;
    case 0xC8: return 0x052D;
    case 0xC9: return 0x052E;
    case 0xCA: return c2 == 0xDE ? -0x0530 : c2 == 0xDF ? -0x0531 : 0x052F;
    case 0xCB: return c2 == 0xDE ? -0x0533 : c2 == 0xDF ? -0x0534 : 0x0532;
    case 0xCC: return c2 == 0xDE ? -0x0536 : c2 == 0xDF ? -0x0537 : 0x0535;
    case 0xCD: return c2 == 0xDE ? -0x0539 : c2 == 0xDF ? -0x053A : 0x0538;
    case 0xCE: return c2 == 0xDE ? -0x053C : c2 == 0xDF ? -0x053D : 0x053B;
    case 0xCF: return 0x053E;
    case 0xD0: return 0x053F;
    case 0xD1: return 0x0540;
    case 0xD2: return 0x0541;
    case 0xD3: return 0x0542;
    case 0xD4: return 0x0544;
    case 0xD5: return 0x0546;
    case 0xD6: return 0x0548;
    case 0xD7: return 0x0549;
    case 0xD8: return 0x054A;
    case 0xD9: return 0x054B;
    case 0xDA: return 0x054C;
    case 0xDB: return 0x054D;
    case 0xDC: return 0x054F;
    case 0xDD: return 0x0553;
    case 0xDE: return 0x010B;
    case 0xDF: return 0x010C;
    }
    return c1;
}

/*
================
STR_length

Returns the byte count when mode is zero and counts two bytes per character otherwise.
An incomplete Shift-JIS pair at the end contributes nothing. Control bytes from 0x01 through 0x1F stall the loop.
================
*/
int STR_length(UINT8 *s, int mode)
{
    int i = 0;

    while (*s) {
        switch (*s >> 4) {
        case 0x0:
        case 0x1:
            // BUG: The loop reads the same control byte again.
            break;
        case 0x8:
        case 0x9:
        case 0xE:
        case 0xF:
            if (!s[1]) {
                return i;
            }
            s += 2;
            i += 2;
            break;
        default:
            s++;
            if (mode) {
                i += 2;
            } else {
                i++;
            }
            break;
        }
    }
    return i;
}
