// flare.c -- glows: coloured spots of light that always face the camera and can pulse

#include "common.h"

static vec4d flare_uv[] = {
    { 0.0f, 0.0f, 0.5f, 0.5f },
    { 0.0f, 0.5f, 0.5f, 1.0f },
    { 0.5f, 0.0f, 1.0f, 0.5f },
    { 0.5f, 0.5f, 1.0f, 1.0f }
};

/*
================
OBJ_flare_create

Makes a glow at pos from the numbers of a script's text: data[1] is how many spots it has and data[2] how it pulses, 1 with a jump, 2 evenly up
and down, 3 like a sine.
data[3] is how fast, data[4] to data[6] go to the wave. From data[7] on each spot has 12 numbers: its place in the picture of glows, how near it
is drawn, two sizes and two colours.
Returns NULL if there is no memory.
================
*/
Object *OBJ_flare_create(WORLD *wp, vec4d *pos, INT32 *data)
{
    Object *p = OBJ_add_object(wp->object);
    Flare *q;
    FlareVertex *vp;
    int i;
    float size_max;

    if (!p) {
        return NULL;
    }

    p->h.type = OBJT_FLARE;
    q = OBJ_add_data(p, sizeof(Flare) + data[1] * sizeof(FlareVertex), 0);
    if (q) {
        p->location = *pos;

        q->ps = wp->particle;
        q->hTexture = PS_GetTexture(wp->particle, 12);

        q->nFlare = data[1];
        q->algorithm = data[2];
        q->t = 0.0f;
        q->period = *(float *) &data[3];
        q->s = *(float *) &data[4];
        q->f = *(float *) &data[5];
        q->a = *(float *) &data[6];

        size_max = q->t;

        for (i = 0, vp = q->v; i < q->nFlare; i++, vp++) {
            vp->type = data[i * 12 + 7];
            vp->z = *(float *) &data[i * 12 + 8];
            vp->size[0] = *(float *) &data[i * 12 + 9];
            vp->size[1] = *(float *) &data[i * 12 + 10];
            if (size_max < vp->size[0]) {
                size_max = vp->size[0];
            }
            if (size_max < vp->size[1]) {
                size_max = vp->size[1];
            }
            vp->c[0].r = *(float *) &data[i * 12 + 11];
            vp->c[0].g = *(float *) &data[i * 12 + 12];
            vp->c[0].b = *(float *) &data[i * 12 + 13];
            vp->c[0].a = *(float *) &data[i * 12 + 14];
            vp->c[1].r = *(float *) &data[i * 12 + 15];
            vp->c[1].g = *(float *) &data[i * 12 + 16];
            vp->c[1].b = *(float *) &data[i * 12 + 17];
            vp->c[1].a = *(float *) &data[i * 12 + 18];
        }

        OBJ_attach_to_parent(wp->root_object, p);
        p->min.z = p->min.y = p->min.x = -size_max;
        p->min.w = 0.0f;
        p->max.z = p->max.y = p->max.x = size_max;
        p->max.w = 0.0f;
    } else {
        OBJ_remove_object(wp->object, p);
        p = NULL;
    }
    return p;
}

/*
================
OBJ_flare_update

Moves the glow's clock on. Always returns 0.
================
*/
int OBJ_flare_update(WORLD *wp, Object *p)
{
    Flare *q = p->pUser;

    q->t += wp->fTime * q->period;
    return 0;
}

/*
================
OBJ_flare_render

Draws the spots around the object's place, all turned to the camera. The wave of this moment, from 0 to 1, says how far each is on the way from
its first size and
colour to the second: bit 15 of algorithm is for the size, bit 14 for the colour, and bit 13 for a colour that is given as hue, saturation and value.
================
*/
void OBJ_flare_render(Object *p)
{
    matrix m;
    FlareVertex *vp;
    Flare *q = p->pUser;
    int i;
    float t;

    switch (q->algorithm & 7) {
    case 1:
        t = Rwave(q->t, q->s, q->f, q->a);
        break;

    case 2:
        t = Twave(q->t, q->s, q->f, q->a);
        break;

    case 3:
        t = Swave(q->t, q->s, q->f, q->a);
        break;

    default:
        t = 0.0f;
        break;
    }

    {
        vec4d *axis = q->ps->wp->active_camera->axis;

        m.m00 = axis[0].x;
        m.m01 = axis[0].y;
        m.m02 = axis[0].z;
        m.m03 = 0.0f;
        m.m10 = axis[1].x;
        m.m11 = axis[1].y;
        m.m12 = axis[1].z;
        m.m13 = 0.0f;
        m.m20 = axis[2].x;
        m.m21 = axis[2].y;
        m.m22 = axis[2].z;
        m.m23 = 0.0f;
        m.m30 = p->location.x;
        m.m31 = p->location.y;
        m.m32 = p->location.z;
        m.m33 = 1.0f;
    }
    RenderEngine_set_matrix(0, &m);

    RenderEngine_set_texture(q->hTexture);
    RenderEngine_set_particle_material(q->nFlare);

    i = calc_tag_size(0);
    if (i > 0) {
        RenderState *prs = &rs;
        int j;
        int n = q->nFlare * 3;
        ULONG64 *r;
        ULONG64 *tags = get_packet(n + i + 3);

        r = RenderEngine_flush(UNCACHED(tags));

        i = GetVertexMem(prs, n);

        *r = DMA_TAG_CNT | n;
        ((UINT32 *) r)[2] = prs->vNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
        ((UINT32 *) r)[3] = SCE_VIF1_SET_UNPACK(i, n, UNPACK_V4_32, 0);
        r += 2;

        // Three quadwords for each spot: distance and size, the colour, the part of the texture
        for (j = 0, vp = q->v; j < q->nFlare; j++, vp++) {
            COLORVALUE c;    // nothing reads it
            float size = vp->size[0];

            if (q->algorithm & 0x8000) {
                size += (vp->size[1] - size) * t;
            }
            ((UINT32 *) r)[0] = 0;
            ((UINT32 *) r)[1] = 0;
            ((float *) r)[2] = vp->z;
            ((float *) r)[3] = size;
            r += 2;

            if (q->algorithm & 0x4000) {
                v4d_lerp((vec4d *) r, (vec4d *) &vp->c[0], (vec4d *) &vp->c[1], t);
            } else if (q->algorithm & 0x2000) {
                COLORVALUEHSV hsv;

                v4d_lerp((vec4d *) &hsv, (vec4d *) &vp->c[0], (vec4d *) &vp->c[1], t);
                hsv_to_rgb((COLORVALUE *) r, &hsv);
            } else {
                __asm__ __volatile__(
                        "lq $8, 0(%1)\n"
                        "sq $8, 0(%0)" : : "r"(r), "r"(&vp->c[0]) : "$8");
            }
            r += 2;

            __asm__ __volatile__(
                    "lq $8, 0(%1)\n"
                    "sq $8, 0(%0)" : : "r"(r), "r"(&flare_uv[vp->type]) : "$8");
            r += 2;
        }

        *r = DMA_TAG_CNT;
        ((UINT32 *) r)[2] = SCE_VIF1_SET_ITOP(i, 0);
        ((UINT32 *) r)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_init >> 3, 0);
        r += 2;
        if (prs->bNeedUpdateGS) {
            r = FlushGSRegs(r, prs, FALSE);
        }

        *r = DMA_TAG_END;
        ((UINT32 *) r)[2] = SCE_VIF1_SET_FLUSH(0);
        ((UINT32 *) r)[3] = SCE_VIF1_SET_MSCALF((UINT32) VU1draw_point_sprites_UV >> 3, 0);

        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
    }

    RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
    RenderEngine_set_state(RS_ALPHABLENDENABLE, FALSE);
}
