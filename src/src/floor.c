// floor.c -- finds floor and water heights under a position

#include "common.h"

static Object *climbable_candidate;

/*
================
mesh_altitude

Returns the surface height of the heightfield mesh at grid coordinates (x, z)
================
*/
float mesh_altitude(TemplateMesh *p, float x, float z)
{
    float *alt = (float *) (p + 1);
    int ix0;
    int ix1;
    int iz0;
    int iz1;
    int w;

    ix0 = i_floor(x);
    iz0 = i_floor(z);
    ix1 = ix0 + 1;
    iz1 = iz0 + 1;

    x -= (float) ix0;
    z -= (float) iz0;

    w = p->width + 1;

    {
        float a0;
        float a1;
        float a2;
        float y0;
        float y1;

        a0 = alt[iz0 * w + ix0];
        a1 = alt[iz1 * w + ix1];
        if (z <= x) {
            a2 = alt[iz0 * w + ix1];
            if (1.0f - x < z) {
                y0 = (a2 - a0) * x + a0;
                if (x < 0.0000001f) {
                    return y0;
                }
                y1 = (a1 - a0) * x + a0;
                return (y1 - y0) * z / x + y0;
            } else {
                y0 = (a1 - a2) * z + a2;
                if (1.0f - z < 0.0000001f) {
                    return y0;
                }
                y1 = (a1 - a0) * z + a0;
                return (y1 - y0) * (1.0f - x) / (1.0f - z) + y0;
            }
        } else {
            a2 = alt[iz1 * w + ix0];
            if (1.0f - z < x) {
                y0 = (a2 - a0) * z + a0;
                if (z < 0.0000001f) {
                    return y0;
                }
                y1 = (a1 - a0) * z + a0;
                return (y1 - y0) * x / z + y0;
            } else {
                y0 = (a1 - a2) * x + a2;
                if (1.0f - x < 0.0000001f) {
                    return y0;
                }
                y1 = (a1 - a0) * x + a0;
                return (y1 - y0) * (1.0f - z) / (1.0f - x) + y0;
            }
        }
    }
}

/*
================
get_floor_pos

Finds the nearest floor heights directly below and above loc across all linked floor objects in the world.
Stores them in *below and *above, and returns a bitmask: bit 0 when a floor below was found, bit 1 when one above was found.
================
*/
int get_floor_pos(WORLD *wp, vec4d *loc, float *below, float *above)
{
    Object *p;
    Model *q;
    WORD *pIdx;
    float y0;
    float y1;
    float y2;
    float water_y1;
    float water_y2;
    int j;
    int result;

    y1 = water_y1 = -3.40282347e+38f;
    y2 = water_y2 = 3.40282347e+38f;

    for (p = (Object *) wp->floor_link; p; p = (Object *) p->h.link) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        q = wp->model->model[p->h.id];
        switch (q->type) {
        case 2:
            if (loc->x >= q->min.x && loc->x <= q->max.x && loc->z >= q->min.z && loc->z <= q->max.z) {
                TemplateMesh *r = (TemplateMesh *) (q + 1);
                float dx;
                float dz;

                dx = (loc->x - q->min.x) / p->scale.x;
                dz = (q->max.z - loc->z) / p->scale.z;
                if (dx >= r->width || dz >= r->depth) {
                    break;
                }

                y0 = mesh_altitude(r, dx, dz) + p->location.y;
                if (y0 <= loc->y) {
                    if (y0 > y1) {
                        y1 = y0;
                    }
                } else {
                    if (y0 < y2) {
                        y2 = y0;
                    }
                }
            }
            break;
        case 1:
            if (q->flags & 0x1) {
                Template *r;

                if (p->location.x + q->min.x > loc->x || p->location.x + q->max.x < loc->x
                        || p->location.z + q->min.z > loc->z || p->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (Template *) (q + 1);
                pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane(loc, (vec4d *) (r + 1), *pIdx, pIdx + 1, &p->location, &y0)) {
                        if (p->h.flags & 0x800) {
                            if (y0 <= loc->y) {
                                if (y0 > water_y1) {
                                    water_y1 = y0;
                                }
                            } else {
                                if (y0 < water_y2) {
                                    water_y2 = y0;
                                }
                            }
                        } else if (p->h.flags & 0x400) {
                            if (y0 > loc->y) {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            } else {
                                if (y0 < y1) {
                                    y1 = y0;
                                } else if (y2 < 3.40282347e+38f) {
                                    y2 = 3.40282347e+38f;
                                    y1 = y0;
                                } else if (y1 == -3.40282347e+38f) {
                                    y1 = y0;
                                }
                            }
                        } else {
                            if (y0 <= loc->y) {
                                if (y0 > y1) {
                                    y1 = y0;
                                }
                            } else {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            }
                        }
                    }
                    pIdx += *pIdx + 1;
                }
            } else if ((p->h.flags & 0x3) == 0x1 && !(p->h.flags & 0x10)) {
                PlanarModel *t = (PlanarModel *) q;
                TerrSubModel *r;

                if (p->location.x + q->min.x > loc->x || p->location.x + q->max.x < loc->x
                        || p->location.z + q->min.z > loc->z || p->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (TerrSubModel *) ((UV *) ((vec4d *) (t + 1) + (t->num_verts + t->num_normal)) + t->num_uv);
                pIdx = (WORD *) (r + 1);
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane3(loc, t + 1, *pIdx, pIdx + 2, &p->location, &y0)) {
                        if (p->h.flags & 0x400) {
                            if (y0 > loc->y) {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            } else {
                                if (y0 < y1) {
                                    y1 = y0;
                                } else if (y2 < 3.40282347e+38f) {
                                    y2 = 3.40282347e+38f;
                                    y1 = y0;
                                } else if (y1 == -3.40282347e+38f) {
                                    y1 = y0;
                                }
                            }
                        } else {
                            if (y0 <= loc->y) {
                                if (y0 > y1) {
                                    y1 = y0;
                                }
                            } else {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            }
                        }
                    }
                    pIdx += *pIdx * 2 + 2;
                }
            } else {
                SubModel *r;

                if (p->location.x + q->min.x > loc->x || p->location.x + q->max.x < loc->x
                        || p->location.z + q->min.z > loc->z || p->location.z + q->max.z < loc->z) {
                    break;
                }

                r = (SubModel *) (q + 1);
                pIdx = (WORD *) ((ModelVertex *) (r + 1) + r->num_verts);
                for (j = 0; j < r->num_faces; j++) {
                    if (test_on_plane2(loc, r + 1, *pIdx, pIdx + 1, &p->location, &y0)) {
                        if (p->h.flags & 0x400) {
                            if (y0 > loc->y) {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            } else {
                                if (y0 < y1) {
                                    y1 = y0;
                                } else if (y2 < 3.40282347e+38f) {
                                    y2 = 3.40282347e+38f;
                                    y1 = y0;
                                } else if (y1 == -3.40282347e+38f) {
                                    y1 = y0;
                                }
                            }
                        } else {
                            if (y0 <= loc->y) {
                                if (y0 > y1) {
                                    y1 = y0;
                                }
                            } else {
                                if (y0 < y2) {
                                    y2 = y0;
                                }
                            }
                        }
                    }
                    pIdx += *pIdx * 2 + 1;
                }
            }
            break;
        }
    }

    result = 0;

    *below = y1;
    if (y1 > -3.40282347e+38f) {
        result |= 1;
    }
    *above = y2;
    if (y2 < 3.40282347e+38f) {
        result |= 2;
    }
    return result;
}

/*
================
get_floor_pos_multi

Finds the highest floor below and the lowest floor above a set of num_pos test points in loc across all linked floor objects.
Stores the combined heights in *below and *above, and returns a bitmask: bit 0 for below, bit 1 for above.
================
*/
int get_floor_pos_multi(WORLD *wp, int num_pos, vec4d *loc, float *below, float *above)
{
    Object *p;
    float y;
    int i;
    int j;
    int result;
    Model *q;
    WORD *pIdx;
    vec4d *vp;
    float *pmm;

    for (pmm = (float *) SCRATCHPAD, i = 0; i < num_pos; i++, pmm += 3) {
        pmm[0] = -3.40282347e+38f;
        pmm[1] = 3.40282347e+38f;
        pmm[2] = -3.40282347e+38f;
    }

    for (p = (Object *) wp->floor_link; p; p = (Object *) p->h.link) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        q = wp->model->model[p->h.id];
        for (pmm = (float *) SCRATCHPAD, vp = loc, i = 0; i < num_pos; i++, vp++, pmm += 3) {
            switch (q->type) {
            case 2:
                if (vp->x >= q->min.x && vp->x <= q->max.x && vp->z >= q->min.z && vp->z <= q->max.z) {
                    TemplateMesh *r = (TemplateMesh *) (q + 1);
                    float dx;
                    float dz;

                    dx = (vp->x - q->min.x) / p->scale.x;
                    dz = (q->max.z - vp->z) / p->scale.z;
                    if (dx >= r->width || dz >= r->depth) {
                        break;
                    }

                    y = mesh_altitude(r, dx, dz) + p->location.y;
                    if (y <= vp->y) {
                        if (y > pmm[0]) {
                            pmm[0] = y;
                        }
                    } else {
                        if (y < pmm[1]) {
                            pmm[1] = y;
                        }
                    }
                }
                break;
            case 1:
                if (q->flags & 0x1) {
                    Template *r;

                    if (p->location.x + q->min.x > vp->x || p->location.x + q->max.x < vp->x
                            || p->location.z + q->min.z > vp->z || p->location.z + q->max.z < vp->z) {
                        break;
                    }

                    r = (Template *) (q + 1);
                    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));
                    for (j = 0; j < r->num_faces; j++) {
                        if (test_on_plane(vp, (vec4d *) (r + 1), *pIdx, pIdx + 1, &p->location, &y)) {
                            if (p->h.flags & 0x400) {
                                if (y > vp->y) {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                } else if (pmm[0] > y) {
                                    pmm[0] = y;
                                } else if (pmm[1] < 3.40282347e+38f) {
                                    pmm[1] = 3.40282347e+38f;
                                    pmm[0] = y;
                                } else if (pmm[0] == -3.40282347e+38f) {
                                    pmm[0] = y;
                                }
                            } else {
                                if (y <= vp->y) {
                                    if (y > pmm[0]) {
                                        pmm[0] = y;
                                    }
                                } else {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                }
                            }
                        }
                        pIdx += *pIdx + 1;
                    }
                } else if ((p->h.flags & 0x3) == 0x1 && !(p->h.flags & 0x10)) {
                    PlanarModel *t = (PlanarModel *) q;
                    TerrSubModel *r;

                    // BUG: here and in the last case it tests loc, the first point, for each of them instead of vp
                    if (p->location.x + t->min.x > loc->x || p->location.x + t->max.x < loc->x
                            || p->location.z + t->min.z > loc->z || p->location.z + t->max.z < loc->z) {
                        break;
                    }

                    r = (TerrSubModel *) ((UV *) ((vec4d *) (t + 1) + (t->num_verts + t->num_normal)) + t->num_uv);
                    pIdx = (WORD *) (r + 1);
                    for (j = 0; j < r->num_faces; j++) {
                        if (test_on_plane3(loc, t + 1, *pIdx, pIdx + 2, &p->location, &y)) {
                            if (p->h.flags & 0x400) {
                                if (y > vp->y) {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                } else if (pmm[0] > y) {
                                    pmm[0] = y;
                                } else if (pmm[1] < 3.40282347e+38f) {
                                    pmm[1] = 3.40282347e+38f;
                                    pmm[0] = y;
                                } else if (pmm[0] == -3.40282347e+38f) {
                                    pmm[0] = y;
                                }
                            } else {
                                if (y <= vp->y) {
                                    if (y > pmm[0]) {
                                        pmm[0] = y;
                                    }
                                } else {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                }
                            }
                        }
                        pIdx += *pIdx * 2 + 2;
                    }
                } else {
                    SubModel *r;

                    // BUG: loc instead of vp, as above
                    if (p->location.x + q->min.x > loc->x || p->location.x + q->max.x < loc->x
                            || p->location.z + q->min.z > loc->z || p->location.z + q->max.z < loc->z) {
                        break;
                    }

                    r = (SubModel *) (q + 1);
                    pIdx = (WORD *) ((ModelVertex *) (r + 1) + r->num_verts);
                    for (j = 0; j < r->num_faces; j++) {
                        if (test_on_plane2(loc, r + 1, *pIdx, pIdx + 1, &p->location, &y)) {
                            if (p->h.flags & 0x400) {
                                if (y > vp->y) {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                } else if (pmm[0] > y) {
                                    pmm[0] = y;
                                } else if (pmm[1] < 3.40282347e+38f) {
                                    pmm[1] = 3.40282347e+38f;
                                    pmm[0] = y;
                                } else if (pmm[0] == -3.40282347e+38f) {
                                    pmm[0] = y;
                                }
                            } else {
                                if (y <= vp->y) {
                                    if (y > pmm[0]) {
                                        pmm[0] = y;
                                    }
                                } else {
                                    if (pmm[1] > y) {
                                        pmm[1] = y;
                                    }
                                }
                            }
                        }
                        pIdx += *pIdx * 2 + 1;
                    }
                }
                break;
            }
        }
    }

    {
        float y0;
        float y1;
        float y2;
        float y3;

        y0 = -3.40282347e+38f;
        y1 = 3.40282347e+38f;

        for (pmm = (float *) SCRATCHPAD, i = 0; i < num_pos; i++, pmm += 3) {
            y2 = pmm[0];
            y3 = pmm[1];
            if (y2 > y0) {
                y0 = y2;
            }
            if (y3 < y1) {
                y1 = y3;
            }
        }

        result = 0;
        *below = y0;
        if (y0 > -3.40282347e+38f) {
            result |= 1;
        }
        *above = y1;
        if (y1 < 3.40282347e+38f) {
            result |= 2;
        }
    }

    return result;
}

/*
================
test_on_plane

Tests whether loc falls inside a template polygon projected onto the XZ plane, after adding offset to each vertex in p.
Returns TRUE and writes the interpolated surface height to *result when inside, or FALSE otherwise.
================
*/
BOOL test_on_plane(vec4d *loc, vec4d *p, int num_indices, WORD *indices, vec4d *offset, float *result)
{
    float x;
    float z;
    int i;
    vec4d *q;
    vec4d *r;
    float d;
    float min_dist;
    int min_index;

    q = (vec4d *) (SCRATCHPAD + 0x3E00);
    min_index = 0;
    min_dist = 3.40282347e+38f;

    V3D_ADD(q, &p[*indices++], offset);

    r = (vec4d *) (SCRATCHPAD + 0x3E00);
    for (i = 0; i < num_indices - 1; i++, q++) {
        float dx;
        float dz;

        V3D_ADD(q + 1, &p[*indices++], offset);

        x = q[1].x - q->x;
        z = q[1].z - q->z;
        dx = loc->x - q->x;
        dz = loc->z - q->z;
        if (-z * dx + x * dz > 0.0f) {
            return FALSE;
        }

        d = dx * dx + dz * dz;
        if (d < min_dist) {
            min_dist = d;
            min_index = i;
        }
    }

    {
        float dx;
        float dz;

        x = r->x - q->x;
        z = r->z - q->z;
        dx = loc->x - q->x;
        dz = loc->z - q->z;
        if (-z * dx + x * dz > 0.0f) {
            return FALSE;
        }

        d = dx * dx + dz * dz;
        if (d < min_dist) {
            min_index = i;
        }
    }

    {
        vec4d *a;
        vec4d *b;
        vec4d *c;

        a = (min_index == 0) ? &r[num_indices - 1] : &r[min_index - 1];
        b = (min_index < num_indices - 1) ? &r[min_index + 1] : r;
        c = &r[min_index];

        if (FABS(a->y - b->y) < 0.0000001f && FABS(a->y - c->y) < 0.0000001f) {
            *result = a->y;
        } else {
            float x0;
            float x1;
            float x2;
            float z0;
            float z1;
            float z2;
            float tx;
            float tz;
            float r;
            float s;

            x = loc->x;
            z = loc->z;

            x0 = b->x - a->x;
            z0 = b->z - a->z;
            x1 = a->x - c->x;
            z1 = a->z - c->z;
            x2 = x - c->x;
            z2 = z - c->z;

            d = x0 * z2 - z0 * x2;
            if (FABS(d) > 0.0000001f) {
                d = 1.0f / d;
                tx = z1 * x2 - x1 * z2;
                tz = z1 * x0 - x1 * z0;

                r = tx * d;
                s = tz * d;

                *result = (r * (b->y - a->y) + a->y - c->y) / s + c->y;
            } else {
                *result = a->y;
            }
        }
    }

    return TRUE;
}

/*
================
test_on_plane2

Tests whether loc, seen from above, lies inside a level polygon whose corners are in q, an array of ModelVertex, and are moved by offset.
Of each two numbers of indices the first is the corner. Returns TRUE and the polygon's height in *result, or FALSE.
================
*/
BOOL test_on_plane2(vec4d *loc, void *q, int num_indices, WORD *indices, vec4d *offset, float *result)
{
    int i;
    volatile vec4d v0;               // volatile: it is copied by memcpy() and loaded anew each time
    vec4d v1;
    float x;
    float z;
    ModelVertex *p;

    p = (ModelVertex *) q;
    V3D_ADD(&v1, &p[indices[(num_indices - 1) * 2]].v, offset);

    for (i = 0; i < num_indices; i++, indices += 2) {
        float dx;
        float dz;

        v0 = v1;
        V3D_ADD(&v1, &p[*indices].v, offset);

        x = v1.x - v0.x;
        z = v1.z - v0.z;
        dx = loc->x - v0.x;
        dz = loc->z - v0.z;
        if (-z * dx + x * dz > 0.0f) {
            return FALSE;
        }
    }

    *result = v1.y;
    return TRUE;
}

/*
================
test_on_plane3

Tests whether loc, seen from above, lies inside a level polygon whose corners are in q, an array of vec4d, and are moved by offset.
Of each two numbers of indices the first is the corner. Returns TRUE and the polygon's height in *result, or FALSE.
================
*/
BOOL test_on_plane3(vec4d *loc, void *q, int num_indices, WORD *indices, vec4d *offset, float *result)
{
    int i;
    volatile vec4d v0;               // volatile: it is copied by memcpy() and loaded anew each time
    vec4d v1;
    float x;
    float z;
    vec4d *p;

    p = (vec4d *) q;
    V3D_ADD(&v1, &p[indices[(num_indices - 1) * 2]], offset);

    for (i = 0; i < num_indices; i++, indices += 2) {
        float dx;
        float dz;

        v0 = v1;
        V3D_ADD(&v1, &p[*indices], offset);

        x = v1.x - v0.x;
        z = v1.z - v0.z;
        dx = loc->x - v0.x;
        dz = loc->z - v0.z;
        if (-z * dx + x * dz > 0.0f) {
            return FALSE;
        }
    }

    *result = v1.y;
    return TRUE;
}

/*
================
GetFloorOnTemplate

Tests every face of the template floor model q against loc and updates the nearest solid or water floor candidates in fp
================
*/
void GetFloorOnTemplate(FloorDet *fp, vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    Template *r;
    float y;
    int i;

    r = (Template *) (q + 1);
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane(loc, (vec4d *) (r + 1), *pIdx, pIdx + 1, &p->location, &y)) {
            if (p->h.flags & 0x800) {
                if (y <= loc->y) {
                    if (y > fp->w_below.y) {
                        fp->w_below.floor = p;
                        fp->w_below.y = y;
                    }
                } else {
                    if (fp->w_above.y > y) {
                        fp->w_above.floor = p;
                        fp->w_above.y = y;
                    }
                }
            } else if (p->h.flags & 0x400) {
                if (y > loc->y) {
                    if (fp->above.y > y) {
                        fp->above.y = y;
                        fp->above.floor = p;
                    }
                } else {
                    if (fp->below.y > y) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->above.y < 3.40282347e+38f) {
                        fp->above.y = 3.40282347e+38f;
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->below.y == -3.40282347e+38f) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    }
                }
            } else {
                if (y <= loc->y) {
                    if (y > fp->below.y) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    }
                } else {
                    if (fp->above.y > y) {
                        fp->above.y = y;
                        fp->above.floor = p;
                    }
                }
            }
        }
        pIdx += *pIdx + 1;
    }
}

/*
================
GetFloorOnPlanar

Tests every face of the planar floor model q against loc and updates the nearest floor candidates in fp
================
*/
void GetFloorOnPlanar(FloorDet *fp, vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    PlanarModel *t = (PlanarModel *) q;
    TerrSubModel *r;
    int i;
    float y;

    r = (TerrSubModel *) ((UV *) ((vec4d *) (t + 1) + (t->num_verts + t->num_normal)) + t->num_uv);
    pIdx = (WORD *) (r + 1);

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane3(loc, t + 1, *pIdx, pIdx + 2, &p->location, &y)) {
            if (p->h.flags & 0x400) {
                if (y > loc->y) {
                    if (y < fp->above.y) {
                        fp->above.y = y;
                        fp->above.floor = p;
                    }
                } else {
                    if (fp->below.y > y) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->above.y < 3.40282347e+38f) {
                        fp->above.y = 3.40282347e+38f;
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->below.y == -3.40282347e+38f) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    }
                }
            } else {
                if (y <= loc->y) {
                    if (y > fp->below.y) {
                        fp->below.floor = p;
                        fp->below.y = y;
                    }
                } else {
                    if (fp->above.y > y) {
                        fp->above.floor = p;
                        fp->above.y = y;
                    }
                }
            }
        }
        pIdx += *pIdx * 2 + 2;
    }
}

/*
================
GetFloorOnPolygon

Tests every face of the polygon floor model q against loc and updates the nearest floor candidates in fp
================
*/
void GetFloorOnPolygon(FloorDet *fp, vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    SubModel *r;
    int i;
    float y;

    r = (SubModel *) (q + 1);
    pIdx = (WORD *) ((ModelVertex *) (r + 1) + r->num_verts);

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane2(loc, r + 1, *pIdx, pIdx + 1, &p->location, &y)) {
            if (p->h.flags & 0x400) {
                if (y > loc->y) {
                    if (y < fp->above.y) {
                        fp->above.y = y;
                        fp->above.floor = p;
                    }
                } else {
                    if (fp->below.y > y) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->above.y < 3.40282347e+38f) {
                        fp->above.y = 3.40282347e+38f;
                        fp->below.y = y;
                        fp->below.floor = p;
                    } else if (fp->below.y == -3.40282347e+38f) {
                        fp->below.y = y;
                        fp->below.floor = p;
                    }
                }
            } else {
                if (y <= loc->y) {
                    if (y > fp->below.y) {
                        fp->below.floor = p;
                        fp->below.y = y;
                    }
                } else {
                    if (fp->above.y > y) {
                        fp->above.floor = p;
                        fp->above.y = y;
                    }
                }
            }
        }
        pIdx += *pIdx * 2 + 1;
    }
}

/*
================
GetFloor

Tests every floor object in cell cp against loc and updates the nearest floor candidates in fp.
Returns a bitmask: bit 0 when a floor below was found, bit 1 when one above was found.
================
*/
int GetFloor(WORLD *wp, Cell *cp, vec4d *loc, FloorDet *fp)
{
    Floor *p;
    Model *q;
    int result;

    fp->sub.y = -3.40282347e+38f;

    for (p = cp->floor; p; p = p->next) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        q = wp->model->model[p->h.id];
        switch (q->type) {
        case 2:
            if (loc->x >= q->min.x && loc->x <= q->max.x && loc->z >= q->min.z && loc->z <= q->max.z) {
                TemplateMesh *r = (TemplateMesh *) (q + 1);
                float y0;
                float dx;
                float dz;

                dx = (loc->x - q->min.x) / p->scale.x;
                dz = (q->max.z - loc->z) / p->scale.z;
                if (dx >= r->width || dz >= r->depth) {
                    break;
                }

                y0 = mesh_altitude(r, dx, dz) + p->location.y;
                if (y0 <= loc->y) {
                    if (y0 > fp->below.y) {
                        fp->below.y = y0;
                        fp->below.floor = p;
                    }
                } else {
                    if (y0 < fp->above.y) {
                        fp->above.y = y0;
                        fp->above.floor = p;
                    }
                }
            }
            break;
        case 1:
            if (p->location.x + q->min.x > loc->x || p->location.x + q->max.x < loc->x
                    || p->location.z + q->min.z > loc->z || p->location.z + q->max.z < loc->z) {
                break;
            }

            if (q->flags & 0x1) {
                GetFloorOnTemplate(fp, loc, p, q);
            } else if ((p->h.flags & 0x3) == 0x1 && !(p->h.flags & 0x10)) {
                GetFloorOnPlanar(fp, loc, p, q);
            } else {
                GetFloorOnPolygon(fp, loc, p, q);
            }
            break;
        }
    }

    result = 0;
    if (fp->below.y > -3.40282347e+38f) {
        result |= 1;
    }
    if (fp->above.y < 3.40282347e+38f) {
        result |= 2;
    }
    return result;
}

/*
================
FindFloorRecursive

Searches cp, its child cells, and its parent cell when climbing up from old for floor heights at loc
================
*/
void FindFloorRecursive(WORLD *wp, Cell *cp, Cell *old, vec4d *loc, FloorDet *fp)
{
    if (!(cp->h.flags & 0x4000000) && test_object_in_cell((Object *) cp, loc)) {
        Cell *p;

        if (cp->floor) {
            GetFloor(wp, cp, loc, fp);
        }

        for (p = (Cell *) cp->h.child; p; p = (Cell *) p->h.sibling) {
            if (p != old && p->h.type == OBJT_CELL) {
                FindFloorRecursive(wp, p, NULL, loc, fp);
            }
        }

        if (old && cp->h.parent) {
            FindFloorRecursive(wp, (Cell *) cp->h.parent, NULL, loc, fp);
        }
    }
}

/*
================
GetFloorRecursive

Finds the nearest floor heights below and above obj and the water surface height, searching nearby cells if its own has no floor.
Updates obj's floor pointer, stores the heights in *below, *above, and *water_level, and returns a bitmask: bit 0 below, bit 1 above.
================
*/
int GetFloorRecursive(WORLD *wp, Object *obj, float *below, float *above, float *water_level)
{
    FloorDet d;
    Cell *cp = (Cell *) cell[((Thing *) obj->pUser)->cell];
    int result;

    d.obj = obj;
    d.above.floor = NULL;
    d.above.y = 3.40282347e+38f;
    d.below.floor = NULL;
    d.below.y = -3.40282347e+38f;
    d.w_above.floor = NULL;
    d.w_above.y = 3.40282347e+38f;
    d.w_below.floor = NULL;
    d.w_below.y = -3.40282347e+38f;

    if (!GetFloor(wp, cp, &obj->location, &d)) {
        Cell *parent = (Cell *) cp->h.parent;

        if (parent) {
            FindFloorRecursive(wp, parent, cp, &obj->location, &d);
        } else {
            FindFloorRecursive(wp, cp, NULL, &obj->location, &d);
        }
    }

    if (d.below.y > -3.40282347e+38f) {
        ((Thing *) obj->pUser)->floor = (Object *) d.below.floor;
    } else if (d.above.y < 3.40282347e+38f) {
        ((Thing *) obj->pUser)->floor = (Object *) d.above.floor;
    } else {
        ((Thing *) obj->pUser)->floor = NULL;
    }

    *below = d.below.y;
    *above = d.above.y;

    {
        float w;

        w = -3.40282347e+38f;
        if (d.w_below.y > -3.40282347e+38f) {
            w = d.w_below.y;
        } else if (d.w_above.y < 3.40282347e+38f) {
            w = d.w_above.y;
        }
        *water_level = w;
    }

    result = 0;
    if (d.below.y > -3.40282347e+38f) {
        result |= 1;
    }
    if (d.above.y < 3.40282347e+38f) {
        result |= 2;
    }
    return result;
}

/*
================
test_on_box

Tests whether loc lies horizontally within the oriented bounding box of box.
Returns TRUE and writes the box's top surface height to *y when inside, or FALSE otherwise.
================
*/
BOOL test_on_box(Object *box, vec4d *loc, float *y)
{
    matrix m;
    vec4d v;

    OBJ_world2local_matrix(&m, box);
    v3d_transform(&v, loc, &m);

    if (v.x > box->min.x && v.x < box->max.x && v.z > box->min.z && v.z < box->max.z) {
        *y = box->location.y + box->max.y;
        return TRUE;
    }
    return FALSE;
}

/*
================
find_first_climbable_object

Queries nearby climbable objects around obj, caches the candidate list, and finds the nearest top surfaces below and above pos.
Writes the heights to *below and *above, the matching objects to *BObj and *AObj if given, and returns a bitmask: bit 0 below, bit 1 above.
================
*/
int find_first_climbable_object(WORLD *wp, Object *obj, vec4d *pos, float *below, float *above, Object **BObj, Object **AObj)
{
    vec4d minmax[2];
    Object *p;
    Object *BelowObj;
    Object *AboveObj;
    int result;
    float y;
    float y1;
    float y2;

    get_collision_minmax(obj, minmax, 2.0f);

    p = WORLD_get_contents(wp, &minmax[0], &minmax[1], 0x100);
    climbable_candidate = p;

    y1 = -3.40282347e+38f;
    y2 = 3.40282347e+38f;
    BelowObj = AboveObj = NULL;

    for (; p; p = (Object *) p->h.link2) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        if (p == obj) {
            continue;
        }

        switch (p->h.flags & 0x3) {
        case 2:
        case 3:
            {
                float r;
                float x;
                float y;
                float z;

                r = wp->model->model[p->h.id]->radius;
                x = pos->x - p->location.x;
                z = pos->z - p->location.z;
                if (x * x + z * z <= r * r) {
                    y = p->location.y + p->max.y;
                    if (y <= pos->y) {
                        if (y > y1) {
                            y1 = y;
                            BelowObj = p;
                        }
                    } else {
                        if (y < y2) {
                            y2 = y;
                            AboveObj = p;
                        }
                    }
                }
            }
            break;
        case 0:
        case 1:
            if (test_on_box(p, pos, &y)) {
                if (y <= pos->y) {
                    if (y > y1) {
                        y1 = y;
                        BelowObj = p;
                    }
                } else {
                    if (y < y2) {
                        y2 = y;
                        AboveObj = p;
                    }
                }
            }
            break;
        }
    }

    if (BObj) {
        *BObj = BelowObj;
    }
    if (AObj) {
        *AObj = AboveObj;
    }
    // BUG: result never got a value, so its other bits are left to chance
    *below = y1;
    if (y1 > -3.40282347e+38f) {
        result |= 1;
    }
    *above = y2;
    if (y2 < 3.40282347e+38f) {
        result |= 2;
    }
    return result;
}

/*
================
find_next_climbable_object

Re-tests the cached climbable candidate list against pos to find the nearest top surfaces below and above pos.
Writes the heights to *below and *above, the matching objects to *BObj and *AObj if given, and returns a bitmask: bit 0 below, bit 1 above.
================
*/
int find_next_climbable_object(WORLD *wp, Object *obj, vec4d *pos, float *below, float *above, Object **BObj, Object **AObj)
{
    Object *p;
    Object *BelowObj;
    Object *AboveObj;
    int result;
    float y;
    float y1;
    float y2;

    y1 = -3.40282347e+38f;
    y2 = 3.40282347e+38f;
    BelowObj = AboveObj = NULL;

    for (p = climbable_candidate; p; p = (Object *) p->h.link2) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        if (p == obj) {
            continue;
        }

        switch (p->h.flags & 0x3) {
        case 2:
        case 3:
            {
                float r;
                float x;
                float y;
                float z;
                // BUG: these have no value yet, and they hide the y1 and y2 that the function returns
                float y1;
                float y2;

                r = wp->model->model[p->h.id]->radius;
                x = pos->x - p->location.x;
                z = pos->z - p->location.z;
                if (x * x + z * z <= r * r) {
                    y = p->location.y + p->max.y;
                    if (y <= pos->y) {
                        if (y > y1) {
                            y1 = y;
                            BelowObj = p;
                        }
                    } else {
                        if (y < y2) {
                            y2 = y;
                            AboveObj = p;
                        }
                    }
                }
            }
            break;
        case 0:
        case 1:
            if (test_on_box(p, pos, &y)) {
                if (y <= pos->y) {
                    if (y > y1) {
                        y1 = y;
                    }
                    // BUG: BelowObj changes even when its top is lower than y1
                    BelowObj = p;
                } else {
                    if (y < y2) {
                        y2 = y;
                        AboveObj = p;
                    }
                }
            }
            break;
        }
    }

    if (BObj) {
        *BObj = BelowObj;
    }
    if (AObj) {
        *AObj = AboveObj;
    }
    // BUG: result never got a value, so its other bits are left to chance
    *below = y1;
    if (y1 > -3.40282347e+38f) {
        result |= 1;
    }
    *above = y2;
    if (y2 < 3.40282347e+38f) {
        result |= 2;
    }
    return result;
}

/*
================
GetFloorHeightOnTemplate

Finds the height of the first face of template floor model q that contains loc.
Returns that height, or -3.40282347e+38f when loc does not lie on any face.
================
*/
float GetFloorHeightOnTemplate(vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    Template *r;
    float y;
    int i;

    r = (Template *) (q + 1);
    pIdx = (WORD *) ((vec4d *) (r + 1) + (r->num_verts + r->num_normal));

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane(loc, (vec4d *) (r + 1), *pIdx, pIdx + 1, &p->location, &y)) {
            return y;
        }
        pIdx += *pIdx + 1;
    }

    return -3.40282347e+38f;
}

/*
================
GetFloorHeightOnPlanar

Finds the height of the first face of planar floor model q that contains loc.
Returns that height, or -3.40282347e+38f when loc does not lie on any face.
================
*/
float GetFloorHeightOnPlanar(vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    PlanarModel *t = (PlanarModel *) q;
    TerrSubModel *r;
    int i;
    float y;

    r = (TerrSubModel *) ((UV *) ((vec4d *) (t + 1) + (t->num_verts + t->num_normal)) + t->num_uv);
    pIdx = (WORD *) (r + 1);

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane3(loc, t + 1, *pIdx, pIdx + 2, &p->location, &y)) {
            return y;
        }
        pIdx += *pIdx * 2 + 2;
    }

    return -3.40282347e+38f;
}

/*
================
GetFloorHeightOnPolygon

Finds the height of the first face of polygon floor model q that contains loc.
Returns that height, or -3.40282347e+38f when loc does not lie on any face.
================
*/
float GetFloorHeightOnPolygon(vec4d *loc, Floor *p, Model *q)
{
    WORD *pIdx;
    SubModel *r;
    int i;
    float y;

    r = (SubModel *) (q + 1);
    pIdx = (WORD *) ((ModelVertex *) (r + 1) + r->num_verts);

    for (i = 0; i < r->num_faces; i++) {
        if (test_on_plane2(loc, r + 1, *pIdx, pIdx + 1, &p->location, &y)) {
            return y;
        }
        pIdx += *pIdx * 2 + 1;
    }

    return -3.40282347e+38f;
}

/*
================
find_forward_climbable_object

Searches in front of obj for the lowest climbable floor or object within reach, using a higher probe and window when bInWater is set.
Writes the landing point to target_pos and the chosen object to *target when found and returns TRUE, or returns FALSE if none is in range.
================
*/
BOOL find_forward_climbable_object(WORLD *wp, Object *obj, vec4d *target_pos, Object **target, BOOL bInWater)
{
    vec4d loc;
    vec4d minmax[2];
    float y0;
    float y1;
    Object *p;

    get_collision_minmax(obj, minmax, 2.5f);

    p = WORLD_get_contents2(wp, &minmax[0], &minmax[1], 0x108);
    if (!p) {
        return FALSE;
    }

    if (bInWater) {
        V3D_SCALE_ADD(&loc, &obj->location, &obj->axis[2], 1.0f);
        loc.y += 1.2f;
    } else {
        V3D_SCALE_ADD(&loc, &obj->location, &obj->axis[2], 0.5f);
    }

    y1 = 3.40282347e+38f;

    for (; p; p = (Object *) p->h.link2) {
        if (p->h.flags & 0x4000000) {
            continue;
        }

        y0 = -3.40282347e+38f;

        if (p->h.type == OBJT_FLOOR) {
            Model *q = wp->model->model[p->h.id];

            switch (q->type) {
            case 2:
                if (loc.x >= q->min.x && loc.x <= q->max.x && loc.z >= q->min.z && loc.z <= q->max.z) {
                    TemplateMesh *r = (TemplateMesh *) (q + 1);
                    float dx;
                    float dz;

                    dx = (loc.x - q->min.x) / p->scale.x;
                    dz = (q->max.z - loc.z) / p->scale.z;
                    if (dx >= r->width || dz >= r->depth) {
                        break;
                    }

                    y0 = mesh_altitude(r, dx, dz) + p->location.y;
                }
                break;
            case 1:
                if (p->location.x + q->min.x > loc.x || p->location.x + q->max.x < loc.x
                        || p->location.z + q->min.z > loc.z || p->location.z + q->max.z < loc.z) {
                    continue;
                }

                if (q->flags & 0x1) {
                    if (!(p->h.flags & 0x800)) {
                        y0 = GetFloorHeightOnTemplate(&loc, (Floor *) p, q);
                    }
                } else if ((p->h.flags & 0x3) == 0x1 && !(p->h.flags & 0x10)) {
                    y0 = GetFloorHeightOnPlanar(&loc, (Floor *) p, q);
                } else {
                    y0 = GetFloorHeightOnPolygon(&loc, (Floor *) p, q);
                }
                break;
            }
        } else if (p->h.type == OBJT_STATIC || p->h.type == OBJT_THING) {
            switch (p->h.flags & 0x3) {
            case 2:
            case 3:
                {
                    float r;
                    float x;
                    float z;

                    r = p->max.w;
                    x = loc.x - p->location.x;
                    z = loc.z - p->location.z;
                    if (x * x + z * z <= r * r) {
                        y0 = p->location.y + p->max.y;
                    }
                }
                break;
            case 0:
            case 1:
                test_on_box(p, &loc, &y0);
                break;
            }
        }

        {
            BOOL f;

            if (bInWater) {
                f = (y0 >= loc.y && y0 < loc.y + 0.5f);
            } else {
                f = (y0 > loc.y + 0.5f && y0 < loc.y + 1.5f);
            }

            if (f && y0 < y1) {
                y1 = y0;
                *target = p;
            }
        }
    }

    if (y1 < 3.40282347e+38f) {
        V3D_SET(target_pos, loc.x, y1, loc.z);
        return TRUE;
    }

    return FALSE;
}

/*
================
OBJ_to_floor

Converts a static object into a floor object and links it into its parent cell's floor list
================
*/
void OBJ_to_floor(Object *p)
{
    Object *parent;

    if (p->h.type != OBJT_STATIC) {
        return;
    }

    p->h.type = OBJT_FLOOR;
    parent = (Object *) p->h.parent;

    if (parent && parent->h.type == OBJT_CELL) {
        ((Floor *) p)->next = ((Cell *) parent)->floor;
        ((Cell *) parent)->floor = p;
    }
}
