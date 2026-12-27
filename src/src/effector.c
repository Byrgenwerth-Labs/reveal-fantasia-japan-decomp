// effector.c -- moves objects, lights and the camera over time

#include "common.h"

/*
================
CreateEffector

Returns a new effector with no target, or NULL if no object is available. A parent of NULL or -1 puts it under the root object.
================
*/
Object *CreateEffector(WORLD *wp, int type, Object *parent)
{
    Object *p = OBJ_add_object(wp->object);

    if (p) {
        Effector *q;

        p->h.type = OBJT_EFFECTOR;
        q = OBJ_add_data(p, sizeof(Effector), 0);

        p->h.flags |= 0x40;
        if (parent != (Object *) -1 && parent) {
            OBJ_attach_to_parent(parent, p);
        } else {
            OBJ_attach_to_parent(wp->root_object, p);
        }

        q->e_type = type;
        q->pTarget = NULL;
    }
    return p;
}

/*
================
t_value

Advances the timer by t seconds and returns how far along the effect is. Repeating effects wrap after twice the set duration.
================
*/
float t_value(Effector *p, float t)
{
    p->inter_t += t;

    if (p->inter_t > p->inter_t_len) {
        if (!(p->i_flag & EFFF_REPEAT)) {
            p->inter_t = p->inter_t_len;
            p->i_flag |= EFFF_FINISHED;
        } else if (p->inter_t >= p->inter_t_len + p->inter_t_len) {
            p->inter_t -= p->inter_t_len + p->inter_t_len;
        }
    }
    t = p->inter_t / p->inter_t_len;

    switch (p->i_type) {
    case 0:
    default:
        if (t > 1.0f) {
            t = 2.0f - t;
        }
        break;
    case 1:
        if (t > 1.0f) {
            t = 2.0f - t;
        }
        return t * t * (3.0f - (t + t));
    case 2:
        return f_sin(t * 3.1415927f * 0.5f);
    case 3:
        return 1.0f - f_cos(t * 3.1415927f * 0.5f);
    }
    return t;
}

/*
================
EFF_key_controller

Plays the position and rotation keys of an object or, for target -1, the active camera. Each track holds its last key when it ends.
================
*/
void EFF_key_controller(WORLD *wp, Effector *p)
{
    Object *target;
    DWORD tmax, t;

    if (!(target = p->pTarget)) {
        return;
    }

    p->inter_t += wp->fTime;
    t = (int) (p->inter_t * 4800.0f);

    if (p->u.k.PosKey) {
        vec4d v;

        tmax = AsePosKey_GetLastTime(&p->u.k);
        AsePosController_Evaluate(&v, &p->u.k, MIN(tmax, t));

        if (target == (Object *) -1) {
            Camera *cp = wp->active_camera;

            V3D_SET(&cp->location, v.x, v.z, v.y);
        } else {
            V3D_SET(&target->location, v.x, v.z, v.y);
        }
    }
    if (p->u.k.RotKey) {
        quaternion q;
        matrix m;

        tmax = AseRotKey_GetLastTime(&p->u.k);
        AseRotController_Evaluate(&q, &p->u.k, MIN(tmax, t));
        quat_to_matrix(&m, &q);

        if (target == (Object *) -1) {
            Camera *cp = wp->active_camera;

            V3D_SET(&cp->axis[0], m.m00, m.m20, m.m10);
            V3D_SET(&cp->axis[1], m.m01, m.m21, m.m11);
            V3D_SET(&cp->axis[2], -m.m02, -m.m22, -m.m12);
        } else {
            V3D_SET(&target->axis[0], m.m00, m.m20, m.m10);
            V3D_SET(&target->axis[1], m.m01, m.m21, m.m11);
            V3D_SET(&target->axis[2], -m.m02, -m.m22, -m.m12);
            target->h.flags |= 0x1000000;
        }
    }
}

/*
================
EFF_universal

Moves and turns an object, a light or the active camera on one timer. Target -1 selects the camera.
The same timer can change the camera's field of view or the light's range.
================
*/
void EFF_universal(WORLD *wp, Object *obj, Effector *p)
{
    Object *target;

    if (!(target = p->pTarget)) {
        return;
    }

    if (p->inter_t < p->inter_t_len || (p->i_flag & EFFF_REPEAT)) {
        float t;

        t = t_value(p, wp->fTime);

        if (p->i_flag & 1) {
            vec4d u, v;

            v3d_lerp(&v, (vec4d *) &p->u.u.inter_start_pos, (vec4d *) &p->u.u.inter_target_pos, t);
            V3D_SUB(&u, &v, &p->u.u.prev_translation);
            p->u.u.prev_translation = v;

            if (target == (Object *) -1) {
                V3D_ADD2(&wp->active_camera->location, &u);
            } else if (p->i_flag & EFFF_LIGHT) {
                V3D_ADD2(&((LIGHT *) target)->Position, &u);
            } else {
                OBJ_translate(target, &u, FALSE);
            }
        }
        if (p->i_flag & 2) {
            matrix m;
            quaternion q;
            quaternion dq;    // nothing reads it

            quat_slerp(&q, &p->u.u.inter_start_q, &p->u.u.inter_target_q, t);
            quat_normalize(&q, &q);
            V3D_NEGATE(&p->u.u.prev_rotation, &p->u.u.prev_rotation);
            quat_multiply(&dq, &q, &p->u.u.prev_rotation);
            p->u.u.prev_rotation = q;
            quat_to_matrix(&m, &q);

            if (target == (Object *) -1) {
                Camera *cp = wp->active_camera;

                m4_rotate_vector(&m, cp->axis, cp->axis, 3);
            } else if (p->i_flag & EFFF_LIGHT) {
                v3d_rotate(&((LIGHT *) target)->Direction, &((LIGHT *) p->pTarget)->Direction, &m);
            } else {
                OBJ_rotate(target, &m, FALSE);
            }
        }
        if (p->i_flag & 4) {
            t = p->u.u.inter_start_v + t * (p->u.u.inter_target_v - p->u.u.inter_start_v);

            if (target == (Object *) -1) {
                Camera *cp = wp->active_camera;

                cp->fov = t;
                CAM_init_viewport(cp);
            } else if (p->i_flag & EFFF_LIGHT) {
                ((LIGHT *) target)->Range = t;
            }
        }
    }
}

/*
================
EFF_max_fov

For target -1, changes the active camera's field of view at a steady rate between two key times. Holds the final angle after the second key.
================
*/
void EFF_max_fov(WORLD *wp, Effector *p)
{
    Object *target;
    DWORD t;

    if (!(target = p->pTarget)) {
        return;
    }

    p->inter_t += wp->fTime;
    t = (int) (p->inter_t * 4800.0f);

    if (target == (Object *) -1) {
        if (t >= p->u.f.start_time) {
            float fov;
            Camera *cam = wp->active_camera;

            if (t < p->u.f.target_time) {
                float tt = (float) (t - p->u.f.start_time) / (p->u.f.target_time - p->u.f.start_time);

                fov = p->u.f.start_fov * (1.0f - tt) + p->u.f.target_fov * tt;
            } else {
                fov = p->u.f.target_fov;
            }

            if (cam->fov != fov) {
                cam->fov = fov;
                CAM_init_viewport(cam);
            }
        }
    }
}

/*
================
EFF_flyer

Makes the parent actor bob up and down. Motion 6 leaves out the usual flying height.
================
*/
void EFF_flyer(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Actor *ap;

    if (parent && (ap = parent->pUser)) {
        int n;

        p->u.fl.fly_period += wp->fTime * p->u.fl.fly_period_scale;
        n = (int) (p->u.fl.fly_period / 6.2831855f);
        if (abs(n) > 0) {
            p->u.fl.fly_period -= n * 6.2831855f;
        }

        p->u.fl.fly_elevation = f_sin(p->u.fl.fly_period) * p->u.fl.fly_amplitude;

        if (parent->h.motion == 6) {
            ap->elevation = p->u.fl.fly_elevation;
        } else {
            ap->elevation = p->u.fl.fly_elevation + p->u.fl.fly_height;
        }
    }
}

/*
================
EFF_translate

Moves the parent object or the target light by the change in position since the last frame
================
*/
void EFF_translate(WORLD *wp, Object *obj, Effector *p)
{
    if (obj->h.parent) {
        if (p->inter_t < p->inter_t_len || (p->i_flag & EFFF_REPEAT)) {
            vec4d u, v;
            float t;    // our name

            t = t_value(p, wp->fTime);

            v3d_lerp(&v, (vec4d *) &p->u.u.inter_start_pos, (vec4d *) &p->u.u.inter_target_pos, t);
            V3D_SUB(&u, &v, &p->u.u.prev_translation);
            p->u.u.prev_translation = v;

            if (p->i_flag & EFFF_LIGHT) {
                V3D_ADD2(&((LIGHT *) p->pTarget)->Position, &u);
            } else {
                OBJ_translate((Object *) obj->h.parent, &u, FALSE);
            }
        }
    }
}

/*
================
EFF_rotate

Turns the parent object or the target light by the change in orientation since the last frame
================
*/
void EFF_rotate(WORLD *wp, Object *obj, Effector *p)
{
    if (obj->h.parent) {
        if (p->inter_t < p->inter_t_len || (p->i_flag & EFFF_REPEAT)) {
            matrix m;
            quaternion q, dq;
            float t;    // our name

            t = t_value(p, wp->fTime);

            quat_slerp(&q, &p->u.u.inter_start_q, &p->u.u.inter_target_q, t);
            quat_normalize(&q, &q);
            V3D_NEGATE(&p->u.u.prev_rotation, &p->u.u.prev_rotation);
            quat_multiply(&dq, &q, &p->u.u.prev_rotation);
            p->u.u.prev_rotation = q;
            quat_to_matrix(&m, &dq);

            if (p->i_flag & EFFF_LIGHT) {
                v3d_rotate(&((LIGHT *) p->pTarget)->Direction, &((LIGHT *) p->pTarget)->Direction, &m);
            } else {
                OBJ_rotate((Object *) obj->h.parent, &m, FALSE);
            }
        }
    }
}

/*
================
EFF_fairy_tail

Tracks the midpoint between two points on the fairy. After three frames the trail gives off more particles as the fairy speeds up.
================
*/
void EFF_fairy_tail(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Object *target = p->pTarget;
    LPPARTICLEEMITTER ep;
    vec4d v[2];

    if (parent && target && (ep = target->pUser)) {
        FIG_get_refpoints(parent, 2, p->u.ft.ref, v);

        V3D_MIDPOINT(&v[1], &v[1], &v[0]);

        if (p->u.ft.count > 2) {
            float f;

            V3D_SUB(&v[0], &v[1], &p->u.ft.ref0);
            p->u.ft.cur_velocity = v3d_mag(&v[0]) / wp->fTime;

            f = (p->u.ft.cur_velocity - p->u.ft.min_velocity) / (p->u.ft.max_velocity - p->u.ft.min_velocity);
            if (f < 0.0f) {
                f = 0.0f;
            } else if (f > 1.0f) {
                f = 1.0f;
            }
            ep->nParticlesPerSec = (int) (f * ep->nMaxParticle);
            ep->PrevLocation = ep->Location;
            ep->Location = v[1];
        } else {
            p->u.ft.count++;
        }
        p->u.ft.ref0 = v[1];
    }
}

/*
================
EFF_attacher

Keeps the target at the centre of a triangle on the parent figure and turns it with the triangle
================
*/
void EFF_attacher(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Object *t = p->pTarget;
    vec4d v[3];

    if (t && parent) {
        FIG_get_refpoints(parent, 3, p->u.a.ref, v);

        v3d_normal(&t->axis[1], &v[0], &v[1], &v[2]);
        v3d_normalized_dir(&t->axis[0], &v[0], &v[2]);
        V3D_CROSS(&t->axis[2], &t->axis[0], &t->axis[1]);
        V3D_CROSS(&t->axis[0], &t->axis[1], &t->axis[2]);

        // The centre is the sum of the three points, each times a third (0x3EAAAAAB).
        __asm__ __volatile__(
                "lui $8, 0x3EAA\n"
                "ori $8, $8, 0xAAAB\n"
                "lqc2 vf1, 0(%1)\n"
                "lqc2 vf2, 16(%1)\n"
                "ctc2 $8, $vi21\n"
                "lqc2 vf3, 32(%1)\n"
                "vmulai.xyzw ACC, vf1, I\n"
                "vmaddai.xyzw ACC, vf2, I\n"
                "vmaddi.xyzw vf1, vf3, I\n"
                "sqc2 vf1, 0(%0)"
                : : "r"(&t->location), "r"(v) : "$8");
    }
}

/*
================
EFF_attacher2

Keeps the target at a fixed offset from the parent without turning it. A particle emitter also keeps its position from the last frame.
================
*/
void EFF_attacher2(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Object *t = p->pTarget;
    matrix m;

    if (t && parent) {
        m.m00 = parent->axis[0].x;
        m.m01 = parent->axis[0].y;
        m.m02 = parent->axis[0].z;
        m.m03 = 0.0f;
        m.m10 = parent->axis[1].x;
        m.m11 = parent->axis[1].y;
        m.m12 = parent->axis[1].z;
        m.m13 = 0.0f;
        m.m20 = parent->axis[2].x;
        m.m21 = parent->axis[2].y;
        m.m22 = parent->axis[2].z;
        m.m23 = 0.0f;
        m.m30 = parent->location.x;
        m.m31 = parent->location.y;
        m.m32 = parent->location.z;
        m.m33 = 1.0f;

        v3d_transform(&t->location, &p->u.a.dist, &m);
        if (t->h.type == OBJT_EMITTER) {
            PARTICLEEMITTER *q = t->pUser;

            q->PrevLocation = q->Location;
            q->Location = t->location;
        }
    }
}

/*
================
EFF_attacher3

Moves and turns the target with the parent. For a point light only the position follows the parent, and for a directional light
only the direction does.
================
*/
void EFF_attacher3(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;
    Object *t = p->pTarget;
    matrix m;

    if (t && parent) {
        m.m00 = parent->axis[0].x;
        m.m01 = parent->axis[0].y;
        m.m02 = parent->axis[0].z;
        m.m03 = 0.0f;
        m.m10 = parent->axis[1].x;
        m.m11 = parent->axis[1].y;
        m.m12 = parent->axis[1].z;
        m.m13 = 0.0f;
        m.m20 = parent->axis[2].x;
        m.m21 = parent->axis[2].y;
        m.m22 = parent->axis[2].z;
        m.m23 = 0.0f;
        m.m30 = parent->location.x;
        m.m31 = parent->location.y;
        m.m32 = parent->location.z;
        m.m33 = 1.0f;

        if (p->i_flag & EFFF_LIGHT) {
            switch (((LIGHT *) t)->Type) {
            case 1:
                v3d_transform(&((LIGHT *) t)->Position, &p->u.a.dist, &m);
                break;
            case 3:
                v3d_rotate(&((LIGHT *) t)->Direction, &p->u.a.axis[2], &m);
                break;
            }
        } else {
            v3d_transform(&t->location, &p->u.a.dist, &m);
            m4_rotate_vector(&m, t->axis, p->u.a.axis, 3);

            if (t->h.type == OBJT_EMITTER) {
                PARTICLEEMITTER *q = t->pUser;

                q->PrevLocation = q->Location;
                q->Location = t->location;
            }
        }
    }
}

/*
================
EFF_color

Fades the scene's ambient light, a material or an individual light from one colour to another. The flags can select which of
hue, saturation and brightness to change. Material opacity can change separately.
================
*/
void EFF_color(WORLD *wp, Object *obj, Effector *p)
{
    if (p->inter_t < p->inter_t_len || (p->i_flag & EFFF_REPEAT)) {
        COLORVALUE c;
        COLORVALUE *vp = NULL;
        float t;    // our name

        t = t_value(p, wp->fTime);

        v4d_lerp((vec4d *) &c, (vec4d *) &p->u.c.source, (vec4d *) &p->u.c.target, t);

        if (p->i_flag & EFFF_AMBIENT) {
            RenderEngine_set_state(RS_AMBIENT, 0x80000000 | (((DWORD) (c.b * 255.0f) & 0xFF) << 16)
                    | (((DWORD) (c.g * 255.0f) & 0xFF) << 8) | ((DWORD) (c.r * 255.0f) & 0xFF));
        } else if (p->i_flag & EFFF_MATERIAL) {
            MATERIAL *mp = (MATERIAL *) p->pTarget;

            if (p->i_flag & 1) {
                vp = &mp->Diffuse;
                mp->Flags |= 2;
            }
            if (p->i_flag & 2) {
                vp = &mp->Specular;
                mp->Flags |= 4;
            }
            if (p->i_flag & 4) {
                vp = &mp->Ambient;
                mp->Flags |= 1;
            }
            if (p->i_flag & 8) {
                vp = &mp->Emissive;
                mp->Flags |= 8;
            }

            if (p->i_flag & 0x10) {
                mp->Diffuse.a = mp->Emissive.a = c.a;
                mp->Translucency = 1.0f - c.a;
                mp->Da = (int) (c.a * 128.0f);
            }
        } else {
            LIGHT *lp = (LIGHT *) p->pTarget;

            if (p->i_flag & 1) {
                vp = &lp->Diffuse;
                lp->flags |= 2;
            }
            if (p->i_flag & 2) {
                vp = &lp->Specular;
                lp->flags |= 4;
            }
            if (p->i_flag & 4) {
                vp = &lp->Ambient;
                lp->flags |= 1;
            }
        }

        // Several colours can be enabled together, but only the last one selected gets the new value.
        if (vp) {
            if (p->i_flag & (0x20 | 0x40 | 0x80)) {
                COLORVALUEHSV hsv;

                memcpy(&hsv, &p->u.c.source, sizeof(hsv));

                if (p->i_flag & 0x20) {
                    hsv.h = c.r;
                }
                if (p->i_flag & 0x40) {
                    hsv.s = c.g;
                }
                if (p->i_flag & 0x80) {
                    hsv.v = c.b;
                }
                hsv_to_rgb(&c, &hsv);
            }

            c.a = vp->a;
            *vp = c;
        }
    }
}

/*
================
EFF_morph

Changes the shape of the parent model between two poses, keeping the texture coordinates of the first pose. All three models
must have the same number of parts. Each part uses only the vertices that all three have in common.
================
*/
void EFF_morph(WORLD *wp, Object *obj, Effector *p)
{
    Model *pTargModel;
    SubModel *pDst, *pSrc, *pTarg;
    ModelVertex *dp, *sp, *tp;
    int i, n, num_submodel;
    float t;

    if (!p->u.m.pSrc || !p->u.m.pDest) {
        return;
    }
    if (!obj->h.parent) {
        return;
    }
    pTargModel = wp->model->model[obj->h.parent->id];

    num_submodel = ((Model *) p->u.m.pSrc)->num_submodel;
    if (num_submodel != ((Model *) p->u.m.pDest)->num_submodel || num_submodel != pTargModel->num_submodel) {
        return;
    }

    pSrc = (SubModel *) ((Model *) p->u.m.pSrc + 1);
    pDst = (SubModel *) ((Model *) p->u.m.pDest + 1);
    pTarg = (SubModel *) (pTargModel + 1);

    t = t_value(p, wp->fTime);

    for (i = 0; i < num_submodel; i++) {
        dp = (ModelVertex *) (pDst + 1);
        sp = (ModelVertex *) (pSrc + 1);
        tp = (ModelVertex *) (pTarg + 1);

        n = pDst->num_verts;
        if (pSrc->num_verts < n) {
            n = pSrc->num_verts;
        }
        if (pTarg->num_verts < n) {
            n = pTarg->num_verts;
        }

        if (n > 0) {
            // tp = sp + (dp - sp) * t for the two vectors of each vertex. Their last members, the texture coordinates, stay those of sp.
            __asm__ __volatile__(
                    ".set noreorder\n"
                    "ctc2 %4, $vi21\n"
                    "1:\n"
                    "lqc2 vf2, 0(%0)\n"
                    "lqc2 vf1, 0(%1)\n"
                    "lqc2 vf4, 16(%0)\n"
                    "lqc2 vf3, 16(%1)\n"
                    "vadda.xyz ACC, vf1, vf0\n"
                    "vmsubai.xyz ACC, vf1, I\n"
                    "vmaddi.xyz vf1, vf2, I\n"
                    "vadda.xyz ACC, vf3, vf0\n"
                    "vmsubai.xyz ACC, vf3, I\n"
                    "vmaddi.xyz vf3, vf4, I\n"
                    "addiu %3, %3, -1\n"
                    "addiu %0, %0, 32\n"
                    "addiu %1, %1, 32\n"
                    "sqc2 vf1, 0(%2)\n"
                    "sqc2 vf3, 16(%2)\n"
                    "bgtz %3, 1b\n"
                    "addiu %2, %2, 32\n"
                    ".set reorder"
                    : : "r"(dp), "r"(sp), "r"(tp), "r"(n), "r"(t));
        }

        pDst = (SubModel *) ((BYTE *) pDst + pDst->size);
        pSrc = (SubModel *) ((BYTE *) pSrc + pSrc->size);
        pTarg = (SubModel *) ((BYTE *) pTarg + pTarg->size);
    }
}

/*
================
EFF_dripper

Adds one drip to the parent water surface when the interval has elapsed. Any time left over counts towards the next drip.
================
*/
void EFF_dripper(WORLD *wp, Object *obj, Effector *p)
{
    Object *parent = (Object *) obj->h.parent;

    if (parent) {
        p->inter_t += wp->fTime;
        if (p->inter_t >= p->inter_t_len) {
            p->inter_t -= p->inter_t_len;
            OBJ_water_add_drip(parent, &p->u.d.offset, p->u.d.strength);
        }
    }
}

/*
================
EFF_lw_key_controller

Plays the motion at 30 steps per second and holds the last position and orientation. Target -1 selects the active camera.
================
*/
void EFF_lw_key_controller(WORLD *wp, Effector *p)
{
    Object *target;
    float t;
    float d[6];

    if (!(target = p->pTarget)) {
        return;
    }

    p->inter_t += wp->fTime;
    t = p->inter_t * 30.0f;

    if (p->u.l.keys > 0 && p->u.l.keylist) {
        matrix m;

        if (t > p->u.l.steps) {
            t = p->u.l.steps;
        }
        LWMotionCalcStep(&p->u.l, d, t);

        m4_rotation_matrix_ZXY(&m, d[4] * 3.1415927f / 180.0f, d[3] * 3.1415927f / 180.0f, d[5] * 3.1415927f / 180.0f);

        if (target == (Object *) -1) {
            Camera *cp = wp->active_camera;

            V3D_SET(&cp->location, d[0], d[1], d[2]);

            V3D_SET(&cp->axis[0], m.m00, m.m01, m.m02);
            V3D_SET(&cp->axis[1], m.m10, m.m11, m.m12);
            V3D_SET(&cp->axis[2], m.m20, m.m21, m.m22);
        } else {
            V3D_SET(&target->location, d[0], d[1], d[2]);

            V3D_SET(&target->axis[0], m.m00, m.m01, m.m02);
            V3D_SET(&target->axis[1], m.m10, m.m11, m.m12);
            V3D_SET(&target->axis[2], m.m20, m.m21, m.m22);
            target->h.flags |= 0x1000000;
        }
    }
}

/*
================
EFF_bubble_generator

Makes a bubble rise and drift within a fixed circle. If it strays outside or rises past its destination height, it waits
two to four seconds before starting again at the origin.
================
*/
void EFF_bubble_generator(WORLD *wp, Effector *p)
{
    Object *target;
    matrix m;

    if (lock_player) {
        return;
    }

    if ((target = p->pTarget)) {
        if (p->inter_t < p->inter_t_len) {
            p->inter_t += wp->fTime;

            if (p->inter_t >= p->inter_t_len) {
                float theta, phi;

                target->h.flags &= ~(0x4000000 | 0x10000000);
                theta = MT_randf() * 3.1415927f - 3.1415927f * 0.5f;
                phi = MT_randf() * 2.0f * 3.1415927f;

                m4_rotation_matrix_ZXY(&m, theta, phi, 0.0f);
                V3D_SET(&p->u.b.axis, m.m20, m.m21, m.m22);
                p->u.b.angle = 0.0f;
                target->location = p->u.b.origin;
            }
        } else {
            float d = p->u.b.angle + wp->fTime;
            Thing *tp = target->pUser;
            vec4d v;

            v.x = target->location.x - 65.0f;
            v.y = 0.0f;
            v.z = target->location.z - 13.0f;
            if (V3D_MAG_SQUARED(&v) > 14.0f * 14.0f) {
                goto reset;
            }

            V3D_SET(&v, tp->force.x, p->u.b.speed, tp->force.z);
            V3D_SCALE_ADD2(&target->location, &v, wp->fTime);
            V3D_SCALE_ADD2(&tp->force, &tp->force, -0.00390625f);

            p->u.b.angle = d;
            m4_from_axisangle(&m, &p->u.b.axis, d);
            if (!(target->location.y > p->u.b.destination.y)) {
                return;
            }

reset:
            target->h.flags |= 0x4000000 | 0x10000000;
            p->inter_t = 0.0f;
            p->inter_t_len = MT_randf() * 2.0f + 2.0f;
        }
    }
}

/*
================
EFF_init_UVSlider

Sets the speed at which the texture scrolls across the parent model. Disables scrolling if the model has a type other than zero.
================
*/
void EFF_init_UVSlider(WORLD *wp, Object *obj, float speed_u, float speed_v)
{
    Object *t;

    if ((t = (Object *) obj->h.parent)) {
        Model *q;
        Effector *p = obj->pUser;

        p->u.v.slide_speed_u = speed_u;
        p->u.v.slide_speed_v = speed_v;
        p->u.v.slide_du = p->u.v.slide_dv = 0.0f;
        p->u.v.u_min = p->u.v.u_max = p->u.v.v_min = p->u.v.v_max = 0.0f;

        q = wp->model->model[t->h.id];
        if (q->type == 0) {
            p->u.v.pModel = q;
        } else {
            p->u.v.pModel = NULL;
        }
    }
}

/*
================
EFF_UVSlider

Scrolls the texture across the first part of the model. The smallest coordinate on each axis determines how many whole
texture repeats to subtract from every vertex.
================
*/
void EFF_UVSlider(WORLD *wp, Object *obj, Effector *p)
{
    if (p->u.v.pModel) {
        SubModel *q = (SubModel *) (p->u.v.pModel + 1);
        int i, j, n;

        n = p->u.v.pModel->num_submodel;

        // Every pass uses the first submodel, even when the model has several.
        for (i = 0; i < n; i++) {
            int num_verts = q->num_verts;
            ModelVertex *vp = (ModelVertex *) (q + 1);
            float du, dv;

            f_modf(p->u.v.u_min, &du);
            f_modf(p->u.v.v_min, &dv);

            du = p->u.v.slide_speed_u * wp->fTime - du;
            dv = p->u.v.slide_speed_v * wp->fTime - dv;

            p->u.v.u_min = p->u.v.v_min = 3.4028235e+38f;

            for (j = 0; j < num_verts; j++, vp++) {
                float u, v;

                u = vp->tu + du;
                v = vp->tv + dv;

                if (u < p->u.v.u_min) {
                    p->u.v.u_min = u;
                }
                if (v < p->u.v.v_min) {
                    p->u.v.v_min = v;
                }

                vp->tu = u;
                vp->tv = v;
            }
        }
    }
}

/*
================
EffectorUpdate

Advances the effect for one frame unless a menu is open or the player is aiming. Always returns zero.
================
*/
int EffectorUpdate(WORLD *wp, Object *obj)
{
    Effector *p = obj->pUser;

    if (!in_menu && !targeting) {
        switch (p->e_type) {
        case 1:
            EFF_universal(wp, obj, p);
            break;
        case 0:
            EFF_key_controller(wp, p);
            break;
        case 3:
            EFF_max_fov(wp, p);
            break;
        case 4:
            EFF_flyer(wp, obj, p);
            break;
        case 5:
            EFF_translate(wp, obj, p);
            break;
        case 6:
            EFF_rotate(wp, obj, p);
            break;
        case 7:
            EFF_fairy_tail(wp, obj, p);
            break;
        case 8:
            EFF_attacher(wp, obj, p);
            break;
        case 9:
            EFF_attacher2(wp, obj, p);
            break;
        case 10:
            EFF_color(wp, obj, p);
            break;
        case 11:
            EFF_attacher3(wp, obj, p);
            break;
        case 12:
            EFF_morph(wp, obj, p);
            break;
        case 13:
            EFF_dripper(wp, obj, p);
            break;
        case 14:
            EFF_lw_key_controller(wp, p);
            break;
        case 15:
            EFF_bubble_generator(wp, p);
            break;
        case 16:
            EFF_ROCK_explode(wp, obj, p);
            break;
        case 17:
            EFF_UVSlider(wp, obj, p);
            break;
        }
    }
    return 0;
}
