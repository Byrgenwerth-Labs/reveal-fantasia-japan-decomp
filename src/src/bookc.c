// bookc.c -- the picture before the first page and the book's shared textures

#include "common.h"

/*
================
_position

Fills in the default position, size and colour for any settings the caller left out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8010;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7F08;
    }
    if (!(f & MLF_Z)) {
        ml->z = -5;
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
BOKC_create

Replaces the previous picture and loads the textures shared with the book's pages and fairy list.
Returns the new menu under elte.
================
*/
void *BOKC_create(void *elte)
{
    BOKC *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_BOOKC];

    if (ml->lut) {
        BOKC_kill(ml->lut);
    }
    mt = MENU_const(sizeof(BOKC));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[11]);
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

    mt->m.ctrl = BOKC_ctrl;
    mt->m.draw = BOKC_draw;
    return mt;
}

/*
================
BOKC_close

Closes the menu immediately without fading the picture out
================
*/
void BOKC_close(void *menu)
{
    BOKC_kill(menu);
}

/*
================
BOKC_kill

Removes the menu and frees the book's shared textures
================
*/
void BOKC_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_BOOKC].lut = NULL;
    MENU_close(menu);
}

/*
================
BOKC_ctrl

Moves the picture towards the position, size and colour in its menu entry.
Returns 0 to keep the menu open.
================
*/
int BOKC_ctrl(void *menu, void *mlist, int tick)
{
    BOKC *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BOOKC];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
BOKC_ctrl_close

Fades the picture out. Returns 0 while it is visible and 1 when the menu has closed.
================
*/
int BOKC_ctrl_close(void *menu, void *mlist, int tick)
{
    BOKC *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BOOKC];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        BOKC_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
BOKC_draw

Draws the picture that precedes the book's first page unless it is fully transparent.
Returns 0 in either case.
================
*/
int BOKC_draw(void *menu, void *mlist, int tick)
{
    BOKC *mt = menu;
    UINT32 rgba;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 9), -2456, -1424);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 9), rgba);
    GRBAT_flush();
    return 0;
}

/*
================
BOKC_dispat

Handles commands for the book picture. Even a request to hide it creates the menu
if needed so the book's pages and fairy list can use its textures.
================
*/
void BOKC_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    BOKC *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = BOKC_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            BOKC_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            BOKC_kill(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_HIDE:
        if (!mt) {
            ml->ut = BOKC_create(root);
        }
        mt = ml->ut;
        if (mt) {
            mt->m.f |= MENUF_HIDDEN;
        }
        break;
    case MLC_SHOW:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
        } else {
            ml->ut = BOKC_create(root);
        }
        break;
    }
}
