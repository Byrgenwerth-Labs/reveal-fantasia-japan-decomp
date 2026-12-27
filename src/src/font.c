// font.c -- loads fonts, lays out text and draws dialogue and choice windows

#include "common.h"

static void *_getletpt(FONTDATA *ft, UINT32 ku, UINT32 ten);
static void _create(FontContainer *fp, int bank, void *data);
static void _newcell(FONTWV *vp);
static FONTCELL *_getcell(FONTWV *vp);
static void _setcell(FontContainer *fp, FONTATTR *ap, int code, FONTCELL *cp);
static void _staticlet(FontContainer *fp, FONTWV *vp, FONTATTR *ap, FONTCELL *cp);
static void _staticcls(FontContainer *fp, FONTWV *vp, FONTCELL *cmd);

/*
================
_getletpt

Returns the glyph for row ku and column ten, using the fallback glyph for a missing entry.
Row zero holds single-byte characters. In the other rows the caller must supply a valid column.
================
*/
static void *_getletpt(FONTDATA *ft, UINT32 ku, UINT32 ten)
{
    void *d;

    if (ku == 0) {
        d = ft->bp[0];
        if (d) {
            if (ten < 0x20) {
                d = NULL;
            } else if (ten < 0x7F) {
                d = ((void **) d)[ten - 0x20];
            } else if (ten < 0xA0) {
                d = NULL;
            } else if (ten < 0xE0) {
                d = ((void **) d)[ten - 0x40];
            } else {
                d = NULL;
            }
        }
    } else if (ku < 95) {
        d = ft->bp[ku];
        if (d) {
            d = ((void **) d)[ten];
        }
    } else {
        d = NULL;
    }
    return d ? d : ft->bp[95];
}

/*
================
FNT_getletpt

Returns a glyph or its fallback from bank 0, which must be loaded first.
Pass a single-byte code in ten for row zero. Otherwise ku and ten both run from 1 to 94.
================
*/
void *FNT_getletpt(FontContainer *fp, int bank, int ku, int ten)
{
    return _getletpt(fp->font[bank], ku, ten);
}

/*
================
_create

Turns the font file's row and glyph offsets into pointers in place. Once converted, the font must stay at the same address.
================
*/
static void _create(FontContainer *fp, int bank, void *data)
{
    FONTDATA *ht = data;
    int i;
    int j;

    if (!(ht->f & 0x80)) {
        int k;
        void *p;

        ht->f |= 0x80;

        // Row zero has its own table for single-byte characters.
        k = ((int *) ht->bp)[0];
        if (k) {
            ht->bp[0] = p = (UINT8 *) ht + k;
            for (i = 0; i < 160; i++) {
                if (((int *) p)[i]) {
                    void *t = (UINT8 *) ht + ((int *) p)[i];

                    ((void **) p)[i] = t;
                }
            }
        }

        for (j = 1; j < 95; j++) {
            k = ((int *) ht->bp)[j];
            if (k) {
                ht->bp[j] = p = (UINT8 *) ht + k;
                for (i = 1; i < 95; i++) {
                    if (((int *) p)[i]) {
                        void *t = (UINT8 *) ht + ((int *) p)[i];

                        ((void **) p)[i] = t;
                    }
                }
            }
        }

        // The last entry points straight to the fallback glyph.
        k = ((int *) ht->bp)[95];
        if (k) {
            void *t = (UINT8 *) ht + k;

            ht->bp[95] = t;
        }
    }
}

/*
================
FNT_init

Returns a new font container with the default text window, colours and texture. Call FNT_load to supply the glyphs.
================
*/
FontContainer *FNT_init(void)
{
    FontContainer *fp;

    fp = Z_Alloc(sizeof(FontContainer));
    memset(fp, 0, sizeof(FontContainer));

    fp->lbank = fp->lku = fp->lten = 0xFF;
    fp->lw = fp->lh = 0;

    {
        FONTWV *vp = &fp->wv;

        vp->cell = vp->link = vp->hook = NULL;
        vp->x0 = 0;
        vp->y0 = 0;
        vp->x1 = 620 * 16;
        vp->y1 = 400 * 8;

        vp->sx = 0;
        vp->sy = 0;
        vp->ox = -310 * 16;
        vp->oy = -200 * 8;

        vp->f = 0;
        vp->sel = 0;
        vp->wait = 0;
        vp->ucel = 0xFFFF;

        vp->nf.x = 0x8000;
        vp->nf.y = 0x8000;
        vp->nf.w = 256;
        vp->nf.h = 256;
        vp->nf.z = 0xFFFFF0;
        vp->lf.x = vp->lf.y = vp->lf.z = 999999;
        vp->lf.w = vp->lf.h = 256;

        vp->nf.r = vp->nf.g = vp->nf.b = vp->nf.a = 128;
        vp->lf.r = vp->lf.g = vp->lf.b = vp->lf.a = 0;
    }

    {
        FONTATTR *ap = &fp->attr;

        ap->x = ap->ind = 0;
        ap->y = 0;
        ap->zd = 0;
        ap->w = ap->h = 256;
        ap->sx = ap->sy = 1;
        ap->gx = ap->gy = 0;

        *(UINT32 *) &ap->r0 = 0x80C8C8C8;
        *(UINT32 *) &ap->r1 = 0x40000000;
        *(UINT32 *) &ap->r2 = 0x804040FF;

        ap->bank = 0;
        ap->line = 1;
        ap->ita = 128;
        ap->end = 620 * 16;
        ap->wv = &fp->wv;
        ap->crh = 24;
        ap->ref = 0;
        ap->f = 0x10;
    }

    {
        void *buf;
        int fd;
        int len;

        fd = FS_open(&menutexdata[1], SCE_RDONLY);
        len = FS_filelength(fd);
        buf = Z_Alloc(len);
        FS_read(fd, buf, len);
        FS_close(fd);
        fp->texd = buf;

        {
            // The first word counts the texture offsets that follow it.
            UINT32 *p = (UINT32 *) buf + 1;
            int i;
            int j = *(UINT32 *) buf;

            for (i = 0; i < j; i++, p++) {
                *p = (UINT32) buf + *p;
            }
        }

        {
            TextureInfo *tt;
            int i;

            for (i = 0, tt = fp->tex; i < 1; i++, tt++) {
                // BUG: The loop above has made a pointer of the offset already. The file's address is added a second time here, so bt points
                // elsewhere.
                PS2BMPHEADER *bt = fp->texd + ((UINT32 *) fp->texd)[i + 1];

                tt->width = bt->width;
                tt->height = bt->height;
                tt->bpp = bt->bpp;
                tt->mid = 1;
                tt->fmt = bt->fmt;
                tt->imagesize = bt->size;
                tt->handle = -1;
                tt->data = bt + 1;
                tt->tcache = NULL;
                tt->w32 = bt->width;
                tt->h32 = bt->height;
                tt->blksize = (bt->size + 255) >> 8;
            }
        }
    }
    return fp;
}

/*
================
FNT_rel

Frees the font container, its font and its texture. Call FNT_relcell first for any windows that still have cells.
================
*/
void FNT_rel(FontContainer *fp)
{
    int i;

    for (i = 0; i < 1; i++) {
        if (fp->font[i]) {
            Z_Free(fp->font[i]);
        }
    }
    if (fp->texd) {
        Z_Free(fp->texd);
    }
    Z_Free(fp);
}

/*
================
FNT_load

Loads a font from disc. The container has room for bank 0 only. Free the previous font with FNT_kill before replacing it.
================
*/
void FNT_load(FontContainer *fp, int bank, cdDesc *filename)
{
    INT32 fd;
    void *data;
    int len;

    fd = FS_open(filename, SCE_RDONLY);
    len = FS_filelength(fd);
    data = Z_Alloc(len);
    FS_read(fd, data, len);
    FS_close(fd);

    _create(fp, bank, data);
    fp->font[bank] = data;
}

/*
================
FNT_kill

Frees the font in a bank and leaves the bank empty
================
*/
void FNT_kill(FontContainer *fp, int bank)
{
    if (fp->font[bank]) {
        Z_Free(fp->font[bank]);
        fp->font[bank] = NULL;
    }
}

/*
================
_newcell

Adds space for 256 more characters or commands. The first cell of each block holds the link to the next block.
================
*/
static void _newcell(FONTWV *vp)
{
    FONTCELL *cp;
    int i;

    // This is eleven times as much as the 256 cells need.
    cp = Z_Alloc(256 * 11 * sizeof(FONTCELL));
    if (vp->cell) {
        ((FONTCELL *) vp->cell)->link = cp;
    } else {
        vp->link = cp;
    }
    vp->cell = cp;
    cp->link = NULL;

    vp->ucel = 0;
    for (i = 0; i < 256; i++, cp++) {
        cp->f = 0x80;
    }
}

/*
================
_getcell

Reserves and returns the next cell for a character or command, starting a new block if needed
================
*/
static FONTCELL *_getcell(FONTWV *vp)
{
    FONTCELL *cp;

    if (vp->ucel >= 256) {
        _newcell(vp);
    }
    cp = &((FONTCELL *) vp->cell)[vp->ucel];
    cp->wv = vp;
    vp->ucel++;
    return cp;
}

/*
================
FNT_relcell

Frees all the window's blocks of characters and commands. The next character or command starts a fresh block.
================
*/
void FNT_relcell(FONTWV *vp)
{
    FONTCELL *cp = vp->link;
    FONTCELL *ncp;

    while (cp) {
        ncp = cp->link;
        Z_Free(cp);
        cp = ncp;
    }
    vp->cell = NULL;
    vp->link = NULL;
    vp->ucel = 0xFFFF;
}

/*
================
FNT_updwincol

Converts the nine background colours from HSVA to RGBA and repeats the second colour at the end
================
*/
void FNT_updwincol(FONTWV *vp)
{
    int i;

    for (i = 0; i < 9; i++) {
        *(UINT32 *) vp->rgba[i] = MISC_hsv24(vp->hsva[i][0], vp->hsva[i][1], vp->hsva[i][2]);
        vp->rgba[i][3] = vp->hsva[i][3] >> 5;
    }
    *(UINT32 *) vp->rgba[9] = *(UINT32 *) vp->rgba[1];
}

/*
================
FNT_winsetup2

Sets up the text attributes and a window tw pixels wide and th pixels high. Pass NULL for vp to set up the attributes alone.
Free the old cells with FNT_relcell before reusing a window.
================
*/
void FNT_winsetup2(FONTATTR *ap, FONTWV *vp, int x, int y, int tw, int th, int fw, int fh, int sw, int sh, int gx, int gy)
{
    GAMECNF *cnf = pWorld ? pWorld->cnf : NULL;

    ap->x = ap->y = 0;
    ap->w = ap->h = 256;
    ap->zd = 0;
    ap->sx = ap->sy = 1;
    ap->gx = gx;
    ap->gy = gy;

    *(UINT32 *) &ap->r0 = 0x80C8C8C8;
    *(UINT32 *) &ap->r1 = 0x40000000;
    *(UINT32 *) &ap->r2 = 0x805050FF;

    if (vp) {
        vp->cell = NULL;
        vp->link = NULL;
        vp->hook = NULL;

        // Text coordinates use 16 units per pixel across and 8 per pixel down.
        vp->x0 = vp->y0 = 0;
        vp->x1 = tw * 16;
        vp->y1 = th * 8;

        vp->sx = vp->sy = 0;
        vp->ox = -(tw << 3);
        vp->oy = -(th << 2);

        vp->f = 0;
        vp->sel = 0;
        vp->wait = 0;
        vp->ucel = 0xFFFF;
        vp->lwait = cnf ? cnf->lwait : 1;
        vp->time = 0;
        vp->cy = (fh + gy) * 8;
        vp->ch = fh * 8;
        vp->bear = 0;

        vp->nf.x = (x << 4) + (0x8000 - (sw << 3)) + (tw << 3);
        vp->nf.y = (y << 4) + (0x8000 - (sh << 3)) + (th << 2);
        vp->nf.w = 256;
        vp->nf.h = 256;
        vp->nf.z = 0xFFFFF0;
        vp->lf.x = vp->lf.y = vp->lf.z = 999999;
        vp->lf.w = vp->lf.h = 256;

        vp->nf.r = vp->nf.g = vp->nf.b = vp->nf.a = 128;
        vp->lf.r = vp->lf.g = vp->lf.b = vp->lf.a = 0;

        vp->name = NULL;
    }

    ap->bank = 0;
    ap->line = 1;
    ap->ita = 128;
    ap->ind = 0;
    ap->end = tw * 16;
    ap->wv = vp;
    ap->crh = fh;
    ap->ref = 0;
    ap->f = 0x10;

    if (vp) {
        if (cnf) {
            memcpy(vp->hsva, cnf->wcol, sizeof(vp->hsva));
        } else {
            memset(vp->hsva, 0, sizeof(vp->hsva));
        }
        FNT_updwincol(vp);
    }
}

/*
================
FNT_winsetup

Sets up a window w characters wide and h lines high, allowing for the gaps between characters and lines
================
*/
void FNT_winsetup(FONTATTR *ap, FONTWV *vp, int x, int y, int w, int h, int fw, int fh, int sw, int sh, int gx, int gy)
{
    FNT_winsetup2(ap, vp, x, y, w * (fw + gx), h * (fh + gy), fw, fh, sw, sh, gx, gy);
}

/*
================
FNT_resetreg

Leaves the font and window unchanged
================
*/
void FNT_resetreg(FontContainer *fp, FONTWV *vp)
{
}

/*
================
FNT_cr

Starts the next line at the current indent, advancing by the scaled line height plus the gap between lines
================
*/
void FNT_cr(FontContainer *fp, FONTATTR *ap)
{
    ap->y += ((ap->crh * ap->h >> 8) + ap->gy) << 3;
    ap->x = ap->ind;
    ap->crh = fp->lh;
}

/*
================
FNT_cls

Mode 0 clears the window at once and mode 1 queues a clear after the preceding text.
Both modes move the text position back to the top left immediately.
================
*/
void FNT_cls(FontContainer *fp, FONTATTR *ap, int mode)
{
    switch (mode) {
    case 0:
        if (ap->wv) {
            FNT_relcell(ap->wv);
            ap->wv->sx = ap->wv->sy = 0;
        }
        ap->x = ap->y = 0;
        break;
    case 1:
        if (ap->wv) {
            FONTCELL *cp = _getcell(ap->wv);

            cp->kind = 4;
            cp->f = 0;
        }
        ap->x = ap->y = 0;
        break;
    }
}

/*
================
FNT_timewait

Mode 0 adds time to the window's current pause. Mode 1 queues the pause after the preceding text.
================
*/
void FNT_timewait(FontContainer *fp, FONTATTR *ap, int mode, int time)
{
    FONTWV *vp = ap->wv;

    if (!vp) {
        return;
    }
    switch (mode) {
    case 0:
        vp->wait += time;
        break;
    case 1:
        if (ap->wv) {
            FONTCELL *cp = _getcell(ap->wv);

            cp->kind = 5;
            cp->f = 0;
            cp->param = time;
        }
        break;
    }
}

/*
================
FNT_keywait

Requests a button press now in mode 0 or after the preceding text in mode 1.
Only windows with an input handler stay paused until the prompt clears.
================
*/
void FNT_keywait(FontContainer *fp, FONTATTR *ap, int mode)
{
    FONTWV *vp = ap->wv;

    if (!vp) {
        return;
    }
    switch (mode) {
    case 0:
        vp->f |= 0x10;
        break;
    case 1:
        if (ap->wv) {
            FONTCELL *cp = _getcell(ap->wv);

            cp->kind = 6;
            cp->f = 0;
        }
        break;
    }
}

/*
================
_setcell

Lays out one character and advances the text position, wrapping to the next line if needed.
The high byte of code gives the row and the low byte the column. Row zero uses half the font width.
================
*/
static void _setcell(FontContainer *fp, FONTATTR *ap, int code, FONTCELL *cp)
{
    int fw;
    int fh;
    int x;
    int y;
    int w;
    int h;
    int ku = code >> 8;
    int ten = code & 0xFF;

    cp->kind = 1;
    cp->f = 0;
    if (ap->f & 2) {
        cp->f |= 1;
    }
    if (ap->f & 0x10) {
        cp->f |= 2;
        cp->sx = ap->sx;
        cp->sy = ap->sy;
    }
    cp->ptn = _getletpt(fp->font[ap->bank], ku, ten);
    cp->param = ap->wv ? ap->wv->lwait : 0;
    cp->wv = ap->wv;

    *(UINT32 *) &cp->r0 = *(UINT32 *) &ap->r0;
    *(UINT32 *) &cp->r1 = *(UINT32 *) &ap->r1;

    cp->bank = ap->bank;
    cp->ku = ku;
    cp->ten = ten;
    fw = fp->font[ap->bank]->w;
    if (ku == 0) {
        fw >>= 1;
    }
    fh = fp->font[ap->bank]->h;
    cp->u = fw;
    cp->v = fh;

    w = fw * ap->w >> 4;
    h = fh * ap->h >> 5;
    x = ap->x;
    if (ap->ind < ap->end && x + w > ap->end) {
        FNT_cr(fp, ap);
        x = ap->x;
    }
    y = ap->y;
    ap->x += w + (ap->gx << 4);
    cp->vx0 = cp->vx2 = x;
    cp->vx1 = cp->vx3 = x + w;

    // Align the scaled glyph with the top, middle or bottom of the unscaled character.
    switch (ap->ref) {
    case 1:
        cp->vy0 = cp->vy1 = y;
        cp->vy2 = cp->vy3 = y + h;
        ap->crh = MAX(ap->crh, h >> 3);
        break;
    case 2:
        y += fh * 4;
        cp->vy0 = cp->vy1 = y - (h >> 1);
        cp->vy2 = cp->vy3 = y + (h >> 1);
        ap->crh = MAX(ap->crh, (fh >> 1) + (h >> 4));
        break;
    default:
        y += fh * 8;
        cp->vy0 = cp->vy1 = y - h;
        cp->vy2 = cp->vy3 = y;
        ap->crh = MAX(ap->crh, fh);
        break;
    }

    if (ap->f & 4) {
        int i = h * ap->ita >> 8;

        cp->vx0 += i;
        cp->vx1 += i;
    }
}

/*
================
_staticlet

Adds a character to the current drawing batch unless it lies outside the window.
The shadow goes behind the character and bold text gets a second stroke one pixel to the side.
================
*/
static void _staticlet(FontContainer *fp, FONTWV *vp, FONTATTR *ap, FONTCELL *cp)
{
    int alp;

    if (vp) {
        if (cp->vx3 <= vp->x0 + vp->sx) {
            return;
        }
        if (cp->vx0 >= vp->x1 + vp->sx) {
            return;
        }
        if (cp->vy3 <= vp->y0 + vp->sy) {
            return;
        }
        if (cp->vy0 >= vp->y1 + vp->sy) {
            return;
        }

        alp = vp->nf.a;
        TXS_updvtx4cs(cp->vtx, &vp->nf, &cp->vx0, vp->ox - vp->sx, vp->oy - vp->sy);
    } else {
        // Without a window the glyph keeps its own coordinates and size.
        MISCFLD fld = { 0, 0, 0, 256, 256, 128, 128, 128, 128 };

        alp = 128;
        TXS_updvtx4c(cp->vtx, &fld, &cp->vx0);
    }

    GRBAT_set_font(_getletpt(fp->font[cp->bank], cp->ku, cp->ten), 0, cp->u, cp->v);
    if (cp->f & 2) {
        int sx = cp->sx * 16;
        int sy = cp->sy * 8;

        cp->vtx[4].x = cp->vtx[0].x + sx;  cp->vtx[4].y = cp->vtx[0].y + sy;
        cp->vtx[5].x = cp->vtx[1].x + sx;  cp->vtx[5].y = cp->vtx[1].y + sy;
        cp->vtx[6].x = cp->vtx[2].x + sx;  cp->vtx[6].y = cp->vtx[2].y + sy;
        cp->vtx[7].x = cp->vtx[3].x + sx;  cp->vtx[7].y = cp->vtx[3].y + sy;
        cp->vtx[4].z = cp->vtx[0].z;
        cp->vtx[5].z = cp->vtx[1].z;
        cp->vtx[6].z = cp->vtx[2].z;
        cp->vtx[7].z = cp->vtx[3].z;
        cp->vtx[4].s = cp->vtx[0].s;       cp->vtx[4].t = cp->vtx[0].t;
        cp->vtx[5].s = cp->vtx[1].s;       cp->vtx[5].t = cp->vtx[1].t;
        cp->vtx[6].s = cp->vtx[2].s;       cp->vtx[6].t = cp->vtx[2].t;
        cp->vtx[7].s = cp->vtx[3].s;       cp->vtx[7].t = cp->vtx[3].t;

        GRBAT_set_fta(&cp->vtx[4], GRB_QUAD, *(UINT32 *) &cp->r1, alp);
    }

    GRBAT_set_font(_getletpt(fp->font[cp->bank], cp->ku, cp->ten), 0, cp->u, cp->v);
    GRBAT_set_fta(cp->vtx, GRB_QUAD, *(UINT32 *) &cp->r0, alp);

    if (cp->f & 1) {
        // The shadow offset chooses the side for the extra stroke even when the shadow is off.
        int bx = cp->sx > 0 ? -16 : 16;

        cp->vtx[8].x = cp->vtx[0].x + bx;   cp->vtx[8].y = cp->vtx[0].y;
        cp->vtx[9].x = cp->vtx[1].x + bx;   cp->vtx[9].y = cp->vtx[1].y;
        cp->vtx[10].x = cp->vtx[2].x + bx;  cp->vtx[10].y = cp->vtx[2].y;
        cp->vtx[11].x = cp->vtx[3].x + bx;  cp->vtx[11].y = cp->vtx[3].y;
        cp->vtx[8].z = cp->vtx[0].z;
        cp->vtx[9].z = cp->vtx[1].z;
        cp->vtx[10].z = cp->vtx[2].z;
        cp->vtx[11].z = cp->vtx[3].z;
        cp->vtx[8].s = cp->vtx[0].s;        cp->vtx[8].t = cp->vtx[0].t;
        cp->vtx[9].s = cp->vtx[1].s;        cp->vtx[9].t = cp->vtx[1].t;
        cp->vtx[10].s = cp->vtx[2].s;       cp->vtx[10].t = cp->vtx[2].t;
        cp->vtx[11].s = cp->vtx[3].s;       cp->vtx[11].t = cp->vtx[3].t;

        GRBAT_set_fta(&cp->vtx[8], GRB_QUAD, *(UINT32 *) &cp->r0, alp);
    }
}

/*
================
FNT_direct

Draws one character immediately and advances the text position without saving the character in the window
================
*/
void FNT_direct(FontContainer *fp, FONTATTR *ap, int code)
{
    FONTCELL cel;

    GRBAT_reset();
    GRBAT_set_bgn();

    _setcell(fp, ap, code, &cel);
    _staticlet(fp, ap->wv, ap, &cel);

    GRBAT_flush();
}

/*
================
FNT_stdback_prims

Adds the window background to the current drawing batch, including the prompt when the text is waiting for a button press
================
*/
void FNT_stdback_prims(FontContainer *fp, FONTWV *vp)
{
    int alp;
    UINT32 acol;

    alp = vp->nf.a;
    acol = ((UINT32) alp << 24) | 0x808080;
    GRBAT_set_ga(vp->v, GRB_FAN9, vp->rgba, alp);

    if (vp->f & 0x10) {
        GRBAT_set_txsa(&vp->v[38], MENU_TEXTURE(pWorld->menu, 22), acol, alp);
    }
}

/*
================
FNT_stdback

Draws the window background and any button prompt in a batch of their own
================
*/
void FNT_stdback(FontContainer *fp, FONTWV *vp)
{
    GRBAT_reset();
    GRBAT_set_bgn();
    FNT_stdback_prims(fp, vp);
    GRBAT_flush();
}

/*
================
FNT_stdcursor_prims

Adds the selection bar to the current drawing batch. Its colours cycle continuously, but the brightness stops pulsing once the player chooses.
================
*/
void FNT_stdcursor_prims(FontContainer *fp, FONTWV *vp)
{
    int alp = vp->nf.a;
    int col1;
    int col2;

    if (vp->sel) {
        col1 = MISC_hsv24(vp->time * 4, 2500, 2200);
        col2 = MISC_hsv24(vp->time * 4 + 700, 2500, 2200);
    } else {
        col2 = (vp->time << 6) & 0x7FF;
        if (col2 & 0x400) {
            col2 = 0x7FF - col2;
        }
        col1 = MISC_hsv24(vp->time * 4, 2500, 2200 + col2);
        col2 = MISC_hsv24(vp->time * 4 + 700, 2500, 2200 + col2);
    }

    vp->cbcol[0] = col1 | 0x1E000000;
    vp->cbcol[1] = col2 | 0x1E000000;
    vp->cbcol[2] = col1 | 0x3C000000;
    vp->cbcol[3] = col2 | 0x3C000000;
    vp->cbcol[4] = col1 | 0x1E000000;
    vp->cbcol[5] = col2 | 0x1E000000;

    GRBAT_set_ga(&vp->v[32], GRB_STRIP6, vp->cbcol, alp);
}

/*
================
FNT_stdcursor

Draws the selection bar in its own batch. A cursor position of zero hides the bar.
================
*/
void FNT_stdcursor(FontContainer *fp, FONTWV *vp)
{
    if (vp->cur) {
        GRBAT_reset();
        GRBAT_set_bgn();
        FNT_stdcursor_prims(fp, vp);
        GRBAT_flush();
    }
}

/*
================
FNT_addcell

Queues one character and advances the text position. The attributes must point to a window.
================
*/
void FNT_addcell(FontContainer *fp, FONTATTR *ap, int code)
{
    _setcell(fp, ap, code, _getcell(ap->wv));
}

/*
================
FNT_ch

Draws one character at once in mode 0 or queues it in mode 1. The full-width option converts single-byte characters first.
================
*/
void FNT_ch(FontContainer *fp, FONTATTR *ap, int mode, int code)
{
    if (ap->f & 1) {
        code = STR_ank2ktn(code, 0);
    }

    switch (mode) {
    case 0:
        FNT_direct(fp, ap, code);
        break;
    case 1:
        FNT_addcell(fp, ap, code);
        break;
    }
}

/*
================
FNT_str

Draws a plain Shift-JIS string in mode 0 or queues it in mode 1.
With the full-width option, a kana and its voicing mark can share one cell.
================
*/
void FNT_str(FontContainer *fp, FONTATTR *ap, int mode, UINT8 *s)
{
    int code;

    if (!s) {
        return;
    }

    for (; *s; s++) {
        code = *s;
        if (code < 0x80) {
            if (ap->f & 1) {
                code = STR_ank2ktn(code, 0);
            }
        } else if (code < 0xA0) {
            code = STR_sjis2ktn((code << 8) | s[1]);
            s++;
        } else if (code < 0xE0) {
            if (ap->f & 1) {
                code = STR_ank2ktn(code, s[1]);
                if (code < 0) {
                    code = -code;
                    s++;
                }
            }
        } else {
            code = STR_sjis2ktn((code << 8) | s[1]);
            s++;
        }
        switch (mode) {
        case 0:
            FNT_direct(fp, ap, code);
            break;
        case 1:
            FNT_addcell(fp, ap, code);
            break;
        }
    }
}

/*
================
FNT_printf

Draws formatted Shift-JIS text in mode 0 or queues it in mode 1. Each argument occupies one 32-bit word, including pointers and floats.
The text position and indent carry over to the next call, while changes to colour, size and typing speed last for this string.
================
*/
void FNT_printf(FontContainer *fp, FONTATTR *ap, int mode, UINT8 *s, void *args)
{
    FONTATTR *ap0;
    FONTATTR atb;
    int ch;
    int cl;
    UINT32 *argp = args;
    int lwait;

    atb = *ap;
    ap0 = ap;
    ap = &atb;
    if (ap->wv) {
        lwait = ap->wv->lwait;
    }

    while (1) {
        ch = *s++;
        if (!ch) {
            ap0->x = ap->x;
            ap0->y = ap->y;
            if (ap->wv) {
                ap->wv->lwait = lwait;
            }
            return;
        }

        if (ch < 0x20) {
            switch (ch) {
            case 0x06:
                FNT_keywait(fp, ap, mode);
                break;

            case '\t':
                if (ap->ind) {
                    ap->ind = 0;
                } else {
                    ap->ind = ap->x;
                }
                ap0->ind = ap->ind;
                break;

            case 0x0B: {
                // Sound numbers from 1000 up select voices.
                int n = s[0] | (s[1] << 8);

                if (n >= 1000) {
                    SND_voxplay(n - 1000);
                } else {
                    SND_sfxplay2d_inst(n, 0, 256, 0);
                }
                s += 2;
                break;
            }

            case '\f':
                FNT_cls(fp, ap, mode);
                ap->ind = ap0->ind;
                break;

            case 0x0E:
                FNT_timewait(fp, ap, mode, s[0] | (s[1] << 8));
                s += 2;
                break;

            case 0x0F:
                FNT_keywait(fp, ap, mode);
                // fall through
            case '\n':
                if (ap->x <= ap->ind) {
                    break;
                }
                // fall through
            case '\r':    // a new line even where one has just begun
                FNT_cr(fp, ap);
                break;
            }
        } else if (ch == '$') {
            ch = *s++;
            switch (ch) {
            case '$':
                FNT_ch(fp, ap, mode, '$');
                break;

            // A name can take its number from the arguments or from brackets in the text.
            case 'M': {
                int n = 0;
                int f = 0;

                if (*s != '[') {
                    n = *argp;
                    argp++;
                } else {
                    s++;
                    while (*s >= '0' && *s <= '9') {
                        n = n * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }
                }
                if (n < 1 || n > 58) {
                    f = 2;
                }
                switch (f) {
                case 1:
                    FNT_str(fp, ap, mode, "＜マテリアル：書式無効＞");
                    break;
                case 2:
                    FNT_str(fp, ap, mode, "＜マテリアル：未定義＞");
                    break;
                default:
                    FNT_str(fp, ap, mode, mater[n].name);
                    break;
                }
                break;
            }

            case 'F': {
                int n = 0;
                int f = 0;

                if (*s != '[') {
                    n = *argp;
                    argp++;
                } else {
                    s++;
                    while (*s >= '0' && *s <= '9') {
                        n = n * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }
                }
                if (n < 0 || n >= 100) {
                    f = 2;
                }
                switch (f) {
                case 1:
                    FNT_str(fp, ap, mode, "＜妖精：書式無効＞");
                    break;
                case 2:
                    FNT_str(fp, ap, mode, "＜妖精：未定義＞");
                    break;
                default:
                    FNT_str(fp, ap, mode, artbook[n].name);
                    break;
                }
                break;
            }

            case 'I': {
                int n = 0;
                int f = 0;

                if (*s != '[') {
                    n = *argp;
                    argp++;
                } else {
                    s++;
                    while (*s >= '0' && *s <= '9') {
                        n = n * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }
                }
                if (n < 0 || n >= 36) {
                    f = 2;
                }
                switch (f) {
                case 1:
                    FNT_str(fp, ap, mode, "＜大事な物：書式無効＞");
                    break;
                case 2:
                    FNT_str(fp, ap, mode, "＜大事な物：未定義＞");
                    break;
                default:
                    FNT_str(fp, ap, mode, evitem[n]);
                    break;
                }
                break;
            }

            case 'C':
                // $C0 restores both colours. $C1 and $C2 take eight hex digits for the text and shadow respectively.
                switch (*s) {
                case '0':
                    *(UINT32 *) &ap->r0 = *(UINT32 *) &ap0->r0;
                    *(UINT32 *) &ap->r1 = *(UINT32 *) &ap0->r1;
                    s++;
                    break;

                case '1': {
                    int r;
                    int g;
                    int b;
                    int a;
                    int f = 0;

                    r = MISC_hex2uint(s + 1, 2);
                    if (r < 0) {
                        f = 1;
                    }
                    g = MISC_hex2uint(s + 3, 2);
                    if (g < 0) {
                        f = 1;
                    }
                    b = MISC_hex2uint(s + 5, 2);
                    if (b < 0) {
                        f = 1;
                    }
                    a = MISC_hex2uint(s + 7, 2);
                    if (a < 0) {
                        f = 1;
                    }
                    if (f) {
                        FNT_str(fp, ap, mode, "＜＄Ｃ１：書式無効＞");
                    } else {
                        s += 8;
                        ap->r0 = r;
                        ap->g0 = g;
                        ap->b0 = b;
                        ap->a0 = a;
                    }
                    s++;
                    break;
                }

                case '2': {
                    int r;
                    int g;
                    int b;
                    int a;
                    int f = 0;

                    r = MISC_hex2uint(s + 1, 2);
                    if (r < 0) {
                        f = 1;
                    }
                    g = MISC_hex2uint(s + 3, 2);
                    if (g < 0) {
                        f = 1;
                    }
                    b = MISC_hex2uint(s + 5, 2);
                    if (b < 0) {
                        f = 1;
                    }
                    a = MISC_hex2uint(s + 7, 2);
                    if (a < 0) {
                        f = 1;
                    }
                    if (f) {
                        FNT_str(fp, ap, mode, "＜＄Ｃ２：書式無効＞");
                    } else {
                        s += 8;
                        ap->r1 = r;
                        ap->g1 = g;
                        ap->b1 = b;
                        ap->a1 = a;
                    }
                    s++;
                    break;
                }

                default:
                    FNT_str(fp, ap, mode, "＜＄Ｃ？：未定義＞");
                    break;
                }
                break;

            case 'W': {
                int w = 0;
                int h = 0;
                int f = 0;

                if (*s != '[') {
                    w = argp[0];
                    h = argp[1];
                    argp += 2;
                } else {
                    s++;
                    while (*s >= '0' && *s <= '9') {
                        w = w * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ',') {
                        f = 1;
                    } else {
                        s++;
                    }
                    while (*s >= '0' && *s <= '9') {
                        h = h * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }
                }
                if (f == 1) {
                    FNT_str(fp, ap, mode, "＜＄Ｗ：書式無効＞");
                } else {
                    FONTDATA *data = fp->font[ap->bank];

                    // An omitted dimension restores the caller's scale.
                    ap->w = w ? (w << 8) / data->w : ap0->w;
                    ap->h = h ? (h << 8) / data->h : ap0->h;
                }
                break;
            }

            // $L sets the position. $l moves by a signed distance from the current position.
            case 'L': {
                int x = 0;
                int y = 0;
                int f = 0;

                if (*s != '[') {
                    x = argp[0];
                    y = argp[1];
                    argp += 2;
                } else {
                    s++;
                    while (*s >= '0' && *s <= '9') {
                        x = x * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ',') {
                        f = 1;
                    } else {
                        s++;
                    }
                    while (*s >= '0' && *s <= '9') {
                        y = y * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }
                }
                if (f == 1) {
                    FNT_str(fp, ap, mode, "＜＄Ｌ：書式無効＞");
                } else {
                    ap->x = x << 4;
                    ap->y = y << 3;
                }
                break;
            }

            case 'l': {
                int x = 0;
                int y = 0;
                int sx = 0;
                int sy = 0;
                int f = 0;

                if (*s != '[') {
                    x = argp[0];
                    y = argp[1];
                    argp += 2;
                } else {
                    s++;
                    if (*s == '-') {
                        sx = 1;
                        s++;
                    } else if (*s == '+') {
                        sx = 0;
                        s++;
                    }
                    while (*s >= '0' && *s <= '9') {
                        x = x * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ',') {
                        f = 1;
                    } else {
                        s++;
                    }

                    if (*s == '-') {
                        sy = 1;
                        s++;
                    } else if (*s == '+') {
                        sy = 0;
                        s++;
                    }
                    while (*s >= '0' && *s <= '9') {
                        y = y * 10 + *s - '0';
                        s++;
                    }
                    if (*s != ']') {
                        f = 1;
                    } else {
                        s++;
                    }

                    if (sx) {
                        x = -x;
                    }
                    if (sy) {
                        y = -y;
                    }
                }
                if (f == 1) {
                    FNT_str(fp, ap, mode, "＜＄ｌ：書式無効＞");
                } else {
                    ap->x += x << 4;
                    ap->y += y << 3;
                }
                break;
            }

            case 'k':
                // Toggle between instant text and the speed in effect at the start of the string.
                ap->wv->lwait = ap->wv->lwait == lwait ? 0 : lwait;
                break;

            case 'K':
                if (*s >= '0' && *s <= '9') {
                    ap->wv->lwait = *s - '0';
                    s++;
                } else {
                    FNT_str(fp, ap, mode, "＜＄Ｋ：書式無効＞");
                }
                break;

            default:
                FNT_ch(fp, ap, mode, ch);
                FNT_str(fp, ap, mode, "＜＄？：未定義＞");
                break;
            }
        } else if (ch == '%') {
            UINT8 buf[64];
            int mf = 0;
            int t1 = -1;
            int t2 = -1;

            while (1) {
                ch = *s;
                if (ch == '-') {
                    s++;
                } else if (ch == '+') {
                    mf |= 1;
                    s++;
                } else if (ch == '#') {
                    // BUG: The pointer stays on '#' and the loop never ends.
                    mf |= 0x10;
                } else {
                    break;
                }
            }
            if (*s == '0') {
                mf |= 2;
                s++;
            }

            // A missing width or precision stays at -1 until the conversion supplies its default.
            for (;;) {
                ch = *s;
                if (ch >= '0' && ch <= '9') {
                    if (t1 < 0) {
                        t1 = 0;
                    }
                    t1 = t1 * 10 + ch - '0';
                    s++;
                } else {
                    break;
                }
            }
            if (*s == '.') {
                s++;
                for (;;) {
                    ch = *s;
                    if (ch >= '0' && ch <= '9') {
                        if (t2 < 0) {
                            t2 = 0;
                        }
                        t2 = t2 * 10 + ch - '0';
                        s++;
                    } else {
                        break;
                    }
                }
            }

            ch = *s++;
            switch (ch) {
            case '%':
                FNT_ch(fp, ap, mode, '%');
                break;

            case 'd':
            case 'i':
                if (t1 == -1) {
                    t1 = 0;
                }
                FNT_str(fp, ap, mode, STR_dec2str(buf, *argp, t1, mf));
                argp++;
                break;

            case 'u':
                if (t1 == -1) {
                    t1 = 0;
                }
                FNT_str(fp, ap, mode, STR_udec2str(buf, *argp, t1, mf));
                argp++;
                break;

            case 'f':
                if (t1 == -1) {
                    t1 = 0;
                }
                if (t2 == -1) {
                    t2 = 6;
                }
                FNT_str(fp, ap, mode, STR_float2str(buf, *(float *) argp, (t1 & 0xFFFF) | (t2 << 16), mf));
                argp++;
                break;

            case 'o':
                if (t1 == -1) {
                    t1 = 0;
                }
                FNT_str(fp, ap, mode, STR_oct2str(buf, *argp, t1, mf));
                argp++;
                break;

            case 'X':
                mf |= 8;
                // fall through
            case 'x':
                if (t1 == -1) {
                    t1 = 0;
                }
                FNT_str(fp, ap, mode, STR_uhex2str(buf, *argp, t1, mf));
                argp++;
                break;

            // Both character formats count as two bytes when padding the field.
            case 'c':
                FNT_ch(fp, ap, mode, *(UINT8 *) argp);
                for (t1 -= 2; t1 > 0; t1--) {
                    FNT_ch(fp, ap, mode, ' ');
                }
                argp++;
                break;

            case 'C':
                FNT_ch(fp, ap, mode, *(UINT16 *) argp);
                for (t1 -= 2; t1 > 0; t1--) {
                    FNT_ch(fp, ap, mode, ' ');
                }
                argp++;
                break;

            case 's':
                FNT_str(fp, ap, mode, (UINT8 *) *argp);
                {
                    UINT8 *c = (UINT8 *) *argp;

                    while (*c) {
                        t1--;
                        c++;
                    }
                    for (; t1 > 0; t1--) {
                        FNT_ch(fp, ap, mode, ' ');
                    }
                }
                argp++;
                break;

            case 'p':
                if (t1 == -1) {
                    t1 = 0;
                }
                mf |= 2 | 0x10;
                FNT_str(fp, ap, mode, STR_uhex2str(buf, *argp, t1, mf));
                argp++;
                break;

            default:
                FNT_ch(fp, ap, mode, ch);
                break;
            }
        } else {
            switch (ch >> 4) {
            case 8:
            case 9:
            case 0xE:
            case 0xF:
                cl = *s;
                if (!cl) {
                    ap0->x = ap->x;
                    ap0->y = ap->y;
                    if (ap->wv) {
                        ap->wv->lwait = lwait;
                    }
                    return;
                }
                FNT_ch(fp, ap, mode, STR_sjis2ktn((ch << 8) | cl));
                s++;
                break;

            default:
                FNT_ch(fp, ap, mode, ch);
                break;
            }
        }
    }
}

/*
================
_staticcls

Hides the text before the queued clear and scrolls back to the top left.
Characters after the clear belong to the next page.
================
*/
static void _staticcls(FontContainer *fp, FONTWV *vp, FONTCELL *cmd)
{
    FONTCELL *cp0;
    FONTCELL *cp;
    int i;
    int j;
    int lw = 0;

    for (cp0 = vp->link; cp0; cp0 = cp0->link) {
        if (lw) {
            break;
        }
        j = cp0->link ? 256 : vp->ucel;
        for (cp = cp0, i = 0; i < j; i++, cp++) {
            if (cp == cmd) {
                lw = 1;
            }
            if (lw) {
                break;
            }

            switch (cp->kind) {
            case 0:
            case 1:
                if (!(cp->f & 0x40)) {
                    cp->f |= 0x40 | 0x80;
                }
                break;
            }
        }
    }
    vp->sx = vp->sy = 0;
}

/*
================
FNT_updatewin

Reveals queued text for the elapsed time, stopping at a pause or the end of the queue.
The input handler can dismiss a prompt or ask to skip the delays between characters on the next update.
================
*/
void FNT_updatewin(FontContainer *fp, FONTWV *vp, FONTATTR *ap, int time)
{
    FONTCELL *cp0;
    FONTCELL *cp;
    FONTCELL *cn;
    FONTCELL *cb;
    int df;
    int ti;
    int nw = (vp->f & 4) != 0;
    int i;
    int j;

    ti = time;
    vp->time += ti;
    vp->f &= ~4;

    if (vp->hook) {
        if (vp->f & 0x80) {
            ((FNT_WVHOOK *) vp->hook)(fp, vp, ap, ti);
        }

        // The handler may have just dismissed the prompt.
        if (vp->f & 0x10) {
            return;
        }
    }
    vp->f &= ~1;

    if (vp->wait >= ti) {
        vp->wait -= ti;
        return;
    }
    if (vp->wait) {
        ti -= vp->wait;
        vp->wait = 0;
    }

    if (nw) {
        ti = 0;
    }

    vp->sy = 0;
    for (cb = NULL, cp0 = vp->link; cp0; cp0 = cn) {
        df = 0;
        cn = cp0->link;
        j = cn ? 256 : vp->ucel;
        for (cp = cp0, i = 0; i < j; i++, cp++) {
            if (!(cp->f & 0x80)) {
                df = 1;
            }

            switch (cp->kind) {
            case 0:
            case 1:
                if (nw) {
                    cp->param = 0;
                } else {
                    if (cp->param >= ti) {
                        cp->param -= ti;
                        return;
                    }
                    if (cp->param) {
                        ti -= cp->param;
                        cp->param = 0;
                    }
                }

                // Scroll just far enough to fit the lowest corner of this character.
                if (vp->f & 0x40) {
                    int cy = vp->y1;

                    if (cy < cp->vy0) {
                        cy = cp->vy0;
                    }
                    if (cy < cp->vy1) {
                        cy = cp->vy1;
                    }
                    if (cy < cp->vy2) {
                        cy = cp->vy2;
                    }
                    if (cy < cp->vy3) {
                        cy = cp->vy3;
                    }
                    cy -= vp->y1;
                    vp->sy = cy;
                }
                break;

            // A clear or pause runs only once, even though each update walks the queue from the start.
            case 4:
                if (!(cp->f & 0x40)) {
                    cp->f |= 0x40 | 0x80;
                    _staticcls(fp, vp, cp);
                }
                break;

            case 5:
                if (!(cp->f & 0x40)) {
                    cp->f |= 0x40 | 0x80;
                    vp->wait += cp->param;
                    return;
                }
                break;

            case 6:
                if (!(cp->f & 0x40)) {
                    cp->f |= 0x40 | 0x80;
                    vp->f |= 0x10;
                    return;
                }
                break;
            }
        }

        // Keep the whole block as long as any of its cells are still in use.
        if (j && !df) {
            if (cb) {
                cb->link = cn;
            } else {
                vp->link = cn;
            }
            Z_Free(cp0);
        } else {
            cb = cp0;
        }
    }

    vp->f |= 1;
}

/*
================
FNT_updwinvtx

Fits the background and frame to the text window and places the button prompt in the lower right corner
================
*/
void FNT_updwinvtx(FontContainer *fp, FONTWV *vp)
{
    TXS_updvtx9(vp->v, &vp->nf, vp->x0 + vp->ox - 4 * 16, vp->y0 + vp->oy - 4 * 8,
            vp->x1 - vp->x0 + 8 * 16, vp->y1 - vp->y0 + 8 * 8);
    TXS_updvtx(&vp->v[38], &vp->nf, MENU_TEXTURE(pWorld->menu, 22),
            vp->x1 + vp->ox - 24 * 16, vp->y1 + vp->oy - 24 * 8);

    TXS_updvtx2(&vp->v[12], &vp->nf, vp->x0 + vp->ox - 9 * 16, vp->y0 + vp->oy - 8 * 8, 16 * 16, 16 * 8);
    TXS_updvtx2(&vp->v[14], &vp->nf, vp->x1 + vp->ox - 8 * 16, vp->y0 + vp->oy - 8 * 8, 16 * 16, 16 * 8);
    TXS_updvtx2(&vp->v[16], &vp->nf, vp->x0 + vp->ox - 9 * 16, vp->y1 + vp->oy - 9 * 8, 16 * 16, 16 * 8);
    TXS_updvtx2(&vp->v[18], &vp->nf, vp->x1 + vp->ox - 8 * 16, vp->y1 + vp->oy - 9 * 8, 16 * 16, 16 * 8);

    TXS_updvtx2(&vp->v[20], &vp->nf, vp->x0 + vp->ox - 9 * 16, vp->y0 + vp->oy + 8 * 8,
            16 * 16, vp->y1 - vp->y0 - 15 * 8);
    TXS_updvtx2(&vp->v[22], &vp->nf, vp->x1 + vp->ox + 3 * 16, vp->y0 + vp->oy + 8 * 8,
            16 * 16, vp->y1 - vp->y0 - 15 * 8);

    TXS_updvtx2(&vp->v[24], &vp->nf, vp->x0 + vp->ox + 7 * 16, vp->y0 + vp->oy - 8 * 8,
            vp->x1 - vp->x0 - 15 * 16, 16 * 8);
    TXS_updvtx2(&vp->v[26], &vp->nf, vp->x0 + vp->ox + 7 * 16, vp->y1 + vp->oy + 2 * 8,
            vp->x1 - vp->x0 - 15 * 16, 16 * 8);
}

/*
================
FNT_updcurvtx

Places the selection bar relative to the top left of the window.
Pack x and width in the low halves of xy and wh, and y and height in the high halves. Each value is a signed 16-bit text coordinate.
================
*/
void FNT_updcurvtx(FontContainer *fp, FONTWV *vp, UINT32 xy, UINT32 wh)
{
    int x = (INT16) xy;
    int y = (INT32) xy >> 16;
    int w = (INT16) wh;
    int h = (INT32) wh >> 16;    // our name

    TXS_updvtx6d(&vp->v[32], &vp->nf, vp->x0 + vp->ox + x, vp->y0 + vp->oy + y, w, h);
}

/*
================
FNT_renderwin

Draws the optional background and selection bar, then the text up to the first character that still has a delay.
Call FNT_updatewin to advance the text between frames.
================
*/
void FNT_renderwin(FontContainer *fp, FONTWV *vp, FONTATTR *ap)
{
    FONTCELL *cp0;
    FONTCELL *cp;
    int i;
    int j;
    int lw = 0;

    if (vp->f & 2) {
        return;
    }

    if (MISC_CompareFLD(&vp->nf, &vp->lf, NULL) & 0xFF) {
        if (vp->f & 8) {
            FNT_updwinvtx(fp, vp);
        }
    }
    if (vp->f & 0x20) {
        // Choices start at row 1 and use a fixed line height of 24 pixels.
        FNT_updcurvtx(fp, vp, (UINT32) ((vp->cur - 1) * (24 * 8)) << 16,
                ((vp->x1 - vp->x0) & 0xFFFF) | ((24 * 8) << 16));
    }

    while (is_dma_busy(SCE_DMA_VIF1)) {
        continue;
    }
    while (isvu1_busy()) {
        continue;
    }
    sceGsSyncPath(0, 0);

    if (vp->f & 8) {
        FNT_stdback(fp, vp);
    }
    if (vp->f & 0x20) {
        FNT_stdcursor(fp, vp);
    }

    GRBAT_reset();
    GRBAT_set_bgn();

    for (cp0 = vp->link; cp0; cp0 = cp0->link) {
        if (lw) {
            break;
        }
        j = cp0->link ? 256 : vp->ucel;
        for (cp = cp0, i = 0; i < j; i++, cp++) {
            if (lw) {
                break;
            }
            switch (cp->kind) {
            case 0:
                if (!(cp->f & 0x40)) {
                    if (cp->param) {
                        lw = 1;
                    }
                }
                break;

            case 1:
                if (!(cp->f & 0x40)) {
                    if (cp->param) {
                        lw = 1;
                    } else {
                        _staticlet(fp, vp, ap, cp);
                    }
                }
                break;
            }
        }
    }

    GRBAT_flush();
}

/*
================
FNT_ctrlstandard

Circle or Cross dismisses the button prompt. Holding L1 or R1 skips the delay between characters on the next update.
A choice window takes priority while it is open.
================
*/
void FNT_ctrlstandard(FontContainer *fp, FONTWV *vp, FONTATTR *ap, int ti)
{
    if (fp->issel) {
        return;
    }

    if (Pad0->trigger & (SCE_PADRright | SCE_PADRdown)) {
        Pad0->trigger &= 0x600;
        if (vp->f & 0x10) {
            vp->f &= ~0x10;
        }
    }

    if (Pad0->button & (SCE_PADL1 | SCE_PADR1)) {
        vp->f |= 4;
    }
}

/*
================
FNT_ctrlselect

Moves the selection bar between rows 1 and smax while sel is zero.
Circle stores the current row in sel. Cross stores -1 and hides the bar.
================
*/
void FNT_ctrlselect(FontContainer *fp, FONTWV *vp, FONTATTR *ap, int ti)
{
    GAMECNF *cnf = pWorld->cnf;
    int pd;

    if (vp->sel) {
        return;
    }

    if (Pad0->trigger & SCE_PADRdown) {
        int pan;

        Pad0->trigger &= 0x600;
        vp->sel = -1;
        vp->cur = 0;

        pan = (vp->nf.x - 0x8000) >> 1;
        pan = MIN(MAX(pan, -0x4000), 0x4000);
        SND_sfxplay2d_inst(258, pan, 256, 0);
        return;
    }

    if (Pad0->trigger & SCE_PADRright) {
        int pan;

        Pad0->trigger &= 0x600;
        vp->sel = vp->cur;

        pan = (vp->nf.x - 0x8000) >> 1;
        pan = MIN(MAX(pan, -0x4000), 0x4000);
        SND_sfxplay2d_inst(256, pan, 256, 0);
        return;
    }

    pd = Pad0->trigger;
    if (PAD_dir_a2d(Pad0, vp->stick, cnf->press)) {
        pd &= 0xFFF;
        // The high halves of stick[0] and stick[2] hold the pending up and down steps.
        if (STICK_STEPS(vp->stick[0])) {
            pd |= SCE_PADLup;
            STICK_STEPS(vp->stick[0]) = 0;
        }
        if (STICK_STEPS(vp->stick[2])) {
            pd |= SCE_PADLdown;
            STICK_STEPS(vp->stick[2]) = 0;
        }
    } else {
        pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLdown);
    }
    Pad0->trigger &= 0x600;

    if ((pd & SCE_PADLup) && vp->cur > 1) {
        int pan;

        vp->cur--;
        pan = (vp->nf.x - 0x8000) >> 1;
        pan = MIN(MAX(pan, -0x4000), 0x4000);
        SND_sfxplay2d_inst(262, pan, 256, 0);
    } else if ((pd & SCE_PADLdown) && vp->cur < vp->smax) {
        int pan;

        vp->cur++;
        pan = (vp->nf.x - 0x8000) >> 1;
        pan = MIN(MAX(pan, -0x4000), 0x4000);
        SND_sfxplay2d_inst(262, pan, 256, 0);
    }
}
