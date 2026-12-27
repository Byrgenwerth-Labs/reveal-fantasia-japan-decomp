// fmath_c.c -- remainder, rounding, splitting, scaling and logarithms of floats

#include "common.h"

/*
================
f_fmod

Remainder of x divided by y, with the sign of x
================
*/
float f_fmod(float x, float y)
{
    float t;

    t = x / y;
    t -= (float) (int) t;
    return y * t;
}

/*
================
f_ceil

Smallest whole number not less than x, as a float. A mistaken bit test makes it return x unchanged for every finite value.
================
*/
float f_ceil(float x)
{
    INT32 i0;
    INT32 j0;

    i0 = *(INT32 *) &x;
    j0 = ((i0 >> 23) & 0xFF) - 0x7F;
    if (j0 < 23) {
        if (j0 < 0) {
            // BUG: 0xF149F2CA is the bit pattern of -1.0e30f and unsigned in C, so this test fails for every value with j0 < 23
            if (i0 > 0xF149F2CA) {
                if (i0 < 0) {
                    i0 = 0x80000000;
                } else if (i0 != 0) {
                    i0 = 0x3F800000;
                }
            }
        } else {
            UINT32 i = 0x007FFFFF >> j0;

            if ((i0 & i) == 0) {
                return x;
            }
            // BUG: as above, this test always fails
            if (i0 > 0xF149F2CA) {
                if (i0 > 0) {
                    i0 += 0x00800000 >> j0;
                }
                i0 &= ~i;
            }
        }
    } else {
        if (j0 == 0x80) {
            return x + x;
        } else {
            return x;
        }
    }
    return *(float *) &i0;
}

/*
================
f_floor

Largest whole number not greater than x, as a float
================
*/
float f_floor(float x)
{
    int t;

    t = (int) x;
    return (float) t <= x ? (float) t : (float) (t - 1);
}

/*
================
i_floor

Largest whole number not greater than x, as an int
================
*/
int i_floor(float x)
{
    int t;

    t = (int) x;
    return t - ((float) t <= x ? 0 : 1);
}

static const float two25 = 33554432.0f;

/*
================
f_frexp

Splits x into a fraction with magnitude in [0.5, 1), keeping x's sign, and a power of two stored in *exp.
Returns x and sets *exp to 0 when x is zero, infinite or NaN.
================
*/
float f_frexp(float x, int *exp)
{
    INT32 hx;
    INT32 ix;

    hx = *(INT32 *) &x;
    ix = 0x7FFFFFFF & hx;
    *exp = 0;
    if (ix == 0 || ix >= 0x7F800000) {
        return x;
    }
    if (ix < 0x00800000) {
        x *= two25;
        hx = *(INT32 *) &x;
        ix = hx & 0x7FFFFFFF;
        *exp = -25;
    }
    *exp += (ix >> 23) - 126;
    *(INT32 *) &x = (hx & 0x807FFFFF) | 0x3F000000;
    return x;
}

/*
================
f_ldexp

Returns x multiplied by 2 to the power exp by adding exp to its exponent field. Clamps underflow to 0 and overflow to infinity with the sign of x.
================
*/
float f_ldexp(float x, int exp)
{
    DWORD t;

    t = ((*(DWORD *) &x >> 23) & 0xFF) + exp;
    if (t & 0xFFFFFF00) {
        if ((int) t < 0) {
            return 0.0f;
        }
        t = (*(DWORD *) &x & 0x80000000) | 0x7F800000;
    } else {
        t = (*(DWORD *) &x & 0x807FFFFF) | (t << 23);
    }
    return *(float *) &t;
}

/*
================
f_modf

Splits value into its whole part, stored in *iptr, and its fractional part, which is returned
================
*/
float f_modf(float value, float *iptr)
{
    int t;

    t = (int) value;
    *iptr = (float) t;
    return value - *iptr;
}

/*
================
i_modf

Splits value into its whole part as an int, stored in *iptr, and its fractional part, which is returned
================
*/
float i_modf(float value, int *iptr)
{
    int t;

    t = (int) value;
    *iptr = t;
    return value - (float) t;
}

/*
================
f_log2

Fast approximation to the base-2 logarithm of val for positive values
================
*/
float f_log2(float val)
{
    int x = *(int *) &val;
    int log_2 = ((x >> 23) & 255) - 128;

    x &= ~(255 << 23);
    x += 127 << 23;
    *(int *) &val = x;

    val = ((-1.0f / 3.0f) * val + 2.0f) * val - 2.0f / 3.0f;

    return val + log_2;
}

/*
================
f_log

Fast approximation to the natural logarithm of val for positive values
================
*/
float f_log(float val)
{
    return f_log2(val) * 0.69314718f;
}
