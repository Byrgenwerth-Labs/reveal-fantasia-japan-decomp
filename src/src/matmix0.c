// matmix0.c -- the material mixing menu, where the player picks a recipe to mix

#include "common.h"

/*
================
_position

Fills in the default position, size and colour of the material mixing menu where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x7510;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7E38;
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
MMIX0_create

Opens the material mixing recipe list below elte, replacing any previous copy.
Populates the list of unlocked recipes, updates the ingredient cards for the first recipe and returns the new menu.
================
*/
void *MMIX0_create(void *elte)
{
    MMIX0 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MATMIX0];
    GAMECNF *cnf = pWorld->cnf;
    int n;

    if (ml->lut) {
        MMIX0_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MMIX0));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[6]);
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 226, 270, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 320;
    mt->wv.y1 = 2112;
    mt->fct = 0;

    mt->m.ctrl = MMIX0_ctrl;
    mt->m.draw = MMIX0_draw;

    MMIX0_updatetext(mt, ml0, pWorld->font, cnf);
    ml->pos[0] = 0;
    ml->pos[1] = mt->w2d[0];

    n = mt->w2d[0];
    ml0[ML_MIXCARD].post[0] = mater[n].rcp[0][0];
    ml0[ML_MIXCARD].post[1] = mater[n].rcp[1][0];
    ml0[ML_MIXCARD].post[2] = mater[n].rcp[2][0];
    ml0[ML_MIXCARD].post[3] = mater[n].rcp[3][0];
    if (cnf->mater[mater[n].rcp[0][0]] < mater[n].rcp[0][1]) {
        ml0[ML_MIXCARD].post[0] |= 0x100;
    }
    if (cnf->mater[mater[n].rcp[1][0]] < mater[n].rcp[1][1]) {
        ml0[ML_MIXCARD].post[1] |= 0x100;
    }
    if (cnf->mater[mater[n].rcp[2][0]] < mater[n].rcp[2][1]) {
        ml0[ML_MIXCARD].post[2] |= 0x100;
    }
    if (cnf->mater[mater[n].rcp[3][0]] < mater[n].rcp[3][1]) {
        ml0[ML_MIXCARD].post[3] |= 0x100;
    }
    ml0[ML_MIXCARD].post[4] = 1;
    return mt;
}

/*
================
MMIX0_close

Starts fading the menu out so it closes once it disappears
================
*/
void MMIX0_close(void *menu)
{
    ((MENU *) menu)->ctrl = MMIX0_ctrl_close;
}

/*
================
MMIX0_kill

Frees the menu's text cells and closes the menu at once
================
*/
void MMIX0_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MATMIX0];

    FNT_relcell(&((MMIX0 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MMIX0_updatetext

Rebuilds the list of unlocked material recipes and renders their names into the menu's text window
================
*/
void MMIX0_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MMIX0 *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    int i;
    int j;

    for (i = 1, j = 0; i < 59; i++) {
        if (mater[i].rcp[0][0] && GCNF_FLAG(cnf, i + 200)) {
            mt->w2d[j] = i;
            j++;
        }
    }
    mt->maxw = j;

    FNT_relcell(wv);
    ap->y = 320;
    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 256;
    mt->at.h = 256;

    for (i = 0; i < j; i++) {
        ap->x = 192;
        FNT_str(fp, ap, 1, mater[mt->w2d[i]].name);
        FNT_cr(fp, ap);
    }

    while (1) {
        FNT_updatewin(fp, wv, ap, 1);
        if (wv->f & 1) {
            break;
        }
    }
}

/*
================
MMIX0_enforce

Carries out the chosen material mix if the player has enough ingredients, rolling against the recipe's
success rate and storing the produced material in the result menu entry.
Returns 1 when the mix succeeds and 0 when it cannot run or fails into material 51.
================
*/
int MMIX0_enforce(void)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml0 = pWorld->menu->ml;
    MENULIST *ml = &pWorld->menu->ml[ML_MATMIX0];
    int mat1 = (UINT32) ml->post[2] >> 16;
    int mny1 = (UINT16) ml->post[2];
    int mat2 = (UINT32) ml->post[3] >> 16;
    int mny2 = (UINT16) ml->post[3];
    int mat3 = (UINT32) ml->post[4] >> 16;
    int mny3 = (UINT16) ml->post[4];
    int mat4 = (UINT32) ml->post[5] >> 16;
    int mny4 = (UINT16) ml->post[5];
    int m = (rand() & 0x7F) < ml->post[6] ? ml->post[0] : 51;

    if (ml->post[1] != 1) {
        return 0;
    }

    if (mat1 && cnf->mater[mat1] < mny1) {
        return 0;
    }
    if (mat2 && cnf->mater[mat2] < mny2) {
        return 0;
    }
    if (mat3 && cnf->mater[mat3] < mny3) {
        return 0;
    }
    if (mat4 && cnf->mater[mat4] < mny4) {
        return 0;
    }

    if (mat1) {
        cnf->mater[mat1] -= mny1;
    }
    if (mat2) {
        cnf->mater[mat2] -= mny2;
    }
    if (mat3) {
        cnf->mater[mat3] -= mny3;
    }
    if (mat4) {
        cnf->mater[mat4] -= mny4;
    }
    cnf->mater[m] = MIN(cnf->mater[m] + 1, 99);

    ml0[ML_MIXRES].post[0] = m;
    return m != 51;
}

/*
================
_ctrl_comm

Handles controller input for the recipe list, scrolling the list and updating the ingredient window
and cards as the selection moves.
Cancel leaves control with result 0; confirm stores the chosen recipe's ingredients and success rate,
setting result 1 when the player has enough ingredients or 2 when any are short.
================
*/
static void _ctrl_comm(MMIX0 *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_MATMIX0];
    int m;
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
            m = 0;
            if (pd & SCE_PADLdown) {
                ml->pos[0] = (ml->pos[0] + 1) % mt->maxw;
                m = 1;
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                m = 1;
            }

            if (m) {
                ml->pos[1] = mt->w2d[ml->pos[0]];
                if (ml0[ML_MATMIX1].ut) {
                    MMIX1_updatetext(ml0[ML_MATMIX1].ut, ml0, pWorld->font, cnf);
                }
                n = mt->w2d[ml->pos[0]];
                ml0[ML_MIXCARD].post[0] = mater[n].rcp[0][0];
                ml0[ML_MIXCARD].post[1] = mater[n].rcp[1][0];
                ml0[ML_MIXCARD].post[2] = mater[n].rcp[2][0];
                ml0[ML_MIXCARD].post[3] = mater[n].rcp[3][0];
                if (cnf->mater[mater[n].rcp[0][0]] < mater[n].rcp[0][1]) {
                    ml0[ML_MIXCARD].post[0] |= 0x100;
                }
                if (cnf->mater[mater[n].rcp[1][0]] < mater[n].rcp[1][1]) {
                    ml0[ML_MIXCARD].post[1] |= 0x100;
                }
                if (cnf->mater[mater[n].rcp[2][0]] < mater[n].rcp[2][1]) {
                    ml0[ML_MIXCARD].post[2] |= 0x100;
                }
                if (cnf->mater[mater[n].rcp[3][0]] < mater[n].rcp[3][1]) {
                    ml0[ML_MIXCARD].post[3] |= 0x100;
                }
                ml0[ML_MIXCARD].post[4] = 1;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }
        }

        if (mt->maxw <= 8) {
            mt->homew = 0;
        } else {
            n = mt->homew;
            n = MIN(MAX(n, ml->pos[0] - 5), ml->pos[0] - 2);
            n = MIN(MAX(n, 0), mt->maxw - 8);
            mt->homew = n;
        }
        mt->wv.sy = mt->homew * 224;

        if (pd & SCE_PADRdown) {
            ml->post[1] = 0;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            n = mt->w2d[ml->pos[0]];
            ml->post[0] = n;
            ml->post[2] = mater[n].rcp[0][1] | (mater[n].rcp[0][0] << 16);
            ml->post[3] = mater[n].rcp[1][1] | (mater[n].rcp[1][0] << 16);
            ml->post[4] = mater[n].rcp[2][1] | (mater[n].rcp[2][0] << 16);
            ml->post[5] = mater[n].rcp[3][1] | (mater[n].rcp[3][0] << 16);
            // BUG: with these two flags the chance should be another, but all three take the first of the material's three chances
            if (GCNF_FLAG(cnf, 1347)) {
                ml->post[6] = mater[n].rate[0];
            } else if (GCNF_FLAG(cnf, 1346)) {
                ml->post[6] = mater[n].rate[0];
            } else {
                ml->post[6] = mater[n].rate[0];
            }
            if (ml0[ML_MATMIX1].post[0]) {
                ml->post[1] = 2;
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            } else {
                ml->post[1] = 1;
                SND_sfxplay2d_inst(0x100, 0, 256, 0);
            }
            ml->ctrl = 0;
        }
    }
}

/*
================
MMIX0_ctrl

Advances the menu's position, size, colour and cursor pulse, then processes controller input.
Always returns 0 to keep the menu open.
================
*/
int MMIX0_ctrl(void *menu, void *mlist, int tick)
{
    MMIX0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX0];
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
MMIX0_ctrl_close

Shrinks and fades the recipe list out while continuing to move it towards its entry.
Closes the menu and returns 1 once it disappears, or returns 0 while it is still visible.
================
*/
int MMIX0_ctrl_close(void *menu, void *mlist, int tick)
{
    MMIX0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX0];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        MMIX0_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MMIX0_draw

Draws the recipe list background, selection highlight, scroll arrows and recipe text when visible.
Always returns 0.
================
*/
int MMIX0_draw(void *menu, void *mlist, int tick)
{
    MMIX0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX0];
    MENUROOT *root;
    FontContainer *fp;
    int cury = (ml->pos[0] - mt->homew) * 224 + 304;
    int alp;
    int udf;
    UINT32 rgba;
    UINT32 rgbat;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    udf = mt->homew != 0;
    if (mt->homew < mt->maxw - 8) {
        udf |= 2;
    }
    root = mt->m.root;
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -1808, -1080);
    }
    TXS_updvtx2(&mt->v[296], &mt->m.nf, -1680, cury - 1080, 3328, 224);
    if (udf & 1) {
        TXS_updvtx(&mt->v[298], &mt->m.nf, MENU_TEXTURE(root, 15), 1232, -888);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[300], &mt->m.nf, MENU_TEXTURE(root, 16), 1232, 1000);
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
    if (ml->ctrl && mt->maxw) {
        GRBAT_set_fa(&mt->v[296], GRB_RECT, rgbat, alp);
    } else {
        GRBAT_set_fa(&mt->v[296], GRB_RECT, 0x70C07070, alp);
    }
    if (udf & 1) {
        GRBAT_set_txs(&mt->v[298], MENU_TEXTURE(root, 15), rgba);
    }
    if (udf & 2) {
        GRBAT_set_txs(&mt->v[300], MENU_TEXTURE(root, 16), rgba);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
MMIX0_dispat

Handles commands in the menu entry, opening, refreshing, closing, hiding or showing the recipe list
================
*/
void MMIX0_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MMIX0 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            MMIX0_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MMIX0_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MMIX0_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MMIX0_kill(mt);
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
            MMIX0_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MMIX0_create(root);
        }
        break;
    }
}
