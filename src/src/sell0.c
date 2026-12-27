// sell0.c -- the material list menu for selling items

#include "common.h"

/*
================
_position

Fills in the sell list's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x7AC0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7E48;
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
SELL0_create

Opens the sell list menu below elte, replacing any existing one, and loads the list of sellable materials.
Returns the new menu.
================
*/
void *SELL0_create(void *elte)
{
    SELL0 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_SELL0];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        SELL0_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SELL0));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[12]);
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 284, 258, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 0;
    mt->wv.lwait = 0;
    mt->wv.y0 = 64;
    mt->wv.y1 = 1984;
    mt->fct = 0;

    mt->m.ctrl = SELL0_ctrl;
    mt->m.draw = SELL0_draw;

    SELL0_updatetext(mt, ml0, pWorld->font, cnf);
    ml->pos[0] = 0;
    ml->pos[1] = mt->w2d[0];
    ml0[ML_SELL2].post[0] = 1;
    return mt;
}

/*
================
SELL0_close

Starts shrinking and fading the sell list out so it closes once invisible
================
*/
void SELL0_close(void *menu)
{
    ((MENU *) menu)->ctrl = SELL0_ctrl_close;
}

/*
================
SELL0_kill

Releases the sell list's text and closes the menu at once
================
*/
void SELL0_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_SELL0];

    FNT_relcell(&((SELL0 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
SELL0_updatetext

Copies the sellable material list and rebuilds the window text with each material's name and current stock.
Materials the player has none of are drawn in muted colours.
================
*/
void SELL0_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    SELL0 *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int i;
    int j;

    for (i = j = 0; i < selllistmax; i++) {
        mt->w2d[j] = selllist[i];
        j++;
    }
    mt->maxw = j;

    FNT_relcell(wv);
    ap->y = 64;
    mt->at.h = 256;
    for (i = 0; i < j; i++) {
        if (cnf->mater[mt->w2d[i]]) {
            mt->at.r0 = 32;
            mt->at.r1 = 106;
            mt->at.g0 = 19;
            mt->at.g1 = 63;
            mt->at.b0 = 10;
            mt->at.b1 = 32;
        } else {
            mt->at.r0 = 136;
            mt->at.r1 = 173;
            mt->at.g0 = 119;
            mt->at.g1 = 141;
            mt->at.b0 = 90;
            mt->at.b1 = 101;
        }

        mt->at.w = 256;
        ap->x = 256;
        FNT_str(fp, ap, 1, mater[mt->w2d[i]].name);
        mt->at.w = 192;
        ap->x = 3776;
        FNT_str(fp, ap, 1, STR_dec2str(buf, cnf->mater[mt->w2d[i]], 2, 0));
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
_ctrl_comm

Handles cursor movement, scrolling and confirm or cancel input while the sell list has control.
Moving the cursor refreshes the price windows, confirming writes the chosen material to post[0] and 1 to post[1],
and cancelling writes 0 to post[1].
================
*/
static void _ctrl_comm(SELL0 *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_SELL0];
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
                ml->pos[1] = mt->w2d[ml->pos[0]];
                if (ml0[ML_SELL1].ut) {
                    ml0[ML_SELL1].cmd = MLC_SHOW;
                }
                if (ml0[ML_SELL3].ut) {
                    ml0[ML_SELL3].cmd = MLC_SHOW;
                }
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                ml->pos[1] = mt->w2d[ml->pos[0]];
                if (ml0[ML_SELL1].ut) {
                    ml0[ML_SELL1].cmd = MLC_SHOW;
                }
                if (ml0[ML_SELL3].ut) {
                    ml0[ML_SELL3].cmd = MLC_SHOW;
                }
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }
        }

        if (mt->maxw <= 10) {
            mt->homew = 0;
        } else {
            n = mt->homew;
            n = MIN(MAX(n, ml->pos[0] - 7), ml->pos[0] - 2);
            n = MIN(MAX(n, 0), mt->maxw - 10);
            mt->homew = n;
        }
        mt->wv.sy = mt->homew * 192;

        if (pd & SCE_PADRdown) {
            ml->post[1] = 0;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            n = mt->w2d[ml->pos[0]];
            if (cnf->mater[n]) {
                ml->post[0] = n;
                ml->post[1] = 1;
                SND_sfxplay2d_inst(0x100, 0, 256, 0);
                ml->ctrl = 0;
            } else {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            }
        }
    }
}

/*
================
SELL0_ctrl

Moves the sell list towards its target layout, advances its cursor pulse and processes player input.
Always returns 0.
================
*/
int SELL0_ctrl(void *menu, void *mlist, int tick)
{
    SELL0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL0];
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
SELL0_ctrl_close

Shrinks and fades the sell list out. Returns 1 once it has closed and 0 while it is still visible.
================
*/
int SELL0_ctrl_close(void *menu, void *mlist, int tick)
{
    SELL0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL0];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        SELL0_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SELL0_draw

Draws the sell list window, its highlighted selection bar, scroll arrows when more items lie above or below, and the material text.
Skips drawing when the window is transparent and always returns 0.
================
*/
int SELL0_draw(void *menu, void *mlist, int tick)
{
    SELL0 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL0];
    MENUROOT *root;
    FontContainer *fp;
    int cury = (ml->pos[0] - mt->homew) * 192 + 64;
    int alp;
    int udf;
    UINT32 rgba;
    UINT32 rgbat;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    udf = mt->homew ? 1 : 0;
    if (mt->homew < mt->maxw - 10) {
        udf |= 2;
    }

    root = mt->m.root;
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -2272, -1032);
    }

    if ((ml->ctrl && mt->maxw) || ml->post[1]) {
        TXS_updvtx2(&mt->v[366], &mt->m.nf, -2080, cury - 1032, 4128, 192);
    }
    if (udf & 1) {
        TXS_updvtx(&mt->v[368], &mt->m.nf, MENU_TEXTURE(root, 15), 1696, -1096);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[370], &mt->m.nf, MENU_TEXTURE(root, 16), 1696, 952);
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
        GRBAT_set_fa(&mt->v[366], GRB_RECT, rgbat, alp);
    } else if (ml->post[1]) {
        GRBAT_set_fa(&mt->v[366], GRB_RECT, 0x70C07070, alp);
    }
    if (udf & 1) {
        GRBAT_set_txs(&mt->v[368], MENU_TEXTURE(root, 15), rgba);
    }
    if (udf & 2) {
        GRBAT_set_txs(&mt->v[370], MENU_TEXTURE(root, 16), rgba);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
SELL0_dispat

Handles create, close, kill, hide and show commands in the sell list's menu entry.
Re-creating or showing an open list refreshes its text and resets the cursor to the first material.
================
*/
void SELL0_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SELL0 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            SELL0_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
            ml->pos[0] = 0;
            ml->pos[1] = mt->w2d[0];
        } else {
            ml->ut = SELL0_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SELL0_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SELL0_kill(mt);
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
            SELL0_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
            ml->pos[0] = 0;
            ml->pos[1] = mt->w2d[0];
        } else {
            ml->ut = SELL0_create(root);
        }
        break;
    }
}
