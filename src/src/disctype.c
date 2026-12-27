// disctype.c -- what kind of disc the game is on

#include "common.h"

/*
================
disctype

A DVD, always
================
*/
int disctype(void)
{
    return SCECdDVD;
}
