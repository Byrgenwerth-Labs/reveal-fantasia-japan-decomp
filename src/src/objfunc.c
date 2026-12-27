// objfunc.c -- object updates, footing and movement

#include "common.h"

/*
================
fit_to_floor

Lets an actor or movable object take a step or start a fall. When checking the floor below, it reports the water
surface height through water_level if water covers that floor. Otherwise the optional result stays at -3.4028235e+38f.
================
*/
void fit_to_floor(WORLD *wp, Object *obj, float *water_level)
{
    float y;
    float y0;
    float y1;
    float y2;
    float y3;
    float w_y;
    Thing *tp;
    Object *a_obj;
    Object *b_obj;
    Object *c_obj;

    if (obj->h.type != OBJT_ACTOR && obj->h.type != OBJT_THING) {
        return;
    }

    tp = obj->pUser;
    if (current_map < 32) {
        get_floor_pos(wp, &obj->location, &y0, &y1);
        w_y = -3.4028235e+38f;
    } else {
        GetFloorRecursive(wp, obj, &y0, &y1, &w_y);
    }
    find_first_climbable_object(wp, obj, &obj->location, &y2, &y3, &b_obj, &a_obj);

    if (water_level) {
        *water_level = -3.4028235e+38f;
    }

    // A small step up takes precedence over the floor below.
    y = 3.4028235e+38f;
    c_obj = NULL;
    if (y1 < y) {
        y = y1;
    }
    if (y3 < y) {
        y = y3;
        c_obj = a_obj;
    }

    if (y - obj->location.y < 0.6f) {
    step_up:    // our name
        if (tp->below && tp->below != c_obj) {
            OBJ_off_thing(obj);
        }

        if (!(tp->flags & 0x100000)) {
            obj->location.y = y;
            if (tp->flags & 0x800000) {
                tp->flags = (tp->flags & ~0x800000) | 0x400000;
            }
            if (c_obj && c_obj->h.type == OBJT_THING) {
                OBJ_on_thing(obj, c_obj);
            }
        }
        return;
    }

    // Of the surfaces below, only the highest can support the object.
    y = -3.4028235e+38f;
    c_obj = NULL;
    if (y0 > y) {
        y = y0;
    }
    if (y2 > y) {
        y = y2;
        c_obj = b_obj;
    }

    if (y > -3.4028235e+38f) {
        if (w_y > y) {
            if (water_level) {
                *water_level = w_y;
            }
            // It floats with two thirds of its height under water
            if (!(tp->flags & 0x400)) {
                float t = (obj->max.y - obj->min.y) * 2.0f / 3.0f;

                if (tp->flags & (0x40 | 0x80)) {
                    return;
                }
                if (w_y - t < obj->location.y) {
                    y = w_y - t;
                } else {
                    tp->flags |= 0x40;
                    return;
                }
            }
        }

        if (tp->flags & (0x100000 | 0x800000)) {
            if (tp->below) {
                OBJ_off_thing(obj);
            }
            if (y != tp->u.p.limit.y) {
                tp->u.p.limit.y = y;
            }
        } else if (obj->location.y - y < 0.6f) {
            obj->location.y = y;
            if (c_obj && c_obj->h.type == OBJT_THING) {
                OBJ_on_thing(obj, c_obj);
            } else if (tp->below) {
                OBJ_off_thing(obj);
            }
        } else {
            OBJ_thing_fall(obj, tp, y);
        }
    } else {
        // Nothing below: it goes up to the surface above, whatever the height
        y = 3.4028235e+38f;
        if (y1 < y) {
            y = y1;
        }
        if (y3 < y) {
            y = y3;
            c_obj = a_obj;
        }
        if (y < 3.4028235e+38f) {
            goto step_up;
        }
    }
}

/*
================
fall_down

Moves a jumping or falling object for one frame. Any extra speed applies to this frame only.
Returns true on the frame the object lands.
================
*/
BOOL fall_down(WORLD *wp, Object *obj, Thing *p, vec4d *speed_add)
{
    vec4d newloc;
    float max_speed = p->mass * -20.0f;
    BOOL landing = FALSE;

    p->u.p.speed.y += p->u.p.accel.y * p->mass * wp->fTime;
    if (p->u.p.speed.y < max_speed) {
        p->u.p.speed.y = max_speed;
    }

    if (speed_add) {
        vec4d v;

        V3D_ADD(&v, speed_add, &p->u.p.speed);
        V3D_SCALE_ADD(&newloc, &obj->location, &v, wp->fTime);
    } else {
        V3D_SCALE_ADD(&newloc, &obj->location, &p->u.p.speed, wp->fTime);
    }

    if (p->flags & 0x100000) {
        if (p->u.p.speed.y < 0.0f) {
            p->flags = (p->flags & ~0x100000) | 0x800000;
            if (obj->h.type == OBJT_ACTOR) {
                ((Actor *) p)->fall_distance = 0.0f;
            }
        }
    } else if (p->flags & 0x800000) {
        if (newloc.y <= p->u.p.limit.y) {
            p->u.p.speed.y = 0.0f;
            newloc.y = p->u.p.limit.y;
            p->flags = (p->flags & ~0x800000) | 0x400000;
            landing = TRUE;
        }
        if (obj->h.type == OBJT_ACTOR) {
            ((Actor *) p)->fall_distance += obj->location.y - newloc.y;
        }
    }

    obj->location = newloc;
    return landing;
}

/*
================
init_to_floor

Places an actor or movable object on the floor or on top of a climbable object and finds its map cell.
A surface just above the starting position takes precedence over one below it.
================
*/
void init_to_floor(WORLD *wp, Object *obj)
{
    float y0;
    float y1;
    float y2;
    float y3;

    if (obj->h.type != OBJT_ACTOR && obj->h.type != OBJT_THING) {
        return;
    }

    find_first_climbable_object(wp, obj, &obj->location, &y0, &y1, NULL, NULL);
    get_floor_pos(wp, &obj->location, &y2, &y3);

    if (y0 < y2) {
        y0 = y2;
    }
    if (y1 > y3) {
        y1 = y3;
    }

    if (y0 > -3.4028235e+38f) {
        if (y1 < 3.4028235e+38f && y1 - obj->location.y < 0.6f) {
            obj->location.y = y1;
        } else {
            obj->location.y = y0;
        }
    } else if (y1 < 3.4028235e+38f) {
        obj->location.y = y1;
    }

    ((Thing *) obj->pUser)->cell = find_cell_belong_to(wp, obj);
    if (current_map >= 32) {
        OBJ_unlink(obj);
        OBJ_attach_to_parent(cell[((Thing *) obj->pUser)->cell], obj);
    }
}

/*
================
interrogate_object

Starts the script of an object within reach ahead. Returns false if there is no such object.
================
*/
BOOL interrogate_object(WORLD *wp, Object *obj)
{
    Object *candidate = find_forward_object(wp, obj, 1.5f, 60.0f * 3.1415927f / 180.0f, 0x20000000);

    if (candidate) {
        SCR_init_script(wp->script, candidate->h.script, (int) candidate, 0);
        return TRUE;
    }
    return FALSE;
}

/*
================
fn_camera_update

Leaves the camera unchanged and returns zero
================
*/
int fn_camera_update(WORLD *wp, Object *obj)
{
    return 0;
}

/*
================
fn_light_update

Leaves the light unchanged and returns zero
================
*/
int fn_light_update(WORLD *wp, Object *obj)
{
    return 0;
}

/*
================
OBJ_update_walk_motion

Starts the walk and chooses a stopping animation to match the actor's stride near the destination
================
*/
void OBJ_update_walk_motion(Object *obj, Actor *ap, float distance)
{
    switch (ap->curChan) {
    case 0:
        ap->ratio = 1.0f;
        FIG_set_anim(obj, 2);
        ap->nextChan = 3;
        break;
    case 2:
        if (distance < 0.25f) {
            FIG_set_anim(obj, 0);
            ap->nextChan = -1;
            ap->ratio = 1.0f;
        }
        break;
    case 3:
        if (distance < 0.25f) {
            if ((ap->limitTime >> 1) < ap->curTime) {
                FIG_set_anim(obj, 4);
            } else {
                FIG_set_anim(obj, 5);
            }
            ap->nextChan = -1;
            ap->ratio = 1.0f;
        }
        break;
    case 4:
    case 5:
        ap->nextChan = 0;
        break;
    }
}

/*
================
fn_actor_moveto

Updates the actor's walk and facing on the way to a destination. Only horizontal distance counts for arrival.
Always returns zero.
================
*/
int fn_actor_moveto(WORLD *wp, Object *obj)
{
    Actor *ap = obj->pUser;
    float d;
    vec4d v;

    V3D_SUB(&v, &ap->destination, &obj->location);
    v.y = 0.0f;

    d = v3d_normalize(&v);
    OBJ_update_walk_motion(obj, ap, d);

    if (d < 0.01f) {
        obj->h.motion = 2;
    } else {
        d = V3D_DOT(&v, &obj->axis[2]);
        if (d < 0.9876f) {
            float angle = f_acos(d);
            matrix m;

            V3D_CROSS(&v, &obj->axis[2], &v);    // nothing uses the result
            // BUG: the angle is in radians, so it never reaches this limit
            if (angle > 57.295776f) {
                angle = 57.295776f;
            }

            m4_from_axisangle(&m, &orth_axis[1], angle);
            m4_rotate_vector_normalize(&m, obj->axis, obj->axis, 3);
            obj->h.flags |= 0x1000000;
        }
    }
    return 0;
}

/*
================
fn_actor_update

Handles one frame of player control or scripted motion, including movement from the animation.
Clears the actor's force and updates its map cell even when the player is paused. Always returns zero.
================
*/
int fn_actor_update(WORLD *wp, Object *obj)
{
    BOOL update_figure = FALSE;
    Actor *ap = obj->pUser;

    switch (obj->h.motion) {
    case 0:
        break;

    case 9:    // back to the player once both views are closed
        if (!in_menu && !in_first_person) {
            obj->h.motion = 1;
        }
        if (in_first_person) {
            if (ap->flags & 0x200) {
                V3D_ADD2(&obj->location, &ap->force);
            }
        }
        break;
    case 1:
        if (lock_player || targeting || in_menu || in_fairy_eye) {
            update_player_anim(obj, ap, 0.0f);
            FIG_update(wp, obj, wp->fTime);
            if (ap->flags & 0x200) {
                V3D_ADD2(&obj->location, &ap->force);
            }
        } else {
            player_action(wp, obj, ap);
        }
        break;
    case 4:
        fn_actor_moveto(wp, obj);
        update_figure = TRUE;
        break;

    case 2:
        if (ap->curChan != 0) {
            FIG_set_anim(obj, 0);
        }
        // fall through
    case 3:
    case 8:
        update_figure = TRUE;
        break;

    case 5:
        if (ap) {
            OBJ_look_to(obj, ap->target);
        }
        update_figure = TRUE;
        break;
    case 6:
        V3D_SET(&obj->location, 0.0f, 0.0f, 0.0f);
        FIG_update(wp, obj, wp->fTime);
        break;
    case 7:    // turns over the time that the script has set
        {
            float t;
            quaternion q;
            matrix m;

            ap->inter_t += wp->fTime;
            if (ap->inter_t >= ap->inter_t_len) {
                t = 1.0f;
                obj->h.motion = 2;
            } else {
                t = ap->inter_t / ap->inter_t_len;
            }
            quat_slerp(&q, &ap->u.i.i_start_q, &ap->u.i.i_target_q, t);
            quat_normalize(&q, &q);
            quat_to_matrix(&m, &q);
            obj->axis[0].x = m.m00;
            obj->axis[0].y = m.m01;
            obj->axis[0].z = m.m02;
            obj->axis[1].x = m.m10;
            obj->axis[1].y = m.m11;
            obj->axis[1].z = m.m12;
            obj->axis[2].x = m.m20;
            obj->axis[2].y = m.m21;
            obj->axis[2].z = m.m22;
            obj->h.flags |= 0x1000000;
        }
        break;
    }

    if (update_figure) {
        FIG_update(wp, obj, wp->fTime);
        if (FABS(ap->offset_anim.y) > 0.0000001f || (ap->flags & 0x200)) {
            // The animation measures forward travel along its negative Y axis.
            V3D_SCALE(&ap->speed, &obj->axis[2], -ap->offset_anim.y);
            V3D_ADD2(&obj->location, &ap->speed);
            if (ap->flags & 0x200) {
                V3D_ADD2(&obj->location, &ap->force);
            }
            if (!(obj->h.flags & 0x2000000)) {
                fit_to_floor(wp, obj, NULL);
            }
        }
    }
    Actor_remove_force(ap);
    update_object_cell(obj);
    return 0;
}

/*
================
fn_checker_update

Starts the script when the player enters the box. The player must leave before it can trigger again.
Always returns zero.
================
*/
int fn_checker_update(WORLD *wp, Object *obj)
{
    if (lock_player || in_menu || targeting || in_first_person || in_fairy_eye) {
        return 0;
    }

    if (obj->h.script >= 0) {
        Object *p = npc[0];

        if (!p) {
            return 0;
        }
        if (OBJ_point_in_box(wp, obj, p)) {
            if (!(obj->h.flags & 0x4000)) {
                SCR_init_script(wp->script, obj->h.script, (int) obj, 0);
                obj->h.flags |= 0x4000;
            }
        } else {
            obj->h.flags &= ~0x4000;
        }
    }
    return 0;
}

static int (*fn_obj_update[])() = {
    NULL, NULL, fn_camera_update, fn_light_update, NULL, fn_actor_update, NULL, NULL, EffectorUpdate, NULL,
    CLOTH_update, fn_checker_update, SND_updobjsfx, SND_updobjvox, OBJ_thing_update, OBJ_flare_update,
    OBJ_water_update, NULL, NULL, OBJ_jewel_update, OBJ_shoot_update, NULL, NULL
};

/*
================
OBJ_update

Updates the given object and its following siblings, visiting each object's children before the next sibling.
Skips the contents of disabled cells. The caller must supply a first object.
================
*/
void OBJ_update(WORLD *wp, Object *obj)
{
    do {
        int type = obj->h.type;

        if (type > OBJT_CELL && type != OBJT_STATIC) {
            if (!(obj->h.flags & 0x4000000) && fn_obj_update[type]) {
                fn_obj_update[type](wp, obj);
            }
        }
        if (type != OBJT_CELL || !(obj->h.flags & 0x4000000)) {
            if (obj->h.child) {
                OBJ_update(wp, (Object *) obj->h.child);
            }
        }
        obj = (Object *) obj->h.sibling;
    } while (obj);
}

/*
================
OBJ_moveto

Copies the destination and starts the actor walking toward it. Does nothing if the object has no actor data.
================
*/
void OBJ_moveto(Object *p, vec4d *destination)
{
    Actor *q = p->pUser;

    if (q) {
        q->destination = *destination;
        p->h.motion = 4;
    }
}

/*
================
OBJ_is_move_done

Returns true whenever the actor is no longer walking to a destination, even if the walk was interrupted
================
*/
BOOL OBJ_is_move_done(Object *p)
{
    return p->h.motion != 4;
}

/*
================
OBJ_look_to

Turns the first object to face the second, tilting up or down as needed
================
*/
void OBJ_look_to(Object *a, Object *b)
{
    axis_look_at(a->axis, &a->location, &b->location, &orth_axis[1]);
    a->h.flags |= 0x1000000;
}

/*
================
OBJ_dir_to

Turns the object toward the given point without tilting it. Keeps its facing if the horizontal distance is negligible.
================
*/
void OBJ_dir_to(Object *a, vec4d *pos)
{
    vec4d v = *pos;

    V3D_SUB(&v, pos, &a->location);
    v.y = 0.0f;
    if (v3d_normalize(&v) > 0.0000001f) {
        a->axis[2] = v;
        a->axis[1] = orth_axis[1];
        V3D_CROSS(a->axis, &a->axis[1], &a->axis[2]);
        a->h.flags |= 0x1000000;
    }
}
