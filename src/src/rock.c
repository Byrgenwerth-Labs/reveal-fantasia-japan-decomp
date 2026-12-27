// rock.c -- breaks a rock into fragments and sends them flying outward

#include "common.h"

/*
================
EFF_ROCK_init

Replaces the parent rock with its target group of fragments and prepares each fragment to fly outward from a point just
above the rock. Does nothing if the effector has no parent or no target.
================
*/
void EFF_ROCK_init(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Object *target = p->pTarget;
    Object *child;

    if (parent && target) {
        vec4d v;

        p->u.x.origin = parent->location;
        p->u.x.origin.y += 0.5f;
        obj->location = p->u.x.origin;

        OBJ_unlink(target);
        OBJ_attach_to_parent((Object *) parent->h.parent, target);
        V3D_SUB(&v, &parent->location, &target->location);
        OBJ_translate(target, &v, FALSE);

        target->h.flags &= ~0x4000000;
        parent->h.flags |= 0x4000000 | 0x40;

        for (child = (Object *) target->h.child; child; child = (Object *) child->h.sibling) {
            EXPRock *q;

            if (!child->pUser) {
                child->pUser = OBJ_add_data(child, sizeof(EXPRock), 0);
            }
            q = child->pUser;
            if (q) {
                q->location = child->location;
                V3D_MIDPOINT(&v, &child->min, &child->max);
                q->pivot = v;
                V3D_ADD2(&v, &child->location);
                q->dist = v3d_normalized_dir(&q->dir, &p->u.x.origin, &v);
            }
        }
    }
}

/*
================
EFF_ROCK_explode

Moves the rock fragments outward from the explosion centre each frame. When the duration expires, it detaches and disables
the fragment group, restores each fragment to its starting position, clears the target and marks the effect finished.
================
*/
void EFF_ROCK_explode(WORLD *wp, Object *obj, Effector *p)
{
    Object *target;
    Object *child;
    vec4d v;
    EXPRock *q;

    target = p->pTarget;
    if (!target) {
        return;
    }

    p->inter_t += wp->fTime;

    if (p->inter_t > p->inter_t_len) {
        OBJ_unlink(target);
        OBJ_attach_to_parent(NULL, target);
        target->h.flags |= 0x4000000;

        for (child = (Object *) target->h.child; child; child = (Object *) child->h.sibling) {
            q = child->pUser;
            if (q) {
                child->location = q->location;
            }
        }
        p->pTarget = NULL;
        p->i_flag |= EFFF_FINISHED;
        return;
    }

    for (child = (Object *) target->h.child; child; child = (Object *) child->h.sibling) {
        q = child->pUser;

        if (q) {
            V3D_SCALE(&v, &q->dir, p->inter_t * p->u.x.speed + q->dist);
            V3D_SUB(&v, &v, &q->pivot);
            V3D_ADD(&child->location, &v, &p->u.x.origin);
        }
    }
}
