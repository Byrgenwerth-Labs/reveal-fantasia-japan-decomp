// camobj.c -- camera movement and aiming

#include "common.h"

static void CMODE_none(WORLD *wp, Camera *cam);
static void CMODE_look_at(WORLD *wp, Camera *cam);
static void CMODE_follow_pc(WORLD *wp, Camera *cam);
static void CMODE_interpolate(WORLD *wp, Camera *cam);
static void CMODE_first_person(WORLD *wp, Camera *cam);
static void CMODE_goto_behind(WORLD *wp, Camera *cam);
static void CMODE_fix_lookat(WORLD *wp, Camera *cp);
static void CMODE_fix_lookat_to(WORLD *wp, Camera *cp);
static void CMODE_fly_through(WORLD *wp, Camera *cp);

/*
================
follow_camera

Follows the object on a spring and eases the aim towards its focus point.
The camera moves closer when an obstacle gets in the way and backs off again when the way is clear.
================
*/
void follow_camera(WORLD *wp, Camera *cp, Object *p)
{
    vec4d disp;
    vec4d target_pos;
    vec4d velocity;
    float forceMag;
    float l;

    V3D_ADD(&target_pos, &p->location, &cp->focus_offset);

    if (current_map >= 32 && (cp->h.flags & 0x10)) {
        CAM_axis_collision(wp, cp, &target_pos);
    }

    if (cp->blocked) {
        if (cp->current_spring_len > 2.0f) {
            cp->current_spring_len -= 0.1f;
        }
    } else {
        if (cp->current_spring_len < cp->stable_spring_len) {
            cp->current_spring_len += 0.1f;
        }
    }

    V3D_SUB(&disp, &cp->location, &target_pos);
    V3D_SUB(&velocity, &cp->prev_target_pos, &target_pos);
    V3D_SCALE2(&velocity, wp->fTime);

    l = v3d_normalize(&disp);
    if (l > 0.0000001f) {
        forceMag = (cp->current_spring_len - l) * 2.5f +
                V3D_DOT(&disp, &velocity) * 0.5f / l;
        V3D_SCALE(&velocity, &disp, forceMag * wp->fTime);

        // The horizontal distance sets the height needed for the usual viewing angle.
        V3D_SUB(&disp, &cp->location, &target_pos);
        disp.y = 0.0f;
        l = v3d_mag(&disp);
        if (l > 0.0000001f) {
            V3D_SET(&disp, 0.0f, l * cp->follow_tangent + target_pos.y - cp->location.y, 0.0f);

            forceMag = v3d_normalize(&disp) * 2.5f;
            V3D_SCALE_ADD2(&velocity, &disp, forceMag * wp->fTime);
        }

        cp->blocked = CAM_test_collision(wp, cp, &target_pos, &velocity, 0.5f);
        V3D_ADD2(&cp->location, &velocity);
    }

    V3D_SUB(&disp, &target_pos, &cp->target_pos);
    forceMag = v3d_normalize(&disp) * 5.0f;
    V3D_SCALE_ADD2(&cp->target_pos, &disp, forceMag * wp->fTime);
    CAM_look_at(cp, &cp->location, &cp->target_pos, &orth_axis[1]);
    V3D_COPY3(&cp->prev_target_pos, &target_pos);
}

/*
================
CMODE_none

Leaves the camera where it is, facing the same way
================
*/
static void CMODE_none(WORLD *wp, Camera *cam)
{
    return;
}

/*
================
CMODE_look_at

Turns the camera in place to face its target, or the player if no target is set
================
*/
static void CMODE_look_at(WORLD *wp, Camera *cam)
{
    Object *p;
    vec4d v;

    p = cam->follow_object;
    if (!p) {
        p = npc[0];
    }
    V3D_ADD(&v, &p->location, &cam->focus_offset);
    CAM_look_at(cam, &cam->location, &v, &orth_axis[1]);
}

/*
================
CMODE_follow_pc

Follows the player unless the camera has another target
================
*/
static void CMODE_follow_pc(WORLD *wp, Camera *cam)
{
    Object *p;

    p = cam->follow_object;
    if (!p) {
        p = npc[0];
    }
    follow_camera(wp, cam, p);
}

/*
================
CMODE_interpolate

Moves, turns and zooms the camera over the time set by CAM_interpolate.
The camera holds the final view when the time runs out.
================
*/
static void CMODE_interpolate(WORLD *wp, Camera *cam)
{
    float t;
    quaternion q;
    matrix m;

    cam->inter_t += wp->fTime;
    if (cam->inter_t >= cam->inter_t_len) {
        t = 1.0f;
        cam->mode = CAMM_NONE;
    } else {
        t = cam->inter_t / cam->inter_t_len;
    }
    v3d_lerp(&cam->location, (vec4d *) &cam->inter_start_pos, (vec4d *) &cam->inter_target_pos, t);

    if (cam->inter_target_fov != cam->inter_start_fov) {
        cam->fov = (cam->inter_target_fov - cam->inter_start_fov) * t + cam->inter_start_fov;
        CAM_init_viewport(cam);
    }

    quat_slerp(&q, &cam->inter_start_q, &cam->inter_target_q, t);
    quat_to_matrix(&m, &q);

    V3D_SET(&cam->axis[0], m.m00, m.m01, m.m02);
    V3D_SET(&cam->axis[1], m.m10, m.m11, m.m12);
    V3D_SET(&cam->axis[2], m.m20, m.m21, m.m22);
}

/*
================
CMODE_first_person

The left stick turns the view up to 60 degrees left, right, up or down from the way the target faces.
Locking the camera holds the view still.
================
*/
static void CMODE_first_person(WORLD *wp, Camera *cam)
{
    Object *p;

    p = cam->follow_object;
    if (!p) {
        p = npc[0];
    }

    if (!bCameraLock) {
        int c;
        int d;
        float phi;
        float theta;
        matrix m;
        matrix t;

        c = abs(Pad0->l3h) - 32;
        d = abs(Pad0->l3v) - 32;
        c = MAX(c, 0);
        d = MAX(d, 0);
        c = Pad0->l3h < 0 ? -c : c;
        d = Pad0->l3v < 0 ? -d : d;

        phi = first_person_phi - d * 0.0002727077f;
        theta = first_person_theta + c * 0.0002727077f;

        if (phi < -1.0471976f) {
            phi = -1.0471976f;
        } else if (phi > 1.0471976f) {
            phi = 1.0471976f;
        }
        if (theta < -1.0471976f) {
            theta = -1.0471976f;
        } else if (theta > 1.0471976f) {
            theta = 1.0471976f;
        }

        first_person_phi = phi;
        first_person_theta = theta;

        m4_rotation_matrix_XY(&m, phi, theta);
        // The rows of t are the target's axes and a last one of zeros.
        __asm__ __volatile__(
                "lq $8, 0(%1)\n"
                "lq $9, 16(%1)\n"
                "lq $10, 32(%1)\n"
                "sq $8, 0(%0)\n"
                "sq $9, 16(%0)\n"
                "sq $10, 32(%0)\n"
                "sqc2 vf0, 48(%0)"
                :
                : "r"(&t), "r"(p->axis)
                : "$8", "$9", "$10");

        V3D_SET(&cam->axis[0], m.m00, m.m01, m.m02);
        V3D_SET(&cam->axis[1], m.m10, m.m11, m.m12);
        V3D_SET(&cam->axis[2], m.m20, m.m21, m.m22);
        m4_rotate_vector(&t, cam->axis, cam->axis, 3);
    }
}

/*
================
CMODE_goto_behind

Swings the camera behind its target, moving higher and closer to clear obstacles.
Once the view lines up with the target, the camera resumes following it.
================
*/
static void CMODE_goto_behind(WORLD *wp, Camera *cam)
{
    Object *p;
    vec4d u;
    vec4d v;
    vec4d axis[3];
    matrix m;
    quaternion q;
    quaternion q0;
    quaternion q1;

    p = cam->follow_object;
    if (!p) {
        p = npc[0];
    }

    m.m00 = cam->axis[0].x;
    m.m01 = cam->axis[0].y;
    m.m02 = cam->axis[0].z;
    m.m03 = 0.0f;
    m.m10 = cam->axis[1].x;
    m.m11 = cam->axis[1].y;
    m.m12 = cam->axis[1].z;
    m.m13 = 0.0f;
    m.m20 = cam->axis[2].x;
    m.m21 = cam->axis[2].y;
    m.m22 = cam->axis[2].z;
    m.m23 = 0.0f;
    m.m30 = 0.0f;
    m.m31 = 0.0f;
    m.m32 = 0.0f;
    m.m33 = 1.0f;
    quat_from_matrix(&q0, &m);

    V3D_ADD(&v, &p->location, &cam->focus_offset);
    cam->target_pos = v;

    // The low bit records the latest collision test. Older hits delay the return to the usual distance and angle.
    if (cam->blocked) {
        if (cam->blocked & 1) {
            if (cam->current_tangent < 11.43005f) {
                cam->current_tangent += 0.5f;
            }
            if (cam->current_spring_len > 2.0f) {
                cam->current_spring_len -= 0.1f;
            }
        }
    } else {
        if (cam->current_tangent > cam->follow_tangent) {
            cam->current_tangent -= 0.5f;
        }
        if (cam->current_spring_len < cam->stable_spring_len) {
            cam->current_spring_len += 0.1f;
        }
    }

    m4_from_axisangle(&m, &p->axis[0], f_atan(cam->current_tangent));
    v3d_rotate(&u, &p->axis[2], &m);
    V3D_SUB(&u, &v, &u);

    axis_look_at(axis, &u, &v, &orth_axis[1]);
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
    m.m30 = 0.0f;
    m.m31 = 0.0f;
    m.m32 = 0.0f;
    m.m33 = 1.0f;
    quat_from_matrix(&q1, &m);

    if (V3D_DOT((vec4d *) &m.m20, &cam->axis[2]) >= 0.999f) {
        cam->mode = CAMM_FOLLOW_PC;
    } else {
        float d;

        quat_slerp(&q, &q0, &q1, 0.125f);
        quat_normalize(&q, &q);
        quat_to_matrix(&m, &q);

        V3D_SET(&cam->axis[0], m.m00, m.m01, m.m02);
        V3D_SET(&cam->axis[1], m.m10, m.m11, m.m12);
        V3D_SET(&cam->axis[2], m.m20, m.m21, m.m22);

        d = v3d_dist(&v, &cam->location);
        d = (d - cam->current_spring_len) * 0.125f + cam->current_spring_len;

        V3D_SCALE_ADD(&u, &v, &cam->axis[2], -d);
        V3D_SUB(&v, &u, &cam->location);
        cam->blocked <<= 1;
        cam->blocked |= CAM_test_collision(wp, cam, &cam->target_pos, &v, 0.5f);
        V3D_ADD2(&cam->location, &v);
    }
}

/*
================
CMODE_fix_lookat

Tracks the target from a fixed spot while it stays in the current area.
When it leaves, the first area containing it supplies the next camera position.
================
*/
static void CMODE_fix_lookat(WORLD *wp, Camera *cp)
{
    Object *obj;
    vec4d *p;
    areadesc *ap;
    int i;
    vec4d disp;
    vec4d target_pos;
    float forceMag;

    obj = cp->follow_object;
    if (!obj) {
        obj = npc[0];
    }
    p = &obj->location;

    if (cp->area >= 0) {
        ap = &cp->p_area[cp->area];
        if (p->x >= ap->min.x && p->y >= ap->min.y && p->z >= ap->min.z &&
                p->x <= ap->max.x && p->y <= ap->max.y && p->z <= ap->max.z) {
            goto look_at;
        }
    }

    ap = cp->p_area;
    for (i = 0; i < cp->num_cam_area; i++, ap++) {
        if (p->x >= ap->min.x && p->y >= ap->min.y && p->z >= ap->min.z &&
                p->x <= ap->max.x && p->y <= ap->max.y && p->z <= ap->max.z) {
            cp->inter_t = 0.0f;
            cp->next_area = i;
            cp->next_mode = cp->mode;
            cp->mode = CAMM_FIX_LOOKAT_TO;
            break;
        }
    }

look_at:
    V3D_ADD(&target_pos, p, &cp->focus_offset);
    V3D_SUB(&disp, &target_pos, &cp->target_pos);
    forceMag = v3d_normalize(&disp) * 5.0f;
    V3D_SCALE_ADD2(&cp->target_pos, &disp, forceMag * wp->fTime);
    CAM_look_at(cp, &cp->location, &cp->target_pos, &orth_axis[1]);
}

/*
================
CMODE_fix_lookat_to

Moves the camera to the next area's viewpoint while tracking the target.
The camera resumes its previous mode when it arrives.
================
*/
static void CMODE_fix_lookat_to(WORLD *wp, Camera *cp)
{
    areadesc *ap;
    Object *obj;
    vec4d disp;
    vec4d target_pos;
    float forceMag;

    ap = &cp->p_area[cp->next_area];

    cp->inter_t += wp->fTime;
    if (cp->inter_t > 1.0f) {
        V3D_COPY3(&cp->location, &ap->pos);
        cp->location.w = 1.0f;
        cp->area = cp->next_area;
        cp->next_area = -1;
        cp->mode = cp->next_mode;
        cp->next_mode = -1;
    } else {
        v3d_lerp(&cp->location, (vec4d *) &cp->p_area[cp->area].pos, (vec4d *) &ap->pos, cp->inter_t);
    }

    obj = cp->follow_object;
    if (!obj) {
        obj = npc[0];
    }

    V3D_ADD(&target_pos, &obj->location, &cp->focus_offset);
    V3D_SUB(&disp, &target_pos, &cp->target_pos);
    forceMag = v3d_normalize(&disp) * 5.0f;
    V3D_SCALE_ADD2(&cp->target_pos, &disp, forceMag * wp->fTime);
    CAM_look_at(cp, &cp->location, &cp->target_pos, &orth_axis[1]);
}

/*
================
CMODE_fly_through

The left stick steers the Fairy Eye camera within five units of the target's focus point.
Pressing Cross returns to the main camera and resumes following the target.
================
*/
static void CMODE_fly_through(WORLD *wp, Camera *cp)
{
    int c;
    int d;
    vec4d pv;
    matrix m;
    float mag;

    if (Pad0->trigger & SCE_PADRdown) {
        in_fairy_eye = FALSE;
        cp->mode = CAMM_NONE;
        wp->active_camera = CAM_get_camera(0);
        wp->active_camera->mode = CAMM_FOLLOW_PC;
        return;
    }

    c = abs(Pad0->l3h) - 32;
    d = abs(Pad0->l3v) - 32;
    c = MAX(c, 0);
    d = MAX(d, 0);
    c = Pad0->l3h < 0 ? -c : c;
    d = Pad0->l3v < 0 ? -d : d;

    V3D_SET(&pv, c / 96.0f, 0.0f, -d / 96.0f);
    mag = v3d_mag(&pv);

    if (mag > 0.0f) {
        vec4d *p = cp->axis;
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

        delta = f_atan2(cp->axis[2].x, cp->axis[2].z);

        // Turn the shorter way and ignore differences of less than one degree.
        delta = theta - delta;
        if (delta > 3.1415927f) {
            delta -= 6.2831855f;
        } else if (delta < -3.1415927f) {
            delta += 6.2831855f;
        }

        if (FABS(delta) >= 0.017453292f) {
            m4_rotation_matrix_Y(&m, delta * wp->fTime);
            m4_rotate_vector_normalize(&m, cp->axis, cp->axis, 3);
        }
    }

    if (mag > 0.0f) {
        vec4d u;
        vec4d v;
        vec4d t;
        Object *p = cp->follow_object;

        V3D_ADD(&t, &p->location, &cp->focus_offset);
        V3D_SCALE(&v, &cp->axis[2], mag * 1.5f * wp->fTime);

        V3D_ADD(&u, &cp->location, &v);
        if (v3d_dist(&t, &u) <= 5.0f) {
            CAM_test_collision(wp, cp, &t, &v, 0.25f);
            V3D_ADD2(&cp->location, &v);
        }
    }
}

void (*CAM_update_func[])() = {
    CMODE_none, CMODE_follow_pc, CMODE_look_at, CMODE_interpolate, CMODE_first_person, CMODE_goto_behind,
    CMODE_fix_lookat, CMODE_fix_lookat_to, CMODE_fly_through
};

/*
================
CAM_update

Runs the current mode of each of the four cameras once per frame
================
*/
void CAM_update(WORLD *wp)
{
    Camera *cp = camera;
    int i;

    for (i = 0; i < 4; i++, cp++) {
        CAM_update_func[cp->mode](wp, cp);
    }
}

/*
================
CAM_set_target

Sets the object to follow and the offset from it to the point the camera watches.
Following starts with no movement left over from the previous target.
================
*/
void CAM_set_target(Camera *cam, void *target, vec4d *offs)
{
    cam->follow_object = target;
    V3D_COPY3(&cam->focus_offset, offs);
    V3D_ADD(&cam->target_pos, &((Object *) target)->location, &cam->focus_offset);
    V3D_COPY3(&cam->prev_target_pos, &cam->target_pos);
}

/*
================
CAM_set_params

Places and aims the camera immediately, updating the viewport if the field of view changes
================
*/
void CAM_set_params(Camera *cp, vec4d *from, vec4d *at, float fov)
{
    cp->location = *from;
    CAM_look_at(cp, from, at, &orth_axis[1]);

    if (cp->fov != fov) {
        cp->fov = fov;
        CAM_init_viewport(cp);
    }
}

/*
================
CAM_interpolate

Starts a timed move and zoom from the current view.
The camera turns as it moves so it faces the requested point on arrival.
================
*/
void CAM_interpolate(Camera *cp, float time, vec4d *t, vec4d *at, float target_fov)
{
    vec4d axis[3];

    V3D_COPY3(&cp->inter_target_pos, t);
    cp->inter_target_fov = target_fov;

    axis_look_at(axis, (vec4d *) &cp->inter_target_pos, at, &orth_axis[1]);
    quat_from_orientation(&cp->inter_target_q, axis);

    V3D_COPY3(&cp->inter_start_pos, &cp->location);
    cp->inter_start_fov = cp->fov;
    quat_from_orientation(&cp->inter_start_q, cp->axis);

    cp->inter_t = 0.0f;
    cp->inter_t_len = time;
    cp->mode = CAMM_INTERPOLATE;
}

/*
================
CAM_init_area

Uses the camera position for the first area that contains the target.
Set the target first and keep the area list available while the camera uses it.
================
*/
void CAM_init_area(Camera *cp, int num_area, areadesc *ap)
{
    Object *obj = cp->follow_object;
    vec4d *p = &obj->location;
    int i;

    cp->num_cam_area = num_area;
    cp->p_area = ap;
    cp->area = cp->next_area = -1;

    for (i = 0; i < num_area; i++, ap++) {
        if (p->x >= ap->min.x && p->y >= ap->min.y && p->z >= ap->min.z &&
                p->x <= ap->max.x && p->y <= ap->max.y && p->z <= ap->max.z) {
            V3D_COPY3(&cp->location, &ap->pos);
            cp->location.w = 1.0f;
            cp->area = i;
            break;
        }
    }
}

/*
================
CAM_reset_area

Looks up the target again in the saved area list and uses the first matching camera position.
If no area contains the target, the camera stays where it is with no area selected.
================
*/
void CAM_reset_area(Camera *cp)
{
    Object *obj = cp->follow_object;
    vec4d *p = &obj->location;
    int i;
    int num_area;
    areadesc *ap;

    num_area = cp->num_cam_area;
    ap = cp->p_area;
    cp->area = cp->next_area = -1;

    for (i = 0; i < num_area; i++, ap++) {
        if (p->x >= ap->min.x && p->y >= ap->min.y && p->z >= ap->min.z &&
                p->x <= ap->max.x && p->y <= ap->max.y && p->z <= ap->max.z) {
            V3D_COPY3(&cp->location, &ap->pos);
            cp->location.w = 1.0f;
            cp->area = i;
            break;
        }
    }
}

/*
================
CAM_position_from_target

Places the camera at the requested distance from the focus point without changing its aim.
Yaw and pitch are in radians relative to the target, or the player if no target is set.
================
*/
void CAM_position_from_target(Camera *cam, float yaw, float pitch, float distance)
{
    Object *p;
    vec4d u;
    vec4d v;
    matrix m;

    p = cam->follow_object;
    if (!p) {
        p = npc[0];
    }

    {
        float sx;
        float cx;
        float sy;
        float cy;

        f_sincos(pitch, &sx, &cx);
        f_sincos(yaw, &sy, &cy);
        u.x = cx * sy;
        u.y = -sx;
        u.z = cx * cy;
        u.w = 1.0f;
    }

    m.m00 = p->axis[0].x;
    m.m01 = p->axis[0].y;
    m.m02 = p->axis[0].z;
    m.m03 = 0.0f;
    m.m10 = p->axis[1].x;
    m.m11 = p->axis[1].y;
    m.m12 = p->axis[1].z;
    m.m13 = 0.0f;
    m.m20 = p->axis[2].x;
    m.m21 = p->axis[2].y;
    m.m22 = p->axis[2].z;
    m.m23 = 0.0f;

    v3d_rotate(&u, &u, &m);
    V3D_ADD(&v, &p->location, &cam->focus_offset);
    V3D_SCALE_ADD(&cam->location, &v, &u, distance);
}

/*
================
CAM_init_firstperson

Starts the first-person view looking straight ahead and lets the player look around.
The camera moves clear of obstacles at the starting position.
================
*/
void CAM_init_firstperson(WORLD *wp)
{
    Camera *cp = wp->active_camera;

    cp->mode = CAMM_NONE;
    wp->active_camera = CAM_get_camera(1);
    *wp->active_camera = *cp;
    cp = wp->active_camera;

    V3D_SET(&cp->location, npc[0]->location.x, npc[0]->location.y + 1.4f, npc[0]->location.z);
    memcpy(cp->axis, npc[0]->axis, sizeof(cp->axis));
    V3D_SCALE_ADD2(&cp->location, &cp->axis[2], -0.25f);

    {
        vec4d v;

        V3D_SET(&v, 0.0f, 0.0f, 0.0f);
        if (CAM_sphere_collision(wp, cp, &v, 0.25f)) {
            V3D_ADD2(&cp->location, &v);
        }
    }

    first_person_phi = first_person_theta = 0.0f;
    cp->mode = CAMM_FIRST_PERSON;
    bCameraLock = 0;
}

/*
================
CAM_end_firstperson

Returns to the main camera in follow mode only if the first-person view is active
================
*/
void CAM_end_firstperson(WORLD *wp)
{
    Camera *cp = wp->active_camera;

    if (cp->mode == CAMM_FIRST_PERSON) {
        cp->mode = CAMM_NONE;

        cp = CAM_get_camera(0);
        cp->mode = CAMM_FOLLOW_PC;
        wp->active_camera = cp;
        bCameraLock = 0;
    }
}

/*
================
CAM_init_follow_pc

Sets the usual follow distance, viewing angle and spring response without switching camera modes
================
*/
void CAM_init_follow_pc(Camera *cp)
{
    cp->stable_spring_len = cp->current_spring_len = 5.5f;
    cp->follow_tangent = cp->current_tangent = 0.2679492f;
    cp->spring_const = 2.5f;
    cp->spring_damping = 0.5f;
}
