// smoke.c -- the menu that draws smoke over the screen

#include "common.h"

/*
================
_position

Fills in the smoke's default position, size, colour and opacity where the caller left them out.
Clears the flags that say which settings the caller supplied.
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
        ml->z = -2;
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
_reset

The smoke needs no extra setup when the menu opens or reappears
================
*/
static void _reset(SMOKE *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
}

/*
================
SMOKE_create

Replaces any previous smoke and returns the new menu under elte. The smoke starts out fully transparent.
================
*/
void *SMOKE_create(void *elte)
{
    SMOKE *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_SMOKE];
    GAMECNF *cnf = pWorld->cnf;

    // A close command clears ut, but lut still points to the smoke while it fades out.
    if (ml->lut) {
        SMOKE_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SMOKE));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[14]);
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

    mt->m.ctrl = SMOKE_ctrl;
    mt->m.draw = SMOKE_draw;

    _reset(mt, ml, ml0, cnf);
    return mt;
}

/*
================
SMOKE_close

Starts fading the smoke out and leaves the menu open until the smoke disappears
================
*/
void SMOKE_close(void *menu)
{
    ((MENU *) menu)->ctrl = SMOKE_ctrl_close;
}

/*
================
SMOKE_kill

Removes the smoke and closes its menu at once, even during a fade
================
*/
void SMOKE_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SMOKE].lut = NULL;
    MENU_close(menu);
}

/*
================
_ctrl_comm

The smoke needs no further work after the usual menu update
================
*/
static void _ctrl_comm(SMOKE *mt, MENULIST *ml0, int tick)
{
}

/*
================
SMOKE_ctrl

Moves the smoke towards the position, size, colour and opacity in its menu entry on each tick.
Returns 0 to keep the menu open.
================
*/
int SMOKE_ctrl(void *menu, void *mlist, int tick)
{
    SMOKE *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SMOKE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
SMOKE_ctrl_close

Fades the smoke out while it still follows changes in position, size and colour.
Returns 0 while the smoke is visible and 1 when it disappears and the menu closes.
================
*/
int SMOKE_ctrl_close(void *menu, void *mlist, int tick)
{
    SMOKE *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SMOKE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        SMOKE_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SMOKE_draw

Draws the smoke sprite in its current colour unless it is fully transparent. Returns 0 in either case.
================
*/
int SMOKE_draw(void *menu, void *mlist, int tick)
{
    SMOKE *mt = menu;
    UINT32 rgba;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx_spr(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), 0, 0, 512, 512, 160 * 16, 56 * 16);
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
SMOKE_dispat

Handles commands for the smoke overlay. Hiding the smoke keeps its menu open for reuse.
Showing it again restores the existing menu or creates one if needed.
================
*/
void SMOKE_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SMOKE *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = SMOKE_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SMOKE_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SMOKE_kill(mt);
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
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = SMOKE_create(root);
        }
        break;
    }
}
