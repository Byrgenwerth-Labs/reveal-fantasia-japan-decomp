// caption.c -- the menu that shows a caption for 120 ticks before it fades out

#include "common.h"

/*
================
_position

Fills in the caption's default position, size and colour where the caller left them out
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
        ml->z = 4;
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
CAPT_create

Replaces any previous caption with the picture selected by post[0] in the menu entry.
Returns the new caption menu under elte.
================
*/
void *CAPT_create(void *elte)
{
    CAPT *mt;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_CAPTION];

    if (ml->lut) {
        CAPT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(CAPT));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex1(mt, &singletexdata[ml->post[0]]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = CAPT_ctrl;
    mt->m.draw = CAPT_draw;
    mt->lim = 120;
    return mt;
}

/*
================
CAPT_close

Starts fading the caption out so it can close when it disappears
================
*/
void CAPT_close(void *menu)
{
    ((MENU *) menu)->ctrl = CAPT_ctrl_close;
}

/*
================
CAPT_kill

Removes the caption immediately, even if it is still fading out
================
*/
void CAPT_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_CAPTION].lut = NULL;
    MENU_close(menu);
}

/*
================
CAPT_ctrl

Moves the caption towards the position, size and colour in its menu entry.
When the timer runs out it requests a fade-out and still returns 0 to keep the menu open.
================
*/
int CAPT_ctrl(void *menu, void *mlist, int tick)
{
    CAPT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_CAPTION];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 5, MLF_ALL);
    }
    ml->f = 0;

    if (mt->lim) {
        mt->lim = MAX(mt->lim - tick, 0);
        if (mt->lim == 0) {
            ml->cmd = MLC_CLOSE;
        }
    }
    return 0;
}

/*
================
CAPT_ctrl_close

Fades the caption out. Returns 0 while it is visible and 1 once the menu has closed.
================
*/
int CAPT_ctrl_close(void *menu, void *mlist, int tick)
{
    CAPT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_CAPTION];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 5, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 5, 1);
    }

    if (mt->m.nf.a == 0) {
        CAPT_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
CAPT_draw

Draws the caption unless it is fully transparent. Returns 0 in either case.
================
*/
int CAPT_draw(void *menu, void *mlist, int tick)
{
    CAPT *mt = menu;
    UINT32 rgba;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), 0, 0);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    GRBAT_flush();
    return 0;
}

/*
================
CAPT_dispat

Handles commands in the caption's menu entry. Creating an open caption again
restarts its timer and keeps the same picture.
================
*/
void CAPT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    CAPT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            mt->lim = 120;
        } else {
            ml->ut = CAPT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            CAPT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            CAPT_kill(mt);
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
            ml->ut = CAPT_create(root);
        }
        break;
    }
}
