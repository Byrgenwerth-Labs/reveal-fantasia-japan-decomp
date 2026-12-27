// repay.c -- the menu for choosing a repayment amount

#include "common.h"

/*
================
_position

Fills in the default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8020;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7F90;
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
RPY_create

Opens the repayment menu under elte, replacing any earlier one and clamping
the starting amount in post[0] to the player's credits and remaining debt.
Returns the new menu.
================
*/
void *RPY_create(void *elte)
{
    RPY *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_REPAY];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        RPY_kill(ml->lut);
    }
    mt = MENU_const(sizeof(RPY));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[5]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = 0x66A0;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w << 2;
    mt->m.nf.h = ml->h << 2;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 224, 176, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->wv.lwait = 0;
    mt->fct = 0;

    mt->m.ctrl = RPY_ctrl;
    mt->m.draw = RPY_draw;

    ml->post[0] = MIN(MAX(ml->post[0], 0), (int) cnf->g[81]);
    ml->post[0] = MIN(ml->post[0], cnf->credit);
    RPY_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
RPY_close

Starts fading the repayment menu out so it ends itself once hidden
================
*/
void RPY_close(void *menu)
{
    ((MENU *) menu)->ctrl = RPY_ctrl_close;
}

/*
================
RPY_kill

Closes the repayment menu at once and frees its text cells
================
*/
void RPY_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_REPAY];

    FNT_relcell(&((RPY *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
RPY_updatetext

Rebuilds the menu's text with the remaining debt and the chosen repayment amount
================
*/
void RPY_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MENULIST *ml = &((MENULIST *) mlist)[ML_REPAY];
    FontContainer *fp = fonc;
    FONTATTR *ap = &((RPY *) menu)->at;
    FONTWV *wv = &((RPY *) menu)->wv;
    UINT8 buf[64];

    FNT_relcell(wv);

    ((RPY *) menu)->at.r0 = 32;
    ((RPY *) menu)->at.r1 = 106;
    ((RPY *) menu)->at.g0 = 19;
    ((RPY *) menu)->at.g1 = 63;
    ((RPY *) menu)->at.b0 = 10;
    ((RPY *) menu)->at.b1 = 32;
    ((RPY *) menu)->at.w = 256;
    ((RPY *) menu)->at.h = 256;

    ap->x = 1840;
    ap->y = 624;
    FNT_str(fp, ap, 1, STR_dec2str(buf, ((GAMECNF *) gcnf)->g[81], 3, 0));
    ap->x = 1840;
    ap->y = 976;
    FNT_str(fp, ap, 1, STR_dec2str(buf, ml->post[0], 3, 0));

    while (1) {
        FNT_updatewin(fp, wv, ap, 1);
        if (wv->f & 1) {
            break;
        }
    }
}

/*
================
_ctrl_comm

Handles controller input for choosing the repayment amount digit by digit.
Stores 1 in post[1] when a non-zero amount is confirmed, or 0 when cancelled, and clears ctrl.
================
*/
static void _ctrl_comm(RPY *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_REPAY];

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;
            if (STICK_STEPS(mt->stick[0])) {
                pd |= SCE_PADLup;
                STICK_STEPS(mt->stick[0]) = 0;
            }
            if (STICK_STEPS(mt->stick[1])) {
                pd |= SCE_PADLright;
                STICK_STEPS(mt->stick[1]) = 0;
            }
            if (STICK_STEPS(mt->stick[2])) {
                pd |= SCE_PADLdown;
                STICK_STEPS(mt->stick[2]) = 0;
            }
            if (STICK_STEPS(mt->stick[3])) {
                pd |= SCE_PADLleft;
                STICK_STEPS(mt->stick[3]) = 0;
            }
        } else {
            pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);
        }
        Pad0->trigger &= 0x0600;

        if (pd & SCE_PADLleft) {
            ml->pos[0] = (ml->pos[0] + 1) % 3;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if (pd & SCE_PADLright) {
            ml->pos[0] = (ml->pos[0] + 2) % 3;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if (pd & SCE_PADLdown) {
            switch (ml->pos[0]) {
            case 0:
                ml->post[0] -= 1;
                break;
            case 1:
                ml->post[0] -= 10;
                break;
            case 2:
                ml->post[0] -= 100;
                break;
            }
            ml->post[0] = MAX(ml->post[0], 0);
            RPY_updatetext(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x106, 0, 220, (ml->post[0] >> 3) + 1800);
        } else if (pd & SCE_PADLup) {
            switch (ml->pos[0]) {
            case 0:
                ml->post[0] += 1;
                break;
            case 1:
                ml->post[0] += 10;
                break;
            case 2:
                ml->post[0] += 100;
                break;
            }
            ml->post[0] = MIN(ml->post[0], cnf->credit);
            ml->post[0] = MIN(ml->post[0], (int) cnf->g[81]);
            RPY_updatetext(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x106, 0, 220, (ml->post[0] >> 3) + 1800);
        }

        if (pd & SCE_PADRdown) {
            ml->post[1] = 0;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            if (ml->post[0]) {
                ml->post[1] = 1;
                ml->ctrl = 0;
                SND_sfxplay2d_inst(0x101, 0, 256, 0);
            } else {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            }
        }
    }
}

/*
================
RPY_ctrl

Moves the menu towards the position, size and colour in its entry, advances its blink counter, and processes input.
Always returns 0.
================
*/
int RPY_ctrl(void *menu, void *mlist, int tick)
{
    RPY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_REPAY];
    int i;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
RPY_ctrl_close

Slides, shrinks and fades the repayment menu out.
Returns 1 once it has closed, or 0 while it is still visible.
================
*/
int RPY_ctrl_close(void *menu, void *mlist, int tick)
{
    RPY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_REPAY];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_Y | MLF_W | MLF_H | MLF_A));
        MENU_updfld_y(mt, 0x89D0, 3);
        MENU_updfld_w(mt, ml->w >> 1, 5);
        MENU_updfld_h(mt, ml->h >> 1, 5);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        RPY_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
RPY_draw

Draws the repayment menu, its blinking digit cursor while input is active, and its text unless it is fully transparent.
Always returns 0.
================
*/
int RPY_draw(void *menu, void *mlist, int tick)
{
    RPY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_REPAY];
    FontContainer *fp;
    int alp;
    UINT32 rgba;
    UINT32 rgbat;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -112 * 16, -88 * 8);
    }
    if (ml->ctrl) {
        TXS_updvtx2(&mt->v[200], &mt->m.nf, (155 - ml->pos[0] * 20) * 16 - 112 * 16, 240, 320, 256);
    }

    rgba = FLD_RGBA(mt->m.nf);
    rgbat = 0xFFFFFF;
    if (mt->fct & 0x10) {
        rgbat |= ((16 - (mt->fct & 0xF)) * 4 + 40) << 24;
    } else {
        rgbat |= ((mt->fct & 0xF) * 4 + 40) << 24;
    }
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    if (ml->ctrl) {
        GRBAT_set_fa(&mt->v[200], GRB_RECT, rgbat, alp);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
RPY_dispat

Handles commands in the repayment menu's entry.
Creating or showing an open menu refreshes its displayed text.
================
*/
void RPY_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    RPY *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            RPY_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RPY_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            RPY_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            RPY_kill(mt);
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
            RPY_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RPY_create(root);
        }
        break;
    }
}
