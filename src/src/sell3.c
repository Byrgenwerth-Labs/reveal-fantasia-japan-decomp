// sell3.c -- the menu that shows the total sale price of the selected material

#include "common.h"

/*
================
_position

Fills in the default position, size and colour where the menu's entry leaves them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8910;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x80E8;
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
SELL3_create

Opens the total-price window below elte, replacing any previous copy, and slides it in from the right.
Returns the new menu.
================
*/
void *SELL3_create(void *elte)
{
    SELL3 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_SELL3];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        SELL3_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SELL3));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0xAC70;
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

    mt->m.ctrl = SELL3_ctrl;
    mt->m.draw = SELL3_draw;

    SELL3_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
SELL3_close

Starts sliding and fading the window out so it closes once it disappears
================
*/
void SELL3_close(void *menu)
{
    ((MENU *) menu)->ctrl = SELL3_ctrl_close;
}

/*
================
SELL3_kill

Releases the window's text cells and ends the menu immediately
================
*/
void SELL3_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SELL3];

    FNT_relcell(&((SELL3 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
SELL3_updatetext

Redraws the displayed total from the selected material's price and the chosen quantity
================
*/
void SELL3_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((SELL3 *) menu)->at;
    FONTWV *wv = &((SELL3 *) menu)->wv;
    UINT8 buf[64];

    FNT_relcell(wv);
    ((SELL3 *) menu)->at.x = 1424;
    ap->y = 96;
    FNT_str(fp, ap, 1, STR_dec2str(buf, mater[((MENULIST *) mlist)[ML_SELL0].pos[1]].val * ((MENULIST *) mlist)[ML_SELL2].post[0], 3, 0));

    while (1) {
        FNT_updatewin(fp, wv, ap, 1);
        if (wv->f & 1) {
            break;
        }
    }
}

/*
================
SELL3_ctrl

Moves the window towards the position, size and colour in its entry.
Always returns 0.
================
*/
int SELL3_ctrl(void *menu, void *mlist, int tick)
{
    SELL3 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL3];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
SELL3_ctrl_close

Slides, shrinks and fades the window out.
Returns 1 once it has closed, or 0 while it is still visible.
================
*/
int SELL3_ctrl_close(void *menu, void *mlist, int tick)
{
    SELL3 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL3];
    int tx = 0xAC70;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 2);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        SELL3_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SELL3_draw

Draws the window using the shared frame texture from the unit-price or material window, followed by the total price text.
Always returns 0.
================
*/
int SELL3_draw(void *menu, void *mlist, int tick)
{
    SELL3 *mt = menu;
    MENULIST *ml0 = mlist;
    MENU *node;
    FontContainer *fp;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    node = ml0[ML_SELL1].ut;
    if (!node) {
        node = ml0[ML_MATWIN1].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }
    fp = pWorld->font;

    mt->wv.nf = mt->m.nf;
    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 3), -1304, -168);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 3), rgba);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
SELL3_dispat

Handles commands in the total-price window's menu entry.
Creating or showing an open window refreshes its displayed total.
================
*/
void SELL3_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SELL3 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            SELL3_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL3_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SELL3_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SELL3_kill(mt);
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
            SELL3_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL3_create(root);
        }
        break;
    }
}
