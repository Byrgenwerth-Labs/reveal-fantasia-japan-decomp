// fadeptn.c -- screen fades and wipes

#include "common.h"

/*
================
FADE_STD_init

Sets up a fade that covers the whole screen with one colour
================
*/
void FADE_STD_init(FADE *fp)
{
    FADESTD *xt = Z_Alloc(sizeof(FADESTD));

    memset(xt, 0, sizeof(FADESTD));

    fp->ctrl = (FADEHOOK) FADE_STD_ctrl;
    fp->draw = (FADEHOOK) FADE_STD_draw;
    fp->ext = xt;
}

/*
================
FADE_STD_ctrl

Does nothing because the plain fade needs only the current colour
================
*/
void FADE_STD_ctrl(void *fade, float time)
{
}

/*
================
FADE_STD_draw

Draws the current fade colour over the screen unless it is fully transparent
================
*/
void FADE_STD_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADESTD *xt = fp->ext;
    UINT32 rgba;
    int alp = fp->nf.a;

    if (alp == 0) {
        return;
    }

    if (MISC_CompareFLD(&fp->nf, &fp->lf, NULL) & 0xFF) {
        TXS_updvtx2(xt->v, &fp->nf, -320 * 16, -112 * 16, 640 * 16, 224 * 16);
    }

    rgba = FLD_RGBA(fp->nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_f(xt->v, GRB_RECT, rgba);
    GRBAT_flush();
}

/*
================
FADE_WVR_init

Sets up a wavy wipe that moves from left to right
================
*/
void FADE_WVR_init(FADE *fp)
{
    FADEWVR *xt = Z_Alloc(sizeof(FADEWVR));

    memset(xt, 0, sizeof(FADEWVR));

    fp->ctrl = (FADEHOOK) FADE_WVR_ctrl;
    fp->draw = (FADEHOOK) FADE_WVR_draw;

    xt->ltime = 0.0f;
    xt->rtime = 0.0f;
    fp->ext = xt;
}

/*
================
FADE_WVR_ctrl

Advances the waves on both edges of the wipe. The right edge ripples two and a half times as fast as the left.
================
*/
void FADE_WVR_ctrl(void *fade, float time)
{
    FADEWVR *xt = ((FADE *) fade)->ext;

    xt->ltime += time * 6.28318f;
    xt->rtime += time * (6.28318f * 2.5f);
}

/*
================
FADE_WVR_draw

Wipes the new colour across the screen from left to right. The two colours blend in a band between the wavy edges.
================
*/
void FADE_WVR_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADEWVR *xt = fp->ext;
    UINT32 rgbas, rgbad;
    float rt, wpl, wpr, wtl, wtr, wlv, wrv;
    int alp = fp->nf.a;

    if (alp == 0) {
        return;
    }

    rgbas = fp->srccol;
    rgbad = fp->destcol;

    // Allow room for the 800-pixel band and the waves at both ends of its travel.
    rt = fp->curTime / fp->maxTime;
    wpr = rt * (1620 * 16);
    wpr -= 100 * 16;
    wpl = wpr - 800 * 16;
    wtl = xt->ltime;
    wtr = xt->rtime;
    wlv = (1.0f - rt) * (80 * 16 - 10) + 10.0f;
    wrv = rt * (100 * 16);

    {
        MISCVTX *v = xt->v;
        int i, y = -112 * 16;

        for (i = 0; i < 224; i++, y += 16, v += 6) {
            int wl, wr;

            wtl += 6.28318f / 50.0f;
            wtr += 6.28318f / 110.0f;
            wl = wpl + f_sin(wtl) * wlv;
            wr = wpr + f_sin(wtr) * wrv;

            // Each row has two solid strips and a blend between them.
            TXS_updvtx2(v, &fp->nf, -320 * 16, y, wl, 16);
            TXS_updvtx2(&v[2], &fp->nf, wr - 320 * 16, y, 640 * 16 - wr, 16);
            TXS_updvtx2(&v[4], &fp->nf, wl - 320 * 16, y, wr - wl, 16);
        }
    }

    {
        MISCVTX *v = xt->v;
        int i;
        UINT32 col[4] = { rgbad, rgbas, rgbad, rgbas };

        GRBAT_reset();
        GRBAT_set_bgn();
        for (i = 0; i < 224; i++, v += 6) {
            GRBAT_set_f(v, GRB_RECT, rgbad);
            GRBAT_set_f(&v[2], GRB_RECT, rgbas);
            GRBAT_set_g(&v[4], GRB_RECT, col);
        }
        GRBAT_flush();
    }
}

/*
================
FADE_WVL_init

Sets up a wavy wipe that moves from right to left
================
*/
void FADE_WVL_init(FADE *fp)
{
    FADEWVL *xt = Z_Alloc(sizeof(FADEWVL));

    memset(xt, 0, sizeof(FADEWVL));

    fp->ctrl = (FADEHOOK) FADE_WVL_ctrl;
    fp->draw = (FADEHOOK) FADE_WVL_draw;

    xt->rtime = 0.0f;
    xt->ltime = 0.0f;
    fp->ext = xt;
}

/*
================
FADE_WVL_ctrl

Advances the waves on both edges of the wipe. The left edge ripples two and a half times as fast as the right.
================
*/
void FADE_WVL_ctrl(void *fade, float time)
{
    FADEWVL *xt = ((FADE *) fade)->ext;

    xt->rtime += time * 6.28318f;
    xt->ltime += time * (6.28318f * 2.5f);
}

/*
================
FADE_WVL_draw

Wipes the new colour across the screen from right to left. The two colours blend in a band between the wavy edges.
================
*/
void FADE_WVL_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADEWVL *xt = fp->ext;
    UINT32 rgbas, rgbad;
    float rt, wpl, wpr, wtl, wtr, wlv, wrv;
    int alp = fp->nf.a;

    if (alp == 0) {
        return;
    }

    rgbas = fp->srccol;
    rgbad = fp->destcol;

    // Allow room for the 800-pixel band and the waves at both ends of its travel.
    rt = fp->curTime / fp->maxTime;
    wpr = (1.0f - rt) * (1620 * 16);
    wpr -= 80 * 16;
    wpl = wpr - 800 * 16;
    wtl = xt->ltime;
    wtr = xt->rtime;
    wlv = rt * (100 * 16);
    wrv = (1.0f - rt) * (80 * 16 - 10) + 10.0f;

    {
        MISCVTX *v = xt->v;
        int i, y = -112 * 16;

        for (i = 0; i < 224; i++, y += 16, v += 6) {
            int wl, wr;

            wtr += 6.28318f / 50.0f;
            wtl += 6.28318f / 110.0f;
            wr = wpr + f_sin(wtr) * wrv;
            wl = wpl + f_sin(wtl) * wlv;

            // Each row has two solid strips and a blend between them.
            TXS_updvtx2(v, &fp->nf, wr - 320 * 16, y, 640 * 16 - wr, 16);
            TXS_updvtx2(&v[2], &fp->nf, -320 * 16, y, wl, 16);
            TXS_updvtx2(&v[4], &fp->nf, wl - 320 * 16, y, wr - wl, 16);
        }
    }

    {
        MISCVTX *v = xt->v;
        int i;
        UINT32 col[4] = { rgbas, rgbad, rgbas, rgbad };

        GRBAT_reset();
        GRBAT_set_bgn();
        for (i = 0; i < 224; i++, v += 6) {
            GRBAT_set_f(v, GRB_RECT, rgbad);
            GRBAT_set_f(&v[2], GRB_RECT, rgbas);
            GRBAT_set_g(&v[4], GRB_RECT, col);
        }
        GRBAT_flush();
    }
}

/*
================
FADE_CID_init

Sets up a disc of colour that grows from the centre of the screen. Set post[0] and post[1] afterwards to move the starting point.
================
*/
void FADE_CID_init(FADE *fp)
{
    FADECID *xt = Z_Alloc(sizeof(FADECID));
    int i;
    float a, b;

    memset(xt, 0, sizeof(FADECID));

    fp->ctrl = (FADEHOOK) FADE_CID_ctrl;
    fp->draw = (FADEHOOK) FADE_CID_draw;
    fp->ext = xt;

    fp->post[0] = 0;
    fp->post[1] = 0;

    b = 3.1415927f * 2.0f / 48.0f;
    for (i = 0, a = 0.0f; i < 48; i++, a += b) {
        f_sincos(a, &xt->fy[i], &xt->fx[i]);
        xt->fx[i] *= 6633.0f;
        xt->fy[i] *= 6633.0f * 0.85f * 0.5f;
    }
}

/*
================
FADE_CID_ctrl

Does nothing because the expanding circle takes its size and position from the fade time
================
*/
void FADE_CID_ctrl(void *fade, float time)
{
}

/*
================
FADE_CID_draw

Draws a growing disc. The colour blends from the destination colour at the centre to the current fade colour at the rim.
================
*/
void FADE_CID_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADECID *xt = fp->ext;
    UINT32 rgba, col[50];
    int alp = fp->nf.a;
    float pts = 1.0f - fp->t;
    int i, cx, cy;

    if (alp == 0) {
        return;
    }

    cx = fp->post[0] * 16 * pts;
    cy = fp->post[1] * 8 * pts;
    pts = 1.0f - pts;

    MISC_CompareFLD(&fp->nf, &fp->lf, NULL);

    TXS_updvtx1(xt->v, &fp->nf, cx, cy);
    for (i = 0; i < 48; i++) {
        TXS_updvtx1(&xt->v[i + 1], &fp->nf, (int) (pts * xt->fx[i]) + cx, (int) (pts * xt->fy[i]) + cy);
    }
    xt->v[49] = xt->v[1];    // Close the triangle fan.

    rgba = FLD_RGBA(fp->nf);
    col[0] = fp->destcol;
    for (i = 1; i < 50; i++) {
        col[i] = rgba;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_setv_g(xt->v, GRB_FAN, col, 50);
    GRBAT_flush();
}

/*
================
FADE_CIC_init

Sets up a disc of colour that shrinks to the centre of the screen. Set post[0] and post[1] afterwards to move the end point.
================
*/
void FADE_CIC_init(FADE *fp)
{
    FADECIC *xt = Z_Alloc(sizeof(FADECIC));
    int i;
    float a, b;

    memset(xt, 0, sizeof(FADECIC));

    fp->ctrl = (FADEHOOK) FADE_CIC_ctrl;
    fp->draw = (FADEHOOK) FADE_CIC_draw;
    fp->ext = xt;

    fp->post[0] = 0;
    fp->post[1] = 0;

    b = 3.1415927f * 2.0f / 48.0f;
    for (i = 0, a = 0.0f; i < 48; i++, a += b) {
        f_sincos(a, &xt->fy[i], &xt->fx[i]);
        xt->fx[i] *= 6633.0f;
        xt->fy[i] *= 6633.0f * 0.85f * 0.5f;
    }
}

/*
================
FADE_CIC_ctrl

Does nothing because the shrinking circle takes its size and position from the fade time
================
*/
void FADE_CIC_ctrl(void *fade, float time)
{
}

/*
================
FADE_CIC_draw

Draws a shrinking disc. The colour blends from the destination colour at the centre to the current fade colour at the rim.
================
*/
void FADE_CIC_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADECIC *xt = fp->ext;
    UINT32 rgba, col[50];
    int alp = fp->nf.a;
    float pts = fp->t;
    int i, cx, cy;

    if (alp == 0) {
        return;
    }

    cx = fp->post[0] * 16 * pts;
    cy = fp->post[1] * 8 * pts;
    pts = 1.0f - pts;

    MISC_CompareFLD(&fp->nf, &fp->lf, NULL);

    TXS_updvtx1(xt->v, &fp->nf, cx, cy);
    for (i = 0; i < 48; i++) {
        TXS_updvtx1(&xt->v[i + 1], &fp->nf, (int) (pts * xt->fx[i]) + cx, (int) (pts * xt->fy[i]) + cy);
    }
    xt->v[49] = xt->v[1];    // Close the triangle fan.

    rgba = FLD_RGBA(fp->nf);
    col[0] = fp->destcol;
    for (i = 1; i < 50; i++) {
        col[i] = rgba;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_setv_g(xt->v, GRB_FAN, col, 50);
    GRBAT_flush();
}

/*
================
FADE_COD_init

Sets up a circular opening that grows to reveal the screen. Set post[0] and post[1] afterwards to move the starting point.
================
*/
void FADE_COD_init(FADE *fp)
{
    FADECOD *xt = Z_Alloc(sizeof(FADECOD));
    int i;
    float a, b;

    memset(xt, 0, sizeof(FADECOD));

    fp->ctrl = (FADEHOOK) FADE_COD_ctrl;
    fp->draw = (FADEHOOK) FADE_COD_draw;
    fp->ext = xt;

    fp->post[0] = 0;
    fp->post[1] = 0;

    b = 3.1415927f * 2.0f / 48.0f;
    for (i = 0, a = 0.0f; i < 12; i++, a += b) {
        f_sincos(a + 3.1415927f, &xt->fnwy[i], &xt->fnwx[i]);
        f_sincos(a + 3.1415927f * 1.5f, &xt->fney[i], &xt->fnex[i]);
        f_sincos(a + 3.1415927f * 0.5f, &xt->fswy[i], &xt->fswx[i]);
        f_sincos(a, &xt->fsey[i], &xt->fsex[i]);

        xt->fnwx[i] *= 6633.0f;
        xt->fnwy[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fnex[i] *= 6633.0f;
        xt->fney[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fswx[i] *= 6633.0f;
        xt->fswy[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fsex[i] *= 6633.0f;
        xt->fsey[i] *= 6633.0f * 0.85f * 0.5f;
    }
}

/*
================
FADE_COD_ctrl

Does nothing because the opening grows with the fade time
================
*/
void FADE_COD_ctrl(void *fade, float time)
{
}

/*
================
FADE_COD_draw

Reveals the scene through a growing circle. The opening starts at the offset in post and moves towards the centre of the screen.
================
*/
void FADE_COD_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADECOD *xt = fp->ext;
    UINT32 rgba;
    int alp = fp->nf.a;
    float pts = 1.0f - fp->t;
    float px = pts * 6633.0f;
    float py = px * 0.85f * 0.5f;
    int lw, nw, le, ne, ln, nn, ls, ns;
    int left, right, top, bottom;    // our name
    int cx, cy, i;

    if (alp == 0) {
        return;
    }

    cx = fp->post[0] * 16 * pts;
    cy = fp->post[1] * 8 * pts;

    lw = cx - 6633;
    le = cx + 6633;
    ln = cy - 2819;
    ls = cy + 2819;

    left = -320 * 16;
    right = 320 * 16;
    top = -112 * 16;
    bottom = 112 * 16;

    // Inset the full-size bounds to get the box around the opening.
    nw = lw + (int) px;
    ne = le - (int) px;
    nn = ln + (int) py;
    ns = ls - (int) py;

    MISC_CompareFLD(&fp->nf, &fp->lf, NULL);

    // Fill the gaps between the box and the screen edges. The left and right strips take care of the corners.
    if (left < nw) {
        TXS_updvtx2(xt->v, &fp->nf, left, nn, nw - left, cy - nn);
        TXS_updvtx2(&xt->v[2], &fp->nf, left, cy, nw - left, ns - cy);
        if (top < nn) {
            TXS_updvtx2(&xt->v[16], &fp->nf, left, top, nw - left, nn - top);
        }
        if (ns < bottom) {
            TXS_updvtx2(&xt->v[18], &fp->nf, left, ns, nw - left, bottom - ns);
        }
    }
    if (ne < right) {
        TXS_updvtx2(&xt->v[4], &fp->nf, ne, nn, right - ne, cy - nn);
        TXS_updvtx2(&xt->v[6], &fp->nf, ne, cy, right - ne, ns - cy);
        if (top < nn) {
            TXS_updvtx2(&xt->v[20], &fp->nf, ne, top, right - ne, nn - top);
        }
        if (ns < bottom) {
            TXS_updvtx2(&xt->v[22], &fp->nf, ne, ns, right - ne, bottom - ns);
        }
    }
    if (top < nn) {
        TXS_updvtx2(&xt->v[8], &fp->nf, nw, top, cx - nw, nn - top);
        TXS_updvtx2(&xt->v[10], &fp->nf, cx, top, ne - cx, nn - top);
    }
    if (ns < bottom) {
        TXS_updvtx2(&xt->v[12], &fp->nf, nw, ns, cx - nw, bottom - ns);
        TXS_updvtx2(&xt->v[14], &fp->nf, cx, ns, ne - cx, bottom - ns);
    }

    // Each triangle fan runs from a corner of the box to a quarter of the circle.
    TXS_updvtx1(&xt->v[24], &fp->nf, nw, nn);
    TXS_updvtx1(&xt->v[80], &fp->nf, ne, nn);
    TXS_updvtx1(&xt->v[136], &fp->nf, nw, ns);
    TXS_updvtx1(&xt->v[192], &fp->nf, ne, ns);

    TXS_updvtx1(&xt->v[24 + 1], &fp->nf, nw, cy);
    TXS_updvtx1(&xt->v[80 + 1], &fp->nf, cx, nn);
    TXS_updvtx1(&xt->v[136 + 1], &fp->nf, cx, ns);
    TXS_updvtx1(&xt->v[192 + 1], &fp->nf, ne, cy);
    TXS_updvtx1(&xt->v[24 + 13], &fp->nf, cx, nn);
    TXS_updvtx1(&xt->v[80 + 13], &fp->nf, ne, cy);
    TXS_updvtx1(&xt->v[136 + 13], &fp->nf, nw, cy);
    TXS_updvtx1(&xt->v[192 + 13], &fp->nf, cx, ns);

    pts = 1.0f - pts;
    for (i = 1; i < 12; i++) {
        TXS_updvtx1(&xt->v[24 + 1 + i], &fp->nf, (int) (pts * xt->fnwx[i]) + cx, (int) (pts * xt->fnwy[i]) + cy);
        TXS_updvtx1(&xt->v[80 + 1 + i], &fp->nf, (int) (pts * xt->fnex[i]) + cx, (int) (pts * xt->fney[i]) + cy);
        TXS_updvtx1(&xt->v[136 + 1 + i], &fp->nf, (int) (pts * xt->fswx[i]) + cx, (int) (pts * xt->fswy[i]) + cy);
        TXS_updvtx1(&xt->v[192 + 1 + i], &fp->nf, (int) (pts * xt->fsex[i]) + cx, (int) (pts * xt->fsey[i]) + cy);
    }

    rgba = FLD_RGBA(fp->nf);
    GRBAT_reset();
    GRBAT_set_bgn();

    if (left < nw) {
        GRBAT_set_f(xt->v, GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[2], GRB_RECT, rgba);
        if (top < nn) {
            GRBAT_set_f(&xt->v[16], GRB_RECT, rgba);
        }
        if (ns < bottom) {
            GRBAT_set_f(&xt->v[18], GRB_RECT, rgba);
        }
    }
    if (ne < right) {
        GRBAT_set_f(&xt->v[4], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[6], GRB_RECT, rgba);
        if (top < nn) {
            GRBAT_set_f(&xt->v[20], GRB_RECT, rgba);
        }
        if (ns < bottom) {
            GRBAT_set_f(&xt->v[22], GRB_RECT, rgba);
        }
    }
    if (top < nn) {
        GRBAT_set_f(&xt->v[8], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[10], GRB_RECT, rgba);
    }
    if (ns < bottom) {
        GRBAT_set_f(&xt->v[12], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[14], GRB_RECT, rgba);
    }

    GRBAT_setv_f(&xt->v[24], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[80], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[136], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[192], GRB_FAN, rgba, 14);
    GRBAT_flush();
}

/*
================
FADE_COC_init

Sets up a circular opening that shrinks to hide the screen. Set post[0] and post[1] afterwards to move the closing point.
================
*/
void FADE_COC_init(FADE *fp)
{
    FADECOC *xt = Z_Alloc(sizeof(FADECOC));
    int i;
    float a, b;

    memset(xt, 0, sizeof(FADECOC));

    fp->ctrl = (FADEHOOK) FADE_COC_ctrl;
    fp->draw = (FADEHOOK) FADE_COC_draw;
    fp->ext = xt;

    fp->post[0] = 0;
    fp->post[1] = 0;

    b = 3.1415927f * 2.0f / 48.0f;
    for (i = 0, a = 0.0f; i < 12; i++, a += b) {
        f_sincos(a + 3.1415927f, &xt->fnwy[i], &xt->fnwx[i]);
        f_sincos(a + 3.1415927f * 1.5f, &xt->fney[i], &xt->fnex[i]);
        f_sincos(a + 3.1415927f * 0.5f, &xt->fswy[i], &xt->fswx[i]);
        f_sincos(a, &xt->fsey[i], &xt->fsex[i]);

        xt->fnwx[i] *= 6633.0f;
        xt->fnwy[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fnex[i] *= 6633.0f;
        xt->fney[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fswx[i] *= 6633.0f;
        xt->fswy[i] *= 6633.0f * 0.85f * 0.5f;
        xt->fsex[i] *= 6633.0f;
        xt->fsey[i] *= 6633.0f * 0.85f * 0.5f;
    }
}

/*
================
FADE_COC_ctrl

Does nothing because the opening shrinks with the fade time
================
*/
void FADE_COC_ctrl(void *fade, float time)
{
}

/*
================
FADE_COC_draw

Covers the scene except for a shrinking circle. The opening moves from the centre of the screen towards the offset in post.
================
*/
void FADE_COC_draw(void *fade, float time)
{
    FADE *fp = fade;
    FADECOC *xt = fp->ext;
    UINT32 rgba;
    int alp = fp->nf.a;
    float pts = fp->t;
    float px = pts * 6633.0f;
    float py = px * 0.85f * 0.5f;
    int lw, nw, le, ne, ln, nn, ls, ns;
    int left, right, top, bottom;    // our name
    int cx, cy, i;

    if (alp == 0) {
        return;
    }

    cx = fp->post[0] * 16 * pts;
    cy = fp->post[1] * 8 * pts;

    lw = cx - 6633;
    le = cx + 6633;
    ln = cy - 2819;
    ls = cy + 2819;

    left = -320 * 16;
    right = 320 * 16;
    top = -112 * 16;
    bottom = 112 * 16;

    // Inset the full-size bounds to get the box around the opening.
    nw = lw + (int) px;
    ne = le - (int) px;
    nn = ln + (int) py;
    ns = ls - (int) py;

    MISC_CompareFLD(&fp->nf, &fp->lf, NULL);

    // Fill the gaps between the box and the screen edges. The left and right strips take care of the corners.
    if (left < nw) {
        TXS_updvtx2(xt->v, &fp->nf, left, nn, nw - left, cy - nn);
        TXS_updvtx2(&xt->v[2], &fp->nf, left, cy, nw - left, ns - cy);
        if (top < nn) {
            TXS_updvtx2(&xt->v[16], &fp->nf, left, top, nw - left, nn - top);
        }
        if (ns < bottom) {
            TXS_updvtx2(&xt->v[18], &fp->nf, left, ns, nw - left, bottom - ns);
        }
    }
    if (ne < right) {
        TXS_updvtx2(&xt->v[4], &fp->nf, ne, nn, right - ne, cy - nn);
        TXS_updvtx2(&xt->v[6], &fp->nf, ne, cy, right - ne, ns - cy);
        if (top < nn) {
            TXS_updvtx2(&xt->v[20], &fp->nf, ne, top, right - ne, nn - top);
        }
        if (ns < bottom) {
            TXS_updvtx2(&xt->v[22], &fp->nf, ne, ns, right - ne, bottom - ns);
        }
    }
    if (top < nn) {
        TXS_updvtx2(&xt->v[8], &fp->nf, nw, top, cx - nw, nn - top);
        TXS_updvtx2(&xt->v[10], &fp->nf, cx, top, ne - cx, nn - top);
    }
    if (ns < bottom) {
        TXS_updvtx2(&xt->v[12], &fp->nf, nw, ns, cx - nw, bottom - ns);
        TXS_updvtx2(&xt->v[14], &fp->nf, cx, ns, ne - cx, bottom - ns);
    }

    // Each triangle fan runs from a corner of the box to a quarter of the circle.
    TXS_updvtx1(&xt->v[24], &fp->nf, nw, nn);
    TXS_updvtx1(&xt->v[80], &fp->nf, ne, nn);
    TXS_updvtx1(&xt->v[136], &fp->nf, nw, ns);
    TXS_updvtx1(&xt->v[192], &fp->nf, ne, ns);

    TXS_updvtx1(&xt->v[24 + 1], &fp->nf, nw, cy);
    TXS_updvtx1(&xt->v[80 + 1], &fp->nf, cx, nn);
    TXS_updvtx1(&xt->v[136 + 1], &fp->nf, cx, ns);
    TXS_updvtx1(&xt->v[192 + 1], &fp->nf, ne, cy);
    TXS_updvtx1(&xt->v[24 + 13], &fp->nf, cx, nn);
    TXS_updvtx1(&xt->v[80 + 13], &fp->nf, ne, cy);
    TXS_updvtx1(&xt->v[136 + 13], &fp->nf, nw, cy);
    TXS_updvtx1(&xt->v[192 + 13], &fp->nf, cx, ns);

    pts = 1.0f - pts;
    for (i = 1; i < 12; i++) {
        TXS_updvtx1(&xt->v[24 + 1 + i], &fp->nf, (int) (pts * xt->fnwx[i]) + cx, (int) (pts * xt->fnwy[i]) + cy);
        TXS_updvtx1(&xt->v[80 + 1 + i], &fp->nf, (int) (pts * xt->fnex[i]) + cx, (int) (pts * xt->fney[i]) + cy);
        TXS_updvtx1(&xt->v[136 + 1 + i], &fp->nf, (int) (pts * xt->fswx[i]) + cx, (int) (pts * xt->fswy[i]) + cy);
        TXS_updvtx1(&xt->v[192 + 1 + i], &fp->nf, (int) (pts * xt->fsex[i]) + cx, (int) (pts * xt->fsey[i]) + cy);
    }

    rgba = FLD_RGBA(fp->nf);
    GRBAT_reset();
    GRBAT_set_bgn();

    if (left < nw) {
        GRBAT_set_f(xt->v, GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[2], GRB_RECT, rgba);
        if (top < nn) {
            GRBAT_set_f(&xt->v[16], GRB_RECT, rgba);
        }
        if (ns < bottom) {
            GRBAT_set_f(&xt->v[18], GRB_RECT, rgba);
        }
    }
    if (ne < right) {
        GRBAT_set_f(&xt->v[4], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[6], GRB_RECT, rgba);
        if (top < nn) {
            GRBAT_set_f(&xt->v[20], GRB_RECT, rgba);
        }
        if (ns < bottom) {
            GRBAT_set_f(&xt->v[22], GRB_RECT, rgba);
        }
    }
    if (top < nn) {
        GRBAT_set_f(&xt->v[8], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[10], GRB_RECT, rgba);
    }
    if (ns < bottom) {
        GRBAT_set_f(&xt->v[12], GRB_RECT, rgba);
        GRBAT_set_f(&xt->v[14], GRB_RECT, rgba);
    }

    GRBAT_setv_f(&xt->v[24], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[80], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[136], GRB_FAN, rgba, 14);
    GRBAT_setv_f(&xt->v[192], GRB_FAN, rgba, 14);
    GRBAT_flush();
}
