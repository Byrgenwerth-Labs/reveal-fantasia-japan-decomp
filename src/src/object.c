// object.c -- the objects of the world: the container that holds them, their boxes, how they are drawn, moved and joined to one another

#include "common.h"

/*
================
OBJ_create

Returns an empty object container of the requested capacity, or NULL if the allocation fails
================
*/
ObjectContainer *OBJ_create(int num_objects)
{
    ObjectContainer *p;
    INT32 size;

    size = sizeof(ObjectContainer) + num_objects * sizeof(Object);

    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_objects = num_objects;
    }
    return p;
}

/*
================
OBJ_close

Releases all the objects and frees the container
================
*/
void OBJ_close(WORLD *wp, ObjectContainer *op)
{
    OBJ_reset(wp, op);
    Z_Free(op);
}

/*
================
OBJ_free

Releases the resources an object owns and marks it unused. The caller manages the links to other objects.
================
*/
void OBJ_free(Object *p)
{
    switch (p->h.type) {
    case OBJT_ACTOR:
        FIG_release(p);
        break;
    case OBJT_EMITTER:
        PS_remove_emitter(p->pUser);
        p->pUser = NULL;
        break;
    case OBJT_CLOTH:
        CLOTH_destroy((ClothObject *) p);
        p->pUser = NULL;
        break;
    case OBJT_BILLBOARD:
        release_billboard_group((BillboardGroup *) p);
        break;
    case OBJT_SFX:
        SND_relobjsfx(p);
        break;
    case OBJT_VOX:
        SND_relobjvox(p);
        break;
    case OBJT_WATER:
        OBJ_water_close(p);
        break;
    case OBJT_FLOOR:
        p->pUser = NULL;
        break;
    }
    if (p->pUser && !(p->h.flags & 0x40000000)) {
        Z_Free(p->pUser);
        p->pUser = NULL;
    }
    p->h.type = OBJT_FREE;
}

/*
================
OBJ_reset

Releases all the objects and keeps the empty container for reuse
================
*/
void OBJ_reset(WORLD *wp, ObjectContainer *op)
{
    int i;
    Object *p;

    for (p = op->obj, i = 0; i < op->num_objects_used; i++, p++) {
        OBJ_free(p);
    }
    op->num_objects_used = 0;
    op->freed_pool = NULL;
}

/*
================
OBJ_add_object

Returns a cleared object with no script, reusing a removed object's slot first. Returns NULL if the container is full.
================
*/
Object *OBJ_add_object(ObjectContainer *op)
{
    Object *p = NULL;

    if (op->freed_pool) {
        p = op->freed_pool;
        op->freed_pool = (Object *) p->h.child;
    } else if (op->num_objects_used < op->num_objects) {
        p = &op->obj[op->num_objects_used++];
    }
    if (p) {
        memset(p, 0, sizeof(Object));
        p->h.script = -1;
    }
    return p;
}

/*
================
OBJ_remove_object

Removes an object and makes its slot available for reuse. Leaves the object alone if it still has children.
================
*/
void OBJ_remove_object(ObjectContainer *op, Object *p)
{
    if (!p->h.child) {
        OBJ_unlink(p);

        // A free slot uses its child link to point to the next free slot.
        p->h.child = (WORLD_OBJECT_HEADER *) op->freed_pool;
        op->freed_pool = p;

        OBJ_free(p);
    }
}

/*
================
OBJ_get_object

Returns the slot at the given index, even if its object has been removed. Returns NULL past the last used slot.
The caller must supply a nonnegative index.
================
*/
Object *OBJ_get_object(ObjectContainer *op, int id)
{
    Object *p = NULL;

    if (id < op->num_objects_used) {
        p = &op->obj[id];
    }
    return p;
}

/*
================
OBJ_get_rotated_bbox

Fills bbox with the eight corners of the object's box in the world: four around the top, then the four below them. Leaves the matrix of the
object in m.
An object that was never turned (flag 0x1000000) only needs its place added.
================
*/
void OBJ_get_rotated_bbox(vec4d *bbox, Object *obj, matrix *m)
{
    OBJ_local2world_matrix(m, obj);

    if (obj->h.flags & 0x1000000) {
        get_bbox_rotated(bbox, &obj->min, &obj->max, m);
    } else {
        __asm__ __volatile__(
                "lqc2 vf3, 0x40(%1)\n"      // location
                "lqc2 vf1, 0x20(%1)\n"      // min
                "lqc2 vf2, 0x30(%1)\n"      // max
                "vadd.xyz vf1, vf1, vf3\n"
                "vadd.xyz vf2, vf2, vf3\n"
                "vmove.w vf1, vf0\n"
                "vmove.xyz vf3, vf1\n"          // each corner takes some components of min and the others of max
                "vmove.xyz vf4, vf1\n"
                "vmove.w vf2, vf0\n"
                "vmove.xyz vf5, vf1\n"
                "vmove.xyz vf6, vf1\n"
                "vmove.xyz vf7, vf1\n"
                "vmove.xyz vf8, vf1\n"
                "vmove.yzw vf3, vf2\n"
                "vmove.xyw vf4, vf2\n"
                "vmove.yw vf5, vf2\n"
                "vmove.zw vf6, vf2\n"
                "vmove.xzw vf7, vf2\n"
                "vmove.xw vf8, vf2\n"
                "sqc2 vf3, (%0)\n"
                "sqc2 vf2, 0x10(%0)\n"
                "sqc2 vf4, 0x20(%0)\n"
                "sqc2 vf5, 0x30(%0)\n"
                "sqc2 vf6, 0x40(%0)\n"
                "sqc2 vf7, 0x50(%0)\n"
                "sqc2 vf8, 0x60(%0)\n"
                "sqc2 vf1, 0x70(%0)"
                : : "r"(bbox), "r"(obj));
    }
}

/*
================
bbox_clip

Returns 1 if all eight corners are inside the frustum and -1 if a single plane excludes them all.
Otherwise it returns 2 if the box crosses the near plane and 0 if it crosses only other planes.
================
*/
int bbox_clip(vec4d *bbox, int n_frus, PLANE *frustum)
{
    int i;
    int code;
    int code_and;
    int code_or;

    code_and = 0x3F;
    code_or = 0;

    for (i = 0; i < 8; i++) {
        code = clip_with_frustum(&bbox[i], n_frus, frustum);
        code_and &= code;
        code_or |= code;
    }
    if (!code_or) {
        return 1;
    }
    if (code_and) {
        return -1;
    }
    return (code_or & 0x10) ? 2 : 0;
}

/*
================
get_bbox_rotated

Turns the box from min to max with m and writes its eight corners to bbox: four around the top, then the four below them
================
*/
void get_bbox_rotated(vec4d *bbox, vec4d *min, vec4d *max, matrix *m)
{
    __asm__ __volatile__(
            "lqc2 vf1, (%1)\n"
            "lqc2 vf2, (%2)\n"
            "vmove.w vf1, vf0\n"
            "vmove.xyz vf3, vf1\n"          // each corner takes some components of min and the others of max
            "vmove.xyz vf4, vf1\n"
            "vmove.w vf2, vf0\n"
            "vmove.xyz vf5, vf1\n"
            "vmove.xyz vf6, vf1\n"
            "vmove.xyz vf7, vf1\n"
            "vmove.xyz vf8, vf1\n"
            "vmove.yzw vf3, vf2\n"
            "vmove.xyw vf4, vf2\n"
            "vmove.yw vf5, vf2\n"
            "vmove.zw vf6, vf2\n"
            "vmove.xzw vf7, vf2\n"
            "vmove.xw vf8, vf2\n"
            "sqc2 vf3, (%0)\n"
            "sqc2 vf2, 0x10(%0)\n"
            "sqc2 vf4, 0x20(%0)\n"
            "sqc2 vf5, 0x30(%0)\n"
            "sqc2 vf6, 0x40(%0)\n"
            "sqc2 vf7, 0x50(%0)\n"
            "sqc2 vf8, 0x60(%0)\n"
            "sqc2 vf1, 0x70(%0)"
            : : "r"(bbox), "r"(min), "r"(max));

    m4_transform_vector(m, bbox, bbox, 8);
}

/*
================
OBJ_calc_minmax_rotated

Makes the box from min to max large enough for the eight corners of the object as it stands in the world
================
*/
void OBJ_calc_minmax_rotated(Object *p, vec4d *min, vec4d *max)
{
    matrix m;
    vec4d bbox[8];

    OBJ_local2world_matrix(&m, p);
    get_bbox_rotated(bbox, &p->min, &p->max, &m);

    __asm__ __volatile__(
            "lqc2 vf1, (%0)\n"
            "lqc2 vf2, (%1)\n"
            "lqc2 vf3, (%2)\n"
            "lqc2 vf4, 0x10(%2)\n"
            "lqc2 vf5, 0x20(%2)\n"
            "lqc2 vf6, 0x30(%2)\n"
            "vmini.xyz vf1, vf1, vf3\n"
            "vmax.xyz vf2, vf2, vf3\n"
            "lqc2 vf3, 0x40(%2)\n"
            "vmini.xyz vf1, vf1, vf4\n"
            "vmax.xyz vf2, vf2, vf4\n"
            "lqc2 vf4, 0x50(%2)\n"
            "vmini.xyz vf1, vf1, vf5\n"
            "vmax.xyz vf2, vf2, vf5\n"
            "lqc2 vf5, 0x60(%2)\n"
            "vmini.xyz vf1, vf1, vf6\n"
            "vmax.xyz vf2, vf2, vf6\n"
            "lqc2 vf6, 0x70(%2)\n"
            "vmini.xyz vf1, vf1, vf3\n"
            "vmax.xyz vf2, vf2, vf3\n"
            "vmini.xyz vf1, vf1, vf4\n"
            "vmax.xyz vf2, vf2, vf4\n"
            "vmini.xyz vf1, vf1, vf5\n"
            "vmax.xyz vf2, vf2, vf5\n"
            "vmini.xyz vf1, vf1, vf6\n"
            "vmax.xyz vf2, vf2, vf6\n"
            "sqc2 vf1, (%0)\n"
            "sqc2 vf2, (%1)"
            : : "r"(min), "r"(max), "r"(bbox));
}

/*
================
OBJ_calc_minmax_from_child

Makes the box of the cell p large enough for q and all that follow it in the same cell, and hands their flags 0x20000000 and 0x100 up to p
================
*/
void OBJ_calc_minmax_from_child(ObjectContainer *op, Object *p, Object *q)
{
    do {
        switch (q->h.type) {
        case OBJT_CELL:
            if (q->h.child) {
                OBJ_calc_minmax_from_child(op, q, (Object *) q->h.child);
            }
            // fall through

        case OBJT_STATIC:
        case OBJT_THING:
        case OBJT_FLOOR:
        case OBJT_JEWEL:
            if (!(q->h.flags & 0x80)) {
                OBJ_calc_minmax_rotated(q, &p->min, &p->max);
            }
            if (q->h.flags & 0x20000100) {
                p->h.flags = (q->h.flags & 0x20000100) | p->h.flags;
            }
            break;
        }
    } while ((q = (Object *) q->h.sibling));
}

/*
================
OBJ_fix_objects

Prepares the objects of a loaded map for drawing and collision tests. Builds the cell table, fits the cells to their contents
and links the floors and obstacles.
================
*/
void OBJ_fix_objects(WORLD *wp, ObjectContainer *op)
{
    int i;
    int n;
    Object *p;
    Model *q;

    n = 0;
    memset(cell, 0, 128 * sizeof(*cell));

    for (p = op->obj, i = 0; i < op->num_objects_used; i++, p++) {
        if (p->h.type == OBJT_STATIC) {
            q = op->model->model[p->h.id];
            if (q->type == 2) {
                p->location.x = p->location.z = 0.0f;
            } else {
                if (p->h.flags & 0x10) {
                    switch (p->h.flags & 3) {
                    case 0:
                        p->h.type = OBJT_CHECKER;
                        p->h.flags &= ~0x20000100;
                        break;
                    case 2:
                        if (q->type == 1) {
                            p->h.type = OBJT_TERRAIN;
                        }
                        break;
                    }
                }
                if (p->h.flags & 0x200) {
                    OBJ_to_thing(p);
                }
            }
            if (p->h.flags & 0x1000) {
                OBJ_to_jewel(wp, p);
            } else if (p->h.flags & 8) {
                p->h.link = wp->floor_link;
                wp->floor_link = &p->h;
                OBJ_to_floor(p);
            } else if (!(p->h.flags & 0x80)) {
                if (p->h.parent->type == OBJT_CELL) {
                    ((Cell *) p->h.parent)->num_objs++;
                }
            }

            V3D_COPY3(&p->min, &q->min);
            p->min.w = 0.0f;
            V3D_COPY3(&p->max, &q->max);
            p->max.w = q->radius;
        } else if (p->h.type == OBJT_CELL) {
            p->h.id = n;
            cell[n++] = p;
            V3D_SET(&p->min, 3.40282347e+38f, 3.40282347e+38f, 3.40282347e+38f);
            V3D_SET(&p->max, -3.40282347e+38f, -3.40282347e+38f, -3.40282347e+38f);
        }
    }
    num_cells = n;

    // Start at the roots so each cell gets its bounds from its children just once.
    for (p = op->obj, i = 0; i < op->num_objects_used; i++, p++) {
        if (p->h.type == OBJT_CELL) {
            if (!p->h.parent && p->h.child) {
                OBJ_calc_minmax_from_child(op, p, (Object *) p->h.child);
            }
        }
    }

    // A cell's obstacle list takes the place of its location once the bounds are known.
    for (p = op->obj, i = 0; i < op->num_objects_used; i++, p++) {
        if (p->h.type != OBJT_CELL) {
            continue;
        }

        switch (p->h.flags & 3) {
        case 1:
            init_billboard_group(wp, (BillboardGroup *) p);
            break;
        case 2:
            p->h.type = OBJT_CONTAINER;
            break;
        case 0:
            ((Cell *) p)->obstacle = NULL;
            if (p->h.flags & 4) {
                Object *q = (Object *) p->h.child;

                while (q) {
                    if (q->h.type != OBJT_CELL) {
                        // Floors already use their link for the world's floor list.
                        if (!(q->h.flags & 8)) {
                            if (q->h.flags & 4) {
                                q->h.link = (WORLD_OBJECT_HEADER *) ((Cell *) p)->obstacle;
                                ((Cell *) p)->obstacle = q;
                            }
                        }
                    }
                    q = (Object *) q->h.sibling;
                }
            }
            break;
        }
    }
}

/*
================
OBJ_clip

Returns the bbox_clip result for the object's box against the supplied world planes.
Leaves the object's local-to-world and local-to-view matrices in the camera even when the box is outside.
================
*/
int OBJ_clip(Camera *cam, Object *obj, int n_frus, PLANE *frustum)
{
    vec4d bbox[8];

    OBJ_get_rotated_bbox(bbox, obj, &cam->m_local_world);

    m4_multiply(&cam->m_local_view, &cam->m_local_world, &cam->m_world_view);
    return bbox_clip(bbox, n_frus, frustum);
}

/*
================
OBJ_local2world_matrix

Makes the matrix that takes a point of the object to its place in the world, with the object's scale if it has one.
Figures stand elevation higher, and all but those with motion 6 are turned round by 180 degrees.
================
*/
void OBJ_local2world_matrix(matrix *m, Object *p)
{
    __asm__ __volatile__(
            "lqc2 vf5, 0x80(%0)\n"                   // scale
            "lqc2 vf4, 0x40(%0)\n"                   // location
            "vmove.w vf4, vf0\n"
            "lqc2 vf1, 0x50(%0)\n"                   // axis[0] to axis[2]
            "lqc2 vf2, 0x60(%0)\n"
            "lqc2 vf3, 0x70(%0)" : : "r"(p));

    // The object has a scale of its own
    if (p->h.flags & 0x80000000) {
        __asm__ __volatile__(
                "vmulx.xyz vf1, vf1, vf5x\n"
                "vmuly.xyz vf2, vf2, vf5y\n"
                "vmulz.xyz vf3, vf3, vf5z");
    }

    if (p->h.type == OBJT_ACTOR) {
        if (p->pUser) {
            __asm__ __volatile__(
                    "qmtc2 %0, vf5\n"
                    "vaddx.y vf4, vf4, vf5x" : : "r"(((Actor *) p->pUser)->elevation));
        }
        if (p->h.motion != 6) {
            __asm__ __volatile__(
                    "nop\n"
                    "vsub.xz vf1, vf0, vf1\n"
                    "vsub.xz vf2, vf0, vf2\n"
                    "vsub.xz vf3, vf0, vf3");
        }
    }

    __asm__ __volatile__(
            "sqc2 vf1, (%0)\n"
            "sqc2 vf2, 0x10(%0)\n"
            "sqc2 vf3, 0x20(%0)\n"
            "sqc2 vf4, 0x30(%0)" : : "r"(m));
}

/*
================
OBJ_world2local_matrix

Makes the matrix that takes a point of the world into the object's own space. It doesn't undo the object's scale.
================
*/
void OBJ_world2local_matrix(matrix *m, Object *p)
{
    __asm__ __volatile__(
            "lqc2 vf1, (%1)\n"
            "lq $4, 0x10(%1)\n"                       // axis[0] to axis[2]
            "lq $5, 0x20(%1)\n"
            "lq $6, 0x30(%1)\n"
            "vsub.xyz vf1, vf0, vf1\n"
            "vmove.w vf1, vf0\n"
            "pextlw $7, $5, $4\n"                     // exchanges rows and columns
            "pextuw $8, $5, $4\n"
            "pextlw $9, $0, $6\n"
            "move $6, $0\n"
            "pcpyld $4, $9, $7\n"
            "pcpyud $5, $7, $9\n"
            "por $6, $6, $8\n"
            "qmtc2 $4, vf2\n"
            "qmtc2 $5, vf3\n"
            "qmtc2 $6, vf4\n"
            "sq $4, (%0)\n"
            "sq $5, 0x10(%0)\n"
            "sq $6, 0x20(%0)\n"
            "vmulax.xyz ACC, vf2, vf1x\n"             // the last row is the place, turned and negative
            "vmadday.xyz ACC, vf3, vf1y\n"
            "vmaddz.xyz vf1, vf4, vf1z\n"
            "sqc2 vf1, 0x30(%0)"
            : : "r"(m), "r"(&p->location) : "$4", "$5", "$6", "$7", "$8", "$9");
}

/*
================
bbox_dist

Returns the smallest z of the eight corners of the part's box after m
================
*/
float bbox_dist(SubModel *p, matrix *m)
{
    vec4d bbox[8];
    int i;
    float d;

    V3D_SET(&bbox[0], p->min.x, p->max.y, p->max.z);
    V3D_SET(&bbox[1], p->max.x, p->max.y, p->max.z);
    V3D_SET(&bbox[2], p->max.x, p->max.y, p->min.z);
    V3D_SET(&bbox[3], p->min.x, p->max.y, p->min.z);
    V3D_SET(&bbox[4], p->min.x, p->min.y, p->max.z);
    V3D_SET(&bbox[5], p->max.x, p->min.y, p->max.z);
    V3D_SET(&bbox[6], p->max.x, p->min.y, p->min.z);
    V3D_SET(&bbox[7], p->min.x, p->min.y, p->min.z);
    m4_transform_vector(m, bbox, bbox, 8);

    d = 3.40282347e+38f;
    for (i = 0; i < 8; i++) {
        if (bbox[i].z < d) {
            d = bbox[i].z;
        }
    }
    return d;
}

/*
================
render_static_object

Draws an object whose model doesn't move by itself. If pm is not NULL, it comes after the object's own matrix. Parts that can be seen through go
into the list
that is drawn later, from back to front. While the player looks through her own eyes or a fairy's, parts nearer than 3 are cut at the front of
the view.
================
*/
void render_static_object(WORLD *wp, Object *obj, matrix *pm)
{
    vec4d bbox[8];
    vec4d v;
    Model *mp = wp->model->model[obj->h.id];
    SubModel *p;
    Camera *cam = wp->active_camera;
    int i;
    BOOL draw_strip_as_poly;

    p = (SubModel *) (mp + 1);

    if (mp->type == 1 && (obj->h.flags & 0x3) == 0x1 && !(obj->h.flags & 0x10)) {
        // The first part stands behind the points, the normals and the places in the picture
        TerrSubModel *t = (TerrSubModel *) ((BYTE *) p + ((PlanarModel *) mp)->num_verts * sizeof(vec4d) + ((PlanarModel *) mp)->num_normal * sizeof(vec4d)
                + ((PlanarModel *) mp)->num_uv * sizeof(vec2d));

        if (t->flags & 0x4) {
            OBJ_local2world_matrix(&cam->m_local_world, obj);
            if (pm) {
                m4_multiply(&cam->m_local_world, &cam->m_local_world, pm);
            }
            m4_multiply(&cam->m_local_view, &cam->m_local_world, &cam->m_world_view);

            V3D_MIDPOINT(&v, &p->min, &p->max);
            v3d_transform(&v, &v, &cam->m_local_view);
            RenderList_add_submodel(wp->render_list, obj, p, v.z);
        } else {
            RenderPlanarModel(cam, obj, (PlanarModel *) mp, pm);
        }
        return;
    }

    OBJ_local2world_matrix(&cam->m_local_world, obj);
    if (pm) {
        m4_multiply(&cam->m_local_world, &cam->m_local_world, pm);
    }
    m4_multiply(&cam->m_local_view, &cam->m_local_world, &cam->m_world_view);
    get_bbox_rotated(bbox, &obj->min, &obj->max, &cam->m_local_world);
    RenderEngine_set_matrix(0, &cam->m_local_world);

    draw_strip_as_poly = targeting || in_first_person || in_fairy_eye;

    switch (bbox_clip(bbox, 6, cam->w_frus)) {
    case 1:
        // All of it is in view
        for (i = 0; i < mp->num_submodel; i++) {
            if (p->flags & 0x4) {
                V3D_MIDPOINT(&v, &p->min, &p->max);
                v3d_transform(&v, &v, &cam->m_local_view);
                RenderList_add_submodel(wp->render_list, obj, p, v.z);
            } else if (mp->type == 0) {
                RenderSubModel(p);
            } else {
                RenderPolySubModelNoClip(cam, p);
            }
            p = (SubModel *) ((BYTE *) p + p->size);
        }
        break;

    case 0:
    case 2:
        for (i = 0; i < mp->num_submodel; i++) {
            int clip;    // our name

            get_bbox_rotated(bbox, (vec4d *) &p->min, (vec4d *) &p->max, &cam->m_local_world);
            clip = bbox_clip(bbox, 6, cam->w_frus);
            if (clip != -1) {
                if (p->flags & 0x4) {
                    V3D_MIDPOINT(&v, &p->min, &p->max);
                    v3d_transform(&v, &v, &cam->m_local_view);
                    RenderList_add_submodel(wp->render_list, obj, p, v.z);
                } else if (mp->type == 0) {
                    if (draw_strip_as_poly == FALSE) {
                    draw:    // our name
                        RenderSubModel(p);
                    } else if (bbox_dist(p, &cam->m_local_view) > 3.0f) {
                        goto draw;
                    } else {
                        RenderSubModelFrontClip(cam, p);
                        RenderEngine_set_matrix(0, &cam->m_local_world);
                    }
                } else {
                    RenderPolySubModel(cam, p);
                }
            }
            p = (SubModel *) ((BYTE *) p + p->size);
        }
        break;
    }
}

/*
================
render_animate_object

Draws a figure in its position of this moment and fits its box to that. Unless it is a close-up, its shadow goes to the floor or the object below it.
================
*/
void render_animate_object(WORLD *wp, Object *obj)
{
    vec4d bbox[8];
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;
    Model *mp;
    SubModel *p;
    Camera *cam = wp->active_camera;
    int i;
    int j;
    int clipped;
    BOOL bAbsolute = obj->h.motion == 6;
    BOOL b_local_view_calcurated = FALSE;

    OBJ_local2world_matrix(&cam->m_local_world, obj);

    // The box is still that of the last picture. With flag 0x1 it isn't used, and neither in motion 6
    if (bAbsolute || (ap->flags & 0x1)) {
        clipped = 0;
        ap->flags &= ~0x1;
    } else {
        get_bbox_rotated(bbox, &obj->min, &obj->max, &cam->m_local_world);
        clipped = bbox_clip(bbox, 6, cam->w_frus);
    }
    if (clipped < 0) {
        return;
    }
    RenderEngine_set_matrix(0, &cam->m_local_world);

    obj->min.z = obj->min.y = obj->min.x = 3.40282347e+38f;
    obj->max.z = obj->max.y = obj->max.x = -3.40282347e+38f;

    FIG_start_deform(wp, obj, bAbsolute);

    for (i = 0; i < fp->num_models; i++) {
        mp = fp->model_table[i];
        if (!(mp->flags & 0x2)) {
            p = (SubModel *) (mp + 1);
            for (j = 0; j < mp->num_submodel; j++) {
                if (p->flags & 0x40) {
                    vec4d minmax[2];
                    void *v;

                    v = FIG_deform_submodel(fp, p, minmax);

                    // It isn't drawn, or it isn't in view: only its box counts
                    if (p->flags & 0x2000) {
                        goto fit;
                    }
                    if (clipped != 1) {
                        get_bbox_rotated(bbox, &minmax[0], &minmax[1], &cam->m_local_world);
                        if (bbox_clip(bbox, 6, cam->w_frus) == -1) {
                            goto fit;
                        }
                    }
                    if (ap->transparency > 0.0f) {
                        vec4d u;

                        V3D_MIDPOINT(&u, &minmax[0], &minmax[1]);
                        if (!b_local_view_calcurated) {
                            m4_multiply(&cam->m_local_view, &cam->m_local_world, &cam->m_world_view);
                            b_local_view_calcurated = TRUE;
                        }
                        v3d_transform(&u, &u, &cam->m_local_view);
                        RenderList_add_submodel2(wp->render_list, obj, p, u.z, v);
                    } else {
                        RenderFigureSubModel(fp, p, v);
                    }

                fit:    // our name
                    if (obj->min.x > minmax[0].x) {
                        obj->min.x = minmax[0].x;
                    }
                    if (obj->min.y > minmax[0].y) {
                        obj->min.y = minmax[0].y;
                    }
                    if (obj->min.z > minmax[0].z) {
                        obj->min.z = minmax[0].z;
                    }
                    if (obj->max.x < minmax[1].x) {
                        obj->max.x = minmax[1].x;
                    }
                    if (obj->max.y < minmax[1].y) {
                        obj->max.y = minmax[1].y;
                    }
                    if (obj->max.z < minmax[1].z) {
                        obj->max.z = minmax[1].z;
                    }

                    p = (SubModel *) ((BYTE *) p + p->size);
                } else {
                    if (!(p->flags & 0x2000)) {
                        get_bbox_rotated(bbox, (vec4d *) &p->min, (vec4d *) &p->max, &cam->m_local_world);
                        if (bbox_clip(bbox, 6, cam->w_frus) != -1) {
                            if (ap->transparency > 0.0f) {
                                vec4d u;

                                V3D_MIDPOINT(&u, &p->min, &p->max);
                                if (!b_local_view_calcurated) {
                                    m4_multiply(&cam->m_local_view, &cam->m_local_world, &cam->m_world_view);
                                    b_local_view_calcurated = TRUE;
                                }
                                v3d_transform(&u, &u, &cam->m_local_view);
                                RenderList_add_submodel2(wp->render_list, obj, p, u.z, NULL);
                            } else {
                                RenderSubModel(p);
                            }
                        }

                        if (obj->min.x > p->min.x) {
                            obj->min.x = p->min.x;
                        }
                        if (obj->min.y > p->min.y) {
                            obj->min.y = p->min.y;
                        }
                        if (obj->min.z > p->min.z) {
                            obj->min.z = p->min.z;
                        }
                        if (obj->max.x < p->max.x) {
                            obj->max.x = p->max.x;
                        }
                        if (obj->max.y < p->max.y) {
                            obj->max.y = p->max.y;
                        }
                        if (obj->max.z < p->max.z) {
                            obj->max.z = p->max.z;
                        }
                    }

                    p = (SubModel *) ((BYTE *) p + p->size);
                }
            }
        }
    }

    if (!bCloseUp && bShadowOn && !(ap->flags & 0x2000)) {
        vec4d v;
        vec4d loc_backup;
        float y0;
        float y1;
        float y2;
        float y3;
        float w_y;
        Object *a_obj;
        Object *b_obj;

        // In motion 6 the figure moves away from its place by itself
        loc_backup = obj->location;
        if (obj->h.motion == 6) {
            obj->location.x = ap->offset_last.x;
            obj->location.z = ap->offset_last.y;
        }

        // The highest of the floor, the water and the object below the feet
        if (current_map < 32) {
            get_floor_pos(wp, &obj->location, &y0, &y1);
            w_y = -3.40282347e+38f;
        } else {
            GetFloorRecursive(wp, obj, &y0, &y1, &w_y);
        }
        find_first_climbable_object(wp, obj, &obj->location, &y2, &y3, &b_obj, &a_obj);
        if (y0 < y2) {
            y0 = y2;
        }
        if (w_y <= obj->location.y && w_y > y0) {
            y0 = w_y;
        }

        V3D_SET(&ap->shadow_pos, obj->location.x, y0, obj->location.z);

        // BUG: shadow_pos is a place in the world, so m_world_view would be right. Only the order of drawing depends on it
        v3d_transform(&v, &ap->shadow_pos, &cam->m_local_view);
        RenderList_add_shadow(wp->render_list, obj, v.z);

        if (obj->h.motion == 6) {
            obj->location = loc_backup;
        }
    }
}

/*
================
render_particle_object

Puts an object without a model of its own, such as an emitter of particles, into the list that is drawn later, if its box is in view
================
*/
void render_particle_object(WORLD *wp, Object *obj)
{
    vec4d bbox[8];
    vec4d v;
    Camera *cam = wp->active_camera;

    if (obj->h.type == OBJT_EMITTER) {
        V3D_SET(&bbox[0], obj->min.x, obj->max.y, obj->max.z);
        V3D_SET(&bbox[1], obj->max.x, obj->max.y, obj->max.z);
        V3D_SET(&bbox[2], obj->max.x, obj->max.y, obj->min.z);
        V3D_SET(&bbox[3], obj->min.x, obj->max.y, obj->min.z);
        V3D_SET(&bbox[4], obj->min.x, obj->min.y, obj->max.z);
        V3D_SET(&bbox[5], obj->max.x, obj->min.y, obj->max.z);
        V3D_SET(&bbox[6], obj->max.x, obj->min.y, obj->min.z);
        V3D_SET(&bbox[7], obj->min.x, obj->min.y, obj->min.z);
    } else {
        OBJ_local2world_matrix(&cam->m_local_world, obj);
        get_bbox_rotated(bbox, &obj->min, &obj->max, &cam->m_local_world);
    }
    if (bbox_clip(bbox, 6, cam->w_frus) != -1) {
        v3d_transform(&v, &obj->location, &cam->m_world_view);
        RenderList_add_submodel(wp->render_list, obj, obj->pUser, v.z);
    }
}

/*
================
CELL_render

Draws what is in the cell, in the light of the cell if it has some of its own
================
*/
void CELL_render(WORLD *wp, Cell *cp)
{
    ULONG64 t;
    int n = -1;

    if (cp->ambient) {
        RenderEngine_get_state(RS_AMBIENT, &t);
        RenderEngine_set_state(RS_AMBIENT, cp->ambient);
    }
    if (cp->num_lights) {
        n = LIGHT_append(wp->light, cp->num_lights, cp->Light);
    }
    OBJ_render(wp, (Object *) cp->h.child);
    if (cp->ambient) {
        RenderEngine_set_state(RS_AMBIENT, t);
    }
    if (n >= 0) {
        LIGHT_restore(wp->light, n);
    }
}

/*
================
CONTAINER_render

Draws the objects in a container, which move with it
================
*/
void CONTAINER_render(WORLD *wp, Cell *cp)
{
    matrix m;
    Object *obj;

    m = wp->active_camera->m_local_world;

    for (obj = (Object *) cp->h.child; obj; obj = (Object *) obj->h.sibling) {
        if (!(obj->h.flags & 0x10000040)) {
            switch (obj->h.type) {
            case OBJT_STATIC:
            case OBJT_THING:
            case OBJT_FLOOR:
                if (!(obj->h.flags & 0xC0)) {
                    render_static_object(wp, obj, &m);
                }
                break;
            }
        }
    }
}

/*
================
OBJ_render

Draws obj, the objects that belong to it and those that follow it
================
*/
void OBJ_render(WORLD *wp, Object *obj)
{
    do {
        if (!(obj->h.flags & 0x10000000)) {
            switch (obj->h.type) {
            case OBJT_CELL:
                if (!(obj->h.flags & 0x4000000)) {
                    if (wp->root_object == obj || OBJ_clip(wp->active_camera, obj, 6, wp->active_camera->w_frus) != -1) {
                        if (obj->h.child) {
                            CELL_render(wp, (Cell *) obj);
                        }
                    }
                }
                break;

            case OBJT_CONTAINER:
                if (OBJ_clip(wp->active_camera, obj, 6, wp->active_camera->w_frus) != -1) {
                    if (obj->h.child) {
                        CONTAINER_render(wp, (Cell *) obj);
                    }
                }
                break;

            case OBJT_EMITTER:
            case OBJT_FLARE:
            case OBJT_WATER:
            case OBJT_JEWEL:
                if (!(obj->h.flags & 0x40)) {
                    if (obj->pUser) {
                        render_particle_object(wp, obj);
                    }
                }
                break;

            case OBJT_STATIC:
            case OBJT_THING:
            case OBJT_FLOOR:
                if (!(obj->h.flags & 0xC0)) {
                    render_static_object(wp, obj, NULL);
                }
                if (obj->h.child) {
                    OBJ_render(wp, (Object *) obj->h.child);
                }
                break;

            case OBJT_SHOOT:
                OBJ_shoot_render(wp, obj);
                break;

            case OBJT_TERRAIN:
                if (!(obj->h.flags & 0x40)) {
                    RenderTerrain(wp, obj);
                }
                if (obj->h.child) {
                    OBJ_render(wp, (Object *) obj->h.child);
                }
                break;

            case OBJT_ACTOR:
                if (!(obj->h.flags & 0x40)) {
                    render_animate_object(wp, obj);
                }
                if (obj->h.child) {
                    OBJ_render(wp, (Object *) obj->h.child);
                }
                break;

            case OBJT_CLOTH:
                if (!(obj->h.flags & 0x40)) {
                    CLOTH_render(wp, (ClothObject *) obj);
                }
                // fall through

            case OBJT_NULL:
                if (obj->h.child) {
                    OBJ_render(wp, (Object *) obj->h.child);
                }
                break;

            case OBJT_BILLBOARD:
                if (!(obj->h.flags & 0x40) && OBJ_clip(wp->active_camera, obj, 6, wp->active_camera->w_frus) != -1) {
                    render_billboard_group(wp, (BillboardGroup *) obj);
                }
                break;
            }
        }
    } while ((obj = (Object *) obj->h.sibling));
}

/*
================
OBJ_set_model

Tells the container which models its objects use
================
*/
void OBJ_set_model(ObjectContainer *op, void *mp)
{
    op->model = mp;
}

/*
================
OBJ_attach_to_parent

Puts child at the end of the objects that belong to parent, or of those of the world if parent is NULL
================
*/
void OBJ_attach_to_parent(Object *parent, Object *child)
{
    struct _world_object *p;

    if (!parent) {
        child->h.parent = child->h.sibling = NULL;

        for (p = &pWorld->root_object->h; p->sibling; p = p->sibling) {
        }
        p->sibling = &child->h;
    } else {
        child->h.parent = &parent->h;

        p = parent->h.child;
        if (p) {
            while (p->sibling) {
                p = p->sibling;
            }
            p->sibling = &child->h;
        } else {
            parent->h.child = &child->h;
        }
    }
}

/*
================
OBJ_unlink

Takes the object out of the list that it is in. What belongs to it stays with it.
================
*/
void OBJ_unlink(Object *p)
{
    struct _world_object *q;

    q = p->h.parent;
    if (q) {
        if (q->child == &p->h) {
            q->child = p->h.sibling;
        } else {
            for (q = q->child; q; q = q->sibling) {
                if (q->sibling == &p->h) {
                    break;
                }
            }
            if (q) {
                q->sibling = p->h.sibling;
            }
        }
    } else {
        for (q = &pWorld->root_object->h; q; q = q->sibling) {
            if (q->sibling == &p->h) {
                break;
            }
        }
        if (q) {
            q->sibling = p->h.sibling;
        }
    }

    p->h.parent = p->h.sibling = NULL;
}

/*
================
OBJ_add_data

Gives the object size bytes of its own, all 0, in place of those that it had. With 0x40000000 in flags OBJ_free leaves them alone. Returns them.
================
*/
void *OBJ_add_data(Object *p, int size, int flags)
{
    if (p->pUser) {
        if (!(p->h.flags & 0x40000000)) {
            Z_Free(p->pUser);
        }
    }
    p->pUser = Z_Alloc(size);
    memset(p->pUser, 0, size);
    p->h.flags = (p->h.flags & ~0x40000000) | flags;
    return p->pUser;
}

/*
================
OBJ_translate

Moves the object by d with all that belongs to it, and with bSibling also those that follow it. What is in a container stays, as it moves with
the container.
================
*/
void OBJ_translate(Object *p, vec4d *d, BOOL bSibling)
{
    V3D_ADD2(&p->location, d);

    if (p->h.type != OBJT_CONTAINER && p->h.child) {
        OBJ_translate((Object *) p->h.child, d, TRUE);
    }
    if (bSibling && p->h.sibling) {
        OBJ_translate((Object *) p->h.sibling, d, TRUE);
    }
}

/*
================
OBJ_rotate

Turns the object with m, in the same way as OBJ_translate moves it. Each object turns at its own place.
================
*/
void OBJ_rotate(Object *p, matrix *m, BOOL bSibling)
{
    m4_rotate_vector(m, p->axis, p->axis, 3);
    p->h.flags |= 0x1000000;

    if (p->h.type != OBJT_CONTAINER && p->h.child) {
        OBJ_rotate((Object *) p->h.child, m, TRUE);
    }
    if (bSibling && p->h.sibling) {
        OBJ_rotate((Object *) p->h.sibling, m, TRUE);
    }
}

/*
================
OBJ_rotate_local

Turns the object with m1, which is meant in the object's own directions
================
*/
void OBJ_rotate_local(Object *p, matrix *m1)
{
    matrix m;
    matrix m0;

    m0.m00 = p->axis[0].x;
    m0.m01 = p->axis[1].x;
    m0.m02 = p->axis[2].x;
    m0.m03 = 0.0f;
    m0.m10 = p->axis[0].y;
    m0.m11 = p->axis[1].y;
    m0.m12 = p->axis[2].y;
    m0.m13 = 0.0f;
    m0.m20 = p->axis[0].z;
    m0.m21 = p->axis[1].z;
    m0.m22 = p->axis[2].z;
    m0.m23 = 0.0f;
    m4_multiply(&m, &m0, m1);
    m0.m00 = p->axis[0].x;
    m0.m01 = p->axis[0].y;
    m0.m02 = p->axis[0].z;
    m0.m03 = 0.0f;
    m0.m10 = p->axis[1].x;
    m0.m11 = p->axis[1].y;
    m0.m12 = p->axis[1].z;
    m0.m13 = 0.0f;
    m0.m20 = p->axis[2].x;
    m0.m21 = p->axis[2].y;
    m0.m22 = p->axis[2].z;
    m0.m23 = 0.0f;
    m4_multiply(&m, &m, &m0);
    m4_rotate_vector(&m, p->axis, p->axis, 3);
    p->h.flags |= 0x1000000;
}

/*
================
OBJ_reset_rotation

Undoes all turns of the object and of all that belongs to it, and with bSibling also of those that follow it
================
*/
void OBJ_reset_rotation(Object *p, BOOL bSibling)
{
    V3D_SET(&p->axis[0], 1.0f, 0.0f, 0.0f);
    V3D_SET(&p->axis[1], 0.0f, 1.0f, 0.0f);
    V3D_SET(&p->axis[2], 0.0f, 0.0f, 1.0f);
    p->h.flags &= ~0x1000000;

    if (p->h.type != OBJT_CONTAINER && p->h.child) {
        OBJ_reset_rotation((Object *) p->h.child, TRUE);
    }
    if (bSibling && p->h.sibling) {
        OBJ_reset_rotation((Object *) p->h.sibling, TRUE);
    }
}

/*
================
OBJ_set_flag

Sets the flags f in the object and in all that belongs to it, and with bSibling also in those that follow it
================
*/
void OBJ_set_flag(Object *p, DWORD f, BOOL bSibling)
{
    p->h.flags |= f;

    if (p->h.child) {
        OBJ_set_flag((Object *) p->h.child, f, TRUE);
    }
    if (bSibling && p->h.sibling) {
        OBJ_set_flag((Object *) p->h.sibling, f, TRUE);
    }
}

/*
================
OBJ_reset_flag

Clears the flags f where OBJ_set_flag sets them
================
*/
void OBJ_reset_flag(Object *p, DWORD f, BOOL bSibling)
{
    p->h.flags &= ~f;

    if (p->h.child) {
        OBJ_reset_flag((Object *) p->h.child, f, TRUE);
    }
    if (bSibling && p->h.sibling) {
        OBJ_reset_flag((Object *) p->h.sibling, f, TRUE);
    }
}
