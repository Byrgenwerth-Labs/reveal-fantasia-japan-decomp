// debug.c -- VIF stall checks and a busy-wait loop for debugging

#include "common.h"

static volatile int wait_flag;    // volatile: DEBUG_wait waits until a debugger changes it

/*
================
DEBUG_vif_check_stall

Looks whether the data interface of vector unit vu (0 or 1) has stopped with an error, and prints which one. For vector unit 1 it also prints what is
left in the interface's buffer and ends the program.
================
*/
void DEBUG_vif_check_stall(int vu)
{
    DWORD d;
    DWORD i;
    DWORD n;
    ulong128 fifo[16];

    if (vu == 0) {
        d = *VIF0_STAT;
    } else {
        d = *VIF1_STAT;
    }

    if (d & 0x3000) {
        printf("VIF%d_STAT: ER0:%d,ER1:%d\n", vu, (d & 0x1000) != 0, (d & 0x2000) != 0);

        if (vu == 1) {
            n = sceDevVif1GetFifo(fifo, 16);
            if (n > 0) {
                for (i = 0; i < n; i++) {
                    ulong128 t = fifo[i];

                    // BUG: the first format has no "d", so the number of the quadword isn't printed. No argument stands for it either
                    printf("FIFO%02: %08x %08x %08x %08x\n",
                            ((DWORD) (*(ULONG64 *) &t)) & 0xFFFFFFFF,
                            ((DWORD *) &t)[1],
                            ((DWORD *) &t)[2],
                            ((DWORD *) &t)[3]);
                }
            }
            exit(1);
        }
    }
}

/*
================
DEBUG_wait

Waits until wait_flag isn't 0 any more. guess: nothing in the game sets it, so somebody at a debugger did that to let the game go on.
================
*/
void DEBUG_wait(void *p)
{
    wait_flag = 0;

    while (!wait_flag) {
    }
}
