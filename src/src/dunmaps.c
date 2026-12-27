// dunmaps.c -- the small dungeon map that follows the player

#include "common.h"

/*
================
_position

Fills in the map's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8F00;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8440;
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
DMAPS_create

Opens the small dungeon map at twice the scale in its menu entry.
Replaces any previous map and returns the new menu under elte.
================
*/
void *DMAPS_create(void *elte)
{
    DMAPS *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_DUNMAPS];

    if (ml->lut) {
        DMAPS_kill(ml->lut);
    }
    mt = MENU_const(sizeof(DMAPS));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w << 1;
    mt->m.nf.h = ml->h << 1;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = DMAPS_ctrl;
    mt->m.draw = DMAPS_draw;
    return mt;
}

/*
================
DMAPS_close

Starts a fade-out that closes the menu when the map disappears
================
*/
void DMAPS_close(void *menu)
{
    ((MENU *) menu)->ctrl = DMAPS_ctrl_close;
}

/*
================
DMAPS_kill

Removes the map immediately, even if it is still fading out
================
*/
void DMAPS_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_DUNMAPS].lut = NULL;
    MENU_close(menu);
}

/*
================
DMAPS_ctrl

Follows changes to the map's menu entry at twice the requested scale.
Keeps time for the pulsing markers and returns 0 to keep the menu open.
================
*/
int DMAPS_ctrl(void *menu, void *mlist, int tick)
{
    DMAPS *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DUNMAPS];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H));
        MENU_updfld_w(mt, ml->w * 2, 3);
        MENU_updfld_h(mt, ml->h * 2, 3);
    }
    ml->f = 0;
    mt->cnt += tick;
    return 0;
}

/*
================
DMAPS_ctrl_close

Fades the map out. Returns 0 while the map is visible and 1 when the menu has closed.
================
*/
int DMAPS_ctrl_close(void *menu, void *mlist, int tick)
{
    DMAPS *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DUNMAPS];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, ml->w * 2, 3);
        MENU_updfld_h(mt, ml->h * 2, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        DMAPS_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
_v2map

Converts x and z in v from world coordinates to pixel offsets from the centre of the floor map.
The window centre (x0, z0) uses 16 units per pixel across and 8 down.
Returns 1 if the point falls outside the window and 0 if it lies inside or on an edge.
================
*/
static int _v2map(DMAPCLAYER *dlt, vec4d *v, int x0, int z0)
{
    float x = v->x;
    float z = -v->z;

    v->x = (x - dlt->minx) * 256.0f / (dlt->maxx - dlt->minx) - 128.0f;
    v->z = (z - dlt->minz) * 256.0f / (dlt->maxz - dlt->minz) - 128.0f;

    x0 = (int) v->x * 16 - x0;
    z0 = (int) v->z * 8 - z0;

    if (x0 < -32 * 16) {
        return 1;
    }
    if (x0 > 32 * 16) {
        return 1;
    }
    if (z0 < -25 * 8) {
        return 1;
    }
    return z0 > 25 * 8;
}

/*
================
DMAPS_draw

Draws the current floor around the player, with an arrow showing which way the player faces.
Script flags reveal nearby fairies and treasure. Returns 0 even when there is no map to draw.
================
*/
int DMAPS_draw(void *menu, void *mlist, int tick)
{
    DMAPS *mt = menu;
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

    // The markers brighten for 32 ticks, then dim for 32.
    alp = mt->m.nf.a;
    alpc = (((mt->cnt & 0x20) ? alp * (32 - (mt->cnt & 0x1F)) : alp * (mt->cnt & 0x1F)) >> 6) + 64;

    // The background takes two vertices, the arrow three and the map up to 512.
    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -32 * 16, -25 * 8, 64 * 16, 50 * 8);
    }

    {
        vec4d v;
        int x;
        int z;
        int x0;
        int z0;
        float sn;
        float cs;
        Object *obj = npc[0];

        sn = obj->axis[0].x;
        cs = obj->axis[0].z;
        FIG_get_refpoint(obj, 0, &v);
        _v2map(dlt, &v, 0, 0);
        x0 = (int) v.x * 16;
        z0 = (int) v.z * 8;
        TXS_updvtx_clip(&mt->v[5], &mt->m.nf, dlt->img, -x0 - 128 * 16, -z0 - 128 * 8,
                x0 + (128 - 32) * 16, z0 + (128 - 25) * 8,
                x0 + (128 + 32) * 16, z0 + (128 + 25) * 8);

        TXS_updvtx3(&mt->v[2], &mt->m.nf,
                -((int) (cs * 4.0f - sn * 0.0f) * 16), -((int) (sn * 4.0f + cs * 0.0f) * 8),
                (int) (cs * 4.0f - sn * 2.0f) * 16, (int) (sn * 4.0f + cs * 2.0f) * 8,
                (int) (cs * 4.0f + sn * 2.0f) * 16, (int) (sn * 4.0f - cs * 2.0f) * 8);

        // Flag 863 shows both kinds of marker, 854 treasure alone.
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
                mt->fyf[i] = _v2map(dlt, &v, x0, z0);
                if (mt->fyf[i]) {
                    continue;
                }

                x = (int) v.x * 16 - x0;
                z = (int) v.z * 8 - z0;
                TXS_updvtx2(&mt->v[j], &mt->m.nf, x - 24, z - 12, 48, 24);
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
                mt->trf[i] = _v2map(dlt, &v, x0, z0);
                if (mt->trf[i]) {
                    continue;
                }

                x = (int) v.x * 16 - x0;
                z = (int) v.z * 8 - z0;
                TXS_updvtx2(&mt->v[j], &mt->m.nf, x - 24, z - 12, 48, 24);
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
DMAPS_dispat

Handles commands for the small dungeon map. Both hide and show create the map if it is missing.
If the map already exists, the create command shows it and restores defaults for any omitted settings.
================
*/
void DMAPS_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    DMAPS *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
            _position(ml);
        } else {
            ml->ut = DMAPS_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            DMAPS_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            DMAPS_kill(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_HIDE:
        if (mt) {
            mt->m.f |= MENUF_HIDDEN;
        } else {
            ml->ut = mt = DMAPS_create(root);
            mt->m.f |= MENUF_HIDDEN;
        }
        break;
    case MLC_SHOW:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
        } else {
            ml->ut = DMAPS_create(root);
        }
        break;
    }
}
