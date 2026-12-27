// wave.c -- waves for things that pulse or swing: a square one, a triangle and a smooth one, all with a chance element
//
// All have the same parameters. t is the time: one wave takes 2. s bends the way between the two ends: below 0, down to -1, the wave stays
// longer near 0, above 0, up to 1,
// longer near 1. f is by how much the beginning of each half can vary, and a by how much the two ends can. The same t always gives the same number

#include "common.h"

static float rnd(long s);

/*
================
rnd

A random number from 0 to 1, always the same one for the same s
================
*/
static float rnd(long s)
{
    s = (s << 13) ^ s;
    return ((s * (s * s * 15731 + 789221) + 1376312589) & 0x7FFFFFFF) / 2147483647.0f;
}

/*
================
Rwave

The square wave: 0 or 1
================
*/
float Rwave(float t, float s, float f, float a)
{
    int i;
    int j;

    t = i_modf(t, &i);
    j = i + 1;

    if (f != 0.0f) {
        float a;
        float b;

        a = (rnd(i * 17) - 0.5f) * f;
        b = (rnd(j * 17) - 0.5f) * f + 1.0f;
        t = (t - a) / (b - a);
    }

    if (i & 1) {
        i++;
        j--;
        t = 1.0f - t;
    }

    t = s < 0.0f ? (t + s * t) / (1.0f + s * t) : s > 0.0f ? t / (1.0f - s + s * t) : t;
    t = t < 0.5f ? 0.0f : 1.0f;

    if (a != 0.0f) {
        float b;

        b = rnd(j * 97) * a * 0.5f;
        a = rnd(i * 97) * a * 0.5f;
        t = a + t * (1.0f - a - b);
    }

    return t;
}

/*
================
Twave

The triangle: evenly up to 1 and down again
================
*/
float Twave(float t, float s, float f, float a)
{
    int i;
    int j;

    t = i_modf(t, &i);
    j = i + 1;

    if (f != 0.0f) {
        float a;
        float b;

        a = (rnd(i * 17) - 0.5f) * f;
        b = (rnd(j * 17) - 0.5f) * f + 1.0f;
        if (t < a) {
            i--;
            j--;
            t += 1.0f;
            b = a + 1.0f;
            a = (rnd(i * 17) - 0.5f) * f;
        } else if (t > b) {
            i++;
            j++;
            a = b - 1.0f;
            t -= 1.0f;
            b = (rnd(j * 17) - 0.5f) * f + 1.0f;
        }
        t = (t - a) / (b - a);
    }

    if (i & 1) {
        i++;
        j--;
        t = 1.0f - t;
    }

    t = s < 0.0f ? (t + s * t) / (1.0f + s * t) : s > 0.0f ? t / (1.0f - s + s * t) : t;

    if (a != 0.0f) {
        float b;

        b = rnd(j * 97) * a * 0.5f;
        a = rnd(i * 97) * a * 0.5f;
        t = a + t * (1.0f - a - b);
    }

    return t;
}

/*
================
Swave

The smooth wave: like the triangle, but it slows down at both ends
================
*/
float Swave(float t, float s, float f, float a)
{
    int i;
    int j;

    t = i_modf(t, &i);
    j = i + 1;

    if (f != 0.0f) {
        float a;
        float b;

        a = (rnd(i * 17) - 0.5f) * f;
        b = (rnd(j * 17) - 0.5f) * f + 1.0f;
        if (t < a) {
            i--;
            j--;
            t += 1.0f;
            b = a + 1.0f;
            a = (rnd(i * 17) - 0.5f) * f;
        } else if (t > b) {
            i++;
            j++;
            a = b - 1.0f;
            t -= 1.0f;
            b = (rnd(j * 17) - 0.5f) * f + 1.0f;
        }
        t = (t - a) / (b - a);
    }

    if (i & 1) {
        i++;
        j--;
        t = 1.0f - t;
    }

    t = s < 0.0f ? (t + s * t) / (1.0f + s * t) : s > 0.0f ? t / (1.0f - s + s * t) : t;
    t *= t * (3.0f - t - t);

    if (a != 0.0f) {
        float b;

        b = rnd(j * 97) * a * 0.5f;
        a = rnd(i * 97) * a * 0.5f;
        t = a + t * (1.0f - a - b);
    }

    return t;
}
