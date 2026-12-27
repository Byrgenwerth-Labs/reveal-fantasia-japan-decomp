// rain.c -- rain: 128 short lines that fall over the picture and begin again at the top

#include "common.h"

/*
================
RAIN_create

Scatters the drops over the picture, each with a faintness of its own, and chooses at random which way and how fast they all fall.
Returns NULL if there is no memory.
================
*/
RAIN *RAIN_create(void)
{
    RAIN *t = Z_Alloc(sizeof(RAIN));
    RAINCEL *ct;
    int i;

    if (!t) {
        return NULL;
    }
    memset(t, 0, sizeof(RAIN));

    for (i = 0, ct = t->cel; i < 128; i++, ct++) {
        ct->nx = MT_rand() % (768 * 16) - 64 * 16;
        ct->ny = MT_rand() % (224 * 16);
        ct->rgba = ((MT_rand() % 24) << 24) + 0x08FFFFFF;
    }
    t->vx = (MT_rand() & 0xFF) - 128;
    t->vy = (MT_rand() & 0x7F) + 192;
    return t;
}

/*
================
RAIN_close
================
*/
void RAIN_close(RAIN *t)
{
    if (t) {
        Z_Free(t);
    }
}

/*
================
RAIN_update

Moves the drops by one step, however long dtime is. A drop that has left the picture at the bottom begins again above it, at another place.
================
*/
void RAIN_update(RAIN *t, int dtime)
{
    RAINCEL *ct;
    int i;
    int x;
    int y;

    x = t->vx;
    y = t->vy;
    for (i = 0, ct = t->cel; i < 128; i++, ct++) {
        ct->nx += x;
        ct->ny += y;
        if (ct->ny > 224 * 16) {
            ct->nx = MT_rand() % (768 * 16) - 64 * 16;
            ct->ny = -16 * 16 - (MT_rand() & 0xFF);
        }
    }
}

/*
================
RAIN_render

Draws each drop as a line as long as its way in one step. Waits until everything drawn before has arrived.
================
*/
void RAIN_render(RAIN *t)
{
    RAINCEL *ct;
    int i;
    int x;
    int y;

    while (is_dma_busy(SCE_DMA_VIF1)) {
        continue;
    }
    while (isvu1_busy()) {
        continue;
    }
    sceGsSyncPath(0, 0);

    x = t->vx;
    y = t->vy;
    GRBAT_reset();
    GRBAT_set_bgn();
    for (i = 0, ct = t->cel; i < 128; i++, ct++) {
        ct->v[0].x = ct->nx + 0x6C00;
        ct->v[0].y = ct->ny + 0x7900;
        ct->v[1].x = ct->nx + 0x6C00 + x;
        ct->v[1].y = ct->ny + 0x7900 + y;
        ct->v[0].z = ct->v[1].z = 0xFF001C30;
        GRBAT_set_f(ct->v, GRB_LINE, ct->rgba);
    }
    GRBAT_flush();
}
