// dmapctrl.c -- dungeon map layers and markers

#include "common.h"

/*
================
DMAPC_create

Returns an empty dungeon map with the default colours. DMAPC_close frees it.
================
*/
DMAPC *DMAPC_create(void)
{
    DMAPC *t = Z_Alloc(sizeof(DMAPC));

    memset(t, 0, sizeof(DMAPC));
    DMAPC_reset(t);
    return t;
}

/*
================
DMAPC_close

Frees the dungeon map and all its layer images
================
*/
void DMAPC_close(DMAPC *t)
{
    if (t) {
        DMAPC_reset(t);
        Z_Free(t);
    }
}

/*
================
_remove

Frees a layer's image. The caller must first check that the layer has one.
================
*/
static void _remove(DMAPC *t, DMAPCLAYER *dlt)
{
    Z_Free(dlt->img);
    dlt->img = NULL;
}

/*
================
DMAPC_remove

Unloads one layer's image without disturbing its fairy or treasure markers
================
*/
void DMAPC_remove(DMAPC *t, int layer)
{
    DMAPCLAYER *dlt;

    if (!t) {
        return;
    }
    dlt = &t->ld[layer];
    if (dlt->img) {
        _remove(t, dlt);
    }
}

/*
================
DMAPC_reset

Unloads all layer images, clears the markers and restores the default map colours.
The current layer stays selected.
================
*/
void DMAPC_reset(DMAPC *t)
{
    DMAPCLAYER *dlt;
    DMAPCPOS *pt;
    int i;

    if (t) {
        for (i = 0, dlt = t->ld; i < 12; i++, dlt++) {
            if (dlt->img) {
                _remove(t, dlt);
            }
        }

        for (i = 0, pt = t->fpos; i < 100; i++, pt++) {
            pt->f = 0;
        }
        for (i = 0, pt = t->tpos; i < 64; i++, pt++) {
            pt->f = 0;
        }

        t->mapcol = 0x50405020;
        t->pccol = 0x6040A0B0;
        t->fycol = 0x60A040B0;
        t->trcol = 0x6040A0B0;
    }
}

/*
================
DMAPC_load

Replaces the image for one map layer (0 to 11).
Two points in dunmapdata[id] give the scale and position of the image in the dungeon.
================
*/
void DMAPC_load(DMAPC *t, int layer, int id)
{
    DMAPCLAYER *dlt;

    if (t) {
        DUNMAPDATA *dt;
        int len;
        int fd;
        void *buf;
        float a;

        dlt = &t->ld[layer];
        if (dlt->img) {
            _remove(t, dlt);
        }

        dt = &dunmapdata[id];
        fd = FS_open(&dt->txs, SCE_RDONLY);
        len = FS_filelength(fd);
        buf = Z_Alloc(len);
        FS_read(fd, buf, len);
        FS_close(fd);

        a = (dt->px1 - dt->px0) / (dt->tx1 - dt->tx0);
        dlt->minx = dt->px0 - dt->tx0 * a;
        dlt->maxx = (256 - dt->tx1) * a + dt->px1;

        a = (dt->pz1 - dt->pz0) / (dt->tz1 - dt->tz0);
        dlt->minz = dt->pz0 - dt->tz0 * a;
        dlt->maxz = (256 - dt->tz1) * a + dt->pz1;

        dlt->img = buf;
    }
}

/*
================
DMAPC_fairy

Places a fairy marker at dungeon coordinates x and z on the given layer.
Reusing a marker number (0 to 99) moves that marker, even between layers.
================
*/
void DMAPC_fairy(DMAPC *t, int num, int layer, float x, float z)
{
    DMAPCPOS *pt = &t->fpos[num];

    pt->f = 1;
    pt->layer = layer;
    pt->x = x;
    pt->z = z;
}

/*
================
DMAPC_unfairy

Removes a fairy marker by number, regardless of its layer
================
*/
void DMAPC_unfairy(DMAPC *t, int num)
{
    DMAPCPOS *pt = &t->fpos[num];

    pt->f = 0;
}

/*
================
DMAPC_treasure

Places a treasure marker at dungeon coordinates x and z on the given layer.
Reusing a marker number (0 to 63) moves that marker, even between layers.
================
*/
void DMAPC_treasure(DMAPC *t, int num, int layer, float x, float z)
{
    DMAPCPOS *pt = &t->tpos[num];

    pt->f = 1;
    pt->layer = layer;
    pt->x = x;
    pt->z = z;
}

/*
================
DMAPC_untreasure

Removes a treasure marker by number, regardless of its layer
================
*/
void DMAPC_untreasure(DMAPC *t, int num)
{
    DMAPCPOS *pt = &t->tpos[num];

    pt->f = 0;
}
