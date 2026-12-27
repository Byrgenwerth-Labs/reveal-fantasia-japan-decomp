// gs.c -- double buffering and synchronization with the PS2 graphics hardware

#include "common.h"

/*
================
PS2GS_SetDefDBuff

Prepares both buffers so the GS can show one picture while drawing the next.
In interlaced field mode both fields share a buffer.
If clear is set, each packet clears its buffer to black before drawing.
================
*/
void PS2GS_SetDefDBuff(sceGsDBuff *dp, int psm, int w, int h, int ztest, int zpsm, int clear)
{
    sceGsGParam *p = sceGsGetGParam();
    int zaddr;

    sceGsSetDefDispEnv(&dp->disp[0], psm, w, h, 0, 0);
    sceGsSetDefDispEnv(&dp->disp[1], psm, w, h, 0, 0);
    PS2GS_SetDefDrawEnv(&dp->draw0, psm, w, h, ztest, zpsm);
    PS2GS_SetDefDrawEnv(&dp->draw1, psm, w, h, ztest, zpsm);

    if (clear) {
        PS2GS_SetDefClear(&dp->clear0, ztest, 2048 - w / 2, 2048 - h / 2, w, h, 0, 0, 0, 0, 0);
        PS2GS_SetDefClear(&dp->clear1, ztest, 2048 - w / 2, 2048 - h / 2, w, h, 0, 0, 0, 0, 0);
    }

    // Eight register writes set up drawing and six more clear the buffer.
    *(u_long *) &dp->giftag0 = 0;
    *(u_long *) &dp->giftag1 = 0;
    dp->giftag0.NLOOP = clear ? 14 : 8;
    dp->giftag1.NLOOP = clear ? 14 : 8;

    dp->giftag0.EOP = dp->giftag1.EOP = 1;
    dp->giftag0.NREG = dp->giftag1.NREG = 1;
    dp->giftag0.REGS0 = dp->giftag1.REGS0 = SCE_GIF_PACKED_AD;

    zaddr = PS2GS_zbufaddr(psm, w, h);

    // Only sceGsInterMode and sceGsFFMode decide whether the pictures need separate buffers.
    if ((*(u_long *) p & 0x0000FFFF0000FFFFUL) == (SCE_GS_INTERLACE | ((u_long) SCE_GS_FRAME << 32))
            || p->sceGsInterMode == SCE_GS_NOINTERLACE) {
        // The second buffer starts halfway to the depth buffer.
        dp->disp[1].dispfb.FBP = zaddr / 2;
        dp->draw0.frame1.FBP = zaddr / 2;
    }
}

/*
================
PS2GS_SwapDBuff

Shows the picture selected by the low bit of id and starts the drawing packet for the next picture.
Callers must ignore the return value.
================
*/
int PS2GS_SwapDBuff(sceGsDBuff *db, int id)
{
    PS2GS_PutDispEnv(&db->disp[id & 1]);

    if (id & 1) {
        PS2GS_PutDrawEnv(&db->giftag1);
    } else {
        PS2GS_PutDrawEnv(&db->giftag0);
    }
}

/*
================
PS2GS_SyncV

Waits for vertical blank and returns the field number (0 or 1) for an interlaced picture.
Otherwise it returns 1. The mode argument has no effect.
================
*/
int PS2GS_SyncV(int mode)
{
    sceGsGParam *p = sceGsGetGParam();

    if (!p->sceGsVSCfunc) {
        VSync();
        if (p->sceGsInterMode != SCE_GS_INTERLACE) {
            return 1;
        }
        return (*GS_CSR >> 13) & 1;
    } else {
        int n = (VSync2() >> 13) & 1;

        if (p->sceGsInterMode != SCE_GS_INTERLACE) {
            return 1;
        }
        return n;
    }
}

/*
================
PS2GS_SyncPath

Mode 0 waits for the graphics path to empty and returns 0 on success or -1 on a timeout.
Each busy stage gets 256 more checks, regardless of the timeout argument.
Other modes report which stages are busy, with bits 0 through 4 for DMA 1, DMA 2, VIF1, VU1 and GIF in that order.
================
*/
int PS2GS_SyncPath(int mode, unsigned int timeout)
{
    int t;

    if (mode == 0) {
        int i;
        char *p;

        if (*D1_CHCR & DMA_START) {
            i = 0;
            do {
                if (i++ >= 256) {
                    p = "PS2GS_SyncPath: DMA Ch.1 does not terminate\r\n";
                    goto stalled;
                }
            } while (*D1_CHCR & DMA_START);
        }

        if (*D2_CHCR & DMA_START) {
            i = 0;
            do {
                if (i++ >= 256) {
                    p = "PS2GS_SyncPath: DMA Ch.2 does not terminate\r\n";
                    goto stalled;
                }
            } while (*D2_CHCR & DMA_START);
        }

        // VIF1 must finish the current command (VPS) and empty its FIFO (FQC).
        if (*VIF1_STAT & 0x1F000003) {
            i = 0;
            do {
                if (i++ >= 256) {
                    p = "PS2GS_SyncPath: VIF1 does not terminate\r\n";
                    goto stalled;
                }
            } while (*VIF1_STAT & 0x1F000003);
        }

        if (VU_STAT() & 0x100) {
            i = 0;
            do {
                if (i++ >= 256) {
                    p = "PS2GS_SyncPath: VU1 does not terminate\r\n";
                    goto stalled;
                }
            } while (VU_STAT() & 0x100);
        }

        // APATH is zero when none of the GIF paths is active.
        if (*GIF_STAT & 0xC00) {
            i = 0;
            do {
                if (i++ >= 256) {
                    p = "PS2GS_SyncPath: GIF does not terminate\r\n";
                    goto stalled;
                }
            } while (*GIF_STAT & 0xC00);
        }

        return 0;

    stalled:
        printf(p);
        printf("<D1_CHCR=%08x:", *D1_CHCR);
        printf("D1_TADR=%08x:", *D1_TADR);
        printf("D1_MADR=%08x:", *D1_MADR);
        printf("D1_QWC=%08x>\r\n", *D1_QWC);
        printf("<D2_CHCR=%08x:", *D2_CHCR);
        printf("D2_TADR=%08x:", *D2_TADR);
        printf("D2_MADR=%08x:", *D2_MADR);
        printf("D2_QWC=%08x>\r\n", *D2_QWC);

        // BUG: this prints the status of the vector units under the name of the VIF's
        printf("<VIF1_STAT=%08x:", VU_STAT());
        printf("GIF_STAT=%08x>\r\n", *GIF_STAT);
        return -1;
    }

    t = (*D1_CHCR & DMA_START) != 0;
    if (*D2_CHCR & DMA_START) {
        t |= 0x02;
    }
    if (*VIF1_STAT & 0x1F000003) {
        t |= 0x04;
    }
    if (VU_STAT() & 0x100) {
        t |= 0x08;
    }
    if (*GIF_STAT & 0xC00) {
        t |= 0x10;
    }
    return t;
}

/*
================
PS2GS_SyncVCallback

Installs a handler for the start of vertical blank and returns the previous callback.
The graphics settings keep the new handler ID and the old callback pointer.
================
*/
int *PS2GS_SyncVCallback(int (*func)())
{
    sceGsGParam *p = sceGsGetGParam();
    int (*pfunc)() = p->sceGsVSCfunc;

    p->sceGsVSCid = AddIntcHandler(INTC_VBLANK_S, func, -1);
    EnableIntc(INTC_VBLANK_S);
    return (int *) pfunc;
}

/*
================
PS2GS_SetHalfOffset

Centers the drawing area on (centerx, centery). Setting halfoff adds half a scan line to the vertical offset.
================
*/
void PS2GS_SetHalfOffset(sceGsDrawEnv1 *draw, int centerx, int centery, int halfoff)
{
    int x;
    int y;

    // The scissor includes the last pixel. The GS counts offsets in sixteenths of a pixel.
    x = (centerx - ((draw->scissor1.SCAX1 + 1) >> 1)) << 4;
    y = (centery - ((draw->scissor1.SCAY1 + 1) >> 1)) << 4;

    if (halfoff) {
        y += 8;
    }
    *(u_long *) &draw->xyoffset1 = SCE_GS_SET_XYOFFSET(x, y);
}

/*
================
PS2GS_PutDispEnv

Selects the picture to display and sets its size, position and background colour.
GS version 1 uses display circuit 1 and leaves the scan mode alone. Other versions use circuit 2.
================
*/
void PS2GS_PutDispEnv(sceGsDispEnv *disp)
{
    sceGsGParam *p = sceGsGetGParam();    // our name

    // guess: the first version of the GS had the background colour at the address of EXTDATA
    if (p->sceGsVersion == 1) {
        *GS_PMODE = *(u_long *) &disp->pmode;
        *GS_DISPFB1 = *(u_long *) &disp->dispfb;
        *GS_DISPLAY1 = *(u_long *) &disp->display;
        *GS_EXTDATA = *(u_long *) &disp->bgcolor;
    } else {
        *GS_PMODE = *(u_long *) &disp->pmode;
        *GS_SMODE2 = *(u_long *) &disp->smode2;
        *GS_DISPFB2 = *(u_long *) &disp->dispfb;
        *GS_DISPLAY2 = *(u_long *) &disp->display;
        *GS_BGCOLOR = *(u_long *) &disp->bgcolor;
    }
}

/*
================
PS2GS_zbufaddr

Returns the first page of the depth buffer in GS memory.
It follows one picture in interlaced field mode and two pictures in other modes.
================
*/
int PS2GS_zbufaddr(int psm, int w, int h)
{
    sceGsGParam *p = sceGsGetGParam();

    // Round the width up to whole pages of 64 pixels. The extra 63 accounts for signed division.
    if (w + 63 >= 0) {
        w += 63;
    } else {
        w += 126;
    }
    w >>= 6;

    // A page holds twice as many rows in the 16-bit formats.
    if (psm & SCE_GS_PSMCT16) {
        if (h + 63 >= 0) {
            h += 63;
        } else {
            h += 126;
        }
        h >>= 6;
    } else {
        if (h + 31 >= 0) {
            h += 31;
        } else {
            h += 62;
        }
        h >>= 5;
    }

    // Check sceGsInterMode and sceGsFFMode together. In field mode both fields use the same pages.
    if ((*(u_long *) p & 0x0000FFFF0000FFFFUL) == (SCE_GS_INTERLACE | ((u_long) SCE_GS_FIELD << 32))) {
        return w * h;
    }
    return w * h * 2;
}

/*
================
PS2GS_SetDefDrawEnv

Builds the drawing packet for a picture of w by h pixels.
When ztest is zero, every pixel passes the depth test and the depth buffer stays unchanged.
Returns the packet length in 64-bit words.
================
*/
int PS2GS_SetDefDrawEnv(sceGsDrawEnv1 *draw, int psm, int w, int h, int ztest, int zpsm)
{
    // The frame width counts groups of 64 pixels.
    *(u_long *) &draw->frame1 = ((u_long) (((w + 63) >> 6) & 0x3F) << 16) | ((u_long) (psm & 0xF) << 24);
    draw->frame1addr = SCE_GS_FRAME_1;

    draw->zbuf1addr = SCE_GS_ZBUF_1;
    if (ztest == 0) {
        *(u_long *) &draw->zbuf1 = SCE_GS_SET_ZBUF(PS2GS_zbufaddr(psm, w, h), zpsm & 0xF, 1);
    } else {
        *(u_long *) &draw->zbuf1 = SCE_GS_SET_ZBUF(PS2GS_zbufaddr(psm, w, h), zpsm & 0xF, 0);
    }

    // The initial offset uses height for X and width for Y.
    *(u_long *) &draw->xyoffset1 = SCE_GS_SET_XYOFFSET((2048 - h / 2) << 4, (2048 - w / 2) << 4);
    draw->xyoffset1addr = SCE_GS_XYOFFSET_1;
    *(u_long *) &draw->scissor1 = ((u_long) (w - 1) << 16) | ((u_long) (h - 1) << 48);
    draw->scissor1addr = SCE_GS_SCISSOR_1;

    draw->prmodecont.AC = 1;
    draw->prmodecontaddr = SCE_GS_PRMODECONT;
    draw->colclamp.CLAMP = 1;
    draw->colclampaddr = SCE_GS_COLCLAMP;

    // Both 16-bit colour formats use dithering.
    draw->dtheaddr = SCE_GS_DTHE;
    if (psm & SCE_GS_PSMCT16) {
        draw->dthe.DTHE = 1;
    } else {
        draw->dthe.DTHE = 0;
    }

    draw->test1addr = SCE_GS_TEST_1;
    if (ztest) {
        *(u_long *) &draw->test1 = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, ztest & 3);
    } else {
        *(u_long *) &draw->test1 = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1);
    }
    SYNC();
    return sizeof(*draw) / sizeof(u_long);
}

/*
================
PS2GS_SetDefClear

Builds a packet that fills the rectangle at (x, y) with the given colour and uses z for the depth.
The packet bypasses the depth test for the fill and sets up ztest for subsequent drawing.
Returns the packet length in 64-bit words.
================
*/
int PS2GS_SetDefClear(sceGsClear *cp, int ztest, int x, int y, int w, int h, int r, int g, int b, int a, u_int z)
{
    // A solid sprite needs just two opposite corners.
    *(u_long *) &cp->prim = SCE_GS_SET_PRIM(6, 0, 0, 0, 0, 0, 0, 0, 0);
    cp->primaddr = SCE_GS_PRIM;
    *(u_long *) &cp->rgbaq = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
    cp->rgbaqaddr = SCE_GS_RGBAQ;
    *(u_long *) &cp->xyz2a = SCE_GS_SET_XYZ(x << 4, y << 4, z);
    cp->xyz2aaddr = SCE_GS_XYZ2;
    *(u_long *) &cp->xyz2b = SCE_GS_SET_XYZ((x + w) << 4, (y + h) << 4, z);
    cp->xyz2baddr = SCE_GS_XYZ2;

    // In the packet the two TEST writes bracket the sprite.
    *(u_long *) &cp->testa = SCE_GS_SET_TEST(1, 1, 0, 0, 0, 0, 0, 0);
    cp->testaaddr = SCE_GS_TEST_1;
    cp->testbaddr = SCE_GS_TEST_1;
    if (ztest == 0) {
        *(u_long *) &cp->testb = SCE_GS_SET_TEST(1, 1, 0, 0, 0, 0, 0, 0);
    } else {
        *(u_long *) &cp->testb = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, ztest & 3);
    }
    SYNC();
    return sizeof(*cp) / sizeof(u_long);
}

/*
================
PS2GS_PutDrawEnv

Starts a DMA transfer of the drawing packet from main memory or the scratchpad to the GS.
Returns 0 when the transfer starts or -1 if the previous transfer times out.
The caller must keep the packet intact until the transfer finishes.
================
*/
int PS2GS_PutDrawEnv(sceGifTag *pGifTag)
{
    if (*D2_CHCR & DMA_START) {
        int i = 0;

        do {
            if (++i >= 256) {
                printf("PS2GS_PutDrawEnv: DMA Ch.2 does not terminate\r\n");
                return -1;
            }
        } while (*D2_CHCR & DMA_START);
    }

    // Count one quadword for the tag and one for each register write.
    *D2_QWC = pGifTag->NLOOP + 1;
    if (((u_int) pGifTag & SCRATCHPAD) == SCRATCHPAD) {
        *D2_MADR = ((u_int) pGifTag & 0x0FFFFFFF) | DMA_SPR;
    } else {
        *D2_MADR = (u_int) pGifTag & 0x0FFFFFFF;
    }
    *D2_CHCR = DMA_START | DMA_FROM_MEMORY;
    return 0;
}
