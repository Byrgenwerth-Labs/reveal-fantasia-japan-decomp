// fade.c -- screen fades and wipes

#include "common.h"

/*
================
FADE_create

Returns a new full-screen fade, initially switched off, or NULL if the fade cannot be allocated
================
*/
FADE *FADE_create(void)
{
    FADE *p = Z_Alloc(sizeof(FADE));

    if (p) {
        memset(p, 0, sizeof(FADE));
        p->t = 1.0f;
        p->current.r = 0.0f;
        p->current.g = 0.0f;
        p->current.b = 0.0f;
        p->current.a = 0.0f;
        p->source.r = 0.0f;
        p->source.g = 0.0f;
        p->source.b = 0.0f;
        p->source.a = 0.0f;
        p->destination.r = 0.0f;
        p->destination.g = 0.0f;
        p->destination.b = 0.0f;
        p->destination.a = 0.0f;
        FADE_change(p, 1, 0);
    }
    return p;
}

/*
================
FADE_close

Frees the fade and any storage its wipe pattern uses
================
*/
void FADE_close(FADE *fp)
{
    if (fp->ext) {
        Z_Free(fp->ext);
    }
    Z_Free(fp);
}

/*
================
FADE_set_fade

Starts a fade from source to destination over the given number of seconds.
In HSV mode the r, g and b fields hold hue, saturation and value.
Pass NULL for either colour to switch the fade off.
================
*/
void FADE_set_fade(FADE *fp, COLORVALUE *destination, COLORVALUE *source, float time)
{
    if (!destination || !source) {
        fp->enable = FALSE;
    } else {
        fp->source = *source;
        fp->destination = *destination;
        fp->maxTime = time;
        fp->curTime = fp->t = 0.0f;
        fp->enable = TRUE;

        if (fp->cmode) {
            int sh = fp->source.r * 4096.0f;    // our name
            int ss;
            int sv;
            int dh;
            int ds;
            int dv;
            int sa;
            int da;

            ss = fp->source.g * 4095.0f;
            ss = MIN(MAX(ss, 0), 4095);
            sv = fp->source.b * 4095.0f;
            sv = MIN(MAX(sv, 0), 4095);

            dh = fp->destination.r * 4096.0f;
            ds = fp->destination.g * 4095.0f;
            ds = MIN(MAX(ds, 0), 4095);
            dv = fp->destination.b * 4095.0f;
            dv = MIN(MAX(dv, 0), 4095);

            sa = fp->source.a * 128.0f;
            sa = MIN(MAX(sa, 0), 128);
            da = fp->destination.a * 128.0f;
            da = MIN(MAX(da, 0), 128);

            fp->srccol = MISC_hsv24(sh, ss, sv) | ((UINT32) sa << 24);
            fp->destcol = MISC_hsv24(dh, ds, dv) | ((UINT32) da << 24);
        } else {
            int sr = fp->source.r * 255.0f;
            int sg;
            int sb;
            int dr;
            int dg;
            int db;
            int sa;
            int da;

            sr = MIN(MAX(sr, 0), 255);
            sg = fp->source.g * 255.0f;
            sg = MIN(MAX(sg, 0), 255);
            sb = fp->source.b * 255.0f;
            sb = MIN(MAX(sb, 0), 255);

            dr = fp->destination.r * 255.0f;
            dr = MIN(MAX(dr, 0), 255);
            dg = fp->destination.g * 255.0f;
            dg = MIN(MAX(dg, 0), 255);
            db = fp->destination.b * 255.0f;
            db = MIN(MAX(db, 0), 255);

            sa = fp->source.a * 128.0f;
            sa = MIN(MAX(sa, 0), 128);
            da = fp->destination.a * 128.0f;
            da = MIN(MAX(da, 0), 128);

            // Full opacity sets the top bit of the packed colour.
            fp->srccol = sr | (sg << 8) | ((UINT32) (sb | (sa << 8)) << 16);
            fp->destcol = dr | (dg << 8) | ((UINT32) (db | (da << 8)) << 16);
        }
    }
}

/*
================
FADE_set_fade_prm

Starts a fade from source to the colour in prm, using its wipe pattern, colour mode, duration and interpolation
================
*/
void FADE_set_fade_prm(FADE *fp, FADEPRM *prm, COLORVALUE *source)
{
    FADE_change(fp, prm->wmode, prm->cmode);
    fp->interp_type = prm->imode;
    FADE_set_fade(fp, &prm->col, source, prm->time);
}

/*
================
FADE_finished

Returns true when the fade is off or has reached the end. Reaching the end leaves drawing enabled.
================
*/
BOOL FADE_finished(FADE *fp)
{
    return !fp->enable || fp->t >= 1.0f;
}

/*
================
FADE_enable

Hides and pauses the fade when switched off, or resumes it from the same point when switched on
================
*/
void FADE_enable(FADE *fp, BOOL enable)
{
    fp->enable = enable;
}

/*
================
FADE_update

Advances the fade and its wipe pattern by dtime ticks at 60 ticks per second.
A duration of zero or less ends the fade on the first update and leaves the current colour unchanged.
================
*/
void FADE_update(FADE *fp, int dtime)
{
    float fTime = dtime * (1.0f / 60.0f);
    int a;    // our name

    if (!fp->enable) {
        return;
    }

    if (fp->maxTime > 0.0f && fp->curTime < fp->maxTime) {
        fp->curTime += fTime;
        if (fp->curTime >= fp->maxTime) {
            fp->t = 1.0f;
        } else {
            fp->t = fp->curTime / fp->maxTime;
        }

        switch (fp->interp_type) {
        case 0:
            fp->current.r = (fp->destination.r - fp->source.r) * fp->t + fp->source.r;
            fp->current.g = (fp->destination.g - fp->source.g) * fp->t + fp->source.g;
            fp->current.b = (fp->destination.b - fp->source.b) * fp->t + fp->source.b;
            fp->current.a = (fp->destination.a - fp->source.a) * fp->t + fp->source.a;
            break;

        case 1: {
            float s = f_sin(fp->t * 1.5707964f);             // pi / 2

            fp->current.r = (fp->destination.r - fp->source.r) * s + fp->source.r;
            fp->current.g = (fp->destination.g - fp->source.g) * s + fp->source.g;
            fp->current.b = (fp->destination.b - fp->source.b) * s + fp->source.b;
            fp->current.a = (fp->destination.a - fp->source.a) * s + fp->source.a;
            break;
        }

        // Modes 3 and 4 apply the curve to each channel after interpolation.
        case 3:
            fp->current.r = (fp->destination.r - fp->source.r) * fp->t + fp->source.r;
            fp->current.g = (fp->destination.g - fp->source.g) * fp->t + fp->source.g;
            fp->current.b = (fp->destination.b - fp->source.b) * fp->t + fp->source.b;
            fp->current.a = (fp->destination.a - fp->source.a) * fp->t + fp->source.a;
            fp->current.r = 1.0f - (1.0f - fp->current.r) * (1.0f - fp->current.r);
            fp->current.g = 1.0f - (1.0f - fp->current.g) * (1.0f - fp->current.g);
            fp->current.b = 1.0f - (1.0f - fp->current.b) * (1.0f - fp->current.b);
            fp->current.a = 1.0f - (1.0f - fp->current.a) * (1.0f - fp->current.a);
            break;

        case 4:
            fp->current.r = (fp->destination.r - fp->source.r) * fp->t + fp->source.r;
            fp->current.g = (fp->destination.g - fp->source.g) * fp->t + fp->source.g;
            fp->current.b = (fp->destination.b - fp->source.b) * fp->t + fp->source.b;
            fp->current.a = (fp->destination.a - fp->source.a) * fp->t + fp->source.a;
            fp->current.r *= fp->current.r;
            fp->current.g *= fp->current.g;
            fp->current.b *= fp->current.b;
            fp->current.a *= fp->current.a;
            break;
        }
    } else {
        fp->t = 1.0f;
    }

    if (fp->cmode) {
        int h = fp->current.r * 4096.0f;    // our name
        int s;
        int v;

        s = fp->current.g * 4095.0f;
        s = MIN(MAX(s, 0), 4095);
        v = fp->current.b * 4095.0f;
        v = MIN(MAX(v, 0), 4095);

        FLD_RGBA(fp->nf) = MISC_hsv24(h, s, v);
    } else {
        int r = fp->current.r * 255.0f;
        int g = fp->current.g * 255.0f;
        int b = fp->current.b * 255.0f;

        r = MAX(r, 0);
        fp->nf.r = MIN(r, 255);
        g = MAX(g, 0);
        fp->nf.g = MIN(g, 255);
        b = MAX(b, 0);
        fp->nf.b = MIN(b, 255);
    }
    a = fp->current.a * 128.0f;
    a = MAX(a, 0);
    fp->nf.a = MIN(a, 128);

    if (fp->ctrl) {
        ((void (*)(void *, float)) fp->ctrl)(fp, fTime);
    }
}

/*
================
FADE_render

Draws the fade over the scene before the menus. An enabled fade waits for the graphics hardware even if it has no pattern to draw.
================
*/
void FADE_render(FADE *fp)
{
    if (!fp->enable) {
        return;
    }

    while (is_dma_busy(SCE_DMA_VIF1)) {
        continue;
    }
    while (isvu1_busy()) {
        continue;
    }
    sceGsSyncPath(0, 0);

    if (fp->draw) {
        ((void (*)(void *, float)) fp->draw)(fp, 0.0f);
    }
}

/*
================
FADE_change

Changes the wipe pattern without restarting the fade timer. A colour mode of zero selects RGB and any other value selects HSV.
Only wipe modes 1 through 7 draw anything.
================
*/
void FADE_change(FADE *fp, int wmode, int cmode)
{
    if (fp->ext) {
        Z_Free(fp->ext);
        fp->ext = NULL;
    }

    fp->nf.x = 0x8000;
    fp->nf.y = 0x8000;
    fp->nf.w = 256;
    fp->nf.h = 256;
    fp->nf.z = 0xFFFFFF;
    fp->lf.x = fp->lf.y = fp->lf.z = 999999;
    fp->lf.w = fp->lf.h = 256;

    fp->nf.r = fp->current.r * 255.0f;
    fp->nf.g = fp->current.g * 255.0f;
    fp->nf.b = fp->current.b * 255.0f;
    fp->nf.a = fp->current.a * 128.0f;

    // An unchanged colour should still count as new on the first draw.
    fp->lf.r = ~fp->nf.r;
    fp->lf.g = ~fp->nf.g;
    fp->lf.b = ~fp->nf.b;
    fp->lf.a = ~fp->nf.a;

    fp->wmode = wmode;
    fp->cmode = cmode;

    switch (wmode) {
    case 1:
        FADE_STD_init(fp);
        break;
    case 2:
        FADE_WVR_init(fp);
        break;
    case 3:
        FADE_WVL_init(fp);
        break;
    case 4:
        FADE_CID_init(fp);
        break;
    case 5:
        FADE_CIC_init(fp);
        break;
    case 6:
        FADE_COD_init(fp);
        break;
    case 7:
        FADE_COC_init(fp);
        break;
    default:
        fp->ctrl = NULL;
        fp->draw = NULL;
        break;
    }
}
