// debugsw.c -- turns the debug flags on or off at startup

#include "common.h"

UINT8 debugsw = 0;

/*
================
startup_patch

Turns on the game's flags 8184 to 8190 when debugsw is set, and clears 8184 to 8191 when it is 0. flgs is the f of GAMECNF.
================
*/
void startup_patch(void *flgs)
{
    if (debugsw) {
        ((UINT8 *) flgs)[8184 >> 3] |= 1 << (8184 & 7);
        ((UINT8 *) flgs)[8185 >> 3] |= 1 << (8185 & 7);
        ((UINT8 *) flgs)[8186 >> 3] |= 1 << (8186 & 7);
        ((UINT8 *) flgs)[8187 >> 3] |= 1 << (8187 & 7);
        ((UINT8 *) flgs)[8188 >> 3] |= 1 << (8188 & 7);
        ((UINT8 *) flgs)[8189 >> 3] |= 1 << (8189 & 7);
        ((UINT8 *) flgs)[8190 >> 3] |= 1 << (8190 & 7);
    } else {
        ((UINT8 *) flgs)[8184 >> 3] &= ~(1 << (8184 & 7));
        ((UINT8 *) flgs)[8185 >> 3] &= ~(1 << (8185 & 7));
        ((UINT8 *) flgs)[8186 >> 3] &= ~(1 << (8186 & 7));
        ((UINT8 *) flgs)[8187 >> 3] &= ~(1 << (8187 & 7));
        ((UINT8 *) flgs)[8188 >> 3] &= ~(1 << (8188 & 7));
        ((UINT8 *) flgs)[8189 >> 3] &= ~(1 << (8189 & 7));
        ((UINT8 *) flgs)[8190 >> 3] &= ~(1 << (8190 & 7));
        ((UINT8 *) flgs)[8191 >> 3] &= ~(1 << (8191 & 7));
    }
}
