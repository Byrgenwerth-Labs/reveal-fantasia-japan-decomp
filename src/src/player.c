// player.c -- player controls, actions and animation

#include "common.h"

static void player_test_if_glide(WORLD *wp, Object *obj, Actor *ap);
static WORD RefVLift[] = { 11, 12 };
static WORD RefVFootBwd[] = { 18, 19 };
static WORD RefVFootFwd[] = { 13, 14 };

/*
================
pause_player

Pauses the player for a menu if the player is in the scene
================
*/
void pause_player(void)
{
    Object *p = npc[0];

    if (p) {
        in_menu = TRUE;
        p->h.motion = 9;
    }
}

/*
================
start_fairy_eye

Places the Fairy Eye camera just ahead of the player at eye level, facing the same way
================
*/
void start_fairy_eye(Object *p)
{
    WORLD *wp = pWorld;
    Camera *cp = wp->active_camera;

    cp->mode = CAMM_NONE;
    wp->active_camera = CAM_get_camera(1);
    *wp->active_camera = *cp;

    cp = wp->active_camera;
    cp->mode = CAMM_FLY_THROUGH;
    V3D_SET(&cp->location, p->location.x, p->location.y + 1.7f, p->location.z);
    memcpy(cp->axis, p->axis, sizeof(cp->axis));
    V3D_SCALE_ADD2(&cp->location, &cp->axis[2], 0.25f);
    cp->follow_object = p;

    in_fairy_eye = TRUE;
}

/*
================
player_action_start

Tries to start an action for the player in the scene. Climbing, lifting and pushing require a target.
Returns TRUE only when an animation starts, so preparing a shot or switching to Fairy Eye returns FALSE.
================
*/
BOOL player_action_start(int action, Object *target)
{
    Object *p = npc[0];
    Actor *ap;
    float d;
    int next_chan = -1;
    float t_min_y;
    float t_max_y;

    ap = p->pUser;
    ap->target = target;
    if (target) {
        t_min_y = target->location.y + target->min.y;
        t_max_y = target->location.y + target->max.y;
    }

    switch (action) {
    case 0:
        ap->flags &= ~(0x4 | 0x40 | 0x400 | 0x100000 | 0x800000);
        // fall through
    case 14:
    case 15:
        ap->mass = 1.0f;
        next_chan = 0;
        break;

    case 1:    // Ladder
        d = p->location.y + ap->height;
        if (d >= t_min_y + 0.75f) {
            if (d > t_max_y) {
                if (p->location.y <= t_max_y) {
                    next_chan = 60;
                }
            } else {
                next_chan = 57;
            }
            ap->u.c.climb_top = ap->u.c.climb_bottom = target->location;
            ap->u.c.climb_top.y = t_max_y;
        }
        if (next_chan == 60) {
            matrix m;

            // Turn around to climb down from the top of the ladder.
            m4_rotation_matrix_Y(&m, 3.1415927f);
            m4_rotate_vector(&m, p->axis, p->axis, 3);
            p->h.flags |= 0x1000000;
        }
        ap->flags &= ~(0x4 | 0x40 | 0x400 | 0x100000 | 0x800000);
        ap->mass = 1.0f;
        ap->offset_z = 0.777f;
        break;

    case 2:    // Climb onto an object
        if (p->location.y + 1.6f > t_max_y) {
            if (target->h.type == OBJT_THING) {
                if (((Thing *) target->pUser)->above) {
                    break;
                }
            }
            if (OBJ_climb_point(p, target, &ap->u.c.climb_top, 0.5f)) {
                ap->u.c.start_pos = p->location;
                ap->inter_t = -1.0f;
                next_chan = 56;
                ap->offset_z = 0.777f;
            }
        }
        break;

    case 3:    // Lift
        if (p->location.y < t_max_y && p->location.y + ap->height > t_min_y) {
            if (p->location.y + 1.0f > t_min_y) {
                next_chan = 65;
            } else if (p->location.y + 1.5f > t_min_y) {
                next_chan = 66;
            } else {
                next_chan = 67;
            }

            if (target->h.type == OBJT_STATIC) {
                OBJ_to_thing(target);
            }
            if (target->h.flags & 0x4) {
                target->h.flags &= ~0x4;
                ((Thing *) target->pUser)->flags |= 0x200000;
            }
            target->h.flags |= 0x4000000;

            OBJ_dir_to(p, &target->location);
            ap->flags &= ~0x20;
            ap->offset_z = 0.777f;
        }
        break;

    case 6:    // Push
        if (OBJ_align_push_direction(p, target)) {
            ap->flags &= ~0x20;
            if (target->h.type == OBJT_THING) {
                if (((Thing *) target->pUser)->above) {
                    ap->flags |= 0x20;
                }
            }
            ap->u.c.start_pos = target->location;
            V3D_ADD(&ap->u.c.climb_top, &target->location, &p->axis[2]);

            if (PredictCollision(target, &p->axis[2])) {
                ap->flags |= 0x20;
            }
            next_chan = 64;
        }
        break;

    case 8:
        OBJ_prepare_shoot(p, 511);
        break;
    case 9:
        OBJ_prepare_shoot(p, 510);
        break;
    case 10:
        OBJ_prepare_shoot(p, 508);
        break;

    case 17:
        start_fairy_eye(p);
        break;

    case 13:    // Jump
    case 16:    // Recoil from a hit
        ap->fall_distance = 0.0f;
        ap->flags = (ap->flags & ~0x400000) | 0x100000;
        ap->u.p.limit.y = p->location.y;

        V3D_SET(&ap->u.p.speed, 0.0f, 6.8f, 0.0f);
        V3D_SET(&ap->u.p.accel, 0.0f, -19.6f, 0.0f);
        next_chan = action == 13 ? 1 : 119;
        ap->offset_z = 0.777f;
        break;
    }

    if (next_chan != -1) {
        FIG_set_anim(p, next_chan);
        ap->action_backup = ap->action;
        ap->action = action;
        ap->ratio = 1.0f;
        return TRUE;
    }
    return FALSE;
}

/*
================
reset_player_action

Sets the player's action and cancels any queued animation. Keeps the current animation running if it is the one requested.
================
*/
void reset_player_action(Object *obj, Actor *ap, int action, int next_chan)
{
    ap->flags &= ~(0x4 | 0x8 | 0x10 | 0x4000);
    ap->flags |= 0x1;

    ap->action = action;
    if (ap->curChan != next_chan) {
        FIG_set_anim(obj, next_chan);
    }
    ap->nextChan = -1;
}

/*
================
restore_player_action

Resumes the saved action without changing the animation
================
*/
void restore_player_action(Object *obj)
{
    Actor *ap = obj->pUser;

    ap->action = ap->action_backup;
}

/*
================
update_player_direction

Turns the player in the direction of the left stick as seen by the camera. A light push turns the player part way.
Returns the strength of the stick input outside the dead zone.
================
*/
float update_player_direction(WORLD *wp, Object *obj)
{
    int c;
    int d;
    vec4d pv;
    matrix m;
    float mag;

    c = abs(Pad0->l3h) - 32;
    d = abs(Pad0->l3v) - 32;
    c = MAX(c, 0);
    d = MAX(d, 0);
    c = Pad0->l3h < 0 ? -c : c;
    d = Pad0->l3v < 0 ? -d : d;

    V3D_SET(&pv, c / 96.0f, 0.0f, -d / 96.0f);
    mag = v3d_mag(&pv);

    if (mag > 0.0f) {
        vec4d *p = wp->active_camera->axis;
        float theta;
        float delta;

        m.m00 = p[0].x;
        m.m01 = p[0].y;
        m.m02 = p[0].z;
        m.m03 = 0.0f;
        m.m10 = p[1].x;
        m.m11 = p[1].y;
        m.m12 = p[1].z;
        m.m13 = 0.0f;
        m.m20 = p[2].x;
        m.m21 = p[2].y;
        m.m22 = p[2].z;
        m.m23 = 0.0f;
        m.m30 = 0.0f;
        m.m31 = 0.0f;
        m.m32 = 0.0f;
        m.m33 = 1.0f;
        v3d_rotate(&pv, &pv, &m);
        pv.y = 0.0f;

        if (pv.x == 0.0f) {
            if (pv.z > 0.0f) {
                theta = 0.0f;
            } else if (pv.z < 0.0f) {
                theta = 3.1415927f;
            }
        } else if (pv.z == 0.0f) {
            if (pv.x > 0.0f) {
                theta = 1.5707964f;
            } else if (pv.x < 0.0f) {
                theta = -1.5707964f;
            }
        } else {
            theta = f_atan2(pv.x, pv.z);
        }
        delta = f_atan2(obj->axis[2].x, obj->axis[2].z);

        // Take the shorter turn and ignore changes of less than one degree.
        delta = theta - delta;
        if (delta > 3.1415927f) {
            delta -= 6.2831855f;
        } else if (delta < -3.1415927f) {
            delta += 6.2831855f;
        }

        if (FABS(delta) >= 0.017453292f) {
            if (mag >= 0.5f) {
                m4_rotation_matrix_Y(&m, delta);
            } else {
                m4_rotation_matrix_Y(&m, delta * mag);
            }
            m4_rotate_vector_normalize(&m, obj->axis, obj->axis, 3);
            obj->h.flags |= 0x1000000;
        }
    }
    return mag;
}

/*
================
get_player_movement_in_air

Gives the horizontal movement to add to a jump or fall, relative to the camera.
Returns the strength of the stick input before scaling, or zero in the dead zone.
================
*/
float get_player_movement_in_air(WORLD *wp, vec4d *speed, float scale)
{
    int c;
    int d;
    vec4d pv;
    float mag;

    c = abs(Pad0->l3h) - 32;
    d = abs(Pad0->l3v) - 32;
    c = MAX(c, 0);
    d = MAX(d, 0);
    c = Pad0->l3h < 0 ? -c : c;
    d = Pad0->l3v < 0 ? -d : d;

    V3D_SET(&pv, c / 96.0f, 0.0f, -d / 96.0f);
    mag = v3d_mag(&pv);

    if (mag > 0.0f) {
        vec4d *p = wp->active_camera->axis;
        matrix m;

        m.m00 = p[0].x;
        m.m01 = p[0].y;
        m.m02 = p[0].z;
        m.m03 = 0.0f;
        m.m10 = p[1].x;
        m.m11 = p[1].y;
        m.m12 = p[1].z;
        m.m13 = 0.0f;
        m.m20 = p[2].x;
        m.m21 = p[2].y;
        m.m22 = p[2].z;
        m.m23 = 0.0f;
        m.m30 = 0.0f;
        m.m31 = 0.0f;
        m.m32 = 0.0f;
        m.m33 = 1.0f;
        v3d_rotate(speed, &pv, &m);
        V3D_SCALE2(speed, scale);
        speed->y = 0.0f;
    } else {
        V3D_SET(speed, 0.0f, 0.0f, 0.0f);
    }
    return mag;
}

/*
================
update_player_anim

Chooses when to stand, walk or run from the strength of the stick input.
The player stops or breaks into a run on the foot that is forward. Running is disabled underwater.
================
*/
void update_player_anim(Object *obj, Actor *ap, float mag)
{
    switch (ap->curChan) {
    case 0:
        ap->ratio = 1.0f;
        if (mag >= 0.25f) {
            FIG_set_anim(obj, 2);
            ap->nextChan = 3;
        }
        break;

    case 2:
        if (mag < 0.25f) {
            FIG_set_anim(obj, 0);
            ap->nextChan = -1;
        }
        break;

    case 3:
        if (mag < 0.25f) {
            if (ap->curTime > ap->limitTime / 2) {
                FIG_set_anim(obj, 4);
            } else {
                FIG_set_anim(obj, 5);
            }
            ap->nextChan = -1;
            break;
        }
        if (ap->action != 15 && mag > 0.9f) {
            if (ap->curTime > ap->limitTime / 2) {
                FIG_set_anim(obj, 6);
            } else {
                FIG_set_anim(obj, 7);
            }
            ap->nextChan = -1;
        }
        break;

    case 6:
    case 7:
        if (mag < 0.9f) {
            ap->nextChan = 3;
        } else {
            ap->nextChan = ap->curChan + 2;
        }
        break;

    case 8:
    case 9:
        if (mag < 0.9f) {
            ap->nextChan = 3;
        }
        break;

    case 54:
    default:
        ap->nextChan = 0;
        break;
    }
}

/*
================
update_player_carry_anim

Chooses the walking animation while the player carries an object. The player stops walking before putting it down.
================
*/
void update_player_carry_anim(Object *obj, Actor *ap, float mag)
{
    switch (ap->curChan) {
    case 68:
        ap->ratio = 1.0f;
        if (ap->flags & 0x10) {
            FIG_set_anim(obj, 87);
            ap->nextChan = 0;
        } else if (mag >= 0.25f) {
            FIG_set_anim(obj, 69);
            ap->nextChan = 70;
        }
        break;

    case 69:
        if (mag < 0.25f) {
            FIG_set_anim(obj, 68);
            ap->nextChan = -1;
        }
        break;

    case 70:
        if ((ap->flags & 0x10) || mag < 0.25f) {
            if (ap->curTime > ap->limitTime / 2) {
                FIG_set_anim(obj, 71);
            } else {
                FIG_set_anim(obj, 72);
            }
            ap->nextChan = -1;
        }
        break;

    case 71:
    case 72:
    case 86:
    case 87:
    default:
        if ((ap->flags & 0x10) && ap->nextChan == 0) {
            break;
        }
        ap->nextChan = 68;
        break;
    case 0:
        break;
    }
}

/*
================
adjust_player_foot

Raises or lowers the player's pose to bring the lower foot to ground level
================
*/
void adjust_player_foot(Object *obj, Actor *ap)
{
    vec4d v[2];
    float d;

    if (ap->flags & 0x8) {
        if (FIG_get_refpoints(obj, 2, RefVFootBwd, v)) {
            d = MIN(v[0].y, v[1].y);
            ap->offset_z -= d - obj->location.y;
        }
    }
}

/*
================
player_normal

Handles walking, running and the start of a jump. Circle tries to interact with an object before looking for a ledge to climb.
================
*/
void player_normal(WORLD *wp, Object *obj, Actor *ap)
{
    float mag;

    if (!in_first_person) {
        if (Pad0->trigger & SCE_PADRright) {
            if ((ap->curChan == 0 || ap->curChan == 4 || ap->curChan == 5 || ap->curChan == 3 || ap->curChan == 2)
                    && !(ap->flags & (0x100000 | 0x800000))) {
                if (interrogate_object(wp, obj)) {
                    ap->flags |= 0x4;
                    Pad0->trigger &= ~(SCE_PADRup | SCE_PADRright | SCE_PADRdown | SCE_PADRleft);
                } else {
                    vec4d loc;
                    Object *target;

                    if (find_forward_climbable_object(wp, obj, &loc, &target, FALSE)) {
                        if (target->h.type != OBJT_THING || !((Thing *) target->pUser)->above) {
                            ap->u.c.climb_top = loc;
                            ap->u.c.start_pos = obj->location;
                            ap->inter_t = -1.0f;
                            ap->offset_z = 0.777f;

                            FIG_set_anim(obj, 56);
                            ap->action = 2;
                            ap->ratio = 1.0f;
                            return;
                        }
                    }
                }
            }
        } else if (current_map >= 32 && (Pad0->trigger & SCE_PADRleft)) {
            int nextChan = -1;
            float init_speed = 0.0f;
            DWORD initTime = 0;

            switch (ap->curChan) {
            case 6:
            case 8:
                init_speed = 8.5f;
                nextChan = 33;
                initTime = 183;
                break;
            case 7:
            case 9:
                init_speed = 8.5f;
                nextChan = 34;
                initTime = 183;
                break;

            case 3:
                init_speed = 7.0f;
                if (ap->curTime > ap->limitTime / 2) {
                    nextChan = 31;
                } else {
                    nextChan = 32;
                }
                break;
            case 2:
                init_speed = 7.0f;
                nextChan = 31;
                break;
            case 0:
                init_speed = 6.8f;
                nextChan = 1;
                break;
            }

            if (nextChan != -1) {
                ap->action = 7;
                ap->offset_z = 0.777f;

                ap->flags = (ap->flags & ~0x400000) | 0x100000;
                ap->u.p.limit.y = obj->location.y;

                V3D_SET(&ap->u.p.speed, ap->speed.x, init_speed, ap->speed.z);
                V3D_SET(&ap->u.p.accel, 0.0f, -19.6f, 0.0f);

                FIG_set_anim(obj, nextChan);
                ap->curTime = initTime;
                Pad0->trigger &= ~(SCE_PADRup | SCE_PADRright | SCE_PADRdown | SCE_PADRleft);
            }
        }

        if (!(ap->flags & (0x4 | 0x40 | 0x400 | 0x100000 | 0x800000)) && ap->curChan != 86 && ap->curChan != 54) {
            mag = update_player_direction(wp, obj);
        } else {
            if (ap->curChan == 0) {
                ap->flags &= ~(0x4 | 0x40 | 0x400 | 0x100000 | 0x800000);
            }
            mag = 0.0f;
        }
    } else {
        mag = 0.0f;
    }
    update_player_anim(obj, ap, mag);

    FIG_update(wp, obj, wp->fTime);
    if (FABS(ap->offset_anim.y) > 0.0000001f || (ap->flags & 0x200)) {
        vec4d v;

        V3D_SCALE_ADD(&v, &obj->location, &obj->axis[2], -ap->offset_anim.y);
        if (ap->flags & 0x200) {
            V3D_ADD2(&v, &ap->force);
        }

        FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
        FIG_test_collision(wp, obj, &v, ap->radius, ap->height, TRUE);

        // A jump carries over the speed left by the collision checks.
        if (ap->action == 0) {
            V3D_SUB(&ap->speed, &v, &obj->location);
            V3D_SCALE2(&ap->speed, 1.0f / wp->fTime);
            if (V3D_MAG_SQUARED(&ap->speed) > 33.8769f) {
                V3D_SET(&ap->speed, 0.0f, 0.0f, 0.0f);
            }
        }
        obj->location = v;
    } else {
        ap->speed.x = 0.0f;
        ap->speed.y = 0.0f;
        ap->speed.z = 0.0f;
        ap->speed.w = 0.0f;
    }

    fit_to_floor(wp, obj, NULL);
    if (ap->flags & 0x40) {
        ap->action = 14;
    }
}

/*
================
player_adjust_climb_up

Turns the player toward the ladder and lines up the first step from below without changing the player's height
================
*/
void player_adjust_climb_up(Object *obj, Actor *ap)
{
    matrix m;
    vec4d v;
    Object *target = ap->target;
    float d;
    float t;

    OBJ_local2world_matrix(&m, target);
    V3D_SET(&v, (target->max.x + target->min.x) * 0.5f, 0.0f, target->max.z + 0.46f);
    v3d_transform(&v, &v, &m);

    if (ap->curTime == 0) {
        ap->u.c.start_pos = obj->location;
        ap->destination = obj->axis[2];
    } else if (ap->curTime <= 233) {
        t = ap->curTime / 233.0f;
        d = obj->location.y;
        v3d_lerp(&obj->location, &ap->u.c.start_pos, &v, t);
        obj->location.y = d;

        V3D_SET(&v, -target->axis[2].x, -target->axis[2].y, -target->axis[2].z);
        v3d_lerp(&obj->axis[2], &ap->destination, &v, t);
        V3D_CROSS(&obj->axis[0], &obj->axis[1], &obj->axis[2]);
    }
}

/*
================
player_adjust_climb_down

Lines the player up to climb down from the top of the ladder without changing the player's height
================
*/
void player_adjust_climb_down(Object *obj, Actor *ap)
{
    matrix m;
    vec4d v;
    Object *target = ap->target;
    float d;
    float t;

    OBJ_local2world_matrix(&m, target);
    V3D_SET(&v, (target->max.x + target->min.x) * 0.5f, 0.0f, target->max.z + 0.2f);
    v3d_transform(&v, &v, &m);

    if (ap->curTime == 0) {
        ap->u.c.start_pos = obj->location;
        ap->destination = obj->axis[2];
    } else if (ap->curTime <= 1166) {
        t = ap->curTime / 1166.0f;
        d = obj->location.y;
        v3d_lerp(&obj->location, &ap->u.c.start_pos, &v, t);
        obj->location.y = d;

        V3D_SET(&v, -target->axis[2].x, -target->axis[2].y, -target->axis[2].z);
        v3d_lerp(&obj->axis[2], &ap->destination, &v, t);
        V3D_CROSS(&obj->axis[0], &obj->axis[1], &obj->axis[2]);
    }
}

/*
================
player_climb_ladder

Moves the player up or down the ladder with the left stick. At either end the player steps off and returns to normal movement.
================
*/
void player_climb_ladder(WORLD *wp, Object *obj, Actor *ap)
{
    int d;
    int next_anim;

    d = abs(Pad0->l3v) - 32;
    d = MAX(d, 0);
    d = Pad0->l3v < 0 ? -d : d;

    next_anim = -1;
    switch (ap->curChan) {
    case 57:
        player_adjust_climb_up(obj, ap);

        ap->flags |= 0x8;
        if (d < -48) {
            next_anim = 59;
        } else {
            next_anim = 58;
        }
        break;
    case 60:
        player_adjust_climb_down(obj, ap);

        ap->flags |= 0x8;
        if (d > 48) {
            next_anim = 61;
        } else {
            next_anim = 58;
        }
        break;

    case 58:
        if (d < -48) {
            if (obj->location.y + 0.777f + 0.548f >= ap->u.c.climb_top.y) {
                next_anim = 62;
            } else {
                next_anim = 59;
            }
        } else if (d > 48) {
            if (obj->location.y + obj->min.y <= ap->u.c.climb_bottom.y + 0.672f) {
                next_anim = 63;
            } else {
                next_anim = 61;
            }
        }
        break;

    case 59:
        if (ap->nextChan != 62) {
            if (obj->location.y + 0.777f + 0.548f >= ap->u.c.climb_top.y) {
                if (ap->curTime <= 300) {
                    FIG_set_anim_from(obj, 62, ap->curTime);
                } else {
                    next_anim = 62;
                }
            } else {
                if (d < -48) {
                    next_anim = 59;
                } else if (d > 48) {
                    next_anim = 61;
                } else {
                    next_anim = 58;
                }
            }
        }
        break;

    case 62:
        if (ap->flags & 0x8000) {
            obj->location = ap->u.c.climb_top;
            reset_player_action(obj, ap, 0, 0);
            ap->flags &= ~(0x40 | 0x400 | 0x100000 | 0x800000);
            ap->action_backup = 0;
            ap->speed.x = 0.0f;
            ap->speed.y = 0.0f;
            ap->speed.z = 0.0f;
            ap->speed.w = 0.0f;
            ap->cell = 0;
            fit_to_floor(wp, obj, NULL);
        } else {
            ap->flags |= 0x4000;
        }
        break;

    case 61:
        if (obj->location.y + obj->min.y <= ap->u.c.climb_bottom.y + 0.672f) {
            ap->nextChan = 63;
        } else if (ap->nextChan != 63) {
            if (d < -48) {
                next_anim = 59;
            } else if (d > 48) {
                next_anim = 61;
            } else {
                next_anim = 58;
            }
        }
        break;

    case 63:
        if (obj->location.y < ap->u.c.climb_bottom.y) {
            obj->location.y = ap->u.c.climb_bottom.y;
            adjust_player_foot(obj, ap);
        }

        if (ap->flags & 0x8000) {
            reset_player_action(obj, ap, 0, 0);
            ap->flags &= ~(0x40 | 0x400 | 0x100000 | 0x800000);
            ap->action_backup = 0;
            V3D_SET(&ap->speed, 0.0f, 0.0f, 0.0f);
            ap->cell = 0;
            fit_to_floor(wp, obj, NULL);
        } else {
            ap->flags |= 0x4000;
        }
        break;
    }

    // Wait for the end of the current step before changing direction.
    if (next_anim >= 0 && ap->nextChan != next_anim) {
        if (ap->curTime + (DWORD) (wp->fTime * 1000.0f) > ap->limitTime) {
            ap->nextChan = next_anim;
        }
    }
    FIG_update(wp, obj, wp->fTime);

    if (ap->curChan == 63 && obj->location.y < ap->u.c.climb_bottom.y) {
        obj->location.y = ap->u.c.climb_bottom.y;
        adjust_player_foot(obj, ap);
    } else if (ap->curChan == 59 && obj->location.y > ap->u.c.climb_top.y) {
        obj->location.y = ap->u.c.climb_top.y;
        adjust_player_foot(obj, ap);
    } else if (FABS(ap->offset_anim.z) > 0.0000001f) {
        V3D_SCALE_ADD2(&obj->location, &obj->axis[1], ap->offset_anim.z);
    }
    if (FABS(ap->offset_anim.y) > 0.0000001f) {
        V3D_SCALE_ADD(&obj->location, &obj->location, &obj->axis[2], -ap->offset_anim.y);
    }
}

/*
================
player_climbon

Pulls the player onto a ledge. The last part of the climb takes the player to the point saved at the start.
================
*/
void player_climbon(WORLD *wp, Object *obj, Actor *ap)
{
    float d;

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x8 | 0x4000;
    } else {
        reset_player_action(obj, ap, 0, 0);
    }
    FIG_update(wp, obj, wp->fTime);

    if (ap->curTime <= 650) {
        if (ap->curTime > 200) {
            obj->location.y = (ap->u.c.climb_top.y - 0.35f - ap->u.c.start_pos.y) * (ap->curTime - 200.0f) / 450.0f
                    + ap->u.c.start_pos.y;
        }
    } else if (ap->curTime <= 1166) {
        if (ap->curTime >= 816) {
            d = Ease((ap->curTime - 816) / 350.0f);
            obj->location.y = ap->u.c.climb_top.y - (1.0f - d) * 0.35f;
        }
    }

    if (ap->curTime >= 932) {
        vec4d u;

        if (ap->inter_t < 0.0f) {
            u.x = obj->location.x - ap->u.c.start_pos.x;
            u.z = obj->location.z - ap->u.c.start_pos.z;
            u.y = 0.0f;

            d = v3d_mag(&u);
            if (d < 0.5f) {
                ap->inter_t = 0.5f - d;
            }
        }
        d = 1.0f - (ap->curTime - 932) / 534.0f;
        V3D_SCALE_ADD(&u, &ap->u.c.climb_top, &obj->axis[2], -ap->inter_t * d);
        obj->location.x = u.x;
        obj->location.z = u.z;
    } else {
        // BUG: the bits of the number, not the number, so everything but 0 is above the limit
        if ((*(DWORD *) &ap->offset_anim.y & 0x7FFFFFFF) > 0.0000001f) {
            V3D_SCALE_ADD(&obj->location, &obj->location, &obj->axis[2], -ap->offset_anim.y);
        }
    }
    adjust_player_foot(obj, ap);
}

/*
================
player_lift

Moves the object to the player's hands and turns it to face the same way as the player.
The player starts carrying the object when the lift ends.
================
*/
void player_lift(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d v[2];

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x8 | 0x4000;
    } else {
        reset_player_action(obj, ap, 4, 68);
    }
    FIG_update(wp, obj, wp->fTime);

    if (FABS(ap->offset_anim.y) > 0.0000001f) {
        V3D_SCALE_ADD(&obj->location, &obj->location, &obj->axis[2], -ap->offset_anim.y);
    }
    adjust_player_foot(obj, ap);

    if (ap->curTime >= 316) {
        Object *target = ap->target;
        float obj_half_height = target->max.y * 0.5f;

        FIG_get_refpoints(obj, 2, RefVLift, v);

        if (!(ap->flags & 0x20)) {
            ap->u.c.start_pos = target->location;
            V3D_MIDPOINT(&ap->u.c.climb_top, &v[0], &v[1]);
            ap->u.c.climb_top.y -= obj_half_height;
            ap->flags |= 0x20;
        }
        if (ap->curTime < 516) {
            v3d_lerp(&target->location, &ap->u.c.start_pos, &ap->u.c.climb_top, (ap->curTime - 316) / 200.0f);
        } else {
            V3D_MIDPOINT(&target->location, &v[0], &v[1]);
            target->location.y -= obj_half_height;

            if (ap->curTime >= 916) {
                float d = obj_half_height * (ap->curTime - 916) / 966.0f - 916.0f;

                target->location.y += d;
            }
        }

        target->axis[0] = obj->axis[0];
        target->axis[1] = obj->axis[1];
        target->axis[2] = obj->axis[2];
        target->h.flags |= 0x1000000;
    }
}

/*
================
player_carry

Keeps the object in the player's hands while walking or falling.
Pressing Circle starts the sequence that puts it down.
================
*/
void player_carry(WORLD *wp, Object *obj, Actor *ap)
{
    float mag;
    vec4d v[2];

    if (Pad0->trigger & SCE_PADRright) {
        ap->flags |= 0x10;
    }
    if (!(ap->flags & (0x4 | 0x800000))) {
        mag = update_player_direction(wp, obj);
    } else {
        if (ap->curChan == 68) {
            ap->flags &= ~0x4;
        }
        mag = 0.0f;
    }
    update_player_carry_anim(obj, ap, mag);
    FIG_update(wp, obj, wp->fTime);

    V3D_SET(&ap->speed, 0.0f, 0.0f, 0.0f);

    if (ap->curChan < 87 || ap->curChan > 89) {
        if (FABS(ap->offset_anim.y) > 0.0000001f || (ap->flags & 0x200)) {
            vec4d v;

            V3D_SCALE_ADD(&v, &obj->location, &obj->axis[2], -ap->offset_anim.y);
            if (ap->flags & 0x200) {
                V3D_ADD2(&v, &ap->force);
            }

            FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
            FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);

            V3D_SUB(&ap->speed, &v, &obj->location);
            V3D_SCALE2(&ap->speed, 1.0f / wp->fTime);
            obj->location = v;
            fit_to_floor(wp, obj, NULL);
        }
    }
    if (ap->flags & 0x800000) {
        if (ap->curChan != 84) {
            FIG_set_anim(obj, 84);
        }
        if (fall_down(wp, obj, (Thing *) ap, NULL)) {
            FIG_set_anim(obj, ap->u.p.speed.y >= 2.0f ? 86 : 85);
            ap->flags &= ~0x400000;
        }
    }

    {
        Object *target = ap->target;

        if (ap->curChan != 0) {
            DWORD max = 0;

            // Each put-down animation lets go at a different time.
            switch (ap->curChan) {
            case 87:
                max = 616;
                break;
            case 88:
                max = 489;
                break;
            case 89:
                max = 366;
                break;
            }

            FIG_get_refpoints(obj, 2, RefVLift, v);
            if (max) {
                if (ap->curTime < max) {
                    float d;
                    float obj_half_height = target->max.y * 0.5f;

                    if (ap->curTime <= 116) {
                        d = obj_half_height * Ease(ap->curTime / 116.0f);
                    } else {
                        d = obj_half_height;
                    }

                    V3D_MIDPOINT(&target->location, &v[0], &v[1]);
                    target->location.y -= d;
                } else {
                    target->h.flags &= ~0x4000000;
                    return;
                }
            } else {
                V3D_MIDPOINT(&target->location, &v[0], &v[1]);
            }
            target->axis[0] = obj->axis[0];
            target->axis[1] = obj->axis[1];
            target->axis[2] = obj->axis[2];
            target->h.flags |= 0x1000000;
        } else {
            Thing *tp;

            reset_player_action(obj, ap, 0, 0);
            tp = target->pUser;
            if (tp && (tp->flags & 0x200000)) {
                target->h.flags |= 0x4;
                tp->flags &= ~0x200000;
            }
        }
    }
}

/*
================
player_jumpon

Leaves the player unchanged for action 5
================
*/
void player_jumpon(WORLD *wp, Object *obj, Actor *ap)
{
}

/*
================
player_push

Keeps the player against the near side of the object and moves it one step if the way is clear.
The object's script can run at the end of the push even when the object stays put.
================
*/
void player_push(WORLD *wp, Object *obj, Actor *ap)
{
    float d;
    Object *target = ap->target;
    BOOL fit = FALSE;

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x4000;
    } else {
        reset_player_action(obj, ap, 0, 0);
        if (target->h.flags & 0x20000000) {
            SCR_init_script(wp->script, target->h.script, (int) target, 1);
        }
    }
    FIG_update(wp, obj, wp->fTime);

    if (ap->curTime > 666) {
        if (ap->curTime <= 1333) {
            if (!(ap->flags & 0x20)) {
                v3d_lerp(&target->location, &ap->u.c.start_pos, &ap->u.c.climb_top, Ease((ap->curTime - 666) / 667.0f));
                fit = TRUE;
            }
        } else if (!(ap->flags & 0x20)) {
            target->location = ap->u.c.climb_top;
        }
    }

    // BUG: the bits of the number, not the number, so everything but 0 is above the limit
    if ((*(DWORD *) &ap->offset_anim.y & 0x7FFFFFFF) > 0.0000001f) {
        V3D_SCALE_ADD(&obj->location, &obj->location, &obj->axis[2], -ap->offset_anim.y);
    }

    // Follow the moving face. Otherwise only correct an overlap.
    d = 0.0f;
    if ((*(DWORD *) &obj->axis[2].x & 0x7FFFFFFF) > (*(DWORD *) &obj->axis[2].z & 0x7FFFFFFF)) {
        float t;

        if (obj->axis[2].x > 0.0f) {
            t = target->location.x + target->min.x - (obj->location.x - obj->min.z);
            if (fit || t < 0.0f) {
                d = t;
            }
        } else {
            t = target->location.x + target->max.x - (obj->location.x + obj->min.z);
            if (fit || t > 0.0f) {
                d = -t;
            }
        }
    } else {
        float t;

        if (obj->axis[2].z > 0.0f) {
            t = target->location.z + target->min.z - (obj->location.z - obj->min.z);
            if (fit || t < 0.0f) {
                d = t;
            }
        } else {
            t = target->location.z + target->max.z - (obj->location.z + obj->min.z);
            if (fit || t > 0.0f) {
                d = -t;
            }
        }
    }
    if (d != 0.0f) {
        V3D_SCALE_ADD2(&obj->location, &obj->axis[2], d);
    }
}

/*
================
player_test_if_glide

If gliding is enabled, the player can glide after falling more than two units with more than five still to fall.
Starting the glide cancels the speed built up during the fall.
================
*/
static void player_test_if_glide(WORLD *wp, Object *obj, Actor *ap)
{
    if ((ap->flags & 0x800000) && (wp->cnf->f[26] & 0x40000000)) {
        if (ap->fall_distance > 2.0f && obj->location.y - ap->u.p.limit.y > 5.0f) {
            ap->action = 12;
            V3D_SET(&ap->u.p.speed, 0.0f, 0.0f, 0.0f);
        }
    }
}

/*
================
player_jump

Times takeoff and landing for a jump from a standstill, a walk or a run.
The player can steer after takeoff and takes damage on landing after a long fall.
================
*/
void player_jump(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d u;
    vec4d v;
    float t;
    DWORD start_jump;
    float water_level;    // nothing reads it

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x8 | 0x4000;
    } else if (ap->curChan == 1 || ap->curChan == 38 || ap->curChan == 37) {
        if (ap->fall_distance >= 5.0f) {
            int damage = (int) ap->fall_distance;

            player_add_damage(wp, MIN(damage, 30));
            reset_player_action(obj, ap, 0, 54);
        } else {
            reset_player_action(obj, ap, 0, 0);
        }
        ap->flags &= ~0x400000;
        FIG_update(wp, obj, wp->fTime);
        fit_to_floor(wp, obj, &water_level);
        return;
    }

    // Hold the landing pose until the player reaches the ground.
    t = 0.0f;
    start_jump = 0;
    switch (ap->curChan) {
    case 1:
        start_jump = 216;
        if (ap->curTime <= 500) {
            t = wp->fTime;
        } else if (!(ap->flags & (0x100000 | 0x800000)) || ap->curTime < 784) {
            t = wp->fTime;
        }
        break;

    case 33:
    case 34:
        start_jump = 266;
        if (!(ap->flags & 0x100000)) {
            ap->flags &= ~0x4000;
            ap->nextChan = 38;
        }
        t = wp->fTime;
        break;

    case 31:
    case 32:
        start_jump = 150;
        if (!(ap->flags & 0x100000)) {
            ap->flags &= ~0x4000;
            ap->nextChan = 37;
        }
        t = wp->fTime;
        break;

    case 38:
        if (!(ap->flags & 0x800000) || ap->curTime < 400) {
            t = wp->fTime;
        }
        break;
    case 37:
        if (!(ap->flags & 0x800000) || ap->curTime < 299) {
            t = wp->fTime;
        }
        break;

    default:
        t = wp->fTime;
        break;
    }

    if (t > 0.0f) {
        FIG_update(wp, obj, t);
        adjust_player_foot(obj, ap);
    }
    u = obj->location;
    fit_to_floor(wp, obj, &water_level);

    if (ap->flags & (0x100000 | 0x800000)) {
        if (ap->curTime >= start_jump) {
            get_player_movement_in_air(wp, &v, 1.0f);
            fall_down(wp, obj, (Thing *) ap, &v);
            player_test_if_glide(wp, obj, ap);
        } else {
            // Keep the horizontal speed from the approach until takeoff.
            v = ap->u.p.speed;
            v.y = 0.0f;
            V3D_SCALE_ADD2(&obj->location, &v, wp->fTime);
        }

        // Check the whole move from the position at the start of the frame.
        v = obj->location;
        obj->location = u;
        FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
        FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);
        obj->location = v;
    }
}

/*
================
player_fall

Lets the player steer during a fall and checks whether a glide can start.
A fall of five units or more costs up to 30 points of health on landing.
================
*/
void player_fall(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d u;
    vec4d v;
    float water_level;    // nothing reads it

    if (ap->curChan != 52) {
        FIG_set_anim(obj, 52);
    }
    FIG_update(wp, obj, wp->fTime);

    u = obj->location;
    fit_to_floor(wp, obj, &water_level);

    if (!(ap->flags & 0x800000)) {
        goto land;
    }

    v = obj->location;
    obj->location = u;
    FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
    FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);
    obj->location = v;

    if (ap->mass < 1.0f) {
        get_player_movement_in_air(wp, &v, 0.2f / ap->mass + 0.5f);
    } else {
        get_player_movement_in_air(wp, &v, 0.5f);
    }
    if (fall_down(wp, obj, (Thing *) ap, &v)) {
    land:    // our name
        if (ap->fall_distance >= 5.0f) {
            int damage = (int) ap->fall_distance;

            player_add_damage(wp, MIN(damage, 30));
            reset_player_action(obj, ap, 0, 54);
        } else {
            reset_player_action(obj, ap, 0, 53);
        }
        ap->flags &= ~0x400000;
    }
    player_test_if_glide(wp, obj, ap);
}

/*
================
player_glide

Slows the player's descent and gives the stick more control over the glide.
The player lands without fall damage or resumes falling if gliding is disabled.
================
*/
void player_glide(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d u;
    vec4d v;
    float player_mass_backup;
    BOOL landed;    // our name

    if (ap->curChan != 52) {
        FIG_set_anim(obj, 52);
    }
    FIG_update(wp, obj, wp->fTime);

    u = obj->location;
    fit_to_floor(wp, obj, NULL);

    if (!(ap->flags & 0x800000)) {
        goto land;
    }

    v = obj->location;
    obj->location = u;
    FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
    FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);
    obj->location = v;

    get_player_movement_in_air(wp, &v, 2.0f);

    player_mass_backup = ap->mass;
    ap->mass = 0.05f;
    landed = fall_down(wp, obj, (Thing *) ap, &v);
    ap->mass = player_mass_backup;

    if (landed) {
    land:    // our name
        reset_player_action(obj, ap, 0, 53);
        ap->flags &= ~0x400000;
    } else if (!(wp->cnf->f[26] & 0x40000000)) {
        ap->action = 11;
    }
}

/*
================
player_jumpup

Handles the upward jump started by a script. The player can steer after takeoff and glide on the way down.
================
*/
void player_jumpup(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d u;
    vec4d v;
    float t;

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x8 | 0x4000;
    } else {
        reset_player_action(obj, ap, 0, 0);
    }

    t = 0.0f;
    if (ap->curTime <= 500) {
        t = wp->fTime;
    } else if (!(ap->flags & (0x100000 | 0x800000)) || ap->curTime < 784) {
        t = wp->fTime;
    }
    if (t > 0.0f) {
        FIG_update(wp, obj, t);
        adjust_player_foot(obj, ap);
    }
    u = obj->location;
    fit_to_floor(wp, obj, NULL);

    if (ap->flags & (0x100000 | 0x800000)) {
        if (ap->curTime >= 216) {
            get_player_movement_in_air(wp, &v, 2.0f);
            fall_down(wp, obj, (Thing *) ap, &v);
            player_test_if_glide(wp, obj, ap);
        } else {
            v = ap->u.p.speed;
            v.y = 0.0f;
            V3D_SCALE_ADD2(&obj->location, &v, wp->fTime);
        }

        v = obj->location;
        obj->location = u;
        FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
        FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);
        obj->location = v;
    }
}

/*
================
player_float

Moves the player along the surface of the water. Circle lets the player climb out onto a clear ledge ahead.
================
*/
void player_float(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d v;
    float mag;
    float water_level;

    if (ap->curChan != 103) {
        ap->flags &= ~(0x4 | 0x8 | 0x4000);
        FIG_set_anim(obj, 103);
        ap->ratio = 2.0f;
    }

    if (Pad0->trigger & SCE_PADRright) {
        vec4d loc;
        Object *target;

        if (find_forward_climbable_object(wp, obj, &loc, &target, TRUE)) {
            if (target->h.type != OBJT_THING || !((Thing *) target->pUser)->above) {
                ap->u.c.climb_top = loc;
                ap->u.c.start_pos = obj->location;
                ap->inter_t = -1.0f;
                ap->offset_z = 0.777f;

                FIG_set_anim(obj, 56);
                ap->action = 2;
                ap->flags &= ~0x40;
                ap->mass = 1.0f;
                ap->ratio = 1.0f;
                return;
            }
        }
    }

    mag = update_player_direction(wp, obj);
    FIG_update(wp, obj, wp->fTime);

    V3D_SCALE_ADD(&v, &obj->location, &obj->axis[2], mag * wp->fTime);
    if (ap->flags & 0x200) {
        V3D_ADD2(&v, &ap->force);
    }
    FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
    FIG_test_collision(wp, obj, &v, ap->radius, ap->height, TRUE);

    obj->location = v;
    fit_to_floor(wp, obj, &water_level);

    // Keep a quarter of the player's height above water when there is a surface here.
    if (water_level > -3.4028235e+38f) {
        float y = water_level - (obj->max.y - obj->min.y) * 3.0f * 0.25f;

        if (obj->location.y > y) {
            obj->location.y -= (obj->location.y - y) * (1.0f / 64.0f);
        } else if (obj->location.y < y) {
            obj->location.y += (y - obj->location.y) * (1.0f / 64.0f);
        }
    }
    if (wp->cnf->f[26] & 0x8000000) {
        ap->flags = (ap->flags & ~0x40) | 0x400;
        ap->action = 15;
    }
}

/*
================
player_dive

Handles movement and interaction underwater. Square gives the player a boost toward the surface.
================
*/
void player_dive(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d v;
    float mag;
    float water_level;
    float speed;
    int next_chan;

    ap->flags &= ~(0x4 | 0x8 | 0x4000);
    speed = 0.0f;
    next_chan = -1;
    if (!(ap->flags & (0x100000 | 0x800000))) {
        if (ap->curChan != 2) {
            next_chan = 0;
        }
    } else {
        next_chan = 103;
    }
    if (next_chan >= 0 && next_chan != ap->curChan) {
        FIG_set_anim(obj, next_chan);
    }
    ap->ratio = 1.0f;
    ap->mass = 0.1f;

    if (Pad0->trigger & SCE_PADRright) {
        if (interrogate_object(wp, obj)) {
            ap->flags |= 0x4;
            Pad0->trigger &= ~(SCE_PADRup | SCE_PADRright | SCE_PADRdown | SCE_PADRleft);
        }
    } else if (Pad0->trigger & SCE_PADRleft) {
        speed = 2.0f;
    }
    mag = update_player_direction(wp, obj);
    update_player_anim(obj, ap, mag);
    FIG_update(wp, obj, wp->fTime);

    if (speed == 0.0f && ap->curChan == 3) {
        speed = 1.5f;
    }
    if (speed > 0.0f) {
        ap->flags = (ap->flags & ~0x800000) | 0x100000;
        ap->u.p.speed.x = ap->u.p.speed.z = 0.0f;
        ap->u.p.speed.y += speed;
        V3D_SET(&ap->u.p.accel, 0.0f, -19.6f, 0.0f);
    }

    V3D_SCALE_ADD(&v, &obj->location, &obj->axis[2], mag * wp->fTime);
    if (ap->flags & 0x200) {
        V3D_ADD2(&v, &ap->force);
    }
    FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
    FIG_test_collision(wp, obj, &v, ap->radius, ap->height, TRUE);

    V3D_SUB(&ap->speed, &v, &obj->location);
    V3D_SCALE2(&ap->speed, 1.0f / wp->fTime);
    obj->location = v;
    fit_to_floor(wp, obj, &water_level);

    if (ap->flags & (0x100000 | 0x800000)) {
        if (water_level > -3.4028235e+38f) {
            float y = water_level - (obj->max.y - obj->min.y) * 3.0f * 0.25f;

            if (obj->location.y >= y) {
                obj->location.y = y;
                ap->u.p.speed.y = 0.0f;
            }
        }

        // Push off the bottom again while the stick is held.
        if (fall_down(wp, obj, (Thing *) ap, NULL)) {
            if (mag > 0.0f) {
                ap->flags = (ap->flags & ~(0x400000 | 0x800000)) | 0x100000;
                ap->u.p.speed.x = ap->u.p.speed.z = 0.0f;
                ap->u.p.speed.y = 1.0f;
            }
        }
    }
    if (!(wp->cnf->f[26] & 0x8000000)) {
        ap->flags = (ap->flags & ~0x400) | 0x40;
        ap->action = 14;
        ap->mass = 1.0f;
    }
}

/*
================
player_damage

Moves the player after a hit without allowing steering. The caller handles any loss of HP separately.
================
*/
void player_damage(WORLD *wp, Object *obj, Actor *ap)
{
    vec4d u;
    vec4d v;
    float t;

    if (!(ap->flags & 0x8000)) {
        ap->flags |= 0x8 | 0x4000;
    } else {
        reset_player_action(obj, ap, 0, 0);
    }

    t = 0.0f;
    if (ap->curTime <= 200) {
        t = wp->fTime;
    } else if (!(ap->flags & (0x100000 | 0x800000)) || ap->curTime < 434) {
        t = wp->fTime;
    }
    if (t > 0.0f) {
        FIG_update(wp, obj, t);
        adjust_player_foot(obj, ap);
    }
    u = obj->location;
    fit_to_floor(wp, obj, NULL);

    if (ap->flags & (0x100000 | 0x800000)) {
        fall_down(wp, obj, (Thing *) ap, NULL);
        v = obj->location;
        obj->location = u;
        FIG_test_npc_bounds(wp, obj, &v, ap->radius, ap->height);
        FIG_test_collision(wp, obj, &v, ap->radius, ap->height, FALSE);
        obj->location = v;
    }
}

void (*player_action_func[])() = {
    player_normal, player_climb_ladder, player_climbon, player_lift, player_carry, player_jumpon, player_push,
    player_jump, player_normal, player_normal, player_normal, player_fall, player_glide, player_jumpup,
    player_float, player_dive, player_damage
};

/*
================
player_action

Updates the player's action and applies the effects of the floor and any conditions that drain HP or AP.
In first person only the normal movement routine runs.
================
*/
void player_action(WORLD *wp, Object *obj, Actor *ap)
{
    int k;
    int f = ap->flags;
    float fTime = wp->fTime;
    BOOL in_lava;

    if (in_first_person) {
        player_normal(wp, obj, ap);
        return;
    }

    if (dwTimeSlow) {
        wp->fTime *= 2.0f;
    }
    player_action_func[ap->action](wp, obj, ap);

    // A new fall takes precedence over floating unless the action handles the fall itself.
    k = (ap->flags ^ f) & ap->flags;
    if (ap->action != 7 && ap->action != 16 && ap->action != 4 && ap->action != 15 && (k & 0x800000)) {
        ap->action = 11;
    } else if (k & 0x40) {
        ap->action = 14;
    }

    // The first poison wears off after taking 20 HP.
    if (wp->cnf->f[27] & 0x4) {
        if (++poison_timer >= 180) {
            poison_timer = 0;
            if (wp->cnf->hp > 0) {
                SND_sfxplay2d_inst(258, 0, 80, 1000);
                if (--wp->cnf->hp == 0) {
                    if (player_dead_entry != -1) {
                        SCR_init_script_pc(wp->script, player_dead_entry, 0, 0);
                    }
                } else if (++poison_hp_count >= 20) {
                    wp->cnf->f[27] &= ~0x4;
                    poison_hp_count = 0;
                }
            }
        }
    } else {
        poison_timer = poison_hp_count = 0;
    }

    if (wp->cnf->f[27] & 0x8) {
        if (++poison_timer2 >= 180) {
            poison_timer2 = 0;
            if (wp->cnf->hp > 2) {
                SND_sfxplay2d_inst(258, 0, 80, 1000);
                wp->cnf->hp -= 2;
            } else if (wp->cnf->hp > 0) {
                wp->cnf->hp = 0;
                if (player_dead_entry != -1) {
                    SCR_init_script_pc(wp->script, player_dead_entry, 0, 0);
                }
            }
        }
    } else {
        poison_timer2 = 0;
    }

    if (wp->cnf->f[27] & 0x20) {
        if (++blue_timer >= 180) {
            blue_timer = 0;
            if (wp->cnf->ap > 0) {
                wp->cnf->ap--;
                if (++blue_ap_count >= 20) {
                    wp->cnf->f[27] &= ~0x20;
                    blue_ap_count = 0;
                }
            } else {
                wp->cnf->f[27] &= ~0x20;
            }
        }
    } else {
        blue_timer = blue_ap_count = 0;
    }

    in_lava = FALSE;
    if (ap->action == 0 || ap->action == 4) {
        ap->flags &= ~(0x200 | 0x800);
        if (!(ap->flags & (0x100000 | 0x800000))) {
            if (ap->floor) {
                if (!(wp->cnf->f[26] & 0x10000000)) {
                    if (ap->floor->h.flags & 0x4000) {
                        // On slippery ground each step replaces a sixteenth of the previous slide.
                        ap->flags |= 0x200 | 0x800;
                        V3D_SCALE2(&ap->force, 15.0f / 16.0f);
                        V3D_SCALE_ADD2(&ap->force, &ap->speed, wp->fTime * (1.0f / 16.0f));
                    }
                }
                if (!(wp->cnf->f[26] & 0x4000000)) {
                    if (ap->floor->h.flags & 0x2000) {
                        in_lava = TRUE;
                    }
                }
            }
        }
    }

    if (in_lava) {
        if (++lava_timer >= 5) {
            lava_timer = 0;
            if (wp->cnf->hp > 0) {
                SND_sfxplay2d_inst(258, 0, 80, 1000);
                if (--wp->cnf->hp == 0) {
                    if (player_dead_entry != -1) {
                        SCR_init_script_pc(wp->script, player_dead_entry, 0, 0);
                    }
                }
            }
        }
    } else {
        lava_timer = 0;
    }
    wp->fTime = fTime;
}

/*
================
player_add_damage

Requests a controller shake and returns the player's remaining HP after the hit.
Starts the death script, if set, when the hit takes the last HP.
================
*/
int player_add_damage(WORLD *wp, int damage)
{
    GAMECNF *cp = wp->cnf;

    vib_start((128 + damage * 128 / 30) << 16, (128 << 16) / 60, 60);

    if (damage < cp->hp) {
        cp->hp -= damage;
    } else if (cp->hp > 0) {
        cp->hp = 0;
        if (player_dead_entry != -1) {
            SCR_init_script_pc(wp->script, player_dead_entry, 0, 0);
        }
    }
    return cp->hp;
}

/*
================
player_menu_ready

Returns 0 while controls are locked, another menu is open, or the player is aiming or using a first-person view.
Otherwise returns 1 if the player is absent, moving normally or floating, and 0 for other actions.
================
*/
int player_menu_ready(void)
{
    Object *p;

    if (lock_player || in_menu || targeting || in_first_person || in_fairy_eye) {
        return 0;
    }

    if ((p = npc[0])) {
        switch (((Actor *) p->pUser)->action) {
        case 0:
        case 14:
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}
