// whook.c -- a number that is kept for whoever changes the map

#include "common.h"

static int _whook = 0;

/*
================
WHOK_reset
================
*/
void WHOK_reset(void)
{
    _whook = 0;
}

/*
================
WHOK_get
================
*/
int WHOK_get(void)
{
    return _whook;
}

/*
================
WHOK_set
================
*/
void WHOK_set(int hook)
{
    _whook = hook;
}
