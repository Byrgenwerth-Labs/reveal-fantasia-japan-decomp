// vibrate.c -- shakes the controller

#include "common.h"

static int vib_value;
static int vib_decay;
static int vib_duration;

/*
================
vib_reset

Stops the motors
================
*/
void vib_reset(void)
{
    PAD_send_motor(0, 0, 0);
}

/*
================
vib_start

Shakes the controller for a number of frames, less and less: decay is taken off value in every frame. Does nothing when the player has
switched the shaking off.
================
*/
void vib_start(int value, int decay, int duration)
{
    if (pWorld->cnf->shock) {
        vib_value = value;
        vib_decay = decay;
        vib_duration = duration;
    }
}

/*
================
vib_update

Goes on with the shaking, once in every frame
================
*/
void vib_update(void)
{
    if (!pWorld->cnf->shock) {
        return;
    }
    if (vib_duration > 0) {
        vib_duration--;
        vib_value -= vib_decay;
        if (vib_duration == 0 || vib_value <= 0) {
            vib_value = 0;
            vib_duration = 0;
        }
        PAD_send_motor(0, 0, vib_value >> 16);
    }
}
