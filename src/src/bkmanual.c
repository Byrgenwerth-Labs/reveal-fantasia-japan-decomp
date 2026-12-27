// bkmanual.c -- the control guide for the book and the fairy list

#include "common.h"

/*
================
_position

Supplies defaults for any part of the guide's position, size or colour the caller leaves unset
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8010;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8568;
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
_reset

Refreshes the guide for the current menu. The bits in post[0] choose which labels appear lighter.
================
*/
static void _reset(BKMAN *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;
    mt->nocur = ml->post[0];
    BKMAN_updatetext(mt, ml0, pWorld->font, cnf);
}

/*
================
BKMAN_create

Opens a new guide under elte and returns it. The guide expands from zero width and half height as it fades in.
It replaces any previous guide, even one still fading out.
================
*/
void *BKMAN_create(void *elte)
{
    BKMAN *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_BKMANUAL];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        BKMAN_kill(ml->lut);
    }
    mt = MENU_const(sizeof(BKMAN));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[7]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = ml->h >> 1;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 594, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = -1;
    mt->wv.lwait = 0;

    mt->m.ctrl = BKMAN_ctrl;
    mt->m.draw = BKMAN_draw;
    _reset(mt, ml, ml0, cnf);
    return mt;
}

/*
================
BKMAN_close

Starts fading the guide out. The menu entry keeps it in lut until the guide is removed.
================
*/
void BKMAN_close(void *menu)
{
    ((MENU *) menu)->ctrl = BKMAN_ctrl_close;
}

/*
================
BKMAN_kill

Releases the guide and its text immediately, even during a fade
================
*/
void BKMAN_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_BKMANUAL];

    FNT_relcell(&((BKMAN *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
BKMAN_updatetext

Lays out all the control labels before the guide is drawn. The last two buttons share a label for turning pages
in the book. In the fairy list they have separate labels for sorting by number and by name.
================
*/
void BKMAN_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    BKMAN *mt = menu;
    MENULIST *ml0 = mlist;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;

    FNT_relcell(wv);

    mt->at.w = 256;
    mt->at.h = 256;

    ap->y = 8 * 8;
    if (mt->nocur & 0x01) {
        mt->at.r0 = 136;
        mt->at.r1 = 173;
        mt->at.g0 = 109;
        mt->at.g1 = 131;
        mt->at.b0 = 65;
        mt->at.b1 = 76;
    } else {
        mt->at.r0 = 32;
        mt->at.r1 = 106;
        mt->at.g0 = 19;
        mt->at.g1 = 63;
        mt->at.b0 = 10;
        mt->at.b1 = 32;
    }
    ap->x = 36 * 16;
    FNT_str(fp, ap, 1, "選択");

    if (mt->nocur & 0x02) {
        mt->at.r0 = 136;
        mt->at.r1 = 173;
        mt->at.g0 = 109;
        mt->at.g1 = 131;
        mt->at.b0 = 65;
        mt->at.b1 = 76;
    } else {
        mt->at.r0 = 32;
        mt->at.r1 = 106;
        mt->at.g0 = 19;
        mt->at.g1 = 63;
        mt->at.b0 = 10;
        mt->at.b1 = 32;
    }
    ap->x = 116 * 16;
    FNT_str(fp, ap, 1, "決定");

    if (mt->nocur & 0x04) {
        mt->at.r0 = 136;
        mt->at.r1 = 173;
        mt->at.g0 = 109;
        mt->at.g1 = 131;
        mt->at.b0 = 65;
        mt->at.b1 = 76;
    } else {
        mt->at.r0 = 32;
        mt->at.r1 = 106;
        mt->at.g0 = 19;
        mt->at.g1 = 63;
        mt->at.b0 = 10;
        mt->at.b1 = 32;
    }
    ap->x = 196 * 16;
    FNT_str(fp, ap, 1, "閉じる");

    if (mt->nocur & 0x08) {
        mt->at.r0 = 136;
        mt->at.r1 = 173;
        mt->at.g0 = 109;
        mt->at.g1 = 131;
        mt->at.b0 = 65;
        mt->at.b1 = 76;
    } else {
        mt->at.r0 = 32;
        mt->at.r1 = 106;
        mt->at.g0 = 19;
        mt->at.g1 = 63;
        mt->at.b0 = 10;
        mt->at.b1 = 32;
    }
    ap->x = 296 * 16;
    // The extra backslash preserves the second byte of 表 in Shift-JIS.
    FNT_str(fp, ap, 1, "一覧表\示");

    if (ml0[ML_BKFAIRY].ctrl) {
        if (mt->nocur & 0x10) {
            mt->at.r0 = 136;
            mt->at.r1 = 173;
            mt->at.g0 = 109;
            mt->at.g1 = 131;
            mt->at.b0 = 65;
            mt->at.b1 = 76;
        } else {
            mt->at.r0 = 32;
            mt->at.r1 = 106;
            mt->at.g0 = 19;
            mt->at.g1 = 63;
            mt->at.b0 = 10;
            mt->at.b1 = 32;
        }
        ap->x = 416 * 16;
        FNT_str(fp, ap, 1, "番号順");

        if (mt->nocur & 0x20) {
            mt->at.r0 = 136;
            mt->at.r1 = 173;
            mt->at.g0 = 109;
            mt->at.g1 = 131;
            mt->at.b0 = 65;
            mt->at.b1 = 76;
        } else {
            mt->at.r0 = 32;
            mt->at.r1 = 106;
            mt->at.g0 = 19;
            mt->at.g1 = 63;
            mt->at.b0 = 10;
            mt->at.b1 = 32;
        }
        ap->x = 516 * 16;
        FNT_str(fp, ap, 1, "名前順");
    } else {
        if (mt->nocur & 0x10) {
            mt->at.r0 = 136;
            mt->at.r1 = 173;
            mt->at.g0 = 109;
            mt->at.g1 = 131;
            mt->at.b0 = 65;
            mt->at.b1 = 76;
        } else {
            mt->at.r0 = 32;
            mt->at.r1 = 106;
            mt->at.g0 = 19;
            mt->at.g1 = 63;
            mt->at.b0 = 10;
            mt->at.b1 = 32;
        }
        ap->x = 436 * 16;
        FNT_str(fp, ap, 1, "ページめくり");
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
BKMAN_ctrl

Moves the guide towards the position, size and colour in its entry.
Refreshes the labels when the button mask in post[0] changes. Returns 0 to keep the guide open.
================
*/
int BKMAN_ctrl(void *menu, void *mlist, int tick)
{
    BKMAN *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_BKMANUAL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    if (ml->post[0] != mt->nocur) {
        mt->nocur = ml->post[0];
        BKMAN_updatetext(mt, ml0, pWorld->font, pWorld->cnf);
    }
    return 0;
}

/*
================
BKMAN_ctrl_close

Shrinks the guide as it fades out. Returns 0 while it is closing and 1 once the guide has been removed.
================
*/
int BKMAN_ctrl_close(void *menu, void *mlist, int tick)
{
    BKMAN *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BKMANUAL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, ml->h >> 1, 4);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        BKMAN_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
BKMAN_draw

Draws the guide with the last two buttons together in the book and apart in the fairy list.
Each set bit in nocur dims one button, starting at the left. Returns 0 even when the guide is fully transparent.
================
*/
int BKMAN_draw(void *menu, void *mlist, int tick)
{
    BKMAN *mt = menu;
    MENULIST *ml0 = mlist;
    MENUROOT *root;
    FontContainer *fp;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        // Button positions are relative to the centre of the 594 by 42 guide.
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -297 * 16, -21 * 8);
        TXS_updvtx(&mt->v[348], &mt->m.nf, MENU_TEXTURE(root, 20), (16 - 297) * 16, (9 - 21) * 8);
        TXS_updvtx(&mt->v[350], &mt->m.nf, MENU_TEXTURE(root, 22), (96 - 297) * 16, (10 - 21) * 8);
        TXS_updvtx(&mt->v[352], &mt->m.nf, MENU_TEXTURE(root, 23), (176 - 297) * 16, (10 - 21) * 8);
        TXS_updvtx(&mt->v[354], &mt->m.nf, MENU_TEXTURE(root, 21), (276 - 297) * 16, (10 - 21) * 8);
        TXS_updvtx(&mt->v[356], &mt->m.nf, MENU_TEXTURE(root, 25), (396 - 297) * 16, (12 - 21) * 8);
        if (ml0[ML_BKFAIRY].ctrl) {
            TXS_updvtx(&mt->v[358], &mt->m.nf, MENU_TEXTURE(root, 26), (496 - 297) * 16, (12 - 21) * 8);
        } else {
            TXS_updvtx(&mt->v[358], &mt->m.nf, MENU_TEXTURE(root, 26), (416 - 297) * 16, (12 - 21) * 8);
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    GRBAT_set_txsa(&mt->v[348], MENU_TEXTURE(root, 20), rgba, (mt->nocur & 0x01) ? 64 : 128);
    GRBAT_set_txsa(&mt->v[350], MENU_TEXTURE(root, 22), rgba, (mt->nocur & 0x02) ? 64 : 128);
    GRBAT_set_txsa(&mt->v[352], MENU_TEXTURE(root, 23), rgba, (mt->nocur & 0x04) ? 64 : 128);
    GRBAT_set_txsa(&mt->v[354], MENU_TEXTURE(root, 21), rgba, (mt->nocur & 0x08) ? 64 : 128);
    GRBAT_set_txsa(&mt->v[356], MENU_TEXTURE(root, 25), rgba, (mt->nocur & 0x10) ? 64 : 128);
    GRBAT_set_txsa(&mt->v[358], MENU_TEXTURE(root, 26), rgba, (mt->nocur & 0x20) ? 64 : 128);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
BKMAN_dispat

Handles commands in the guide's menu entry. Create and show both open a missing guide or refresh its labels.
For an existing guide, only create fills in missing position, size and colour settings.
================
*/
void BKMAN_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    BKMAN *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = BKMAN_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            BKMAN_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            BKMAN_kill(mt);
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
            ml->ut = BKMAN_create(root);
        }
        break;
    }
}
