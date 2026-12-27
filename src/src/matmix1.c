// matmix1.c -- the menu that shows the ingredients needed for the selected material recipe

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
        ml->x = 0x8750;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7D18;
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
MMIX1_create

Opens the recipe ingredients window below elte, replacing any previous copy, and fills it with the selected recipe.
Returns the new menu.
================
*/
void *MMIX1_create(void *elte)
{
    MMIX1 *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MATMIX1];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        MMIX1_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MMIX1));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 346, 158, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->fct = 0;

    mt->m.ctrl = MMIX1_ctrl;
    mt->m.draw = MMIX1_draw;

    ml->post[1] = 0;
    MMIX1_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
MMIX1_close

Starts shrinking and fading the window out so it closes once it disappears
================
*/
void MMIX1_close(void *menu)
{
    ((MENU *) menu)->ctrl = MMIX1_ctrl_close;
}

/*
================
MMIX1_kill

Frees the window's text cells and ends the menu at once
================
*/
void MMIX1_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MATMIX1];

    FNT_relcell(&((MMIX1 *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MMIX1_updatetext

Rebuilds the ingredient list for the material currently selected in the mixing list menu.
Each row shows the ingredient name, required count, owned count and remaining count, dims missing ingredients and marks them in post[0].
================
*/
void MMIX1_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MMIX1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX1];
    MENULIST *mln = &((MENULIST *) mlist)[ML_MATMIX0];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int m;
    int n;
    int i;
    int j0;
    int j1;

    FNT_relcell(wv);
    m = mln->pos[1];
    ap->y = 320;
    mt->at.h = 256;
    ml->post[0] = 0;

    for (i = 0; i < 4 && (n = mater[m].rcp[i][0]) != 0; i++) {
        j0 = mater[m].rcp[i][1];
        j1 = cnf->mater[n];
        if (j1 < j0) {
            mt->at.r0 = 136;
            mt->at.r1 = 173;
            mt->at.g0 = 109;
            mt->at.g1 = 131;
            mt->at.b0 = 65;
            mt->at.b1 = 76;
            ml->post[0] |= 1 << i;
        } else {
            mt->at.r0 = 32;
            mt->at.r1 = 106;
            mt->at.g0 = 19;
            mt->at.g1 = 63;
            mt->at.b0 = 10;
            mt->at.b1 = 32;
        }

        mt->at.w = 256;
        ap->x = 192;
        FNT_str(fp, ap, 1, mater[n].name);

        mt->at.w = 192;
        ap->x = 3552;
        FNT_str(fp, ap, 1, STR_dec2str(buf, j0, 2, 0));
        ap->x = 4192;
        FNT_str(fp, ap, 1, STR_dec2str(buf, j1, 2, 0));
        ap->x = 4832;
        FNT_str(fp, ap, 1, STR_dec2str(buf, MAX(j1 - j0, 0), 2, 0));

        FNT_cr(fp, ap);
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
MMIX1_ctrl

Moves the window towards its target position, size and colour and advances the highlight blink timer.
Always returns 0.
================
*/
int MMIX1_ctrl(void *menu, void *mlist, int tick)
{
    MMIX1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX1];
    int i;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;
    return 0;
}

/*
================
MMIX1_ctrl_close

Shrinks and fades the window out.
Returns 1 once it has closed, 0 while it is still visible.
================
*/
int MMIX1_ctrl_close(void *menu, void *mlist, int tick)
{
    MMIX1 *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MATMIX1];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        MMIX1_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MMIX1_draw

Draws the window frame using the mixing list menu's texture, flashes any missing ingredient rows when post[1] is set and renders the text.
Always returns 0.
================
*/
int MMIX1_draw(void *menu, void *mlist, int tick)
{
    MMIX1 *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml;
    MENU *node;
    FontContainer *fp;
    int alp;
    UINT32 rgba;
    UINT32 rgbat;
    int i;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    ml = &ml0[ML_MATMIX1];
    fp = pWorld->font;
    node = ml0[ML_MATMIX0].ut;
    if (!node) {
        node = ml0[ML_MATMIX0].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 2), -173 * 16, -79 * 8);
        for (i = 0; i < 4; i++) {
            TXS_updvtx2(&mt->v[280 + (i << 1)], &mt->m.nf, -165 * 16, ((i * 28) << 3) - 41 * 8, 328 * 16, 28 * 8);
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    rgbat = 0x0000FF;
    if (mt->fct & 0x10) {
        rgbat |= ((16 - (mt->fct & 0xF)) * 4 + 40) << 24;
    } else {
        rgbat |= ((mt->fct & 0xF) * 4 + 40) << 24;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 2), rgba);
    if (ml->post[1]) {
        for (i = 0; i < 4; i++) {
            if ((ml->post[0] >> i) & 1) {
                GRBAT_set_fa(&mt->v[280 + (i << 1)], GRB_RECT, rgbat, alp);
            }
        }
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
MMIX1_dispat

Handles commands in the recipe ingredients window's menu entry.
Creating or showing an already open window refreshes its ingredient list.
================
*/
void MMIX1_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MMIX1 *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            MMIX1_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MMIX1_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MMIX1_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MMIX1_kill(mt);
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
            MMIX1_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = MMIX1_create(root);
        }
        break;
    }
}

