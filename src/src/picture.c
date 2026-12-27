// picture.c -- the menu that shows a picture over the whole screen

#include "common.h"

/*
================
_position

Fills in what nobody has set in the menu's entry
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8000;
    }
    if (!(f & MLF_Z)) {
        ml->z = -1;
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
PICT_create

Opens the menu below elte, with the picture whose number is in post[0] of its entry. The world isn't drawn as long as it is open.
================
*/
void *PICT_create(void *elte)
{
    PICT *mt;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_PICTURE];

    if (ml->lut) {
        PICT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(PICT));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &pictexdata[ml->post[0]]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = PICT_ctrl;
    mt->m.draw = PICT_draw;

    pWorld->active_camera->h.flags |= 0x4000000;
    return mt;
}

/*
================
PICT_close

Lets the picture fade out. The menu ends itself then.
================
*/
void PICT_close(void *menu)
{
    pWorld->active_camera->h.flags &= ~0x4000000;
    ((MENU *) menu)->ctrl = PICT_ctrl_close;
}

/*
================
PICT_kill

Ends the menu at once
================
*/
void PICT_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_PICTURE];    // our name

    pWorld->active_camera->h.flags &= ~0x4000000;
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
PICT_ctrl

Moves the menu's place and colour towards those of its entry. 1 in post[1] of the entry shows the small picture on top, 2 takes it away.
================
*/
int PICT_ctrl(void *menu, void *mlist, int tick)
{
    PICT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_PICTURE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 5, MLF_ALL);
    }
    ml->f = 0;

    if (ml->post[1] == 1) {
        mt->ismth = 1;
        ml->post[1] = 0;
    } else if (ml->post[1] == 2) {
        mt->ismth = 0;
        ml->post[1] = 0;
    }
    return 0;
}

/*
================
PICT_ctrl_close

The same while the picture fades out. Returns 1 when the menu has ended.
================
*/
int PICT_ctrl_close(void *menu, void *mlist, int tick)
{
    PICT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_PICTURE];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 5, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 5, 1);
    }

    if (mt->m.nf.a == 0) {
        PICT_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
PICT_draw

Draws the picture, and the small one on top of it. The numbers in post[2] of the entry, two of 16 bits, are the place of the small one.
================
*/
int PICT_draw(void *menu, void *mlist, int tick)
{
    PICT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_PICTURE];
    UINT32 rgba;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -320 * 16, -112 * 16);
    }
    if (mt->ismth) {
        int x = (INT16) ml->post[2] * 16;
        int y = (ml->post[2] >> 16) * 8;

        TXS_updvtx(&mt->v[1024], &mt->m.nf, MENU_TEXTURE(menu, 2), x - 320 * 16, y - 112 * 16);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    if (mt->ismth) {
        GRBAT_set_txs(&mt->v[1024], MENU_TEXTURE(menu, 2), rgba);
    }
    GRBAT_flush();
    return 0;
}

/*
================
PICT_dispat

Does what cmd of the menu's entry asks for
================
*/
void PICT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    PICT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = PICT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            PICT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            PICT_kill(mt);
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
            ml->ut = PICT_create(root);
        }
        break;
    }
}
