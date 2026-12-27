// rfont.c -- draws characters from a 5 by 7 dot font

#include "common.h"

WORD rfont_visibility = 0;
int rfont_color[4];

/*
================
set_rfont_visible

Records whether to show the font. Neither drawing function checks this flag.
================
*/
void set_rfont_visible(int visibility)
{
    rfont_visibility = visibility;
}

/*
================
add_rfont

String drawing is disabled even when the visibility flag is set
================
*/
void add_rfont(int x, int y, int z, int r, int g, int b, char *cp)
{
    return;
}

/*
================
add_rfont_char

Draws one character at the given screen position and skips spaces. It writes back a capital for a lowercase letter
and a period for any unsupported character.
================
*/
void add_rfont_char(int xpos, int ypos, int zpos, BYTE *cp)
{
    int x;
    int y;
    BYTE *ram_font_pointer;
    int vert0[4];
    sceVif1Packet packet;
    sceDmaChan *dmaVif;
    ULONG64 setpoint_giftag[2] = {
        SCE_GIF_SET_TAG(0, 1, 0, 0, 1, 2),
        SCE_GS_PRIM | (SCE_GS_RGBAQ << 4)
    };
    ULONG64 addpoint_giftag[2] = {
        SCE_GIF_SET_TAG(0, 1, 0, 0, 1, 2),
        SCE_GS_XYZF2 | (SCE_GIF_PACKED_NOP << 4)
    };

    if (*cp == ' ') {
        vert0[0] += 6;    // BUG: The space advances a coordinate that has no value yet.
        return;
    }

    if (*cp >= 'a' && *cp <= 'z') {
        *cp += (BYTE) ('A' - 'a');
    }
    if (*cp < '!' || *cp > 'Z') {
        *cp = '.';
    }
    ram_font_pointer = ramfont + (*cp - '!') * (5 * 7);

    dmaVif = sceDmaGetChan(SCE_DMA_VIF1);
    dmaVif->chcr.TTE = 1;
    sceVif1PkInit(&packet, (u_long128 *) SCRATCHPAD);
    sceVif1PkReset(&packet);
    sceVif1PkCnt(&packet, 0);
    sceVif1PkOpenDirectCode(&packet, 0);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setpoint_giftag);
    sceVif1PkAddGsData(&packet, SCE_GS_SET_PRIM(0, 0, 0, 0, 0, 0, 1, 0, 0));
    // BUG: Q comes from one word past the end of rfont_color.
    sceVif1PkAddGsData(&packet,
            SCE_GS_SET_RGBAQ(rfont_color[0], rfont_color[1], rfont_color[2], rfont_color[3], rfont_color[4]));
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) addpoint_giftag);
    vert0[2] = zpos;
    vert0[3] = 1;

    for (y = 0; y < 7; y++) {
        for (x = 0; x < 5; x++) {
            vert0[0] = (xpos + x) * 16 + 0x6C00;
            vert0[1] = ypos * 16 + 0x7900;

            if (*ram_font_pointer) {
                sceVif1PkAddGsData(&packet, SCE_GS_SET_XYZ(vert0[0], vert0[1], vert0[2]));
                sceVif1PkAddGsData(&packet, 0);
            }
            ram_font_pointer++;
        }
        ypos++;
        vert0[1] = ypos * 16 + 0x7900;
    }

    sceVif1PkCloseGifTag(&packet);
    sceVif1PkCloseDirectCode(&packet);
    sceVif1PkEnd(&packet, 0);
    sceVif1PkTerminate(&packet);

    sceDmaSend(dmaVif, (void *) (((u_int) packet.pBase & 0x3FF0) | DMA_SPR));
    sceGsSyncPath(0, 0);
}
