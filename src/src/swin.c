// swin.c -- the status windows that show the player's money and fairy count

#include "common.h"

/*
================
_position

Fills in the default position, size and colour of the money (mode 0) or fairy-count (mode 1) window where the caller left them out
================
*/
static void _position(MENULIST *ml, int mode)
{
    int f = ml->f;

    switch (mode) {
    case 0:
        if (!(f & MLF_X)) {
            ml->x = 0x8DA0;
        }
        if (!(f & MLF_Y)) {
            ml->y = 0x8428;
        }
        if (!(f & MLF_Z)) {
            ml->z = 5;
        }
        break;
    case 1:
        if (!(f & MLF_X)) {
            ml->x = 0x8B20;
        }
        if (!(f & MLF_Y)) {
            ml->y = 0x8890;
        }
        if (!(f & MLF_Z)) {
            ml->z = 5;
        }
        break;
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
SWIN_create

Opens a status window below elte for money (mode 0) or the fairy count (mode 1), replacing any previous one of the same kind.
Returns the new window, or NULL for another mode.
================
*/
void *SWIN_create(void *elte, int mode)
{
    SWIN *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml;

    switch (mode) {
    case 0:
        ml = &ml0[ML_SWIN_CREDIT];
        break;
    case 1:
        ml = &ml0[ML_SWIN_NFAIRY];
        break;
    default:
        return NULL;
    }

    if (ml->lut) {
        SWIN_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SWIN));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml, mode);

    mt->mode = mode;
    mt->m.prio = ml->z;
    switch (mode) {
    case 0:
        mt->m.nf.x = 0xA230;
        mt->m.nf.y = ml->y;
        break;
    case 1:
        mt->m.nf.x = 0x9BF0;
        mt->m.nf.y = ml->y;
        break;
    }
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 134, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 192;
    mt->at.h = 256;
    mt->at.f = 0x13;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;

    mt->m.ctrl = SWIN_ctrl;
    mt->m.draw = SWIN_draw;
    return mt;
}

/*
================
SWIN_close

Starts sliding and fading the status window out so it can close itself
================
*/
void SWIN_close(void *menu)
{
    ((MENU *) menu)->ctrl = SWIN_ctrl_close;
}

/*
================
SWIN_kill

Closes the status window immediately and releases its text cells
================
*/
void SWIN_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;

    FNT_relcell(&((SWIN *) menu)->wv);
    switch (((SWIN *) menu)->mode) {
    case 0:
        ml0[ML_SWIN_CREDIT].lut = NULL;
        break;
    case 1:
        ml0[ML_SWIN_NFAIRY].lut = NULL;
        break;
    }
    MENU_close(menu);
}

/*
================
SWIN_ctrl

Moves the status window towards the position, size and colour in its menu entry. Always returns 0.
================
*/
int SWIN_ctrl(void *menu, void *mlist, int tick)
{
    SWIN *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml;
    int i;

    switch (mt->mode) {
    case 0:
        ml = &ml0[ML_SWIN_CREDIT];
        break;
    case 1:
        ml = &ml0[ML_SWIN_NFAIRY];
        break;
    default:
        ml = ml0;
        break;
    }

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    return 0;
}

/*
================
SWIN_ctrl_close

Slides and fades the status window off-screen. Returns 1 once it has closed and 0 while it is still visible.
================
*/
int SWIN_ctrl_close(void *menu, void *mlist, int tick)
{
    SWIN *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml;
    int tx = 0x98D0;
    int i;

    switch (mt->mode) {
    case 0:
        ml = &ml0[ML_SWIN_CREDIT];
        break;
    case 1:
        ml = &ml0[ML_SWIN_NFAIRY];
        break;
    default:
        ml = ml0;
        break;
    }

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.x >= tx) {
        SWIN_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SWIN_draw

Draws the status window frame, its icon and the current value, clamped to 0..99999, unless it is fully transparent. Always returns 0.
================
*/
int SWIN_draw(void *menu, void *mlist, int tick)
{
    SWIN *mt = menu;
    MENUROOT *root;
    GAMECNF *cnf;
    FontContainer *fp;
    int alp;
    int mode;
    UINT32 rgba;
    UINT8 buf[64];

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    cnf = pWorld->cnf;
    fp = pWorld->font;
    mode = mt->mode;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(root, 1), -1072, -168);
        switch (mode) {
        case 0:
            TXS_updvtx(&mt->v[84], &mt->m.nf, MENU_TEXTURE(root, 3), -816, -152);
            break;
        case 1:
            TXS_updvtx(&mt->v[84], &mt->m.nf, MENU_TEXTURE(root, 2), -816, -152);
            break;
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txsa(mt->v, MENU_TEXTURE(root, 1), rgba, alp);
    switch (mode) {
    case 0:
        GRBAT_set_txsa(&mt->v[84], MENU_TEXTURE(root, 3), rgba, alp);
        break;
    case 1:
        GRBAT_set_txsa(&mt->v[84], MENU_TEXTURE(root, 2), rgba, alp);
        break;
    }
    GRBAT_flush();

    mt->at.x = 656;
    mt->at.y = 64;
    switch (mode) {
    case 0:
        FNT_str(fp, &mt->at, 0, STR_dec2str(buf, MIN(MAX(cnf->credit, 0), 99999), 5, 4));
        break;
    case 1:
        FNT_str(fp, &mt->at, 0, STR_dec2str(buf, MIN(MAX(GCNF_nfairyreculc(cnf), 0), 99999), 5, 4));
        break;
    }
    return 0;
}

/*
================
SWIN_dispat_credit

Handles commands in the money status window's menu entry
================
*/
void SWIN_dispat_credit(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SWIN *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml, 0);
        } else {
            ml->ut = SWIN_create(root, 0);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SWIN_close(mt);
            ml->ut = NULL;
            ml->lut = mt;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SWIN_kill(mt);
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
            ml->ut = SWIN_create(root, 0);
        }
        break;
    }
}

/*
================
SWIN_dispat_nfairy

Handles commands in the fairy-count status window's menu entry
================
*/
void SWIN_dispat_nfairy(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SWIN *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml, 1);
        } else {
            ml->ut = SWIN_create(root, 1);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SWIN_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SWIN_kill(mt);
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
            ml->ut = SWIN_create(root, 1);
        }
        break;
    }
}

