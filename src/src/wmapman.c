// wmapman.c -- the button guide on the world map

#include "common.h"

/*
================
_position

Fills in the guide's default position, size and colour where the caller left them out.
Clears the flags that mark which values the caller supplied.
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8980;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8560;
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
WMAN_create

Returns a new button guide under elte that slides in from the right.
It replaces the previous guide even if that guide is still fading out.
================
*/
void *WMAN_create(void *elte)
{
    WMAN *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_WMAPMAN];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        WMAN_kill(ml->lut);
    }
    mt = MENU_const(sizeof(WMAN));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0xA690;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w >> 1;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 274, 42, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = -1;
    mt->wv.lwait = 0;

    mt->m.ctrl = WMAN_ctrl;
    mt->m.draw = WMAN_draw;
    WMAN_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
WMAN_close

Starts the guide sliding off to the right. It closes itself when the fade ends.
================
*/
void WMAN_close(void *menu)
{
    ((MENU *) menu)->ctrl = WMAN_ctrl_close;
}

/*
================
WMAN_kill

Removes the guide and its labels immediately
================
*/
void WMAN_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_WMAPMAN];

    FNT_relcell(&((WMAN *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
WMAN_updatetext

Prepares the Select, Confirm and Close labels so all three appear together
================
*/
void WMAN_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((WMAN *) menu)->at;
    FONTWV *wv = &((WMAN *) menu)->wv;

    FNT_relcell(wv);

    ((WMAN *) menu)->at.r0 = 32;
    ((WMAN *) menu)->at.r1 = 106;
    ((WMAN *) menu)->at.g0 = 19;
    ((WMAN *) menu)->at.g1 = 63;
    ((WMAN *) menu)->at.b0 = 10;
    ((WMAN *) menu)->at.b1 = 32;
    ((WMAN *) menu)->at.w = 256;
    ((WMAN *) menu)->at.h = 256;

    ap->y = 9 * 8;
    ap->x = 37 * 16;
    FNT_str(fp, ap, 1, "選択");
    ap->x = 117 * 16;
    FNT_str(fp, ap, 1, "決定");
    ap->x = 197 * 16;
    FNT_str(fp, ap, 1, "閉じる");

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
WMAN_ctrl

Moves the guide towards the position, size and colour in its menu entry.
Returns 0 to keep the guide open.
================
*/
int WMAN_ctrl(void *menu, void *mlist, int tick)
{
    WMAN *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_WMAPMAN];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
WMAN_ctrl_close

Shrinks the guide and fades it out as it slides to the right.
Returns 0 during the fade and 1 when the guide has closed.
================
*/
int WMAN_ctrl_close(void *menu, void *mlist, int tick)
{
    WMAN *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_WMAPMAN];
    int tx = 0xA690;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_W | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_w(mt, 0, 4);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        WMAN_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
WMAN_draw

Draws the button guide and its labels. The world map supplies the background and the root menu supplies the icons.
Returns 0 even when the guide is transparent or the map's textures are unavailable.
================
*/
int WMAN_draw(void *menu, void *mlist, int tick)
{
    WMAN *mt = menu;
    MENULIST *ml0 = mlist;
    MENUROOT *root;
    MENU *node;
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    node = ml0[ML_WORLDMAP].ut;
    if (!node) {
        // The map keeps its textures while it fades out.
        node = ml0[ML_WORLDMAP].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }
    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 2), -137 * 16, -21 * 8);
        TXS_updvtx(&mt->v[162], &mt->m.nf, MENU_TEXTURE(root, 20), -120 * 16, -12 * 8);
        TXS_updvtx(&mt->v[164], &mt->m.nf, MENU_TEXTURE(root, 22), -40 * 16, -10 * 8);
        TXS_updvtx(&mt->v[166], &mt->m.nf, MENU_TEXTURE(root, 23), 40 * 16, -10 * 8);
    }

    {
        UINT32 rgba;

        rgba = FLD_RGBA(mt->m.nf);
        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 2), rgba);
        GRBAT_set_txs(&mt->v[164], MENU_TEXTURE(root, 22), rgba);
        GRBAT_set_txs(&mt->v[166], MENU_TEXTURE(root, 23), rgba);
        GRBAT_set_txs(&mt->v[162], MENU_TEXTURE(root, 20), rgba);
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
WMAN_dispat

Handles menu commands for the world map's button guide.
Create and show both refresh the labels if the guide is already open.
Close lets the guide fade out, while kill removes it at once.
================
*/
void WMAN_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    WMAN *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            WMAN_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = WMAN_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            WMAN_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            WMAN_kill(mt);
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
            WMAN_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = WMAN_create(root);
        }
        break;
    }
}
