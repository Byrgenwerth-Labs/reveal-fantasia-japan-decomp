// init.c -- the first mode of the main loop, which sets up the starting map and switches to the warp mode

#include "common.h"

/*
================
init_init

Sets the starting map (68), position and facing angle, and forces the warp mode to load the map
================
*/
void init_init(void)
{
    V3D_SET(&warp_pos, -16.0f, 0.0f, 0.0f);
    warp_dir = 1.5707964f;

    current_map = last_map = -1;
    next_map = 68;
    bWarpForceUpdate = TRUE;
}

/*
================
init_exit

Does nothing when leaving the startup mode
================
*/
void init_exit(void)
{
}

/*
================
init_loop

Switches the main loop to the warp mode on the first tick
================
*/
void init_loop(int num_ticks)
{
    _change_flag |= 0x1000;
    _new_mode = 1;
}
