// clip.c -- clips polygons and their edges against a plane
// The vector operations need 16-byte alignment for both vertex arrays.

#include "common.h"

/*
================
clip_poly

Writes the part of the polygon on or in front of the plane to out and returns its vertex count.
Each crossing adds a vertex with an interpolated normal and texture coordinates.
Supply a first vertex even when nv is zero and a separate output buffer with room for the crossings.
================
*/
int clip_poly(int nv, ModelVertex *in, PLANE *f, ModelVertex *out)
{
    int i;
    int ov;
    int c;
    int c0;
    int d;
    float dist0;
    float dist1;
    float dist2;
    float t;
    ModelVertex *p;
    ModelVertex *q0;
    ModelVertex *q1;

    q1 = in;
    // Keep the projection without the plane offset for the intersection calculation.
    c = (dist1 = V3D_DOT(&q1->v, &f->n)) + f->d >= 0.0f;
    c0 = c;
    dist0 = dist1;

    for (i = 0, ov = 0; i < nv; i++) {
        q0 = q1;
        if (i + 1 >= nv) {
            // The closing edge ends at the first vertex, which we already tested.
            q1 = in;
            d = c0;
            dist2 = dist0;
        } else {
            q1++;
            d = (dist2 = V3D_DOT(&q1->v, &f->n)) + f->d >= 0.0f;
        }

        if (c) {
            // Copies the vertex, 16 bytes at a time
            __asm__ __volatile__(
                    "sll $4, %0, 5\n"
                    "lq $2, 0(%1)\n"
                    "addu $4, $4, %2\n"
                    "lq $3, 16(%1)\n"
                    "sq $2, 0($4)\n"
                    "sq $3, 16($4)" : : "r"(ov), "r"(q0), "r"(out) : "$2", "$3", "$4");
            ov++;
        }

        if (c != d) {
            t = (dist1 + f->d) / (dist1 - dist2);
            p = &out[ov++];

            // The fourth components carry the texture coordinates tu and tv.
            v4d_lerp((vec4d *) &p->v, (vec4d *) &q0->v, (vec4d *) &q1->v, t);
            v4d_lerp((vec4d *) &p->n, (vec4d *) &q0->n, (vec4d *) &q1->n, t);
        }

        dist1 = dist2;
        c = d;
    }
    return ov;
}

/*
================
clip_line

Writes the first endpoint if it is on or in front of the plane, but never copies the second endpoint.
If exactly one endpoint is behind the plane, it adds the intersection with the first endpoint's normal and interpolated texture coordinates.
Returns the number of vertices written, from zero to two.
================
*/
int clip_line(ModelVertex *in, PLANE *f, ModelVertex *out)
{
    int ov;
    int c;
    int d;
    float dist1;
    float dist2;
    float t;
    vec4d v;
    ModelVertex *p;

    ov = 0;

    c = (dist1 = V3D_DOT(&in[0].v, &f->n)) + f->d >= 0.0f;
    d = (dist2 = V3D_DOT(&in[1].v, &f->n)) + f->d >= 0.0f;

    if (c) {
        p = &out[ov++];
        p->v = in[0].v;
        p->n = in[0].n;
        p->tu = in[0].tu;
        p->tv = in[0].tv;
    }

    if (c != d) {
        p = &out[ov++];
        V3D_SUB(&v, &in[1].v, &in[0].v);
        t = (dist1 + f->d) / (dist1 - dist2);
        V3D_SCALE_ADD(&p->v, &in[0].v, &v, t);

        p->n = in[0].n;
        p->tu = (in[1].tu - in[0].tu) * t + in[0].tu;
        p->tv = (in[1].tv - in[0].tv) * t + in[0].tv;
    }
    return ov;
}
