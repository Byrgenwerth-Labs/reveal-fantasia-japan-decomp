// stfrol.c -- the scrolling staff credits

#include "common.h"

// Row of each line in the credits, including the gaps between groups.
static UINT8 _cpos[] = {
    0, 2, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
    33, 37, 38, 40, 41, 42, 44, 45, 47, 48, 50, 51, 53, 54, 56, 57, 58, 59, 61, 62, 64, 65, 67, 68, 70, 71, 72, 74,
    75, 76, 78, 79, 80, 81, 83, 84, 85, 86, 87, 88, 89, 90, 93, 94, 96, 97, 98, 99, 100, 102, 103, 104, 105, 106,
    107, 108, 111, 112, 114, 115, 118, 119, 121, 122, 124, 125, 127, 128, 131, 132, 134, 135, 138, 139, 141, 142,
    144, 145, 146, 147, 150, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161, 162, 163, 164, 165, 166, 167, 170,
    171, 173, 174, 176, 177, 180, 181, 182, 183, 184, 185, 186, 188, 189, 190, 191, 192, 193, 194, 195
};

/*
================
_position

Fills in the default position, size and colour of the credits where the caller left them out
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
        ml->z = 2;
    }
    if (!(f & MLF_W)) {
        ml->w = 256;
    }
    if (!(f & MLF_H)) {
        ml->h = 512;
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
STFR_create

Starts the credits from the beginning, replacing any previous roll.
Returns the new menu under elte.
================
*/
void *STFR_create(void *elte)
{
    STFR *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_STFROL];

    if (ml->lut) {
        STFR_kill(ml->lut);
    }
    mt = MENU_const(sizeof(STFR));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[19]);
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

    mt->m.ctrl = STFR_ctrl;
    mt->m.draw = STFR_draw;
    return mt;
}

/*
================
STFR_close

Stops the scroll so the credits fade out in place
================
*/
void STFR_close(void *menu)
{
    ((MENU *) menu)->ctrl = STFR_ctrl_close;
}

/*
================
STFR_kill

Removes the credits immediately, even during a fade
================
*/
void STFR_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_STFROL].lut = NULL;
    MENU_close(menu);
}

/*
================
STFR_ctrl

Scrolls the credits up and adjusts their position, size and colour towards the menu settings.
Returns 0 to keep the menu open.
================
*/
int STFR_ctrl(void *menu, void *mlist, int tick)
{
    STFR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_STFROL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    // The low 16 bits carry the fraction of a pixel between ticks.
    mt->pos += tick * 47002;
    return 0;
}

/*
================
STFR_ctrl_close

Fades the credits out. Returns 0 while they are visible and 1 once the menu has closed.
================
*/
int STFR_ctrl_close(void *menu, void *mlist, int tick)
{
    STFR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_STFROL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        STFR_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
STFR_draw

Draws the credits in view. After the first layout, post[0] tells the script
whether any lines were drawn. The function always returns 0.
================
*/
int STFR_draw(void *menu, void *mlist, int tick)
{
    STFR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_STFROL];

    if (mt->m.nf.a) {
        if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
            if (mt->ilock) {
                mt->ilock = 0;
            } else if ((mt->pos >> 16) != (mt->lpos >> 16)) {
                int i;
                int j;

                for (i = 0; i < 148; i++) {
                    j = _cpos[i] * 24 + 224 - (mt->pos >> 16);
                    if (j < -32) {
                        mt->df[i] = 0;
                    } else if (j > 224) {
                        mt->df[i] = 0;
                    } else {
                        mt->df[i] = 1;
                        TXS_updvtx(&mt->v[i * 128], &mt->m.nf, MENU_TEXTURE(menu, i + 1), 0, j * 8 - 112 * 8);
                    }
                }
                mt->lpos = mt->pos;
                mt->isset = 1;
            }
        }

        {
            UINT32 rgba = FLD_RGBA(mt->m.nf);
            int i;
            int j;

            GRBAT_reset();
            GRBAT_set_bgn();
            for (i = 0, j = 0; i < 148; i++) {
                if (mt->df[i]) {
                    GRBAT_set_txs(&mt->v[i * 128], MENU_TEXTURE(menu, i + 1), rgba);
                    j = 1;
                }
            }
            if (mt->isset) {
                ml->post[0] = j;
            }
            GRBAT_flush();
        }
    }
    return 0;
}

/*
================
STFR_dispat

Handles commands for the credits. Creating the menu while it is open keeps the current scroll position.
================
*/
void STFR_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    STFR *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = STFR_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            STFR_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            STFR_kill(mt);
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
            ml->ut = STFR_create(root);
        }
        break;
    }
}
