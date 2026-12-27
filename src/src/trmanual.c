// trmanual.c -- the button guide for Select, Confirm and Cancel

#include "common.h"

/*
================
_position

Fills in the guide's default position, size and colour wherever the caller left them out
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
TRMAN_create

Replaces any previous button guide and returns the new one under elte.
It clears post[0] so Select and Confirm start in the same colour as Cancel.
================
*/
void *TRMAN_create(void *elte)
{
    TRMAN *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_TRMANUAL];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        TRMAN_kill(ml->lut);
    }
    mt = MENU_const(sizeof(TRMAN));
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
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 594, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = -1;
    mt->wv.lwait = 0;

    mt->m.ctrl = TRMAN_ctrl;
    mt->m.draw = TRMAN_draw;

    ml->post[0] = 0;
    mt->nocur = 0;
    TRMAN_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
TRMAN_close

Starts shrinking and fading out the guide. The menu closes when the fade ends.
================
*/
void TRMAN_close(void *menu)
{
    ((MENU *) menu)->ctrl = TRMAN_ctrl_close;
}

/*
================
TRMAN_kill

Releases the labels and removes the guide immediately
================
*/
void TRMAN_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_TRMANUAL];

    FNT_relcell(&((TRMAN *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
TRMAN_updatetext

Lays out the three labels, using paler lettering for Select and Confirm when their icons are dimmed
================
*/
void TRMAN_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    TRMAN *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;

    FNT_relcell(wv);
    mt->at.w = 256;
    mt->at.h = 256;

    if (mt->nocur & 2) {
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
    ap->y = 8 * 8;
    ap->x = 256 * 16;
    FNT_str(fp, ap, 1, "決定");

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    ap->x = 396 * 16;
    FNT_str(fp, ap, 1, "キャンセル");

    if (mt->nocur & 1) {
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
    FNT_str(fp, ap, 1, "選択");

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
TRMAN_ctrl

Moves the guide towards the settings in its menu entry. In post[0], bit 0 dims Select and bit 1 dims Confirm.
Returns 0 to keep the guide open.
================
*/
int TRMAN_ctrl(void *menu, void *mlist, int tick)
{
    TRMAN *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_TRMANUAL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    if (ml->post[0] != mt->nocur) {
        mt->nocur = ml->post[0];
        TRMAN_updatetext(mt, ml0, pWorld->font, pWorld->cnf);
    }
    return 0;
}

/*
================
TRMAN_ctrl_close

Shrinks the guide as it fades out. Returns 0 while it is visible and 1 once the menu has closed.
================
*/
int TRMAN_ctrl_close(void *menu, void *mlist, int tick)
{
    TRMAN *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRMANUAL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, ml->h >> 1, 4);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        TRMAN_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
TRMAN_draw

Draws the guide, button icons and labels unless the guide is fully transparent. Returns 0 in either case.
================
*/
int TRMAN_draw(void *menu, void *mlist, int tick)
{
    TRMAN *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRMANUAL];    // guess: nothing reads it
    MENUROOT *root;
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -297 * 16, -21 * 8);
        TXS_updvtx(&mt->v[348], &mt->m.nf, MENU_TEXTURE(root, 20), -201 * 16, -13 * 8);
        TXS_updvtx(&mt->v[350], &mt->m.nf, MENU_TEXTURE(root, 22), -61 * 16, -11 * 8);
        TXS_updvtx(&mt->v[352], &mt->m.nf, MENU_TEXTURE(root, 23), 79 * 16, -11 * 8);
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
        GRBAT_set_txsa(&mt->v[350], MENU_TEXTURE(root, 22), rgba, (mt->nocur & 2) ? 64 : 128);
        GRBAT_set_txs(&mt->v[352], MENU_TEXTURE(root, 23), rgba);
        GRBAT_set_txsa(&mt->v[348], MENU_TEXTURE(root, 20), rgba, (mt->nocur & 1) ? 64 : 128);
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
TRMAN_dispat

Handles the button guide's menu command. Create and Show both refresh the labels if the guide exists or open it if it doesn't.
================
*/
void TRMAN_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    TRMAN *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            TRMAN_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = TRMAN_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            TRMAN_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            TRMAN_kill(mt);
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
            TRMAN_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = TRMAN_create(root);
        }
        break;
    }
}
