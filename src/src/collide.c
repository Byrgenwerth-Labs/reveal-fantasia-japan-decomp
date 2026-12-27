// collide.c -- collision detection for objects, characters and the camera

#include "common.h"

static int minmax_intersect(Object *p, vec4d *min, vec4d *max);
static void get_contents2(Object **obj, Object *p, vec4d *min, vec4d *max, int flags);
static BYTE ij_table[][2] = {
    { 2, 1 },
    { 0, 2 },
    { 1, 0 }
};

/*
================
minmax_intersect

Returns 1 if the rotated bounding box of p overlaps the box from min to max, or 0 otherwise
================
*/
static int minmax_intersect(Object *p, vec4d *min, vec4d *max)
{
    vec4d p_min;
    vec4d p_max;

    V3D_SET(&p_min, 3.40282347e+38f, 3.40282347e+38f, 3.40282347e+38f);
    V3D_SET(&p_max, -3.40282347e+38f, -3.40282347e+38f, -3.40282347e+38f);
    OBJ_calc_minmax_rotated(p, &p_min, &p_max);

    return !(max->x < p_min.x || min->x > p_max.x
            || max->y < p_min.y || min->y > p_max.y
            || max->z < p_min.z || min->z > p_max.z);
}

/*
================
get_contents

Collects every leaf object under p that matches flags and whose rotated bounding box overlaps the box from min to max, linking them into *obj.
Skips objects with flag 0x4000000 set, descends into cell objects, and clears flag 0x200000 on each collected object.
================
*/
void get_contents(Object **obj, Object *p, vec4d *min, vec4d *max, int flags)
{
    while (p) {
        if (!(p->h.flags & 0x4000000)) {
            if (!flags || (flags & p->h.flags)) {
                if (minmax_intersect(p, min, max)) {
                    if (p->h.type == OBJT_CELL) {
                        get_contents(obj, (Object *) p->h.child, min, max, flags);
                    } else {
                        p->h.link2 = (WORLD_OBJECT_HEADER *) *obj;
                        *obj = p;
                        p->h.flags &= ~0x200000;
                    }
                }
            }
        }
        p = (Object *) p->h.sibling;
    }
}

/*
================
WORLD_get_contents

Returns a linked list of all leaf objects in wp matching flags whose rotated bounding box overlaps the box from min to max, or NULL if none match
================
*/
void *WORLD_get_contents(WORLD *wp, vec4d *min, vec4d *max, int flags)
{
    Object *obj = NULL;

    get_contents(&obj, wp->root_object, min, max, flags);
    return obj;
}

/*
================
get_contents2

Collects leaf objects under p into *obj like get_contents, but only checks bounding-box overlap on cell objects.
Leaf objects inside an overlapping cell are kept whenever flags is zero or matches their flags, with flag 0x200000 cleared.
================
*/
static void get_contents2(Object **obj, Object *p, vec4d *min, vec4d *max, int flags)
{
    while (p) {
        if (!(p->h.flags & 0x4000000)) {
            if (p->h.type == OBJT_CELL) {
                if (minmax_intersect(p, min, max)) {
                    get_contents2(obj, (Object *) p->h.child, min, max, flags);
                }
            } else if (!flags || (flags & p->h.flags)) {
                p->h.link2 = (WORLD_OBJECT_HEADER *) *obj;
                *obj = p;
                p->h.flags &= ~0x200000;
            }
        }
        p = (Object *) p->h.sibling;
    }
}

/*
================
WORLD_get_contents2

Returns a linked list of all leaf objects in wp collected by get_contents2 for the box from min to max and flags, or NULL if none match
================
*/
void *WORLD_get_contents2(WORLD *wp, vec4d *min, vec4d *max, int flags)
{
    Object *obj = NULL;

    get_contents2(&obj, wp->root_object, min, max, flags);
    return obj;
}

/*
================
OBJ_bbox_collide

Tests whether an object moving from obj's location to v, with radius width and height height, collides horizontally with target's rotated
bounding box.
When a collision occurs, pushes v out in X and Z to clear the box and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_bbox_collide(Object *target, Object *obj, vec4d *v, float width, float height)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float w2;

    OBJ_get_rotated_bbox(bbox, target, &m);

    if (v->y - bbox[0].y > -0.01f || height + v->y < bbox[4].y) {
        return FALSE;
    }

    w2 = width * width;
    for (p0 = bbox, i = 0; i < 4; i++, p0++) {
        float d;
        float x;
        float z;
        float tx;
        float tz;
        float l;

        if (i <= 2) {
            p1 = p0 + 1;
        } else {
            p1 = bbox;
        }
        x = p1->x - p0->x;
        z = p1->z - p0->z;
        if (x == 0.0f && z == 0.0f) {
            continue;
        }
        if (-z * (obj->location.x - p0->x) + x * (obj->location.z - p0->z) < 0.0f) {
            continue;
        }

        tx = v->x - p0->x;
        tz = v->z - p0->z;
        l = x * x + z * z;
        d = x * tx + z * tz;
        if (d < 0.0f) {
        test_corner:    // our name
            if ((l = tx * tx + tz * tz) < w2) {
                d = width * FRSQRT(l) - 1.0f;
                v->x += tx * d;
                v->z += tz * d;
                return TRUE;
            }
        } else if (d > l) {
            tx = v->x - p1->x;
            tz = v->z - p1->z;
            goto test_corner;
        } else {
            vec2d t;

            t.x = -z;
            t.y = x;
            v2d_normalize(&t);
            if ((d = tx * t.x + tz * t.y) < width) {
                d = width - d;
                v->x += d * t.x;
                v->z += d * t.y;
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
OBJ_cylinder_collide

Tests whether the moving object in cp, with radius width and height height, collides with the cylindrical object p using its model radius.
When a collision occurs, pushes cp's destination out radially in X and Z, updates its movement vector, and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_cylinder_collide(WORLD *wp, Object *p, COLDETSrc *cp, float width, float height)
{
    Model *q;
    vec4d v;
    float d;

    if (cp->destination.y - (p->location.y + p->max.y) > -0.01f || height + cp->destination.y < p->location.y + p->min.y) {
        return FALSE;
    }

    q = wp->model->model[p->h.id];

    V3D_SUB(&v, &cp->destination, &p->location);
    v.y = 0.0f;
    if ((d = v3d_mag(&v)) < width + q->radius) {
        V3D_SCALE2(&v, (width + q->radius) / d);
        cp->destination.x = p->location.x + v.x;
        cp->destination.z = p->location.z + v.z;
        V3D_SUB(&cp->dvec, &cp->destination, &cp->location);
        return TRUE;
    }
    return FALSE;
}

/*
================
collision_with_plane

Tests whether any corner of the moving bounding box in cp crosses behind the polygon defined by vertices vp, index list ip (prefixed by vertex count),
and normal np. Pushes the horizontal movement vector out along the plane normal for each penetrating corner and returns TRUE if any corner collided,
or FALSE otherwise.
================
*/
BOOL collision_with_plane(COLDETSrc *cp, vec4d *vp, WORD *ip, vec4d *np)
{
    int i;
    int j;
    int m;
    int n;
    int num_indices;
    vec4d t;
    vec4d v;
    BOOL result;

    num_indices = *ip++;
    V3D_SUB(&v, &cp->r_location, &vp[*ip]);
    if (V3D_DOT(&v, np) < 0.0f) {
        return FALSE;
    }

    {
        int biggest;

        t.x = FABS(np->x);
        t.y = FABS(np->y);
        t.z = FABS(np->z);
        if (t.x > t.y) {
            biggest = t.x > t.z ? 0 : 2;
        } else {
            biggest = t.y > t.z ? 1 : 2;
        }
        if ((&np->x)[biggest] > 0.0f) {
            m = ij_table[biggest][0];
            n = ij_table[biggest][1];
        } else {
            m = ij_table[biggest][1];
            n = ij_table[biggest][0];
        }
    }

    result = FALSE;
    for (i = 0; i < 8; i++) {
        float d;
        float x;
        float y;
        vec4d *p0;
        vec4d *p1;

        V3D_ADD(&t, &cp->r_bbox[i], &cp->r_dvec);
        V3D_SUB(&v, &t, &vp[*ip]);
        if ((d = V3D_DOT(&v, np)) >= 0.0f) {
            continue;
        }

        x = (&t.x)[m];
        y = (&t.x)[n];
        p1 = &vp[*ip];
        for (j = 0; j < num_indices; j++) {
            float edge_x;
            float edge_y;
            float tx;
            float ty;

            p0 = p1;
            if (j == num_indices - 1) {
                p1 = &vp[*ip];
            } else {
                p1 = &vp[ip[j + 1]];
            }

            tx = (&p0->x)[m];
            ty = (&p0->x)[n];
            edge_x = (&p1->x)[m] - tx;
            edge_y = (&p1->x)[n] - ty;
            tx = x - tx;
            ty = y - ty;
            if (-tx * edge_y + ty * edge_x >= 0.0f) {
                break;
            }
        }

        if (j >= num_indices) {
            vec4d u;

            V3D_SET(&u, np->x, 0.0f, np->z);
            V3D_SCALE_ADD2(&cp->r_dvec, &u, -d);
            result = TRUE;
        }
    }
    return result;
}

/*
================
OBJ_plane_collide

Tests whether the moving bounding box in cp collides with any polygon of the plane object p, transforming into p's local space and back.
If any polygon collides, updates cp's destination and movement vector in world space and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_plane_collide(WORLD *wp, Object *p, COLDETSrc *cp)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int f;
    matrix m;
    Model *q;

    q = wp->model->model[p->h.id];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_location, &cp->location, 10);
    V3D_SUB(&cp->r_dvec, &cp->r_destination, &cp->r_location);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0, f = 0; i < r->num_faces; i++) {
        f |= collision_with_plane(cp, vp, pIdx, &np[i]);
        pIdx += *pIdx + 1;
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        V3D_ADD(&cp->r_destination, &cp->r_location, &cp->r_dvec);
        v3d_transform(&cp->destination, &cp->r_destination, &m);
        V3D_SUB(&cp->dvec, &cp->destination, &cp->location);
        return TRUE;
    }
    return FALSE;
}

/*
================
get_collision_minmax

Writes the world-space minimum and maximum bounds of obj, padded on every axis by dist, into minmax[0] and minmax[1]
================
*/
void get_collision_minmax(Object *obj, vec4d *minmax, float dist)
{
    V3D_SET(&minmax[0], obj->location.x + obj->min.x - dist, obj->location.y + obj->min.y - dist, obj->location.z + obj->min.z - dist);
    V3D_SET(&minmax[1], obj->location.x + obj->max.x + dist, obj->location.y + obj->max.y + dist, obj->location.z + obj->max.z + dist);
}

/*
================
FIG_test_npc_bounds

Checks a character of the given radius and height at position vp against every active NPC other than obj.
When their vertical spans overlap and their horizontal distance is less than the combined radii, pushes vp radially away from the NPC.
================
*/
void FIG_test_npc_bounds(WORLD *wp, Object *obj, vec4d *vp, float radius, float height)
{
    int i;
    Object *p;
    vec4d t;
    float d;
    float r;

    for (i = 0; i <= database.towndata.num_npcs; i++) {
        Actor *ap;

        p = npc[i];
        if (!p) {
            continue;
        }
        if (p == obj) {
            continue;
        }
        if (p->h.flags & 0x4000000) {
            continue;
        }

        ap = (Actor *) p->pUser;
        if (height + vp->y > p->location.y && vp->y < p->location.y + ap->height) {
            V3D_SUB(&t, vp, &p->location);
            t.y = 0.0f;
            d = v3d_mag(&t);

            r = radius + ap->radius;
            if (d < r) {
                float y = vp->y;

                V3D_SCALE_ADD(vp, &p->location, &t, r / d);
                vp->y = y;
            }
        }
    }
}

/*
================
OBJ_test_collision

Tests whether obj moving to vp collides with any nearby solid object, using plane, box or cylinder tests according to each object's flags.
On the first hit, stores the hit object in *target and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_test_collision(WORLD *wp, Object *obj, Object **target, vec4d *vp, float width)
{
    Object *p;
    vec4d minmax[2];
    matrix m;
    COLDETSrc cs;

    get_collision_minmax(obj, minmax, 1.5f);

    p = WORLD_get_contents(wp, &minmax[0], &minmax[1], 4);
    if (!p) {
        return FALSE;
    }

    cs.obj = obj;
    cs.location = obj->location;
    cs.destination = *vp;
    cs.obstacle = NULL;
    cs.when = 3.40282347e+38f;
    V3D_SUB(&cs.dvec, vp, &obj->location);
    OBJ_get_rotated_bbox(cs.bbox, obj, &m);

    while (p) {
        if (!(p->h.flags & 0x8)) {
            if (p->h.flags & 0x80) {
                if (OBJ_plane_collide(wp, p, &cs)) {
                    *target = p;
                    return TRUE;
                }
            } else {
                switch (p->h.flags & 0x3) {
                case 0:
                case 1:
                case 2:
                    if (OBJ_bbox_collide(p, obj, &cs.destination, width, width)) {
                        *target = p;
                        return TRUE;
                    }
                    break;
                case 3:
                    if (OBJ_cylinder_collide(wp, p, &cs, width, width)) {
                        *target = p;
                        return TRUE;
                    }
                    break;
                }
            }
        }
        p = (Object *) p->h.link2;
    }
    return FALSE;
}

/*
================
OBJ_in_cell

Returns TRUE if the point v lies within the rotated bounding box of p expanded horizontally by width, or FALSE otherwise
================
*/
BOOL OBJ_in_cell(Object *p, vec4d *v, float width)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float w2;

    OBJ_get_rotated_bbox(bbox, p, &m);

    if (v->y > bbox[0].y || v->y < bbox[4].y) {
        return FALSE;
    }

    w2 = width * width;
    for (p0 = bbox, i = 0; i < 4; i++, p0++) {
        float d;
        float x;
        float z;
        float tx;
        float tz;
        float l;

        if (i <= 2) {
            p1 = p0 + 1;
        } else {
            p1 = bbox;
        }
        x = p1->x - p0->x;
        z = p1->z - p0->z;
        tx = v->x - p0->x;
        tz = v->z - p0->z;
        l = x * x + z * z;
        d = x * tx + z * tz;
        if (d < 0.0f) {
            if (tx * tx + tz * tz > w2) {
                return FALSE;
            }
        } else if (d > l) {
            tx = v->x - p1->x;
            tz = v->z - p1->z;
            if (tx * tx + tz * tz > w2) {
                return FALSE;
            }
        } else {
            if (-z * tx + x * tz > FSQRT(l) * width) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
================
OBJ_point_in_box

Returns TRUE if p's location lies inside the vertical bounds and all plane faces of obj's model, or FALSE otherwise
================
*/
BOOL OBJ_point_in_box(WORLD *wp, Object *obj, Object *p)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    Model *q;
    matrix m;
    vec4d v;
    vec4d u;

    q = wp->model->model[obj->h.id];

    if (obj->max.y + obj->location.y < p->location.y || p->location.y < obj->min.y + obj->location.y) {
        return FALSE;
    }

    OBJ_world2local_matrix(&m, obj);
    v3d_transform(&v, &p->location, &m);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0; i < r->num_faces; i++) {
        V3D_SUB(&u, &v, &vp[pIdx[1]]);
        if (V3D_DOT(&u, &np[i]) < 0.0f) {
            return FALSE;
        }
        pIdx += *pIdx + 1;
    }
    return TRUE;
}

/*
================
OBJ_climb_point

Finds the climb target point vp on top of target up to dist horizontally from p, turning p's forward and right axes to face target.
Returns FALSE if target is behind p's forward axis, or TRUE after writing vp and updating p's orientation.
================
*/
BOOL OBJ_climb_point(Object *p, Object *target, vec4d *vp, float dist)
{
    float d;
    vec4d u;
    vec4d v;

    V3D_SET(&v, target->location.x, p->location.y, target->location.z);
    d = v3d_normalized_dir(&u, &p->location, &v);
    if (V3D_DOT(&u, &p->axis[2]) < 0.0f) {
        return FALSE;
    }

    if (d < dist) {
        *vp = target->location;
    } else {
        V3D_SCALE_ADD(vp, &p->location, &u, dist);
    }
    vp->y = target->max.y + target->location.y;

    p->axis[2] = u;
    V3D_CROSS(&p->axis[0], &p->axis[1], &p->axis[2]);
    return TRUE;
}

/*
================
BOX_find_near_edge

Finds an edge of target's rotated bounding box that faces obj horizontally while their vertical bounds overlap.
If one is found, writes the outward edge normal's heading angle to *angle and returns TRUE; otherwise returns FALSE.
================
*/
BOOL BOX_find_near_edge(Object *target, Object *obj, float *angle)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float l;
    float d;
    float dist;    // our name
    float px;
    float pz;

    OBJ_get_rotated_bbox(bbox, target, &m);
    dist = 3.40282347e+38f;    // nothing reads it

    if (obj->location.y + obj->min.y <= bbox[0].y && bbox[4].y <= obj->location.y + obj->max.y) {
        px = obj->location.x;
        pz = obj->location.z;
        for (p0 = &bbox[3], i = 0; i < 4; i++, p0 = p1) {
            float x;
            float z;

            p1 = &bbox[i];
            x = p1->x - p0->x;
            z = p1->z - p0->z;
            if (-z * (px - p0->x) + x * (pz - p0->z) < 0.0f) {
                continue;
            }
            l = x * x + z * z;
            d = x * (px - p0->x) + z * (pz - p0->z);
            if (d < 0.0f || d > l) {
                continue;
            }
            *angle = f_atan2(-z, x);
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
OBJ_align_push_direction

Rotates p around the Y axis to face a pushable side of target, snapping to the nearest box edge or 90-degree direction.
Returns TRUE if p is within target's vertical range and that direction is allowed, or FALSE otherwise.
================
*/
BOOL OBJ_align_push_direction(Object *p, Object *target)
{
    float angle;
    matrix m;

    if (target->location.y + target->min.y - 0.5f > p->location.y
            || target->location.y + target->max.y - 0.5f <= p->location.y) {
        return FALSE;
    }

    switch (target->h.flags & 0x3) {
    case 0:
        if (!BOX_find_near_edge(target, p, &angle)) {
            return FALSE;
        }
    set_angle:    // our name
        angle += 3.1415927f;

        if (target->h.type == OBJT_THING) {
            Thing *tp = (Thing *) target->pUser;

            if (tp->flags & 0xF0000) {
                float d = angle;

                if (d > 3.1415927f) {
                    d -= 6.2831855f;
                }
                if (tp->flags & 0x80000) {
                    if (FABS(d) < 0.7853982f) {
                        return FALSE;
                    }
                }
                if (tp->flags & 0x40000) {
                    if (FABS(d - 1.5707964f) < 0.7853982f) {
                        return FALSE;
                    }
                }
                if (tp->flags & 0x20000) {
                    if (FABS(d - 3.1415927f) < 0.7853982f) {
                        return FALSE;
                    }
                }
                if (tp->flags & 0x10000) {
                    if (FABS(d + 1.5707964f) < 0.7853982f) {
                        return FALSE;
                    }
                }
            }
        }

        m4_rotation_matrix_Y(&m, angle);
        // The three axes of p, 16 bytes at a time
        __asm__ __volatile__(
                "lq $8, 0(%1)\n"
                "lq $9, 0x10(%1)\n"
                "lq $10, 0x20(%1)\n"
                "sq $8, 0(%0)\n"
                "sq $9, 0x10(%0)\n"
                "sq $10, 0x20(%0)" : : "r"(p->axis), "r"(&m) : "$8", "$9", "$10");
        return TRUE;

    case 2:
    case 3:
        {
            int n;

            angle = f_atan2(p->location.x - target->location.x, p->location.z - target->location.z);
            n = (int) (angle / 0.7853982f);
            angle = (((n + 1) >> 1) & 3) * 3.1415927f * 0.5f;
            goto set_angle;
        }
    }
    return FALSE;
}

/*
================
line_bbox_intersection

Returns TRUE if the segment from p0 to p0 + delta crosses any face of target's local bounding box, or FALSE otherwise
================
*/
BOOL line_bbox_intersection(vec4d *p0, vec4d *delta, Object *target)
{
    float t;
    float r;

    if ((*(DWORD *) &delta->z & 0x7FFFFFFF) > 0x33D6BF95) {    // more than 0.0000001f, up or down
        r = 1.0f / delta->z;

        t = -(p0->z - target->max.z) * r;
        if (t > 0.0f && t < 1.0f) {
            float x;
            float y;

            x = p0->x + t * delta->x;
            y = p0->y + t * delta->y;
            if (x >= target->min.x && x <= target->max.x && y >= target->min.y && y <= target->max.y) {
                return TRUE;
            }
        }

        t = (-p0->z + target->min.z) * r;
        if (t > 0.0f && t < 1.0f) {
            float x;
            float y;

            x = p0->x + t * delta->x;
            y = p0->y + t * delta->y;
            if (x >= target->min.x && x <= target->max.x && y >= target->min.y && y <= target->max.y) {
                return TRUE;
            }
        }
    }

    if ((*(DWORD *) &delta->x & 0x7FFFFFFF) > 0x33D6BF95) {
        r = 1.0f / delta->x;

        t = -(p0->x - target->max.x) * r;
        if (t > 0.0f && t < 1.0f) {
            float y;
            float z;

            y = p0->y + t * delta->y;
            z = p0->z + t * delta->z;
            if (y >= target->min.y && y <= target->max.y && z >= target->min.z && z <= target->max.z) {
                return TRUE;
            }
        }

        t = (-p0->x + target->min.x) * r;
        if (t > 0.0f && t < 1.0f) {
            float y;
            float z;

            y = p0->y + t * delta->y;
            z = p0->z + t * delta->z;
            if (y >= target->min.y && y <= target->max.y && z >= target->min.z && z <= target->max.z) {
                return TRUE;
            }
        }
    }

    if ((*(DWORD *) &delta->y & 0x7FFFFFFF) > 0x33D6BF95) {
        r = 1.0f / delta->y;

        t = -(p0->y - target->max.y) * r;
        if (t > 0.0f && t < 1.0f) {
            float z;
            float x;

            z = p0->z + t * delta->z;
            x = p0->x + t * delta->x;
            if (z >= target->min.z && z <= target->max.z && x >= target->min.x && x <= target->max.x) {
                return TRUE;
            }
        }

        t = (-p0->y + target->min.y) * r;
        if (t > 0.0f && t < 1.0f) {
            float z;
            float x;

            z = p0->z + t * delta->z;
            x = p0->x + t * delta->x;
            if (z >= target->min.z && z <= target->max.z && x >= target->min.x && x <= target->max.x) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
OBJ_predict_collision_box_box

Returns TRUE if the moving box in cp will intersect target's rotated bounding box along its movement vector, or FALSE otherwise
================
*/
BOOL OBJ_predict_collision_box_box(Object *target, COLDETSrc *cp)
{
    vec4d bbox[8];
    matrix m;
    vec4d t;
    vec4d v;
    int i;

    OBJ_world2local_matrix(&m, target);
    v3d_rotate(&v, &cp->dvec, &m);
    v3d_transform(&t, &cp->w_center, &m);

    if (line_bbox_intersection(&t, &v, target)) {
        return TRUE;
    }

    m4_transform_vector(&m, bbox, cp->bbox, 8);

    for (i = 0; i < 8; i++) {
        if (line_bbox_intersection(&bbox[i], &v, target)) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
collision_ray_with_plane

Returns TRUE if the segment from pos to pos + dir intersects the polygon given by ip, vp and np, or FALSE otherwise
================
*/
BOOL collision_ray_with_plane(vec4d *pos, vec4d *dir, WORD *ip, vec4d *vp, vec4d *np)
{
    int i;
    int m;
    int n;
    int num_indices;
    float t;
    vec4d v;
    vec4d *p0;
    vec4d *p1;

    num_indices = *ip++;
    t = V3D_DOT(dir, np);
    if ((*(DWORD *) &t & 0x7FFFFFFF) < 0x33D6BF95) {    // less than 0.0000001f, up or down
        return FALSE;
    }

    V3D_SUB(&v, pos, &vp[*ip]);
    t = -V3D_DOT(&v, np) / t;
    if (t > 0.0f && t < 1.0f) {
        int biggest;
        float x;
        float y;

        v.x = FABS(np->x);
        v.y = FABS(np->y);
        v.z = FABS(np->z);
        if (v.x > v.y) {
            biggest = v.x > v.z ? 0 : 2;
        } else {
            biggest = v.y > v.z ? 1 : 2;
        }
        if ((&np->x)[biggest] > 0.0f) {
            m = ij_table[biggest][0];
            n = ij_table[biggest][1];
        } else {
            m = ij_table[biggest][1];
            n = ij_table[biggest][0];
        }

        V3D_SCALE_ADD(&v, pos, dir, t);
        x = (&v.x)[m];
        y = (&v.x)[n];
        p1 = &vp[ip[num_indices - 1]];

        for (i = 0; i < num_indices; i++) {
            float edge_x;
            float edge_y;
            float tx;
            float ty;

            p0 = p1;
            p1 = &vp[ip[i]];
            tx = (&p0->x)[m];
            ty = (&p0->x)[n];
            edge_x = (&p1->x)[m] - tx;
            edge_y = (&p1->x)[n] - ty;
            tx = x - tx;
            ty = y - ty;
            if (-tx * edge_y + ty * edge_x >= 0.0f) {
                break;
            }
        }
        if (i >= num_indices) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
OBJ_predict_collision_box_plane

Returns TRUE if any corner of the moving box in cp will intersect a polygon face of target along its movement vector, or FALSE otherwise
================
*/
BOOL OBJ_predict_collision_box_plane(Object *target, COLDETSrc *cp)
{
    vec4d bbox[8];
    matrix m;
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int j;
    Model *q;

    q = pWorld->model->model[target->h.id];

    OBJ_world2local_matrix(&m, target);
    m4_transform_vector(&m, bbox, cp->bbox, 8);
    v3d_rotate(&cp->r_dvec, &cp->dvec, &m);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0; i < r->num_faces; i++) {
        for (j = 0; j < 8; j++) {
            if (collision_ray_with_plane(&bbox[j], &cp->r_dvec, pIdx, vp, &np[i])) {
                return TRUE;
            }
        }
        pIdx += *pIdx + 1;
    }
    return FALSE;
}

/*
================
OBJ_predict_collision_box_cylinder

Always returns FALSE
================
*/
BOOL OBJ_predict_collision_box_cylinder(Object *target, COLDETSrc *cp)
{
    return FALSE;
}

/*
================
OBJ_predict_collision_cylinder_box

Always returns FALSE
================
*/
BOOL OBJ_predict_collision_cylinder_box(Object *target, COLDETSrc *cp)
{
    return FALSE;
}

/*
================
OBJ_predict_collision_cylinder_plane

Always returns FALSE
================
*/
BOOL OBJ_predict_collision_cylinder_plane(Object *target, COLDETSrc *cp)
{
    return FALSE;
}

/*
================
OBJ_predict_collision_cylinder_cylinder

Always returns FALSE
================
*/
BOOL OBJ_predict_collision_cylinder_cylinder(Object *target, COLDETSrc *cp)
{
    return FALSE;
}

static BOOL (*predict_func[])() = {
    OBJ_predict_collision_box_box, OBJ_predict_collision_box_plane, OBJ_predict_collision_box_cylinder,
    OBJ_predict_collision_box_cylinder, OBJ_predict_collision_box_box, OBJ_predict_collision_box_plane,
    OBJ_predict_collision_box_cylinder, OBJ_predict_collision_box_cylinder, OBJ_predict_collision_cylinder_box,
    OBJ_predict_collision_cylinder_plane, OBJ_predict_collision_cylinder_cylinder,
    OBJ_predict_collision_cylinder_cylinder, OBJ_predict_collision_cylinder_box,
    OBJ_predict_collision_cylinder_plane, OBJ_predict_collision_cylinder_cylinder,
    OBJ_predict_collision_cylinder_cylinder
};

/*
================
PredictCollision

Predicts whether moving obj by dir will collide with any nearby solid object.
Tests each candidate with the pair handler in predict_func and returns TRUE on the first hit, or FALSE otherwise.
================
*/
BOOL PredictCollision(Object *obj, vec4d *dir)
{
    vec4d minmax[2];
    Object *p;
    int t;
    int type;
    COLDETSrc cs;
    matrix m;

    type = (obj->h.flags & 0x3) << 2;

    get_collision_minmax(obj, minmax, 2.0f);

    p = WORLD_get_contents(pWorld, &minmax[0], &minmax[1], 4);
    if (!p) {
        return FALSE;
    }

    cs.obj = obj;
    cs.location = obj->location;
    V3D_ADD(&cs.destination, &obj->location, dir);
    cs.dvec = *dir;
    OBJ_get_rotated_bbox(cs.bbox, obj, &m);

    cs.w_center.x = (obj->min.x + obj->max.x) * 0.5f + obj->location.x;
    cs.w_center.y = (obj->min.y + obj->max.y) * 0.5f + obj->location.y;
    cs.w_center.z = (obj->min.z + obj->max.z) * 0.5f + obj->location.z;

    // The box around the corners.
    // BUG: it takes destination and the first seven corners instead of the eight corners of bbox
    __asm__ __volatile__(
            "lqc2 vf1, 0x40(%0)\n"
            "lqc2 vf2, 0x50(%0)\n"
            "lqc2 vf3, 0x60(%0)\n"
            "lqc2 vf4, 0x70(%0)\n"
            "lqc2 vf5, 0x80(%0)\n"
            "lqc2 vf6, 0x90(%0)\n"
            "lqc2 vf7, 0xa0(%0)\n"
            "lqc2 vf8, 0xb0(%0)\n"
            "vmax.xyz vf9, vf1, vf2\n"
            "vmini.xyz vf1, vf1, vf2\n"
            "vmini.xyz vf2, vf3, vf4\n"
            "vmax.xyz vf3, vf3, vf4\n"
            "vmini.xyz vf4, vf5, vf6\n"
            "vmax.xyz vf5, vf5, vf6\n"
            "vmini.xyz vf6, vf7, vf8\n"
            "vmax.xyz vf7, vf7, vf8\n"
            "vmini.xyz vf1, vf1, vf2\n"
            "vmax.xyz vf9, vf9, vf3\n"
            "vmini.xyz vf4, vf4, vf6\n"
            "vmax.xyz vf5, vf5, vf7\n"
            "vmini.xyz vf1, vf1, vf4\n"
            "vmax.xyz vf9, vf9, vf5\n"
            "sqc2 vf1, 0x190(%0)\n"
            "sqc2 vf9, 0x1a0(%0)"
            : : "r"(&cs));

    minmax[0] = cs.w_min;
    minmax[1] = cs.w_max;

    {
        float d;

        if ((d = cs.dvec.x) > 0.0f) {
            minmax[1].x += d;
        } else {
            minmax[0].x += d;
        }
        if ((d = cs.dvec.y) > 0.0f) {
            minmax[1].y += d;
        } else {
            minmax[0].y += d;
        }
        if ((d = cs.dvec.z) > 0.0f) {
            minmax[1].z += d;
        } else {
            minmax[0].z += d;
        }
    }

    for (; p; p = (Object *) p->h.link2) {
        if (p != obj) {
            if (!(p->h.flags & 0x8)) {
                if (p->h.flags & 0x80) {
                    t = 1;
                } else {
                    t = p->h.flags & 0x3;
                    if (t == 1) {
                        t = 0;
                    }
                }

                if (!((p->h.flags | obj->h.flags) & 0x1000000)) {
                    if (p->location.x + p->min.x > minmax[1].x || p->location.x + p->max.x < minmax[0].x) {
                        continue;
                    }
                    if (p->location.y + p->min.y > minmax[1].y || p->location.y + p->max.y < minmax[0].y) {
                        continue;
                    }
                    if (p->location.z + p->min.z > minmax[1].z || p->location.z + p->max.z < minmax[0].z) {
                        continue;
                    }
                }
                if (predict_func[type + t](p, &cs)) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

/*
================
OBJ_bbox_collide2

Tests whether an object moving from obj's location to v, with radius width and height height,
collides horizontally with target's rotated bounding box.
When a collision occurs, writes the fractional contact time to *when, pushes v out in X and Z,
and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_bbox_collide2(Object *target, Object *obj, vec4d *v, float width, float height, float *when)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float w2;

    OBJ_get_rotated_bbox(bbox, target, &m);

    if (v->y + 0.01f > bbox[0].y || height + v->y < bbox[4].y) {
        return FALSE;
    }

    w2 = width * width;
    for (p0 = bbox, i = 0; i < 4; i++, p0++) {
        float d;
        float x;
        float z;
        float tx;
        float tz;
        float l;

        if (i <= 2) {
            p1 = p0 + 1;
        } else {
            p1 = bbox;
        }
        x = p1->x - p0->x;
        z = p1->z - p0->z;
        if (x == 0.0f && z == 0.0f) {
            continue;
        }
        if (-z * (obj->location.x - p0->x) + x * (obj->location.z - p0->z) < 0.0f) {
            continue;
        }

        tx = v->x - p0->x;
        tz = v->z - p0->z;
        l = x * x + z * z;
        d = x * tx + z * tz;
        if (d < 0.0f) {
        test_corner:    // our name
            if ((l = tx * tx + tz * tz) < w2) {
                float nx;
                float nz;
                float a;
                float b;
                float rl;    // our name

                rl = FRSQRT(x * x + z * z);
                nx = -z * rl;
                nz = x * rl;
                a = nx * (obj->location.x - p0->x) + nz * (obj->location.z - p0->z);
                b = nx * tx + nz * tz;
                *when = (a - width) / (a - b);

                d = width * FRSQRT(l) - 1.0f;
                v->x += tx * d;
                v->z += tz * d;
                return TRUE;
            }
        } else if (d > l) {
            tx = v->x - p1->x;
            tz = v->z - p1->z;
            goto test_corner;
        } else {
            float nx;
            float nz;
            float a;

            l = FRSQRT(l);
            nx = -z * l;
            nz = x * l;
            if ((d = nx * tx + nz * tz) < width) {
                a = nx * (obj->location.x - p0->x) + nz * (obj->location.z - p0->z);
                *when = (a - width) / (a - d);
                d = width - d;
                v->x += nx * d;
                v->z += nz * d;
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
OBJ_cylinder_collide2

Tests whether the moving object in cp, with radius width and height height, collides with the cylindrical object p.
If climb is set and p is climbable within step height, raises cp's destination onto p and returns FALSE; otherwise records the earliest hit in cp and
returns TRUE when it beats cp's current time, or FALSE.
================
*/
BOOL OBJ_cylinder_collide2(WORLD *wp, Object *p, COLDETSrc *cp, float width, float height, BOOL climb)
{
    Model *q;
    vec4d v;
    float d;

    if (cp->destination.y + 0.01f > p->location.y + p->max.y || height + cp->destination.y < p->location.y + p->min.y) {
        return FALSE;
    }

    q = wp->model->model[p->h.id];

    V3D_SUB(&v, &cp->destination, &p->location);
    v.y = 0.0f;
    if ((d = v3d_mag(&v)) < width + q->radius) {
        vec4d s;
        vec4d t;
        vec4d r;
        float c;
        float e;
        float l;
        float k;    // our name

        if (climb && (p->h.flags & 0x100)) {
            float dy = p->location.y + p->max.y - cp->destination.y;

            if (dy < 0.4f) {
                cp->destination.y += dy;
                V3D_SUB(&cp->dvec, &cp->destination, &cp->obj->location);
                return FALSE;
            }
        }

        V3D_SUB(&t, &p->location, &cp->location);
        t.y = 0.0f;
        r = cp->dvec;
        r.y = 0.0f;
        l = v3d_normalize(&r);
        c = V3D_DOT(&t, &r);
        V3D_SCALE(&s, &r, c);
        c = v3d_dist(&t, &s);
        V3D_SUB(&s, &p->location, &cp->destination);
        s.y = 0.0f;
        k = V3D_DOT(&s, &r);
        e = (FSQRT((width + q->radius) * (width + q->radius) - c * c) - k) / l;

        if (e < cp->when) {
            cp->when = e;
            cp->obstacle = p;
            V3D_SCALE2(&v, (width + q->radius) / d);
            cp->m_destination.x = p->location.x + v.x;
            cp->m_destination.y = cp->destination.y;
            cp->m_destination.z = p->location.z + v.z;
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
collision_with_plane2

Tests whether a vertical segment of radius width at cp's local destination hits the polygon given by vp, ip and np.
If the contact is earlier than cp's current hit time, updates cp's hit time and local push-out vector and returns TRUE; otherwise returns FALSE.
================
*/
BOOL collision_with_plane2(COLDETSrc *cp, vec4d *vp, WORD *ip, vec4d *np, float width)
{
    int i;
    int j;
    int k;
    int m;
    int n;
    int num_indices;
    vec4d t;
    vec4d v[2];
    float d[2];
    float l;

    num_indices = *ip++;
    V3D_SUB(&t, &cp->r_location, &vp[*ip]);
    if ((l = V3D_DOT(&t, np)) < 0.0f) {
        return FALSE;
    }

    V3D_SUB(&v[0], &cp->r_destination, &vp[*ip]);
    V3D_SCALE_ADD(&v[1], &v[0], &orth_axis[1], 1.53f);

    d[0] = V3D_DOT(&v[0], np);
    d[1] = V3D_DOT(&v[1], np);

    k = (d[0] < width ? 1 : 0) | (d[1] < width ? 2 : 0);
    if (k) {
        int biggest;
        float w_sq;

        w_sq = width * width;

        t.x = FABS(np->x);
        t.y = FABS(np->y);
        t.z = FABS(np->z);
        if (t.x > t.y) {
            biggest = t.x > t.z ? 0 : 2;
        } else {
            biggest = t.y > t.z ? 1 : 2;
        }
        if ((&np->x)[biggest] > 0.0f) {
            m = ij_table[biggest][0];
            n = ij_table[biggest][1];
        } else {
            m = ij_table[biggest][1];
            n = ij_table[biggest][0];
        }

        v[0] = cp->r_destination;
        V3D_SCALE_ADD(&v[1], &v[0], &orth_axis[1], 1.53f);

        for (i = 0; i < 2; i++) {
            float x;
            float y;
            vec4d *p0;
            vec4d *p1;

            if (!((k >> i) & 1)) {
                continue;
            }

            x = (&v[i].x)[m];
            y = (&v[i].x)[n];
            p1 = &vp[ip[num_indices - 1]];

            for (j = 0; j < num_indices; j++) {
                float d;
                float edge_x;
                float edge_y;
                float tx;
                float ty;

                p0 = p1;
                p1 = &vp[ip[j]];

                tx = (&p0->x)[m];
                ty = (&p0->x)[n];
                edge_x = (&p1->x)[m] - tx;
                edge_y = (&p1->x)[n] - ty;
                tx = x - tx;
                ty = y - ty;

                d = -tx * edge_y + ty * edge_x;
                if (d > 0.0f) {
                    if (biggest != 1) {
                        if (m == 1) {
                            if (FABS(edge_x) > FABS(edge_y)) {
                                float k = edge_x * edge_x + edge_y * edge_y;

                                if (d * d < w_sq * k) {
                                    continue;
                                }
                            }
                        } else if (n == 1) {
                            if (FABS(edge_y) > FABS(edge_x)) {
                                float k = edge_x * edge_x + edge_y * edge_y;

                                if (d * d < w_sq * k) {
                                    continue;
                                }
                            }
                        }
                    }
                    k &= ~(1 << i);
                    break;
                }
            }
        }

        if (k) {
            float t;

            if (k == 3) {
                k = d[0] < d[1] ? 0 : 1;
            } else {
                k--;
            }

            t = (l - width) / (l - d[k]);
            if (t < cp->when) {
                vec4d u;

                cp->when = t;
                V3D_SET(&u, np->x, 0.0f, np->z);
                V3D_SCALE(&cp->r_dvec, &u, width - d[k]);
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
OBJ_plane_collide2

Tests whether the moving object in cp, with radius width, collides with any polygon of the plane object p.
When any face produces an earlier hit, records p as cp's obstacle, writes the resolved destination in world space to cp,
and returns TRUE; otherwise returns FALSE.
================
*/
BOOL OBJ_plane_collide2(WORLD *wp, Object *p, COLDETSrc *cp, float width)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int f;
    matrix m;
    Model *q;

    q = wp->model->model[p->h.id];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_location, &cp->location, 10);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0, f = 0; i < r->num_faces; i++) {
        if (collision_with_plane2(cp, vp, pIdx, &np[i], width)) {
            f = 1;
            cp->obstacle = p;
        }
        pIdx += *pIdx + 1;
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        V3D_ADD2(&cp->r_destination, &cp->r_dvec);
        v3d_transform(&cp->m_destination, &cp->r_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
FIG_test_collision

Resolves collisions for a figure of radius width and height height moving from obj's location to *vp against nearby solid objects,
repeating until no new obstacle is hit.
Triggers any collision script on each hit obstacle, updates *vp to the resolved position,
and returns TRUE if at least one collision occurred or FALSE otherwise.
================
*/
BOOL FIG_test_collision(WORLD *wp, Object *obj, vec4d *vp, float width, float height, BOOL climb)
{
    Object *p;
    Object *obstacles;
    vec4d minmax[2];
    matrix m;
    COLDETSrc cs;
    BOOL result = FALSE;

    get_collision_minmax(obj, minmax, 2.0f);

    obstacles = WORLD_get_contents(wp, &minmax[0], &minmax[1], 0x104);
    if (!obstacles) {
        return FALSE;
    }

    OBJ_get_rotated_bbox(cs.bbox, obj, &m);

    cs.obj = obj;
    cs.location = obj->location;

    do {
        cs.destination = *vp;
        cs.obstacle = NULL;
        cs.when = 3.40282347e+38f;
        V3D_SUB(&cs.dvec, vp, &obj->location);

        for (p = obstacles; p; p = (Object *) p->h.link2) {
            if (p->h.flags & 0x200008) {
                continue;
            }
            if (p->h.flags & 0x80) {
                OBJ_plane_collide2(wp, p, &cs, width);
            } else {
                switch (p->h.flags & 0x3) {
                case 0:
                case 1:
                case 2:
                    {
                        vec4d dest = cs.destination;
                        float t;

                        if (OBJ_bbox_collide2(p, obj, &dest, width, height, &t)) {
                            if (climb && (p->h.flags & 0x100)) {
                                float dy = p->location.y + p->max.y - cs.destination.y;

                                if (dy < 0.4f) {
                                    cs.destination.y += dy;
                                    V3D_SUB(&cs.dvec, &cs.destination, &obj->location);
                                    break;
                                }
                            }
                            if (t < cs.when) {
                                cs.when = t;
                                cs.m_destination = dest;
                                cs.obstacle = p;
                            }
                        }
                    }
                    break;
                case 3:
                    OBJ_cylinder_collide2(wp, p, &cs, width, height, climb);
                    break;
                }
            }
        }

        if (cs.when < 3.40282347e+38f) {
            p = cs.obstacle;
            if ((p->h.flags & 0x20800000) == 0x20800000) {
                SCR_init_script(wp->script, p->h.script, (int) p, 3);
            }
            p->h.flags |= 0x200000;
            *vp = cs.m_destination;
            result = TRUE;
        }
    } while (cs.obstacle);

    return result;
}

/*
================
test_point_in_plane

Returns TRUE if the point p lies inside the polygon of num_indices vertices given by ip, vp and normal np
when projected onto its dominant plane, or FALSE otherwise
================
*/
BOOL test_point_in_plane(vec4d *p, vec4d *np, int num_indices, WORD *ip, vec4d *vp)
{
    vec4d t;
    vec4d *p0;
    vec4d *p1;
    int j;
    int m;
    int n;
    int biggest;
    float x;
    float y;

    t.x = FABS(np->x);
    t.y = FABS(np->y);
    t.z = FABS(np->z);
    if (t.x > t.y) {
        biggest = t.x > t.z ? 0 : 2;
    } else {
        biggest = t.y > t.z ? 1 : 2;
    }
    if ((&np->x)[biggest] > 0.0f) {
        m = ij_table[biggest][0];
        n = ij_table[biggest][1];
    } else {
        m = ij_table[biggest][1];
        n = ij_table[biggest][0];
    }

    x = (&p->x)[m];
    y = (&p->x)[n];
    p1 = &vp[ip[num_indices - 1]];

    for (j = 0; j < num_indices; j++) {
        float edge_x;
        float edge_y;
        float tx;
        float ty;

        p0 = p1;
        p1 = &vp[ip[j]];

        tx = (&p0->x)[m];
        ty = (&p0->x)[n];
        edge_x = (&p1->x)[m] - tx;
        edge_y = (&p1->x)[n] - ty;
        tx = x - tx;
        ty = y - ty;

        if (-tx * edge_y + ty * edge_x > 0.0f) {
            return FALSE;
        }
    }
    return TRUE;
}

/*
================
collision_with_plane3

Tests whether the camera destination in cp comes within width of the polygon given by vp, ip and np while its target lies in front of the plane.
When the contact is earlier than cp->when, updates cp->when and the local push-out vector cp->r_dvec and returns TRUE; otherwise returns FALSE.
================
*/
BOOL collision_with_plane3(COLDETSrc *cp, vec4d *vp, WORD *ip, vec4d *np, float width)
{
    int num_indices;
    vec4d u;
    vec4d v;
    vec4d *p0;
    float l;
    float t;
    float d;    // our name

    num_indices = *ip++;
    p0 = &vp[*ip];

    V3D_SUB(&u, &cp->r_target, p0);
    if ((l = V3D_DOT(&u, np)) < 0.0f) {
        return FALSE;
    }

    V3D_SUB(&v, &cp->r_destination, p0);
    d = V3D_DOT(&v, np);
    if (d < width) {
        if (test_point_in_plane(&cp->r_destination, np, num_indices, ip, vp)) {
            V3D_SUB(&v, &cp->r_location, p0);
            l = V3D_DOT(&v, np);

            t = (l - width) / (l - d);
            if (t < cp->when) {
                cp->when = t;
                V3D_SCALE(&cp->r_dvec, np, width - d);
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
CAM_plane_collide

Tests whether the camera movement in cp, with margin width, collides with any polygon of the plane object p.
When any face hits earlier than cp->when, transforms the resolved position back to world space in cp->m_destination and returns TRUE;
otherwise returns FALSE.
================
*/
BOOL CAM_plane_collide(WORLD *wp, Object *p, COLDETSrc *cp, float width)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int f;
    matrix m;
    Model *q;

    q = wp->model->model[p->h.id];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 3);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0, f = 0; i < r->num_faces; i++) {
        if (collision_with_plane3(cp, vp, pIdx, &np[i], width)) {
            f = 1;
        }
        pIdx += *pIdx + 1;
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        V3D_ADD2(&cp->r_destination, &cp->r_dvec);
        v3d_transform(&cp->m_destination, &cp->r_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
line_point_distance

Returns the perpendicular distance from point c to the line passing through a and b
================
*/
float line_point_distance(vec4d *a, vec4d *b, vec4d *c)
{
    vec4d ac;
    vec4d ab;
    vec4d ap;
    float d;    // our name

    V3D_SUB(&ac, c, a);
    V3D_SUB(&ab, b, a);
    d = V3D_MAG_SQUARED(&ab);
    V3D_SCALE(&ap, &ab, V3D_DOT(&ac, &ab) / d);
    return v3d_dist(&ac, &ap);
}

static PLANE box_plane_eq[6] = {
    { { -1.0f, 0.0f, 0.0f }, 0.0f },
    { { 1.0f, 0.0f, 0.0f }, 0.0f },
    { { 0.0f, -1.0f, 0.0f }, 0.0f },
    { { 0.0f, 1.0f, 0.0f }, 0.0f },
    { { 0.0f, 0.0f, -1.0f }, 0.0f },
    { { 0.0f, 0.0f, 1.0f }, 0.0f }
};

static WORD bbox_id[6][4] = {
    { 0, 3, 7, 4 },
    { 2, 1, 5, 6 },
    { 7, 6, 5, 4 },
    { 0, 1, 2, 3 },
    { 3, 2, 6, 7 },
    { 1, 0, 4, 5 }
};

static BYTE bbox_edge_id[6][4] = {
    { 3, 7, 11, 4 },
    { 1, 5, 9, 6 },
    { 10, 9, 8, 11 },
    { 0, 1, 2, 3 },
    { 2, 6, 10, 7 },
    { 0, 4, 8, 5 }
};

static BYTE edge_plane_tab[12][2] = {
    { 3, 5 },
    { 3, 1 },
    { 3, 4 },
    { 3 },
    { 0, 5 },
    { 5, 1 },
    { 1, 4 },
    { 4 },
    { 5, 2 },
    { 1, 2 },
    { 4, 2 },
    { 0, 2 }
};

static BYTE bbox_edge_pnt[12][2] = {
    { 0, 1 },
    { 1, 2 },
    { 2, 3 },
    { 3 },
    { 0, 4 },
    { 1, 5 },
    { 2, 6 },
    { 3, 7 },
    { 4, 5 },
    { 5, 6 },
    { 6, 7 },
    { 7, 4 }
};

/*
================
find_line_bbox_intersection

Finds the nearest front-facing face of the local bounding box bbox intersected by the segment from p0 to p1,
using the plane equations in box_plane_eq.
Writes the hit point to *pnt and returns the face index 0 to 5, or returns -1 if no face is intersected.
================
*/
int find_line_bbox_intersection(vec4d *p0, vec4d *p1, vec4d *bbox, vec4d *pnt)
{
    float dist;
    int i;
    int id;
    vec4d dir;
    vec4d v;

    dist = 3.40282347e+38f;
    id = -1;

    V3D_SUB(&dir, p1, p0);

    for (i = 0; i < 6; i++) {
        float denominator;
        float t;
        float numerator;    // our name

        numerator = V3D_DOT(&dir, &(box_plane_eq + i)->n);
        if (FABS(numerator) < 0.0000001f) {
            continue;
        }
        if (numerator > 0.0f) {
            continue;
        }

        denominator = -V3D_DOT(p0, &(box_plane_eq + i)->n) - (box_plane_eq + i)->d;
        t = denominator / numerator;
        if (t <= 0.0f || t >= 1.0f) {
            continue;
        }

        V3D_SCALE_ADD(&v, p0, &dir, t);
        if (test_point_in_plane(&v, (vec4d *) &(box_plane_eq + i)->n, 4, bbox_id[i], bbox)) {
            float d = v3d_dist_squared(&v, p0);

            if (d < dist) {
                dist = d;
                id = i;
                *pnt = v;
            }
        }
    }
    return id;
}

/*
================
CAM_bbox_collide

Tests whether the camera path in cp comes within 2 * w of the rotated bounding box of p and crosses one of its faces from target to destination.
When a hit occurs, pushes the destination out along the hit face normal, writes the world-space result to cp->m_destination,
and returns TRUE; otherwise returns FALSE.
================
*/
BOOL CAM_bbox_collide(Object *p, COLDETSrc *cp, float w)
{
    matrix m;
    float d;
    float t;
    int f;
    vec4d v;
    vec4d bbox[8];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 3);

    d = 0.0f;
    if ((t = cp->r_destination.x - p->min.x) < 0.0f || (t = cp->r_destination.x - p->max.x) > 0.0f) {
        d += t * t;
    }
    if ((t = cp->r_destination.y - p->min.y) < 0.0f || (t = cp->r_destination.y - p->max.y) > 0.0f) {
        d += t * t;
    }
    if ((t = cp->r_destination.z - p->min.z) < 0.0f || (t = cp->r_destination.z - p->max.z) > 0.0f) {
        d += t * t;
    }
    if (d >= w * w * 4.0f) {
        return FALSE;
    }

    V3D_SUB(&cp->r_dvec, &cp->r_destination, &cp->r_target);

    box_plane_eq[0].d = p->min.x;
    box_plane_eq[1].d = -p->max.x;
    box_plane_eq[2].d = p->min.y;
    box_plane_eq[3].d = -p->max.y;
    box_plane_eq[4].d = p->min.z;
    box_plane_eq[5].d = -p->max.z;

    f = 0;

    {
        int id;
        vec4d pnt;

        V3D_SET(&bbox[0], p->min.x, p->max.y, p->max.z);
        V3D_SET(&bbox[1], p->max.x, p->max.y, p->max.z);
        V3D_SET(&bbox[2], p->max.x, p->max.y, p->min.z);
        V3D_SET(&bbox[3], p->min.x, p->max.y, p->min.z);
        V3D_SET(&bbox[4], p->min.x, p->min.y, p->max.z);
        V3D_SET(&bbox[5], p->max.x, p->min.y, p->max.z);
        V3D_SET(&bbox[6], p->max.x, p->min.y, p->min.z);
        V3D_SET(&bbox[7], p->min.x, p->min.y, p->min.z);

        id = find_line_bbox_intersection(&cp->r_target, &cp->r_destination, bbox, &pnt);
        if (id >= 0) {
            v3d_dist(&cp->r_destination, &cp->r_target);    // nothing uses the result
            V3D_SUB(&v, &cp->r_destination, &pnt);
            d = V3D_DOT(&v, &box_plane_eq[id].n);
            if (d < 0.0f) {
                V3D_SCALE(&cp->r_dvec, &box_plane_eq[id].n, -d);
                cp->when = 0.0f;
                f = 1 << id;
            }
        }
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        V3D_ADD(&cp->m_destination, &cp->r_destination, &cp->r_dvec);
        v3d_transform(&cp->m_destination, &cp->m_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
CAM_cylinder_collide

Tests whether the camera movement in cp, with margin w, hits the cylindrical object p using its vertical bounds and radius p->max.w.
When the contact is earlier than cp->when, updates cp->when, slides the destination out along the contact normal in world space to cp->m_destination,
and returns TRUE; otherwise returns FALSE.
================
*/
BOOL CAM_cylinder_collide(Object *p, COLDETSrc *cp, float w)
{
    matrix m;
    float d;
    float t;
    vec4d s;
    vec4d u;
    vec4d v;

    if (cp->destination.y - w > p->location.y + p->max.y || w + cp->destination.y < p->location.y + p->min.y) {
        return FALSE;
    }

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 3);

    V3D_SET(&v, cp->r_destination.x, 0.0f, cp->r_destination.z);
    if (v3d_mag(&v) < w + p->max.w) {
        float c;
        float f;
        float a;    // our name
        float b;    // our name

        V3D_SET(&u, cp->r_location.x, 0.0f, cp->r_location.z);
        V3D_SUB(&s, &v, &u);
        c = v3d_normalize(&s);
        a = V3D_MAG_SQUARED(&u);
        d = -V3D_DOT(&s, &u);

        t = w + p->max.w;
        b = FSQRT(t * t - a + d * d);
        f = d - b;

        t = f / c;
        if (t < cp->when) {
            cp->when = t;

            V3D_SCALE_ADD(&u, &cp->r_location, &s, f);
            V3D_SET(&v, -u.x, 0.0f, -u.z);
            v3d_normalize(&v);

            V3D_SCALE2(&s, c - f);
            d = V3D_DOT(&v, &s);
            V3D_SCALE_ADD(&cp->m_destination, &cp->r_destination, &v, -d);

            OBJ_local2world_matrix(&m, p);
            v3d_transform(&cp->m_destination, &cp->m_destination, &m);
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
CAM_test_collision

Resolves collisions for the camera cp moving by *velocity with margin width relative to target_pos against nearby solid objects,
repeating until no new obstacle is hit.
Marks each hit obstacle with flag 0x200000, updates *velocity to the resolved offset, and returns TRUE if any collision occurred or FALSE otherwise.
================
*/
BOOL CAM_test_collision(WORLD *wp, Camera *cp, vec4d *target_pos, vec4d *velocity, float width)
{
    Object *p;
    Object *obstacles;
    vec4d minmax[2];
    COLDETSrc cs;
    BOOL result = FALSE;

    // Builds the search box spanning cp->location padded by 2 and target_pos padded by 1
    __asm__ __volatile__(
            "vadd.xyzw vf6, vf0, vf0\n"
            "lqc2 vf1, 0x20(%1)\n"
            "lqc2 vf2, 0(%2)\n"
            "vaddw.xyz vf3, vf1, vf6w\n"
            "vsubw.xyz vf1, vf1, vf6w\n"
            "vsubw.xyz vf4, vf2, vf0w\n"
            "vaddw.xyz vf2, vf2, vf0w\n"
            "vsub.w vf1, vf0, vf0\n"
            "vsub.w vf2, vf0, vf0\n"
            "vmini.xyz vf1, vf1, vf4\n"
            "vmax.xyz vf2, vf2, vf3\n"
            "sqc2 vf1, 0(%0)\n"
            "sqc2 vf2, 0x10(%0)"
            : : "r"(minmax), "r"(cp), "r"(target_pos));

    obstacles = WORLD_get_contents(wp, &minmax[0], &minmax[1], 4);
    if (!obstacles) {
        return FALSE;
    }

    cs.obj = (Object *) cp;
    cs.location = cp->location;
    cs.target = *target_pos;

    do {
        V3D_ADD(&cs.destination, &cs.location, velocity);
        cs.dvec = *velocity;
        cs.obstacle = NULL;
        cs.when = 3.40282347e+38f;

        for (p = obstacles; p; p = (Object *) p->h.link2) {
            if (p->h.flags & 0x200028) {
                continue;
            }
            switch (p->h.type) {
            case OBJT_STATIC:
            case OBJT_ACTOR:
            case OBJT_THING:
                break;
            default:
                continue;
            }

            if (p->h.flags & 0x80) {
                if (CAM_plane_collide(wp, p, &cs, width)) {
                    cs.obstacle = p;
                }
            } else {
                switch (p->h.flags & 0x3) {
                case 0:
                case 1:
                case 2:
                    if (CAM_bbox_collide(p, &cs, width)) {
                        cs.obstacle = p;
                    }
                    break;
                case 3:
                    if (CAM_cylinder_collide(p, &cs, width)) {
                        cs.obstacle = p;
                    }
                    break;
                }
            }
        }

        if (cs.when < 3.40282347e+38f) {
            cs.obstacle->h.flags |= 0x200000;
            V3D_SUB(velocity, &cs.m_destination, &cs.location);
            result = TRUE;
        }
    } while (cs.obstacle);

    return result;
}

/*
================
collision_line_with_plane3

Tests whether the segment from cp->r_target along cp->r_dvec crosses the front side of the polygon given by vp, ip and np.
When the hit is nearer than cp->when, updates cp->when and cp->r_destination and returns TRUE; otherwise returns FALSE.
================
*/
BOOL collision_line_with_plane3(COLDETSrc *cp, vec4d *vp, WORD *ip, vec4d *np)
{
    int num_indices;
    vec4d u;
    vec4d v;
    vec4d *p0;
    float l;
    float t;

    // BUG: ip still stands on the number of corners, so p0 is the wrong corner
    p0 = &vp[*ip];
    num_indices = *ip++;

    V3D_SUB(&u, &cp->r_target, p0);
    if ((l = V3D_DOT(&u, np)) < 0.0f) {
        return FALSE;
    }

    {
        float denominator;
        float numerator;

        numerator = V3D_DOT(&cp->r_dvec, np);
        if (FABS(numerator) < 0.0000001f) {
            return FALSE;
        }
        if (numerator > 0.0f) {
            return FALSE;
        }

        denominator = -(V3D_DOT(&cp->r_target, np) - V3D_DOT(p0, np));
        t = denominator / numerator;
        if (t <= 0.0f || t >= 1.0f) {
            return FALSE;
        }

        V3D_SCALE_ADD(&v, &cp->r_target, &cp->r_dvec, t);
        if (test_point_in_plane(&v, np, num_indices, ip, vp)) {
            t = v3d_dist_squared(&v, &cp->r_target);
            if (t < cp->when) {
                cp->when = t;
                V3D_SUB(&u, &v, &cp->r_location);
                l = V3D_DOT(np, &u);
                // BUG: location is a place in the world; everything else here is in the space of the object (r_location)
                V3D_SCALE_ADD(&cp->r_destination, &cp->location, np, l);
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
CAM_line_plane_collide

Tests whether the camera line of sight in cp crosses any polygon face of the plane object p.
When any face hits nearer than cp->when, transforms the resolved local position to cp->m_destination and returns TRUE; otherwise returns FALSE.
================
*/
BOOL CAM_line_plane_collide(WORLD *wp, Object *p, COLDETSrc *cp)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int f;
    matrix m;
    Model *q;

    q = wp->model->model[p->h.id];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 2);
    V3D_SUB(&cp->r_dvec, &cp->r_location, &cp->r_target);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0, f = 0; i < r->num_faces; i++) {
        if (collision_line_with_plane3(cp, vp, pIdx, &np[i])) {
            f = 1;
        }
        pIdx += *pIdx + 1;
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        v3d_transform(&cp->m_destination, &cp->r_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
CAM_line_bbox_collide

Tests whether the camera line of sight from target to location in cp intersects the rotated bounding box of p.
When a nearer hit occurs, resolves cp->m_destination either around the nearest visible box edge or to the hit point and returns TRUE;
otherwise returns FALSE.
================
*/
BOOL CAM_line_bbox_collide(Object *p, COLDETSrc *cp)
{
    matrix m;
    float d;
    float t;
    int i;
    vec4d s;
    vec4d u;
    vec4d v;
    vec4d bbox[8];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 2);
    V3D_SUB(&cp->r_dvec, &cp->r_location, &cp->r_target);

    {
        float TNear;
        float TFar;

        TNear = -3.40282347e+38f;
        TFar = 3.40282347e+38f;

        for (i = 0; i < 3; i++) {
            float a;
            float b;
            float t1;
            float t2;

            a = (&cp->r_dvec.x)[i];
            if (FABS(a) > 0.0000001f) {
                b = (&cp->r_target.x)[i];
                t1 = ((&p->min.x)[i] - b) / a;
                t2 = ((&p->max.x)[i] - b) / a;
                if (t1 > t2) {
                    t = t1;
                    t1 = t2;
                    t2 = t;
                }
                if (t1 > TNear) {
                    TNear = t1;
                }
                if (t2 < TFar) {
                    TFar = t2;
                }
                if (TNear > TFar) {
                    return FALSE;
                }
                if (TFar < 0.0f) {
                    return FALSE;
                }
            } else {
                // BUG: a is the direction. The place, r_target, was meant
                if (a < (&p->min.x)[i] || a > (&p->max.x)[i]) {
                    return FALSE;
                }
            }
        }

        {
            float dist;
            int id;
            vec4d pnt;

            box_plane_eq[0].d = p->min.x;
            box_plane_eq[1].d = -p->max.x;
            box_plane_eq[2].d = p->min.y;
            box_plane_eq[3].d = -p->max.y;
            box_plane_eq[4].d = p->min.z;
            box_plane_eq[5].d = -p->max.z;

            V3D_SET(&bbox[0], p->min.x, p->max.y, p->max.z);
            V3D_SET(&bbox[1], p->max.x, p->max.y, p->max.z);
            V3D_SET(&bbox[2], p->max.x, p->max.y, p->min.z);
            V3D_SET(&bbox[3], p->min.x, p->max.y, p->min.z);
            V3D_SET(&bbox[4], p->min.x, p->min.y, p->max.z);
            V3D_SET(&bbox[5], p->max.x, p->min.y, p->max.z);
            V3D_SET(&bbox[6], p->max.x, p->min.y, p->min.z);
            V3D_SET(&bbox[7], p->min.x, p->min.y, p->min.z);

            id = find_line_bbox_intersection(&cp->r_target, &cp->r_location, bbox, &pnt);
            if (id >= 0) {
                vec4d edge_pnt;

                dist = 3.40282347e+38f;

                for (i = 0; i < 4; i++) {
                    vec4d *p0;
                    vec4d *p1;    // our name
                    int j;
                    int k;

                    k = bbox_edge_id[id][i];

                    j = edge_plane_tab[k][0];
                    if (j != id) {
                        // BUG: s never got a value
                        if (V3D_DOT(&box_plane_eq[j].n, &s) < -0.001f) {
                            continue;
                        }
                    }

                    j = edge_plane_tab[k][1];
                    if (j != id) {
                        if (V3D_DOT(&box_plane_eq[j].n, &s) < -0.001f) {
                            continue;
                        }
                    }

                    p0 = &bbox[bbox_edge_pnt[k][0]];
                    p1 = &bbox[bbox_edge_pnt[k][1]];

                    v3d_normalized_dir(&u, p0, p1);
                    V3D_SUB(&v, &pnt, p0);
                    d = V3D_DOT(&u, &v);
                    V3D_SCALE2(&u, d);
                    d = v3d_dist_squared(&v, &u);
                    if (d < dist) {
                        dist = d;
                        V3D_ADD(&edge_pnt, p0, &u);
                    }
                }

                if (dist < 3.40282347e+38f) {
                    d = v3d_dist_squared(&cp->r_target, &pnt);
                    if (d < cp->when) {
                        cp->when = d;

                        t = v3d_dist_squared(&cp->r_location, &pnt);
                        if (dist < t) {
                            v3d_normalized_dir(&v, &cp->r_target, &edge_pnt);
                            t = v3d_mag(&cp->r_dvec);
                            V3D_SCALE_ADD(&cp->r_destination, &cp->r_target, &v, t);
                        } else {
                            cp->r_destination = pnt;
                        }

                        OBJ_local2world_matrix(&m, p);
                        v3d_transform(&cp->m_destination, &cp->r_destination, &m);
                        return TRUE;
                    }
                }
            }
        }
    }

    return FALSE;
}

/*
================
CAM_line_cylinder_collide

Tests whether the camera line of sight from target to location in cp intersects the cylindrical object p.
When a nearer hit occurs, updates cp->when, writes the resolved world-space camera position to cp->m_destination, and returns TRUE;
otherwise returns FALSE.
================
*/
BOOL CAM_line_cylinder_collide(Object *p, COLDETSrc *cp)
{
    matrix m;
    float d;
    float t;
    float r_sq;
    vec4d s;
    vec4d u;
    vec4d v;

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_target, &cp->target, 2);
    V3D_SUB(&cp->r_dvec, &cp->r_location, &cp->r_target);

    if ((cp->r_location.y < p->min.y && cp->r_target.y < p->min.y)
            || (cp->r_location.y > p->max.y && cp->r_target.y > p->max.y)) {
        return FALSE;
    }

    r_sq = p->max.w * p->max.w;

    if (V3D_MAG_SQUARED(&cp->r_location) < r_sq) {
        float a;
        float b;

        V3D_SET(&v, cp->r_dvec.x, 0.0f, cp->r_dvec.z);
        V3D_SET(&u, -cp->r_target.x, 0.0f, -cp->r_target.z);
        t = v3d_normalize(&v);
        b = V3D_DOT(&u, &v);
        if (b < 0.0f) {
            return FALSE;
        }

        a = V3D_MAG_SQUARED(&u) - b * b;
        d = b - FSQRT(r_sq - a);
        if (d > t) {
            return FALSE;
        }

        V3D_SCALE(&v, &cp->r_dvec, d / t);
        d = V3D_MAG_SQUARED(&v);
        if (d < cp->when) {
            cp->when = d;
            // BUG: location is a place in the world, v is in the space of the object
            V3D_ADD(&cp->r_destination, &cp->location, &v);
            OBJ_local2world_matrix(&m, p);
            v3d_transform(&cp->m_destination, &cp->r_destination, &m);
            return TRUE;
        }
    } else {
        float a;
        float b;

        V3D_SET(&v, cp->r_dvec.x, 0.0f, cp->r_dvec.z);
        V3D_SET(&u, -cp->r_target.x, 0.0f, -cp->r_target.z);
        t = v3d_normalize(&v);
        b = V3D_DOT(&u, &v);
        if (b < 0.0f) {
            return FALSE;
        }

        a = V3D_MAG_SQUARED(&u) - b * b;
        if (a < r_sq) {
            d = b - FSQRT(r_sq - a);
            if (d > t) {
                return FALSE;
            }

            V3D_SCALE(&u, &cp->r_dvec, d / t);
            d = V3D_MAG_SQUARED(&u);
            if (d < cp->when) {
                cp->when = d;

                s.x = b * v.x + cp->r_target.x;
                s.y = 0.0f;
                s.z = b * v.z + cp->r_target.z;

                v3d_normalize(&s);
                v.x = s.x * p->max.w;
                v.y = (cp->r_location.y - cp->r_target.y) * b / t + cp->r_target.y;
                v.z = s.z * p->max.w;

                v3d_normalized_dir(&u, &cp->r_target, &v);
                t = v3d_mag(&cp->r_dvec);
                V3D_SCALE_ADD(&cp->r_destination, &cp->r_target, &u, t);

                OBJ_local2world_matrix(&m, p);
                v3d_transform(&cp->m_destination, &cp->r_destination, &m);
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
CAM_axis_collision

Resolves line-of-sight obstructions between target_pos and the camera cp against nearby solid objects, repeating until no obstacle blocks the view.
Marks each hit obstacle with flag 0x200000, updates cp->location, and returns TRUE if any obstruction was resolved or FALSE otherwise.
================
*/
BOOL CAM_axis_collision(WORLD *wp, Camera *cp, vec4d *target_pos)
{
    Object *p;
    Object *obstacles;
    vec4d minmax[2];
    COLDETSrc cs;
    BOOL result = FALSE;

    // Builds the search box spanning cp->location padded by 2 and target_pos padded by 1
    __asm__ __volatile__(
            "vadd.xyzw vf6, vf0, vf0\n"
            "lqc2 vf1, 0x20(%1)\n"
            "lqc2 vf2, 0(%2)\n"
            "vaddw.xyz vf3, vf1, vf6w\n"
            "vsubw.xyz vf1, vf1, vf6w\n"
            "vsubw.xyz vf4, vf2, vf0w\n"
            "vaddw.xyz vf2, vf2, vf0w\n"
            "vsub.w vf1, vf0, vf0\n"
            "vsub.w vf2, vf0, vf0\n"
            "vmini.xyz vf1, vf1, vf4\n"
            "vmax.xyz vf2, vf2, vf3\n"
            "sqc2 vf1, 0(%0)\n"
            "sqc2 vf2, 0x10(%0)"
            : : "r"(minmax), "r"(cp), "r"(target_pos));

    obstacles = WORLD_get_contents(wp, &minmax[0], &minmax[1], 4);
    if (!obstacles) {
        return FALSE;
    }

    cs.obj = (Object *) cp;
    cs.target = *target_pos;

    do {
        cs.location = cp->location;
        V3D_SUB(&cs.dvec, &cs.location, &cs.target);
        cs.obstacle = NULL;
        cs.when = 3.40282347e+38f;

        for (p = obstacles; p; p = (Object *) p->h.link2) {
            if (p->h.flags & 0x200028) {
                continue;
            }
            switch (p->h.type) {
            case OBJT_STATIC:
            case OBJT_ACTOR:
            case OBJT_THING:
                break;
            default:
                continue;
            }

            if (p->h.flags & 0x80) {
                if (CAM_line_plane_collide(wp, p, &cs)) {
                    cs.obstacle = p;
                }
            } else {
                switch (p->h.flags & 0x3) {
                case 0:
                case 1:
                case 2:
                    if (CAM_line_bbox_collide(p, &cs)) {
                        cs.obstacle = p;
                    }
                    break;
                case 3:
                    if (CAM_line_cylinder_collide(p, &cs)) {
                        cs.obstacle = p;
                    }
                    break;
                }
            }
        }

        if (cs.when < 3.40282347e+38f) {
            cs.obstacle->h.flags |= 0x200000;
            cp->location = cs.m_destination;
            result = TRUE;
        }
    } while (cs.obstacle);

    return result;
}

/*
================
test_point_near_plane

Returns TRUE if the point p lies inside or within radius of the polygon of num_indices vertices given by ip, vp and normal np,
or FALSE otherwise
================
*/
BOOL test_point_near_plane(vec4d *p, vec4d *np, int num_indices, WORD *ip, vec4d *vp, float radius)
{
    vec4d t;
    vec4d *p0;
    vec4d *p1;
    int j;
    int m;
    int n;
    int biggest;
    float x;
    float y;
    float r_sq;

    t.x = FABS(np->x);
    t.y = FABS(np->y);
    t.z = FABS(np->z);
    if (t.x > t.y) {
        biggest = t.x > t.z ? 0 : 2;
    } else {
        biggest = t.y > t.z ? 1 : 2;
    }
    if ((&np->x)[biggest] > 0.0f) {
        m = ij_table[biggest][0];
        n = ij_table[biggest][1];
    } else {
        m = ij_table[biggest][1];
        n = ij_table[biggest][0];
    }

    r_sq = radius * radius;

    x = (&p->x)[m];
    y = (&p->x)[n];
    p1 = &vp[ip[num_indices - 1]];

    for (j = 0; j < num_indices; j++) {
        float edge_x;
        float edge_y;
        float tx;
        float ty;

        p0 = p1;
        p1 = &vp[ip[j]];

        tx = (&p0->x)[m];
        ty = (&p0->x)[n];
        edge_x = (&p1->x)[m] - tx;
        edge_y = (&p1->x)[n] - ty;
        tx = x - tx;
        ty = y - ty;

        if (-tx * edge_y + ty * edge_x > 0.0f) {
            float d;
            vec4d u;

            V3D_SUB(&t, p1, p0);
            V3D_SUB(&u, p, p0);

            d = V3D_DOT(&t, &u);
            if (d < 0.0f) {
                if (v3d_dist_squared(p, p0) > r_sq) {
                    return FALSE;
                }
            } else if (d > V3D_MAG_SQUARED(&t)) {
                if (v3d_dist_squared(p, p1) > r_sq) {
                    return FALSE;
                }
            } else {
                V3D_SCALE2(&t, d / V3D_MAG_SQUARED(&t));
                // BUG: the distance itself against the square of the radius
                if (v3d_dist(&u, &t) > r_sq) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

/*
================
sphere_plane_collision_sub

Tests whether a sphere of radius radius at cp->r_destination hits the front side of the polygon given by vp, ip and np.
When the signed distance is less than radius and cp->when, updates cp->when and cp->r_dvec and returns TRUE; otherwise returns FALSE.
================
*/
BOOL sphere_plane_collision_sub(COLDETSrc *cp, vec4d *vp, WORD *ip, vec4d *np, float radius)
{
    int num_indices;
    vec4d v;
    vec4d *p0;
    float d;    // our name

    num_indices = *ip++;
    p0 = &vp[*ip];

    V3D_SUB(&v, &cp->r_location, p0);
    if (V3D_DOT(&v, np) < 0.0f) {
        return FALSE;
    }

    V3D_SUB(&v, &cp->r_destination, p0);
    d = V3D_DOT(&v, np);
    if (d < radius && d < cp->when) {
        if (test_point_near_plane(&cp->r_destination, np, num_indices, ip, vp, radius)) {
            cp->when = d;
            V3D_SCALE(&cp->r_dvec, np, radius - d);
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
sphere_plane_collide

Tests whether a sphere of radius radius moving in cp collides with any polygon face of the plane object p.
When any face hits closer than cp->when, writes the resolved world-space destination to cp->m_destination and returns TRUE;
otherwise returns FALSE.
================
*/
BOOL sphere_plane_collide(WORLD *wp, Object *p, COLDETSrc *cp, float radius)
{
    Template *r;
    WORD *pIdx;
    vec4d *vp;
    vec4d *np;
    int i;
    int f;
    Model *q;
    matrix m;

    q = wp->model->model[p->h.id];

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_location, &cp->location, 2);

    r = (Template *) (q + 1);
    vp = (vec4d *) (r + 1);
    np = &vp[r->num_verts];
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0, f = 0; i < r->num_faces; i++) {
        if (sphere_plane_collision_sub(cp, vp, pIdx, &np[i], radius)) {
            f = 1;
        }
        pIdx += *pIdx + 1;
    }

    if (f) {
        OBJ_local2world_matrix(&m, p);
        V3D_ADD(&cp->m_destination, &cp->r_destination, &cp->r_dvec);
        v3d_transform(&cp->m_destination, &cp->m_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
sphere_bbox_collide

Tests whether a sphere of radius radius at cp->destination intersects the rotated bounding box of p.
When the distance to the box is less than radius and cp->when, pushes the destination out along the nearest box face into cp->m_destination
and returns TRUE; otherwise returns FALSE.
================
*/
BOOL sphere_bbox_collide(Object *p, COLDETSrc *cp, float radius)
{
    matrix m;
    float d;
    float t;
    int f;
    int k;
    int n;

    OBJ_world2local_matrix(&m, p);
    m4_transform_vector(&m, &cp->r_location, &cp->location, 2);

    d = 0.0f;
    k = 0x7FFFFFFF;
    f = -1;

    if ((t = cp->r_destination.x - p->min.x) < -radius) {
        return FALSE;
    }
    if (t < 0.0f) {
        d = t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 0;
    }

    if ((t = cp->r_destination.x - p->max.x) > radius) {
        return FALSE;
    }
    if (t > 0.0f) {
        d = t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 1;
    }

    if ((t = cp->r_destination.y - p->min.y) < -radius) {
        return FALSE;
    }
    if (t < 0.0f) {
        d += t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 2;
    }

    if ((t = cp->r_destination.y - p->max.y) > radius) {
        return FALSE;
    }
    if (t > 0.0f) {
        d += t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 3;
    }

    if ((t = cp->r_destination.z - p->min.z) < -radius) {
        return FALSE;
    }
    if (t < 0.0f) {
        d += t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 4;
    }

    if ((t = cp->r_destination.z - p->max.z) > radius) {
        return FALSE;
    }
    if (t > 0.0f) {
        d += t * t;
    }
    if ((n = *(DWORD *) &t & 0x7FFFFFFF) < k) {
        k = n;
        f = 5;
    }

    if (d >= radius * radius || f < 0) {
        return FALSE;
    }

    d = FSQRT(d);
    if (d < cp->when) {
        cp->when = d;
        V3D_SET(&cp->r_dvec, 0.0f, 0.0f, 0.0f);

        switch (f) {
        case 0:
            cp->r_dvec.x = p->min.x - radius - cp->r_destination.x;
            break;
        case 1:
            cp->r_dvec.x = radius + p->max.x - cp->r_destination.x;
            break;
        case 2:
            cp->r_dvec.y = p->min.y - radius - cp->r_destination.y;
            break;
        case 3:
            cp->r_dvec.y = radius + p->max.y - cp->r_destination.y;
            break;
        case 4:
            cp->r_dvec.z = p->min.z - radius - cp->r_destination.z;
            break;
        case 5:
            cp->r_dvec.z = radius + p->max.z - cp->r_destination.z;
            break;
        }

        OBJ_local2world_matrix(&m, p);
        V3D_ADD(&cp->m_destination, &cp->r_destination, &cp->r_dvec);
        v3d_transform(&cp->m_destination, &cp->m_destination, &m);
        return TRUE;
    }
    return FALSE;
}

/*
================
CAM_sphere_collision

Resolves collisions for a sphere of radius radius around the camera cp moving by *velocity against nearby solid objects,
repeating until no new obstacle is hit.
Marks each hit obstacle with flag 0x200000, updates *velocity to the resolved offset, and returns TRUE if any collision occurred or FALSE otherwise.
================
*/
BOOL CAM_sphere_collision(WORLD *wp, Camera *cp, vec4d *velocity, float radius)
{
    Object *p;
    Object *obstacles;
    vec4d minmax[2];
    COLDETSrc cs;
    BOOL result = FALSE;

    // Builds the search box spanning cp->location padded by 2 on every axis
    __asm__ __volatile__(
            "vadd.xyzw vf6, vf0, vf0\n"
            "lqc2 vf1, 0x20(%1)\n"
            "vsub.w vf1, vf0, vf0\n"
            "vsub.w vf2, vf0, vf0\n"
            "vaddw.xyz vf3, vf1, vf6w\n"
            "vsubw.xyz vf4, vf1, vf6w\n"
            "vmini.xyz vf1, vf3, vf4\n"
            "vmax.xyz vf2, vf3, vf4\n"
            "sqc2 vf1, 0(%0)\n"
            "sqc2 vf2, 0x10(%0)"
            : : "r"(minmax), "r"(cp));

    obstacles = WORLD_get_contents(wp, &minmax[0], &minmax[1], 4);
    if (!obstacles) {
        return FALSE;
    }

    cs.obj = (Object *) cp;
    cs.location = cp->location;

    do {
        V3D_ADD(&cs.destination, &cs.location, velocity);
        cs.dvec = *velocity;
        cs.obstacle = NULL;
        cs.when = 3.40282347e+38f;

        for (p = obstacles; p; p = (Object *) p->h.link2) {
            if (p->h.flags & 0x200028) {
                continue;
            }
            switch (p->h.type) {
            case OBJT_STATIC:
            case OBJT_ACTOR:
            case OBJT_THING:
                break;
            default:
                continue;
            }

            if (p->h.flags & 0x80) {
                if (sphere_plane_collide(wp, p, &cs, radius)) {
                    cs.obstacle = p;
                }
            } else {
                switch (p->h.flags & 0x3) {
                case 0:
                case 1:
                case 2:
                    if (sphere_bbox_collide(p, &cs, radius)) {
                        cs.obstacle = p;
                    }
                    break;
                case 3:
                    // BUG: CAM_bbox_collide uses cs.target, which has no value here
                    if (CAM_bbox_collide(p, &cs, radius)) {
                        cs.obstacle = p;
                    }
                    break;
                }
            }
        }

        if (cs.when < 3.40282347e+38f) {
            cs.obstacle->h.flags |= 0x200000;
            V3D_SUB(velocity, &cs.m_destination, &cs.location);
            result = TRUE;
        }
    } while (cs.obstacle);

    return result;
}
