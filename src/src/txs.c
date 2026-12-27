// txs.c -- positions and texture coordinates for pictures on the screen

#include "common.h"

// The field gives the screen origin and the horizontal and vertical scales.
// Both the field scales and the extra scales sw and sh use 256 for full size.
// TXSVEC counts steps of 128 across and 64 down, whatever the size of the tile.

/*
================
TXS_updvtx1

Places a single point at a scaled offset from the field's origin
================
*/
void TXS_updvtx1(void *vtx, void *fld, int ofsx, int ofsy)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)->x = x + (ofsx * w >> 8);
    ((MISCVTX *) vtx)->y = y + (ofsy * h >> 8);
    ((MISCVTX *) vtx)->z = z;
    ((MISCVTX *) vtx)->s = ((MISCVTX *) vtx)->t = 0.0f;
    ((MISCVTX *) vtx)->f = 0;
}

/*
================
TXS_updvtx2

Places a picture by its top left and bottom right corners. The field scales both the offset and the size.
================
*/
void TXS_updvtx2(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)[0].x = x + (ofsx * w >> 8);
    ((MISCVTX *) vtx)[1].x = x + ((ofsx + tw) * w >> 8);
    ((MISCVTX *) vtx)[0].y = y + (ofsy * h >> 8);
    ((MISCVTX *) vtx)[1].y = y + ((ofsy + th) * h >> 8);
    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = z;
    ((MISCVTX *) vtx)[0].s = ((MISCVTX *) vtx)[0].t = 0.0f;
    ((MISCVTX *) vtx)[1].s = ((MISCVTX *) vtx)[1].t = 1.0f;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx2_spr

Sets the two opposite corners of a sprite scaled about (cx, cy). Positive offsets move that point left and up
from the field's origin, regardless of scale.
================
*/
void TXS_updvtx2_spr(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th, int sw, int sh, int cx, int cy)
{
    int x, y, w, h, z;

    x = ((MISCFLD *) fld)->x;
    y = ((MISCFLD *) fld)->y;
    w = ((MISCFLD *) fld)->w;
    h = ((MISCFLD *) fld)->h;
    z = -((MISCFLD *) fld)->z;

    sw = sw * w >> 8;
    sh = sh * h >> 8;
    x -= ofsx + (cx * sw >> 8);
    y -= ofsy + (cy * sh >> 8);

    tw = tw * sw >> 8;
    th = th * sh >> 8;

    ((MISCVTX *) vtx)[0].x = x;
    ((MISCVTX *) vtx)[0].y = y;
    ((MISCVTX *) vtx)[1].x = x + tw;
    ((MISCVTX *) vtx)[1].y = y + th;
    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = z;
    ((MISCVTX *) vtx)[0].s = ((MISCVTX *) vtx)[0].t = 0.0f;
    ((MISCVTX *) vtx)[1].s = ((MISCVTX *) vtx)[1].t = 1.0f;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx4

Places a rectangular picture with four vertices, from left to right across the top and then across the bottom
================
*/
void TXS_updvtx4(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)[0].x = ((MISCVTX *) vtx)[2].x = x + (ofsx * w >> 8);
    ((MISCVTX *) vtx)[1].x = ((MISCVTX *) vtx)[3].x = x + ((ofsx + tw) * w >> 8);
    ((MISCVTX *) vtx)[0].y = ((MISCVTX *) vtx)[1].y = y + (ofsy * h >> 8);
    ((MISCVTX *) vtx)[2].y = ((MISCVTX *) vtx)[3].y = y + ((ofsy + th) * h >> 8);
    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = ((MISCVTX *) vtx)[2].z = ((MISCVTX *) vtx)[3].z = z;
    ((MISCVTX *) vtx)[0].s = ((MISCVTX *) vtx)[2].s = ((MISCVTX *) vtx)[0].t = ((MISCVTX *) vtx)[1].t = 0.0f;
    ((MISCVTX *) vtx)[1].s = ((MISCVTX *) vtx)[3].s = ((MISCVTX *) vtx)[2].t = ((MISCVTX *) vtx)[3].t = 1.0f;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx4c

Fits a picture to four points. Each pair of integers in vert gives the x and y offsets of one corner,
in the order top left, top right, bottom left, bottom right.
================
*/
void TXS_updvtx4c(void *vtx, void *fld, void *vert)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)[0].x = x + (w * ((int *) vert)[0] >> 8);
    ((MISCVTX *) vtx)[0].y = y + (h * ((int *) vert)[1] >> 8);
    ((MISCVTX *) vtx)[1].x = x + (w * ((int *) vert)[2] >> 8);
    ((MISCVTX *) vtx)[1].y = y + (h * ((int *) vert)[3] >> 8);
    ((MISCVTX *) vtx)[2].x = x + (w * ((int *) vert)[4] >> 8);
    ((MISCVTX *) vtx)[2].y = y + (h * ((int *) vert)[5] >> 8);
    ((MISCVTX *) vtx)[3].x = x + (w * ((int *) vert)[6] >> 8);
    ((MISCVTX *) vtx)[3].y = y + (h * ((int *) vert)[7] >> 8);

    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = ((MISCVTX *) vtx)[2].z = ((MISCVTX *) vtx)[3].z = z;
    ((MISCVTX *) vtx)[0].s = ((MISCVTX *) vtx)[2].s = ((MISCVTX *) vtx)[0].t = ((MISCVTX *) vtx)[1].t = 0.0f;
    ((MISCVTX *) vtx)[1].s = ((MISCVTX *) vtx)[3].s = ((MISCVTX *) vtx)[2].t = ((MISCVTX *) vtx)[3].t = 1.0f;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx4cs

Fits a picture to four points as in TXS_updvtx4c. Shifts all four by (sx, sy) before the field scales them.
================
*/
void TXS_updvtx4cs(void *vtx, void *fld, void *vert, int sx, int sy)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)[0].x = x + ((sx + ((int *) vert)[0]) * w >> 8);
    ((MISCVTX *) vtx)[0].y = y + ((sy + ((int *) vert)[1]) * h >> 8);
    ((MISCVTX *) vtx)[1].x = x + ((sx + ((int *) vert)[2]) * w >> 8);
    ((MISCVTX *) vtx)[1].y = y + ((sy + ((int *) vert)[3]) * h >> 8);
    ((MISCVTX *) vtx)[2].x = x + ((sx + ((int *) vert)[4]) * w >> 8);
    ((MISCVTX *) vtx)[2].y = y + ((sy + ((int *) vert)[5]) * h >> 8);
    ((MISCVTX *) vtx)[3].x = x + ((sx + ((int *) vert)[6]) * w >> 8);
    ((MISCVTX *) vtx)[3].y = y + ((sy + ((int *) vert)[7]) * h >> 8);

    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = ((MISCVTX *) vtx)[2].z = ((MISCVTX *) vtx)[3].z = z;
    ((MISCVTX *) vtx)[0].s = ((MISCVTX *) vtx)[2].s = ((MISCVTX *) vtx)[0].t = ((MISCVTX *) vtx)[1].t = 0.0f;
    ((MISCVTX *) vtx)[1].s = ((MISCVTX *) vtx)[3].s = ((MISCVTX *) vtx)[2].t = ((MISCVTX *) vtx)[3].t = 1.0f;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx6a

Splits a picture into left and right halves. The three pairs of vertices run from bottom to top
at the left edge, the middle and the right edge.
================
*/
void TXS_updvtx6a(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th)
{
    MISCVTX *vt = vtx;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int x0, x1, x2;
    int y0, y2;
    int i;

    x0 = x + (ofsx * w >> 8);
    x2 = x + ((ofsx + tw) * w >> 8);
    x1 = (x0 + x2) >> 1;
    y0 = y + (ofsy * h >> 8);
    y2 = y + ((ofsy + th) * h >> 8);

    for (i = 0; i < 6; i++) {
        vt[i].z = z;
    }

    vt[1].x = x0;   vt[3].x = x1;   vt[5].x = x2;
    vt[0].x = x0;   vt[2].x = x1;   vt[4].x = x2;

    vt[1].y = y0;   vt[3].y = y0;   vt[5].y = y0;
    vt[0].y = y2;   vt[2].y = y2;   vt[4].y = y2;

    vt[1].s = 0.0f; vt[3].s = 0.5f; vt[5].s = 1.0f;
    vt[0].s = 0.0f; vt[2].s = 0.5f; vt[4].s = 1.0f;

    vt[1].t = 0.0f; vt[3].t = 0.0f; vt[5].t = 0.0f;
    vt[0].t = 1.0f; vt[2].t = 1.0f; vt[4].t = 1.0f;

    vt[0].f = 0;
}

/*
================
TXS_updvtx6d

Splits a picture into top and bottom halves. The three pairs of vertices run from left to right
at the top, the middle and the bottom.
================
*/
void TXS_updvtx6d(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th)
{
    MISCVTX *vt = vtx;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int x0, x2;
    int y0, y1, y2;
    int i;

    x0 = x + (ofsx * w >> 8);
    x2 = x + ((ofsx + tw) * w >> 8);
    y0 = y + (ofsy * h >> 8);
    y2 = y + ((ofsy + th) * h >> 8);
    y1 = (y0 + y2) >> 1;

    for (i = 0; i < 6; i++) {
        vt[i].z = z;
    }

    vt[0].x = x0;   vt[1].x = x2;
    vt[2].x = x0;   vt[3].x = x2;
    vt[4].x = x0;   vt[5].x = x2;

    vt[0].y = y0;   vt[1].y = y0;
    vt[2].y = y1;   vt[3].y = y1;
    vt[4].y = y2;   vt[5].y = y2;

    vt[0].s = 0.0f; vt[1].s = 1.0f;
    vt[2].s = 0.0f; vt[3].s = 1.0f;
    vt[4].s = 0.0f; vt[5].s = 1.0f;

    vt[0].t = 0.0f; vt[1].t = 0.0f;
    vt[2].t = 0.5f; vt[3].t = 0.5f;
    vt[4].t = 1.0f; vt[5].t = 1.0f;

    vt[0].f = 0;
}

/*
================
TXS_updvtx9

Places a vertex at each corner and at the middle of each edge of the picture. Vertex zero is the centre.
The others run clockwise from the midpoint of the top edge.
================
*/
void TXS_updvtx9(void *vtx, void *fld, int ofsx, int ofsy, int tw, int th)
{
    MISCVTX *vt = vtx;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int x0, x1, x2;
    int y0, y1, y2;
    int i;

    x0 = x + (ofsx * w >> 8);
    x2 = x + ((ofsx + tw) * w >> 8);
    x1 = (x0 + x2) >> 1;
    y0 = y + (ofsy * h >> 8);
    y2 = y + ((ofsy + th) * h >> 8);
    y1 = (y0 + y2) >> 1;

    for (i = 0; i < 9; i++) {
        vt[i].z = z;
    }

    vt[8].x = x0;   vt[1].x = x1;   vt[2].x = x2;
    vt[7].x = x0;   vt[0].x = x1;   vt[3].x = x2;
    vt[6].x = x0;   vt[5].x = x1;   vt[4].x = x2;

    vt[8].y = y0;   vt[1].y = y0;   vt[2].y = y0;
    vt[7].y = y1;   vt[0].y = y1;   vt[3].y = y1;
    vt[6].y = y2;   vt[5].y = y2;   vt[4].y = y2;

    vt[8].s = 0.0f; vt[1].s = 0.5f; vt[2].s = 1.0f;
    vt[7].s = 0.0f; vt[0].s = 0.5f; vt[3].s = 1.0f;
    vt[6].s = 0.0f; vt[5].s = 0.5f; vt[4].s = 1.0f;

    vt[8].t = 0.0f; vt[1].t = 0.0f; vt[2].t = 0.0f;
    vt[7].t = 0.5f; vt[0].t = 0.5f; vt[3].t = 0.5f;
    vt[6].t = 1.0f; vt[5].t = 1.0f; vt[4].t = 1.0f;

    vt[0].f = 0;
}

/*
================
TXS_updvtx3

Places the corners of a triangle at three scaled offsets from the field's origin. Leaves the texture coordinates alone.
================
*/
void TXS_updvtx3(void *vtx, void *fld, int ox0, int oy0, int ox1, int oy1, int ox2, int oy2)
{
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;

    ((MISCVTX *) vtx)[0].x = x + (ox0 * w >> 8);
    ((MISCVTX *) vtx)[1].x = x + (ox1 * w >> 8);
    ((MISCVTX *) vtx)[2].x = x + (ox2 * w >> 8);
    ((MISCVTX *) vtx)[0].y = y + (oy0 * h >> 8);
    ((MISCVTX *) vtx)[1].y = y + (oy1 * h >> 8);
    ((MISCVTX *) vtx)[2].y = y + (oy2 * h >> 8);
    ((MISCVTX *) vtx)[0].z = ((MISCVTX *) vtx)[1].z = ((MISCVTX *) vtx)[2].z = z;
    ((MISCVTX *) vtx)[0].f = 0;
}

/*
================
TXS_updvtx

Places the tiles of a TXS picture at the given offset. The field scales both the picture and the offset.
Each tile takes two vertices, its top left and bottom right corners.
================
*/
void TXS_updvtx(void *vtx, void *fld, void *d, int ofsx, int ofsy)
{
    MISCVTX *vt = vtx;
    TXSTEX *t = d + ((TXSHEAD *) d)->tex;
    TXSVEC *v;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int vx, vy, tw, th;
    int ox = ofsx, oy = ofsy;
    int i0, j0, i1, j1;

    j0 = ((TXSHEAD *) d)->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        v = d + t->vt;
        j1 = t->nv;
        switch (t->typ) {
        case 0:
            tw = 128;
            th = 64;
            break;
        case 1:
        case 2:
            tw = 256;
            th = 128;
            break;
        case 3:
        case 4:
            tw = 512;
            th = 256;
            break;
        case 5:
            tw = 1024;
            th = 512;
            break;
        }

        for (i1 = 0; i1 < j1; i1++, v++, vt += 2) {
            vx = v->x << 7;
            vy = v->y << 6;
            vt[0].x = x + ((vx + ox) * w >> 8);
            vt[1].x = x + ((vx + ox + tw) * w >> 8);
            vt[0].y = y + ((vy + oy) * h >> 8);
            vt[1].y = y + ((vy + oy + th) * h >> 8);
            vt[0].z = vt[1].z = z;
            vt[0].s = vt[0].t = 0.0f;
            vt[1].s = vt[1].t = 1.0f;
            vt[0].f = 0;
        }
    }
}

/*
================
TXS_updvtx_size

Places two vertices per tile as in TXS_updvtx. The extra scales sw and sh apply to the picture alone.
The field then scales the picture and the offset together.
================
*/
void TXS_updvtx_size(void *vtx, void *fld, void *d, int ofsx, int ofsy, int sw, int sh)
{
    MISCVTX *vt = vtx;
    TXSTEX *t = d + ((TXSHEAD *) d)->tex;
    TXSVEC *v;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int vx, vy, tw, th;
    int ox = ofsx, oy = ofsy;
    int i0, j0, i1, j1;

    j0 = ((TXSHEAD *) d)->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        v = d + t->vt;
        j1 = t->nv;
        switch (t->typ) {
        case 0:
            tw = 128;
            th = 64;
            break;
        case 1:
        case 2:
            tw = 256;
            th = 128;
            break;
        case 3:
        case 4:
            tw = 512;
            th = 256;
            break;
        case 5:
            tw = 1024;
            th = 512;
            break;
        }

        for (i1 = 0; i1 < j1; i1++, v++, vt += 2) {
            vx = v->x << 7;
            vy = v->y << 6;
            vt[0].x = x + (((vx * sw >> 8) + ox) * w >> 8);
            vt[1].x = x + ((((vx + tw) * sw >> 8) + ox) * w >> 8);
            vt[0].y = y + (((vy * sh >> 8) + oy) * h >> 8);
            vt[1].y = y + ((((vy + th) * sh >> 8) + oy) * h >> 8);
            vt[0].z = vt[1].z = z;
            vt[0].s = vt[0].t = 0.0f;
            vt[1].s = vt[1].t = 1.0f;
            vt[0].f = 0;
        }
    }
}

/*
================
TXS_updvtx_spr

Scales all the tiles of a sprite about the same point (cx, cy). Positive offsets move that point left and up
from the field's origin, regardless of scale. Each tile takes two vertices.
================
*/
void TXS_updvtx_spr(void *vtx, void *fld, void *d, int ofsx, int ofsy, int sw, int sh, int cx, int cy)
{
    MISCVTX *vt = vtx;
    TXSTEX *t = d + ((TXSHEAD *) d)->tex;
    TXSVEC *v;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int vx, vy, tw, th;
    int i0, j0, i1, j1;

    sw = sw * w >> 8;
    sh = sh * h >> 8;
    x -= ofsx + (cx * sw >> 8);
    y -= ofsy + (cy * sh >> 8);

    j0 = ((TXSHEAD *) d)->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        v = d + t->vt;
        j1 = t->nv;
        switch (t->typ) {
        case 0:
            tw = 128;
            th = 64;
            break;
        case 1:
        case 2:
            tw = 256;
            th = 128;
            break;
        case 3:
        case 4:
            tw = 512;
            th = 256;
            break;
        case 5:
            tw = 1024;
            th = 512;
            break;
        }

        tw = tw * sw >> 8;
        th = th * sh >> 8;
        for (i1 = 0; i1 < j1; i1++, v++, vt += 2) {
            vx = (v->x << 7) * sw >> 8;
            vy = (v->y << 6) * sh >> 8;
            vt[0].x = x + vx;
            vt[0].y = y + vy;
            vt[1].x = x + vx + tw;
            vt[1].y = y + vy + th;
            vt[0].z = vt[1].z = z;
            vt[0].s = vt[0].t = 0.0f;
            vt[1].s = vt[1].t = 1.0f;
            vt[0].f = 0;
        }
    }
}

/*
================
TXS_updvtx_rot

Scales and rotates the whole picture about (-ofsx, -ofsy). That point lands at (cx, cy) relative to the field's origin.
Each tile takes four vertices in the order used by TXS_updvtx4.
================
*/
void TXS_updvtx_rot(void *vtx, void *fld, void *d, int ofsx, int ofsy, int sw, int sh, int cx, int cy, float rot)
{
    MISCVTX *vt = vtx;
    TXSTEX *t = d + ((TXSHEAD *) d)->tex;
    TXSVEC *v;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int vx, vy, tw, th;
    int ox = ofsx, oy = ofsy;
    int i0, j0, i1, j1;
    float wx0, wy0, wx1, wy1;
    float cs, sn, fw, fh;

    fw = w * sw * (1.0f / 65536.0f);
    fh = h * sh * (1.0f / 65536.0f);

    {
        float csb, snb;

        f_sincos(rot, &snb, &csb);
        cs = csb;
        sn = snb;
    }

    j0 = ((TXSHEAD *) d)->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        v = d + t->vt;
        j1 = t->nv;
        switch (t->typ) {
        case 0:
            tw = 128;
            th = 64;
            break;
        case 1:
        case 2:
            tw = 256;
            th = 128;
            break;
        case 3:
        case 4:
            tw = 512;
            th = 256;
            break;
        case 5:
            tw = 1024;
            th = 512;
            break;
        }

        for (i1 = 0; i1 < j1; i1++, v++, vt += 4) {
            vx = v->x << 7;
            vy = v->y << 6;
            wx0 = vx + ox;
            wy0 = vy + oy;
            wx1 = wx0 + tw;
            wy1 = wy0 + th;
            wx0 *= fw;
            wy0 *= fh;
            wx1 *= fw;
            wy1 *= fh;

            vt[0].x = x + cx + (int) (wx0 * cs + wy0 * sn * 2.0f);
            vt[0].y = y + cy + (int) (wy0 * cs - wx0 * sn * 0.5f);
            vt[1].x = x + cx + (int) (wx1 * cs + wy0 * sn * 2.0f);
            vt[1].y = y + cy + (int) (wy0 * cs - wx1 * sn * 0.5f);
            vt[2].x = x + cx + (int) (wx0 * cs + wy1 * sn * 2.0f);
            vt[2].y = y + cy + (int) (wy1 * cs - wx0 * sn * 0.5f);
            vt[3].x = x + cx + (int) (wx1 * cs + wy1 * sn * 2.0f);
            vt[3].y = y + cy + (int) (wy1 * cs - wx1 * sn * 0.5f);
            vt[0].z = vt[1].z = vt[2].z = vt[3].z = z;
            vt[0].s = vt[2].s = vt[0].t = vt[1].t = 0.0f;
            vt[1].s = vt[3].s = vt[2].t = vt[3].t = 1.0f;
            vt[0].f = 0;
        }
    }
}

/*
================
TXS_updvtx_clip

Crops a picture to a rectangle before applying the offset and scale. Each tile still takes two vertices.
For a tile entirely outside the rectangle, only the first vertex's flag is set to tell the drawing routine to skip it.
================
*/
void TXS_updvtx_clip(void *vtx, void *fld, void *d, int ofsx, int ofsy, int x0, int y0, int x1, int y1)
{
    MISCVTX *vt = vtx;
    TXSTEX *t = d + ((TXSHEAD *) d)->tex;
    TXSVEC *v;
    int x = ((MISCFLD *) fld)->x;
    int y = ((MISCFLD *) fld)->y;
    int w = ((MISCFLD *) fld)->w;
    int h = ((MISCFLD *) fld)->h;
    int z = -((MISCFLD *) fld)->z;
    int vx, vy, vx1, vy1;
    int tw, th;
    int ox = ofsx, oy = ofsy;
    int i0, j0, i1, j1;

    j0 = ((TXSHEAD *) d)->mimg;
    for (i0 = 0; i0 < j0; i0++, t++) {
        v = d + t->vt;
        j1 = t->nv;
        switch (t->typ) {
        case 0:
            tw = 128;
            th = 64;
            break;
        case 1:
        case 2:
            tw = 256;
            th = 128;
            break;
        case 3:
        case 4:
            tw = 512;
            th = 256;
            break;
        case 5:
            tw = 1024;
            th = 512;
            break;
        default:
            tw = 1;
            th = 1;
        }

        for (i1 = 0; i1 < j1; i1++, v++, vt += 2) {
            vx = v->x << 7;
            if (vx >= x1) {
                vt[0].f = 1;
                continue;
            }
            vy = v->y << 6;
            if (vy >= y1) {
                vt[0].f = 1;
                continue;
            }
            vx1 = vx + tw;
            if (vx1 <= x0) {
                vt[0].f = 1;
                continue;
            }
            vy1 = vy + th;
            if (vy1 <= y0) {
                vt[0].f = 1;
                continue;
            }

            if (vx >= x0) {
                vt[0].x = x + ((vx + ox) * w >> 8);
                vt[0].s = 0.0f;
            } else {
                vt[0].x = x + ((x0 + ox) * w >> 8);
                vt[0].s = (float) (x0 - vx) / tw;
            }
            if (vx1 <= x1) {
                vt[1].x = x + ((vx1 + ox) * w >> 8);
                vt[1].s = 1.0f;
            } else {
                vt[1].x = x + ((x1 + ox) * w >> 8);
                vt[1].s = 1.0f - (float) (vx1 - x1) / tw;
            }
            if (vy >= y0) {
                vt[0].y = y + ((vy + oy) * h >> 8);
                vt[0].t = 0.0f;
            } else {
                vt[0].y = y + ((y0 + oy) * h >> 8);
                vt[0].t = (float) (y0 - vy) / th;
            }
            if (vy1 <= y1) {
                vt[1].y = y + ((vy1 + oy) * h >> 8);
                vt[1].t = 1.0f;
            } else {
                vt[1].y = y + ((y1 + oy) * h >> 8);
                vt[1].t = 1.0f - (float) (vy1 - y1) / th;
            }
            vt[0].z = vt[1].z = z;
            vt[0].f = 0;
        }
    }
}
