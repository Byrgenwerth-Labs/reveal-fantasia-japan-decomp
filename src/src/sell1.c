// sell1.c -- the menu window that shows the selling price of the selected material

#include "common.h"

/*
================
_position

Fills in the window's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8920;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7E28;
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
SELL1_create

Opens the selling-price window below elte, replacing any existing one, and loads its initial price text.
Returns the new menu.
================
*/
void *SELL1_create(void *elte)
{
    SELL1 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_SELL1];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        SELL1_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SELL1));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[9]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x9FF0;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 163, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 192;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.gy = 0;
    mt->wv.lwait = 0;

    mt->m.ctrl = SELL1_ctrl;
    mt->m.draw = SELL1_draw;

    SELL1_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
SELL1_close

Starts sliding and fading the window out so it closes itself once hidden
================
*/
void SELL1_close(void *menu)
{
    ((MENU *) menu)->ctrl = SELL1_ctrl_close;
}

/*
================
SELL1_kill

Ends the window at once and releases its text cells
================
*/
void SELL1_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SELL1];

    FNT_relcell(&((SELL1 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
SELL1_updatetext

Rebuilds the window's text to show the unit price of the material selected in the sell list
================
*/
void SELL1_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((SELL1 *) menu)->at;
    FONTWV *wv = &((SELL1 *) menu)->wv;
    UINT8 buf[64];

    FNT_relcell(wv);
    ((SELL1 *) menu)->at.x = 1408;
    ap->y = 96;
    FNT_str(fp, ap, 1, STR_dec2str(buf, mater[((MENULIST *) mlist)[ML_SELL0].pos[1]].val, 3, 0));

    while (1) {
        FNT_updatewin(fp, wv, ap, 1);
        if (wv->f & 1) {
            break;
        }
    }
}

/*
================
SELL1_ctrl

Moves the window towards the position, size and colour in its menu entry.
Always returns 0 to keep the menu open.
================
*/
int SELL1_ctrl(void *menu, void *mlist, int tick)
{
    SELL1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL1];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
SELL1_ctrl_close

Slides, shrinks and fades the window out.
Returns 1 once it has closed and 0 while it is still visible.
================
*/
int SELL1_ctrl_close(void *menu, void *mlist, int tick)
{
    SELL1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL1];
    int tx = 0x9FF0;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 2);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        SELL1_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SELL1_draw

Draws the window's frame and price text unless it is fully transparent.
Always returns 0.
================
*/
int SELL1_draw(void *menu, void *mlist, int tick)
{
    SELL1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL1];    // guess: nothing reads it
    FontContainer *fp;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -1304, -168);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
SELL1_dispat

Handles commands in the selling-price window's menu entry.
Re-creating or showing an already open window refreshes its displayed price.
================
*/
void SELL1_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SELL1 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            SELL1_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL1_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SELL1_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SELL1_kill(mt);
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
            SELL1_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL1_create(root);
        }
        break;
    }
}
