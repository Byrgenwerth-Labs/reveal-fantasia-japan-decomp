// matwin1.c -- the menu that lists the player's materials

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
        ml->x = 0x76B0;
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
MATW1_create

Opens the material list window below elte, replacing any previous one.
Builds the list of owned materials and selects the previously highlighted material
if it is still owned. Returns the new menu.
================
*/
void *MATW1_create(void *elte)
{
    MATW1 *mt;
    MENULIST *ml;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int j;
    int k;
    int l;

    ml = &ml0[ML_MATWIN1];
    if (ml->lut) {
        MATW1_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MATW1));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[3]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x6350;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 279, 302, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 208;
    mt->wv.y1 = 2176;
    mt->fct = 0;

    mt->m.ctrl = MATW1_ctrl;
    mt->m.draw = MATW1_draw;

    MATW1_updatetext(mt, ml0, pWorld->font, cnf);

    j = mt->maxw;
    k = 0;
    l = ml->pos[1];
    for (i = 0; i < j; i++) {
        if (mt->w2d[i] == l) {
            k = i;
        }
    }
    ml->pos[0] = k;
    ml->pos[1] = mt->w2d[k];
    mt->homew = MAX(i - 3, 0);    // BUG: i is the number of materials here, not the place of the chosen one (k)
    return mt;
}

/*
================
MATW1_close

Starts sliding and fading the material list window out so it closes when it leaves the screen
================
*/
void MATW1_close(void *menu)
{
    ((MENU *) menu)->ctrl = MATW1_ctrl_close;
}

/*
================
MATW1_kill

Removes the material list window immediately and frees its text cells
================
*/
void MATW1_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MATWIN1];

    FNT_relcell(&((MATW1 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MATW1_updatetext

Rebuilds the list of owned materials and writes each material's name and count into the window
================
*/
void MATW1_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MATW1 *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int i;
    int j;

    for (i = 1, j = 0; i < 59; i++) {
        if (cnf->mater[i]) {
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
        ap->x = 256;
        FNT_str(fp, ap, 1, mater[mt->w2d[i]].name);
        ap->x = 3696;
        mt->at.w = 192;
        FNT_str(fp, ap, 1, STR_dec2str(buf, cnf->mater[mt->w2d[i]], 2, 0));
        mt->at.w = 256;
        FNT_cr(fp, ap);
    }

    mt->wv.f |= 4;
    FNT_updatewin(fp, wv, ap, 0);
}

/*
================
_ctrl_comm

Handles cursor movement, scrolling and cancelling out of the material list window.
Moving the cursor refreshes the companion detail window; pressing cross closes both
windows and returns control to the top menu.
================
*/
static void _ctrl_comm(MATW1 *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_MATWIN1];
    int n = mt->fct + tick;

    mt->fct = n;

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
                ml->pos[1] = mt->w2d[ml->pos[0]];
                if (ml0[ML_MATWIN2].ut) {
                    MATW2_updatetext(ml0[ML_MATWIN2].ut, ml0, pWorld->font, cnf);
                }
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                ml->pos[1] = mt->w2d[ml->pos[0]];
                if (ml0[ML_MATWIN2].ut) {
                    MATW2_updatetext(ml0[ML_MATWIN2].ut, ml0, pWorld->font, cnf);
                }
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }
        }

        if (mt->maxw <= 9) {
            mt->homew = 0;
        } else {
            n = mt->homew;
            n = MIN(MAX(n, ml->pos[0] - 6), ml->pos[0] - 2);
            n = MIN(MAX(n, 0), mt->maxw - 9);
            mt->homew = n;
        }
        mt->wv.sy = mt->homew * 224;

        if (pd & SCE_PADRdown) {
            ml0[ML_MATWIN1].cmd = MLC_CLOSE;
            ml0[ML_MATWIN2].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;
            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_MATWIN1].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        }
    }
}

/*
================
MATW1_ctrl

Moves the window towards the position, size and colour in its entry and processes player input. Returns 0.
================
*/
int MATW1_ctrl(void *menu, void *mlist, int tick)
{
    MATW1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATWIN1];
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
MATW1_ctrl_close

Slides and fades the material list window out. Returns 0 while it is still closing and 1 once the menu has ended.
================
*/
int MATW1_ctrl_close(void *menu, void *mlist, int tick)
{
    MATW1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATWIN1];
    int tx = 0x6350;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.x <= tx) {
        MATW1_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MATW1_draw

Draws the material list window, its pulsing selection bar, scroll arrows when
more materials lie off screen, and the list text. Returns 0.
================
*/
int MATW1_draw(void *menu, void *mlist, int tick)
{
    MATW1 *mt = menu;
    FontContainer *fp;
    int cury = (((MENULIST *) mlist)[ML_MATWIN1].pos[0] - mt->homew) * 224 + 192;
    MENUROOT *root;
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

    udf = (mt->homew ? 1 : 0) | (mt->homew < mt->maxw - 9 ? 2 : 0);
    root = mt->m.root;
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -2232, -1208);
    }
    if (mt->maxw) {
        TXS_updvtx2(&mt->v[290], &mt->m.nf, -2040, cury - 1208, 4064, 224);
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
MATW1_dispat

Handles the command in the material list window's menu entry, creating,
closing, killing, hiding or showing the window
================
*/
void MATW1_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MATW1 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MATW1_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MATW1_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MATW1_kill(mt);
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
            ml->ut = MATW1_create(root);
        }
        break;
    }
}
