// r12bar.c -- the bars that show the fairies equipped on R1 and R2

#include "common.h"

/*
================
_position

Fills in default position, size and colour for the R1 (side 0) or R2 (nonzero) bar where the caller left them out
================
*/
static void _position(MENULIST *ml, int side)
{
    int f = ml->f;

    if (side) {
        if (!(f & MLF_X)) {
            ml->x = 0x8C80;
        }
        if (!(f & MLF_Y)) {
            ml->y = 0x7B20;
        }
        if (!(f & MLF_Z)) {
            ml->z = 5;
        }
    } else {
        if (!(f & MLF_X)) {
            ml->x = 0x8C80;
        }
        if (!(f & MLF_Y)) {
            ml->y = 0x7A20;
        }
        if (!(f & MLF_Z)) {
            ml->z = 5;
        }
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
R12BAR_create

Opens the R1 (side 0) or R2 (nonzero) equipped-fairy bar below elte, replacing any bar already open on that side. Returns the new bar menu.
================
*/
void *R12BAR_create(void *elte, int side)
{
    R12BAR *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = side ? &ml0[ML_R12BAR_R2] : &ml0[ML_R12BAR_R1];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        R12BAR_kill(ml->lut);
    }
    mt = MENU_const(sizeof(R12BAR));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml, side);

    mt->side = side;
    mt->m.prio = ml->z;
    mt->m.nf.x = side ? 0x9C20 : 0xA580;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    if (side) {
        FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 240, 24, 20, 24, 640, 224, 0, 0);
    } else {
        FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 240, 24, 20, 24, 640, 224, 0, 0);
    }

    mt->at.ref = 1;
    mt->at.w = 192;
    mt->at.h = 192;
    mt->at.f = 0x13;
    mt->at.r0 = 200;
    mt->at.r1 = 0;
    mt->at.g0 = 200;
    mt->at.g1 = 0;
    mt->at.b0 = 200;
    mt->at.b1 = 0;

    mt->fct = 0;
    mt->m.ctrl = R12BAR_ctrl;
    mt->m.draw = R12BAR_draw;

    if (side) {
        R12BAR_updatetext_r2(mt, ml0, pWorld->font, cnf);
    } else {
        R12BAR_updatetext_r1(mt, ml0, pWorld->font, cnf);
    }
    return mt;
}

/*
================
R12BAR_close

Starts sliding and fading the bar off-screen so it closes itself once gone
================
*/
void R12BAR_close(void *menu)
{
    ((MENU *) menu)->ctrl = R12BAR_ctrl_close;
}

/*
================
R12BAR_kill

Closes the bar immediately and frees its text cells
================
*/
void R12BAR_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = ((R12BAR *) menu)->side ? &ml0[ML_R12BAR_R2] : &ml0[ML_R12BAR_R1];

    FNT_relcell(&((R12BAR *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
R12BAR_updatetext_r1

Rebuilds the bar's text with the name of the fairy currently equipped on R1, or clears it when none is equipped
================
*/
void R12BAR_updatetext_r1(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((R12BAR *) menu)->at;
    FONTWV *wv = &((R12BAR *) menu)->wv;
    int n;

    FNT_relcell(wv);

    n = ((GAMECNF *) gcnf)->eqfairy[0];
    if (n) {
        ((R12BAR *) menu)->at.r0 = 200;
        ((R12BAR *) menu)->at.r1 = 0;
        ((R12BAR *) menu)->at.g0 = 200;
        ((R12BAR *) menu)->at.g1 = 0;
        ((R12BAR *) menu)->at.b0 = 200;
        ((R12BAR *) menu)->at.b1 = 0;
        ((R12BAR *) menu)->at.w = 192;
        ((R12BAR *) menu)->at.h = 192;
        ((R12BAR *) menu)->at.x = 896;
        ((R12BAR *) menu)->at.y = 24;
        FNT_str(fp, ap, 1, eqfairy[n - 1].name);
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
R12BAR_updatetext_r2

Rebuilds the bar's text with the name of the fairy currently equipped on R2, or clears it when none is equipped
================
*/
void R12BAR_updatetext_r2(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((R12BAR *) menu)->at;
    FONTWV *wv = &((R12BAR *) menu)->wv;
    int n;

    FNT_relcell(wv);

    n = ((GAMECNF *) gcnf)->eqfairy[1];
    if (n) {
        ((R12BAR *) menu)->at.r0 = 200;
        ((R12BAR *) menu)->at.r1 = 0;
        ((R12BAR *) menu)->at.g0 = 200;
        ((R12BAR *) menu)->at.g1 = 0;
        ((R12BAR *) menu)->at.b0 = 200;
        ((R12BAR *) menu)->at.b1 = 0;
        ((R12BAR *) menu)->at.w = 192;
        ((R12BAR *) menu)->at.h = 192;
        ((R12BAR *) menu)->at.x = 896;
        ((R12BAR *) menu)->at.y = 24;
        FNT_str(fp, ap, 1, eqfairy[n - 1].name);
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
R12BAR_ctrl

Advances the bar's highlight counter and moves it towards the position, size and colour in its menu entry. Always returns 0.
================
*/
int R12BAR_ctrl(void *menu, void *mlist, int tick)
{
    R12BAR *mt = menu;
    MENULIST *ml = mt->side ? &((MENULIST *) mlist)[ML_R12BAR_R2] : &((MENULIST *) mlist)[ML_R12BAR_R1];
    int i;
    int n = mt->fct + tick;

    mt->fct = n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
R12BAR_ctrl_close

Slides, shrinks and fades the bar off to the right until it reaches its exit position.
Returns 1 once the bar has closed, or 0 while it is still closing.
================
*/
int R12BAR_ctrl_close(void *menu, void *mlist, int tick)
{
    R12BAR *mt = menu;
    MENULIST *ml = mt->side ? &((MENULIST *) mlist)[ML_R12BAR_R2] : &((MENULIST *) mlist)[ML_R12BAR_R1];
    int tx = 0x9F40;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.x >= tx) {
        R12BAR_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
R12BAR_draw

Draws the equipped-fairy bar, its R1/R2 label, its highlight when the fairy-selection menu is on this side, and the fairy's name.
Flashes or pulses the bar background when either of two flags for the equipped fairy is set. Always returns 0.
================
*/
int R12BAR_draw(void *menu, void *mlist, int tick)
{
    R12BAR *mt = menu;
    int side = mt->side;    // our name
    MENUROOT *root;
    GAMECNF *cnf;
    FontContainer *fp;
    int txs_moj;
    int back_cx;
    int back_cy;
    int iscur = ((MENULIST *) mlist)[ML_SELFAIRY].ctrl && ((MENULIST *) mlist)[ML_SELFAIRY].pos[0] == side;
    int equ;
    int alp;
    int v_back;    // our name, like the next four: where the bar, the highlight and the label begin in v
    int v_cur;    // our name
    int v_moj;    // our name
    int moj_cx;    // our name: the place of the label
    int moj_cy;    // our name

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    cnf = pWorld->cnf;
    fp = pWorld->font;
    equ = cnf->eqfairy[mt->side] - 1;

    if (mt->side) {
        back_cx = 1920;
        back_cy = 96;
        v_back = 0;
        v_cur = 2;
        v_moj = 4;
        moj_cx = 160;
        moj_cy = 56;
        txs_moj = 27;
    } else {
        back_cx = 1920;
        back_cy = 96;
        v_back = 0;
        v_cur = 2;
        v_moj = 4;
        moj_cx = 160;
        moj_cy = 56;
        txs_moj = 26;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(&mt->v[v_back], &mt->m.nf, -back_cx, -back_cy, 3840, 192);
        TXS_updvtx(&mt->v[v_moj], &mt->m.nf, MENU_TEXTURE(root, txs_moj + 1), moj_cx - back_cx, moj_cy - back_cy);
    }

    if (iscur) {
        TXS_updvtx2(&mt->v[v_cur], &mt->m.nf, 896 - back_cx, 24 - back_cy, 2400, 144);
    }

    {
        UINT32 rgba;
        UINT32 rgbat;

        rgba = FLD_RGBA(mt->m.nf);
        rgbat = 0x00FFFFFF;
        rgbat |= (((mt->fct & 0x10) ? 16 - (mt->fct & 0xF) : (mt->fct & 0xF)) * 4 + 40) << 24;

        GRBAT_reset();
        GRBAT_set_bgn();
        if (equ >= 0 && GCNF_FLAG(cnf, equ + 170)) {
            UINT32 bcol = (rand() & 0x7F) * 0x010101 | 0x33000000;

            GRBAT_set_fa(&mt->v[v_back], GRB_RECT, bcol, alp);
        } else if (equ >= 0 && GCNF_FLAG(cnf, equ + 870)) {
            UINT32 bcol = (rgbat >> 24) * 0x0102 | 0x33000000;

            GRBAT_set_fa(&mt->v[v_back], GRB_RECT, bcol, alp);
        } else {
            GRBAT_set_fa(&mt->v[v_back], GRB_RECT, 0x33000000, alp);
        }
        GRBAT_set_txs(&mt->v[v_moj], MENU_TEXTURE(root, txs_moj + 1), rgba);
        if (iscur) {
            GRBAT_set_fa(&mt->v[v_cur], GRB_RECT, rgbat, alp);
        }
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
R12BAR_dispat_r1

Handles the command in the R1 bar's menu entry, updating its fairy text when shown again
================
*/
void R12BAR_dispat_r1(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    R12BAR *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml, 0);
        } else {
            ml->ut = R12BAR_create(root, 0);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            R12BAR_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            R12BAR_kill(mt);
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
            R12BAR_updatetext_r1(mt, ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = R12BAR_create(root, 0);
        }
        break;
    }
}

/*
================
R12BAR_dispat_r2

Handles the command in the R2 bar's menu entry, updating its fairy text when shown again
================
*/
void R12BAR_dispat_r2(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    R12BAR *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml, 1);
        } else {
            ml->ut = R12BAR_create(root, 1);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            R12BAR_close(mt);
            ml->ut = NULL;
            ml->lut = mt;
        }
        break;
    case MLC_KILL:
        if (mt) {
            R12BAR_kill(mt);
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
            R12BAR_updatetext_r2(mt, ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = R12BAR_create(root, 1);
        }
        break;
    }
}
