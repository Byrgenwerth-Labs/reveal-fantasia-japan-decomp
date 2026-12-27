// randmat.c -- the dungeon material popup on the world map and random material rolls

#include "common.h"

/*
================
_position

Fills in the popup's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x7FF0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8000;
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
RMAT_create

Opens the dungeon material popup below elte, replacing any previous one, and fills it with the materials discovered in the selected dungeon.
Returns the new menu.
================
*/
void *RMAT_create(void *elte)
{
    RMAT *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_RANDMAT];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        RMAT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(RMAT));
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 280, 280, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;

    mt->m.ctrl = RMAT_ctrl;
    mt->m.draw = RMAT_draw;

    RMAT_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
RMAT_close

Starts shrinking and fading the material popup out so it can close itself
================
*/
void RMAT_close(void *menu)
{
    ((MENU *) menu)->ctrl = RMAT_ctrl_close;
}

/*
================
RMAT_kill

Removes the material popup immediately and releases its text cells
================
*/
void RMAT_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_RANDMAT];

    FNT_relcell(&((RMAT *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
RMAT_updatetext

Rebuilds the list of discovered materials and their appearance rates for the dungeon stored in post[0] of the popup's menu entry
================
*/
void RMAT_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    RMAT *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    GETMATER *gmt;
    int i;
    int j;
    int m = ((MENULIST *) mlist)[ML_RANDMAT].post[0];
    int f;

    if (m < 0) {
        return;
    }
    gmt = getmater[m];

    FNT_relcell(wv);

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 256;
    mt->at.h = 256;
    ap->y = 368;

    f = ((UINT8 *) cnf->f)[45 + m];
    for (j = 0, i = 0; i < 8; i++) {
        if (gmt[i].mat == 0) {
            break;
        }
        if ((f >> i) & 1) {
            ap->x = 256;
            FNT_str(fp, ap, 1, mater[gmt[i].mat].name);
            mt->lv[j] = gmt[i].r[cnf->msync + 1];
            ap->y += 224;
            j++;
        } else {
            mt->lv[i] = 0;    // BUG: the icons go by j, so one of the list before can stay in its place
        }
    }
    for (; i < 8; i++) {
        mt->lv[i] = 0;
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
RMAT_enforce

Rolls whether material mat appears in dungeon dung under miracle fairy mrcl (or -1 for none).
Returns 1 if the roll succeeds and 0 otherwise.
================
*/
int RMAT_enforce(int dung, int mrcl, int mat)
{
    UINT16 ratio[7] = { 0, 328, 2949, 5898, 9011, 12288, 16384 };
    GETMATER *t = getmater[dung];
    int i;

    for (i = 0; i < 8; i++, t++) {
        if (t->mat == 0) {
            return 0;
        }
        if (t->mat == mat) {
            return (rand() & 0x3FFF) < ratio[t->r[mrcl + 1]];
        }
    }
    return 0;
}

/*
================
_ctrl_comm

Handles cancel and confirm input while the material popup has focus.
Cancel returns to the world map; confirm closes the map menus and warps to the chosen dungeon.
================
*/
static void _ctrl_comm(RMAT *mt, MENULIST *ml0, int tick)
{
    if (ml0[ML_RANDMAT].ctrl) {
        int pd = Pad0->trigger;

        if (pd & SCE_PADRdown) {
            ml0[ML_RANDMAT].cmd = MLC_CLOSE;
            ml0[ML_WORLDMAP].ctrl = 1;
            ml0[ML_RANDMAT].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            MOVELIST *mov = &movelist[ml0[ML_WORLDMAP].post[0]];

            ml0[ML_RANDMAT].cmd = MLC_CLOSE;
            ml0[ML_WORLDMAP].cmd = MLC_CLOSE;
            ml0[ML_WMAPMAN].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].cmd = MLC_CLOSE;
            ml0[ML_HAPBAR].cmd = MLC_CLOSE;
            ml0[ML_R12BAR_R1].cmd = MLC_CLOSE;
            ml0[ML_R12BAR_R2].cmd = MLC_CLOSE;
            ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
            ml0[ML_STATWIN].cmd = MLC_CLOSE;
            ml0[0].ctrl = 1;
            ml0[ML_RANDMAT].ctrl = 0;
            SND_sfxplay2d_inst(0x100, 0, 256, 0);

            next_map = mov->map;
            V3D_SET(&warp_pos, mov->x, mov->z, mov->y);
            warp_dir = mov->dir * 3.1415927f / 180.0f;
            _change_flag |= 0x1000;
            _new_mode = 1;
            in_menu = FALSE;
        }
    }
}

/*
================
RMAT_ctrl

Steps the popup's animation towards its menu entry and processes player input.
Always returns 0.
================
*/
int RMAT_ctrl(void *menu, void *mlist, int tick)
{
    RMAT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_RANDMAT];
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
RMAT_ctrl_close

Shrinks and fades the material popup out towards zero.
Returns 1 once it has disappeared and closed itself, or 0 while it is still visible.
================
*/
int RMAT_ctrl_close(void *menu, void *mlist, int tick)
{
    RMAT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_RANDMAT];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        RMAT_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
RMAT_draw

Draws the material popup frame, the eight appearance-rate icons and the material names using the world map's textures.
Skips drawing while transparent or while the world map's textures are unavailable, and always returns 0.
================
*/
int RMAT_draw(void *menu, void *mlist, int tick)
{
    RMAT *mt = menu;
    MENULIST *ml0 = mlist;
    MENU *node;
    FontContainer *fp;
    int i;
    int j1;
    int j2;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    node = ml0[ML_WORLDMAP].ut;
    if (!node) {
        node = ml0[ML_WORLDMAP].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }

    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 13), -2240, -1120);
        for (i = 0, j1 = 236, j2 = -672; i < 8; i++, j1 += 16, j2 += 224) {
            TXS_updvtx(&mt->v[j1], &mt->m.nf, MENU_TEXTURE(node, 6 + mt->lv[i]), 832, j2);
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 13), rgba);
    for (i = 0, j1 = 236; i < 8; i++, j1 += 16) {
        GRBAT_set_txs(&mt->v[j1], MENU_TEXTURE(node, 6 + mt->lv[i]), rgba);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
RMAT_dispat

Handles commands in the material popup's menu entry.
Creating or showing an already open popup updates its position or visibility and rebuilds its material list.
================
*/
void RMAT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    RMAT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            RMAT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RMAT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            RMAT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            RMAT_kill(mt);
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
            RMAT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RMAT_create(root);
        }
        break;
    }
}
