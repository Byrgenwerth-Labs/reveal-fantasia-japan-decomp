// sell2.c -- the menu that lets the player choose how many of a material to sell

#include "common.h"

/*
================
_position

Fills in the default position, size and colour of the sell-quantity menu where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8A40;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7F68;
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
SELL2_create

Replaces any previous sell-quantity menu with a new one below elte and draws the current quantity. Returns the new menu.
================
*/
void *SELL2_create(void *elte)
{
    SELL2 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_SELL2];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        SELL2_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SELL2));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0xA520;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 128, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 192;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.gy = 0;
    mt->wv.lwait = 0;
    mt->fct = 0;

    mt->m.ctrl = SELL2_ctrl;
    mt->m.draw = SELL2_draw;

    SELL2_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
SELL2_close

Starts sliding and fading the sell-quantity menu out so it ends itself when it disappears
================
*/
void SELL2_close(void *menu)
{
    ((MENU *) menu)->ctrl = SELL2_ctrl_close;
}

/*
================
SELL2_kill

Frees the menu's text cells and closes the sell-quantity menu immediately
================
*/
void SELL2_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SELL2];

    FNT_relcell(&((SELL2 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
SELL2_updatetext

Redraws the sell-quantity text from the count in post[0] of the menu's entry
================
*/
void SELL2_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL2];
    FontContainer *fp = fonc;
    FONTATTR *ap = &((SELL2 *) menu)->at;
    FONTWV *wv = &((SELL2 *) menu)->wv;
    UINT8 buf[64];

    FNT_relcell(wv);
    ap->x = 1088;
    ap->y = 96;
    FNT_str(fp, ap, 1, STR_dec2str(buf, ml->post[0], 2, 0));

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

Handles controller input while the sell-quantity menu is active. Up and down adjust the count between 1 and
the player's stock of the selected material, updating the total-price menu; circle confirms and cross cancels,
storing 1 or 0 in post[1].
================
*/
static void _ctrl_comm(SELL2 *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_SELL2];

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

        if (pd & SCE_PADLdown) {
            ml->post[0] = MAX(1, ml->post[0] - 1);
            SELL2_updatetext(mt, ml0, pWorld->font, cnf);
            if (ml0[ML_SELL3].ut) {
                ml0[ML_SELL3].cmd = MLC_SHOW;
            }
            SND_sfxplay2d_inst(0x106, 0, 220, ml->post[0] + 1600);
        } else if (pd & SCE_PADLup) {
            ml->post[0] = MIN(cnf->mater[ml0[ML_SELL0].pos[1]], ml->post[0] + 1);
            SELL2_updatetext(mt, ml0, pWorld->font, cnf);
            if (ml0[ML_SELL3].ut) {
                ml0[ML_SELL3].cmd = MLC_SHOW;
            }
            SND_sfxplay2d_inst(0x106, 0, 220, ml->post[0] + 1600);
        }

        if (pd & SCE_PADRdown) {
            ml->post[1] = 0;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            ml->post[1] = 1;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x100, 0, 256, 0);
        }
    }
}

/*
================
SELL2_ctrl

Moves the sell-quantity menu towards its target entry, advances its highlight counter and processes controller input. Returns 0.
================
*/
int SELL2_ctrl(void *menu, void *mlist, int tick)
{
    SELL2 *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_SELL2];
    int i;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

    _ctrl_comm(mt, ml0, tick);
    return 0;
}

/*
================
SELL2_ctrl_close

Slides, shrinks and fades the sell-quantity menu out. Returns 0 while it is visible and 1 once it has closed.
================
*/
int SELL2_ctrl_close(void *menu, void *mlist, int tick)
{
    SELL2 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SELL2];
    int tx = 0xA520;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 2);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        SELL2_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
SELL2_draw

Draws the sell-quantity menu, its pulsing highlight while it has input focus, and the quantity text,
using textures shared from the companion menu. Returns 0.
================
*/
int SELL2_draw(void *menu, void *mlist, int tick)
{
    SELL2 *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_SELL2];
    MENU *node;
    FontContainer *fp;
    int alp;
    UINT32 rgba;
    UINT32 rgbat;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    node = ml0[ML_SELL1].ut;
    if (!node) {
        node = ml0[ML_MATWIN1].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }
    fp = pWorld->font;

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 2), -1024, -168);
        if (ml->ctrl) {
            TXS_updvtx(&mt->v[90], &mt->m.nf, MENU_TEXTURE(node, 4), -1024, -168);
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    rgbat = 0x00FFFFFF;
    if (mt->fct & 0x10) {
        rgbat |= ((16 - (mt->fct & 0xF)) * 4 + 40) << 24;
    } else {
        rgbat |= ((mt->fct & 0xF) * 4 + 40) << 24;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 2), rgba);
    if (ml->ctrl) {
        GRBAT_set_txsa(&mt->v[90], MENU_TEXTURE(node, 4), rgbat, alp);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
SELL2_dispat

Handles commands in the sell-quantity menu's entry. Creating or showing an already open menu refreshes its quantity text.
================
*/
void SELL2_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SELL2 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            SELL2_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL2_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SELL2_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SELL2_kill(mt);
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
            SELL2_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = SELL2_create(root);
        }
        break;
    }
}
