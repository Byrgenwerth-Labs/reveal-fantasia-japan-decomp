// grbatch.c -- collects drawing commands in the scratchpad and builds DMA packets for the graphics synthesizer

#include "common.h"

// The other commands, which this file alone puts into the low byte of GRBC.mode
#define GRB_TXS 14                                         // rectangles with the images of a TXS file
#define GRB_TXS4 15                                        // quadrilaterals with them
#define GRB_BGN 16                                         // the settings at the start
#define GRB_REG 17                                         // one register
#define GRB_TEX 24                                         // sends a texture and selects it
#define GRB_CLT 25                                         // the same with a palette
#define GRB_QTEX 26                                        // selects a texture that is there already
#define GRB_QCLT 27                                        // the same with a palette
#define GRB_FONT 28                                        // sends a glyph and selects it

// The high byte of GRBC.mode, amf. The letters are those of the functions: GRBAT_set_gtaz() has all four
#define AMF_Z 1                                            // the whole texture, whatever the vertices say
#define AMF_G 2                                            // a colour for each vertex
#define AMF_T 4                                            // with a texture
#define AMF_A 8                                            // GRBC.a scales the opacity
#define GRB_AMF(amf) ((amf) << 8)

#define GRB_MAGIC 0xB696E28B                               // GRBCT.magic of a batch that has been set up
#define GRB_MAXBLK 3840                                    // quadwords that a batch may take in the packet

// A colour with its opacity scaled by a, where 128 is 1
#define SCALE_ALPHA(col, a) (((col) & 0x00FFFFFF) | ((((col) >> 24) * (a) >> 7) << 24))

static void _reset(void);
static void _init(GRBAT *gt);
static int _bgn_size(GRBC *cel);
static void *_bgn_dma(GRBC *cel, void *p0);
static int _reg_size(GRBC *cel);
static void *_reg_dma(GRBCREG *ct, void *p0);
static int _tex_size(GRBC *cel);
static void *_tex_dma(GRBCT *ct, GRBCTEX *cel, void *p0);
static void _tex_chg(GRBCT *ct, GRBCTEX *cel);
static int _clt_size(GRBC *cel);
static void *_clt_dma(GRBCT *ct, GRBCTEX *cel, void *p0);
static void _clt_chg(GRBCT *ct, GRBCTEX *cel);
static int _font_size(GRBC *cel);
static void *_font_dma(GRBCT *ct, GRBCTEX *cel, void *p0);
static int _line_size(GRBC *cel);
static void *_line_dma(GRBC *cel, void *p0, int amf);
static int _rect_size(GRBC *cel);
static void *_rect_dma(GRBC *cel, void *p0, int amf);
static int _rect_g_size(GRBC *cel);
static void *_rect_g_dma(GRBC *cel, void *p0, int amf);
static int _rect_t_size(GRBC *cel);
static void *_rect_t_dma(GRBC *cel, void *p0, int amf);
static int _pol3_size(GRBC *cel);
static void *_pol3_dma(GRBC *cel, void *p0, int amf);
static int _pol3_g_size(GRBC *cel);
static void *_pol3_g_dma(GRBC *cel, void *p0, int amf);
static int _pol4_size(GRBC *cel);
static void *_pol4_dma(GRBC *cel, void *p0, int amf);
static int _pol4_t_size(GRBC *cel);
static void *_pol4_t_dma(GRBC *cel, void *p0, int amf);
static int _str6_g_size(GRBC *cel);
static void *_str6_g_dma(GRBC *cel, void *p0, int amf);
static int _fan9_g_size(GRBC *cel);
static void *_fan9_g_dma(GRBC *cel, void *p0, int amf);
static int _fanx_f_size(GRBC *cel);
static void *_fanx_f_dma(GRBC *cel, void *p0, int amf);
static int _fanx_g_size(GRBC *cel);
static void *_fanx_g_dma(GRBC *cel, void *p0, int amf);
static int _txs_size(GRBC *cel);
static void *_txs_dma(GRBC *cel, void *p0, int amf);
static int _txs4_size(GRBC *cel);
static void *_txs4_dma(GRBC *cel, void *p0, int amf);
static int _dmasize(GRBC *cel);
static void _flush(GRBAT *gt);
static void _check(GRBCT *ct);
static void *_check2(GRBCT *ct, GRBC *cel, int blk);
GRBAT grbat;

/*
================
_reset

Discards any queued commands and starts a new batch just past the scratchpad header
================
*/
static void _reset(void)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;

    ct->magic = GRB_MAGIC;
    ct->b = (GRBC *) (ct + 1);
    ct->bct = 0;
    ct->blk = 0;
}

/*
================
_init

Reserves space for textures and palettes and sets the default texture size to 64 by 64 pixels.
Queues a palette of 16 colours that differ only in opacity.
================
*/
static void _init(GRBAT *gt)
{
    gt->tex = TCACHE_alloc_static(tcache, 0, 64, NULL);
    gt->clt = TCACHE_alloc_static(tcache, 0, 8, NULL);

    gt->tbp = 0;
    gt->tbw = 1;
    gt->tpsm = SCE_GS_PSMCT32;
    gt->tw = 6;
    gt->th = 6;
    gt->tcc = 1;
    gt->tfx = 0;
    gt->cbp = 0;
    gt->cpsm = SCE_GS_PSMCT32;
    gt->csm = 0;
    gt->csa = 0;
    gt->cld = 1;

    while (is_dma_busy(SCE_DMA_VIF1)) {
        continue;
    }
    sceGsSyncPath(0, 0);

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT8 buf[16][4];
        } *p, *p0 = get_packet(11);
        int i;

        p = UNCACHED(p0);
        p->dma = DMA_TAG_END | 10;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, gt->clt + 4, 1, SCE_GS_PSMCT32);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(8, 2);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;
        p->tag2 = SCE_GIF_SET_TAG(4, 1, 0, 0, 2, 0);

        // Expand the four-bit index to eight bits and halve it for the GS alpha scale.
        for (i = 0; i < 16; i++) {
            *(UINT32 *) p->buf[i] = (((i * 17 << 7) | 0x80) << 16) | 0x8080;
        }
        add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, p0);
    }
}

/*
================
_bgn_size

Returns the number of quadwords needed to set up drawing at the start of a batch
================
*/
static int _bgn_size(GRBC *cel)
{
    return 11;
}

/*
================
_bgn_dma

Sets up blending, texture sampling and depth testing for the batch using the current depth buffer.
Returns the first free address in the packet.
================
*/
static void *_bgn_dma(GRBC *cel, void *p0)
{
    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 alphad, alphaa;
            UINT64 clmpd, clmpa;
            UINT64 cclmpd, cclmpa;
            UINT64 pabed, pabea;
            UINT64 pmdcd, pmdca;
            UINT64 testd, testa;
            UINT64 tex1d, tex1a;
            UINT64 fogd, foga;
            UINT64 zbufd, zbufa;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 10;
        p->tag1 = SCE_GIF_SET_TAG(9, 1, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->alphad = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0);
        p->alphaa = SCE_GS_ALPHA_1;
        p->clmpd = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
        p->clmpa = SCE_GS_CLAMP_1;
        p->cclmpd = 1;
        p->cclmpa = SCE_GS_COLCLAMP;
        p->pabed = 0;
        p->pabea = SCE_GS_PABE_1;
        p->pmdcd = 1;
        p->pmdca = SCE_GS_PRMODECONT;
        p->testd = SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 1);
        p->testa = SCE_GS_TEST_1;
        p->tex1d = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
        p->tex1a = SCE_GS_TEX1_1;
        p->fogd = (UINT64) 0xFF << 56;
        p->foga = SCE_GS_FOG;
        p->zbufd = SCE_GS_SET_ZBUF((UINT64) rs.ZBuffAddr >> 5, rs.ZBuffFmt, 0);
        p->zbufa = SCE_GS_ZBUF_1;
    }

    return p0;
}

/*
================
_reg_size

Returns the number of quadwords needed to write one graphics register
================
*/
static int _reg_size(GRBC *cel)
{
    return 3;
}

/*
================
_reg_dma

Appends a single graphics register write to the packet and returns the first free address
================
*/
static void *_reg_dma(GRBCREG *ct, void *p0)
{
    {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 gsd, gsr;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 2;
        p->tag1 = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->gsd = ct->d;
        p->gsr = ct->reg;
    }

    return p0;
}

/*
================
_tex_size

Returns the number of quadwords needed for the upload commands, or zero if there is no image.
The image data stay outside the packet.
================
*/
static int _tex_size(GRBC *cel)
{
    return cel->tex ? 11 : 0;
}

/*
================
_tex_dma

Appends a texture upload and selects the image for subsequent drawing.
The packet refers to the image, so keep it in memory until the transfer finishes.
Returns the first free address in the packet, or p0 unchanged if there is no image.
================
*/
static void *_tex_dma(GRBCT *ct, GRBCTEX *cel, void *p0)
{
    GRBAT *gt = &grbat;
    int tbase = gt->tex + cel->dbp;

    if (cel->tex) {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT64 dma2, pad2;
            UINT64 dma3, pad3;
            UINT64 tag3, reg3;
            UINT64 texfd, texfa;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 6;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, tbase, cel->dbw, cel->dpsm);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(1 << cel->tw, 1 << cel->th);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;

        p->tag2 = SCE_GIF_SET_TAG(cel->qwc, 1, 0, 0, 2, 0);
        p->dma2 = (UINT64) cel->qwc | DMA_TAG_REF | ((UINT64) (UINT32) cel->tex << 32);
        p->dma3 = DMA_TAG_CNT | 2;
        p->tag3 = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
        p->reg3 = SCE_GIF_PACKED_AD;
        p->texfa = SCE_GS_TEXFLUSH;

        gt->tbp = tbase;
        gt->tbw = cel->dbw;
        gt->tpsm = cel->dpsm;
        gt->tw = cel->tw;
        gt->th = cel->th;
        gt->fw = 1.0f;
        gt->fh = 1.0f;
    }
    return p0;
}

/*
================
_tex_chg

Selects a texture already in graphics memory and restores the full range of texture coordinates
================
*/
static void _tex_chg(GRBCT *ct, GRBCTEX *cel)
{
    GRBAT *gt = &grbat;

    gt->tbp = cel->dbp + gt->tex;
    gt->tbw = cel->dbw;
    gt->tpsm = cel->dpsm;
    gt->tw = cel->tw;
    gt->th = cel->th;
    gt->fw = 1.0f;
    gt->fh = 1.0f;
}

/*
================
_clt_size

Returns the number of quadwords needed for the upload commands, or zero if there is no palette
================
*/
static int _clt_size(GRBC *cel)
{
    return cel->tex ? 11 : 0;
}

/*
================
_clt_dma

Queues a palette upload and selects the palette for subsequent drawing.
The colours must stay in memory until the transfer finishes.
Returns the first free address in the packet, or p0 unchanged if there is no palette.
================
*/
static void *_clt_dma(GRBCT *ct, GRBCTEX *cel, void *p0)
{
    GRBAT *gt = &grbat;
    int tbase = gt->clt + cel->dbp;

    if (cel->tex) {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT64 dma2, pad2;
            UINT64 dma3, pad3;
            UINT64 tag3, reg3;
            UINT64 texfd, texfa;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 6;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, tbase, cel->dbw, cel->dpsm);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(1 << cel->tw, 1 << cel->th);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;

        p->tag2 = SCE_GIF_SET_TAG(cel->qwc, 1, 0, 0, 2, 0);
        p->dma2 = (UINT64) cel->qwc | DMA_TAG_REF | ((UINT64) (UINT32) cel->tex << 32);
        p->dma3 = DMA_TAG_CNT | 2;
        p->tag3 = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
        p->reg3 = SCE_GIF_PACKED_AD;
        p->texfa = SCE_GS_TEXFLUSH;

        gt->cbp = tbase;
        gt->cpsm = cel->dpsm;
    }
    return p0;
}

/*
================
_clt_chg

Selects a palette already in graphics memory for subsequent drawing
================
*/
static void _clt_chg(GRBCT *ct, GRBCTEX *cel)
{
    GRBAT *gt = &grbat;

    gt->cbp = cel->dbp + gt->clt;
    gt->cpsm = cel->dpsm;
}

/*
================
_font_size

Returns the number of quadwords needed for a glyph and its upload commands, or zero if there is no image
================
*/
static int _font_size(GRBC *cel)
{
    return cel->tex ? 41 : 0;
}

/*
================
_font_dma

Copies a four-bit glyph into the packet as a 32 by 32 texture and selects the font palette.
The glyph must fit in the texture and have an even width.
Returns the first free address in the packet, or p0 unchanged if there is no image.
================
*/
static void *_font_dma(GRBCT *ct, GRBCTEX *cel, void *p0)
{
    GRBAT *gt = &grbat;
    UINT8 *dp = cel->tex;
    int fw, fh;
    int i, j;
    int tbase = gt->tex + cel->dbp;

    if (dp) {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT8 img[32][16];
            UINT64 tag3, reg3;
            UINT64 texfd, texfa;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 40;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, tbase, 1, SCE_GS_PSMT4);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(32, 32);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;
        p->tag2 = SCE_GIF_SET_TAG(32, 0, 0, 0, 2, 0);

        // Each byte holds two pixels. Pad the right and bottom edges with transparent pixels.
        fw = cel->tw >> 1;
        fh = cel->th;
        for (j = 0; j < fh; j++) {
            for (i = 0; i < fw; i++) {
                p->img[j][i] = *dp++;
            }
            for (; i < 16; i++) {
                p->img[j][i] = 0;
            }
        }
        for (; j < 32; j++) {
            *(u_long128 *) p->img[j] = 0;
        }

        p->tag3 = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
        p->reg3 = SCE_GIF_PACKED_AD;
        p->texfa = SCE_GS_TEXFLUSH;

        gt->tbp = tbase;
        gt->tbw = 1;
        gt->tpsm = SCE_GS_PSMT4;
        gt->tw = 5;
        gt->th = 5;
        gt->cbp = gt->clt + 4;
        gt->cpsm = SCE_GS_PSMCT32;
        gt->fw = cel->tw * (1.0f / 32.0f);
        gt->fh = cel->th * (1.0f / 32.0f);
    }
    return p0;
}

/*
================
_line_size

Returns the number of quadwords needed to draw one line
================
*/
static int _line_size(GRBC *cel)
{
    return 4;
}

/*
================
_line_dma

Appends a line in a single colour at the depth of the first vertex.
With AMF_A cel->a scales the opacity, with 128 leaving it unchanged.
Returns the first free address in the packet.
================
*/
static void *_line_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;

    if (amf & AMF_A) {
        col = SCALE_ALPHA(col, cel->a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT16 x1, y1;
            UINT32 z1;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 3;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 4);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_XYZ2 << 12);
        p->prim = SCE_GS_SET_PRIM(1, 0, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->z0 = p->z1 = -vt[0].z;
        p->x0 = vt[0].x;
        p->x1 = vt[1].x;
        p->y0 = vt[0].y;
        p->y1 = vt[1].y;
    }

    return p0;
}

/*
================
_rect_size

Returns the number of quadwords needed to draw a rectangle in one colour
================
*/
static int _rect_size(GRBC *cel)
{
    return 5;
}

/*
================
_rect_dma

Appends a rectangle in one colour from two opposite corners, using the depth of the first corner.
With AMF_A cel->a scales the opacity, with 128 leaving it unchanged.
Returns the first free address in the packet.
================
*/
static void *_rect_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;

    if (amf & AMF_A) {
        col = SCALE_ALPHA(col, cel->a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT16 x1, y1;
            UINT32 z1;
            UINT16 x2, y2;
            UINT32 z2;
            UINT16 x3, y3;
            UINT32 z3;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 4;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 6);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_XYZ2 << 12)
                | (SCE_GS_XYZ2 << 16) | (SCE_GS_XYZ2 << 20);
        p->prim = SCE_GS_SET_PRIM(4, 0, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->z0 = p->z1 = p->z2 = p->z3 = -vt[0].z;
        p->x0 = p->x2 = vt[0].x;
        p->x1 = p->x3 = vt[1].x;
        p->y0 = p->y1 = vt[0].y;
        p->y2 = p->y3 = vt[1].y;
    }

    return p0;
}

/*
================
_rect_g_size

Returns the number of quadwords needed to draw a rectangle with a colour at each corner
================
*/
static int _rect_g_size(GRBC *cel)
{
    return 7;
}

/*
================
_rect_g_dma

Appends a shaded rectangle from two opposite corners and returns the first free address in the packet.
The four colours at cel->col run across the first row of corners, then the second.
With AMF_A cel->a scales the opacity at every corner.
================
*/
static void *_rect_g_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col0 = ((UINT32 *) cel->col)[0];
    UINT32 col1 = ((UINT32 *) cel->col)[1];
    UINT32 col2 = ((UINT32 *) cel->col)[2];
    UINT32 col3 = ((UINT32 *) cel->col)[3];

    if (amf & AMF_A) {
        int a = cel->a;

        col0 = SCALE_ALPHA(col0, a);
        col1 = SCALE_ALPHA(col1, a);
        col2 = SCALE_ALPHA(col2, a);
        col3 = SCALE_ALPHA(col3, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT8 r1, g1, b1, a1;
            float q1;
            UINT16 x1, y1;
            UINT32 z1;
            UINT8 r2, g2, b2, a2;
            float q2;
            UINT16 x2, y2;
            UINT32 z2;
            UINT8 r3, g3, b3, a3;
            float q3;
            UINT16 x3, y3;
            UINT32 z3;
            UINT64 dummy;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 6;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 9);
        p->reg1 = SCE_GS_PRIM
                | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8)
                | (SCE_GS_RGBAQ << 12) | (SCE_GS_XYZ2 << 16)
                | (SCE_GS_RGBAQ << 20) | (SCE_GS_XYZ2 << 24)
                | (SCE_GS_RGBAQ << 28) | ((UINT64) SCE_GS_XYZ2 << 32);
        p->prim = SCE_GS_SET_PRIM(4, 1, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = p->q1 = p->q2 = p->q3 = 1.0f;
        *(UINT32 *) &p->r0 = col0;
        *(UINT32 *) &p->r1 = col1;
        *(UINT32 *) &p->r2 = col2;
        *(UINT32 *) &p->r3 = col3;
        p->z0 = p->z1 = p->z2 = p->z3 = -vt[0].z;
        p->x0 = p->x2 = vt[0].x;
        p->x1 = p->x3 = vt[1].x;
        p->y0 = p->y1 = vt[0].y;
        p->y2 = p->y3 = vt[1].y;
    }

    return p0;
}

/*
================
_rect_t_size

Returns the number of quadwords needed to draw a textured rectangle
================
*/
static int _rect_t_size(GRBC *cel)
{
    return 8;
}

/*
================
_rect_t_dma

Appends a textured rectangle from two opposite corners and returns the first free address in the packet.
AMF_Z selects the whole texture instead of the region given by the corners.
With AMF_A cel->a scales the opacity.
================
*/
static void *_rect_t_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;
    GRBAT *gt = &grbat;
    float fw = gt->fw;
    float fh = gt->fh;

    if (amf & AMF_A) {
        col = SCALE_ALPHA(col, cel->a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT64 tex0;
            UINT8 r0, g0, b0, a0;
            float q0;
            float s0, t0;
            UINT16 x0, y0;
            UINT32 z0;
            float s1, t1;
            UINT16 x1, y1;
            UINT32 z1;
            float s2, t2;
            UINT16 x2, y2;
            UINT32 z2;
            float s3, t3;
            UINT16 x3, y3;
            UINT32 z3;
            UINT64 dummy;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 7;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 11);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_TEX0_1 << 4) | (SCE_GS_RGBAQ << 8)
                | (SCE_GS_ST << 12) | (SCE_GS_XYZ2 << 16)
                | (SCE_GS_ST << 20) | (SCE_GS_XYZ2 << 24)
                | (SCE_GS_ST << 28) | ((UINT64) SCE_GS_XYZ2 << 32)
                | ((UINT64) SCE_GS_ST << 36) | ((UINT64) SCE_GS_XYZ2 << 40);
        p->prim = SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 0, 0, 0);
        p->tex0 = SCE_GS_SET_TEX0(gt->tbp, gt->tbw, gt->tpsm, gt->tw, gt->th, gt->tcc, gt->tfx,
                gt->cbp, gt->cpsm, gt->csm, gt->csa, gt->cld);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->z0 = p->z1 = p->z2 = p->z3 = -vt[0].z;
        p->x0 = p->x2 = vt[0].x;
        p->x1 = p->x3 = vt[1].x;
        p->y0 = p->y1 = vt[0].y;
        p->y2 = p->y3 = vt[1].y;

        if (amf & AMF_Z) {
            p->s0 = p->s2 = 0.0f;
            p->s1 = p->s3 = 1.0f;
            p->t0 = p->t1 = 0.0f;
            p->t2 = p->t3 = 1.0f;
        } else {
            p->s0 = p->s2 = fw * vt[0].s;
            p->s1 = p->s3 = fw * vt[1].s;
            p->t0 = p->t1 = fh * vt[0].t;
            p->t2 = p->t3 = fh * vt[1].t;
        }
    }

    return p0;
}

/*
================
_pol3_size

Returns the number of quadwords needed to draw a triangle in one colour
================
*/
static int _pol3_size(GRBC *cel)
{
    return 5;
}

/*
================
_pol3_dma

Appends a triangle in one colour, keeping the depth of each vertex.
With AMF_A cel->a scales the opacity, with 128 leaving it unchanged.
Returns the first free address in the packet.
================
*/
static void *_pol3_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;

    if (amf & AMF_A) {
        int a = cel->a;

        col = SCALE_ALPHA(col, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT16 x1, y1;
            UINT32 z1;
            UINT16 x2, y2;
            UINT32 z2;
            UINT64 dummy;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 4;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 5);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_XYZ2 << 12) | (SCE_GS_XYZ2 << 16);
        p->prim = SCE_GS_SET_PRIM(3, 0, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->x0 = vt[0].x;
        p->y0 = vt[0].y;
        p->z0 = -vt[0].z;
        p->x1 = vt[1].x;
        p->y1 = vt[1].y;
        p->z1 = -vt[1].z;
        p->x2 = vt[2].x;
        p->y2 = vt[2].y;
        p->z2 = -vt[2].z;
    }

    return p0;
}

/*
================
_pol3_g_size

Returns the number of quadwords needed to draw a triangle with a colour at each vertex
================
*/
static int _pol3_g_size(GRBC *cel)
{
    return 6;
}

/*
================
_pol3_g_dma

Appends a shaded triangle and returns the first free address in the packet.
The three colours at cel->col follow the order of the vertices.
With AMF_A cel->a scales the opacity at each vertex.
================
*/
static void *_pol3_g_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col0 = ((UINT32 *) cel->col)[0];
    UINT32 col1 = ((UINT32 *) cel->col)[1];
    UINT32 col2 = ((UINT32 *) cel->col)[2];

    if (amf & AMF_A) {
        int a = cel->a;

        col0 = SCALE_ALPHA(col0, a);
        col1 = SCALE_ALPHA(col1, a);
        col2 = SCALE_ALPHA(col2, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT8 r1, g1, b1, a1;
            float q1;
            UINT16 x1, y1;
            UINT32 z1;
            UINT8 r2, g2, b2, a2;
            float q2;
            UINT16 x2, y2;
            UINT32 z2;
            UINT64 dummy;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 5;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 7);
        p->reg1 = SCE_GS_PRIM
                | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8)
                | (SCE_GS_RGBAQ << 12) | (SCE_GS_XYZ2 << 16)
                | (SCE_GS_RGBAQ << 20) | (SCE_GS_XYZ2 << 24);
        p->prim = SCE_GS_SET_PRIM(3, 1, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = p->q1 = p->q2 = 1.0f;
        *(UINT32 *) &p->r0 = col0;
        *(UINT32 *) &p->r1 = col1;
        *(UINT32 *) &p->r2 = col2;
        p->x0 = vt[0].x;
        p->y0 = vt[0].y;
        p->z0 = -vt[0].z;
        p->x1 = vt[1].x;
        p->y1 = vt[1].y;
        p->z1 = -vt[1].z;
        p->x2 = vt[2].x;
        p->y2 = vt[2].y;
        p->z2 = -vt[2].z;
    }

    return p0;
}

/*
================
_pol4_size

Returns the number of quadwords needed to draw a quadrilateral in one colour
================
*/
static int _pol4_size(GRBC *cel)
{
    return 5;
}

/*
================
_pol4_dma

Appends a quadrilateral in one colour using four vertices in triangle strip order.
With AMF_A cel->a scales the opacity, with 128 leaving it unchanged.
Returns the first free address in the packet.
================
*/
static void *_pol4_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;

    if (amf & AMF_A) {
        int a = cel->a;

        col = SCALE_ALPHA(col, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT8 r0, g0, b0, a0;
            float q0;
            UINT16 x0, y0;
            UINT32 z0;
            UINT16 x1, y1;
            UINT32 z1;
            UINT16 x2, y2;
            UINT32 z2;
            UINT16 x3, y3;
            UINT32 z3;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 4;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 6);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_XYZ2 << 12)
                | (SCE_GS_XYZ2 << 16) | (SCE_GS_XYZ2 << 20);
        p->prim = SCE_GS_SET_PRIM(4, 0, 0, 0, 1, 0, 0, 0, 0);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->x0 = vt[0].x;
        p->y0 = vt[0].y;
        p->z0 = -vt[0].z;
        p->x1 = vt[1].x;
        p->y1 = vt[1].y;
        p->z1 = -vt[1].z;
        p->x2 = vt[2].x;
        p->y2 = vt[2].y;
        p->z2 = -vt[2].z;
        p->x3 = vt[3].x;
        p->y3 = vt[3].y;
        p->z3 = -vt[3].z;
    }

    return p0;
}

/*
================
_pol4_t_size

Returns the number of quadwords needed to draw a textured quadrilateral
================
*/
static int _pol4_t_size(GRBC *cel)
{
    return 8;
}

/*
================
_pol4_t_dma

Appends a textured quadrilateral in triangle strip order and returns the first free address in the packet.
AMF_Z selects the whole texture instead of the scaled texture coordinates at each vertex.
With AMF_A cel->a scales the opacity.
================
*/
static void *_pol4_t_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;
    GRBAT *gt = &grbat;
    float fw = gt->fw;
    float fh = gt->fh;

    if (amf & AMF_A) {
        int a = cel->a;

        col = SCALE_ALPHA(col, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim;
            UINT64 tex0;
            UINT8 r0, g0, b0, a0;
            float q0;
            float s0, t0;
            UINT16 x0, y0;
            UINT32 z0;
            float s1, t1;
            UINT16 x1, y1;
            UINT32 z1;
            float s2, t2;
            UINT16 x2, y2;
            UINT32 z2;
            float s3, t3;
            UINT16 x3, y3;
            UINT32 z3;
            UINT64 dummy;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 7;
        p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 11);
        p->reg1 = SCE_GS_PRIM | (SCE_GS_TEX0_1 << 4) | (SCE_GS_RGBAQ << 8)
                | (SCE_GS_ST << 12) | (SCE_GS_XYZ2 << 16)
                | (SCE_GS_ST << 20) | (SCE_GS_XYZ2 << 24)
                | (SCE_GS_ST << 28) | ((UINT64) SCE_GS_XYZ2 << 32)
                | ((UINT64) SCE_GS_ST << 36) | ((UINT64) SCE_GS_XYZ2 << 40);
        p->prim = SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 0, 0, 0);
        p->tex0 = SCE_GS_SET_TEX0(gt->tbp, gt->tbw, gt->tpsm, gt->tw, gt->th, gt->tcc, gt->tfx,
                gt->cbp, gt->cpsm, gt->csm, gt->csa, gt->cld);
        p->q0 = 1.0f;
        *(UINT32 *) &p->r0 = col;
        p->x0 = vt[0].x;
        p->y0 = vt[0].y;
        p->z0 = -vt[0].z;
        p->x1 = vt[1].x;
        p->y1 = vt[1].y;
        p->z1 = -vt[1].z;
        p->x2 = vt[2].x;
        p->y2 = vt[2].y;
        p->z2 = -vt[2].z;
        p->x3 = vt[3].x;
        p->y3 = vt[3].y;
        p->z3 = -vt[3].z;

        if (amf & AMF_Z) {
            p->s0 = 0.0f;
            p->t0 = 0.0f;
            p->s1 = 1.0f;
            p->t1 = 0.0f;
            p->s2 = 0.0f;
            p->t2 = 1.0f;
            p->s3 = 1.0f;
            p->t3 = 1.0f;
        } else {
            p->s0 = fw * vt[0].s;
            p->t0 = fh * vt[0].t;
            p->s1 = fw * vt[1].s;
            p->t1 = fh * vt[1].t;
            p->s2 = fw * vt[2].s;
            p->t2 = fh * vt[2].t;
            p->s3 = fw * vt[3].s;
            p->t3 = fh * vt[3].t;
        }
    }

    return p0;
}

/*
================
_str6_g_size

Returns the number of quadwords needed to draw a shaded triangle strip with six vertices
================
*/
static int _str6_g_size(GRBC *cel)
{
    return 10;
}

/*
================
_str6_g_dma

Appends a strip of four shaded triangles and returns the first free address in the packet.
The six colours at cel->col follow the order of the vertices.
With AMF_A cel->a scales the opacity at each vertex.
================
*/
static void *_str6_g_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col;
    int i;

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim, dummy;
            UINT64 tag2, reg2;
            struct {
                UINT8 r, g, b, a;
                float q;
                UINT16 x, y;
                UINT32 z;
            } v[6];
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 9;
        p->tag1 = SCE_GIF_SET_TAG(1, 0, 0, 0, 1, 1);
        p->reg1 = SCE_GS_PRIM;
        p->prim = SCE_GS_SET_PRIM(4, 1, 0, 0, 1, 0, 0, 0, 0);
        p->tag2 = SCE_GIF_SET_TAG(6, 1, 0, 0, 1, 2);
        p->reg2 = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);

        for (i = 0; i < 6; i++) {
            col = ((UINT32 *) cel->col)[i];
            p->v[i].q = 1.0f;
            p->v[i].x = vt[i].x;
            p->v[i].y = vt[i].y;
            p->v[i].z = -vt[i].z;
            *(UINT32 *) &p->v[i].r = (amf & AMF_A) ? SCALE_ALPHA(col, cel->a) : col;
        }
    }

    return p0;
}

/*
================
_fan9_g_size

Returns the number of quadwords needed to draw a closed fan of eight shaded triangles
================
*/
static int _fan9_g_size(GRBC *cel)
{
    return 14;
}

/*
================
_fan9_g_dma

Appends a shaded fan and returns the first free address in the packet.
The vertices and colours start at the centre and run around the eight points on the rim.
With AMF_A cel->a scales the opacity at each vertex.
================
*/
static void *_fan9_g_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col;
    int i;

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim, dummy;
            UINT64 tag2, reg2;
            struct {
                UINT8 r, g, b, a;
                float q;
                UINT16 x, y;
                UINT32 z;
            } v[10];
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_CNT | 13;
        p->tag1 = SCE_GIF_SET_TAG(1, 0, 0, 0, 1, 1);
        p->reg1 = SCE_GS_PRIM;
        p->prim = SCE_GS_SET_PRIM(5, 1, 0, 0, 1, 0, 0, 0, 0);
        p->tag2 = SCE_GIF_SET_TAG(10, 1, 0, 0, 1, 2);
        p->reg2 = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);

        for (i = 0; i < 9; i++) {
            col = ((UINT32 *) cel->col)[i];
            p->v[i].q = 1.0f;
            p->v[i].x = vt[i].x;
            p->v[i].y = vt[i].y;
            p->v[i].z = -vt[i].z;
            *(UINT32 *) &p->v[i].r = (amf & AMF_A) ? SCALE_ALPHA(col, cel->a) : col;
        }

        // Repeat the first point on the rim to close the fan.
        col = ((UINT32 *) cel->col)[1];
        p->v[9].q = 1.0f;
        p->v[9].x = vt[1].x;
        p->v[9].y = vt[1].y;
        p->v[9].z = -vt[1].z;
        *(UINT32 *) &p->v[9].r = (amf & AMF_A) ? SCALE_ALPHA(col, cel->a) : col;
    }

    return p0;
}

/*
================
_fanx_f_size

Returns the number of quadwords needed to draw a triangle fan in one colour
================
*/
static int _fanx_f_size(GRBC *cel)
{
    return cel->vts + 4;
}

/*
================
_fanx_f_dma

Appends a triangle fan in one colour and returns the first free address in the packet.
To close the fan, include the first point on the rim again at the end of the vertex list.
With AMF_A cel->a scales the opacity.
================
*/
static void *_fanx_f_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col = cel->col;
    int i, j;

    if (amf & AMF_A) {
        int a = cel->a;

        col = SCALE_ALPHA(col, a);
    }

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim, dummy;
            UINT64 tag2, reg2;
            struct {
                UINT8 r, g, b, a;
                float q;
                UINT16 x, y;
                UINT32 z;
            } v[1];
        } *p = p0;

        p0 = (UINT8 *) p0 + (sizeof(*p) - sizeof(p->v) + cel->vts * sizeof(p->v[0]));
        p->dma = DMA_TAG_CNT | (cel->vts + 3);
        p->tag1 = SCE_GIF_SET_TAG(1, 0, 0, 0, 1, 1);
        p->reg1 = SCE_GS_PRIM;
        p->prim = SCE_GS_SET_PRIM(5, 1, 0, 0, 1, 0, 0, 0, 0);
        p->tag2 = SCE_GIF_SET_TAG(cel->vts, 1, 0, 0, 1, 2);
        p->reg2 = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);

        for (i = 0, j = cel->vts; i < j; i++) {
            p->v[i].q = 1.0f;
            p->v[i].x = vt[i].x;
            p->v[i].y = vt[i].y;
            p->v[i].z = -vt[i].z;
            *(UINT32 *) &p->v[i].r = col;
        }
    }

    return p0;
}

/*
================
_fanx_g_size

Returns the number of quadwords needed to draw a triangle fan with a colour at each vertex
================
*/
static int _fanx_g_size(GRBC *cel)
{
    return cel->vts + 4;
}

/*
================
_fanx_g_dma

Appends a shaded triangle fan and returns the first free address in the packet.
To close the fan, repeat the first point on the rim and its colour at the end of the two lists.
With AMF_A cel->a scales the opacity at each vertex.
================
*/
static void *_fanx_g_dma(GRBC *cel, void *p0, int amf)
{
    MISCVTX *vt = cel->vtx;
    UINT32 col;
    int i, j;

    {
        struct {
            UINT64 dma, pad;
            UINT64 tag1, reg1;
            UINT64 prim, dummy;
            UINT64 tag2, reg2;
            struct {
                UINT8 r, g, b, a;
                float q;
                UINT16 x, y;
                UINT32 z;
            } v[1];
        } *p = p0;

        p0 = (UINT8 *) p0 + (sizeof(*p) - sizeof(p->v) + cel->vts * sizeof(p->v[0]));
        p->dma = DMA_TAG_CNT | (cel->vts + 3);
        p->tag1 = SCE_GIF_SET_TAG(1, 0, 0, 0, 1, 1);
        p->reg1 = SCE_GS_PRIM;
        p->prim = SCE_GS_SET_PRIM(5, 1, 0, 0, 1, 0, 0, 0, 0);
        p->tag2 = SCE_GIF_SET_TAG(cel->vts, 1, 0, 0, 1, 2);
        p->reg2 = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);

        for (i = 0, j = cel->vts; i < j; i++) {
            col = ((UINT32 *) cel->col)[i];
            p->v[i].q = 1.0f;
            p->v[i].x = vt[i].x;
            p->v[i].y = vt[i].y;
            p->v[i].z = -vt[i].z;
            *(UINT32 *) &p->v[i].r = (amf & AMF_A) ? SCALE_ALPHA(col, cel->a) : col;
        }
    }

    return p0;
}

/*
================
_txs_size

Returns the number of quadwords needed for TXS upload commands and rectangles.
Each pair of vertices describes a rectangle to draw unless the first vertex is flagged.
================
*/
static int _txs_size(GRBC *cel)
{
    MISCVTX *vt = cel->vtx;
    TXSHEAD *ht = cel->tex;
    TXSTEX *t = (TXSTEX *) ((UINT8 *) ht + ht->tex);
    int sz = 0;
    int i0, j0, i1, j1;

    if (ht->pal) {
        sz += 8;
    }

    j0 = ht->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        if (t->img) {
            sz += 12;
        }

        j1 = t->nv;
        for (i1 = 0; i1 < j1; i1++, vt += 2) {
            if (!vt->f) {
                sz += 7;
            }
        }
    }

    return sz;
}

/*
================
_txs_dma

Queues TXS uploads and textured rectangles and returns the first free address in the packet.
AMF_Z selects the whole texture and AMF_A lets cel->a scale the opacity.
Images must have types 0 through 5 and stay in memory with their palette until the transfers finish.
================
*/
static void *_txs_dma(GRBC *cel, void *p0, int amf)
{
    GRBAT *gt = &grbat;
    MISCVTX *vt = cel->vtx;
    TXSHEAD *ht = cel->tex;
    UINT32 col = cel->col;
    TXSTEX *t = (TXSTEX *) ((UINT8 *) ht + ht->tex);
    int i0, j0, i1, j1;
    int tbase = gt->tex;
    int cbase = gt->clt;

    if (amf & AMF_A) {
        col = SCALE_ALPHA(col, cel->a);
    }

    if (ht->pal) {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT64 dma2, pad2;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 6;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, cbase, 1, SCE_GS_PSMCT32);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(16, 16);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;
        p->tag2 = SCE_GIF_SET_TAG(64, 0, 0, 0, 2, 0);
        p->dma2 = DMA_TAG_REF | 64 | ((UINT64) ((UINT32) ht + ht->pal) << 32);
        gt->cbp = cbase;
        gt->cpsm = SCE_GS_PSMCT32;
    }

    j0 = ht->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        if (t->img) {
            int psm, qwc, twh, xwh;
            struct {
                UINT64 dma1, pad1;
                UINT64 tag1, reg1;
                UINT64 bbbd, bbba;
                UINT64 trxpd, trxpa;
                UINT64 trxrd, trxra;
                UINT64 trxdd, trxda;
                UINT64 tag2, reg2;
                UINT64 dma2, pad2;
                UINT64 dma3, pad3;
                UINT64 tag3, reg3;
                UINT64 texfd, texfa;
                UINT64 tex0d, tex0a;
            } *p = p0;

            p0 = (UINT8 *) p0 + sizeof(*p);
            // The transfer uses 32-bit pixels, so an indexed texture has twice the width and height of the transfer.
            switch (t->typ) {
            case 0:
                psm = SCE_GS_PSMCT32;
                twh = 3;
                xwh = 3;
                qwc = 16;
                break;
            case 1:
                psm = SCE_GS_PSMT8;
                twh = 4;
                xwh = 3;
                qwc = 16;
                break;
            case 2:
                psm = SCE_GS_PSMCT32;
                twh = 4;
                xwh = 4;
                qwc = 64;
                break;
            case 3:
                psm = SCE_GS_PSMT8;
                twh = 5;
                xwh = 4;
                qwc = 64;
                break;
            case 4:
                psm = SCE_GS_PSMCT32;
                twh = 5;
                xwh = 5;
                qwc = 256;
                break;
            case 5:
                psm = SCE_GS_PSMT8;
                twh = 6;
                xwh = 5;
                qwc = 256;
                break;
            }

            gt->tbp = tbase;
            gt->tbw = 1;
            gt->tpsm = psm;
            gt->tw = twh;
            gt->th = twh;
            gt->fw = 1.0f;
            gt->fh = 1.0f;

            p->dma1 = DMA_TAG_CNT | 6;
            p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
            p->reg1 = SCE_GIF_PACKED_AD;
            p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, tbase, 1, SCE_GS_PSMCT32);
            p->bbba = SCE_GS_BITBLTBUF;
            p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
            p->trxpa = SCE_GS_TRXPOS;
            p->trxrd = SCE_GS_SET_TRXREG(1 << xwh, 1 << xwh);
            p->trxra = SCE_GS_TRXREG;
            p->trxdd = SCE_GS_SET_TRXDIR(0);
            p->trxda = SCE_GS_TRXDIR;
            p->tag2 = SCE_GIF_SET_TAG(qwc, 0, 0, 0, 2, 0);
            p->dma2 = (UINT64) qwc | DMA_TAG_REF | ((UINT64) ((UINT32) ht + t->img) << 32);

            p->dma3 = DMA_TAG_CNT | 3;
            p->tag3 = SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1);
            p->reg3 = SCE_GIF_PACKED_AD;
            p->texfa = SCE_GS_TEXFLUSH;
            p->tex0d = SCE_GS_SET_TEX0(gt->tbp, gt->tbw, gt->tpsm, gt->tw, gt->th, gt->tcc, gt->tfx,
                    gt->cbp, gt->cpsm, gt->csm, gt->csa, gt->cld);
            p->tex0a = SCE_GS_TEX0_1;
        }

        j1 = t->nv;
        for (i1 = 0; i1 < j1; i1++, vt += 2) {
            struct {
                UINT64 dma, pad;
                UINT64 tag1, reg1;
                UINT64 prim;
                UINT8 r0, g0, b0, a0;
                float q0;
                float s0, t0;
                UINT16 x0, y0;
                UINT32 z0;
                float s1, t1;
                UINT16 x1, y1;
                UINT32 z1;
                float s2, t2;
                UINT16 x2, y2;
                UINT32 z2;
                float s3, t3;
                UINT16 x3, y3;
                UINT32 z3;
            } *p;

            if (vt->f) {
                continue;
            }
            p = p0;
            p0 = (UINT8 *) p0 + sizeof(*p);
            p->dma = DMA_TAG_CNT | 6;
            p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 10);
            p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4)
                    | (SCE_GS_ST << 8) | (SCE_GS_XYZ2 << 12)
                    | (SCE_GS_ST << 16) | (SCE_GS_XYZ2 << 20)
                    | (SCE_GS_ST << 24) | (SCE_GS_XYZ2 << 28)
                    | ((UINT64) SCE_GS_ST << 32) | ((UINT64) SCE_GS_XYZ2 << 36);
            p->prim = SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 0, 0, 0);
            p->q0 = 1.0f;
            *(UINT32 *) &p->r0 = col;
            p->z0 = p->z1 = p->z2 = p->z3 = -vt[0].z;
            p->x0 = p->x2 = vt[0].x;
            p->x1 = p->x3 = vt[1].x;
            p->y0 = p->y1 = vt[0].y;
            p->y2 = p->y3 = vt[1].y;

            if (amf & AMF_Z) {
                p->s0 = p->s2 = 0.0f;
                p->s1 = p->s3 = 1.0f;
                p->t0 = p->t1 = 0.0f;
                p->t2 = p->t3 = 1.0f;
            } else {
                p->s0 = p->s2 = vt[0].s;
                p->s1 = p->s3 = vt[1].s;
                p->t0 = p->t1 = vt[0].t;
                p->t2 = p->t3 = vt[1].t;
            }
        }
    }

    return p0;
}

/*
================
_txs4_size

Returns the estimated number of quadwords for TXS uploads and textured quadrilaterals.
The flags that it reads are not always those that _txs4_dma() goes by.
================
*/
static int _txs4_size(GRBC *cel)
{
    MISCVTX *vt = cel->vtx;
    TXSHEAD *ht = cel->tex;
    TXSTEX *t = (TXSTEX *) ((UINT8 *) ht + ht->tex);
    int sz = 0;
    int i0, j0, i1, j1;

    if (ht->pal) {
        sz += 8;
    }

    j0 = ht->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        if (t->img) {
            sz += 12;
        }

        j1 = t->nv;
        // BUG: a quadrilateral has four vertices, so from the second one on this looks at the flag of the wrong vertex
        for (i1 = 0; i1 < j1; i1++, vt += 2) {
            if (!vt->f) {
                sz += 7;
            }
        }
    }

    return sz;
}

/*
================
_txs4_dma

Queues TXS uploads and textured quadrilaterals and returns the first free address in the packet.
The first of each group of four vertices supplies the depth and the skip flag.
Images must have types 0 through 5 and stay in memory with their palette until the transfers finish.
================
*/
static void *_txs4_dma(GRBC *cel, void *p0, int amf)
{
    GRBAT *gt = &grbat;
    MISCVTX *vt = cel->vtx;
    TXSHEAD *ht = cel->tex;
    UINT32 col = cel->col;
    TXSTEX *t = (TXSTEX *) ((UINT8 *) ht + ht->tex);
    int i0, j0, i1, j1;
    int tbase = gt->tex;
    int cbase = gt->clt;

    if (amf & AMF_A) {
        col = SCALE_ALPHA(col, cel->a);
    }

    if (ht->pal) {
        struct {
            UINT64 dma1, pad1;
            UINT64 tag1, reg1;
            UINT64 bbbd, bbba;
            UINT64 trxpd, trxpa;
            UINT64 trxrd, trxra;
            UINT64 trxdd, trxda;
            UINT64 tag2, reg2;
            UINT64 dma2, pad2;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma1 = DMA_TAG_CNT | 6;
        p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
        p->reg1 = SCE_GIF_PACKED_AD;
        p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, cbase, 1, SCE_GS_PSMCT32);
        p->bbba = SCE_GS_BITBLTBUF;
        p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
        p->trxpa = SCE_GS_TRXPOS;
        p->trxrd = SCE_GS_SET_TRXREG(16, 16);
        p->trxra = SCE_GS_TRXREG;
        p->trxdd = SCE_GS_SET_TRXDIR(0);
        p->trxda = SCE_GS_TRXDIR;
        p->tag2 = SCE_GIF_SET_TAG(64, 0, 0, 0, 2, 0);
        p->dma2 = DMA_TAG_REF | 64 | ((UINT64) ((UINT32) ht + ht->pal) << 32);
        gt->cbp = cbase;
        gt->cpsm = SCE_GS_PSMCT32;
    }

    j0 = ht->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        if (t->img) {
            int psm, qwc, twh, xwh;
            struct {
                UINT64 dma1, pad1;
                UINT64 tag1, reg1;
                UINT64 bbbd, bbba;
                UINT64 trxpd, trxpa;
                UINT64 trxrd, trxra;
                UINT64 trxdd, trxda;
                UINT64 tag2, reg2;
                UINT64 dma2, pad2;
                UINT64 dma3, pad3;
                UINT64 tag3, reg3;
                UINT64 texfd, texfa;
                UINT64 tex0d, tex0a;
            } *p = p0;

            p0 = (UINT8 *) p0 + sizeof(*p);
            // The transfer uses 32-bit pixels, so an indexed texture has twice the width and height of the transfer.
            switch (t->typ) {
            case 0:
                psm = SCE_GS_PSMCT32;
                twh = 3;
                xwh = 3;
                qwc = 16;
                break;
            case 1:
                psm = SCE_GS_PSMT8;
                twh = 4;
                xwh = 3;
                qwc = 16;
                break;
            case 2:
                psm = SCE_GS_PSMCT32;
                twh = 4;
                xwh = 4;
                qwc = 64;
                break;
            case 3:
                psm = SCE_GS_PSMT8;
                twh = 5;
                xwh = 4;
                qwc = 64;
                break;
            case 4:
                psm = SCE_GS_PSMCT32;
                twh = 5;
                xwh = 5;
                qwc = 256;
                break;
            case 5:
                psm = SCE_GS_PSMT8;
                twh = 6;
                xwh = 5;
                qwc = 256;
                break;
            }

            gt->tbp = tbase;
            gt->tbw = 1;
            gt->tpsm = psm;
            gt->tw = twh;
            gt->th = twh;
            gt->fw = 1.0f;
            gt->fh = 1.0f;

            p->dma1 = DMA_TAG_CNT | 6;
            p->tag1 = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
            p->reg1 = SCE_GIF_PACKED_AD;
            p->bbbd = SCE_GS_SET_BITBLTBUF(0, 0, 0, tbase, 1, SCE_GS_PSMCT32);
            p->bbba = SCE_GS_BITBLTBUF;
            p->trxpd = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
            p->trxpa = SCE_GS_TRXPOS;
            p->trxrd = SCE_GS_SET_TRXREG(1 << xwh, 1 << xwh);
            p->trxra = SCE_GS_TRXREG;
            p->trxdd = SCE_GS_SET_TRXDIR(0);
            p->trxda = SCE_GS_TRXDIR;
            p->tag2 = SCE_GIF_SET_TAG(qwc, 0, 0, 0, 2, 0);
            p->dma2 = (UINT64) qwc | DMA_TAG_REF | ((UINT64) ((UINT32) ht + t->img) << 32);

            p->dma3 = DMA_TAG_CNT | 3;
            p->tag3 = SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1);
            p->reg3 = SCE_GIF_PACKED_AD;
            p->texfa = SCE_GS_TEXFLUSH;
            p->tex0d = SCE_GS_SET_TEX0(gt->tbp, gt->tbw, gt->tpsm, gt->tw, gt->th, gt->tcc, gt->tfx,
                    gt->cbp, gt->cpsm, gt->csm, gt->csa, gt->cld);
            p->tex0a = SCE_GS_TEX0_1;
        }

        j1 = t->nv;
        for (i1 = 0; i1 < j1; i1++, vt += 4) {
            struct {
                UINT64 dma, pad;
                UINT64 tag1, reg1;
                UINT64 prim;
                UINT8 r0, g0, b0, a0;
                float q0;
                float s0, t0;
                UINT16 x0, y0;
                UINT32 z0;
                float s1, t1;
                UINT16 x1, y1;
                UINT32 z1;
                float s2, t2;
                UINT16 x2, y2;
                UINT32 z2;
                float s3, t3;
                UINT16 x3, y3;
                UINT32 z3;
            } *p;

            if (vt->f) {
                continue;
            }
            p = p0;
            p0 = (UINT8 *) p0 + sizeof(*p);
            p->dma = DMA_TAG_CNT | 6;
            p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 10);
            p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4)
                    | (SCE_GS_ST << 8) | (SCE_GS_XYZ2 << 12)
                    | (SCE_GS_ST << 16) | (SCE_GS_XYZ2 << 20)
                    | (SCE_GS_ST << 24) | (SCE_GS_XYZ2 << 28)
                    | ((UINT64) SCE_GS_ST << 32) | ((UINT64) SCE_GS_XYZ2 << 36);
            p->prim = SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 0, 0, 0);
            p->q0 = 1.0f;
            *(UINT32 *) &p->r0 = col;
            p->z0 = p->z1 = p->z2 = p->z3 = -vt[0].z;
            p->x0 = vt[0].x;
            p->y0 = vt[0].y;
            p->x1 = vt[1].x;
            p->y1 = vt[1].y;
            p->x2 = vt[2].x;
            p->y2 = vt[2].y;
            p->x3 = vt[3].x;
            p->y3 = vt[3].y;

            if (amf & AMF_Z) {
                p->s0 = p->s2 = 0.0f;
                p->s1 = p->s3 = 1.0f;
                p->t0 = p->t1 = 0.0f;
                p->t2 = p->t3 = 1.0f;
            } else {
                p->s0 = vt[0].s;
                p->t0 = vt[0].t;
                p->s1 = vt[1].s;
                p->t1 = vt[1].t;
                p->s2 = vt[2].s;
                p->t2 = vt[2].t;
                p->s3 = vt[3].s;
                p->t3 = vt[3].t;
            }
        }
    }

    return p0;
}

/*
================
_term_dma

Closes the DMA chain with an empty GIF packet and returns the address past its two quadwords
================
*/
void *_term_dma(void *p0)
{
    {
        struct {
            UINT64 dma, pad;
            UINT64 tag, reg;
        } *p = p0;

        p0 = (UINT8 *) p0 + sizeof(*p);
        p->dma = DMA_TAG_END | 1;
        p->tag = SCE_GIF_SET_TAG(0, 1, 0, 0, 1, 1);
    }

    return p0;
}

/*
================
_dmasize

Returns the number of quadwords to reserve for one command.
Returns zero for unsupported modes and for commands that select a texture or palette already in graphics memory.
================
*/
static int _dmasize(GRBC *cel)
{
    int amf = cel->mode >> 8;

    switch (cel->mode & 0xFF) {
    case GRB_BGN:
        return _bgn_size(cel);
    case GRB_REG:
        return _reg_size(cel);
    case GRB_TEX:
        return _tex_size(cel);
    case GRB_CLT:
        return _clt_size(cel);
    case GRB_FONT:
        return _font_size(cel);
    case GRB_TXS:
        return _txs_size(cel);
    case GRB_TXS4:
        return _txs4_size(cel);
    case GRB_LINE:
        switch (amf & (AMF_G | AMF_T)) {
        case 0:
            return _line_size(cel);
        case AMF_G:
            break;
        case AMF_T:
            break;
        }
        break;
    case GRB_RECT:
        switch (amf & (AMF_G | AMF_T)) {
        case 0:
            return _rect_size(cel);
        case AMF_G:
            return _rect_g_size(cel);
        case AMF_T:
            return _rect_t_size(cel);
        }
        break;
    case GRB_TRI:
        switch (amf & (AMF_G | AMF_T)) {
        case 0:
            return _pol3_size(cel);
        case AMF_G:
            return _pol3_g_size(cel);
        case AMF_T:
            break;
        }
        break;
    case GRB_QUAD:
        switch (amf & (AMF_G | AMF_T)) {
        case 0:
            return _pol4_size(cel);
        case AMF_G:
            break;
        case AMF_T:
            return _pol4_t_size(cel);
        }
        break;
    case GRB_STRIP6:
        if ((amf & (AMF_G | AMF_T)) == AMF_G) {
            return _str6_g_size(cel);
        }
        break;
    case GRB_FAN9:
        if ((amf & (AMF_G | AMF_T)) == AMF_G) {
            return _fan9_g_size(cel);
        }
        break;
    case GRB_FAN:
        switch (amf & (AMF_G | AMF_T)) {
        case 0:
            return _fanx_f_size(cel);
        case AMF_G:
            return _fanx_g_size(cel);
        case AMF_T:
            break;
        }
        break;
    }

    return 0;
}

/*
================
_flush

Queues the scratchpad commands as a DMA chain and resets the batch.
If the header is invalid or the commands need no packet space, the batch is cleared without sending anything.
================
*/
static void _flush(GRBAT *gt)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int amf;
    int n;

    if (ct->magic == GRB_MAGIC) {
        if (ct->blk) {
            // Reserve two more quadwords for the end of the chain.
            void *p0 = get_packet(ct->blk + 2);
            void *p = UNCACHED(p0);

            for (n = ct->bct, cel = (GRBC *) (ct + 1); n; n--, cel++) {
                amf = cel->mode >> 8;
                switch (cel->mode & 0xFF) {
                case GRB_BGN:
                    p = _bgn_dma(cel, p);
                    break;
                case GRB_REG:
                    p = _reg_dma((GRBCREG *) cel, p);
                    break;
                case GRB_TEX:
                    p = _tex_dma(ct, (GRBCTEX *) cel, p);
                    break;
                case GRB_CLT:
                    p = _clt_dma(ct, (GRBCTEX *) cel, p);
                    break;
                case GRB_FONT:
                    p = _font_dma(ct, (GRBCTEX *) cel, p);
                    break;
                case GRB_QTEX:
                    _tex_chg(ct, (GRBCTEX *) cel);
                    break;
                case GRB_QCLT:
                    _clt_chg(ct, (GRBCTEX *) cel);
                    break;
                case GRB_TXS:
                    p = _txs_dma(cel, p, amf);
                    break;
                case GRB_TXS4:
                    p = _txs4_dma(cel, p, amf);
                    break;
                case GRB_LINE:
                    switch (amf & (AMF_G | AMF_T)) {
                    case 0:
                        p = _line_dma(cel, p, amf);
                        break;
                    case AMF_G:
                        break;
                    case AMF_T:
                        break;
                    }
                    break;
                case GRB_RECT:
                    switch (amf & (AMF_G | AMF_T)) {
                    case 0:
                        p = _rect_dma(cel, p, amf);
                        break;
                    case AMF_G:
                        p = _rect_g_dma(cel, p, amf);
                        break;
                    case AMF_T:
                        p = _rect_t_dma(cel, p, amf);
                        break;
                    }
                    break;
                case GRB_TRI:
                    switch (amf & (AMF_G | AMF_T)) {
                    case 0:
                        p = _pol3_dma(cel, p, amf);
                        break;
                    case AMF_G:
                        p = _pol3_g_dma(cel, p, amf);
                        break;
                    case AMF_T:
                        break;
                    }
                    break;
                case GRB_QUAD:
                    switch (amf & (AMF_G | AMF_T)) {
                    case 0:
                        p = _pol4_dma(cel, p, amf);
                        break;
                    case AMF_G:
                        break;
                    case AMF_T:
                        p = _pol4_t_dma(cel, p, amf);
                        break;
                    }
                    break;
                case GRB_STRIP6:
                    if ((amf & (AMF_G | AMF_T)) == AMF_G) {
                        p = _str6_g_dma(cel, p, amf);
                    }
                    break;
                case GRB_FAN9:
                    if ((amf & (AMF_G | AMF_T)) == AMF_G) {
                        p = _fan9_g_dma(cel, p, amf);
                    }
                    break;
                case GRB_FAN:
                    switch (amf & (AMF_G | AMF_T)) {
                    case 0:
                        p = _fanx_f_dma(cel, p, amf);
                        break;
                    case AMF_G:
                        p = _fanx_g_dma(cel, p, amf);
                        break;
                    case AMF_T:
                        break;
                    }
                    break;
                }
            }

            _term_dma(p);
            add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, p0);
        }
    }

    _reset();
}

/*
================
_check

Makes room for the next command by resetting an invalid batch or flushing a full scratchpad
================
*/
static void _check(GRBCT *ct)
{
    if (ct->magic != GRB_MAGIC) {
        _reset();
    } else if ((UINT32) ct->b >= SCRATCHPAD + 0x4000) {
        _flush(&grbat);
    }
}

/*
================
_check2

Flushes the earlier commands if adding this one would take the batch past 3840 quadwords before the end tag.
Returns the command's address in the new batch or its original address if it fits.
================
*/
static void *_check2(GRBCT *ct, GRBC *cel, int blk)
{
    if (ct->blk + blk > GRB_MAXBLK) {
        u_long128 *bcel = (u_long128 *) cel;

        _flush(&grbat);
        cel = ct->b;
        *(u_long128 *) cel = *bcel;
    }
    return cel;
}

/*
================
GRBAT_set_bgn

Queues the initial graphics settings for the drawing commands that follow
================
*/
void GRBAT_set_bgn(void)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBCBGN *cel;
    int blk;

    _check(ct);
    cel = (GRBCBGN *) ct->b;
    cel->mode = GRB_BGN;
    blk = _dmasize((GRBC *) cel);
    cel = _check2(ct, (GRBC *) cel, blk);
    ct->b = (GRBC *) (cel + 1);
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_reg

Queues a single graphics register write at this point in the batch
================
*/
void GRBAT_set_reg(int reg, UINT64 d)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBCREG *cel;
    int blk;

    _check(ct);
    cel = (GRBCREG *) ct->b;
    cel->mode = GRB_REG;
    cel->reg = reg;
    cel->d = d;
    blk = _dmasize((GRBC *) cel);
    cel = _check2(ct, (GRBC *) cel, blk);
    ct->b = (GRBC *) (cel + 1);
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_tex

Queues an image for upload at offset dbp in the texture area.
The width and height in pixels are 1 << tw and 1 << th.
The image must stay in memory until the transfer finishes.
================
*/
void GRBAT_set_tex(void *tex, int dpsm, int dbp, int dbw, int tw, int th)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;    // our name
    GRBCTEX *cel;
    int w = 1 << tw, h = 1 << th;
    int blk;

    _check(ct);
    cel = (GRBCTEX *) ct->b;
    cel->mode = GRB_TEX;
    cel->dpsm = dpsm;
    cel->dbp = dbp;
    cel->dbw = dbw;
    cel->tw = tw;
    cel->th = th;
    cel->tex = tex;

    // Count quadwords of image data. The 24-bit formats use the same count as the 32-bit formats.
    switch (cel->dpsm) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMCT24:
    case SCE_GS_PSMZ32:
    case SCE_GS_PSMZ24:
        cel->qwc = (UINT32) w * h >> 2;
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S:
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        cel->qwc = (UINT32) w * h >> 3;
        break;
    case SCE_GS_PSMT8:
        cel->qwc = (UINT32) w * h >> 4;
        break;
    case SCE_GS_PSMT4:
        cel->qwc = (UINT32) w * h >> 5;
        break;
    }

    blk = _dmasize((GRBC *) cel);
    cel = _check2(ct, (GRBC *) cel, blk);
    ct->b = (GRBC *) (cel + 1);
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_qtex

Selects the image already at offset dbp in the texture area for subsequent drawing.
The width and height in pixels are 1 << tw and 1 << th.
================
*/
void GRBAT_set_qtex(int dpsm, int dbp, int dbw, int tw, int th)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBCTEX *cel;

    _check(ct);
    cel = (GRBCTEX *) ct->b;
    cel->mode = GRB_QTEX;
    cel->dpsm = dpsm;
    cel->dbp = dbp;
    cel->dbw = dbw;
    cel->tw = tw;
    cel->th = th;
    ct->b = (GRBC *) (cel + 1);
    ct->bct++;
}

/*
================
GRBAT_set_txsimg

Queues TXS image cel at offset dbp in the texture area, with its palette first if present.
The image must have type 0 through 5. Keep the TXS data in memory until the transfers finish.
================
*/
void GRBAT_set_txsimg(void *txs, int cel, int dbp)
{
    TXSHEAD *ht = txs;
    TXSTEX *tex = (TXSTEX *) ((UINT8 *) ht + ht->tex);
    int dpsm, tw, th;

    GRBAT_set_txsclt(ht);
    tex += cel;

    // Each pair of image types uses the same dimensions for the 32-bit transfer.
    switch (tex->typ) {
    case 0:
        th = tw = 3;
        break;
    case 1:
        th = tw = 3;
        break;
    case 2:
        th = tw = 4;
        break;
    case 3:
        th = tw = 4;
        break;
    case 4:
        th = tw = 5;
        break;
    case 5:
        th = tw = 5;
        break;
    }
    dpsm = SCE_GS_PSMCT32;

    GRBAT_set_tex((UINT8 *) ht + tex->img, dpsm, dbp, 1, tw, th);

    // For drawing, each 32-bit word holds either one colour or four palette indices.
    switch (tex->typ) {
    case 0:
        dpsm = SCE_GS_PSMCT32;
        th = tw = 3;
        break;
    case 1:
        dpsm = SCE_GS_PSMT8;
        th = tw = 4;
        break;
    case 2:
        dpsm = SCE_GS_PSMCT32;
        th = tw = 4;
        break;
    case 3:
        dpsm = SCE_GS_PSMT8;
        th = tw = 5;
        break;
    case 4:
        dpsm = SCE_GS_PSMCT32;
        th = tw = 5;
        break;
    case 5:
        dpsm = SCE_GS_PSMT8;
        th = tw = 6;
        break;
    }
    GRBAT_set_qtex(dpsm, dbp, 1, tw, th);
}

/*
================
GRBAT_set_clt

Queues a palette for upload at offset dbp in the palette area.
The table has 1 << tw colours per row and 1 << th rows.
The colours must stay in memory until the transfer finishes.
================
*/
void GRBAT_set_clt(void *tex, int dpsm, int dbp, int dbw, int tw, int th)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;    // our name
    GRBCTEX *cel;
    int w = 1 << tw, h = 1 << th;
    int blk;

    _check(ct);
    cel = (GRBCTEX *) ct->b;
    cel->mode = GRB_CLT;
    cel->dpsm = dpsm;
    cel->dbp = dbp;
    cel->dbw = dbw;
    cel->tw = tw;
    cel->th = th;
    cel->tex = tex;

    switch (cel->dpsm) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMCT24:
    case SCE_GS_PSMZ32:
    case SCE_GS_PSMZ24:
        cel->qwc = (UINT32) w * h >> 2;
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S:
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        cel->qwc = (UINT32) w * h >> 3;
        break;
    case SCE_GS_PSMT8:
        cel->qwc = (UINT32) w * h >> 4;
        break;
    case SCE_GS_PSMT4:
        cel->qwc = (UINT32) w * h >> 5;
        break;
    }

    blk = _dmasize((GRBC *) cel);
    cel = _check2(ct, (GRBC *) cel, blk);
    ct->b = (GRBC *) (cel + 1);
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_qclt

Selects a palette already in graphics memory for subsequent drawing.
Only the offset dbp and the colour format dpsm affect drawing.
================
*/
void GRBAT_set_qclt(int dpsm, int dbp, int dbw, int tw, int th)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBCTEX *cel;

    _check(ct);
    cel = (GRBCTEX *) ct->b;
    cel->mode = GRB_QCLT;
    cel->dpsm = dpsm;
    cel->dbp = dbp;
    cel->dbw = dbw;
    cel->tw = tw;
    cel->th = th;
    ct->b = (GRBC *) (cel + 1);
    ct->bct++;
}

/*
================
GRBAT_set_txsclt

Queues a palette upload if the TXS file contains a palette
================
*/
void GRBAT_set_txsclt(void *txs)
{
    TXSHEAD *ht = txs;    // our name

    if (ht->pal) {
        // BUG: the last two arguments are exponents. With 16 the number of pixels, 1 << 32, becomes 0 and no colour is sent
        GRBAT_set_clt((UINT8 *) ht + ht->pal, SCE_GS_PSMCT32, 0, 1, 16, 16);
    }
}

/*
================
GRBAT_set_font

Queues a four-bit glyph as the texture for subsequent drawing.
Its width and height are in pixels, with an even width and a maximum size of 32 by 32.
The image must stay in memory until the batch is flushed.
================
*/
void GRBAT_set_font(void *img, int dbp, int w, int h)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBCTEX *cel;
    int blk;

    _check(ct);
    cel = (GRBCTEX *) ct->b;
    cel->mode = GRB_FONT;
    cel->dbp = dbp;
    cel->tw = w;
    cel->th = h;
    cel->tex = img;

    blk = _dmasize((GRBC *) cel);
    cel = _check2(ct, (GRBC *) cel, blk);
    ct->b = (GRBC *) (cel + 1);
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_txs

Queues TXS images as rectangles tinted with col. Each pair of vertices gives two opposite corners.
Keep the vertices until the batch is flushed and the TXS data until the transfers finish.
================
*/
void GRBAT_set_txs(void *vtx, void *txs, int col)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = GRB_TXS;
    cel->vtx = vtx;
    cel->col = col;
    cel->tex = txs;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_txsa

Queues TXS images as rectangles given by pairs of opposite corners.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed and the TXS data until the transfers finish.
================
*/
void GRBAT_set_txsa(void *vtx, void *txs, int col, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = GRB_TXS | GRB_AMF(AMF_A);
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    cel->tex = txs;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_txs4

Queues TXS images as quadrilaterals tinted with col. Each group of four vertices gives the corners in triangle strip order.
Keep the vertices until the batch is flushed and the TXS data until the transfers finish.
================
*/
void GRBAT_set_txs4(void *vtx, void *txs, int col)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = GRB_TXS4;
    cel->vtx = vtx;
    cel->col = col;
    cel->tex = txs;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_txs4a

Queues TXS images as quadrilaterals with four vertices each in triangle strip order.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed and the TXS data until the transfers finish.
================
*/
void GRBAT_set_txs4a(void *vtx, void *txs, int col, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = GRB_TXS4 | GRB_AMF(AMF_A);
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    cel->tex = txs;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_f

Queues a line, rectangle, triangle or quadrilateral in one colour.
The vertices must stay in memory until the batch is flushed.
================
*/
void GRBAT_set_f(void *vtx, int mode, int col)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_g

Queues a shape shaded between the vertex colours in colt.
A rectangle takes two opposite corners and four colours, one for each corner.
Keep both arrays until the batch is flushed.
================
*/
void GRBAT_set_g(void *vtx, int mode, void *colt)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_fa

Queues a shape in one colour. The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_set_fa(void *vtx, int mode, int col, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_ga

Queues a shaded shape. The value of alp scales the opacity of each colour in colt, with 128 leaving it unchanged.
Keep the vertices and colours until the batch is flushed.
================
*/
void GRBAT_set_ga(void *vtx, int mode, void *colt, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_ft

Queues a textured rectangle or quadrilateral tinted with col.
The texture coordinates in vtx select the part of the image to draw.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_set_ft(void *vtx, int mode, int col)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    mode |= GRB_AMF(AMF_T);
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_ftz

Queues the whole texture on a rectangle or quadrilateral tinted with col.
The texture coordinates in vtx are ignored.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_set_ftz(void *vtx, int mode, int col)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    mode |= GRB_AMF(AMF_Z | AMF_T);
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_gt

Queues a request to shade a textured shape with the vertex colours in colt.
The batch skips this combination, so no shape appears.
================
*/
void GRBAT_set_gt(void *vtx, int mode, void *colt)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_T);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_gtz

Queues a request to shade the whole texture with the vertex colours in colt.
The batch skips this combination, so no shape appears.
================
*/
void GRBAT_set_gtz(void *vtx, int mode, void *colt)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_G | AMF_T);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_fta

Queues a rectangle or quadrilateral using the texture coordinates in vtx.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_set_fta(void *vtx, int mode, int col, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_ftaz

Queues the whole texture on a rectangle or quadrilateral.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_set_ftaz(void *vtx, int mode, int col, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_gta

Queues a request to shade a textured shape with alp scaling the opacity of each vertex colour.
The batch skips this combination, so no shape appears.
================
*/
void GRBAT_set_gta(void *vtx, int mode, void *colt, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_set_gtaz

Queues a request to shade the whole texture with alp scaling the opacity of each vertex colour.
The batch skips this combination, so no shape appears.
================
*/
void GRBAT_set_gtaz(void *vtx, int mode, void *colt, int alp)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_G | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_f

Queues a shape in one colour. GRB_FAN draws a triangle fan with vts vertices, starting at the centre.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_f(void *vtx, int mode, int col, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_g

Queues a shape shaded between the colours in colt.
GRB_FAN draws a triangle fan with vts vertices and one colour per vertex.
Keep both arrays until the batch is flushed.
================
*/
void GRBAT_setv_g(void *vtx, int mode, void *colt, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_fa

Queues a shape in one colour, using vts vertices for GRB_FAN.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_fa(void *vtx, int mode, int col, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_ga

Queues a shaded shape, using vts vertices for GRB_FAN.
The value of alp scales the opacity of each colour in colt, with 128 leaving it unchanged.
Keep the vertices and colours until the batch is flushed.
================
*/
void GRBAT_setv_ga(void *vtx, int mode, void *colt, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_ft

Queues a textured rectangle or quadrilateral tinted with col, using the texture coordinates in vtx.
Both shapes ignore vts. Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_ft(void *vtx, int mode, int col, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    mode |= GRB_AMF(AMF_T);
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_ftz

Queues the whole texture on a rectangle or quadrilateral tinted with col.
Both shapes ignore vts and the texture coordinates in vtx. Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_ftz(void *vtx, int mode, int col, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    cel = ct->b;
    mode |= GRB_AMF(AMF_Z | AMF_T);
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_gt

Queues a request to shade a textured shape with the vertex colours in colt.
The batch skips this combination for any vertex count, so no shape appears.
================
*/
void GRBAT_setv_gt(void *vtx, int mode, void *colt, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_T);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_gtz

Queues a request to shade the whole texture with the vertex colours in colt.
The batch skips this combination for any vertex count, so no shape appears.
================
*/
void GRBAT_setv_gtz(void *vtx, int mode, void *colt, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_G | AMF_T);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_fta

Queues a rectangle or quadrilateral using the texture coordinates in vtx, regardless of the vertex count vts.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_fta(void *vtx, int mode, int col, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_ftaz

Queues the whole texture on a rectangle or quadrilateral, ignoring vts and the texture coordinates in vtx.
The value of alp scales the opacity of col, with 128 leaving it unchanged.
Keep the vertices until the batch is flushed.
================
*/
void GRBAT_setv_ftaz(void *vtx, int mode, int col, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = col;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_gta

Queues a request to shade a textured shape with alp scaling the opacity of each vertex colour.
The batch skips this combination for any vertex count, so no shape appears.
================
*/
void GRBAT_setv_gta(void *vtx, int mode, void *colt, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_G | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_setv_gtaz

Queues a request to shade the whole texture with alp scaling the opacity of each vertex colour.
The batch skips this combination for any vertex count, so no shape appears.
================
*/
void GRBAT_setv_gtaz(void *vtx, int mode, void *colt, int alp, int vts)
{
    GRBCT *ct = (GRBCT *) SCRATCHPAD;
    GRBC *cel;
    int blk;

    _check(ct);
    mode |= GRB_AMF(AMF_Z | AMF_G | AMF_T | AMF_A);
    cel = ct->b;
    cel->mode = mode;
    cel->vtx = vtx;
    cel->col = (UINT32) colt;
    cel->a = alp;
    cel->vts = vts;
    blk = _dmasize(cel);
    cel = _check2(ct, cel, blk);
    ct->b = cel + 1;
    ct->blk += blk;
    ct->bct++;
}

/*
================
GRBAT_init

Reserves space for textures and palettes in graphics memory and queues the font palette for upload
================
*/
void GRBAT_init(void)
{
    _init(&grbat);
}

/*
================
GRBAT_reset

Discards pending drawing commands and starts an empty batch
================
*/
void GRBAT_reset(void)
{
    _reset();
}

/*
================
GRBAT_flush

Queues the batch for drawing and starts a fresh one.
Images and palettes sent by reference must stay in memory until their transfers finish.
================
*/
void GRBAT_flush(void)
{
    _flush(&grbat);
}
