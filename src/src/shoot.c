// shoot.c -- first-person aiming and firing of fairy projectiles and hooks

#include "common.h"

/*
================
OBJ_prepare_shoot

Sets up the projectile or hook for type, attaches it to parent, and switches into first-person aiming with parent hidden.
Types 508 and 510 are short-range shots that also attach a trailing link object; type 511 is a longer-range thrown projectile.
Returns TRUE on success, or FALSE if a required object or its data cannot be obtained.
================
*/
BOOL OBJ_prepare_shoot(Object *parent, int type)
{
    Object *obj;
    SHOOT *p;

    obj = obj_array[type];
    if (obj) {
        obj->h.type = OBJT_SHOOT;
        if (!obj->pUser) {
            obj->pUser = OBJ_add_data(obj, sizeof(SHOOT), 0);
        }
        p = obj->pUser;
        if (!p) {
            return FALSE;
        }
        memset(p, 0, sizeof(SHOOT));

        p->type = type;
        p->time = 0;
        p->phase = 1;
        p->distance = 0.0f;

        OBJ_unlink(obj);
        OBJ_attach_to_parent(parent, obj);
        obj->h.flags &= ~0x14000000;

        switch (type) {
        case 511:
            p->obj = NULL;
            p->speed = 6.0f;
            p->length = 30.0f;
            break;
        case 508:
        case 510:
            p->obj = obj_array[type - 1];
            if (!p->obj) {
                return FALSE;
            }
            if ((Object *) p->obj->h.parent != obj) {
                OBJ_unlink(p->obj);
                OBJ_attach_to_parent(obj, p->obj);
            }
            p->speed = 4.0f;
            p->length = 10.0f;
            break;
        }

        CAM_init_firstperson(pWorld);
        obj->location = pWorld->active_camera->location;
        obj->location.y -= 0.1f;
        parent->h.flags |= 0x40;
        lock_player = FALSE;
        targeting = TRUE;
        return TRUE;
    }
    return FALSE;
}

/*
================
find_shoot_object

Returns the active shoot child attached to parent, or NULL if there is none
================
*/
Object *find_shoot_object(Object *parent)
{
    Object *obj = (Object *) parent->h.child;

    while (obj) {
        if (obj->h.type == OBJT_SHOOT) {
            return obj;
        }
        obj = (Object *) obj->h.sibling;
    }
    return NULL;
}

/*
================
OBJ_shoot_end

Ends an active shoot by detaching and hiding obj, leaving first-person view, and showing the player again
================
*/
void OBJ_shoot_end(Object *obj)
{
    if (obj->h.type == OBJT_SHOOT) {
        obj->h.type = OBJT_STATIC;
        OBJ_unlink(obj);
        OBJ_attach_to_parent(NULL, obj);
        obj->h.flags |= 0x14000000;
        CAM_end_firstperson(pWorld);
        targeting = FALSE;
        npc[0]->h.flags &= ~(0x4000000 | 0x40);
    }
}

/*
================
OBJ_shoot_begin

Launches the aimed shot attached to parent along the camera's view and locks camera movement.
Plays the launch sound for the most recently used fairy skill if the camera is not already locked.
Returns TRUE if launched, or FALSE if not aiming or no shoot object is attached.
================
*/
BOOL OBJ_shoot_begin(Object *parent)
{
    if (targeting) {
        Object *obj = find_shoot_object(parent);

        if (obj) {
            SHOOT *p = obj->pUser;
            Camera *cp = pWorld->active_camera;

            if (!bCameraLock) {
                switch (SKILL_lastusing()) {
                case 7:
                    SND_sfxplay3d_inst(1, 0, 0, 0x124);
                    break;
                case 13:
                    SND_sfxplay3d_inst(1, 0, 0, 0x122);
                    break;
                case 17:
                    SND_sfxplay3d_inst(1, 0, 0, 0x139);
                    break;
                }
            }
            p->phase = 2;

            obj->axis[0] = cp->axis[0];
            obj->axis[1] = cp->axis[1];
            obj->axis[2] = cp->axis[2];
            if (p->obj) {
                p->obj->axis[0] = cp->axis[0];
                p->obj->axis[1] = cp->axis[1];
                p->obj->axis[2] = cp->axis[2];
            }

            p->origin = obj->location;
            p->distance = 0.0f;

            obj->h.flags &= ~(0x14000000 | 0x40);
            bCameraLock = 1;
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
OBJ_shoot_abort

Cancels an active shoot attached to parent.
Returns TRUE if an active shoot is ended, or FALSE otherwise.
================
*/
BOOL OBJ_shoot_abort(Object *parent)
{
    if (targeting) {
        Object *obj = find_shoot_object(parent);

        if (obj) {
            OBJ_shoot_end(obj);
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
OBJ_shoot_update

Advances an active shoot through aiming, flight, retraction, pulling the parent toward a target, and finish.
When a shot hits an object that accepts shoot scripts, starts its script with a code for the shot type.
Always returns 0.
================
*/
int OBJ_shoot_update(WORLD *wp, Object *obj)
{
    SHOOT *p = obj->pUser;
    Object *target;
    vec4d v;

    if (p->time) {
        p->time--;
        return 0;
    }

    switch (p->phase) {
    case 1:
        bCameraLock = 0;
        target = (Object *) obj->h.parent;    // nothing reads it
        obj->location = wp->active_camera->location;
        obj->location.y -= 0.1f;
        break;

    case 2:
        p->distance += p->speed * wp->fTime;
        if (p->distance > p->length) {
            if (p->type != 511) {
                p->phase = 3;
            } else {
                p->phase = 1;
            }
            break;
        }

        V3D_SCALE_ADD(&v, &p->origin, &obj->axis[2], p->distance);
        if (OBJ_test_collision(wp, obj, &target, &v, obj->max.w)) {
            if ((target->h.flags & 0x20400000) == 0x20400000) {
                int code;

                switch (p->type) {
                case 511:
                    code = 6;
                    break;
                case 510:
                    code = 7;
                    break;
                case 508:
                    code = 8;
                    break;
                }
                SCR_init_script(wp->script, target->h.script, (int) target, code);
                p->done = 1;
            }
            if (p->type != 511) {
                p->phase = 3;
            } else {
                p->phase = p->done ? 5 : 1;
            }
        }
        obj->location = v;
        break;

    case 3:
        p->distance -= p->speed * wp->fTime;
        if (p->distance <= 0.0f) {
            if (p->done) {
                OBJ_shoot_end(obj);
            } else {
                p->phase = 1;
            }
            break;
        }

        V3D_SCALE_ADD(&obj->location, &p->origin, &obj->axis[2], p->distance);
        if (p->item) {
            p->item->location = obj->location;
        }
        break;

    case 4:
        p->distance -= p->speed * wp->fTime;
        if (p->distance <= 0.0f) {
            if (p->done) {
                OBJ_shoot_end(obj);
            } else {
                p->phase = 1;
            }
            break;
        }

        V3D_SCALE_ADD(&p->origin, &p->target, &obj->axis[2], -p->distance);
        target = (Object *) obj->h.parent;
        V3D_SET(&target->location, p->origin.x, p->origin.y - 1.4f, p->origin.z);
        V3D_SET(&wp->active_camera->location, p->origin.x, p->origin.y, p->origin.z);
        break;

    case 5:
        OBJ_shoot_end(obj);
        break;
    }

    return 0;
}

/*
================
OBJ_shoot_render

Draws the targeting reticle in front of the camera while aiming, or the shot and any trailing link segments after launch
================
*/
void OBJ_shoot_render(WORLD *wp, Object *obj)
{
    SHOOT *p = obj->pUser;

    if (p->phase == 1) {
        Object *q;

        q = obj_array[506];
        if (q) {
            Camera *cp = pWorld->active_camera;

            V3D_SCALE_ADD(&q->location, &cp->location, &cp->axis[2], 1.0f);
            V3D_SET(&q->axis[0], -cp->axis[0].x, -cp->axis[0].y, -cp->axis[0].z);
            V3D_COPY3(&q->axis[1], &cp->axis[1]);
            q->axis[1].w = 0.0f;
            V3D_SET(&q->axis[2], -cp->axis[2].x, -cp->axis[2].y, -cp->axis[2].z);

            q->scale.x = q->scale.y = q->scale.z = 0.1f;
            q->h.flags |= 0x80000000;
            render_static_object(wp, q, NULL);
        }
    } else if (p->phase != 5) {
        Object *q = p->obj;
        vec4d prev;
        vec4d v;

        render_static_object(wp, obj, NULL);
        if (p->type == 508 || p->type == 510) {
            prev = obj->location;
            while (1) {
                V3D_SCALE_ADD2(&prev, &obj->axis[2], -0.1f);
                V3D_SUB(&v, &prev, &p->origin);
                if (V3D_DOT(&v, &obj->axis[2]) < 0.0f) {
                    break;
                }
                q->location = prev;
                render_static_object(wp, q, NULL);
            }
        }
    }
}

/*
================
OBJ_shoot_status

Returns the current phase of the shoot attached to parent, or 5 when not aiming or no shoot object is attached
================
*/
int OBJ_shoot_status(Object *parent)
{
    if (targeting) {
        Object *obj = find_shoot_object(parent);

        if (obj) {
            return ((SHOOT *) obj->pUser)->phase;
        }
    }
    return 5;
}

/*
================
OBJ_shoot_set_item

Attaches item to the active shoot on parent so it is carried back as the projectile retracts
================
*/
void OBJ_shoot_set_item(Object *parent, Object *item)
{
    Object *obj = find_shoot_object(parent);

    if (obj) {
        ((SHOOT *) obj->pUser)->item = item;
    }
}

/*
================
OBJ_shoot_goto

Switches the active shoot on parent to pull parent and the camera toward target
================
*/
void OBJ_shoot_goto(Object *parent, vec4d *target)
{
    Object *obj = find_shoot_object(parent);

    if (obj) {
        ((SHOOT *) obj->pUser)->target = *target;
        ((SHOOT *) obj->pUser)->phase = 4;
    }
}

/*
================
OBJ_shoot_set_wait

Pauses updates of the active shoot on parent for time frames
================
*/
void OBJ_shoot_set_wait(Object *parent, int time)
{
    Object *obj = find_shoot_object(parent);

    if (obj) {
        ((SHOOT *) obj->pUser)->time = time;
    }
}

