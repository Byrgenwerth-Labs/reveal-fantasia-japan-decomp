// miraclei.c -- the info window that shows a miracle fairy's name, symbol and synchro rate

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
        ml->x = 0x8AB0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7B98;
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
MRCLI_create

Opens the miracle info window below elte, replacing any previous one, and fills in the selected fairy's text.
Returns the new menu.
================
*/
void *MRCLI_create(void *elte)
{
    MRCLI *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MIRACLEI];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        MRCLI_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MRCLI));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[10]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x9F10;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w >> 2;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 234, 102, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->wv.lwait = 0;

    mt->m.ctrl = MRCLI_ctrl;
    mt->m.draw = MRCLI_draw;

    MRCLI_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
MRCLI_close

Starts sliding and fading the window out so it closes once it disappears
================
*/
void MRCLI_close(void *menu)
{
    ((MENU *) menu)->ctrl = MRCLI_ctrl_close;
}

/*
================
MRCLI_kill

Frees the window's text cells and removes the menu immediately
================
*/
void MRCLI_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MIRACLEI];

    FNT_relcell(&((MRCLI *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MRCLI_updatetext

Rebuilds the window's text for the miracle fairy currently selected in the miracle list, showing its name, symbol and synchro rate.
The colour of the synchro rate depends on post[1] of the menu's entry (1 blue, 2 red, otherwise default).
================
*/
void MRCLI_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MRCLI *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIRACLEI];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int n = ((MENULIST *) mlist)[ML_MIRACLES].post[0];

    FNT_relcell(wv);

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 256;
    mt->at.h = 256;

    mt->at.x = 256;
    ap->y = 64;
    FNT_str(fp, ap, 1, artbook[n + 30].name);
    mt->at.x = 576;
    ap->y = 320;
    FNT_str(fp, ap, 1, "シンボル　＝");
    mt->at.x = 2816;
    switch (n) {
    case 0:
        FNT_str(fp, ap, 1, "愛情");
        break;
    case 1:
        FNT_str(fp, ap, 1, "真実");
        break;
    case 2:
        FNT_str(fp, ap, 1, "希望");
        break;
    case 3:
        FNT_str(fp, ap, 1, "正義");
        break;
    case 4:
        FNT_str(fp, ap, 1, "勇気");
        break;
    case 5:
        FNT_str(fp, ap, 1, "追憶");
        break;
    case 6:
        FNT_str(fp, ap, 1, "献身");
        break;
    case 7:
        FNT_str(fp, ap, 1, "友情");
        break;
    case 8:
        FNT_str(fp, ap, 1, "自由");
        break;
    }

    ap->x = 576;
    ap->y = 544;
    FNT_str(fp, ap, 1, "シンクロ率＝");
    mt->at.w = 192;
    switch (ml->post[1]) {
    case 1:
        mt->at.r0 = 64;
        mt->at.r1 = 106;
        mt->at.g0 = 64;
        mt->at.g1 = 63;
        mt->at.b0 = 128;
        mt->at.b1 = 32;
        break;
    case 2:
        mt->at.r0 = 128;
        mt->at.r1 = 106;
        mt->at.g0 = 64;
        mt->at.g1 = 63;
        mt->at.b0 = 64;
        mt->at.b1 = 32;
        break;
    }

    FNT_str(fp, ap, 1, STR_dec2str(buf, cnf->sync[n], 3, 0));
    FNT_ch(fp, ap, 1, '%');

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
MRCLI_ctrl

Moves the window's position, size and colour towards those in its menu entry. Returns 0.
================
*/
int MRCLI_ctrl(void *menu, void *mlist, int tick)
{
    MRCLI *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIRACLEI];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
MRCLI_ctrl_close

Slides, shrinks and fades the window out. Returns 1 once it has disappeared and closed, or 0 while it is still visible.
================
*/
int MRCLI_ctrl_close(void *menu, void *mlist, int tick)
{
    MRCLI *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIRACLEI];
    int tx = 0x9F10;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        MRCLI_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MRCLI_draw

Draws the window background and its text unless it is fully transparent. Returns 0 in either case.
================
*/
int MRCLI_draw(void *menu, void *mlist, int tick)
{
    MRCLI *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIRACLEI];    // guess: nothing reads it
    FontContainer *fp;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -117 * 16, -51 * 8);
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
MRCLI_dispat

Handles commands in the miracle info window's menu entry.
Creating or showing the window when it is already open refreshes its text for the currently selected miracle fairy.
================
*/
void MRCLI_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MRCLI *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            MRCLI_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MRCLI_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MRCLI_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MRCLI_kill(mt);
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
            MRCLI_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MRCLI_create(root);
        }
        break;
    }
}
