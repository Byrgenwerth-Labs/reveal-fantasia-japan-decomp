// poly.c -- renders polygonal, planar and front-clipped submodels

#include "common.h"

static void render_whole_planar(PlanarModel *mp, vec4d *eye);
static void render_partial_planar(Camera *cp, PlanarModel *mp);

/*
================
RenderPolySubModelNoClip

Draws every polygon face of submodel p without frustum clipping.
Sets the submodel's material and builds each face's vertices in scratchpad memory before submitting it.
================
*/
void RenderPolySubModelNoClip(Camera *cp, SubModel *p)
{
    ModelVertex *q;
    ModelVertex *r;
    ModelVertex *s;
    WORD *wp;
    int i;
    int j;
    int num_face;
    int num_verts;
    UV *uvp;

    RenderEngine_set_material(p->material);

    q = (ModelVertex *) (p + 1);
    wp = (WORD *) (q + p->num_verts);
    num_face = p->num_faces;
    uvp = (UV *) (wp + p->num_indices);

    for (i = 0; i < num_face; i++) {
        ModelVertex *mv = (ModelVertex *) (SCRATCHPAD + 0x3C00);

        num_verts = *wp++;
        if (p->flags & 0x1) {
            for (j = 0, r = mv; j < num_verts; j++, r++) {
                UV *u;

                s = &q[wp[0]];
                u = &uvp[wp[1]];
                wp += 2;
                // Copies vertex position, normal and texture coordinates to scratchpad
                __asm__ __volatile__(
                        "lq $2, 0(%1)\n"
                        "lq $3, 0x10(%1)\n"
                        "sq $2, 0(%0)\n"
                        "sq $3, 0x10(%0)\n"
                        "lw $2, 0(%2)\n"
                        "lw $3, 4(%2)\n"
                        "sw $2, 0xc(%0)\n"
                        "sw $3, 0x1c(%0)" : : "r"(r), "r"(s), "r"(u) : "$2", "$3");
            }
        } else {
            for (j = 0, r = mv; j < num_verts; j++, r++) {
                *r = q[*wp++];
            }
        }
        render_poly(num_verts, mv);
    }
}

/*
================
RenderPolySubModel

Transforms submodel p into world space on vector unit 0, clips each polygon face against the five camera frustum planes and draws what remains.
Resets the engine's model matrix to identity and sets the submodel's material.
================
*/
void RenderPolySubModel(Camera *cp, SubModel *p)
{
    PolyModelVertex *r;
    ModelVertex *q;
    WORD *wp;
    int i;
    int j;
    int num_face;
    int num_verts;
    matrix m;
    UV *uvp;
    ModelVertex *mv = (ModelVertex *) (SCRATCHPAD + 0x3C00);    // our name

    m4_set_identity(&m);
    RenderEngine_set_matrix(0, &m);
    RenderEngine_set_material(p->material);

    r = (PolyModelVertex *) SCRATCHPAD;
    // Transforms every vertex position and normal into world space in scratchpad memory and clears the clip-code slots
    __asm__ __volatile__(
            ".set noreorder\n"
            "lhu $2, 0x1c(%1)\n"
            "addiu $3, %1, 0x30\n"
            "lqc2 vf28, 0x100(%2)\n"
            "lqc2 vf29, 0x110(%2)\n"
            "lqc2 vf30, 0x120(%2)\n"
            "lqc2 vf31, 0x130(%2)\n"
            "lqc2 vf1, 0($3)\n"
            "lqc2 vf2, 0x10($3)\n"
            "vsub.w vf4, vf0, vf0\n"
            "1:\n"
            "addiu $3, $3, 0x20\n"
            "vmulax.xyzw ACC, vf28, vf1x\n"
            "vmadday.xyzw ACC, vf29, vf1y\n"
            "vmaddaz.xyzw ACC, vf30, vf1z\n"
            "vmaddw.xyzw vf3, vf31, vf0w\n"
            "vsub.w vf3, vf0, vf0\n"
            "vmulax.xyz ACC, vf28, vf2x\n"
            "vmadday.xyz ACC, vf29, vf2y\n"
            "vmaddz.xyz vf4, vf30, vf2z\n"
            "lqc2 vf1, 0($3)\n"
            "lqc2 vf2, 0x10($3)\n"
            "addiu $2, $2, -1\n"
            "sqc2 vf3, 0(%0)\n"
            "sqc2 vf4, 0x10(%0)\n"
            "bgtz $2, 1b\n"
            "addiu %0, %0, 0x20\n"
            ".set reorder" : : "r"(r), "r"(p), "r"(cp) : "$2", "$3");

    wp = (WORD *) ((ModelVertex *) (p + 1) + p->num_verts);
    num_face = p->num_faces;
    uvp = (UV *) (wp + p->num_indices);

    for (i = 0; i < num_face; i++) {
        int code_and;
        int code_or;

        code_and = 0x1F;
        code_or = 0;
        num_verts = *wp++;
        if (p->flags & 0x1) {
            for (q = mv, j = 0; j < num_verts; j++, q++) {
                int t;
                UV *u;

                r = (PolyModelVertex *) SCRATCHPAD + wp[0];
                u = &uvp[wp[1]];
                wp += 2;
                // Copies transformed vertex and its texture coordinates to the polygon scratchpad buffer
                __asm__ __volatile__(
                        "lq $2, 0(%1)\n"
                        "lq $3, 0x10(%1)\n"
                        "sq $2, 0(%0)\n"
                        "sq $3, 0x10(%0)\n"
                        "lw $2, 0(%2)\n"
                        "lw $3, 4(%2)\n"
                        "sw $2, 0xc(%0)\n"
                        "sw $3, 0x1c(%0)" : : "r"(q), "r"(r), "r"(u) : "$2", "$3");
                if (!r->f) {
                    r->f = clip_with_frustum((vec4d *) &r->v, 5, cp->w_frus) | 0x80000000;
                }
                t = r->f & 0x1F;
                code_and &= t;
                code_or |= t;
            }
        } else {
            for (q = mv, j = 0; j < num_verts; j++, q++) {
                int t;

                r = (PolyModelVertex *) SCRATCHPAD + *wp++;
                if (!r->f) {
                    r->f = clip_with_frustum((vec4d *) &r->v, 5, cp->w_frus) | 0x80000000;
                }
                V3D_COPY3(&q->v, &r->v);
                V3D_COPY3(&q->n, &r->n);
                q->tu = q->tv = 0.0f;
                t = r->f & 0x1F;
                code_and &= t;
                code_or |= t;
            }
        }

        if (!code_or) {
            render_poly(num_verts, mv);
        } else if (!code_and) {
            ModelVertex *pa;
            ModelVertex *pb;

            pa = mv;
            pb = pa + 16;
            for (j = 0; j < 5 && code_or; j++, code_or >>= 1) {
                if (code_or & 1) {
                    ModelVertex *c;

                    num_verts = clip_poly(num_verts, pa, &cp->w_frus[j], pb);
                    if (num_verts < 3) {
                        goto next_face;
                    }
                    c = pa;
                    pa = pb;
                    pb = c;
                }
            }
            render_poly(num_verts, pa);
        }
    next_face:    // our name
        ;
    }
}

/*
================
RenderPlanarModel

Tests object obj's bounding box against the camera frustum and draws planar model mp.
If pm is given it is multiplied onto the object's local-to-world matrix; models fully inside the frustum skip polygon clipping.
================
*/
void RenderPlanarModel(Camera *cp, Object *obj, PlanarModel *mp, matrix *pm)
{
    vec4d bbox[8];
    matrix m;

    OBJ_local2world_matrix(&cp->m_local_world, obj);
    if (pm) {
        m4_multiply(&cp->m_local_world, &cp->m_local_world, pm);
    }
    m4_multiply(&cp->m_local_view, &cp->m_local_world, &cp->m_world_view);
    get_bbox_rotated(bbox, &obj->min, &obj->max, &cp->m_local_world);

    switch (bbox_clip(bbox, 6, cp->w_frus)) {
    case 1:
        {
            vec4d v;

            RenderEngine_set_matrix(0, &cp->m_local_world);
            OBJ_world2local_matrix(&m, obj);
            v3d_transform(&v, &cp->location, &m);
            render_whole_planar(mp, &v);
        }
        break;
    case 0:
    case 2:
        m4_set_identity(&m);
        RenderEngine_set_matrix(0, &m);
        render_partial_planar(cp, mp);
        break;
    }
}

/*
================
render_whole_planar

Draws every front-facing polygon of planar model mp without frustum clipping, culling back faces against eye in model space
================
*/
static void render_whole_planar(PlanarModel *mp, vec4d *eye)
{
    int i;
    int j;
    int k;
    int n;
    WORD *wp;
    UV *uvp;
    vec4d *mvp;
    vec4d *nvp;
    vec4d *np;
    TerrSubModel *q;
    ModelVertex *p;
    vec4d t;

    mvp = (vec4d *) (mp + 1);
    nvp = mvp + mp->num_verts;
    uvp = (UV *) (nvp + mp->num_normal);
    q = (TerrSubModel *) (uvp + mp->num_uv);

    for (i = 0; i < mp->num_submodel; i++) {
        RenderEngine_set_material(q->material);

        wp = (WORD *) (q + 1);
        for (j = 0; j < q->num_faces; j++) {
            n = wp[0];
            np = &nvp[wp[1]];
            V3D_SUB(&t, &mvp[wp[2]], eye);
            if (V3D_DOT(&t, np) >= 0.0f) {
                wp += n * 2 + 2;
                continue;
            }
            wp += 2;
            for (k = 0, p = (ModelVertex *) (SCRATCHPAD + 0x3C00); k < n; k++, p++) {
                vec4d *r = &mvp[wp[0]];
                UV *u = &uvp[wp[1]];

                wp += 2;
                V3D_COPY3(&p->v, r);
                V3D_COPY3(&p->n, np);
                p->tu = u->u;
                p->tv = u->v;
            }
            render_poly(n, (ModelVertex *) (SCRATCHPAD + 0x3C00));
        }
        q = (TerrSubModel *) ((BYTE *) q + q->size);
    }
}

/*
================
render_partial_planar

Transforms planar model mp's vertices and normals into world space on vector unit 0 and culls back faces against camera cp.
Clips each surviving polygon against the five frustum planes and draws what remains.
================
*/
static void render_partial_planar(Camera *cp, PlanarModel *mp)
{
    WORD *wp;
    int i;
    int j;
    int k;
    int num_verts;
    vec4d *mvp;
    vec4d *nvp;
    vec4d *np;
    UV *uvp;
    TerrSubModel *q;
    vec4d t;
    vec4d *eye;
    Vert *r;
    ModelVertex *mv = (ModelVertex *) (SCRATCHPAD + 0x3C00);    // our name

    eye = &cp->location;
    mvp = (vec4d *) (mp + 1);
    nvp = mvp + mp->num_verts;
    uvp = (UV *) (nvp + mp->num_normal);
    q = (TerrSubModel *) (uvp + mp->num_uv);

    r = (Vert *) SCRATCHPAD;
    // Transforms the model's vertices into world space in scratchpad memory and zeroes each clip-code word
    __asm__ __volatile__(
            ".set noreorder\n"
            "lhu $2, 0x1c(%2)\n"
            "addiu $3, %2, 0x20\n"
            "lqc2 vf28, 0x100(%3)\n"
            "lqc2 vf29, 0x110(%3)\n"
            "lqc2 vf30, 0x120(%3)\n"
            "lqc2 vf31, 0x130(%3)\n"
            "lqc2 vf1, 0($3)\n"
            "1:\n"
            "addiu $3, $3, 0x10\n"
            "vmulax.xyzw ACC, vf28, vf1x\n"
            "vmadday.xyzw ACC, vf29, vf1y\n"
            "vmaddaz.xyzw ACC, vf30, vf1z\n"
            "vmaddw.xyzw vf2, vf31, vf0w\n"
            "vsub.w vf2, vf0, vf0\n"
            "lqc2 vf1, 0($3)\n"
            "addiu $2, $2, -1\n"
            "sqc2 vf2, 0(%0)\n"
            "bgtz $2, 1b\n"
            "addiu %0, %0, 0x10\n"
            ".set reorder" : "=r"(r) : "0"(r), "r"(mp), "r"(cp) : "$2", "$3");

    // Rotates the face normals into world space directly behind the transformed vertices
    __asm__ __volatile__(
            ".set noreorder\n"
            "lbu $2, 0x1f(%2)\n"
            "lqc2 vf1, 0(%3)\n"
            "1:\n"
            "addiu %3, %3, 0x10\n"
            "vmulax.xyzw ACC, vf28, vf1x\n"
            "vmadday.xyzw ACC, vf29, vf1y\n"
            "vmaddz.xyzw vf2, vf30, vf1z\n"
            "lqc2 vf1, 0(%3)\n"
            "addiu $2, $2, -1\n"
            "sqc2 vf2, 0(%0)\n"
            "bgtz $2, 1b\n"
            "addiu %0, %0, 0x10\n"
            ".set reorder" : "=r"(r) : "0"(r), "r"(mp), "r"(nvp) : "$2");

    nvp = (vec4d *) SCRATCHPAD + mp->num_verts;

    for (i = 0; i < mp->num_submodel; i++) {
        ModelVertex *p;

        RenderEngine_set_material(q->material);

        wp = (WORD *) (q + 1);
        for (j = 0; j < q->num_faces; j++) {
            int code_and;
            int code_or;

            num_verts = wp[0];
            np = &nvp[wp[1]];
            V3D_SUB(&t, (vec4d *) SCRATCHPAD + wp[2], eye);
            if (V3D_DOT(&t, np) >= 0.0f) {
                wp += num_verts * 2 + 2;
                continue;
            }
            wp += 2;
            code_and = 0x1F;
            for (p = mv, k = 0, code_or = 0; k < num_verts; k++, p++) {
                int t;
                UV *q;

                r = (Vert *) SCRATCHPAD + wp[0];
                q = &uvp[wp[1]];
                wp += 2;
                // Packs transformed position, face normal and texture coordinates into the polygon buffer
                __asm__ __volatile__(
                        "lq $2, 0(%1)\n"
                        "lq $3, 0(%2)\n"
                        "sq $2, 0(%0)\n"
                        "sq $3, 0x10(%0)\n"
                        "lw $2, 0(%3)\n"
                        "lw $3, 4(%3)\n"
                        "sw $2, 0xc(%0)\n"
                        "sw $3, 0x1c(%0)" : : "r"(p), "r"(r), "r"(np), "r"(q) : "$2", "$3");
                if (!r->f) {
                    r->f = clip_with_frustum((vec4d *) &r->v, 5, cp->w_frus) | 0x80000000;
                }
                t = r->f & 0x1F;
                code_and &= t;
                code_or |= t;
            }

            if (!code_or) {
                render_poly(num_verts, mv);
            } else if (!code_and) {
                ModelVertex *pa;
                ModelVertex *pb;

                pa = mv;
                pb = pa + 16;
                for (k = 0; k < 5 && code_or; k++, code_or >>= 1) {
                    if (code_or & 1) {
                        ModelVertex *c;

                        num_verts = clip_poly(num_verts, pa, &cp->w_frus[k], pb);
                        if (num_verts < 3) {
                            goto next_face;
                        }
                        c = pa;
                        pa = pb;
                        pb = c;
                    }
                }
                render_poly(num_verts, pa);
            }
        next_face:    // our name
            ;
        }
        q = (TerrSubModel *) ((BYTE *) q + q->size);
    }
}

/*
================
RenderSubModelFrontClip

Transforms and frustum-tests every vertex of triangle-strip submodel p on vector unit 0.
If no vertex is clipped it calls RenderSubModel; otherwise it resets the model matrix, sets the material and clips and draws each strip triangle.
================
*/
void RenderSubModelFrontClip(Camera *cp, SubModel *p)
{
    int i;
    int j;
    int k;
    int num_faces;
    int num_clipped;
    WORD *t;
    BYTE *pClipped;
    matrix m;

    t = (WORD *) SCRATCHPAD;
    k = SCRATCHPAD + 0x3000;
    // Transforms vertices to world space in scratchpad, writes each vertex's 5-plane clip mask and counts clipped vertices
    __asm__ __volatile__(
            ".set noreorder\n"
            "move %0, $0\n"
            "lhu $2, 0x1c(%4)\n"
            "addiu $3, %4, 0x30\n"
            "lqc2 vf20, 0x60(%3)\n"
            "lqc2 vf21, 0x70(%3)\n"
            "lqc2 vf22, 0x80(%3)\n"
            "lqc2 vf23, 0x90(%3)\n"
            "lqc2 vf24, 0xa0(%3)\n"
            "lqc2 vf28, 0x100(%3)\n"
            "lqc2 vf29, 0x110(%3)\n"
            "lqc2 vf30, 0x120(%3)\n"
            "lqc2 vf31, 0x130(%3)\n"
            "lqc2 vf1, 0($3)\n"
            "lqc2 vf2, 0x10($3)\n"
            "1:\n"
            "addiu $3, $3, 0x20\n"
            "vmulax.xyzw ACC, vf28, vf1x\n"
            "vmadday.xyzw ACC, vf29, vf1y\n"
            "vmaddaz.xyzw ACC, vf30, vf1z\n"
            "vmaddw.xyzw vf3, vf31, vf0w\n"
            "vmulax.xyz ACC, vf28, vf2x\n"
            "vmadday.xyz ACC, vf29, vf2y\n"
            "vmaddz.xyz vf4, vf30, vf2z\n"
            "vaddx.w vf4, vf2, vf0x\n"
            "vaddx.w vf3, vf1, vf0x\n"
            "vmul.xyz vf5, vf20, vf3\n"
            "vmul.xyz vf6, vf21, vf3\n"
            "vmul.xyz vf7, vf22, vf3\n"
            "vmul.xyz vf8, vf23, vf3\n"
            "vmul.xyz vf9, vf24, vf3\n"
            "vaddy.x vf5, vf5, vf5y\n"
            "vaddy.x vf6, vf6, vf6y\n"
            "vaddy.x vf7, vf7, vf7y\n"
            "vaddy.x vf8, vf8, vf8y\n"
            "vaddy.x vf9, vf9, vf9y\n"
            "vaddz.x vf5, vf5, vf5z\n"
            "vaddz.x vf6, vf6, vf6z\n"
            "vaddz.x vf7, vf7, vf7z\n"
            "vaddz.x vf8, vf8, vf8z\n"
            "vaddz.x vf9, vf9, vf9z\n"
            "vaddw.x vf5, vf5, vf20w\n"
            "vaddw.x vf6, vf6, vf21w\n"
            "vaddw.x vf7, vf7, vf22w\n"
            "vaddw.x vf8, vf8, vf23w\n"
            "vaddw.x vf9, vf9, vf24w\n"
            "qmfc2 $4, vf5\n"
            "qmfc2 $5, vf6\n"
            "qmfc2 $6, vf7\n"
            "qmfc2 $7, vf8\n"
            "qmfc2 $8, vf9\n"
            "srl $4, $4, 31\n"
            "srl $5, $5, 31\n"
            "srl $6, $6, 31\n"
            "srl $7, $7, 31\n"
            "srl $8, $8, 31\n"
            "andi $4, $4, 1\n"
            "andi $5, $5, 1\n"
            "andi $6, $6, 1\n"
            "andi $7, $7, 1\n"
            "andi $8, $8, 1\n"
            "sll $5, $5, 1\n"
            "sll $6, $6, 2\n"
            "sll $7, $7, 3\n"
            "sll $8, $8, 4\n"
            "lqc2 vf1, 0($3)\n"
            "lqc2 vf2, 0x10($3)\n"
            "or $5, $5, $6\n"
            "or $7, $7, $8\n"
            "addiu $2, $2, -1\n"
            "sqc2 vf3, 0(%1)\n"
            "or $4, $4, $5\n"
            "or $4, $4, $7\n"
            "sqc2 vf4, 0x10(%1)\n"
            "sb $4, 0(%2)\n"
            "slt $5, $0, $4\n"
            "addiu %2, %2, 1\n"
            "addiu %1, %1, 0x20\n"
            "bgtz $2, 1b\n"
            "addu %0, %0, $5\n"
            ".set reorder" : "=&r"(num_clipped) : "r"(t), "r"(k), "r"(cp), "r"(p) : "$2", "$3", "$4", "$5", "$6", "$7", "$8");

    if (!num_clipped) {
        RenderSubModel(p);
        return;
    }

    m4_set_identity(&m);
    RenderEngine_set_matrix(0, &m);
    RenderEngine_set_material(p->material);

    t = (WORD *) ((ModelVertex *) (p + 1) + p->num_verts);
    num_faces = p->num_faces;
    pClipped = (BYTE *) (SCRATCHPAD + 0x3000);

    for (i = 0; i < num_faces; i++, t += 2) {
        int num_tris;

        num_tris = *t++ - 2;
        for (j = 0; j < num_tris; j++, t++) {
            int n;
            int idx0;
            int idx1;
            int idx2;
            int code_or;

            if ((j & 1) == 0) {
                idx0 = t[0];
                idx2 = t[2];
            } else {
                idx0 = t[2];
                idx2 = t[0];
            }
            idx1 = t[1];
            if (idx0 == idx1 || idx0 == idx2 || idx1 == idx2) {
                continue;
            }

            // Copies the three indexed vertices from scratchpad into the triangle work buffer at 0x70003800
            __asm__ __volatile__(
                    "sll $2, %2, 5\n"
                    "sll $3, %3, 5\n"
                    "sll $4, %4, 5\n"
                    "addu $2, $2, %1\n"
                    "addu $3, $3, %1\n"
                    "addu $4, $4, %1\n"
                    "lq $5, 0($2)\n"
                    "lq $6, 0x10($2)\n"
                    "lq $7, 0($3)\n"
                    "lq $8, 0x10($3)\n"
                    "lq $2, 0($4)\n"
                    "lq $3, 0x10($4)\n"
                    "sq $5, 0(%0)\n"
                    "sq $6, 0x10(%0)\n"
                    "sq $7, 0x20(%0)\n"
                    "sq $8, 0x30(%0)\n"
                    "sq $2, 0x40(%0)\n"
                    "sq $3, 0x50(%0)"
                    : : "r"((ModelVertex *) (SCRATCHPAD + 0x3800)), "r"((ModelVertex *) SCRATCHPAD), "r"(idx0), "r"(idx1), "r"(idx2)
                    : "$2", "$3", "$4", "$5", "$6", "$7", "$8");

            code_or = pClipped[idx0] | pClipped[idx1] | pClipped[idx2];
            if (code_or) {
                ModelVertex *a;
                ModelVertex *b;

                if (pClipped[idx0] & pClipped[idx1] & pClipped[idx2]) {
                    continue;
                }

                a = (ModelVertex *) (SCRATCHPAD + 0x3800);
                b = (ModelVertex *) (SCRATCHPAD + 0x3C00);
                n = 3;
                for (k = 0; k < 5; k++, code_or >>= 1) {
                    if (code_or & 1) {
                        ModelVertex *c;

                        n = clip_poly(n, a, &cp->w_frus[k], b);
                        if (n < 3) {
                            break;
                        }
                        c = a;
                        a = b;
                        b = c;
                    }
                }
                if (n < 3) {
                    continue;
                }
                render_poly(n, a);
            } else {
                render_poly(3, (ModelVertex *) (SCRATCHPAD + 0x3800));
            }
        }
    }
}
