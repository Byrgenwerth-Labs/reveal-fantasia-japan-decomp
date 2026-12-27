// cell.c -- finding which cell an object stands in and how far other objects are

#include "common.h"

/*
================
test_on_floor_in_cell

Finds the highest floor in the list fp that lies at or below loc and updates dp if it is higher than the current candidate. Returns TRUE if any floor
updated dp.
================
*/
BOOL test_on_floor_in_cell(WORLD *wp, Floor *fp, vec4d *loc, FloorCandidate *dp)
{
    int j;
    int n = 0;
    float y0;
    Model *q;
    WORD *pIdx;

    for (; fp; fp = fp->next) {
        if (fp->h.flags & 0x4000000) {
            continue;
        }

        q = wp->model->model[fp->h.id];
        switch (q->type) {
        case 2:
            if (loc->x >= q->min.x && loc->x <= q->max.x
                    && loc->z >= q->min.z && loc->z <= q->max.z) {
                TemplateMesh *r = (TemplateMesh *) (q + 1);
                float dx;
                float dz;

                dx = (loc->x - q->min.x) / fp->scale.x;
                dz = (q->max.z - loc->z) / fp->scale.z;
                if (dx >= r->width || dz >= r->depth) {
                    break;
                }

                y0 = mesh_altitude(r, dx, dz) + fp->location.y;
                if (loc->y >= y0) {
                    if (dp->y < y0) {
                        dp->y = y0;
                        dp->floor = fp;
                        n++;
                    }
                }
            }
            break;

        case 1:
            if (q->flags & 0x1) {
                Template *r;

                if (fp->location.x + q->min.x > loc->x || fp->location.x + q->max.x < loc->x
                        || fp->location.z + q->min.z > loc->z || fp->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (Template *) (q + 1);
                pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane(loc, (vec4d *) (r + 1), *pIdx, pIdx + 1, &fp->location, &y0)) {
                        if (loc->y >= y0) {
                            if (dp->y < y0) {
                                dp->y = y0;
                                dp->floor = fp;
                                n++;
                            }
                        }
                    }
                    pIdx += *pIdx + 1;
                }
            } else if ((fp->h.flags & 0x3) == 0x1 && !(fp->h.flags & 0x10)) {
                PlanarModel *t = (PlanarModel *) q;
                TerrSubModel *r;

                if (fp->location.x + q->min.x > loc->x || fp->location.x + q->max.x < loc->x
                        || fp->location.z + q->min.z > loc->z || fp->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (TerrSubModel *) ((UV *) ((vec4d *) (t + 1) + (t->num_verts + t->num_normal)) + t->num_uv);
                pIdx = (WORD *) (r + 1);
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane3(loc, t + 1, *pIdx, pIdx + 2, &fp->location, &y0)) {
                        if (loc->y >= y0) {
                            if (dp->y < y0) {
                                dp->y = y0;
                                dp->floor = fp;
                                n++;
                            }
                        }
                    }
                    // BUG: each corner has two numbers here, so this stops half way to the next face
                    pIdx += *pIdx + 2;
                }
            } else {
                SubModel *r;

                if (fp->location.x + q->min.x > loc->x || fp->location.x + q->max.x < loc->x
                        || fp->location.z + q->min.z > loc->z || fp->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (SubModel *) (q + 1);
                pIdx = (WORD *) ((ModelVertex *) (r + 1) + r->num_verts);
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane2(loc, r + 1, *pIdx, pIdx + 1, &fp->location, &y0)) {
                        if (loc->y >= y0) {
                            if (dp->y < y0) {
                                dp->y = y0;
                                dp->floor = fp;
                                n++;
                            }
                        }
                    }
                    // BUG: the same
                    pIdx += *pIdx + 1;
                }
            }
            break;
        }
    }

    return n > 0;
}

/*
================
test_object_in_cell

Returns TRUE if pos lies inside the bounding box of cell cp, transforming into the cell's local axes when it is rotated
================
*/
BOOL test_object_in_cell(Object *cp, vec4d *pos)
{
    vec4d t;
    matrix m;

    V3D_SUB(&t, pos, &cp->location);
    if (cp->h.flags & 0x1000000) {
        m.m00 = cp->axis[0].x;
        m.m01 = cp->axis[1].x;
        m.m02 = cp->axis[2].x;
        m.m03 = 0.0f;
        m.m10 = cp->axis[0].y;
        m.m11 = cp->axis[1].y;
        m.m12 = cp->axis[2].y;
        m.m13 = 0.0f;
        m.m20 = cp->axis[0].z;
        m.m21 = cp->axis[1].z;
        m.m22 = cp->axis[2].z;
        m.m23 = 0.0f;
        m.m30 = 0.0f;
        m.m31 = 0.0f;
        m.m32 = 0.0f;
        m.m33 = 1.0f;
        v3d_rotate(&t, &t, &m);
    }

    return t.x >= cp->min.x && t.x <= cp->max.x
            && t.y >= cp->min.y && t.y <= cp->max.y
            && t.z >= cp->min.z && t.z <= cp->max.z;
}

/*
================
recurse_find_cell_belong_to

Searches the cell hierarchy starting at cp for the floor directly beneath loc, updating dp with the best floor found. Returns TRUE as soon as a floor
matches loc's height closely enough to stop the search.
================
*/
BOOL recurse_find_cell_belong_to(WORLD *wp, Cell *cp, vec4d *loc, FloorCandidate *dp)
{
    do {
        if (cp->h.type == OBJT_CELL && (cp->h.flags & 0x4)) {
            if (test_object_in_cell((Object *) cp, loc)) {
                if (cp->h.child) {
                    if (recurse_find_cell_belong_to(wp, (Cell *) cp->h.child, loc, dp)) {
                        return TRUE;
                    }
                }
                if (cp->floor && test_on_floor_in_cell(wp, cp->floor, loc, dp)) {
                    if (FABS(dp->y - loc->y) < 0.0000001f) {
                        return TRUE;
                    }
                }
            }
        }
        cp = (Cell *) cp->h.sibling;
    } while (cp);

    return FALSE;
}

/*
================
find_cell_belong_to

Finds the floor under obj, records it on obj's user data, and returns the ID of the cell that owns that floor, or 0 if no floor was found
================
*/
int find_cell_belong_to(WORLD *wp, Object *obj)
{
    FloorCandidate d;

    d.floor = NULL;
    d.y = -3.40282347e+38f;
    recurse_find_cell_belong_to(wp, (Cell *) wp->root_object, &obj->location, &d);
    if (d.floor) {
        ((Thing *) obj->pUser)->floor = (Object *) d.floor;
        return d.floor->h.parent->id;
    }

    return 0;
}

/*
================
update_object_cell

Moves obj in the scene tree to the cell of the floor it stands on, or to cell 0 if it has left that cell or has no floor. Does nothing on maps below
32 or when a close-up is active and obj has no floor.
================
*/
void update_object_cell(Object *obj)
{
    if (current_map >= 32) {
        DWORD new_cell;
        Floor *f;

        f = (Floor *) ((Thing *) obj->pUser)->floor;
        if (f) {
            new_cell = f->h.parent->id;
            if (!test_object_in_cell(cell[new_cell], &obj->location)) {
                new_cell = 0;
            }
        } else {
            if (bCloseUp) {
                return;
            }
            new_cell = 0;
        }

        if (((Thing *) obj->pUser)->cell != new_cell) {
            OBJ_unlink(obj);
            OBJ_attach_to_parent(cell[new_cell], obj);
            ((Thing *) obj->pUser)->cell = new_cell;
        }
    }
}

/*
================
calc_object_distance

Computes the shortest horizontal distance from obj to the outer faces of target's rotated bounding box and stores it in distance. Returns FALSE if
their vertical ranges do not overlap.
================
*/
BOOL calc_object_distance(Object *target, Object *obj, float *distance)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float d;
    float dist = 3.40282347e+38f;
    vec2d t;

    OBJ_get_rotated_bbox(bbox, target, &m);
    if (obj->location.y + obj->min.y > bbox[0].y || obj->location.y + obj->max.y < bbox[4].y) {
        return FALSE;
    }

    for (p0 = bbox, i = 0; i < 4; i++, p0++) {
        if (i < 3) {
            p1 = p0 + 1;
        } else {
            p1 = bbox;
        }

        t.x = p1->x - p0->x;
        t.y = p1->z - p0->z;
        v2d_normalize(&t);

        d = -t.y * (obj->location.x - p0->x) + (obj->location.z - p0->z) * t.x;
        if (d < 0.0f) {
            continue;
        }
        if (d < dist) {
            dist = d;
        }
    }

    *distance = dist;
    return TRUE;
}

/*
================
find_nearest_object_in_cell

Recursively searches the children of cell cp for the nearest scripted object to obj, updating pdistance and nearobj when a closer one is found.
Returns TRUE if any object improved on the initial distance.
================
*/
BOOL find_nearest_object_in_cell(Object *cp, Object *obj, float *pdistance, Object **nearobj)
{
    BOOL found = FALSE;

    if (cp) {
        Object *p = (Object *) cp->h.child;

        while (p) {
            if (p->h.type == OBJT_CELL) {
                found |= find_nearest_object_in_cell((Object *) p->h.child, obj, pdistance, nearobj);
            } else if (p->h.script >= 0) {
                float d;

                if (calc_object_distance(p, obj, &d)) {
                    if (d < *pdistance) {
                        *pdistance = d;
                        *nearobj = p;
                        found = TRUE;
                    }
                }
            }
            p = (Object *) p->h.sibling;
        }
    }

    return found;
}

/*
================
calc_forward_object_distance

Returns the shortest horizontal distance from obj to a front-facing side of target's rotated bounding box that lies within angle radians of obj's
forward axis, or FLT_MAX if none qualifies
================
*/
float calc_forward_object_distance(Object *target, Object *obj, float angle)
{
    vec4d bbox[8];
    vec4d *p0;
    vec4d *p1;
    matrix m;
    int i;
    float l;
    float d;
    float dist;
    float px;
    float pz;

    OBJ_get_rotated_bbox(bbox, target, &m);
    dist = 3.40282347e+38f;

    if (obj->location.y + obj->min.y <= bbox[0].y && obj->location.y + obj->max.y >= bbox[4].y) {
        px = obj->location.x;
        pz = obj->location.z;

        for (i = 0, p0 = &bbox[3]; i < 4; i++, p0 = p1) {
            float x;
            float z;
            float tx;
            float tz;

            p1 = &bbox[i];
            x = p1->x - p0->x;
            z = p1->z - p0->z;

            if (-z * (tx = px - p0->x) + x * (pz - p0->z) < 0.0f) {
                continue;
            }

            l = x * x + z * z;
            d = x * tx + z * (pz - p0->z);
            if (d < 0.0f) {
                tx = p0->x;
                tz = p0->z;
            } else if (d > l) {
                tx = p1->x;
                tz = p1->z;
            } else {
                d /= l;
                tx = x * d + p0->x;
                tz = z * d + p0->z;
            }

            {
                vec2d t;

                t.x = tx - px;
                t.y = tz - pz;
                l = v2d_normalize(&t);
                d = f_acos(t.x * obj->axis[2].x + t.y * obj->axis[2].z);
                if (d >= 0.0f && d <= angle && l < dist) {
                    dist = l;
                }
            }
        }
    }

    return dist;
}

/*
================
calc_forward_npc_distance

Returns the horizontal distance from obj to actor target if their vertical heights overlap and target lies within angle radians of obj's forward
axis, or FLT_MAX otherwise
================
*/
float calc_forward_npc_distance(Object *target, Object *obj, float angle)
{
    float d;
    float l;

    if (target->location.y + ((Actor *) target->pUser)->height >= obj->location.y
            && obj->location.y + ((Actor *) obj->pUser)->height >= target->location.y) {
        vec2d t;

        t.x = target->location.x - obj->location.x;
        t.y = target->location.z - obj->location.z;
        l = v2d_normalize(&t);
        d = f_acos(t.x * obj->axis[2].x + t.y * obj->axis[2].z);
        if (d >= 0.0f && d < angle) {
            return l;
        }
    }

    return 3.40282347e+38f;
}

/*
================
calc_forward_cylinder_distance

Returns the horizontal distance from obj to the surface of cylindrical object target if their vertical ranges overlap and target lies within angle
radians of obj's forward axis, or FLT_MAX otherwise
================
*/
float calc_forward_cylinder_distance(WORLD *wp, Object *target, Object *obj, float angle)
{
    float d;
    float l;

    if (target->location.y + target->max.y >= obj->location.y
            && obj->location.y + ((Actor *) obj->pUser)->height >= target->location.y + target->min.y) {
        vec2d t;

        t.x = target->location.x - obj->location.x;
        t.y = target->location.z - obj->location.z;
        l = v2d_normalize(&t);
        d = f_acos(t.x * obj->axis[2].x + t.y * obj->axis[2].z);
        if (d >= 0.0f && d < angle) {
            return l - wp->model->model[target->h.id]->radius;
        }
    }

    return 3.40282347e+38f;
}

/*
================
find_forward_object

Finds the nearest active object matching flags f within distance and angle radians ahead of obj, breaking near-ties in distance by vertical
proximity. Returns the best object found, or NULL if none qualifies.
================
*/
Object *find_forward_object(WORLD *wp, Object *obj, float distance, float angle, int f)
{
    float min_dist = distance;
    vec4d minmax[2];
    Object *p;
    Object *candidate;

    get_collision_minmax(obj, minmax, 2.0f);
    p = WORLD_get_contents(wp, &minmax[0], &minmax[1], f);

    for (candidate = NULL; p; p = (Object *) p->h.link2) {
        float d;

        if (p->h.flags & 0x4000000) {
            continue;
        }

        if (p->h.type == OBJT_ACTOR) {
            d = calc_forward_npc_distance(p, obj, angle);
        } else if (p->h.type == OBJT_STATIC && (p->h.flags & 0x3) == 0x3) {
            d = calc_forward_cylinder_distance(wp, p, obj, angle);
        } else {
            d = calc_forward_object_distance(p, obj, angle);
        }

        if (d <= min_dist) {
            if (candidate && FABS(min_dist - d) < 0.001f
                    && FABS(candidate->location.y - obj->location.y)
                    < FABS(p->location.y - obj->location.y)) {
                continue;
            }
            min_dist = d;
            candidate = p;
        }
    }

    return candidate;
}
