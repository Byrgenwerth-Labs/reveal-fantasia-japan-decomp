// evitem.c -- the menu that lists the event items the player holds

#include "common.h"

/*
================
_position

Fills in the event-item menu's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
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
EVIT_create

Replaces any open event-item menu with a new one under elte, builds its item list and starts it faded out. Returns the new menu.
================
*/
void *EVIT_create(void *elte)
{
    EVIT *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_EVITEM];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        EVIT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(EVIT));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[4]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 279, 302, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 208;
    mt->wv.y1 = 2176;
    mt->fct = 0;

    mt->m.ctrl = EVIT_ctrl;
    mt->m.draw = EVIT_draw;

    EVIT_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
EVIT_close

Starts shrinking and fading the event-item menu out so it closes once invisible
================
*/
void EVIT_close(void *menu)
{
    ((MENU *) menu)->ctrl = EVIT_ctrl_close;
}

/*
================
EVIT_kill

Closes the event-item menu immediately and frees its text cells
================
*/
void EVIT_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_EVITEM];

    FNT_relcell(&((EVIT *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
EVIT_updatetext

Collects the event items whose flags are set in gcnf and writes their names into the menu's text window
================
*/
void EVIT_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    EVIT *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    int i;
    int j;

    for (i = j = 0; i < 36; i++) {
        if (GCNF_FLAG(cnf, i + 300)) {
            mt->w2d[j] = i;
            j++;
        }
        mt->maxw = j;
    }

    FNT_relcell(wv);
    ap->y = 208;
    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 256;
    mt->at.h = 256;

    for (i = 0; i < j; i++) {
        ap->x = 608;
        FNT_str(fp, ap, 1, evitem[mt->w2d[i]]);
        FNT_cr(fp, ap);
    }

    mt->wv.f |= 4;
    FNT_updatewin(fp, wv, ap, 0);
}

/*
================
_ctrl_comm

Handles up and down scrolling through the event-item list and closes the menu back to the top menu when Cross is pressed
================
*/
static void _ctrl_comm(EVIT *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_EVITEM];
    int n;

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;
            if (STICK_STEPS(mt->stick[0])) {
                pd |= SCE_PADLup;
                STICK_STEPS(mt->stick[0]) = 0;
            }
            if (STICK_STEPS(mt->stick[2])) {
                pd |= SCE_PADLdown;
                STICK_STEPS(mt->stick[2]) = 0;
            }
        } else {
            pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLdown);
        }
        Pad0->trigger &= 0x0600;

        if (mt->maxw) {
            if (pd & SCE_PADLdown) {
                ml->pos[0] = (ml->pos[0] + 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }

            if (mt->maxw <= 9) {
                mt->homew = 0;
            } else {
                n = mt->homew;
                n = MIN(MAX(n, ml->pos[0] - 6), ml->pos[0] - 2);
                n = MIN(MAX(n, 0), mt->maxw - 9);
                mt->homew = n;
            }
        } else {
            mt->homew = 0;
        }
        mt->wv.sy = mt->homew * 224;

        if (pd & SCE_PADRdown) {
            ml0[ML_EVITEM].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;
            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_EVITEM].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        }
    }
}

/*
================
EVIT_ctrl

Animates the menu towards its entry, advances its highlight phase and handles player input. Always returns 0.
================
*/
int EVIT_ctrl(void *menu, void *mlist, int tick)
{
    EVIT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_EVITEM];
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
EVIT_ctrl_close

Shrinks and fades the event-item menu out while still updating its position and colour. Returns 1 once it has closed, or 0 while it is still visible.
================
*/
int EVIT_ctrl_close(void *menu, void *mlist, int tick)
{
    EVIT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_EVITEM];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 2);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        EVIT_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
EVIT_draw

Draws the event-item window, its pulsing selection bar, scroll arrows when more items lie off screen, and the item list. Always returns 0.
================
*/
int EVIT_draw(void *menu, void *mlist, int tick)
{
    EVIT *mt = menu;
    MENUROOT *root;
    FontContainer *fp;
    int cury = (((MENULIST *) mlist)[ML_EVITEM].pos[0] - mt->homew) * 224 + 192;
    int alp;
    int udf;
    UINT32 rgba;
    UINT32 rgbat;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    fp = pWorld->font;

    if (mt->maxw) {
        udf = (mt->homew > 0 ? 1 : 0) | (mt->homew < mt->maxw - 9 ? 2 : 0);
    } else {
        udf = 0;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -2232, -1208);
    }
    if (mt->maxw) {
        TXS_updvtx2(&mt->v[290], &mt->m.nf, -1688, cury - 1208, 3328, 224);
    }
    if (udf & 1) {
        TXS_updvtx(&mt->v[292], &mt->m.nf, MENU_TEXTURE(root, 15), 1656, -1272);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[294], &mt->m.nf, MENU_TEXTURE(root, 16), 1656, 1128);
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
    if (mt->maxw) {
        GRBAT_set_fa(&mt->v[290], GRB_RECT, rgbat, alp);
    }
    if (udf & 1) {
        GRBAT_set_txs(&mt->v[292], MENU_TEXTURE(root, 15), rgba);
    }
    if (udf & 2) {
        GRBAT_set_txs(&mt->v[294], MENU_TEXTURE(root, 16), rgba);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
EVIT_dispat

Handles commands in the event-item menu's entry, refreshing the item list when creating or showing an already open menu
================
*/
void EVIT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    EVIT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            EVIT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = EVIT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            EVIT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            EVIT_kill(mt);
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
            EVIT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = EVIT_create(root);
        }
        break;
    }
}
