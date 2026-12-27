// hsv.c -- colours as red, green and blue, and as hue, saturation and value

#include "common.h"

/*
================
rgb_to_hsv

Converts an RGB colour into HSV. The hue goes from 0 to 1, once round: 0 is red, a third green, two thirds blue.
The opacity isn't converted.
================
*/
void rgb_to_hsv(COLORVALUEHSV *d, COLORVALUE *s)
{
    float max;
    float min;

    max = s->r;
    if (max < s->g) {
        max = s->g;
    }
    if (max < s->b) {
        max = s->b;
    }

    min = s->r;
    if (s->g < min) {
        min = s->g;
    }
    if (s->b < min) {
        min = s->b;
    }

    d->v = max;
    if (max != 0.0f) {
        d->s = (max - min) / max;
    } else {
        d->s = 0.0f;
    }

    if (d->s == 0.0f) {
        d->h = 0.0f;
    } else {
        float delta = 1.0f / (max - min);

        if (s->r == max) {
            d->h = (s->g - s->b) * delta;
        } else if (s->g == max) {
            d->h = 2.0f + (s->b - s->r) * delta;
        } else {
            d->h = 4.0f + (s->r - s->g) * delta;
        }

        d->h /= 6.0f;
        if (d->h < 0.0f) {
            d->h += 1.0f;
        }
    }
}

/*
================
hsv_to_rgb

Converts an HSV colour into RGB, with an opacity of 1
================
*/
void hsv_to_rgb(COLORVALUE *d, COLORVALUEHSV *s)
{
    d->a = 1.0f;

    if (s->s == 0.0f) {
        d->r = d->g = d->b = s->v;
    } else {
        float f;
        float h;
        float p;
        float q;
        float t;
        int i;

        h = s->h * 6.0f;
        if (h >= 6.0f) {
            h = 0.0f;
        }
        f = i_modf(h, &i);
        p = s->v * (1.0f - s->s);
        q = s->v * (1.0f - s->s * f);
        t = s->v * (1.0f - s->s * (1.0f - f));

        switch (i) {
        case 0:
            d->r = s->v;
            d->g = t;
            d->b = p;
            break;
        case 1:
            d->r = q;
            d->g = s->v;
            d->b = p;
            break;
        case 2:
            d->r = p;
            d->g = s->v;
            d->b = t;
            break;
        case 3:
            d->r = p;
            d->g = q;
            d->b = s->v;
            break;
        case 4:
            d->r = t;
            d->g = p;
            d->b = s->v;
            break;
        case 5:
            d->r = s->v;
            d->g = p;
            d->b = q;
            break;
        }
    }
}
