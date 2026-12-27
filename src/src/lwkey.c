// lwkey.c -- LightWave keyframe motions: loading and spline interpolation

#include "common.h"

/*
================
LWMotionCalcStep

Computes the six channels of a motion at step and writes them to resVec, using linear or Hermite spline interpolation between surrounding keyframes.
A motion with only one keyframe copies that keyframe directly. The caller must clamp step within the motion's range.
================
*/
void LWMotionCalcStep(LWMotion *mot, float *resVec, float step)
{
    LWKeyFrame *key0;
    LWKeyFrame *key1;
    float t;
    int i;
    int tlength;

    if (mot->keys == 1) {
        memcpy(resVec, mot->keylist->cv, sizeof(LWChanVec));
        return;
    }

    key0 = mot->keylist;
    while (step > key0[1].step) {
        key0++;
    }
    key1 = key0 + 1;
    t = step - key0->step;

    tlength = key1->step - key0->step;
    t /= tlength;

    if (key1->linear) {
        for (i = 0; i < 6; i++) {
            resVec[i] = key0->cv[i] + t * (key1->cv[i] - key0->cv[i]);
        }
    } else {
        float dd0a;
        float dd0b;
        float ds1a;
        float ds1b;
        float adj0;
        float adj1;
        float dd0;
        float ds1;
        float h[4];
        float d10;

        Hermite(h, t);
        dd0a = (1.0f - key0->tens) * (1.0f + key0->cont) * (1.0f + key0->bias);
        dd0b = (1.0f - key0->tens) * (1.0f - key0->cont) * (1.0f - key0->bias);
        ds1a = (1.0f - key1->tens) * (1.0f - key1->cont) * (1.0f + key1->bias);
        ds1b = (1.0f - key1->tens) * (1.0f + key1->cont) * (1.0f - key1->bias);

        if (key0->step != 0) {
            adj0 = (float) tlength / (float) (key1->step - key0[-1].step);
        }
        if (key1->step != mot->steps) {
            adj1 = (float) tlength / (float) (key1[1].step - key0->step);
        }

        for (i = 0; i < 6; i++) {
            d10 = key1->cv[i] - key0->cv[i];

            if (key0->step == 0) {
                dd0 = 0.5f * (dd0a + dd0b) * d10;
            } else {
                dd0 = adj0 * (dd0a * (key0->cv[i] - key0[-1].cv[i]) + dd0b * d10);
            }

            if (key1->step == mot->steps) {
                ds1 = 0.5f * (ds1a + ds1b) * d10;
            } else {
                ds1 = adj1 * (ds1a * d10 + ds1b * (key1[1].cv[i] - key1->cv[i]));
            }

            resVec[i] = key0->cv[i] * h[0] + key1->cv[i] * h[1] + dd0 * h[2] + ds1 * h[3];
        }
    }
}

/*
================
LWKey_create

Replaces a motion's keyframes with those read from a script's data table, starting with the key count followed by eleven 32-bit values per keyframe.
Passing NULL frees any existing keyframes and leaves the motion empty.
================
*/
void LWKey_create(LWMotion *mp, INT32 *data)
{
    if (mp->keylist) {
        Z_Free(mp->keylist);
    }

    if (!data) {
    reset_motion:    // our name
        mp->keys = mp->steps = 0;
        mp->keylist = NULL;
    } else {
        float *p;
        int i;
        LWKeyFrame *q;

        mp->keys = *data;
        mp->steps = 0;
        q = Z_Alloc(mp->keys * sizeof(LWKeyFrame));
        mp->keylist = q;
        if (!q) {
            goto reset_motion;
        }

        p = (float *) (data + 1);

        for (i = 0; i < mp->keys; i++, q++) {
            memcpy(q->cv, p, sizeof(LWChanVec));
            q->step = *(INT32 *) &p[6];
            q->linear = *(INT32 *) &p[7];
            q->tens = p[8];
            q->cont = p[9];
            q->bias = p[10];
            if (q->step > mp->steps) {
                mp->steps = q->step;
            }

            p += 11;
        }
    }
}
