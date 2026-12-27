// objmisc.c -- rotating objects with their children, and jewel glows

#include "common.h"

/*
================
rotate_children_with_matrix

Turns obj, its siblings and all objects hanging below them by the rotation matrix m.
obj must not be NULL.
================
*/
void rotate_children_with_matrix(Object *obj, matrix *m)
{
    do {
        m4_rotate_vector_normalize(m, obj->axis, obj->axis, 3);
        obj->h.flags |= 0x1000000;
        if (obj->h.child) {
            rotate_children_with_matrix((Object *) obj->h.child, m);
        }
        obj = (Object *) obj->h.sibling;
    } while (obj);
}

/*
================
rotate_object_around_axis

Turns obj by angle radians around axis. If obj is a cell, turns all objects inside it as well.
================
*/
void rotate_object_around_axis(Object *obj, vec4d *axis, float angle)
{
    matrix m;

    m4_from_axisangle(&m, axis, angle);
    m4_rotate_vector_normalize(&m, obj->axis, obj->axis, 3);
    obj->h.flags |= 0x1000000;

    if (obj->h.type == OBJT_CELL && obj->h.child) {
        rotate_children_with_matrix((Object *) obj->h.child, &m);
    }
}

/*
================
OBJ_jewel_update

Hides an active jewel unless the player is within a distance of 5 when game flag 857 is set, or 2 otherwise, and
advances its glow. Always returns 0.
================
*/
int OBJ_jewel_update(WORLD *wp, Object *obj)
{
    if (!(obj->h.flags & 0x4000000)) {
        float d;

        if (wp->cnf->f[26] & 0x2000000) {
            d = 25.0f;
        } else {
            d = 4.0f;
        }

        if (v3d_dist_squared(&npc[0]->location, &obj->location) <= d) {
            obj->h.flags &= ~0x40;
        } else {
            obj->h.flags |= 0x40;
        }

        OBJ_flare_update(wp, obj);
    }
    return 0;
}

static FlareVertex DefJewel[] = {
    {
        1, 0.0f, { 0.14f, 0.28f },
        {
            { 0.2f, 0.2f, 0.1f, 0.1f },
            { 0.75f, 0.75f, 0.2f, 0.4f }
        }
    },
    {
        1, 0.0f, { 0.3f, 0.6f },
        {
            { 0.1f, 0.1f, 0.1f, 0.1f },
            { 0.55f, 0.55f, 0.2f, 0.3f }
        }
    },
    {
        3, 0.0f, { 0.2f, 0.4f },
        {
            { 0.2f, 0.2f, 0.5f, 0.1f },
            { 0.6f, 0.6f, 0.8f, 0.7f }
        }
    }
};

/*
================
OBJ_to_jewel

Turns a static map object into a pulsing three-spot jewel glow, freeing its previous user data if owned, and
lifts it slightly above its original height. Does nothing if p is not a static object.
================
*/
void OBJ_to_jewel(WORLD *wp, Object *p)
{
    if (p->h.type == OBJT_STATIC) {
        Flare *q;

        p->h.type = OBJT_JEWEL;
        if (p->pUser && !(p->h.flags & 0x40000000)) {
            Z_Free(p->pUser);
        }

        q = OBJ_add_data(p, sizeof(Flare) + 3 * sizeof(FlareVertex), 0);
        p->pUser = q;
        if (q) {
            FlareVertex *vp;
            float size_max;
            int i;

            q->ps = wp->particle;
            q->hTexture = PS_GetTexture(wp->particle, 12);

            q->nFlare = 3;
            q->algorithm = 0xC003;
            q->t = 0.0f;
            q->period = 5.0f;
            q->s = 0.0f;
            q->f = 0.8f;
            q->a = 0.75f;

            size_max = q->t;

            for (vp = q->v, i = 0; i < q->nFlare; i++, vp++) {
                vp->type = DefJewel[i].type;
                vp->z = DefJewel[i].z;
                vp->size[0] = DefJewel[i].size[0];
                vp->size[1] = DefJewel[i].size[1];
                if (size_max < vp->size[0]) {
                    size_max = vp->size[0];
                }
                if (size_max < vp->size[1]) {
                    size_max = vp->size[1];
                }
                vp->c[0] = DefJewel[i].c[0];
                vp->c[1] = DefJewel[i].c[1];
            }

            p->min.z = p->min.y = p->min.x = -size_max;
            p->min.w = 0.0f;
            p->max.z = p->max.y = p->max.x = size_max;
            p->max.w = 0.0f;
            p->location.y += 0.2f;
        }
    }
}
