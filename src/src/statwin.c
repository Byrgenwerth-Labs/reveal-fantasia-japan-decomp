// statwin.c -- the player's status window

#include "common.h"

/*
================
_position

Fills in the window's default position, size and colour wherever the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8C80;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7FF0;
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
STAW_create

Replaces any previous status window and returns the new one as a child of elte.
The window starts off screen to the right with the current fairy count and level.
================
*/
void *STAW_create(void *elte)
{
    STAW *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_STATWIN];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        STAW_kill(ml->lut);
    }
    mt = MENU_const(sizeof(STAW));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 200, 144, 20, 24, 640, 224, 0, 4);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x9E00;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x10 | 0x01;
    mt->at.sy = mt->at.sx = 1;
    mt->wv.lwait = 0;

    mt->m.ctrl = STAW_ctrl;
    mt->m.draw = STAW_draw;

    GCNF_nfairyreculc(cnf);
    mt->mnyp = cnf->credit;
    mt->crnp = cnf->nfairy;
    STAW_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
STAW_close

Asks the status window to start closing on its next update
================
*/
void STAW_close(void *menu)
{
    ((MENU *) menu)->ctrl = STAW_ctrl_close;
}

/*
================
STAW_kill

Removes the status window and frees its text without waiting for the next update
================
*/
void STAW_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_STATWIN];

    FNT_relcell(&((STAW *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
STAW_updatetext

Prepares the player's level title and the name of the fairy in sync, if any.
Call this again when either name changes.
================
*/
void STAW_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FONTATTR *ap;
    UINT32 args[4];

    ap = &((STAW *) menu)->at;
    FNT_relcell(&((STAW *) menu)->wv);
    ap->r0 = ap->g0 = ap->b0 = 200;

    ap->ind = ap->x = 12 * 16;
    ap->y = 20 * 16;

    ((STAW *) menu)->at.w = 192;
    ((STAW *) menu)->at.h = 192;
    FNT_printf(fonc, ap, 1, "レベル\n", args);

    ((STAW *) menu)->at.w = 256;
    ((STAW *) menu)->at.h = 256;
    args[0] = (UINT32) levtbl[((GAMECNF *) gcnf)->lev].name;
    FNT_printf(fonc, ap, 1, "%s\n", args);

    if (((GAMECNF *) gcnf)->msync >= 0) {
        ((STAW *) menu)->at.w = 192;
        ((STAW *) menu)->at.h = 192;
        FNT_printf(fonc, ap, 1, "ティアラフェ\n", args);

        ((STAW *) menu)->at.w = 256;
        ((STAW *) menu)->at.h = 256;
        FNT_printf(fonc, ap, 1, artbook[((GAMECNF *) gcnf)->msync + 30].name, args);
    }
}

/*
================
_ctrl_comm

Recounts the fairies and moves the money and fairy counters towards their totals by one per tick
================
*/
static void _ctrl_comm(STAW *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf;
    int mny;
    int crn;

    cnf = pWorld->cnf;
    GCNF_nfairyreculc(cnf);
    mny = cnf->credit;
    crn = cnf->nfairy;

    if (mt->mnyp > mny) {
        mt->mnyp = MAX(mt->mnyp - tick, mny);
    } else {
        mt->mnyp = MIN(mt->mnyp + tick, mny);
    }

    if (mt->crnp > crn) {
        mt->crnp = MAX(mt->crnp - tick, crn);
    } else {
        mt->crnp = MIN(mt->crnp + tick, crn);
    }
}

/*
================
STAW_ctrl

Slides the window into place and updates the money and fairy counters.
Returns 0 to keep the window open.
================
*/
int STAW_ctrl(void *menu, void *mlist, int tick)
{
    STAW *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_STATWIN];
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
STAW_ctrl_close

Shrinks and fades the window as it moves towards its starting position on the right.
Returns 1 once it has closed the window and 0 as long as it is open.
================
*/
int STAW_ctrl_close(void *menu, void *mlist, int tick)
{
    STAW *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_STATWIN];
    int tx = 0x9E00;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    // BUG: The window comes from the left, so this is true at the first update already, and it vanishes at once.
    if (mt->m.nf.x <= tx) {
        STAW_kill(menu);
        return 1;
    }

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
STAW_draw

Draws the fairy count without leading zeroes and the text prepared by STAW_updatetext.
Returns 0 even when the window is fully transparent and nothing is drawn.
================
*/
int STAW_draw(void *menu, void *mlist, int tick)
{
    STAW *mt = menu;
    MENUROOT *root;
    WORLD *wp;    // our name
    FontContainer *fp;
    int alp;
    UINT32 rgba;
    int n;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    wp = pWorld;
    fp = wp->font;
    alp = mt->m.nf.a;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -100 * 16, -36 * 16, 200 * 16, 72 * 16);
        TXS_updvtx(&mt->v[2], &mt->m.nf, MENU_TEXTURE(root, 49), -93 * 16, -37 * 16);

        TXS_updvtx(&mt->v[46], &mt->m.nf, MENU_TEXTURE(root, 31), -41 * 16, -31 * 16);
        TXS_updvtx(&mt->v[48], &mt->m.nf, MENU_TEXTURE(root, 31), -32 * 16, -31 * 16);
        TXS_updvtx(&mt->v[50], &mt->m.nf, MENU_TEXTURE(root, 31), -23 * 16, -31 * 16);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x33000000, alp);
    GRBAT_set_txs(&mt->v[2], MENU_TEXTURE(root, 49), rgba);

    n = mt->crnp;
    if (n >= 100) {
        GRBAT_set_txs(&mt->v[46], MENU_TEXTURE(root, 31 + n / 100), rgba);
    }
    if (n >= 10) {
        GRBAT_set_txs(&mt->v[48], MENU_TEXTURE(root, 31 + n / 10 % 10), rgba);
    }
    GRBAT_set_txs(&mt->v[50], MENU_TEXTURE(root, 31 + n % 10), rgba);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
STAW_dispat

Handles commands for the status window. A second create command keeps the window
and reapplies the defaults for any fields the caller left out. Showing a missing window opens it.
================
*/
void STAW_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    STAW *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = STAW_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            STAW_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            STAW_kill(mt);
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
            ml->ut = STAW_create(root);
        }
        break;
    }
}
