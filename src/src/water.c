// water.c -- objects with a surface of water: how they are made, changed by scripts and drawn. How the water moves is in procedurals/water/water.c

#include "common.h"

/*
================
OBJ_water_create

Turns an object of the map into water, whose material is that of the object's model. width and height count the points of the grid, and grid_size
is the way between two.
c is how fast waves run. If there is no memory, the object stays as it was. Always returns the object.
================
*/
Object *OBJ_water_create(Object *template, int width, int height, float c, float grid_size, float tex_scale, int flags)
{
    WATERSURFACE *p;

    p = WATERSURF_create(width, height, c, grid_size, tex_scale, flags);
    if (p) {
        WORLD *wp;
        Model *mp;

        template->h.flags &= ~0xC0;
        template->h.type = OBJT_WATER;

        wp = pWorld;
        mp = wp->model->model[template->h.id];
        p->Materials[0] = ((SubModel *) (mp + 1))->material;
    }

    template->pUser = p;
    return template;
}

/*
================
OBJ_water_close
================
*/
void OBJ_water_close(Object *obj)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        Z_Free(p);
        obj->pUser = NULL;
    }
}

/*
================
OBJ_water_update

Moves the water on. Unless bit 1 of the object's flags is set, everything that hangs at the same parent floats on it: it goes up and down and
leans with the waves.
Always returns 0.
================
*/
int OBJ_water_update(WORLD *wp, Object *obj)
{
    WATERSURFACE *p = obj->pUser;
    float minmax[2];

    WATERSURF_update(p, wp->fTime, minmax);
    obj->min.y = minmax[0];
    obj->max.y = minmax[1];

    if (!(obj->h.flags & 0x2)) {
        Object *q;

        for (q = (Object *) obj->h.parent->child; q; q = (Object *) q->h.sibling) {
            vec4d n;

            if (q != obj) {
                matrix m;
                vec4d v;
                float angle;    // our name

                q->location.y = WATERSURF_interpolate(p, q->location.x - obj->location.x, q->location.z - obj->location.z, &n) + obj->location.y;

                V3D_CROSS(&v, &orth_axis[1], &n);
                v3d_normalize(&v);
                angle = f_acos(V3D_DOT(&orth_axis[1], &n));
                m4_from_axisangle(&m, &v, angle);
                V3D_SET(&q->axis[0], m.m00, m.m10, m.m20);
                V3D_SET(&q->axis[1], m.m01, m.m11, m.m21);
                V3D_SET(&q->axis[2], m.m02, m.m12, m.m22);
            }
        }
    }

    return 0;
}

/*
================
OBJ_water_set_flow

Makes the pictures on the water glide
================
*/
void OBJ_water_set_flow(Object *obj, float speed_u, float speed_v)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        p->flow_speed_u = speed_u;
        p->flow_speed_v = speed_v;
    }
}

/*
================
OBJ_water_set_def_damping

Sets how much of a wave is left after each step, for all points that have no damping of their own
================
*/
void OBJ_water_set_def_damping(Object *obj, float damping)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        p->damping = damping;
    }
}

/*
================
OBJ_water_material

Sets one of the three materials: 0 for the water, 1 for the layer above it, 2 for the layer below
================
*/
void OBJ_water_material(Object *obj, int id, int material)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        p->Materials[id] = material;
    }
}

/*
================
OBJ_water_add_drip

Lets something fall into the water: moves the grid's point next to offset by strength, up if it is below the level, otherwise down
================
*/
void OBJ_water_add_drip(Object *obj, vec4d *offset, float strength)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        float f;
        float *q;
        int i;
        int j;

        f = 1.0f / p->grid_width;
        i_modf(offset->x * f + 0.5f, &i);
        i_modf(-offset->z * f + 0.5f, &j);

        if (i < 0) {
            i = 0;
        }
        if (j < 0) {
            j = 0;
        }
        if (i >= p->width) {
            i = p->width - 1;
        }
        if (j >= p->height) {
            j = p->height - 1;
        }

        q = &p->py[0][j * p->width + i];
        if (*q >= 0.0f) {
            *q -= strength;
        } else {
            *q += strength;
        }
    }
}

/*
================
OBJ_water_morph

Fits the grid to a pond that isn't a rectangle, by the numbers of a script's text. data[1] is how many parts follow, with eight numbers for each:
column and row of
its first corner, with the scale and the place of that row in x, and the same for the opposite corner. In between both change evenly.
================
*/
void OBJ_water_morph(Object *obj, INT32 *data)
{
    WATERSURFACE *p = obj->pUser;
    int i;
    int j;
    int k;
    int n;
    int w;

    if (!p) {
        return;
    }

    w = p->width;
    n = data[1];
    data += 2;

    for (i = 0; i < n; i++) {
        int dx;
        int x0 = data[0];
        int y0 = data[1];
        float scale0 = *(float *) &data[2];
        float offset0 = *(float *) &data[3];
        int x1 = data[4];
        int y1 = data[5];
        float scale1 = *(float *) &data[6];
        float offset1 = *(float *) &data[7];
        float do_dz;
        float ds_dz;

        data += 8;

        ds_dz = (scale1 - scale0) / (y1 - y0 + 1);
        do_dz = (offset1 - offset0) / (y1 - y0 + 1);
        dx = x1 - x0 + 1;

        for (j = y0; j <= y1; j++, scale0 += ds_dz) {
            ModelVertex *vp = &p->vp[j * w + x0];
            float s = p->grid_width * scale0;

            for (k = 0; k < dx; k++, vp++) {
                vp->v.x = offset0 + s * k;
            }
            offset0 += do_dz;
        }
    }
}

/*
================
OBJ_water_circular

Bends the square grid into a disc with this radius
================
*/
void OBJ_water_circular(Object *obj, float radius)
{
    WATERSURFACE *p = obj->pUser;
    ModelVertex *vp;
    int i;
    int j;
    int h;
    int w;
    float cx;
    float cy;
    float fcx;
    float fcy;
    float k;
    float l;

    if (!p) {
        return;
    }

    vp = p->vp;
    w = p->width;
    h = p->height;

    cx = (w - 1) * 0.5f;
    cy = (h - 1) * 0.5f;
    fcx = cx * p->grid_width;
    fcy = cy * p->grid_width;

    for (i = 0; i < h; i++) {
        float r;
        vec2d u;
        vec2d v;

        v.y = i - cy;
        k = FABS(v.y);

        for (j = 0; j < w; j++, vp++) {
            // The rings of the disc are the squares around the middle
            u.x = j - cx;
            r = FABS(u.x);
            u.y = v.y;
            if (r < k) {
                r = k;
            }
            l = r * radius / cx;

            v2d_normalize(&u);
            V2D_SCALE2(&u, l);
            vp->v.x = fcx + u.x;
            vp->v.z = -fcy - u.y;
        }
    }
}

/*
================
OBJ_water_fill_damping

Gives the points from column x0 and row z0 to x1 and z1 a damping of their own, if the water was made with room for that
================
*/
void OBJ_water_fill_damping(Object *obj, int x0, int z0, int x1, int z1, float damping)
{
    WATERSURFACE *p = obj->pUser;
    int i;
    int j;
    int w;

    if (p && p->d) {
        w = p->width;
        for (i = z0; i <= z1; i++) {
            float *dp = &p->d[i * w + x0];

            for (j = x0; j <= x1; j++) {
                *dp++ = damping;
            }
        }
    }
}

/*
================
OBJ_water_set_perturbation

Sets how much the light on the water trembles
================
*/
void OBJ_water_set_perturbation(Object *obj, float perturbation)
{
    WATERSURFACE *p = obj->pUser;

    if (p) {
        p->perturbation = perturbation;
    }
}

/*
================
OBJ_water_render

Draws the water with up to three layers: rp first, then the water itself, then the reflection
================
*/
void OBJ_water_render(Object *obj)
{
    WORLD *wp = pWorld;
    Camera *cp = wp->active_camera;
    WATERSURFACE *p = obj->pUser;

    WATERSURF_CalculateWaterNormals(p);
    if (p->lp) {
        WATERSURF_UpdateReflection(p, &obj->location, &cp->location);
    }
    FlushCache(WRITEBACK_DCACHE);

    OBJ_local2world_matrix(&cp->m_local_world, obj);
    RenderEngine_set_matrix(0, &cp->m_local_world);

    if (p->rp) {
        RenderWaterSurface(p, p->rp, p->Materials[2]);
    }
    RenderWaterSurface(p, p->vp, p->Materials[0]);
    if (p->lp) {
        RenderWaterSurface(p, p->lp, p->Materials[1]);
    }
}

/*
================
RenderWaterSurface

Draws one layer of the water. Vector unit 1 has room for 384 points, so as many rows as fit go there at a time, and then a strip of triangles for
each pair of rows.
================
*/
void RenderWaterSurface(WATERSURFACE *p, ModelVertex *vp, int mat_id)
{
    int i;
    int h;
    int n;
    int w;
    ULONG64 *q;
    ULONG64 *tags;
    int nVerts;
    int nLines;

    nLines = p->height - 1;

    RenderEngine_set_material(mat_id);

    w = p->width;
    while (nLines > 0) {
        nVerts = nLines * w + w;
        h = nLines;
        if (nVerts > 384) {
            h = 384 / w - 1;
            nVerts = (h + 1) * w;
        }

        nVerts *= 2;    // each is two quadwords
        tags = get_packet(calc_tag_size(nVerts) + 2);

        q = RenderEngine_flush(UNCACHED(tags));

        i = GetVertexMem(&rs, nVerts);
        SendVertexToVU1withMPGInit(q, i, (vec4d *) vp, nVerts, (UINT32) VU1draw_init >> 3, TRUE);
        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);

        for (i = 0; i < h; i++) {
            int base;
            int j;
            int offs = i * w;
            WORD *t = (WORD *) SCRATCHPAD;

            // The number of points and then their indices, from the lower row and the upper row in turn
            t[0] = w * 2;
            for (j = 0; j < w; j++, offs++) {
                t[j * 2 + 1] = offs + w;
                t[j * 2 + 2] = offs;
            }

            n = (p->width + 4) / 4;
            base = GetIndexMem(&rs, n);

            tags = get_packet(n + 2);
            q = UNCACHED(tags);

            *q = DMA_TAG_CNT | n;
            ((UINT32 *) q)[2] = rs.iNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
            ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(base, n * 2, UNPACK_V4_16, 0);
            q += 2;

            for (j = 0; j < t[0] + 1; j += 4) {
                ((WORD *) q)[0] = t[j];
                ((WORD *) q)[1] = t[j + 1];
                ((WORD *) q)[2] = t[j + 2];
                ((WORD *) q)[3] = t[j + 3];
                q++;
            }
            if (j & 4) {
                *q++ = 0;
            }

            *q++ = DMA_TAG_END;
            ((UINT32 *) q)[0] = SCE_VIF1_SET_ITOP(base, 0);
            ((UINT32 *) q)[1] = SCE_VIF1_SET_MSCAL((UINT32) VU1draw_strip >> 3, 0);

            add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
        }

        nLines -= h;
        vp += h * w;
    }
}
