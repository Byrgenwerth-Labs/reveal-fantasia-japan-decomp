// thing.c -- movable objects, how they fall and rest on each other

#include "common.h"

/*
================
OBJ_to_thing

Turns a map object into a movable object with default mass.
Other object types are left unchanged.
================
*/
void OBJ_to_thing(Object *p)
{
    if (p->h.type == OBJT_STATIC) {
        p->h.type = OBJT_THING;
        if (p->pUser && !(p->h.flags & 0x40000000)) {
            Z_Free(p->pUser);
        }
        p->pUser = OBJ_add_data(p, sizeof(Thing), 0);

        ((Thing *) p->pUser)->last_pos = p->location;
        ((Thing *) p->pUser)->mass = 1.0f;
    }
}

/*
================
OBJ_thing_test_fall

Checks whether all four bottom corners of an object have no floor or climbable object beneath them.
Returns TRUE with bottom raised to the highest surface below if the object should fall, or FALSE with BObj set
to the supporting object or NULL for the floor.
The caller must run find_first_climbable_object first to prepare the list of nearby objects.
================
*/
BOOL OBJ_thing_test_fall(WORLD *wp, Object *obj, Object **BObj, float *bottom)
{
    vec4d v[4];
    Object *b_obj;
    float y;
    float y0;
    float y1;

    V3D_SET(&v[0], obj->location.x + obj->min.x, obj->location.y, obj->location.z + obj->max.z);
    V3D_SET(&v[1], obj->location.x + obj->max.x, obj->location.y, obj->location.z + obj->max.z);
    V3D_SET(&v[2], obj->location.x + obj->max.x, obj->location.y, obj->location.z + obj->min.z);
    V3D_SET(&v[3], obj->location.x + obj->min.x, obj->location.y, obj->location.z + obj->min.z);

    y = *bottom;

    get_floor_pos_multi(wp, 4, v, &y0, &y1);
    if (obj->location.y - y0 <= 0.001f) {
        *BObj = NULL;
        return FALSE;
    }
    if (y < y0) {
        y = y0;
    }

    find_next_climbable_object(wp, obj, &v[0], &y0, &y1, &b_obj, NULL);
    if (obj->location.y - y0 <= 0.001f) {
        *BObj = b_obj;
        return FALSE;
    }
    if (y < y0) {
        y = y0;
    }

    find_next_climbable_object(wp, obj, &v[1], &y0, &y1, &b_obj, NULL);
    if (obj->location.y - y0 <= 0.001f) {
        *BObj = b_obj;
        return FALSE;
    }
    if (y < y0) {
        y = y0;
    }

    find_next_climbable_object(wp, obj, &v[2], &y0, &y1, &b_obj, NULL);
    if (obj->location.y - y0 <= 0.001f) {
        *BObj = b_obj;
        return FALSE;
    }
    if (y < y0) {
        y = y0;
    }

    find_next_climbable_object(wp, obj, &v[3], &y0, &y1, &b_obj, NULL);
    if (obj->location.y - y0 <= 0.001f) {
        *BObj = b_obj;
        return FALSE;
    }
    if (y < y0) {
        y = y0;
    }

    *bottom = y;
    return TRUE;
}

/*
================
OBJ_thing_physics

Updates a movable object's falling motion, or checks whether a resting object has lost support and should start falling.
Fires the object's script with event 2 when a falling object lands, if its script notification is enabled.
================
*/
void OBJ_thing_physics(WORLD *wp, Object *obj, Thing *tp)
{
    if (tp->flags & 0x800000) {
        if (fall_down(wp, obj, tp, NULL) && (obj->h.flags & 0x20000000) && (tp->flags & 0x8000)) {
            SCR_init_script(wp->script, obj->h.script, (int) obj, 2);
        }
    } else {
        float y0;
        float y1;
        float y2;
        float y3;
        Object *b_obj;

        get_floor_pos(wp, &obj->location, &y0, &y1);
        find_first_climbable_object(wp, obj, &obj->location, &y2, &y3, &b_obj, NULL);

        if (y0 > -3.4028235e+38f) {
            if (y2 > y0) {
                if (obj->location.y - y2 <= 0.001f) {
                on_thing:    // our name
                    OBJ_on_thing(obj, b_obj);
                } else {
                    if (OBJ_thing_test_fall(wp, obj, &b_obj, &y2)) {
                        OBJ_thing_fall(obj, obj->pUser, y2);
                    } else if (b_obj) {
                        goto on_thing;
                    }
                }
            } else {
                if (obj->location.y - y0 > 0.001f) {
                    if (OBJ_thing_test_fall(wp, obj, &b_obj, &y0)) {
                        OBJ_thing_fall(obj, obj->pUser, y0);
                    } else if (b_obj) {
                        goto on_thing;
                    }
                }
            }
        } else if (y2 > -3.4028235e+38f) {
            if (obj->location.y - y2 <= 0.001f) {
                goto on_thing;
            } else {
                if (OBJ_thing_test_fall(wp, obj, &b_obj, &y2)) {
                    OBJ_thing_fall(obj, obj->pUser, y2);
                } else if (b_obj) {
                    goto on_thing;
                }
            }
        }
    }
}

/*
================
OBJ_thing_update

Updates a movable object's physics, carries any actor standing on it along with its movement, and keeps its cell up to date.
Always returns 0.
================
*/
int OBJ_thing_update(WORLD *wp, Object *obj)
{
    Thing *tp = obj->pUser;

    if (!tp) {
        return 0;
    }

    if (!(tp->flags & 0x10)) {
        OBJ_thing_physics(wp, obj, tp);
    }

    if (tp->above && tp->above->h.type == OBJT_ACTOR) {
        vec4d v;

        V3D_SUB(&v, &obj->location, &tp->last_pos);
        if (V3D_MAG_SQUARED(&v) > 0.0f) {
            Actor_add_force(tp->above->pUser, &v);
        }
    }

    tp->last_pos = obj->location;
    update_object_cell(obj);
    return 0;
}

/*
================
OBJ_thing_fall

Starts an actor or movable object falling toward height y under gravity, detaching it from whatever it was resting on.
Actors keep their horizontal speed and reset their fall distance, while movable objects start from rest.
================
*/
void OBJ_thing_fall(Object *obj, Thing *tp, float y)
{
    tp->flags = (tp->flags & ~0x400000) | 0x800000;
    tp->u.p.limit.y = y;

    switch (obj->h.type) {
    case OBJT_ACTOR:
        V3D_SET(&tp->u.p.speed, ((Actor *) tp)->speed.x, 0.0f, ((Actor *) tp)->speed.z);
        ((Actor *) tp)->fall_distance = 0.0f;
        break;
    case OBJT_THING:
        tp->u.p.speed.x = 0.0f;
        tp->u.p.speed.y = 0.0f;
        tp->u.p.speed.z = 0.0f;
        tp->u.p.speed.w = 0.0f;
        break;
    }

    OBJ_off_thing(obj);
    V3D_SET(&tp->u.p.accel, 0.0f, -9.8f, 0.0f);
}

/*
================
OBJ_on_thing

Links an object as resting on top of a movable object b_obj, detaching it from any previous support first.
Does nothing if b_obj is not a movable object or already carries something other than the player, and fires b_obj's script with event 4 if enabled.
================
*/
void OBJ_on_thing(Object *obj, Object *b_obj)
{
    if (b_obj->h.type == OBJT_THING) {
        Thing *tp2 = b_obj->pUser;

        if (tp2->above == obj) {
            return;
        }
        if (tp2->above) {
            if (tp2->above != npc[0]) {
                return;
            }
        }

        if (((Thing *) obj->pUser)->below) {
            OBJ_off_thing(obj);
        }
        tp2->above = obj;
        ((Thing *) obj->pUser)->below = b_obj;
        if ((b_obj->h.flags & 0x20000000) && (tp2->flags & 0x2000)) {
            SCR_init_script(pWorld->script, b_obj->h.script, (int) b_obj, 4);
        }
    }
}

/*
================
OBJ_off_thing

Detaches an actor or movable object from the movable object it is resting on.
Fires the supporting object's script with event 5 if its script notification is enabled.
================
*/
void OBJ_off_thing(Object *obj)
{
    Thing *tp = obj->pUser;

    if (obj->h.type == OBJT_THING || obj->h.type == OBJT_ACTOR) {
        if (tp->below) {
            Object *b_obj = tp->below;    // our name
            Thing *tp2 = b_obj->pUser;

            tp->below = NULL;
            tp2->above = NULL;
            if ((b_obj->h.flags & 0x20000000) && (tp2->flags & 0x1000)) {
                SCR_init_script(pWorld->script, b_obj->h.script, (int) b_obj, 5);
            }
        }
    }
}
