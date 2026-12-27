// mainloop.c -- starts the engine and runs the main game loop

#include "common.h"

static int _timeint(int n);
short _current_loop = 0;
uint _change_flag = 0;
uint _static_change = 0;
short _new_mode = 0;
short _last_mode = 0;
UINT8 sig_reset_customtimer = 0;
static int _customtick = 0;
static int _customtimer = 0;

/*
================
_timeint

Vertical blanking interrupt handler that counts frames for mainloop
================
*/
static int _timeint(int n)
{
    _customtick++;
    ExitHandler();
}

/*
================
init

Sets up the cameras, noise tables, video memory, world, viewport and memory card
================
*/
void init(void)
{
    WORLD *wp;    // our name

    CAM_init_camera_all();
    PerlinNoise_init(314159265);

    tcache = TCACHE_create();
    gVram = TCACHE_alloc_static(tcache, 1, 4480, NULL);
    gZBuff = TCACHE_alloc_static(tcache, 1, 2240, NULL);

    RenderEngine_init_frame(SCE_GS_PSMCT32, 640, 224, gVram, 2048, 2048);
    RenderEngine_init_zbuff(SCE_GS_PSMZ24, 640, 224, gZBuff);

    wp = pWorld = WORLD_create();

    CAM_set_viewport(wp->active_camera, 3.14159265f / 8.0f, 640, 224, 2048, 2048);
    CAM_set_depth(wp->active_camera, 0.1f, 10000.0f, 16, 0xFFFF28);
    CAM_set_volume(wp->active_camera, 4000.0f, 4000.0f);
    CAM_reset_axis(wp->active_camera);
    CAM_set_position(wp->active_camera, 0.0f, 0.0f, -10.0f);
    CAM_init_viewport(wp->active_camera);

    MEMC_init();

    timer_value = 0;
    nWarpFunc = 0xFFFFFFFF;
}

/*
================
gr_null

Empty callback for the unused mode slot in proc_loops
================
*/
void gr_null(void)
{
}

/*
================
mainloop

Starts the engine and runs the active game mode every frame without returning.
Switches between the init, warp and game modes when _change_flag requests it, and waits for vertical blanking before flipping the display.
================
*/
int mainloop(void)
{
    init();

    last_tick = tick = 0;
    reset_tick = 1;
    disp_flag = last_disp_flag = 0;

    _last_mode = -1;
    proc_loops[_current_loop = 0][0]();

    RenderEngine_init_dbuff();
    sceGsSyncV(0);
    sceGsSyncVCallback(_timeint);

    while (1) {
        RenderEngine_clear(3, 0, 0.0f);
        MT_rand();

        if (reset_tick) {
        reset_ticks:    // our name
            num_ticks = 1;
            reset_tick = 0;
            last_tick = tick;
            sys_tick = 1;
        } else {
            if ((num_ticks = tick - last_tick) > 60) {
                goto reset_ticks;
            }
            last_tick = tick;
        }

        proc_loops[_current_loop][1](num_ticks);

        if (_change_flag & 0xF000) {
            if (_change_flag & 0x1000) {
                proc_loops[_last_mode = _current_loop][2]();
                if ((_current_loop = _new_mode) >= 0) {
                    proc_loops[_current_loop][0]();
                }
                _change_flag &= ~0x1000;
            }
        }

        // Waits until the interrupt handler changes _customtick. It looks at the lower half only
        __asm__ __volatile__(
                "lh $8, 0(%0)\n"
                "1: lh $9, 0(%0)\n"
                "beq $8, $9, 1b"
                : : "r"(&_customtick) : "$8", "$9");

        if (sig_reset_customtimer) {
            sig_reset_customtimer = 0;
            _customtimer = 0;
        } else if (_customtick >= 2) {
            _customtimer = 40;
        }
        if (_customtimer) {
            _customtimer--;
        }

        _customtick = 0;
        RenderEngine_flip();
    }
}

void (*proc_loops[][3])() = {
    { init_init, init_loop, init_exit },
    { warp_init, warp_loop, warp_exit },
    { game_init, game_loop, game_exit },
    { gr_null, gr_null, gr_null }
};
