// game.c -- the gameplay mode of the main loop, which updates and draws the world each frame

#include "common.h"

/*
================
game_init

Does nothing when entering the gameplay mode
================
*/
void game_init(void)
{
}

/*
================
game_exit

Does nothing when leaving the gameplay mode
================
*/
void game_exit(void)
{
}

/*
================
game_loop

Updates and draws the active world once per frame during gameplay. Ignores num_ticks.
================
*/
void game_loop(int num_ticks)
{
    WORLD_update(pWorld);
    WORLD_render(pWorld);
}
