// darkness.c -- a coloured overlay that fades in and out over the screen

#include "common.h"

/*
================
_position

Fills in any position, size and colour settings the caller left out.
The default is a black rectangle covering the screen.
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
        ml->z = 0;
    }
    if (!(f & MLF_W)) {
        ml->w = 256;
    }
    if (!(f & MLF_H)) {
        ml->h = 256;
    }
    if (!(f & MLF_R)) {
        ml->r = 0;
    }
    if (!(f & MLF_G)) {
        ml->g = 0;
    }
    if (!(f & MLF_B)) {
        ml->b = 0;
    }
    if (!(f & MLF_A)) {
        ml->a = 128;
    }
    ml->f = 0;
}

/*
================
DARK_create

Replaces the previous overlay even if it is still fading out.
Returns the new overlay as a child of elte. It starts fully transparent.
================
*/
void *DARK_create(void *elte)
{
    DARK *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_DARKNESS];

    if (ml->lut) {
        DARK_kill(ml->lut);
    }

    mt = MENU_const(sizeof(DARK));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = ml->r;
    mt->m.nf.g = ml->g;
    mt->m.nf.b = ml->b;
    mt->m.nf.a = 0;

    mt->m.ctrl = DARK_ctrl;
    mt->m.draw = DARK_draw;
    return mt;
}

/*
================
DARK_close

Starts fading the overlay out on the next update
================
*/
void DARK_close(void *menu)
{
    ((MENU *) menu)->ctrl = DARK_ctrl_close;
}

/*
================
DARK_kill

Removes the overlay immediately and frees its menu
================
*/
void DARK_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_DARKNESS].lut = NULL;
    MENU_close(menu);
}

/*
================
DARK_ctrl

Adjusts the overlay's position, size and colour towards the requested values once per tick.
Returns 0 to keep the menu open.
================
*/
int DARK_ctrl(void *menu, void *mlist, int tick)
{
    DARK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DARKNESS];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
DARK_ctrl_close

Fades the overlay out. Closes the menu and returns 1 if the overlay's x coordinate is at least 0x9CB0, and returns 0 otherwise.
================
*/
int DARK_ctrl_close(void *menu, void *mlist, int tick)
{
    DARK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DARKNESS];
    int tx = 0x9CB0;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    // BUG: The overlay fades and doesn't slide away. With the default x of 0x8000 it never ends here, and stays until the next one is created.
    if (mt->m.nf.x >= tx) {
        DARK_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
DARK_draw

Draws the overlay unless it is fully transparent. Returns 0 either way.
================
*/
int DARK_draw(void *menu, void *mlist, int tick)
{
    DARK *mt = menu;

    if (mt->m.nf.a) {
        if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
            TXS_updvtx2(mt->v, &mt->m.nf, -320 * 16, -112 * 16, 640 * 16, 224 * 16);
        }

        {
            UINT32 rgba = FLD_RGBA(mt->m.nf);

            GRBAT_reset();
            GRBAT_set_bgn();
            GRBAT_set_f(mt->v, GRB_RECT, rgba);
            GRBAT_flush();
        }
    }
    return 0;
}

/*
================
DARK_dispat

Handles overlay commands. A create request updates an open overlay in place.
After a close request, creating or showing the overlay replaces any copy still fading out.
================
*/
void DARK_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    DARK *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = DARK_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            DARK_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            DARK_kill(mt);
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
            ml->ut = DARK_create(root);
        }
        break;
    }
}
