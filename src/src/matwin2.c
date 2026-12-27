// matwin2.c -- the window that shows a material's description, rarity and what it can be mixed into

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
        ml->x = 0x88E0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8158;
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
MATW2_create

Opens the material detail window below elte, replacing any closing instance. Starts off to the right,
collapsed and transparent so it slides in, and fills in the text for the selected material. Returns the new menu.
================
*/
void *MATW2_create(void *elte)
{
    MATW2 *mt;
    MENULIST *ml;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    GAMECNF *cnf = pWorld->cnf;

    ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MATWIN2];

    if (ml->lut) {
        MATW2_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MATW2));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x9D40;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 297, 304, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 2;
    mt->at.ind = 272;
    mt->wv.lwait = 0;
    mt->wv.y0 = 128;
    mt->wv.y1 = 2336;

    mt->m.ctrl = MATW2_ctrl;
    mt->m.draw = MATW2_draw;

    MATW2_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
MATW2_close

Starts sliding and fading the material detail window out so it can close itself
================
*/
void MATW2_close(void *menu)
{
    ((MENU *) menu)->ctrl = MATW2_ctrl_close;
}

/*
================
MATW2_kill

Releases the window's text and removes the menu immediately
================
*/
void MATW2_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MATWIN2];

    FNT_relcell(&((MATW2 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MATW2_updatetext

Rebuilds the window's text for the material selected in the material list. Shows its description and up to three
materials that can be mixed from it, with their stock counts, hiding undiscovered ones as question marks.
================
*/
void MATW2_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MATW2 *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int i;
    int j = ((MENULIST *) mlist)[ML_MATWIN1].pos[1];
    int k;

    mt->lcur = j;
    FNT_relcell(wv);

    if (!j) {
        return;
    }

    mt->at.r0 = 52;
    mt->at.r1 = 126;
    mt->at.g0 = 39;
    mt->at.g1 = 83;
    mt->at.b0 = 30;
    mt->at.b1 = 52;
    mt->at.f = 0x11;
    mt->at.x = 272;
    ap->y = 264;
    FNT_printf(fp, ap, 1, mater[j].txt, NULL);

    ap->y = 1128;
    for (i = 0; i < 3; i++) {
        k = mater[j].tmk[i];
        if (!k) {
            break;
        }

        if (cnf->mater[k]) {
            mt->at.r0 = 52;
            mt->at.r1 = 126;
            mt->at.g0 = 39;
            mt->at.g1 = 83;
            mt->at.b0 = 30;
            mt->at.b1 = 52;
        } else {
            mt->at.r0 = 146;
            mt->at.r1 = 183;
            mt->at.g0 = 124;
            mt->at.g1 = 146;
            mt->at.b0 = 95;
            mt->at.b1 = 106;
        }

        if (GCNF_FLAG(cnf, k + 200)) {
            ap->x = 592;
            FNT_str(fp, ap, 1, mater[k].name);
            ap->x = 3968;
            mt->at.w = 192;
            FNT_str(fp, ap, 1, STR_dec2str(buf, cnf->mater[k], 2, 0));
        } else {
            ap->x = 592;
            FNT_str(fp, ap, 1, "？？？？？");
        }
        mt->at.w = 256;
        ap->y += 224;
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
MATW2_ctrl

Moves the window towards the position, size and colour in its menu entry. Always returns 0.
================
*/
int MATW2_ctrl(void *menu, void *mlist, int tick)
{
    MATW2 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATWIN2];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
MATW2_ctrl_close

Slides and fades the window out to the right. Returns 1 once it has closed, 0 while it is still visible.
================
*/
int MATW2_ctrl_close(void *menu, void *mlist, int tick)
{
    MATW2 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATWIN2];
    int tx = 0x9CB0;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.x >= tx) {
        MATW2_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MATW2_draw

Draws the material detail panel, the rarity stars and the text, sharing textures with the material list window. Always returns 0.
================
*/
int MATW2_draw(void *menu, void *mlist, int tick)
{
    MATW2 *mt = menu;
    MENULIST *ml0 = mlist;
    FontContainer *fp;
    MENU *node;
    UINT32 rgba;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    node = ml0[ML_MATWIN1].ut;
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
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 2), -2376, -1216);
    }

    {
        int i;
        int i0 = mater[ml0[ML_MATWIN1].pos[1]].rare;
        int j;
        int k;

        i0 = MIN(i0, 5);
        j = 334;
        k = -2104;
        for (i = 0; i < i0; i++) {
            TXS_updvtx(&mt->v[j], &mt->m.nf, MENU_TEXTURE(node, 3), k, 744);
            j += 8;
            k += 384;
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 2), rgba);

    {
        int i;
        int i0 = mater[ml0[ML_MATWIN1].pos[1]].rare;
        int j;

        i0 = MIN(i0, 5);
        j = 334;
        for (i = 0; i < i0; i++) {
            GRBAT_set_txs(&mt->v[j], MENU_TEXTURE(node, 3), rgba);
            j += 8;
        }
    }

    GRBAT_flush();
    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
MATW2_dispat

Creates, closes, removes, hides or shows the material detail window according to the command in its menu entry
================
*/
void MATW2_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MATW2 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MATW2_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MATW2_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MATW2_kill(mt);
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
            ml->ut = MATW2_create(root);
        }
        break;
    }
}
