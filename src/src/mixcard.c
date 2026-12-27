// mixcard.c -- the menu that animates the cards shown during material mixing

#include "common.h"

UINT8 MXCD_pictbl[] = {
    7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62,
    63, 64, 65, 7, 7, 7, 7, 7, 7
};

/*
================
_position

Fills in default position, size and colour where the caller left them out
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
MXCD_create

Opens the card display under elte, replacing any earlier one, and starts all eight card slots off-screen.
Requests an initial card update and returns the new menu.
================
*/
void *MXCD_create(void *elte)
{
    MXCD *mt;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MIXCARD];
    int i;

    if (ml->lut) {
        MXCD_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MXCD));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->vtxp[0] = 0;
    mt->vtxp[1] = 100;
    mt->vtxp[2] = 200;
    mt->vtxp[3] = 300;
    mt->vtxp[4] = 400;
    mt->vtxp[5] = 500;
    mt->vtxp[6] = 600;
    mt->vtxp[7] = 700;

    mt->act = 0;
    for (i = 0; i < 8; i++) {
        mt->tx[i] = mt->nx[i] = 9936;
        mt->ty[i] = mt->ny[i] = (((rand() & 0x7FFF) - 0x4000) >> 3) + 232;
        mt->tw[i] = mt->nw[i] = rand() & 0x3FF;
        mt->ta[i] = mt->na[i] = 0;
        mt->tr[i] = mt->nr[i] = ((rand() & 0x7FFF) - 0x4000) / 1024.0f;
        mt->dx[i] = 0;
        mt->dy[i] = 0;
        mt->dw[i] = 0;
        mt->da[i] = 0;
        mt->dr[i] = 0.0f;
        mt->pic[i] = 0;
        mt->dark[i] = 0;
    }

    mt->m.ctrl = MXCD_ctrl;
    mt->m.draw = MXCD_draw;

    ml->post[4] = 1;
    return mt;
}

/*
================
MXCD_close

Starts fading the card display out so it removes itself once invisible
================
*/
void MXCD_close(void *menu)
{
    ((MENU *) menu)->ctrl = MXCD_ctrl_close;
}

/*
================
MXCD_kill

Removes the card display immediately
================
*/
void MXCD_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MIXCARD].lut = NULL;
    MENU_close(menu);
}

/*
================
MXCD_ctrl

Animates the card slots towards their target position, scale, alpha and tilt.
A 1 in post[4] deals up to four cards from post[0..3] (with bit 0x100 dimming a card) and scatters the rest off-screen;
a 2 gathers the active cards towards the centre. Always returns 0.
================
*/
int MXCD_ctrl(void *menu, void *mlist, int tick)
{
    MXCD *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIXCARD];
    int i;
    int j;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    switch (ml->post[4]) {
    case 1:
        ml->post[4] = 0;
        mt->act ^= 4;
        for (i = 0; i < 4; i++) {
            j = mt->act;
            if (ml->post[i] & 0xFF) {
                mt->pic[j + i] = ml->post[i] & 0xFF;
                mt->tx[j + i] = (i * 88 << 4) - 240;
                mt->ty[j + i] = 232;
                mt->tw[j + i] = 256;
                mt->ta[j + i] = 128;
                mt->tr[j + i] = 0.0f;
                mt->dark[j + i] = (ml->post[i] & 0x100) ? 64 : 128;
            } else {
                mt->tx[j + i] = 9936;
                mt->ty[j + i] = (((rand() & 0x7FFF) - 0x4000) >> 3) + 232;
                mt->tw[j + i] = rand() & 0x3FF;
                mt->ta[j + i] = 0;
                mt->tr[j + i] = ((rand() & 0x7FFF) - 0x4000) / 1024.0f;
            }
            j ^= 4;
            mt->tx[j + i] = 9936;
            mt->ty[j + i] = (((rand() & 0x7FFF) - 0x4000) >> 3) + 232;
            mt->tw[j + i] = rand() & 0x3FF;
            mt->ta[j + i] = 0;
            mt->tr[j + i] = ((rand() & 0x7FFF) - 0x4000) / 1024.0f;
        }
        break;
    case 2:
        ml->post[4] = 0;
        for (i = 0; i < 4; i++) {
            j = mt->act;
            if (ml->post[i] & 0xFF) {
                mt->tx[j + i] = 0;
                mt->ty[j + i] = 0;
                mt->tw[j + i] = 128;
            }
        }
        break;
    }

    for (j = 0; j < tick; j++) {
        for (i = 0; i < 8; i++) {
            mt->nx[i] += (mt->tx[i] - mt->nx[i]) >> 4;
            if (mt->tx[i] != mt->nx[i]) {
                if (mt->nx[i] < mt->tx[i]) {
                    mt->nx[i]++;
                } else {
                    mt->nx[i]--;
                }
            }
            mt->ny[i] += (mt->ty[i] - mt->ny[i]) >> 4;
            if (mt->ty[i] != mt->ny[i]) {
                if (mt->ny[i] < mt->ty[i]) {
                    mt->ny[i]++;
                } else {
                    mt->ny[i]--;
                }
            }
            mt->nw[i] += (mt->tw[i] - mt->nw[i]) >> 4;
            if (mt->tw[i] != mt->nw[i]) {
                if (mt->nw[i] < mt->tw[i]) {
                    mt->nw[i]++;
                } else {
                    mt->nw[i]--;
                }
            }
            mt->na[i] += (mt->ta[i] - mt->na[i]) >> 4;
            if (mt->ta[i] != mt->na[i]) {
                if (mt->na[i] < mt->ta[i]) {
                    mt->na[i]++;
                } else {
                    mt->na[i]--;
                }
            }
            mt->nr[i] += (mt->tr[i] - mt->nr[i]) / 16.0f;
        }
    }
    return 0;
}

/*
================
MXCD_ctrl_close

Fades the card display out. Returns 1 once it has closed, and 0 while it is still visible.
================
*/
int MXCD_ctrl_close(void *menu, void *mlist, int tick)
{
    MXCD *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIXCARD];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        MXCD_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MXCD_draw

Draws the eight card frames and material icons using textures borrowed from the material-mixing menu.
Skips drawing when fully transparent or when those textures are unavailable, and always returns 0.
================
*/
int MXCD_draw(void *menu, void *mlist, int tick)
{
    MXCD *mt = menu;
    MENULIST *ml0 = mlist;
    MENU *node;
    int i;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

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

    MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL);

    for (i = 0; i < 8; i++) {
        if (mt->dx[i] != mt->nx[i] || mt->dy[i] != mt->ny[i] || mt->dw[i] != mt->nw[i] || mt->dr[i] != mt->nr[i]) {
            TXS_updvtx_rot(&mt->v[mt->vtxp[i]], &mt->m.nf, MENU_TEXTURE(node, (i & 3) + 3), -41 * 16, -41 * 8,
                    mt->nw[i], mt->nw[i], mt->nx[i], mt->ny[i], mt->nr[i]);
            TXS_updvtx_rot(&mt->v[800 + i * 64], &mt->m.nf, MENU_TEXTURE(node, MXCD_pictbl[mt->pic[i]] + 1),
                    -32 * 16, -32 * 8, mt->nw[i], mt->nw[i], mt->nx[i], mt->ny[i], mt->nr[i]);
        }
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    for (i = 0; i < 8; i++) {
        rgba = mt->dark[i] * 0x010101 + (mt->m.nf.a << 24);
        GRBAT_set_txs4a(&mt->v[mt->vtxp[i]], MENU_TEXTURE(node, (i & 3) + 3), rgba, mt->na[i]);
        GRBAT_set_txs4a(&mt->v[800 + i * 64], MENU_TEXTURE(node, MXCD_pictbl[mt->pic[i]] + 1), rgba, mt->na[i]);
    }
    GRBAT_flush();

    for (i = 0; i < 8; i++) {
        mt->dx[i] = mt->nx[i];
        mt->dy[i] = mt->ny[i];
        mt->dw[i] = mt->nw[i];
        mt->da[i] = mt->na[i];
        mt->dr[i] = mt->nr[i];
    }
    return 0;
}

/*
================
MXCD_dispat

Handles commands in the menu entry to create, close, kill, hide or show the card display
================
*/
void MXCD_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MXCD *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MXCD_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MXCD_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MXCD_kill(mt);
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
            ml->ut = MXCD_create(root);
        }
        break;
    }
}
