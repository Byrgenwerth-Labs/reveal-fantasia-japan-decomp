// prologue.c -- the menu that scrolls the prologue up the screen

#include "common.h"

/*
================
_position

Fills in the prologue's default position, size and colour wherever the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8000;
    }
    if (!(f & MLF_Z)) {
        ml->z = 2;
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
PRLG_create

Replaces any previous prologue and starts scrolling from the bottom of the screen.
Returns the new menu under elte.
================
*/
void *PRLG_create(void *elte)
{
    PRLG *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_PROLOGUE];

    if (ml->lut) {
        PRLG_kill(ml->lut);
    }
    mt = MENU_const(sizeof(PRLG));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[18]);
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

    mt->m.ctrl = PRLG_ctrl;
    mt->m.draw = PRLG_draw;
    mt->lpos = -1;
    return mt;
}

/*
================
PRLG_close

Stops the scroll and starts fading the prologue out
================
*/
void PRLG_close(void *menu)
{
    ((MENU *) menu)->ctrl = PRLG_ctrl_close;
}

/*
================
PRLG_kill

Removes the prologue immediately, even if it is still fading out
================
*/
void PRLG_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_PROLOGUE].lut = NULL;
    MENU_close(menu);
}

/*
================
PRLG_ctrl

Scrolls the prologue up while its position, size and colour approach the values in the menu entry.
Returns 0 to keep the menu open.
================
*/
int PRLG_ctrl(void *menu, void *mlist, int tick)
{
    PRLG *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_PROLOGUE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    // The high 16 bits count whole scanlines.
    mt->pos += tick * 38500;
    return 0;
}

/*
================
PRLG_ctrl_close

Fades the prologue out without advancing the scroll.
Returns 0 while it is visible and 1 when the menu has closed.
================
*/
int PRLG_ctrl_close(void *menu, void *mlist, int tick)
{
    PRLG *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_PROLOGUE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        PRLG_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
PRLG_draw

Draws the three sections of the prologue one below the other unless the menu is fully transparent.
Returns 0 in either case.
================
*/
int PRLG_draw(void *menu, void *mlist, int tick)
{
    PRLG *mt = menu;
    UINT32 rgba;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        // Keep each new set of vertices for at least two draws.
        if (mt->ilock) {
            mt->ilock = 0;
        } else if ((mt->pos >> 16) != (mt->lpos >> 16)) {
            int n = 448 - (mt->pos >> 16);

            mt->ilock = 1;
            TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -320 * 16, n * 8 - 112 * 16);
            TXS_updvtx(&mt->v[520], &mt->m.nf, MENU_TEXTURE(menu, 2), -320 * 16, (n + 350) * 8 - 112 * 16);
            TXS_updvtx(&mt->v[1238], &mt->m.nf, MENU_TEXTURE(menu, 3), -320 * 16, (n + 820) * 8 - 112 * 16);
            mt->lpos = mt->pos;
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    GRBAT_flush();

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(&mt->v[520], MENU_TEXTURE(menu, 2), rgba);
    GRBAT_flush();

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(&mt->v[1238], MENU_TEXTURE(menu, 3), rgba);
    GRBAT_flush();
    return 0;
}

/*
================
PRLG_dispat

Handles commands in the prologue's menu entry. Creating an open prologue again
applies the defaults to any omitted settings and keeps the current scroll position.
================
*/
void PRLG_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    PRLG *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = PRLG_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            PRLG_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            PRLG_kill(mt);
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
            ml->ut = PRLG_create(root);
        }
        break;
    }
}
