// water.c -- how water moves: a grid of points that pull at their neighbours, so that waves run over it
//
// vp has the points as the drawing takes them, py[0] their heights and py[1] the heights one step before, which become the next ones

#include "common.h"

/*
================
WATERSURF_create

Makes a level surface of width x height points, which are grid_size apart and tex_scale of the picture. c is how fast waves run.
flags: 0x10 gives each point a damping of its own, 0x20 a second layer of points for a reflection (lp), 0x40 a third one (rp). Returns NULL if
there is no memory.
================
*/
WATERSURFACE *WATERSURF_create(int width, int height, float c, float grid_size, float tex_scale, int flags)
{
    WATERSURFACE *p;
    DWORD size;
    int i;
    int j;
    int wh = width * height;

    size = sizeof(WATERSURFACE) + wh * (sizeof(ModelVertex) + 2 * sizeof(float));
    if (flags & 0x10) {
        size += wh * sizeof(float);
    }
    if (flags & 0x20) {
        size += wh * sizeof(ModelVertex);
    }
    if (flags & 0x40) {
        size += wh * sizeof(ModelVertex);
    }

    p = Z_Alloc(size);
    if (p) {
        void *q;

        memset(p, 0, size);

        p->width = width;
        p->height = height;
        p->grid_width = grid_size;
        p->c = c;
        p->coeff = (c * c) / (grid_size * grid_size);
        p->damping = 0.9999f;

        p->vp = (ModelVertex *) (p + 1);
        q = p->vp + wh;
        if (flags & 0x20) {
            p->lp = q;
            q += wh * sizeof(ModelVertex);
        }
        if (flags & 0x40) {
            p->rp = q;
            q += wh * sizeof(ModelVertex);
        }
        p->y0 = q;
        q += wh * sizeof(float);
        p->y1 = q;
        q += wh * sizeof(float);
        if (flags & 0x10) {
            p->d = q;
            for (i = 0; i < wh; i++) {
                p->d[i] = 0.9999f;
            }
        }

        p->py[0] = p->y0;
        p->py[1] = p->y1;

        {
            float x;
            float z;
            float u;
            float v;
            ModelVertex *vp;

            p->u0 = -f_floor(tex_scale * width * 0.5f);
            p->v0 = -f_floor(tex_scale * height * 0.5f);
            p->tex_scale = tex_scale;

            vp = p->vp;

            z = 0.0f;
            v = p->v0;
            for (i = 0; i < height; i++) {
                x = 0.0f;
                u = p->u0;
                for (j = 0; j < width; j++, vp++) {
                    vp->v.x = x;
                    vp->v.y = 0.0f;
                    vp->v.z = z;
                    vp->n.x = vp->n.z = 0.0f;
                    vp->n.y = 1.0f;
                    vp->tu = u;
                    vp->tv = v;
                    x += grid_size;
                    u += tex_scale;
                }
                z -= grid_size;
                v += tex_scale;
            }
        }
    }

    return p;
}

/*
================
WATERSURF_close
================
*/
void WATERSURF_close(WATERSURFACE *p)
{
    Z_Free(p);
}

/*
================
WATERSURF_update

Moves the waves on by fTime seconds, and the pictures by their flow. The points at the edge stay where they are.
minmax, if it isn't NULL, gets the lowest and the highest place of the surface.
================
*/
void WATERSURF_update(WATERSURFACE *p, float fTime, float *minmax)
{
    float A;
    float B;
    float miny;
    float maxy;
    int i;
    int j;
    int k;
    int w;
    int h;

    A = p->coeff * fTime * fTime;
    B = 2.0f - 4.0f * A;

    p->wTime += fTime;
    w = p->width;
    h = p->height;
    miny = 3.4028235e+38f;
    maxy = -3.4028235e+38f;

    if (p->d) {
        for (i = 1, k = w; i < h - 1; i++, k += w) {
            float *py0 = &p->py[0][k + 1];
            float *py1 = &p->py[1][k + 1];
            float *pd = &p->d[k + 1];
            float f;
            float y0;
            float y1;
            float y2;

            y0 = py0[-1];
            y1 = py0[0];
            for (j = 1; j < w - 1; j++) {
                y2 = py0[1];
                f = A * (py0[-w] + py0[w] + y0 + y2) + B * y1 - *py1;
                f *= *pd++;
                if (f > maxy) {
                    maxy = f;
                } else if (f < miny) {
                    miny = f;
                }
                *py1++ = f;
                py0++;
                y0 = y1;
                y1 = y2;
            }
        }
    } else {
        for (i = 1, k = w; i < h - 1; i++, k += w) {
            float *py0 = &p->py[0][k + 1];
            float *py1 = &p->py[1][k + 1];
            float f;
            float y0;
            float y1;
            float y2;

            y0 = py0[-1];
            y1 = py0[0];
            for (j = 1; j < w - 1; j++) {
                y2 = py0[1];
                f = A * (py0[-w] + py0[w] + y0 + y2) + B * y1 - *py1;
                f *= p->damping;
                if (f > maxy) {
                    maxy = f;
                } else if (f < miny) {
                    miny = f;
                }
                *py1++ = f;
                py0++;
                y0 = y1;
                y1 = y2;
            }
        }
    }

    {
        float *t = p->py[0];    // our name

        p->py[0] = p->py[1];
        p->py[1] = t;
    }

    p->flow_du = f_fmod(p->flow_du + p->flow_speed_u * fTime, 1024.0f);
    p->flow_dv = f_fmod(p->flow_dv + p->flow_speed_v * fTime, 1024.0f);

    if (minmax) {
        minmax[0] = miny;
        minmax[1] = maxy;
    }
}

/*
================
WATERSURF_CalculateWaterNormalsPerturbed

As WATERSURF_CalculateWaterNormals(), but noise makes the pictures on the water tremble, by perturbation at most
================
*/
void WATERSURF_CalculateWaterNormalsPerturbed(WATERSURFACE *p)
{
    int i;
    int j;
    int k;
    int w;
    int h;
    ModelVertex *vp;
    float u;
    float v;
    float fu;
    float fv;
    float ts;
    float d;
    float t;

    w = p->width;
    h = p->height;
    ts = p->tex_scale;
    d = p->perturbation;
    vp = p->vp;

    fu = i_modf(p->flow_du, &i);
    fv = i_modf(p->flow_dv, &i);
    t = f_fmod(p->wTime, 4096.0f);

    // The first row lies at the edge and never moves
    v = p->v0 + fv;
    u = p->u0 + fu;
    for (j = 0; j < w; j++, vp++) {
        vp->tu = u + d * PerlinNoise_noise2d(u, t);
        vp->tv = v + d * PerlinNoise_noise2d(v, t + 3.1415927f);
        u += ts;
    }

    for (i = 1, k = w; i < h - 1; i++, k += w) {
        float *py0 = &p->py[0][k + 1];

        v += ts;
        u = p->u0 + fu;

        vp->tu = u + d * PerlinNoise_noise2d(u, t);
        vp->tv = v + d * PerlinNoise_noise2d(v, t + 3.1415927f);
        vp++;

        for (j = 1; j < w - 1; j++, vp++) {
            float nx;
            float nz;
            float l;    // our name

            u += ts;

            nx = py0[-1] - py0[1];
            nz = py0[-w] - py0[w];
            l = FRSQRT(nx * nx + 1.0f + nz * nz);
            vp->n.x = nx * l;
            vp->n.y = l;
            vp->n.z = nz * l;

            vp->v.y = *py0++;
            vp->tu = u + d * PerlinNoise_noise2d(u, t);
            vp->tv = v + d * PerlinNoise_noise2d(v, t + 3.1415927f);
        }

        vp->tu = u + ts;
        vp->tv = v;
        vp++;
    }

    // ... and the last one
    v += ts;
    u = p->u0 + fu;
    for (j = 0; j < w; j++, vp++) {
        vp->tu = u + d * PerlinNoise_noise2d(u, t);
        vp->tv = v + d * PerlinNoise_noise2d(v, t + 3.1415927f);
        u += ts;
    }
}

/*
================
WATERSURF_CalculateWaterNormals

Brings the points for the drawing up to date: their heights, where the light comes from, and the place in the picture, which has moved by the flow
================
*/
void WATERSURF_CalculateWaterNormals(WATERSURFACE *p)
{
    int i;
    int j;
    int k;
    int w;
    int h;
    ModelVertex *vp;
    float u;
    float v;
    float fu;
    float fv;    // our name
    float ts;

    if (p->perturbation > 0.0f) {
        WATERSURF_CalculateWaterNormalsPerturbed(p);
        return;
    }

    vp = p->vp;
    w = p->width;
    h = p->height;
    ts = p->tex_scale;

    fu = i_modf(p->flow_du, &i);
    fv = i_modf(p->flow_dv, &i);

    v = p->v0 + fv;
    u = p->u0 + fu;
    for (j = 0; j < w; j++, vp++) {
        vp->tu = u;
        vp->tv = v;
        u += ts;
    }

    for (i = 1, k = w; i < h - 1; i++, k += w) {
        float *py0 = &p->py[0][k + 1];

        v += ts;
        u = p->u0 + fu;

        vp->tu = u;
        vp->tv = v;
        vp++;

        for (j = 1; j < w - 1; j++) {
            __asm__ __volatile__(
                    "add.s %3, %3, %5\n"               // u += ts
                    "subu $2, %1, %2\n"
                    "addu $3, %1, %2\n"
                    "lwc1 $f0, -4(%1)\n"
                    "lwc1 $f1, 4(%1)\n"
                    "lwc1 $f2, 0($2)\n"
                    "lwc1 $f3, 0($3)\n"
                    "li.s $f4, 1.0\n"
                    "sub.s $f0, $f0, $f1\n"             // how much the water falls from the left to the right
                    "sub.s $f2, $f2, $f3\n"             // ... and from the row before to the next one
                    "mul.s $f1, $f0, $f0\n"
                    "mul.s $f3, $f2, $f2\n"
                    "add.s $f1, $f1, $f3\n"
                    "add.s $f1, $f1, $f4\n"
                    "rsqrt.s $f4, $f4, $f1\n"
                    "lw $2, 0(%1)\n"
                    "swc1 %3, 0xC(%0)\n"                // tu, tv
                    "swc1 %4, 0x1C(%0)\n"
                    "mul.s $f0, $f0, $f4\n"
                    "mul.s $f2, $f2, $f4\n"
                    "swc1 $f4, 0x14(%0)\n"              // n
                    "swc1 $f0, 0x10(%0)\n"
                    "swc1 $f2, 0x18(%0)\n"
                    "sw $2, 4(%0)"                      // v.y
                    : : "r"(vp), "r"(py0), "r"(w * 4), "f"(u), "f"(v), "f"(ts) : "$2", "$3", "$f0", "$f1", "$f2", "$f3", "$f4");
            py0++;
            vp++;
        }

        // BUG: the compiler isn't told that the assembly changes u, so the last point of each row gets the place of the second one
        vp->tu = u + ts;
        vp->tv = v;
        vp++;
    }

    v += ts;
    u = p->u0 + fu;
    for (j = 0; j < w; j++, vp++) {
        vp->tu = u;
        vp->tv = v;
        u += ts;
    }
}

/*
================
WATERSURF_UpdateReflection

Fills the layer lp: the same points, but each with the part of its picture that somebody at eye sees mirrored there. origin is the place of the water.
================
*/
void WATERSURF_UpdateReflection(WATERSURFACE *p, vec4d *origin, vec4d *eye)
{
    int i;
    int j;
    int w;
    int h;
    ModelVertex *vp;
    ModelVertex *lp;

    vp = p->vp;
    lp = p->lp;
    w = p->width;
    h = p->height;

    __asm__ __volatile__(
            "lqc2 vf4, 0(%0)\n"
            "lqc2 vf5, 0(%1)\n"
            "lui $2, 0x3FC0\n"                  // 1.5
            "vsub.xyzw vf10, vf0, vf0\n"        // 1, 0, -1
            "vaddw.x vf10, vf10, vf0w\n"
            "vsubw.z vf10, vf10, vf0w\n"
            "ctc2 $2, $vi21" : : "r"(origin), "r"(eye) : "$2");

    for (i = 0; i < h; i++) {
        for (j = 0; j < w; j++) {
            __asm__ __volatile__(
                    "lqc2 vf1, 0(%0)\n"
                    "lqc2 vf2, 0x10(%0)\n"
                    "vadda.xyz ACC, vf1, vf4\n"         // the way from the eye to the point
                    "vmsubw.xyz vf3, vf5, vf0w\n"
                    "vadd.xyz vf8, vf2, vf2\n"
                    "vaddy.x vf6, vf0, vf3y\n"
                    "vaddz.x vf7, vf0, vf3z\n"
                    "vmulax.x ACC, vf3, vf3x\n"         // 1 / its length
                    "vmaddax.x ACC, vf6, vf6x\n"
                    "vmaddx.x vf9, vf7, vf7x\n"
                    "vrsqrt Q, vf0w, vf9x\n"
                    "vmulax.x ACC, vf3, vf8x\n"         // thrown back by the water: way - 2 * normal * (way . normal)
                    "vmadday.x ACC, vf6, vf8y\n"
                    "vmaddz.x vf9, vf7, vf8z\n"
                    "vmulaw.xyz ACC, vf3, vf0w\n"
                    "vmsubx.xyz vf3, vf2, vf9x\n"
                    "vmul.xyz vf3, vf3, vf10\n"
                    "vwaitq\n"
                    "vmulq.xyz vf3, vf3, Q\n"
                    "vadd.xyz vf3, vf3, vf0\n"
                    "vmuli.xyz vf3, vf3, I\n"
                    "vmulx.w vf1, vf0, vf3x\n"          // tu and tv stand behind the place and the normal
                    "vmulz.w vf2, vf0, vf3z\n"
                    "sqc2 vf1, 0(%1)\n"
                    "sqc2 vf2, 0x10(%1)\n"
                    "addiu %0, %0, 0x20\n"              // vp++, lp++
                    "addiu %1, %1, 0x20" : : "r"(vp), "r"(lp));
        }
    }
}

/*
================
WATERSURF_interpolate

Returns how high the water stands at x, z, counted from its corner, and puts the normal there into np. Outside the water it is 0, and the normal
points up.
================
*/
float WATERSURF_interpolate(WATERSURFACE *p, float x, float z, vec4d *np)
{
    int i;
    int j;
    int w;
    int h;
    float a;
    float b;
    float rh;

    rh = 1.0f / p->grid_width;

    a = i_modf(x * rh, &i);
    b = i_modf(-z * rh, &j);

    w = p->width;
    h = p->height;
    if (i < 0 || i > w || j < 0 || j > h) {
        V3D_SET(np, 0.0f, 1.0f, 0.0f);
        return 0.0f;
    } else {
        // BUG: x gives the row and z the column here, everywhere else it is the other way round. So this is the height at another place
        float *py = &p->py[0][i * w + j];
        ModelVertex *q0 = &p->vp[i * w + j];
        ModelVertex *q1 = q0 + 1;
        ModelVertex *q2 = q0 + w;
        ModelVertex *q3 = q2 + 1;
        float c0;
        float c1;
        float c2;
        float c3;

        c0 = (1.0f - a) * (1.0f - b);
        c1 = a * (1.0f - b);
        c2 = b * (1.0f - a);
        c3 = a * b;

        np->x = c0 * q0->n.x + c1 * q1->n.x + c2 * q2->n.x + c3 * q3->n.x;
        np->y = c0 * q0->n.y + c1 * q1->n.y + c2 * q2->n.y + c3 * q3->n.y;
        np->z = c0 * q0->n.z + c1 * q1->n.z + c2 * q2->n.z + c3 * q3->n.z;
        v3d_normalize(np);

        b = c0 * py[0] + c1 * py[1] + c2 * py[w] + c3 * py[w + 1];
        return b;
    }
}
