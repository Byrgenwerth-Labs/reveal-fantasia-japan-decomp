// dunmapl.c -- the large dungeon map

#include "common.h"

/*
================
_position

Supplies defaults for the map's position, size and colour, then clears the flags that mark the caller's settings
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
        ml->z = 1;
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
DMAPL_create

Opens the large dungeon map as a child of elte and returns the new menu.
The previous large map closes immediately, even if it is still fading out.
================
*/
void *DMAPL_create(void *elte)
{
    DMAPL *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_DUNMAPL];

    if (ml->lut) {
        DMAPL_kill(ml->lut);
    }
    mt = MENU_const(sizeof(DMAPL));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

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

    mt->m.ctrl = DMAPL_ctrl;
    mt->m.draw = DMAPL_draw;
    return mt;
}

/*
================
DMAPL_close

Starts fading out the large map. The menu closes itself when the fade ends.
================
*/
void DMAPL_close(void *menu)
{
    ((MENU *) menu)->ctrl = DMAPL_ctrl_close;
}

/*
================
DMAPL_kill

Frees the large map immediately. The caller must clear or replace ml->ut if it still points to this menu.
================
*/
void DMAPL_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_DUNMAPL].lut = NULL;
    MENU_close(menu);
}

/*
================
DMAPL_ctrl

Updates the map and makes its markers pulse.
When the map has control, Select requests a fade out and gives control back to the player.
Returns 0 because the menu stays open until the fade ends.
================
*/
int DMAPL_ctrl(void *menu, void *mlist, int tick)
{
    DMAPL *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_DUNMAPL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    mt->cnt += tick;

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        Pad0->trigger &= ~SCE_PADselect;
        if (pd & SCE_PADselect) {
            ml0[ML_DUNMAPL].cmd = MLC_CLOSE;
            ml0[ML_DUNMAPL].ctrl = 0;
            ml0[0].ctrl = 1;
            in_menu = FALSE;
        }
    }
    return 0;
}

/*
================
DMAPL_ctrl_close

Fades the map out. Returns 1 when the menu has closed and 0 while it is fading.
================
*/
int DMAPL_ctrl_close(void *menu, void *mlist, int tick)
{
    DMAPL *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DUNMAPL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        DMAPL_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
_v2map

Converts the world coordinates x and z in v to pixel offsets from the centre of the map layer.
Returns 0 even for points outside the map.
================
*/
static int _v2map(DMAPCLAYER *dlt, vec4d *v)
{
    float x = v->x;
    float z = -v->z;

    v->x = (x - dlt->minx) * 256.0f / (dlt->maxx - dlt->minx) - 128.0f;
    v->z = (z - dlt->minz) * 256.0f / (dlt->maxz - dlt->minz) - 128.0f;
    return 0;
}

/*
================
DMAPL_draw

Draws the current dungeon layer with an arrow showing the player's position and heading.
Script flags determine whether fairies and treasure appear.
Returns 0 even when there is no map to draw.
================
*/
int DMAPL_draw(void *menu, void *mlist, int tick)
{
    DMAPL *mt = menu;
    GAMECNF *cnf;
    DMAPC *dmt;
    DMAPCLAYER *dlt;
    int alp;
    int alpc;

    if (mt->m.nf.a == 0) {
        return 0;
    }
    dmt = pWorld->dmapc;
    if (!dmt) {
        return 0;
    }
    dlt = &dmt->ld[dmt->act];
    if (!dlt->img) {
        return 0;
    }
    cnf = pWorld->cnf;

    // The markers brighten for 32 ticks and dim for the next 32.
    alp = mt->m.nf.a;
    alpc = (((mt->cnt & 0x20) ? alp * (32 - (mt->cnt & 0x1F)) : alp * (mt->cnt & 0x1F)) >> 6) + 64;

    // Reserve two vertices for the background, three for the arrow and 512 for the map. Each marker uses two more.
    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -128 * 16, -128 * 8, 256 * 16, 256 * 8);
        TXS_updvtx(&mt->v[5], &mt->m.nf, dlt->img, -128 * 16, -128 * 8);
    }

    {
        vec4d v;
        int x;
        int z;
        float sn;
        float cs;
        Object *obj;

        obj = npc[0];
        sn = obj->axis[0].x;
        cs = obj->axis[0].z;
        FIG_get_refpoint(obj, 0, &v);

        mt->pcf = _v2map(dlt, &v);
        if (!mt->pcf) {
            x = (int) v.x * 16;
            z = (int) v.z * 8;
            TXS_updvtx3(&mt->v[2], &mt->m.nf,
                    x - (int) (cs * 8.0f - sn * 0.0f) * 16, z - (int) (sn * 8.0f + cs * 0.0f) * 8,
                    x + (int) (cs * 8.0f - sn * 4.0f) * 16, z + (int) (sn * 8.0f + cs * 4.0f) * 8,
                    x + (int) (cs * 8.0f + sn * 4.0f) * 16, z + (int) (sn * 8.0f - cs * 4.0f) * 8);
        }

        // Script flag 863 reveals fairies and treasure. Flag 854 reveals only treasure.
        if (GCNF_FLAG(cnf, 863)) {
            DMAPCPOS *pt;
            int i;
            int j;

            for (i = 0, j = 517, pt = dmt->fpos; i < 100; i++, j += 2, pt++) {
                if (!pt->f) {
                    mt->fyf[i] = 1;
                    continue;
                }
                if (pt->layer != dmt->act) {
                    mt->fyf[i] = 1;
                    continue;
                }
                v.x = pt->x;
                v.y = 0.0f;
                v.z = pt->z;
                mt->fyf[i] = _v2map(dlt, &v);
                if (!mt->fyf[i]) {
                    x = (int) v.x * 16;
                    z = (int) v.z * 8;
                    TXS_updvtx2(&mt->v[j], &mt->m.nf, x - 3 * 16, z - 3 * 8, 6 * 16, 6 * 8);
                }
            }
        }

        if (GCNF_FLAG(cnf, 863) || GCNF_FLAG(cnf, 854)) {
            DMAPCPOS *pt;
            int i;
            int j;

            for (i = 0, j = 717, pt = dmt->tpos; i < 64; i++, j += 2, pt++) {
                if (!pt->f) {
                    mt->trf[i] = 1;
                    continue;
                }
                if (pt->layer != dmt->act) {
                    mt->trf[i] = 1;
                    continue;
                }
                v.x = pt->x;
                v.y = 0.0f;
                v.z = pt->z;
                mt->trf[i] = _v2map(dlt, &v);
                if (!mt->trf[i]) {
                    x = (int) v.x * 16;
                    z = (int) v.z * 8;
                    TXS_updvtx2(&mt->v[j], &mt->m.nf, x - 3 * 16, z - 3 * 8, 6 * 16, 6 * 8);
                }
            }
        }
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x33000000, alp);
    GRBAT_set_txsa(&mt->v[5], dlt->img, dmt->mapcol, alp);
    if (!mt->pcf) {
        GRBAT_set_fa(&mt->v[2], GRB_TRI, dmt->pccol, alpc);
    }

    if (GCNF_FLAG(cnf, 863)) {
        DMAPCPOS *pt;
        int i;
        int j;

        for (i = 0, j = 517, pt = dmt->fpos; i < 100; i++, j += 2, pt++) {
            if (mt->fyf[i]) {
                continue;
            }
            if (pt->layer != dmt->act) {
                continue;
            }
            GRBAT_set_fa(&mt->v[j], GRB_RECT, dmt->fycol, alpc);
        }
    }

    if (GCNF_FLAG(cnf, 863) || GCNF_FLAG(cnf, 854)) {
        DMAPCPOS *pt;
        int i;
        int j;

        for (i = 0, j = 717, pt = dmt->tpos; i < 64; i++, j += 2, pt++) {
            if (mt->trf[i]) {
                continue;
            }
            if (pt->layer != dmt->act) {
                continue;
            }
            GRBAT_set_fa(&mt->v[j], GRB_RECT, dmt->trcol, alpc);
        }
    }

    GRBAT_flush();
    return 0;
}

/*
================
DMAPL_dispat

Handles commands for the large dungeon map. The caller must open the map before asking to hide it.
================
*/
void DMAPL_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    DMAPL *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = DMAPL_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            DMAPL_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            DMAPL_kill(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_HIDE:
        if (mt) {
            mt->m.f |= MENUF_HIDDEN;
        } else {
            ml->ut = DMAPL_create(root);
            // BUG: The new map is in ml->ut, but mt is still NULL.
            mt->m.f |= MENUF_HIDDEN;
        }
        break;
    case MLC_SHOW:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
        } else {
            ml->ut = DMAPL_create(root);
        }
        break;
    }
}
