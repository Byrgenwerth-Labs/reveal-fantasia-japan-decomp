// rendps2.c -- sets up the PlayStation 2 graphics hardware and draws each frame

#include "common.h"

// Entries of GsRegs. Each has the register's value and then its numbers in the two contexts of the GS, so rs.pGsRegs, which points to
// 64-bit words, has the value at twice the entry's number. A bit of rs.update for each says whether it has to be sent
#define GSR_TEXFLUSH 0
#define GSR_PRIM 1
#define GSR_TEX0 2
#define GSR_CLAMP 3
#define GSR_FOG 4
#define GSR_TEX1 5
#define GSR_TEX2 6
#define GSR_XYOFFSET 7
#define GSR_PRMODECONT 8
#define GSR_PRMODE 9
#define GSR_TEXCLUT 10
#define GSR_SCANMSK 11
#define GSR_MIPTBP1 12
#define GSR_MIPTBP2 13
#define GSR_TEXA 14
#define GSR_FOGCOL 15
#define GSR_SCISSOR 16
#define GSR_ALPHA 17
#define GSR_DIMX 18
#define GSR_DTHE 19
#define GSR_COLCLAMP 20
#define GSR_TEST 21
#define GSR_PABE 22
#define GSR_FBA 23
#define GSR_FRAME 24
#define GSR_ZBUF 25
#define GSR_SIGNAL 26
#define GSR_LABEL 27
#define GSR_PMODE 28
#define GSR_SMODE2 29
#define GSR_DISPFB1 30
#define GSR_DISPLAY1 31
#define GSR_DISPFB2 32
#define GSR_DISPLAY2 33
#define GSR_EXTBUF 34
#define GSR_EXTDATA 35
#define GSR_EXTWRITE 36
#define GSR_BGCOLOR 37
#define GSR_CSR 38
#define GSR_IMR 39
#define GSR_BUSDIR 40
#define GSR_SIGLBLID 41

// RenderStatePointer.type: where RenderEngine_set_state() puts a setting
#define RSP_NONE 0     // nowhere, it isn't supported
#define RSP_BYTE 1     // a member of rs with one, two or four bytes, offset bytes behind its start
#define RSP_WORD 2
#define RSP_DWORD 3
#define RSP_FIELD 7    // some bits of the entry offset of GsRegs: mask, before it is shifted by shift
#define RSP_REG 8      // the whole entry
#define RSP_PRIV 9     // at once into the privileged register of the GS at 0x12000000 + mask
#define RS_OFFSET(member) ((UINT32) &((RenderState *) 0)->member)

// Bits of PRIM
#define PRIM_IIP 0x08    // shades from vertex to vertex
#define PRIM_TME 0x10    // with a texture
#define PRIM_FGE 0x20    // with fog
#define PRIM_ABE 0x40    // mixes with the picture behind it

// A colour from its four parts
#define COLOR_SET(c, red, green, blue, alpha) \
    ((c)->r = (red), (c)->g = (green), (c)->b = (blue), (c)->a = (alpha))

// Four 16-bit numbers. The original has the copies on a single line, 1733
#define COPY_4WORDS(d, a) \
    (((WORD *) (d))[0] = (a)[0], ((WORD *) (d))[1] = (a)[1], ((WORD *) (d))[2] = (a)[2], ((WORD *) (d))[3] = (a)[3])

// What a vertex of a strip sets, four bits for each: ST, the colour, and the place, with fog in it or without
#define VERTEX_REGS 0x512
#define VERTEX_REGS_FOG 0x412

REGSET GsRegs[] = {
    { 0, { 0x3F, 0x3F } },    // TEXFLUSH
    { 0, { 0x00 } },    // PRIM
    { 0, { 0x06, 0x07 } },    // TEX0
    { 0, { 0x08, 0x09 } },    // CLAMP
    { 0, { 0x0A, 0x0A } },    // FOG
    { 0, { 0x14, 0x15 } },    // TEX1
    { 0, { 0x16, 0x17 } },    // TEX2
    { 0, { 0x18, 0x19 } },    // XYOFFSET
    { 0, { 0x1A, 0x1A } },    // PRMODECONT
    { 0, { 0x1B, 0x1B } },    // PRMODE
    { 0, { 0x1C, 0x1C } },    // TEXCLUT
    { 0, { 0x22, 0x22 } },    // SCANMSK
    { 0, { 0x34, 0x35 } },    // MIPTBP1
    { 0, { 0x36, 0x37 } },    // MIPTBP2
    { 0, { 0x3B, 0x3B } },    // TEXA
    { 0, { 0x3D, 0x3D } },    // FOGCOL
    { 0, { 0x40, 0x41 } },    // SCISSOR
    { 0, { 0x42, 0x43 } },    // ALPHA
    { 0, { 0x44, 0x44 } },    // DIMX
    { 0, { 0x45, 0x45 } },    // DTHE
    { 0, { 0x46, 0x46 } },    // COLCLAMP
    { 0, { 0x47, 0x48 } },    // TEST
    { 0, { 0x49, 0x49 } },    // PABE
    { 0, { 0x4A, 0x4B } },    // FBA
    { 0, { 0x4C, 0x4D } },    // FRAME
    { 0, { 0x4E, 0x4F } },    // ZBUF
    { 0, { 0x60, 0x60 } },    // SIGNAL
    { 0, { 0x62, 0x62 } },    // LABEL
    { 0, { 0x00 } },    // PMODE
    { 0, { 0x02, 0x02 } },    // SMODE2
    { 0, { 0x07, 0x07 } },    // DISPFB1
    { 0, { 0x08, 0x08 } },    // DISPLAY1
    { 0, { 0x09, 0x09 } },    // DISPFB2
    { 0, { 0x0A, 0x0A } },    // DISPLAY2
    { 0, { 0x0B, 0x0B } },    // EXTBUF
    { 0, { 0x0C, 0x0C } },    // EXTDATA
    { 0, { 0x0D, 0x0D } },    // EXTWRITE
    { 0, { 0x0E, 0x0E } },    // BGCOLOR
    { 0, { 0x40, 0x40 } },    // CSR
    { 0, { 0x41, 0x41 } },    // IMR
    { 0, { 0x44, 0x44 } },    // BUSDIR
    { 0, { 0x48, 0x48 } }     // SIGLBLID
};
RenderState rs;

/*
================
RenderEngine_init

Starts the renderer with a 640 by 224 picture in interlaced NTSC mode and loads the drawing program into vector unit 1
================
*/
void RenderEngine_init(void)
{
    memset(&rs, 0, sizeof(rs));
    rs.pGsRegs = &GsRegs[0].value;
    rs.current_material_id = -1;

    RenderEngine_set_mode(SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    RenderEngine_init_frame(SCE_GS_PSMCT32, 640, 224, 0, 2048, 2048);

    RenderEngine_set_state(RS_ALPHABLEND, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    RenderEngine_set_state(RS_COLORCLAMP, TRUE);
    RenderEngine_set_state(RS_SETDIMX, 0);
    RenderEngine_set_state(RS_FOG, 0);
    RenderEngine_set_state(RS_FOGCOLOR, SCE_GS_SET_FOGCOL(0, 0, 0));
    RenderEngine_set_state(RS_FRAME, (640 / 64) << 16);

    RenderEngine_set_state(RS_MIPTBP1, 0);
    RenderEngine_set_state(RS_MIPTBP2, 0);
    RenderEngine_set_state(RS_PRIM, SCE_GS_SET_PRIM(4, 1, 1, 0, 0, 0, 0, 0, 0));
    RenderEngine_set_state(RS_PRMODE, 0x18);
    RenderEngine_set_state(RS_PRMODECONT, 1);
    RenderEngine_set_state(RS_SCANMSK, 0);
    RenderEngine_set_state(RS_SCISSOR, 0x1000000010000000UL);

    RenderEngine_set_state(RS_TEST, SCE_GS_SET_TEST(0, 6, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    RenderEngine_set_state(RS_XYOFFSET, SCE_GS_SET_XYOFFSET(0, 0));
    RenderEngine_set_state(RS_ZBUF, SCE_GS_SET_ZBUF(140, SCE_GS_PSMZ24 & 0xF, 0));
    RenderEngine_set_state(RS_BGCOLOR, 0);

    RenderEngine_set_state(RS_DISPFB1, (640 / 64) << 9);
    RenderEngine_set_state(RS_DISPFB2, (640 / 64) << 9);

    rs.update = 0;

    RenderEngine_set_state(RS_CLAMP, SCE_GS_SET_CLAMP(0, 0, 0, 0, 0, 0));
    RenderEngine_set_state(RS_DITHERENABLE, FALSE);
    RenderEngine_set_state(RS_FBA, 0);
    RenderEngine_set_state(RS_PABE, 0);
    RenderEngine_set_state(RS_TEXA, SCE_GS_SET_TEXA(0x7F, 0, 0x81));

    RenderEngine_set_state(RS_SHADEMODE, 2);
    RenderEngine_set_state(RS_ZENABLE, TRUE);
    RenderEngine_set_state(RS_PRIMTYPE, 5);
    RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
    RenderEngine_set_state(RS_ZFUNC, SCE_GS_ZGEQUAL);
    RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
    RenderEngine_set_state(RS_ALPHAFUNC, 6);
    RenderEngine_set_state(RS_ALPHAREF, 8);
    RenderEngine_set_state(RS_LIGHTING, TRUE);
    RenderEngine_set_state(RS_CULLMODE, 3);

    rs.LightFlagLast = 0xFFFFFFFF;

    {
        UINT32 *p = VU1mpgtop;

        *D1_QWC = 0;
        *D1_TADR = (UINT32) p;
        *D_STAT = 1 << SCE_DMA_VIF1;
        FlushCache(WRITEBACK_DCACHE);
        *D1_CHCR = DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS | DMA_START;
        sceGsSyncPath(0, 0);
    }

    *GIF_MODE = 4;
}

/*
================
RenderEngine_set_mode

Resets the graphics synthesizer for the chosen video standard, interlace setting and field or frame mode
================
*/
void RenderEngine_set_mode(int inter, int omode, int ffmode)
{
    RenderState *p = &rs;

    p->interlace = inter;
    p->omode = omode;
    p->fmode = ffmode;
    sceGsResetGraph(0, inter, omode, ffmode);
}

/*
================
RenderEngine_init_frame

Sets up both display buffers. In interlaced field mode they share the same starting address.
================
*/
void RenderEngine_init_frame(int fmt, int width, int height, int address, int offs_x, int offs_y)
{
    RenderState *p = &rs;

    p->FBuffFmt = fmt;
    p->FBuffWidth = width;
    p->FBuffHeight = height;
    p->FBuffAddr = address;
    p->FBuffOffsX = offs_x;
    p->FBuffOffsY = offs_y;

    sceGsSetDefDispEnv(&p->disp[0], fmt, width, height, 0, 0);
    sceGsSetDefDispEnv(&p->disp[1], fmt, width, height, 0, 0);

    {
        sceGsGParam *q = sceGsGetGParam();

        // The first and third halfwords hold sceGsInterMode and sceGsFFMode.
        if ((*(ULONG64 *) q & 0x0000FFFF0000FFFFUL) == (SCE_GS_INTERLACE | ((ULONG64) SCE_GS_FRAME << 32))
                || q->sceGsInterMode == SCE_GS_NOINTERLACE) {
            p->disp[1].dispfb.FBP += PS2GS_zbufaddr(fmt, width, height) / 2;
        }
    }
}

/*
================
RenderEngine_init_zbuff

Tells the renderer where the depth buffer is in video memory and how it stores depths
================
*/
void RenderEngine_init_zbuff(int fmt, int width, int height, int address)
{
    RenderState *p = &rs;

    p->ZBuffFmt = fmt;
    p->ZBuffWidth = width;
    p->ZBuffHeight = height;
    p->ZBuffAddr = address;
}

/*
================
RenderEngine_init_dbuff

Waits for vertical blank and resets the frame count, keeping track of whether the next field is odd or even
================
*/
void RenderEngine_init_dbuff(void)
{
    RenderState *p = &rs;

    p->odev = sceGsSyncV(0) == 0;
    p->frame = 0;
}

/*
================
RenderEngine_clear

Queues a screen clear to color at depth z. It clears both buffers regardless of flags.
================
*/
void RenderEngine_clear(DWORD flags, DWORD color, float z)
{
    RenderState *prs = &rs;
    int num_sprites;
    int iz;
    ULONG64 *tags;
    ULONG64 *q;
    int num_regs;    // our name

    RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
    RenderEngine_set_state(RS_ZENABLE, FALSE);
    RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
    RenderEngine_set_state(RS_DITHERENABLE, FALSE);
    RenderEngine_set_state(RS_ALPHABLENDENABLE, FALSE);
    RenderEngine_set_state(RS_FOGENABLE, FALSE);

    num_sprites = (prs->FBuffWidth + 63) / 64;

    num_regs = GetGSRegListUpdateCount(prs);
    tags = get_packet(num_sprites * 4 + num_regs + 6);
    q = UNCACHED(tags);

    if (prs->bNeedUpdateGS) {
        q = FlushGSRegs(q, prs, FALSE);
    }
    *q = DMA_TAG_END | ((num_sprites * 2 + 2) * 2 + 1);
    q += 2;

    *q++ = SCE_GIF_SET_TAG(num_sprites * 2 + 2, 1, 1, 4, 0, 2);
    *q++ = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);

    switch (prs->ZBuffFmt) {
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        iz = z * 0xFFFF;
        break;
    case SCE_GS_PSMZ24:
        iz = z * 0xFFFFFF;
        break;
    case SCE_GS_PSMZ32:
    default:
        iz = z * 0xFFFFFFFF;
        break;
    }

    // Pack the RGBAQ and top/bottom XYZ2 quadwords with 128-bit MMI instructions, stepping across 64-pixel strips.
    __asm__ __volatile__(
            "addiu $4, $0, 0x800\n"
            "srl $2, %1, 1\n"
            "srl $3, %2, 1\n"
            "subu $2, $4, $2\n"
            "subu $3, $4, $3\n"
            "addu $4, $3, %2\n"
            "sll $2, $2, 4\n"
            "sll $3, $3, 4\n"
            "sll $4, $4, 4\n"
            "pextlw $3, $3, $2\n"
            "pextlw $4, $4, $2\n"
            "pextlb $5, $0, %3\n"
            "pcpyld $3, %4, $3\n"
            "pextlh $5, $0, $5\n"
            "pcpyld $4, %4, $4\n"
            "1:\n"
            "addiu %0, %0, -1\n"
            "sq $5, 0(%5)\n"
            "sq $4, 0x10(%5)\n"
            "sq $5, 0x20(%5)\n"
            "sq $3, 0x30(%5)\n"
            "daddiu $4, $4, 0x400\n"
            "daddiu $3, $3, 0x400\n"
            ".set noreorder\n"
            "bgtz %0, 1b\n"
            "addiu %5, %5, 0x40\n"
            ".set reorder"
            : : "r"(num_sprites + 1), "r"(prs->FBuffWidth), "r"(prs->FBuffHeight), "r"(color), "r"(iz), "r"(q)
            : "$2", "$3", "$4", "$5");

    add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, tags);

    RenderEngine_set_state(RS_ZFUNC, SCE_GS_ZGEQUAL);
    RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
    RenderEngine_set_state(RS_ZENABLE, TRUE);
    if (prs->FBuffFmt & SCE_GS_PSMCT16) {
        RenderEngine_set_state(RS_DITHERENABLE, TRUE);
    }
}

/*
================
RenderEngine_begin

Starts a new frame with empty vertex and index buffers and no texture selected
================
*/
void RenderEngine_begin(void)
{
    RenderState *p = &rs;

    p->tmap = NULL;
    p->RegSetID = 0;
    p->iTop = p->vTop = 0;
    p->iTopPrev = p->vTopPrev = 0xFFFF;
    p->iNeedWaitPrevExecution = p->vNeedWaitPrevExecution = p->bNeedUpdateGS = 0;

    // These go to the GS again with the first draw
    p->update |= (1 << GSR_CLAMP) | (1 << GSR_ALPHA) | (1 << GSR_TEST);

    p->LightUpdate = p->LightFlush = FALSE;
    p->LightFlagLast = 0xFFFFFFFF;

    p->g_transparency = 0.0f;
    p->zbias = 0;

    sceGsSyncPath(0, 0);
}

/*
================
RenderEngine_end

Waits for the frame's transfers to vector unit 1 and the graphics interface to finish before resetting the DMA queue
================
*/
void RenderEngine_end(void)
{
    int i;
    int n = (1 << SCE_DMA_VIF1) | (1 << SCE_DMA_GIF);

    do {
        for (i = 0; i < 10; i++) {
            if (((n >> i) & 1) == 0) {
                continue;
            }
            if (is_dma_busy(i)) {
                continue;
            }
            n &= ~(1 << i);
        }
    } while (n);
    reset_dma_queue();

    sceGsSyncPath(0, 0);
}

/*
================
RenderEngine_flip

Displays the finished frame and sets up the other buffer for drawing. It shifts the drawing area down half a line on alternate fields.
================
*/
void RenderEngine_flip(void)
{
    RenderState *prs = &rs;
    ULONG64 *tags;
    ULONG64 *q;
    int n;
    int fbp;
    int ox;
    int oy;

    PS2GS_PutDispEnv(&prs->disp[prs->frame & 1]);

    fbp = prs->FBuffAddr >> 11;
    if (!(prs->frame & 1)) {
        fbp += PS2GS_zbufaddr(prs->FBuffFmt, prs->FBuffWidth, prs->FBuffHeight) / 2;
    }

    ox = (2048 - prs->FBuffWidth / 2) * 16;
    oy = (2048 - prs->FBuffHeight / 2) * 16;
    if (prs->odev) {
        oy += 8;
    }

    RenderEngine_set_state(RS_FRAME, fbp | (((ULONG64) prs->FBuffWidth >> 6) << 16) | ((ULONG64) prs->FBuffFmt << 24));
    RenderEngine_set_state(RS_ZBUF, SCE_GS_SET_ZBUF((ULONG64) prs->ZBuffAddr >> 5, prs->ZBuffFmt & 0xF, prs->zwrite ? 0 : 1));
    RenderEngine_set_state(RS_XYOFFSET, SCE_GS_SET_XYOFFSET(ox, oy));
    RenderEngine_set_state(RS_SCISSOR, ((ULONG64) (prs->FBuffWidth - 1) << 16) | ((ULONG64) (prs->FBuffHeight - 1) << 48));
    RenderEngine_set_state(RS_PRMODECONT, 1);
    RenderEngine_set_state(RS_COLORCLAMP, TRUE);
    RenderEngine_set_state(RS_DITHERENABLE, FALSE);

    RenderEngine_set_state(RS_SHADEMODE, 2);
    RenderEngine_set_state(RS_PRIMTYPE, 5);
    RenderEngine_set_state(RS_ZENABLE, TRUE);
    RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
    RenderEngine_set_state(RS_ZFUNC, SCE_GS_ZGEQUAL);
    RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
    RenderEngine_set_state(RS_LIGHTING, TRUE);
    RenderEngine_set_state(RS_CULLMODE, 3);

    prs->odev = (*GS_CSR >> 13) & 1;

    if ((n = GetGSRegListUpdateCount(prs)) > 0) {
        tags = get_packet(n);
        q = UNCACHED(tags);
        if (prs->bNeedUpdateGS) {
            FlushGSRegs(q, prs, TRUE);
        }
        add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, tags);
    }
    prs->frame++;
}

RenderStatePointer pTable0[] = {
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_TEXTUREPERSPECTIVE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(zenable), RSP_BYTE, 0, 0 },    // RS_ZENABLE
    { RS_OFFSET(fillmode), RSP_BYTE, 0, 0 },    // RS_FILLMODE
    { RS_OFFSET(shademode), RSP_BYTE, 0, 0 },    // RS_SHADEMODE
    { 0, RSP_NONE, 0, 0 },    // RS_LINEPATTERN
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(zwrite), RSP_BYTE, 0, 0 },    // RS_ZWRITEENABLE
    { GSR_TEST, RSP_FIELD, 0, 1 },    // RS_ALPHATESTENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_LASTPIXEL
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(srcblend), RSP_BYTE, 0, 0 },    // RS_SRCBLEND
    { RS_OFFSET(destblend), RSP_BYTE, 0, 0 },    // RS_DESTBLEND
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(cullmode), RSP_BYTE, 0, 0 },    // RS_CULLMODE
    { RS_OFFSET(zfunc), RSP_BYTE, 0, 0 },    // RS_ZFUNC
    { GSR_TEST, RSP_FIELD, 4, 0xFF },    // RS_ALPHAREF
    { GSR_TEST, RSP_FIELD, 1, 7 },    // RS_ALPHAFUNC
    { GSR_DTHE, RSP_FIELD, 0, 1 },    // RS_DITHERENABLE
    { GSR_PRIM, RSP_FIELD, 6, 1 },    // RS_ALPHABLENDENABLE
    { RS_OFFSET(fogenable), RSP_BYTE, 0, 0 },    // RS_FOGENABLE
    { RS_OFFSET(specularenable), RSP_BYTE, 0, 0 },    // RS_SPECULARENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_ZVISIBLE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { GSR_FOGCOL, RSP_FIELD, 0, 0xFFFFFF },    // RS_FOGCOLOR
    { 0, RSP_NONE, 0, 0 },    // RS_FOGTABLEMODE
    { RS_OFFSET(fog_start), RSP_DWORD, 0, 0 },    // RS_FOGSTART
    { RS_OFFSET(fog_end), RSP_DWORD, 0, 0 },    // RS_FOGEND
    { RS_OFFSET(fog_density), RSP_DWORD, 0, 0 },    // RS_FOGDENSITY
    { 0, RSP_NONE, 0, 0 },
    { GSR_PRIM, RSP_FIELD, 7, 1 },    // RS_EDGEANTIALIAS
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(zbias), RSP_BYTE, 0, 0 },    // RS_ZBIAS
    { 0, RSP_NONE, 0, 0 },    // RS_RANGEFOGENABLE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILFAIL
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILZFAIL
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILPASS
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILFUNC
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILREF
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILMASK
    { 0, RSP_NONE, 0, 0 },    // RS_STENCILWRITEMASK
    { 0, RSP_NONE, 0, 0 }     // RS_TEXTUREFACTOR
};

RenderStatePointer pTable1[] = {
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP0
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP1
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP2
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP3
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP4
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP5
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP6
    { 0, RSP_NONE, 0, 0 },    // RS_WRAP7
    { RS_OFFSET(clipping), RSP_BYTE, 0, 0 },    // RS_CLIPPING
    { RS_OFFSET(lighting), RSP_BYTE, 0, 0 },    // RS_LIGHTING
    { 0, RSP_NONE, 0, 0 },
    { RS_OFFSET(dwAmbient), RSP_DWORD, 0, 0 },    // RS_AMBIENT
    { 0, RSP_NONE, 0, 0 },    // RS_FOGVERTEXMODE
    { 0, RSP_NONE, 0, 0 },    // RS_COLORVERTEX
    { 0, RSP_NONE, 0, 0 },    // RS_LOCALVIEWER
    { 0, RSP_NONE, 0, 0 },    // RS_NORMALIZENORMALS
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_DIFFUSEMATERIALSOURCE
    { 0, RSP_NONE, 0, 0 },    // RS_SPECULARMATERIALSOURCE
    { 0, RSP_NONE, 0, 0 },    // RS_AMBIENTMATERIALSOURCE
    { 0, RSP_NONE, 0, 0 },    // RS_EMISSIVEMATERIALSOURCE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_VERTEXBLEND
    { 0, RSP_NONE, 0, 0 },    // RS_CLIPPLANEENABLE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSIZE
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSIZE_MIN
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSPRITEENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSCALEENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSCALE_A
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSCALE_B
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSCALE_C
    { 0, RSP_NONE, 0, 0 },    // RS_MULTISAMPLEANTIALIAS
    { 0, RSP_NONE, 0, 0 },    // RS_MULTISAMPLEMASK
    { 0, RSP_NONE, 0, 0 },    // RS_PATCHEDGESTYLE
    { 0, RSP_NONE, 0, 0 },    // RS_PATCHSEGMENTS
    { 0, RSP_NONE, 0, 0 },    // RS_DEBUGMONITORTOKEN
    { 0, RSP_NONE, 0, 0 },    // RS_POINTSIZE_MAX
    { 0, RSP_NONE, 0, 0 },    // RS_INDEXEDVERTEXBLENDENABLE
    { 0, RSP_NONE, 0, 0 },    // RS_COLORWRITEENABLE
    { 0, RSP_NONE, 0, 0 },
    { 0, RSP_NONE, 0, 0 },    // RS_TWEENFACTOR
    { 0, RSP_NONE, 0, 0 }     // RS_BLENDOP
};

RenderStatePointer pTableEx[] = {
    { GSR_TEST, RSP_FIELD, 12, 3 },    // RS_ALPHAFAILFUNC
    { GSR_TEST, RSP_FIELD, 14, 1 },    // RS_ALPHADTESTENABLE
    { GSR_TEST, RSP_FIELD, 15, 1 },    // RS_ALPHADTESTMODE
    // BUG: this ought to be RSP_BYTE. As a field without bits it never leads to the case RS_PRIMTYPE in RenderEngine_set_state(), which also
    // reads far
    // behind GsRegs
    { RS_OFFSET(primitive), RSP_FIELD, 0, 0 },    // RS_PRIMTYPE
    { GSR_TEXA, RSP_FIELD, 0, 0xFF },    // RS_TA0
    { GSR_TEXA, RSP_FIELD, 32, 0xFF },    // RS_TA1
    { GSR_TEXA, RSP_FIELD, 15, 1 },    // RS_ALPHAEXTENDMODE
    { GSR_ALPHA, RSP_REG, 0, 0 },    // RS_ALPHABLEND
    { GSR_CLAMP, RSP_REG, 0, 0 },    // RS_CLAMP
    { GSR_COLCLAMP, RSP_REG, 0, 0 },    // RS_COLORCLAMP
    { GSR_DIMX, RSP_REG, 0, 0 },    // RS_SETDIMX
    { GSR_FBA, RSP_REG, 0, 0 },    // RS_FBA
    { GSR_FOG, RSP_REG, 0, 0 },    // RS_FOG
    { GSR_FRAME, RSP_REG, 0, 0 },    // RS_FRAME
    { GSR_LABEL, RSP_REG, 0, 0 },    // RS_LABEL
    { GSR_MIPTBP1, RSP_REG, 0, 0 },    // RS_MIPTBP1
    { GSR_MIPTBP2, RSP_REG, 0, 0 },    // RS_MIPTBP2
    { GSR_PABE, RSP_REG, 0, 0 },    // RS_PABE
    { GSR_PRMODE, RSP_REG, 0, 0 },    // RS_PRMODE
    { GSR_PRMODECONT, RSP_REG, 0, 0 },    // RS_PRMODECONT
    { GSR_SCANMSK, RSP_REG, 0, 0 },    // RS_SCANMSK
    { GSR_SCISSOR, RSP_REG, 0, 0 },    // RS_SCISSOR
    { GSR_SIGNAL, RSP_REG, 0, 0 },    // RS_SIGNAL
    { GSR_TEST, RSP_REG, 0, 0 },    // RS_TEST
    { GSR_TEXA, RSP_REG, 0, 0 },    // RS_TEXA
    { GSR_XYOFFSET, RSP_REG, 0, 0 },    // RS_XYOFFSET
    { GSR_ZBUF, RSP_REG, 0, 0 },    // RS_ZBUF
    { GSR_BGCOLOR, RSP_PRIV, 0, 0xE0 },    // RS_BGCOLOR
    { GSR_CSR, RSP_PRIV, 0, 0x1000 },    // RS_CSR
    { GSR_DISPFB1, RSP_PRIV, 0, 0x70 },    // RS_DISPFB1
    { GSR_DISPFB2, RSP_PRIV, 0, 0x90 },    // RS_DISPFB2
    { GSR_DISPLAY1, RSP_PRIV, 0, 0x80 },    // RS_DISPLAY1
    { GSR_DISPLAY2, RSP_PRIV, 0, 0xA0 },    // RS_DISPLAY2
    { GSR_EXTBUF, RSP_PRIV, 0, 0xB0 },    // RS_EXTBUF
    { GSR_EXTDATA, RSP_PRIV, 0, 0xC0 },    // RS_EXTDATA
    { GSR_EXTWRITE, RSP_PRIV, 0, 0xD0 },    // RS_EXTWRITE
    { GSR_IMR, RSP_PRIV, 0, 0x1010 },    // RS_IMR
    { GSR_PMODE, RSP_PRIV, 0, 0 },    // RS_PMODE
    { GSR_SIGLBLID, RSP_PRIV, 0, 0x1080 },    // RS_SIGLBLID
    { GSR_SMODE2, RSP_PRIV, 0, 0x20 },    // RS_SMODE2
    { GSR_PRIM, RSP_REG, 0, 0 },    // RS_PRIM
    { GSR_BUSDIR, RSP_PRIV, 0, 0x1040 }     // RS_BUSDIR
};

static float cullmode_table[] = { 0.0f, -1.0f, 1.0f };

/*
================
RenderEngine_set_state

Changes a drawing setting and marks any registers that need sending to the graphics synthesizer. Display registers take effect at once.
Returns 0 on success, -1 for a number outside the state tables and -2 for an unused entry.
================
*/
INT32 RenderEngine_set_state(DWORD state, ULONG64 param)
{
    RenderStatePointer *p;

    if (state <= RS_TEXTUREFACTOR) {
        p = &pTable0[state];
    } else if (state >= RS_WRAP0 && state <= RS_BLENDOP) {
        p = &pTable1[state - RS_WRAP0];
    } else if (state >= RS_ALPHAFAILFUNC && state <= RS_BUSDIR) {
        p = &pTableEx[state - RS_ALPHAFAILFUNC];
    } else {
        return -1;
    }

    switch (p->type) {
    case RSP_NONE:
        return -2;

    case RSP_BYTE:
        if (((BYTE *) &rs)[p->offset] != param) {
            ((BYTE *) &rs)[p->offset] = param;
            goto changed;
        }
        break;

    case RSP_WORD:
        if (*(WORD *) ((BYTE *) &rs + p->offset) != param) {
            *(WORD *) ((BYTE *) &rs + p->offset) = param;
            goto changed;
        }
        break;

    case RSP_DWORD:
        if (*(DWORD *) ((BYTE *) &rs + p->offset) == param) {
            break;
        }
        *(DWORD *) ((BYTE *) &rs + p->offset) = param;

    changed:
        {
            ULONG64 *p = rs.pGsRegs;

            switch (state) {
            case RS_ZENABLE:
                if (param) {
                    p[GSR_TEST * 2] = (p[GSR_TEST * 2] & ~0x70000) | (0x10000 | (rs.zfunc << 17));
                } else {
                    // Leave the depth test on and let every pixel pass.
                    p[GSR_TEST * 2] = (p[GSR_TEST * 2] & ~0x70000) | 0x30000;
                }
                rs.update |= 1UL << GSR_TEST;
                break;
            case RS_PRIMTYPE:
                if (param >= 1 && param <= 7) {
                    p[GSR_PRIM * 2] = (p[GSR_PRIM * 2] & ~7) | (param - 1);
                }
                break;
            case RS_SHADEMODE:
                switch (param) {
                case 1:
                    p[GSR_PRIM * 2] &= ~PRIM_IIP;
                    break;
                case 2:
                    p[GSR_PRIM * 2] |= PRIM_IIP;
                    break;
                }
                break;
            case RS_ZWRITEENABLE:
                if (param) {
                    p[GSR_ZBUF * 2] &= ~(1UL << 32);
                } else {
                    p[GSR_ZBUF * 2] |= 1UL << 32;
                }
                rs.update |= 1UL << GSR_ZBUF;
                break;
            case RS_ZFUNC:
                p[GSR_TEST * 2] = (p[GSR_TEST * 2] & ~0x60000) | (param << 17);
                break;
            case RS_LIGHTING:
                rs.lighting = param;
                rs.LightUpdate = rs.LightFlags;
                rs.SimpleLightUpdate = rs.LightFlags & 7;
                break;
            case RS_AMBIENT:
                {
                    float t = 1.0f / 255.0f;

                    COLOR_SET(&rs.ambient, (param & 0xFF) * t, ((param >> 8) & 0xFF) * t, ((param >> 16) & 0xFF) * t, ((param >> 24) & 0xFF) * t);
                }
                break;
            case RS_FOGENABLE:
                if (!param) {
                    p[GSR_PRIM * 2] &= ~PRIM_FGE;
                } else {
                    p[GSR_PRIM * 2] |= PRIM_FGE;
                }
                break;
            case RS_FOGSTART:
            case RS_FOGEND:
                {
                    float f;
                    float n;
                    float d;

                    // The two distances travel through the state table as the bits of a float.
                    f = *(float *) &rs.fog_end;
                    n = *(float *) &rs.fog_start;
                    d = f - n;
                    if ((d = FABS(d)) > 0.0000001f) {
                        // The slope keeps the sign of the distance
                        rs.fog_b = 192.0f / (f - n);
                        rs.fog_a = f * rs.fog_b;
                    } else {
                        rs.fog_a = rs.fog_b = 0.0f;
                    }
                }
                break;
            case RS_ZBIAS:
                rs.m_view_screen.m22 = rs.zbias + rs.m_view_screen_33;
                rs.matrix_update |= 1 << 2;
                break;
            }
        }
        break;

    case RSP_FIELD:
        {
            ULONG64 d;

            d = rs.pGsRegs[p->offset * 2];
            param &= p->mask;
            if (((d >> p->shift) & p->mask) != param) {
                // The mask is only 32 bits, so replacing a field also clears the upper half of the old value.
                rs.pGsRegs[p->offset * 2] = (d & ~(p->mask << p->shift)) | (param << p->shift);
                rs.update |= 1UL << p->offset;
            }
        }
        break;
    case RSP_REG:
        if (rs.pGsRegs[p->offset * 2] != param) {
            rs.pGsRegs[p->offset * 2] = param;
            rs.update |= 1UL << p->offset;
        }
        break;
    case RSP_PRIV:
        {
            ULONG64 *q = (ULONG64 *) (0x12000000 | p->mask);

            *q = param;
        }
        break;
    }
    return 0;
}

/*
================
RenderEngine_get_state

Reads a drawing setting into pValue. Returns 0 on success, -1 for a number outside the state tables and -2 for an unused entry.
================
*/
INT32 RenderEngine_get_state(DWORD state, ULONG64 *pValue)
{
    RenderStatePointer *p;

    if (state <= RS_TEXTUREFACTOR) {
        p = &pTable0[state];
    } else if (state >= RS_WRAP0 && state <= RS_BLENDOP) {
        p = &pTable1[state - RS_WRAP0];
    } else if (state >= RS_ALPHAFAILFUNC && state <= RS_BUSDIR) {
        p = &pTableEx[state - RS_ALPHAFAILFUNC];
    } else {
        return -1;
    }

    switch (p->type) {
    case RSP_NONE:
        return -2;
    case RSP_BYTE:
        *pValue = ((BYTE *) &rs)[p->offset];
        break;
    // BUG: The table gives byte offsets. Scaling them again reads past rs for the fog distances and ambient colour.
    case RSP_WORD:
        *pValue = ((WORD *) &rs)[p->offset];
        break;
    case RSP_DWORD:
        *pValue = ((DWORD *) &rs)[p->offset];
        break;
    case RSP_FIELD:
        {
            ULONG64 d = rs.pGsRegs[p->offset * 2];

            *pValue = (d >> p->shift) & p->mask;
        }
        break;
    case RSP_REG:
        *pValue = rs.pGsRegs[p->offset * 2];
        break;
    case RSP_PRIV:
        *pValue = *(ULONG64 *) (0x12000000 | p->mask);
        break;
    }
    return 0;
}

/*
================
RenderEngine_set_material_container

Selects the collection that material numbers refer to
================
*/
void RenderEngine_set_material_container(MaterialContainer *p)
{
    rs.p_material = p;
}

/*
================
RenderEngine_set_texture_container

Selects the collection that texture numbers refer to
================
*/
void RenderEngine_set_texture_container(TextureContainer *p)
{
    rs.p_texture = p;
}

/*
================
RenderEngine_set_matrix

Sets one of the four transforms for the next draw. The renderer saves the screen depth scale so later bias changes do not add up.
================
*/
void RenderEngine_set_matrix(int which, matrix *m)
{
    matrix *mp = NULL;

    switch (which) {
    case 0:
        mp = &rs.m_local_world;
        break;
    case 1:
        mp = &rs.m_world_view;
        break;
    case 2:
        mp = &rs.m_view_screen;
        rs.m_view_screen_33 = m->m22;
        break;
    case 3:
        mp = &rs.m_view_clip;
        break;
    }

    *mp = *m;
    rs.matrix_update |= 1 << which;

    if (which == 2 && rs.zbias) {
        rs.m_view_screen.m22 = rs.zbias + rs.m_view_screen_33;
    }
}

/*
================
RenderEngine_get_matrix

Copies the selected transform into m. The caller must supply a number from 0 to 3. The screen transform includes any depth bias.
================
*/
void RenderEngine_get_matrix(int which, matrix *m)
{
    matrix *mp = NULL;

    switch (which) {
    case 0:
        mp = &rs.m_local_world;
        break;
    case 1:
        mp = &rs.m_world_view;
        break;
    case 2:
        mp = &rs.m_view_screen;
        break;
    case 3:
        mp = &rs.m_view_clip;
        break;
    }

    *m = *mp;
}

/*
================
GetLightRotated

Puts one of the six lights in camera coordinates for the next draw. Simple lighting also uses directional lights in slots 0 to 2.
================
*/
void GetLightRotated(int no)
{
    RenderState *prs = &rs;
    VU1LIGHT *p;

    p = &prs->light[no];
    if (p->Type == 1 || p->Type == 2) {
        vec4d v;

        v3d_transform(&v, &prs->LPosition[no], &prs->m_world_view);
        V3D_COPY3(&p->Position, &v);
    }
    if (p->Type == 2 || p->Type == 3) {
        vec4d v;

        v3d_rotate(&v, &prs->LDirection[no], &rs.m_world_view);
        V3D_COPY3(&p->Direction, &v);

        if (p->Type == 3) {
            p->Position.x = -v.x;
            p->Position.y = -v.y;
            p->Position.z = -v.z;
            if (no < 3) {
                VU1LIGHTSIMPLE *q = &prs->simple_light;

                q->Direction[0][no] = p->Position.x;
                q->Direction[1][no] = p->Position.y;
                q->Direction[2][no] = p->Position.z;
                COLOR_SET(&q->Diffuse[no], p->Diffuse.r, p->Diffuse.g, p->Diffuse.b, 0.0f);
                prs->SimpleLightUpdate |= 1 << no;
            }
        }
    }
    prs->LightUpdate |= 1 << no;
    prs->LightFlagLast &= ~(1 << no);
}

/*
================
RenderEngine_set_light

Copies light l into slot no and puts it in camera coordinates for the next draw.
Slots 0 to 2 also feed simple lighting when given a directional light.
================
*/
void RenderEngine_set_light(int no, LIGHT *l)
{
    RenderState *prs = &rs;
    VU1LIGHT *p;
    int enabled;
    int f = 1 << no;

    RenderEngine_remove_light(no);

    prs->LightFlags |= f;
    p = &prs->light[no];

    enabled = 1;
    switch (l->Type) {
    case 1:
        prs->LPosition[no] = l->Position;
        p->Ambient.r = l->Ambient.r;
        p->Ambient.g = l->Ambient.g;
        p->Ambient.b = l->Ambient.b;
        p->Diffuse.r = l->Diffuse.r;
        p->Diffuse.g = l->Diffuse.g;
        p->Diffuse.b = l->Diffuse.b;
        p->Specular.r = l->Specular.r;
        p->Specular.g = l->Specular.g;
        p->Specular.b = l->Specular.b;
        p->Range = l->Range;
        p->Falloff = l->Falloff;
        p->Attenuation0 = l->Attenuation0;
        p->Attenuation1 = l->Attenuation1;
        p->Attenuation2 = l->Attenuation2;
        p->flags = l->flags & 7;
        p->Type = 1;
        break;
    case 2:
        prs->LPosition[no] = l->Position;
        v3d_normalize2(&prs->LDirection[no], &l->Direction);
        p->Ambient.r = l->Ambient.r;
        p->Ambient.g = l->Ambient.g;
        p->Ambient.b = l->Ambient.b;
        p->Diffuse.r = l->Diffuse.r;
        p->Diffuse.g = l->Diffuse.g;
        p->Diffuse.b = l->Diffuse.b;
        p->Specular.r = l->Specular.r;
        p->Specular.g = l->Specular.g;
        p->Specular.b = l->Specular.b;
        p->Range = l->Range;
        p->Falloff = l->Falloff;
        p->Attenuation0 = l->Attenuation0;
        p->Attenuation1 = l->Attenuation1;
        p->Attenuation2 = l->Attenuation2;
        p->Theta = l->Theta;
        p->Phi = l->Phi;
        p->flags = l->flags & 7;
        p->Type = 2;
        break;
    case 3:
        v3d_normalize2(&prs->LDirection[no], &l->Direction);
        p->Ambient.r = l->Ambient.r;
        p->Ambient.g = l->Ambient.g;
        p->Ambient.b = l->Ambient.b;
        p->Diffuse.r = l->Diffuse.r;
        p->Diffuse.g = l->Diffuse.g;
        p->Diffuse.b = l->Diffuse.b;
        p->Specular.r = l->Specular.r;
        p->Specular.g = l->Specular.g;
        p->Specular.b = l->Specular.b;
        if (no < 3) {
            p->flags = l->flags & 5;
            enabled = p->flags != 0;
        } else {
            p->flags = l->flags;
        }
        p->Type = 3;
        break;
    }

    if (enabled) {
        prs->LightEnabled |= f;
    }
    GetLightRotated(no);
}

/*
================
RenderEngine_remove_light

Removes the light in slot no and clears its simple-lighting entry if it is in slots 0 to 2
================
*/
void RenderEngine_remove_light(int no)
{
    RenderState *prs = &rs;
    int f = 1 << no;

    if (prs->LightFlags & f) {
        prs->LightFlags &= ~f;
        prs->LightEnabled &= ~f;
        prs->LightUpdate |= f;

        if (no < 3) {
            VU1LIGHTSIMPLE *p = &prs->simple_light;

            p->Direction[0][no] = p->Direction[1][no] = p->Direction[2][no] = 0.0f;
            COLOR_SET(&p->Diffuse[no], 0.0f, 0.0f, 0.0f, 0.0f);
            prs->SimpleLightUpdate |= f;
        }
    }
}

/*
================
RenderEngine_remove_light_all

Removes every active light
================
*/
void RenderEngine_remove_light_all(void)
{
    RenderState *prs = &rs;
    int i;

    for (i = 0; i < 6; i++) {
        if (prs->LightFlags & (1 << i)) {
            RenderEngine_remove_light(i);
        }
    }
}

/*
================
RenderEngine_light_enable

Turns the light in slot index on or off
================
*/
void RenderEngine_light_enable(int index, BOOL enable)
{
    RenderState *prs = &rs;

    if (enable) {
        prs->LightEnabled |= 1 << index;
    } else {
        prs->LightEnabled &= ~(1 << index);
    }
}

/*
================
RenderEngine_update_lights

Updates every active light to the current camera transform
================
*/
void RenderEngine_update_lights(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (rs.LightFlags & (1 << i)) {
            GetLightRotated(i);
        }
    }
}

/*
================
RenderEngine_set_material

Selects material material_id for the next draw, updating its texture, blending, alpha test, shading and fog settings
================
*/
void RenderEngine_set_material(int material_id)
{
    MATERIAL *mp;
    RenderState *prs = &rs;
    TextureInfo *tp;
    BOOL zwrite_enable = TRUE;

    if (prs->current_material_id == material_id) {
        return;
    }
    mp = MTRL_get_material(prs->p_material, material_id);
    if (mp) {
        int zbias = 0;
        ULONG64 *p = prs->pGsRegs;

        prs->current_material_id = material_id;
        prs->update_material = TRUE;

        // Copies the four colours and the power. Flags comes along with TmapId behind it, as one word
        __asm__ __volatile__(
                "lq $8, 0(%1)\n"
                "lq $9, 0x10(%1)\n"
                "lq $10, 0x20(%1)\n"
                "lq $11, 0x30(%1)\n"
                "sq $8, 0(%0)\n"
                "sq $9, 0x10(%0)\n"
                "sq $10, 0x20(%0)\n"
                "sq $11, 0x30(%0)\n"
                "lw $8, 0x40(%1)\n"
                "lw $9, 0x48(%1)\n"
                "sw $8, 0x40(%0)\n"
                "sw $9, 0x44(%0)" : : "r"(&prs->material), "r"(mp) : "$8", "$9", "$10", "$11");

        if (mp->Flags & 0x60) {
            tp = TEX_restore(prs->p_texture, mp->TmapId);
            if (tp != prs->tmap) {
                p[GSR_TEX0 * 2] = tp->tex0;
                p[GSR_TEX1 * 2] = tp->tex1;
                prs->update |= (1 << GSR_TEXFLUSH) | (1 << GSR_TEX0) | (1 << GSR_TEX1);
                prs->tmap = tp;
            }
            p[GSR_PRIM * 2] |= PRIM_TME;

            if (mp->Flags & 0x40) {
                zbias = 4;
                p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(2, 0, 2, 1, mp->Da);
                p[GSR_PRIM * 2] |= PRIM_ABE;
                zwrite_enable = FALSE;
                prs->update |= 1 << GSR_ALPHA;
            } else if (prs->g_transparency > 0.0f) {
                DWORD Da;

                if (mp->Flags & 0x10) {
                    Da = (int) ((1.0f - prs->g_transparency) * (1.0f - mp->Translucency) * 128.0f);
                } else {
                    Da = (int) ((1.0f - prs->g_transparency) * 128.0f);
                }
                p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(0, 1, 2, 1, Da & 0xFF);
                p[GSR_PRIM * 2] |= PRIM_ABE;
                prs->update |= 1 << GSR_ALPHA;
            } else if (mp->Flags & 0x10) {
                p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(0, 1, 2, 1, mp->Da);
                p[GSR_PRIM * 2] |= PRIM_ABE;
                prs->update |= 1 << GSR_ALPHA;
            } else {
                p[GSR_PRIM * 2] &= ~PRIM_ABE;
            }

            if (mp->Flags & 0x400) {
                RenderEngine_set_state(RS_ALPHATESTENABLE, TRUE);
                RenderEngine_set_state(RS_ALPHAREF, 0);
                RenderEngine_set_state(RS_ALPHAFUNC, 6);
            } else {
                RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
            }

            {
                int t;
                int c = prs->tex_clamp;

                if (mp->Flags & 0x4000) {
                    t = 1;
                } else {
                    t = 0;
                }
                if ((c ^ t) & 3) {
                    c = (c & 0xFC) | t;
                }
                t = (mp->Flags & 0x8000) >> 13;
                if ((c ^ t) & 0xC) {
                    c = (c & ~0xC) | t;
                }
                if (c != prs->tex_clamp) {
                    prs->tex_clamp = c;
                    p[GSR_CLAMP * 2] = (p[GSR_CLAMP * 2] & ~0xF) | c;
                    prs->update |= 1 << GSR_CLAMP;
                }
            }
            prs->material.cmul = 127.0f;
        } else {
            prs->tmap = NULL;
            p[GSR_PRIM * 2] &= ~PRIM_TME;
            if (prs->g_transparency > 0.0f) {
                DWORD Da;

                if (mp->Flags & 0x10) {
                    Da = (int) ((1.0f - prs->g_transparency) * (1.0f - mp->Translucency) * 128.0f);
                } else {
                    Da = (int) ((1.0f - prs->g_transparency) * 128.0f);
                }
                p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(0, 1, 2, 1, Da & 0xFF);
                p[GSR_PRIM * 2] |= PRIM_ABE;
                prs->update |= 1 << GSR_ALPHA;
            } else if (mp->Flags & 0x10) {
                p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(0, 1, 2, 1, mp->Da);
                p[GSR_PRIM * 2] |= PRIM_ABE;
                prs->update |= 1 << GSR_ALPHA;
            } else {
                p[GSR_PRIM * 2] &= ~PRIM_ABE;
            }
            prs->material.cmul = 255.0f;
        }

        if (prs->zenable) {
            RenderEngine_set_state(RS_ZWRITEENABLE, zwrite_enable);
        }
        RenderEngine_set_state(RS_SHADEMODE, (mp->Flags & 0x100) ? 2 : 1);

        if (zbias != rs.zbias) {
            RenderEngine_set_state(RS_ZBIAS, zbias);
        }
    }

    if (prs->fogenable) {
        prs->material.f |= 0x4000;
        prs->vu1Aux1 = *(DWORD *) &prs->fog_a;
        prs->vu1Aux2 = *(DWORD *) &prs->fog_b;
        prs->GifRegs0 = prs->GifRegs1 = VERTEX_REGS_FOG;
    } else {
        prs->vu1Aux1 = prs->vu1Aux2 = 0;
        prs->GifRegs0 = prs->GifRegs1 = VERTEX_REGS;
    }

    prs->material.a.a = cullmode_table[rs.cullmode - 1];
    prs->material._8000 = 0x8000;
    prs->vu1Vtype = 2;
    prs->GifTag0 = SCE_GIF_SET_TAG(1, 1, 1, prs->pGsRegs[2], 0, 3);
    prs->GifTag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 3);
}

/*
================
RenderEngine_set_texture

Binds texture texture_id for drawing, or turns texturing off when texture_id is negative
================
*/
void RenderEngine_set_texture(int texture_id)
{
    TextureInfo *tp;
    RenderState *prs = &rs;
    ULONG64 *p = prs->pGsRegs;

    if (texture_id >= 0) {
        tp = TEX_restore(prs->p_texture, texture_id);
        if (tp != prs->tmap) {
            p[GSR_TEX0 * 2] = tp->tex0;
            p[GSR_TEX1 * 2] = tp->tex1;
            prs->update |= (1 << GSR_TEXFLUSH) | (1 << GSR_TEX0) | (1 << GSR_TEX1);
            prs->tmap = tp;
        }
        p[GSR_PRIM * 2] |= PRIM_TME;
    } else {
        prs->tmap = NULL;
        p[GSR_PRIM * 2] &= ~PRIM_TME;
    }
}

/*
================
RenderEngine_set_global_transparency

Sets the global transparency factor blended with materials on later draws
================
*/
void RenderEngine_set_global_transparency(float transparency)
{
    rs.g_transparency = transparency;
}

/*
================
RenderEngine_get_global_transparency

Returns the current global transparency factor. The parameter is unused.
================
*/
float RenderEngine_get_global_transparency(float transparency)
{
    return rs.g_transparency;
}

/*
================
RenderEngine_flush

Appends DMA packets to p for any matrices, material settings and lights that have changed since the last draw.
Returns the pointer past the written packets.
================
*/
void *RenderEngine_flush(ULONG64 *p)
{
    RenderState *prs = &rs;
    int i;
    int j;

    if (prs->matrix_update) {
        if (prs->matrix_update & 3) {
            m4_multiply(&prs->m_local_view, &prs->m_local_world, &prs->m_world_view);
            prs->matrix_update |= 0x10;
        }
        p = VIF1_dma_simple_cnt(p, 0, &prs->m_local_view, 12, 0);
        prs->matrix_update = 0;
    }

    if (prs->update_material) {
        prs->update_material = FALSE;
        p = VIF1_dma_simple_cnt(p, 12, &prs->material, 9, 0);
    }

    if (prs->SimpleLightUpdate) {
        prs->SimpleLightUpdate = 0;
        p = VIF1_dma_simple_cnt(p, 21, &prs->simple_light, 6, 1);
    }

    if (prs->LightFlush) {
        int k = 0;

        j = prs->LightFlags & prs->LightEnabled;
        for (i = 0; i < 6; i++) {
            if ((j >> i) & 1) {
                p = VIF1_dma_simple_cnt(p, k * 6 + 27, &prs->light[i], 6, 1);
                k++;
            }
        }
    }

    prs->LightFlush = FALSE;
    return p;
}

/*
================
FlushGSRegs

Writes a DMA packet at p for all dirty graphics synthesizer registers in prs and clears the update mask.
Ends the DMA chain when bEnd is set, and returns the pointer past the packet.
================
*/
void *FlushGSRegs(ULONG64 *p, RenderState *prs, BOOL bEnd)
{
    if (prs->update) {
        REGSET *q = (REGSET *) prs->pGsRegs;
        int i;
        int j = 0;

        for (i = 0; i < 42; i++) {
            if ((1L << i) & prs->update) {
                j++;
            }
        }

        if (j > 0) {
            *p = (j + 1) | (bEnd ? DMA_TAG_END : DMA_TAG_CNT);
            ((UINT32 *) p)[2] = 0;
            ((UINT32 *) p)[3] = SCE_VIF1_SET_DIRECT(j + 1, 0);
            p += 2;
            *p++ = SCE_GIF_SET_TAG(j, 1, 0, 0, 0, 1);
            *p++ = SCE_GIF_PACKED_AD;
            for (i = 0; i < 42; i++, q++) {
                if ((1L << i) & prs->update) {
                    *p++ = q->value;
                    *p++ = q->r[0];
                }
            }
        }
        prs->update = 0;
    }
    return p;
}

/*
================
GetGSRegListUpdateCount

Returns how many quadwords are needed to send the dirty graphics synthesizer registers in prs, and sets bNeedUpdateGS if any are dirty
================
*/
int GetGSRegListUpdateCount(RenderState *prs)
{
    int num_packets = 0;

    prs->bNeedUpdateGS = 0;
    if (prs->update) {
        int i;
        int j = 0;

        for (i = 0; i < 42; i++) {
            if ((1L << i) & prs->update) {
                j++;
            }
        }
        if (j > 0) {
            num_packets += 2;
            num_packets += j;
            prs->bNeedUpdateGS = 1;
        }
    }
    return num_packets;
}

/*
================
calc_tag_size

Counts the DMA packet quadwords needed for pending matrices, lights, graphics synthesizer registers, material settings and num_vects vertices.
Updates active light state as a side effect.
================
*/
int calc_tag_size(int num_vects)
{
    RenderState *prs = &rs;
    int i;
    int f;
    int num_packets = 0;

    if (prs->matrix_update) {
        num_packets += 13;
    }
    if (prs->matrix_update & 2) {
        RenderEngine_update_lights();
    }
    if (prs->SimpleLightUpdate) {
        num_packets += 7;
    }

    if (prs->LightUpdate) {
        if (!prs->lighting) {
            f = 0;
        } else {
            f = prs->LightFlags & prs->LightEnabled;
        }
        if (f != prs->LightFlagLast) {
            int k = 0;

            prs->LightFlagLast = f;
            if (f) {
                for (i = 0; i < 6; i++) {
                    k += (f >> i) & 1;
                }
                if (k > 0) {
                    num_packets += k * 7;
                    prs->LightFlush = TRUE;
                }
            }
            prs->NumLightActive = k;
        }
        prs->LightUpdate = 0;
    }

    num_packets += GetGSRegListUpdateCount(prs);
    if (prs->update_material) {
        num_packets += 10;
    }
    if (num_vects > 0) {
        num_packets += (num_vects + 254) / 255;
    }
    return num_packets;
}

/*
================
SendVertexToVU1

Appends VIF1 DMA reference tags at q to upload num_vects vectors from p to VU1 memory starting at vumem, ending the chain on the last chunk.
Returns the pointer past the written tags.
================
*/
void *SendVertexToVU1(ULONG64 *q, int vumem, vec4d *p, int num_vects)
{
    int n;
    int wait = 0;

    while (num_vects > 0) {
        if (num_vects > 255) {
            q = VIF1_dma_simple_ref(q, vumem, p, 255, wait);
            n = 255;
        } else {
            q = VIF1_dma_simple_refe(q, vumem, p, num_vects & 0xFF, wait);
            n = num_vects;
        }
        num_vects -= n;
        vumem += n;
        p += n;
        wait = 0;
    }
    return q;
}

/*
================
SendVertexToVU1withMPGInit

Appends VIF1 DMA tags at q to upload num_vects vectors from p to VU1 memory at vumem, start VU1 program vuprog and flush any dirty GS registers.
Ends the DMA chain when bEnd is set, and returns the pointer past the written tags.
================
*/
void *SendVertexToVU1withMPGInit(ULONG64 *q, int vumem, vec4d *p, int num_vects, DWORD vuprog, BOOL bEnd)
{
    int n;
    int wait;
    int top;

    top = vumem;
    wait = rs.vNeedWaitPrevExecution;
    while (num_vects > 0) {
        if (num_vects > 255) {
            n = 255;
        } else {
            n = num_vects;
        }
        q = VIF1_dma_simple_ref(q, vumem, p, n & 0xFF, wait);
        num_vects -= n;
        vumem += n;
        p += n;
        wait = 0;
    }

    if (rs.bNeedUpdateGS) {
        *q = DMA_TAG_CNT;
        ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(top, 0);
        ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF(vuprog, 0);
        q = FlushGSRegs(q + 2, &rs, bEnd);
    } else {
        *q = bEnd ? DMA_TAG_END : DMA_TAG_CNT;
        ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(top, 0);
        ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF(vuprog, 0);
        q += 2;
    }
    return q;
}

/*
================
GetVertexMem

Allocates size quadwords from the VU1 vertex ring buffer in p and returns their starting VU1 address.
Wraps to the start of the buffer when full and sets vNeedWaitPrevExecution if the previous draw may still be reading that range.
================
*/
int GetVertexMem(RenderState *p, int size)
{
    int top;
    int next;

    top = p->vTop;
    next = top + size;
    p->vNeedWaitPrevExecution = 0;
    if (next > 768) {
        next = size;
        top = 0;
        if (next > p->vTopPrev) {
            p->vNeedWaitPrevExecution = 1;
        }
    }
    p->vTopPrev = top;
    p->vTop = next;
    return top + 256;
}

/*
================
GetIndexMem

Allocates size index quadwords (2 * size VU1 quadwords) from the VU1 index ring buffer in p and returns their starting VU1 address.
Wraps to the start of the buffer when full and sets iNeedWaitPrevExecution if the previous draw may still be reading that range.
================
*/
int GetIndexMem(RenderState *p, int size)
{
    int top;
    int next;

    size <<= 1;
    top = p->iTop;
    next = top + size;
    p->iNeedWaitPrevExecution = 0;
    if (next > 64) {
        next = size;
        top = 0;
        if (next > p->iTopPrev) {
            p->iNeedWaitPrevExecution = 1;
        }
    }
    p->iTopPrev = top;
    p->iTop = next;
    return top + 192;
}

/*
================
RenderSubModel

Uploads the vertices and triangle-strip index lists of submodel p to VU1 and queues the DMA packets to draw it
================
*/
void RenderSubModel(SubModel *p)
{
    int i;
    int j;
    int num_faces;
    ULONG64 *tags;
    ULONG64 *q;
    WORD *t;
    RenderState *prs = &rs;
    int tag_size;    // our name

    RenderEngine_set_material(p->material);

    tag_size = calc_tag_size(p->num_verts * 2);
    tags = get_packet(tag_size + 1);
    q = UNCACHED(tags);
    q = RenderEngine_flush(q);

    SendVertexToVU1withMPGInit(q, GetVertexMem(prs, p->num_verts * 2), (vec4d *) (p + 1), p->num_verts * 2, (UINT32) VU1draw_init >> 3, TRUE);
    add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);

    prs->iTop = 0;
    prs->iTopPrev = 0xFFFF;

    t = (WORD *) ((BYTE *) p + (sizeof(SubModel) + p->num_verts * sizeof(ModelVertex)));
    num_faces = p->num_faces;

    for (i = 0; i < num_faces; i++) {
        DWORD base;
        DWORD n;

        n = (*t + 8) / 8;
        base = GetIndexMem(prs, n);

        tags = get_packet(n + 2);
        q = UNCACHED(tags);

        *q = n | DMA_TAG_CNT;
        ((UINT32 *) q)[2] = prs->iNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
        ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(base, n * 2, UNPACK_V4_16, 0);

        q += 2;
        for (j = 0; j < *t + 1; j += 4, q++) {
            COPY_4WORDS(q, &t[j]);
        }
        if (j & 4) {
            *q++ = 0;
        }
        t += *t + 1;

        *q++ = DMA_TAG_END;
        ((UINT32 *) q)[0] = SCE_VIF1_SET_ITOP(base, 0);
        ((UINT32 *) q)[1] = SCE_VIF1_SET_MSCAL((UINT32) VU1draw_strip >> 3, 0);

        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
    }
}

/*
================
RenderFigureSubModel

Uploads the deformed vertex buffer v and the index lists of submodel p to VU1 and queues the DMA packets to draw it.
The figure pointer fp is unused.
================
*/
void RenderFigureSubModel(Figure *fp, SubModel *p, void *v)
{
    int i;
    int j;
    int num_faces;
    ULONG64 *tags;
    ULONG64 *q;
    WORD *t;
    DWORD *w;
    RenderState *prs = &rs;
    int tag_size;    // our name

    RenderEngine_set_material(p->material);

    tag_size = calc_tag_size(p->num_verts * 2);
    tags = get_packet(tag_size + 1);
    q = UNCACHED(tags);
    q = RenderEngine_flush(q);

    SendVertexToVU1withMPGInit(q, GetVertexMem(prs, p->num_verts * 2), v, p->num_verts * 2, (UINT32) VU1draw_init >> 3, TRUE);
    add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);

    prs->iTop = 0;
    prs->iTopPrev = 0xFFFF;

    w = (DWORD *) ((BYTE *) p + (sizeof(SubModel) + p->num_verts * sizeof(ModelVertex)));
    t = (WORD *) ((BYTE *) w + p->weight_size);
    num_faces = p->num_faces;

    for (i = 0; i < num_faces; i++) {
        DWORD base;
        DWORD n;

        n = (*t + 8) / 8;
        base = GetIndexMem(prs, n);

        tags = get_packet(n + 2);
        q = UNCACHED(tags);

        *q = n | DMA_TAG_CNT;
        ((UINT32 *) q)[2] = prs->iNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
        ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(base, n * 2, UNPACK_V4_16, 0);

        q += 2;
        for (j = 0; j < *t + 1; j += 4, q++) {
            COPY_4WORDS(q, &t[j]);
        }
        if (j & 4) {
            *q++ = 0;
        }
        t += *t + 1;

        *q++ = DMA_TAG_END;
        ((UINT32 *) q)[0] = SCE_VIF1_SET_ITOP(base, 0);
        ((UINT32 *) q)[1] = SCE_VIF1_SET_MSCAL((UINT32) VU1draw_strip >> 3, 0);

        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
    }
}

/*
================
VIF1_dma_simple

Queues a single VIF1 DMA transfer of size quadwords from address to VU1 memory at vu1mem.
Inserts a VIF1 flush before unpacking when wait is nonzero.
================
*/
void VIF1_dma_simple(DWORD vu1mem, void *address, int size, int wait)
{
    ULONG64 *tags;
    ULONG64 *q;
    BOOL spr;

    tags = get_packet(1);
    q = UNCACHED(tags);

    spr = (UINT32) address >= SCRATCHPAD;
    *q = size | ((ULONG64) (UINT32) address << 32) | ((ULONG64) spr << 63);
    ((UINT32 *) q)[2] = wait ? SCE_VIF1_SET_FLUSH(0) : 0;
    ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(vu1mem, size, UNPACK_V4_32, 0);

    add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
}

/*
================
isvu0_busy

Returns nonzero if vector unit 0 is currently running
================
*/
BOOL isvu0_busy(void)
{
    int ret;

    __asm__ __volatile__("cfc2 %0, $vi29" : "=r"(ret));
    return ret & 1;
}

/*
================
isvu1_busy

Returns nonzero if vector unit 1 is currently running
================
*/
BOOL isvu1_busy(void)
{
    int ret;

    __asm__ __volatile__("cfc2 %0, $vi29" : "=r"(ret));
    return (ret >> 8) & 1;
}

/*
================
VIF1_dma_simple_cnt

Appends a VIF1 CNT DMA packet at q copying size quadwords from address into the packet to unpack at vu1mem, flushing first when wait is nonzero.
Returns the pointer past the written packet.
================
*/
void *VIF1_dma_simple_cnt(ULONG64 *q, DWORD vu1mem, void *address, int size, int wait)
{
    ULONG64 *data = address;
    int i;

    *q = size | DMA_TAG_CNT;
    ((UINT32 *) q)[2] = wait ? SCE_VIF1_SET_FLUSH(0) : 0;
    ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(vu1mem, size, UNPACK_V4_32, 0);

    q += 2;
    for (i = 0; i < size; i++) {
        *q++ = data[i * 2];
        *q++ = data[i * 2 + 1];
    }
    return q;
}

/*
================
VIF1_dma_simple_ref

Appends a VIF1 REF DMA tag at q referencing size quadwords at address to unpack at vu1mem, flushing first when wait is nonzero.
Returns the pointer past the written tag.
================
*/
void *VIF1_dma_simple_ref(ULONG64 *q, DWORD vu1mem, void *address, int size, int wait)
{
    BOOL spr;

    spr = (UINT32) address >= SCRATCHPAD;
    *q = size | DMA_TAG_REF | ((ULONG64) (UINT32) address << 32) | ((ULONG64) spr << 63);
    ((UINT32 *) q)[2] = wait ? SCE_VIF1_SET_FLUSH(0) : 0;
    ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(vu1mem, size, UNPACK_V4_32, 0);
    return q + 2;
}

/*
================
VIF1_dma_simple_refe

Appends a VIF1 REFE DMA tag at q referencing size quadwords at address to unpack at vu1mem, flushing first when wait is nonzero, and ends the chain.
Returns the pointer past the written tag.
================
*/
void *VIF1_dma_simple_refe(ULONG64 *q, DWORD vu1mem, void *address, int size, int wait)
{
    BOOL spr;

    spr = (UINT32) address >= SCRATCHPAD;
    *q = size | ((ULONG64) (UINT32) address << 32) | ((ULONG64) spr << 63);
    ((UINT32 *) q)[2] = wait ? SCE_VIF1_SET_FLUSH(0) : 0;
    ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(vu1mem, size, UNPACK_V4_32, 0);
    return q + 2;
}

/*
================
RenderEngine_set_particle_material

Configures additive blending, texture clamping, flat shading and the VU1 sprite GIF tag to draw num_particle point sprites
================
*/
void RenderEngine_set_particle_material(int num_particle)
{
    RenderState *prs = &rs;
    ULONG64 *p = prs->pGsRegs;

    prs->current_material_id = -1;
    prs->update_material = TRUE;

    p[GSR_ALPHA * 2] = SCE_GS_SET_ALPHA(0, 2, 0, 1, 0);
    prs->update |= 1 << GSR_ALPHA;

    if (prs->tex_clamp != 5) {
        prs->tex_clamp = 5;
        p[GSR_CLAMP * 2] = (p[GSR_CLAMP * 2] & ~0xF) | 5;
        prs->update |= 1 << GSR_CLAMP;
    }

    RenderEngine_set_state(RS_ALPHABLENDENABLE, TRUE);
    RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
    RenderEngine_set_state(RS_ZWRITEENABLE, FALSE);
    RenderEngine_set_state(RS_SHADEMODE, 1);

    prs->material._8000 = 0x8000;
    prs->material.cmul = 127.0f;
    prs->vu1Vtype = 2;
    prs->vu1Aux1 = num_particle;
    prs->GifTag0 = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(6, 0, 1, 0, 1, 0, 0, 0, 0), 0, 6);
    if (prs->fogenable) {
        prs->GifRegs0 = 0x412412;
    } else {
        prs->GifRegs0 = 0x512512;
    }
}

/*
================
SendVertexToVU1RunMPG

Appends VIF1 DMA tags at q to upload num_vects vectors from p to VU1 memory at vumem, flush dirty GS registers and start VU1 program vuprog.
Returns the pointer to the final END tag that launches vuprog.
================
*/
void *SendVertexToVU1RunMPG(ULONG64 *q, int vumem, vec4d *p, int num_vects, DWORD vuprog)
{
    int n;
    int wait;
    int top;

    top = vumem;
    wait = rs.vNeedWaitPrevExecution;
    while (num_vects > 0) {
        if (num_vects > 255) {
            n = 255;
        } else {
            n = num_vects;
        }
        q = VIF1_dma_simple_ref(q, vumem, p, n & 0xFF, wait);
        num_vects -= n;
        vumem += n;
        p += n;
        wait = 0;
    }

    if (rs.bNeedUpdateGS) {
        q = FlushGSRegs(q, &rs, FALSE);
    }

    *q = DMA_TAG_END;
    ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(top, 0);
    ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF(vuprog, 0);
    return q;
}

/*
================
ParticleEmitter_Draw

Queues VU1 DMA packets to draw all live particles of emitter p as additive point sprites, then restores depth writes and alpha blending.
The particle system pointer ps is unused.
================
*/
void ParticleEmitter_Draw(ParticleSystem *ps, LPPARTICLEEMITTER p)
{
    matrix m;
    int i;

    if (p->nParticlesAlive > 0) {
        m4_set_identity(&m);
        RenderEngine_set_matrix(0, &m);

        RenderEngine_set_texture(p->hTexture);
        RenderEngine_set_particle_material(p->nParticlesAlive);

        if ((i = calc_tag_size(p->nParticlesAlive * 2)) > 0) {
            ULONG64 *q, *tags = get_packet(i + 2);

            q = RenderEngine_flush(UNCACHED(tags));

            rs.vNeedWaitPrevExecution = 1;
            i = GetVertexMem(&rs, p->nParticlesAlive * 2);
            q = SendVertexToVU1withMPGInit(q, i, (vec4d *) p->pv, p->nParticlesAlive * 2, (UINT32) VU1draw_init >> 3, FALSE);

            *q = DMA_TAG_END;
            ((UINT32 *) q)[2] = SCE_VIF1_SET_FLUSH(0);
            ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_point_sprites >> 3, 0);

            add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
        }

        RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
        RenderEngine_set_state(RS_ALPHABLENDENABLE, FALSE);
    }
}

/*
================
RenderQuad

Uploads num_quad quads from vertex buffer vp using the material of submodel p and queues the VU1 DMA packet to draw them
================
*/
void RenderQuad(SubModel *p, int num_quad, ModelVertex *vp)
{
    RenderState *prs = &rs;
    ULONG64 *q;
    ULONG64 *tags;
    int tag_size;    // our name

    RenderEngine_set_material(p->material);

    tag_size = calc_tag_size(num_quad * 8);
    tags = get_packet(tag_size + 2);
    q = UNCACHED(tags);

    prs->GifTag0 = SCE_GIF_SET_TAG(4, 1, 1, prs->pGsRegs[2], 0, 3);
    prs->GifRegs0 = prs->GifRegs1 = prs->fogenable ? VERTEX_REGS_FOG : VERTEX_REGS;

    q = RenderEngine_flush(q);

    q = SendVertexToVU1withMPGInit(q, GetVertexMem(prs, num_quad * 8), (vec4d *) vp, num_quad * 8, (UINT32) VU1draw_init >> 3, FALSE);

    *q = DMA_TAG_END;
    ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(num_quad, 0);
    ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_quadrangle >> 3, 0);
    add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
}

/*
================
RenderPolygon

Transforms a convex polygon of num_verts vertices in vp through world2screen on VU0 and queues a direct GIF triangle-strip packet with material_id
================
*/
void RenderPolygon(int num_verts, ModelVertex *vp, int material_id, matrix *world2screen)
{
    RenderState *prs = &rs;
    ULONG64 *tags;
    ULONG64 *q;
    MATERIAL *mat;
    int i;
    int j;
    float color_scale;
    int num_regs;    // our name

    RenderEngine_set_material(material_id);
    mat = MTRL_get_material(prs->p_material, material_id);

    num_regs = GetGSRegListUpdateCount(prs);
    tags = get_packet(num_verts * 3 + num_regs + 2);
    q = UNCACHED(tags);

    if (prs->bNeedUpdateGS) {
        q = FlushGSRegs(q, prs, FALSE);
    }

    *q = (num_verts * 3 + 1) | DMA_TAG_END;
    q += 2;

    *q++ = SCE_GIF_SET_TAG(num_verts, 1, 1, prs->pGsRegs[2], 0, 3);
    *q++ = prs->fogenable ? VERTEX_REGS_FOG : VERTEX_REGS;

    __asm__ __volatile__(
            "lqc2 vf28, 0(%0)\n"
            "lqc2 vf29, 0x10(%0)\n"
            "lqc2 vf30, 0x20(%0)\n"
            "lqc2 vf31, 0x30(%0)"
            : : "r"(world2screen));

    color_scale = (mat->Flags & 0x60) ? 127.0f : 255.0f;

    q = MakeupVertexNoShade(q, vp, &mat->Diffuse, color_scale);

    for (j = num_verts - 1, i = 1; i < j;) {
        q = MakeupVertexNoShade(q, &vp[i], &mat->Diffuse, color_scale);
        i++;
        q = MakeupVertexNoShade(q, &vp[j], &mat->Diffuse, color_scale);
        j--;
    }

    if (i == j) {
        MakeupVertexNoShade(q, &vp[i], &mat->Diffuse, color_scale);
    }

    add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, tags);
}

/*
================
MakeupVertexNoShade

Transforms vertex vp by the matrix loaded in VU0 registers vf28 to vf31, scales cp by color_scale and writes STQ, RGBAQ and XYZ2 to packet.
Returns the pointer past the three written quadwords.
================
*/
void *MakeupVertexNoShade(ULONG64 *packet, ModelVertex *vp, COLORVALUE *cp, float color_scale)
{
    __asm__ __volatile__(
            "lqc2 vf1, 0(%1)\n"
            "lqc2 vf2, 0x10(%1)\n"
            "lqc2 vf4, 0(%2)\n"
            "ctc2 %3, $vi21\n"
            "vsub.w vf3, vf0, vf0\n"
            "vaddw.z vf3, vf0, vf0w\n"
            "vaddw.x vf3, vf0, vf1w\n"
            "vaddw.y vf3, vf0, vf2w\n"
            "vmuli.xyzw vf4, vf4, I\n"
            "vmulax.xyzw ACC, vf28, vf1x\n"
            "vmadday.xyzw ACC, vf29, vf1y\n"
            "vmaddaz.xyzw ACC, vf30, vf1z\n"
            "vmaddw.xyzw vf1, vf31, vf0w\n"
            "vdiv Q, vf0w, vf1w\n"
            "vsub.w vf1, vf0, vf0\n"
            "vftoi0.xyzw vf4, vf4\n"
            "vwaitq\n"
            "vmulq.xyz vf1, vf1, Q\n"
            "vmulq.xyz vf3, vf3, Q\n"
            "vftoi4.xyzw vf1, vf1\n"
            "sqc2 vf3, 0(%0)\n"
            "sqc2 vf4, 0x10(%0)\n"
            "sqc2 vf1, 0x20(%0)"
            : : "r"(packet), "r"(vp), "r"(cp), "r"(color_scale));
    return packet + 6;
}

/*
================
render_poly

Packs a convex polygon of num_verts vertices from vp in triangle-strip order into a VU1 DMA packet and queues it to draw with the current material
================
*/
void render_poly(int num_verts, ModelVertex *vp)
{
    RenderState *prs = &rs;
    int i;
    ULONG64 *tags;
    ULONG64 *q;
    int tag_size;    // our name

    tag_size = calc_tag_size(0);
    tags = get_packet(tag_size + num_verts * 2 + 3);
    q = RenderEngine_flush(UNCACHED(tags));

    i = GetVertexMem(prs, num_verts * 2);

    *q = (num_verts * 2) | DMA_TAG_CNT;
    ((UINT32 *) q)[2] = prs->vNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
    ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(i, num_verts * 2, UNPACK_V4_32, 0);

    q += 2;
    VERTEX_COPY(q, vp);

    {
        ModelVertex *p0;
        ModelVertex *p1;

        p0 = vp + 1;
        p1 = vp + num_verts - 1;
        q += 4;
        while (p0 < p1) {
            __asm__ __volatile__(
                    "lq $2, 0(%1)\n"
                    "lq $3, 0x10(%1)\n"
                    "lq $4, 0(%2)\n"
                    "lq $5, 0x10(%2)\n"
                    "sq $2, 0(%0)\n"
                    "sq $3, 0x10(%0)\n"
                    "sq $4, 0x20(%0)\n"
                    "sq $5, 0x30(%0)" : : "r"(q), "r"(p0), "r"(p1) : "$2", "$3", "$4", "$5");
            p0++;
            p1--;
            q += 8;
        }
        if (p0 == p1) {
            VERTEX_COPY(q, p0);
            q += 4;
        }
    }

    prs->vNeedWaitPrevExecution = 0;

    if (rs.bNeedUpdateGS) {
        *q = DMA_TAG_CNT;
        ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(i, 0);
        ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_init >> 3, 0);
        q = FlushGSRegs(q + 2, &rs, FALSE);
    } else {
        *q = DMA_TAG_CNT;
        ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(i, 0);
        ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_init >> 3, 0);
        q += 2;
    }

    *q = DMA_TAG_END;
    ((UINT32 *) q)[2] = SCE_VIF1_SET_ITOP(num_verts, 0);
    ((UINT32 *) q)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_strip2 >> 3, 0);
    add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
}
