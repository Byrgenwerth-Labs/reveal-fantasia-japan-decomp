// nameplt.c -- the nameplate above the first message window

#include "common.h"

/*
================
_position

Fills in the nameplate's default position, size and colour wherever the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x71C0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x79C0;
    }
    if (!(f & MLF_Z)) {
        ml->z = 1;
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
NPLT_create

Replaces any previous nameplate with one showing the name from the first message window.
Returns the new menu under elte.
================
*/
void *NPLT_create(void *elte)
{
    NPLT *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_NAMEPLT];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        NPLT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(NPLT));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h - (ml->h >> 2);
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 160, 24, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x13;
    mt->at.sy = mt->at.sx = 1;
    mt->at.gy = 0;
    mt->wv.lwait = 0;

    mt->m.ctrl = NPLT_ctrl;
    mt->m.draw = NPLT_draw;
    NPLT_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
NPLT_close

Closes the nameplate immediately without a fade
================
*/
void NPLT_close(void *menu)
{
    NPLT_kill(menu);
}

/*
================
NPLT_kill

Frees the text and removes the nameplate from the menu
================
*/
void NPLT_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_NAMEPLT];

    FNT_relcell(&((NPLT *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
NPLT_updatetext

Replaces the text on the plate with the current name from the first message window
================
*/
void NPLT_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FONTATTR *ap = &((NPLT *) menu)->at;
    FONTWV *wv = &((NPLT *) menu)->wv;
    WINDOW *wp = &pWorld->window->window[0];    // our name

    FNT_relcell(wv);
    ap->x = 0;
    ap->y = 0;
    FNT_printf(fonc, ap, 1, wp->name, NULL);

    ((NPLT *) menu)->wv.f |= 0x4;
    FNT_updatewin(fonc, wv, ap, 0);
}

/*
================
NPLT_ctrl

Keeps the plate above the message window and adjusts it towards three quarters of the requested height.
Returns 0 to keep the plate open.
================
*/
int NPLT_ctrl(void *menu, void *mlist, int tick)
{
    NPLT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_NAMEPLT];
    WINDOW *wp = &pWorld->window->window[0];
    int i;

    mt->m.nf.x = ml->x = wp->fontwv.ox + wp->fontwv.nf.x + 88 * 16;
    mt->m.nf.y = ml->y = wp->fontwv.oy + wp->fontwv.nf.y - 12 * 16;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_H);
        MENU_updfld_h(mt, ml->h - (ml->h >> 2), 2);
    }
    ml->f = 0;
    return 0;
}

/*
================
NPLT_draw

Draws the name over a background shaded with the message window's colours.
Returns 0 even when the plate is hidden or fully transparent.
================
*/
int NPLT_draw(void *menu, void *mlist, int tick)
{
    NPLT *mt = menu;
    MENUROOT *root;
    FontContainer *fp;
    WINDOW *wp = &pWorld->window->window[0];
    UINT32 bcol[4];
    WORLD *w;    // our name

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    w = pWorld;
    fp = w->font;
    mt->wv.nf = mt->m.nf;
    MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL);
    TXS_updvtx2(mt->v, &mt->m.nf, -90 * 16, -11 * 16, 178 * 16, 21 * 16);
    TXS_updvtx(&mt->v[2], &mt->m.nf, MENU_TEXTURE(root, 51), -92 * 16, -12 * 16);

    GRBAT_reset();
    GRBAT_set_bgn();
    bcol[0] = *(UINT32 *) wp->fontwv.rgba[8];
    bcol[1] = *(UINT32 *) wp->fontwv.rgba[1];
    bcol[2] = *(UINT32 *) wp->fontwv.rgba[8];
    bcol[3] = *(UINT32 *) wp->fontwv.rgba[1];
    GRBAT_set_g(mt->v, GRB_RECT, bcol);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
NPLT_dispat

Handles the command in the nameplate's menu entry.
Creating or showing an existing plate refreshes the name on it.
================
*/
void NPLT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    NPLT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            NPLT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = NPLT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            NPLT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            NPLT_kill(mt);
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
            NPLT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = NPLT_create(root);
        }
        break;
    }
}
