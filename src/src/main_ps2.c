// main_ps2.c -- the start of the program: loads the modules of the I/O processor and starts the hardware

#include "common.h"

/*
================
_waitfunc

Does nothing. The waiting loops call it so that the compiler keeps them
================
*/
static int _waitfunc(int i)
{
    return i;
}

/*
================
DEV_init

Starts vector unit 0, and sets up the DMA channels to both vector units so that they send the upper half of each tag, too
================
*/
void DEV_init(void)
{
    sceDmaEnv env;
    sceDmaChan *p1;

    sceDevVif0Reset();
    sceDevVu0Reset();

    sceDmaGetEnv(&env);
    env.notify = 1 << SCE_DMA_VIF1;
    sceDmaPutEnv(&env);

    p1 = sceDmaGetChan(SCE_DMA_VIF0);
    p1->chcr.TTE = 1;
    p1 = sceDmaGetChan(SCE_DMA_VIF1);
    p1->chcr.TTE = 1;
}

/*
================
GS_init

Starts the graphics: an interlaced NTSC picture
================
*/
void GS_init(void)
{
    RenderEngine_init();
    RenderEngine_set_mode(SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
}

/*
================
ps2_init

Restarts the I/O processor with the modules from the disc, and starts files, controllers, DMA and graphics. A step that fails is tried again
after a while, without end.
================
*/
void ps2_init(void)
{
    int i;

    FS_init();
    sceSifInitRpc(0);
    sceCdInit(SCECdINIT);

    while (!sceSifRebootIop(module_defio)) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    while (!sceSifSyncIop()) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }

    sceSifInitRpc(0);
    sceSifInitIopHeap();
    sceSifLoadFileReset();
    sceFsReset();
    sceCdInit(SCECdINIT);
    sceCdMmode(disctype());
    sceSifInitRpc(0);

    while (sceSifLoadModule(module_sio2man, 0, NULL) < 0) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    while (sceSifLoadModule(module_padman, 0, NULL) < 0) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    while (sceSifLoadModule(module_mcman, 0, NULL) < 0) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    while (sceSifLoadModule(module_mcserv, 0, NULL) < 0) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    while (sceSifLoadModule(module_libsd, 0, NULL) < 0) {
        for (i = 0; i < 100000000; i++) {
            _waitfunc(i);
        }
    }
    IOPC_create(module_iopctrl);

    sceDmaReset(1);
    sceGsResetPath();
    DEV_init();
    PAD_init(1);
    init_packet();
    init_dma_queue();
    GS_init();
}

/*
================
main
================
*/
int main(void)
{
    Z_Init();
    ps2_init();
    return mainloop();
}
