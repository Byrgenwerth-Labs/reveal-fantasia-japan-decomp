// terrain.c -- draws terrain objects, clipping faces against the view frustum when only partly visible

#include "common.h"

static void render_terr_tri(Camera *cp, int code_or, int num_verts, ModelVertex *pa, ModelVertex *pb);
static void render_whole_terrain(TerrModel *mp);
static void render_partial_terrain(Camera *cp, TerrModel *mp);

/*
================
RenderTerrain

Draws terrain object obj through the active camera.
Draws the whole mesh when its bounding box lies inside the view frustum, or transforms and clips its faces when it crosses a frustum plane.
================
*/
void RenderTerrain(WORLD *wp, Object *obj)
{
    TerrModel *mp = (TerrModel *) wp->model->model[obj->h.id];
    Camera *cp = wp->active_camera;
    vec4d bbox[8];

    OBJ_local2world_matrix(&cp->m_local_world, obj);
    m4_multiply(&cp->m_local_view, &cp->m_local_world, &cp->m_world_view);
    get_bbox_rotated(bbox, &obj->min, &obj->max, &cp->m_local_world);

    switch (bbox_clip(bbox, 6, cp->w_frus)) {
    case 1:
        RenderEngine_set_matrix(0, &cp->m_local_world);
        render_whole_terrain(mp);
        break;
    case 0:
    case 2:
        {
            matrix m;

            m4_set_identity(&m);
            RenderEngine_set_matrix(0, &m);
            render_partial_terrain(cp, mp);
        }
        break;
    }
}

/*
================
render_whole_terrain

Draws every submodel of terrain mp without frustum clipping, assembling each face in scratchpad memory
================
*/
static void render_whole_terrain(TerrModel *mp)
{
    int i;
    int j;
    int k;
    int n;
    WORD *wp;
    UV *uvp;
    ModelVertex *mvp;
    ModelVertex *p;
    TerrSubModel *q;
    ModelVertex *mv = (ModelVertex *) (SCRATCHPAD + 0x3C00);

    mvp = (ModelVertex *) (mp + 1);
    uvp = (UV *) (mvp + mp->num_verts);
    q = (TerrSubModel *) (uvp + mp->num_uv);

    for (i = 0; i < mp->num_submodel; i++) {
        RenderEngine_set_material(q->material);

        wp = (WORD *) (q + 1);
        for (j = 0; j < q->num_faces; j++) {
            n = *wp++;

            for (p = mv, k = 0; k < n; k++, p++) {
                ModelVertex *r = &mvp[wp[0]];
                UV *u = &uvp[wp[1]];

                wp += 2;
                p->v = r->v;
                p->n = r->n;
                p->tu = u->u;
                p->tv = u->v;
            }
            render_poly(n, mv);
        }
        q = (TerrSubModel *) ((BYTE *) q + q->size);
    }
}

/*
================
render_terr_tri

Clips a polygon of num_verts vertices in pa against the frustum planes marked in code_or and draws what remains.
Uses pb as a second vertex buffer and leaves both buffers overwritten.
================
*/
static void render_terr_tri(Camera *cp, int code_or, int num_verts, ModelVertex *pa, ModelVertex *pb)
{
    int i;

    for (i = 0; i < 5 && code_or; i++, code_or >>= 1) {
        if (code_or & 1) {
            ModelVertex *c;

            num_verts = clip_poly(num_verts, pa, &cp->w_frus[i], pb);
            if (num_verts < 3) {
                return;
            }
            c = pa;
            pa = pb;
            pb = c;
        }
    }

    render_poly(num_verts, pa);
}

/*
================
render_partial_terrain

Transforms all vertices of terrain mp into world space in scratchpad memory and draws each face,
clipping against the frustum planes of cp when needed.
Splits partially visible quads into two triangles before clipping.
================
*/
static void render_partial_terrain(Camera *cp, TerrModel *mp)
{
    PolyModelVertex *r;
    WORD *wp;
    int i;
    int j;
    int k;
    int num_verts;
    ModelVertex *mvp;
    ModelVertex *p;
    UV *uvp;
    TerrSubModel *q;
    ModelVertex *mv = (ModelVertex *) (SCRATCHPAD + 0x3C00);

    mvp = (ModelVertex *) (mp + 1);
    uvp = (UV *) (mvp + mp->num_verts);
    q = (TerrSubModel *) (uvp + mp->num_uv);

    // Every point and normal into world space, one behind the other in the scratchpad. The place for the clip codes becomes 0
    __asm__ __volatile__(
            ".set noreorder\n"
            "lhu $2, 0x1c(%2)\n"
            "addiu $3, %2, 0x20\n"
            "lqc2 vf28, 0x100(%1)\n"
            "lqc2 vf29, 0x110(%1)\n"
            "lqc2 vf30, 0x120(%1)\n"
            "lqc2 vf31, 0x130(%1)\n"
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
            ".set reorder" : : "r"((void *) SCRATCHPAD), "r"(cp), "r"(mp) : "$2", "$3");

    for (i = 0; i < mp->num_submodel; i++) {
        RenderEngine_set_material(q->material);

        wp = (WORD *) (q + 1);
        for (j = 0; j < q->num_faces; j++) {
            int code_and;
            int code_or;

            code_and = 0x1F;
            num_verts = *wp++;

            for (p = mv, code_or = 0, k = 0; k < num_verts; k++, p++) {
                int t;
                UV *q;

                r = (PolyModelVertex *) SCRATCHPAD + wp[0];
                q = &uvp[wp[1]];
                wp += 2;

                // The vertex with its place in the picture
                __asm__ __volatile__(
                        "lq $2, 0(%1)\n"
                        "lq $3, 0x10(%1)\n"
                        "sq $2, 0(%0)\n"
                        "sq $3, 0x10(%0)\n"
                        "lw $2, 0(%2)\n"
                        "lw $3, 4(%2)\n"
                        "sw $2, 0xc(%0)\n"
                        "sw $3, 0x1c(%0)" : : "r"(p), "r"(r), "r"(q) : "$2", "$3");

                if (!r->f) {
                    r->f = clip_with_frustum((vec4d *) r, 5, cp->w_frus) | 0x80000000;
                }
                t = r->f & 0x1F;
                code_and &= t;
                code_or |= t;
            }

            if (!code_or) {
                render_poly(num_verts, mv);
            } else if (!code_and) {
                if (num_verts == 4) {
                    // Two triangles of the four corners: 0, 1, 3 at mv, and 1, 2, 3 at mv + 8
                    __asm__ __volatile__(
                            "lq $2, 0x20(%0)\n"
                            "lq $3, 0x30(%0)\n"
                            "lq $4, 0x40(%0)\n"
                            "lq $5, 0x50(%0)\n"
                            "lq $6, 0x60(%0)\n"
                            "lq $7, 0x70(%0)\n"
                            "sq $2, 0x100(%0)\n"
                            "sq $3, 0x110(%0)\n"
                            "sq $4, 0x120(%0)\n"
                            "sq $5, 0x130(%0)\n"
                            "sq $6, 0x140(%0)\n"
                            "sq $7, 0x150(%0)\n"
                            "sq $6, 0x40(%0)\n"
                            "sq $7, 0x50(%0)" : : "r"(mv) : "$2", "$3", "$4", "$5", "$6", "$7");

                    render_terr_tri(cp, code_or, 3, mv, mv + 16);
                    render_terr_tri(cp, code_or, 3, mv + 8, mv + 16);
                } else {
                    render_terr_tri(cp, code_or, 3, mv, mv + 16);
                }
            }
        }
        q = (TerrSubModel *) ((BYTE *) q + q->size);
    }
}
