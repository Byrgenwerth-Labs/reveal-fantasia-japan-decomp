// billbrd.c -- draws groups of upright billboards from a shared quad

#include "common.h"

/*
================
init_billboard_group

Reserves room for one quad per child and puts the shared vertices in draw order once.
The group needs at least one child because the first child supplies the model.
================
*/
void init_billboard_group(WORLD *wp, BillboardGroup *parent)
{
    Object *p = (Object *) parent->h.child;
    int n;

    for (n = 0; p; p = (Object *) p->h.sibling) {
        n++;
    }

    parent->num_child = n;
    parent->h.type = OBJT_BILLBOARD;
    parent->pVB = Z_Alloc(n * 4 * sizeof(ModelVertex));

    {
        Model *mp;
        SubModel *q;
        ModelVertex *o;
        ModelVertex t[4];
        LPWORD pIdx;
        int i;

        p = (Object *) parent->h.child;
        mp = wp->model->model[p->h.id];
        q = (SubModel *) (mp + 1);
        if (q->flags & 0x4000) {
            return;
        }

        o = (ModelVertex *) (q + 1);
        pIdx = (LPWORD) ((ModelVertex *) (q + 1) + q->num_verts);

        // A later index can refer to a vertex we have already replaced.
        memcpy(t, o, sizeof(t));
        for (i = 0; i < 4; i++) {
            o[i] = t[pIdx[i + 1]];
            pIdx[i + 1] = i;
        }
        q->flags |= 0x4000;
    }
}

/*
================
release_billboard_group

Frees the group's vertex buffer. Other groups can keep using the shared quad.
================
*/
void release_billboard_group(BillboardGroup *parent)
{
    if (parent->pVB) {
        Z_Free(parent->pVB);
    }
    parent->pVB = NULL;
}

/*
================
render_billboard_group

Draws a copy of the first child's quad at each child's position.
Each copy turns to face the camera while staying upright.
The number of children must stay the same as when the group was set up.
================
*/
void render_billboard_group(WORLD *wp, BillboardGroup *parent)
{
    Object *p = (Object *) parent->h.child;
    Model *mp;
    matrix m;
    Camera *cam;
    SubModel *q;
    ModelVertex *o;
    vec4d v;
    vec4d *p_vb = parent->pVB;

    if (!p_vb) {
        return;
    }

    cam = wp->active_camera;
    mp = wp->model->model[p->h.id];
    q = (SubModel *) (mp + 1);
    o = (ModelVertex *) (q + 1);

    // The vertices go into the buffer in world coordinates.
    m4_set_identity(&cam->m_local_world);
    RenderEngine_set_matrix(0, &cam->m_local_world);

    while (p) {
        V3D_SUB(&v, &cam->location, &p->location);
        m4_rotation_matrix_Y(&m, f_atan2(v.x, v.z) + 3.1415927f);

        // Turns the quad's four vertices by m and moves them to the child. The normals only turn, and w, which holds a texture coordinate, is copied
        // The loop also moves p_vb on to the next quad, though it is only given as an input
        __asm__ __volatile__(
                ".set noreorder\n"
                "move $3, %3\n"
                "lqc2 vf1, 0(%1)\n"             // the matrix
                "lqc2 vf2, 16(%1)\n"
                "lqc2 vf3, 32(%1)\n"
                "lqc2 vf4, 0(%2)\n"             // the place
                "lqc2 vf5, 0($3)\n"             // a position
                "lqc2 vf6, 16($3)\n"            // and its normal
                "li $2, 4\n"
                "1: addiu $3, $3, 32\n"
                "vmove.w vf7, vf5\n"
                "vmulax.xyz ACC, vf1, vf5x\n"
                "vmadday.xyz ACC, vf2, vf5y\n"
                "vmaddaz.xyz ACC, vf3, vf5z\n"
                "vmaddw.xyz vf7, vf4, vf0w\n"
                "vmove.w vf8, vf6\n"
                "vmulax.xyz ACC, vf1, vf6x\n"
                "vmadday.xyz ACC, vf2, vf6y\n"
                "vmaddz.xyz vf8, vf3, vf6z\n"
                "addiu $2, $2, -1\n"
                "lqc2 vf5, 0($3)\n"             // the next ones
                "lqc2 vf6, 16($3)\n"
                "sqc2 vf7, 0(%0)\n"
                "sqc2 vf8, 16(%0)\n"
                "bgtz $2, 1b\n"
                "addiu %0, %0, 32\n"
                ".set reorder" : : "r"(p_vb), "r"(&m), "r"(&p->location), "r"(o) : "$2", "$3");
        p = (Object *) p->h.sibling;
    }

    FlushCache(WRITEBACK_DCACHE);
    RenderQuad(q, parent->num_child, parent->pVB);
}
