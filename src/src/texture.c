// texture.c -- registers bitmaps and prepares cached textures for drawing on the PS2

#include "common.h"

static INT32 i_log2(INT32 n);

/*
================
TEX_create

Returns an empty container for up to num_textures textures, or NULL if allocation fails
================
*/
TextureContainer *TEX_create(int num_textures)
{
    TextureContainer *p;
    INT32 size;

    size = sizeof(TextureContainer) + num_textures * sizeof(TextureInfo);
    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_textures = num_textures;
    }
    return p;
}

/*
================
TEX_close

Frees the container and its cache entries. The caller still owns the original bitmaps.
================
*/
void TEX_close(TextureContainer *tcp)
{
    TEX_reset(tcp);
    Z_Free(tcp);
}

/*
================
TEX_reset

Releases the cached textures and empties the container. Texture numbers start at zero again.
================
*/
void TEX_reset(TextureContainer *tcp)
{
    int i;

    for (i = 0; i < tcp->num_textures_used; i++) {
        TextureInfo *p = &tcp->info[i];

        if (p->handle >= 0) {
            TCACHE_free(tcache, p);
        }
    }
    tcp->num_textures_used = 0;
}

/*
================
i_log2

Rounds a positive texture dimension up to a power of two and returns its exponent
================
*/
static INT32 i_log2(INT32 n)
{
    int i;
    int m = n;

    for (i = -1; n; i++) {
        n >>= 1;
    }
    if ((1 << i) == m) {
        return i;
    }
    return i + 1;
}

/*
================
TEX_add_texture_ps2

Registers a bitmap and returns its texture number, or -1 if the container is full.
The bitmap pointer goes just past the header, to the palette if present or the pixels otherwise.
Keep that data in memory until the container is reset or closed so the cache can reload it.
================
*/
INT32 TEX_add_texture_ps2(TextureContainer *tcp, void *bitmap, PS2BMPHEADER *h)
{
    if (tcp->num_textures_used < tcp->num_textures) {
        TextureInfo *p = &tcp->info[tcp->num_textures_used];

        p->handle = -1;
        p->width = h->width;
        p->height = h->height;
        p->bpp = h->bpp;
        p->w32 = h->width32;
        p->mid = 1;
        p->tcache = NULL;
        p->fmt = h->fmt;
        p->data = bitmap;

        // The transfer uses 32-bit words even for indexed colours.
        p->blksize = 0;
        switch (p->fmt) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
        case SCE_GS_PSMT8H:
        case SCE_GS_PSMT4HL:
        case SCE_GS_PSMT4HH:
            p->h32 = h->height;
            break;
        case SCE_GS_PSMT8:
            p->h32 = ((p->height + 3U) >> 1) & 0x7FFE;
            p->blksize = 4;
            break;
        case SCE_GS_PSMT4:
            p->h32 = ((p->height + 3U) >> 1) & 0x7FFE;
            p->blksize = 1;
            break;
        }

        // The image size excludes the palette, but the cache needs room for both.
        p->imagesize = p->w32 * p->h32 * 4;
        p->blksize += ((p->w32 + 63U) / 64) * p->h32;
        return tcp->num_textures_used++;
    }
    return -1;
}

/*
================
TEX_restore

Returns the entry for a registered texture, loading it into the cache if needed.
If the cache has no room, the entry has a handle of -1 and its drawing registers stay unchanged.
================
*/
TextureInfo *TEX_restore(TextureContainer *tcp, INT32 id)
{
    TextureInfo *tp = &tcp->info[id];

    {
        DWORD h = TCACHE_alloc_dynamic(tcache, 0, tp);

        if (tp->handle != h) {
            int tbp;
            int clut = 0;

            if ((tp->handle = h) != -1) {
                tbp = h;
                if (tp->bpp <= 8) {
                    // Skip four blocks even for the 16-colour palette.
                    clut = tbp;
                    tbp += 4;
                }

                tp->tex0 = SCE_GS_SET_TEX0(tbp, (tp->width + 63) / 64, tp->fmt, i_log2(tp->width), i_log2(tp->height),
                        1, 0, clut, SCE_GS_PSMCT32, 0, 0, 1);
                tp->tex1 = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);

                // TEX2 uses only the format and palette fields of TEX0.
                tp->tex2 = SCE_GS_SET_TEX0(0, 0, tp->fmt, 0, 0, 0, 0, clut, SCE_GS_PSMCT32, 0, 0, 1);
            }
        }
    }
    return tp;
}

/*
================
TEX_create_texture

Returns a new bitmap starting with its header, or NULL if allocation fails.
The caller must choose 4, 8, 16, 24 or 32 bits per pixel and fill in the pixels.
For 4 and 8 bits, the palette goes between the header and the pixels.
================
*/
void *TEX_create_texture(int w, int h, int bpp)
{
    void *data;
    DWORD PalSize = 0;

    {
        PS2BMPHEADER hdr;
        int w32;
        int h32;

        hdr.width = w;
        hdr.height = h;
        hdr.bpp = bpp;

        switch (bpp) {
        case 4:
            hdr.fmt = SCE_GS_PSMT4;
            PalSize = 16 * 4;
            w32 = (w + 15) / 16 * 8;
            h32 = ((h + 3) >> 2) * 2;
            break;
        case 8:
            hdr.fmt = SCE_GS_PSMT8;
            PalSize = 256 * 4;
            w32 = (w + 15) / 16 * 8;
            h32 = ((h + 3) >> 2) * 2;
            break;
        case 16:
            hdr.fmt = SCE_GS_PSMCT16;
            w32 = (w + 15) / 16 * 8;
            h32 = h;
            break;
        case 24:
            hdr.fmt = SCE_GS_PSMCT24;
            w32 = w;
            h32 = h;
            break;
        case 32:
            hdr.fmt = SCE_GS_PSMCT32;
            w32 = w;
            h32 = h;
            break;
        }

        hdr.width32 = w32;
        hdr.size = sizeof(hdr) + PalSize + w32 * h32 * 4;
        hdr.palsize = PalSize;

        data = Z_Alloc(hdr.size);
        if (data) {
            memcpy(data, &hdr, sizeof(hdr));
        }
    }
    return data;
}
