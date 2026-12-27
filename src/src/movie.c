// movie.c -- the menu that decodes and displays full-motion video through the IPU

#include "common.h"

/*
================
_position

Fills in the movie's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x6C00;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7900;
    }
    if (!(f & MLF_Z)) {
        ml->z = -1;
    }
    if (!(f & MLF_W)) {
        ml->w = 256;
    }
    if (!(f & MLF_H)) {
        ml->h = 256;
    }
    if (!(f & MLF_R)) {
        ml->r = 255;
    }
    if (!(f & MLF_G)) {
        ml->g = 255;
    }
    if (!(f & MLF_B)) {
        ml->b = 255;
    }
    if (!(f & MLF_A)) {
        ml->a = 255;
    }
    ml->f = 0;
}

/*
================
MOV_create

Opens the movie menu below elte, replacing any previous one, and resets the IPU and its double-buffered decode areas.
Returns the new menu.
================
*/
void *MOV_create(void *elte)
{
    MOV *mt;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MOVIE];

    if (ml->lut) {
        MOV_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MOV));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;

    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = MOV_ctrl;
    mt->m.draw = MOV_draw;

    mt->x0 = 0;
    mt->y0 = 0;
    mt->x1 = 640;
    mt->y1 = 448;
    mt->w = mt->nw = 0;
    mt->h = mt->nh = 0;
    mt->lipu = -1;
    mt->limg = -1;
    mt->decs = 0;
    mt->frm = 0;
    mt->time = 0;

    mt->stad = (ISNDMGETSTA *) (((UINT32) &mt->_stad >> 6) << 6);
    mt->ipud[0] = (void *) (((UINT32) mt->_ipud[0] >> 6) << 6);
    mt->ipud[1] = (void *) (((UINT32) mt->_ipud[1] >> 6) << 6);
    mt->stad->skip = 1;
    mt->nsta.skip = 1;
    mt->dsta.skip = 1;

    mt->imgd[0] = (void *) (((UINT32) mt->_imgd[0] >> 6) << 6);
    mt->imgd[1] = (void *) (((UINT32) mt->_imgd[1] >> 6) << 6);

    mt->usev = 0;
    ml->post[5] = 0;
    ml->post[0] = 1;

    *IPU_CTRL = 0x40000000;
    sceIpuSync(0, 0);

    return mt;
}

/*
================
MOV_close

Stops movie playback and removes the menu at once
================
*/
void MOV_close(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MOVIE].post[1] = 0;
    SND_movstop();
    MOV_kill(menu);
}

/*
================
MOV_kill

Stops playback, waits for any in-flight frame request from the IOP, halts IPU DMA and frees the menu.
Restores 3D world drawing if the movie hid it.
================
*/
void MOV_kill(void *menu)
{
    MOV *mt = menu;
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MOVIE];

    ml->post[1] = 0;
    SND_movstop();
    pWorld->active_camera->h.flags &= ~0x4000000;

    while (mt->getbf) {
        ISNDMGETSTA *sta = mt->stad;

        if (sta->sig) {
            mt->getbf = 0;
        }
    }

    sceIpuStopDMA(&mt->dmat);
    *IPU_CTRL = 0x40000000;
    sceIpuSync(0, 0);

    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MOV_ctrl

Updates the movie's placement, handles start, stop, pause and restart requests in post[], fetches compressed frames from the IOP and feeds them
to the IPU.
Writes playback status to post[5] and completion to post[0]; always returns 0.
================
*/
int MOV_ctrl(void *menu, void *mlist, int tick)
{
    MOV *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MOVIE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (ml->post[4]) {
        ml->post[4] = 0;
        ml->post[5] = 0;
        ml->post[0] = 0;
        SND_movplay(ml->post[2], ml->post[3]);
        if (ml->post[3] & 8) {
            pWorld->active_camera->h.flags |= 0x4000000;
        } else {
            pWorld->active_camera->h.flags &= ~0x4000000;
        }
    } else if (ml->post[1] == 1) {
        ml->post[1] = 0;
        SND_movstop();
    } else if (ml->post[1] == 2) {
        ml->post[1] = 0;
        SND_movpause();
    } else if (ml->post[1] == 3) {
        ml->post[1] = 0;
        SND_movrst();
    }

    if (mt->getbf) {
        ISNDMGETSTA *sta = mt->stad;

        if (sta->sig) {
            mt->getbf = 0;
            if (!sta->skip) {
                mt->gets ^= 1;
                mt->nsta = *sta;
            }
            ml->post[5] = sta->sof;
            ml->post[0] = sta->sof & sta->eof;
        }
    }
    if (!mt->getbf) {
        int ph = mt->gets;

        mt->stad->sig = 0;
        SND_movgetfrm2(mt->stad, mt->ipud[ph]);
        mt->getbf = 1;
    }

    if (mt->decbf) {
        int ph = mt->decs;

        if (!(*D3_CHCR & DMA_START)) {
            mt->limg = ph;
            mt->decbf = 0;
        }
    }
    if (!mt->decbf) {
        int ph = mt->gets ^ 1;

        if (!mt->nsta.skip) {
            int f;

            mt->dsta = mt->nsta;
            mt->w = mt->dsta.w;
            mt->h = mt->dsta.h;
            mt->blkw = mt->w >> 4;
            mt->blkh = mt->h >> 4;
            mt->blks = mt->blkw * mt->blkh;

            *IPU_CMD = 0;
            sceIpuSync(0, 0);
            *D4_MADR = (u_int) mt->ipud[ph];
            *D4_QWC = mt->dsta.size >> 4;
            *D4_CHCR = DMA_START | DMA_FROM_MEMORY;

            *IPU_CMD = 0x40000000;
            sceIpuSync(0, 0);
            f = *IPU_CMD >> 24;
            sceIpuSync(0, 0);

            *IPU_CTRL = (f & 0xFB) << 16;
            *IPU_CMD = (((f >> 2) & 1) << 24) | 0x10010008;

            *D3_MADR = (u_int) mt->imgd[ph];
            *D3_QWC = (mt->w * mt->h * 4) >> 4;
            *D3_CHCR = DMA_START;

            mt->decs = ph;
            mt->nsta.skip = 1;
            mt->decbf = 1;
        }
    }

    return 0;
}

/*
================
MOV_ctrl_enter

Does nothing and returns 0
================
*/
int MOV_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
MOV_ctrl_close

Does nothing and returns 0
================
*/
int MOV_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
MOV_draw

Draws the latest decoded movie frame as a grid of 16x16 pixel macroblock tiles, rebuilding tile vertices whenever placement or frame size changes.
Always returns 0.
================
*/
int MOV_draw(void *menu, void *mlist, int tick)
{
    MOV *mt = menu;

    if (!mt->w) {
        return 0;
    }
    if (!mt->h) {
        return 0;
    }

    if ((MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) || *(UINT32 *) &mt->w != *(UINT32 *) &mt->nw) {
        MISCVTX *v;
        int i, j, k;
        int x, y;
        int wm, w0, w1;
        int hm, h0, h1;
        int z;

        mt->nw = mt->w;
        mt->nh = mt->h;
        x = (mt->x0 << 4) + mt->m.nf.x;
        y = (mt->y0 << 3) + mt->m.nf.y;
        w0 = mt->w;
        w1 = mt->x1 - mt->x0;
        h0 = mt->h;
        h1 = mt->y1 - mt->y0;
        wm = mt->m.nf.w;
        hm = mt->m.nf.h;
        z = -mt->m.nf.z;
        for (j = 0, v = mt->v[0], k = 0; j < mt->blkh; j++) {
            for (i = 0; i < mt->blkw; i++, k++, v += 2) {
                v[0].x = x + (((i << 8) * w1 / w0 * wm) >> 8);
                v[0].y = y + (((j << 7) * h1 / h0 * hm) >> 8);
                v[1].x = x + ((((i + 1) << 8) * w1 / w0 * wm) >> 8);
                v[1].y = y + ((((j + 1) << 7) * h1 / h0 * hm) >> 8);
                v[0].z = v[1].z = z;
                v[0].s = v[0].t = 0.0f;
                v[1].s = v[1].t = 1.0f;
            }
        }
        mt->usev = k;
    }

    {
        MISCVTX *v;
        int i, k, j;
        UINT32 col;

        v = mt->v[0];
        j = mt->blks;
        col = FLD_RGBA(mt->m.nf);
        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, SCE_GS_ZGEQUAL));
        for (i = 0, k = 0; i < j; i++, k++, v += 2) {
            GRBAT_set_tex(&((sceIpuRGB32 *) mt->imgd[mt->limg])[k], SCE_GS_PSMCT32, 0, 1, 4, 4);
            GRBAT_set_ft(v, GRB_RECT, col);
        }
        GRBAT_flush();
    }

    return 0;
}

/*
================
MOV_dispat

Handles the command in the movie menu's entry, creating, closing, killing, hiding or showing the movie
================
*/
void MOV_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MOV *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MOV_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MOV_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MOV_kill(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_HIDE:
        if (mt) {
            mt->m.f |= MENUF_HIDDEN;
        }
        break;
    case MLC_SHOW:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
        } else {
            ml->ut = MOV_create(root);
        }
        break;
    }
}

