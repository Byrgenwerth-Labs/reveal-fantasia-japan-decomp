// figure.c -- loads and animates the models of actors and fairies

#include "common.h"

static WORD TmapOffs;
static WORD MatOffs;

/*
================
FIG_init_saf

Does nothing when the world is created
================
*/
void FIG_init_saf(void)
{
}

/*
================
patch_model_material

Changes each submodel's material number from its index in the file to its index in the world
================
*/
void patch_model_material(Model *p, int MatOffs)
{
    int i;
    SubModel *q;

    q = (SubModel *) (p + 1);
    for (i = 0; i < p->num_submodel; i++) {
        q->material += MatOffs;
        q = (SubModel *) ((BYTE *) q + q->size);
    }
}

/*
================
FIG_attach_vertex_buffer

Allocates one buffer for all the figure's submodels that move with the skeleton.
Returns the buffer or NULL if no vertices need it or the allocation fails.
================
*/
void *FIG_attach_vertex_buffer(Figure *fp)
{
    int i;
    int j;
    int num_verts;
    Model *mp;
    SubModel *p;

    for (i = 0, num_verts = 0; i < fp->num_models; i++) {
        mp = fp->model_table[i];
        p = (SubModel *) (mp + 1);
        for (j = 0; j < mp->num_submodel; j++) {
            if (p->flags & 0x40) {
                num_verts += p->num_verts;
            }
            p = (SubModel *) ((BYTE *) p + p->size);
        }
    }

    if (num_verts > 0) {
        return Z_Alloc(num_verts * sizeof(ModelVertex));
    } else {
        return NULL;
    }
}

/*
================
load_figure

Loads a figure and adds its textures and materials to the world. The corners in min and max enclose all the models together.
Returns the figure or NULL if there is no room for it.
================
*/
Figure *load_figure(WORLD *wp, cdDesc *file, vec4d *min, vec4d *max)
{
    FIGUREHEADER fh;
    INT i;
    void *p;
    void *bitmap_pool;
    BYTE *data;

    data = FS_load_zfile(file, NULL);
    memcpy(&fh, data, sizeof(fh));

    TmapOffs = wp->texture->num_textures_used;
    MatOffs = wp->material->num_material_used;

    if (fh.num_bitmaps) {
        bitmap_pool = load_bitmaps_from_db(wp, data, fh.num_bitmaps, fh.bitmap_offset, fh.bitmap_size);
    } else {
        bitmap_pool = NULL;
    }
    if (fh.num_surfaces) {
        load_materials_from_db(wp, data, fh.num_surfaces, fh.surface_offset, fh.surface_size, TmapOffs);
    }

    V3D_SET(min, 3.4028235e+38f, 3.4028235e+38f, 3.4028235e+38f);
    V3D_SET(max, -3.4028235e+38f, -3.4028235e+38f, -3.4028235e+38f);

    p = Z_Alloc(sizeof(Figure) + fh.model_size);
    if (p) {
        DWORD *q;

        memset(p, 0, sizeof(Figure));
        memcpy((Figure *) p + 1, data + fh.model_offset, fh.model_size);

        // The table and its entries are relative to the start of the file.
        q = (DWORD *) ((BYTE *) p + (sizeof(Figure) + fh.model_table_offset) - fh.model_offset);
        for (i = 0; i < fh.num_models; i++) {
            Model *mp;

            q[i] = (DWORD) ((BYTE *) p - (fh.model_offset - sizeof(Figure)) + q[i]);
            mp = (Model *) q[i];
            patch_model_material(mp, MatOffs);

            if (min->x > mp->min.x) {
                min->x = mp->min.x;
            }
            if (min->y > mp->min.y) {
                min->y = mp->min.y;
            }
            if (min->z > mp->min.z) {
                min->z = mp->min.z;
            }
            if (max->x < mp->max.x) {
                max->x = mp->max.x;
            }
            if (max->y < mp->max.y) {
                max->y = mp->max.y;
            }
            if (max->z < mp->max.z) {
                max->z = mp->max.z;
            }
        }

        ((Figure *) p)->type = 3;
        ((Figure *) p)->num_models = fh.num_models;
        ((Figure *) p)->model_table = (Model **) q;
        ((Figure *) p)->num_ref_verts = fh.num_ref_points;
        if (fh.num_ref_points) {
            // The reference points follow the last entry in the model table.
            ((Figure *) p)->ref_vertex = (void *) (fh.num_models * sizeof(*q) + (DWORD) q);
        }
        ((Figure *) p)->bitmap_pool = bitmap_pool;
        ((Figure *) p)->vertex_pool = FIG_attach_vertex_buffer(p);
    }

    Z_Free(data);
    return p;
}

/*
================
load_figure_animation

Loads the figure's regular animations for use until FIG_release frees them
================
*/
void load_figure_animation(WORLD *wp, Figure *fp, cdDesc *animfile)
{
    fp->saf = Skeleton_LoadSAF(&fp->skeleton, animfile);
}

/*
================
load_figure_animation2

Replaces the actor's event animations with the set selected by id. The regular animations stay loaded.
================
*/
void load_figure_animation2(Object *obj, int id)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;

    Skeleton_destroy(&fp->skel2);
    if (fp->saf2) {
        Z_Free(fp->saf2);
    }
    fp->saf2 = Skeleton_LoadSAF(&fp->skel2, &EventSaf[id]);
}

/*
================
release_figure_animation

Frees the event animations. An actor in motion 6 keeps the event's last horizontal position and restarts its first regular animation.
================
*/
void release_figure_animation(Object *obj)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;

    Skeleton_destroy(&fp->skel2);
    if (fp->saf2) {
        Z_Free(fp->saf2);
        fp->saf2 = NULL;
    }

    if (obj->h.motion == 6) {
        obj->location.x = ap->offset_last.x;
        obj->location.z = ap->offset_last.y;
        obj->h.motion = 2;
        FIG_set_anim(obj, 0);
        ap->nextChan = -1;
    }
}

/*
================
load_figure_object

Adds an actor to the world and starts its first animation. IDs from 256 up select a fairy by their low byte.
Returns the new object or NULL if the figure could not be loaded.
================
*/
Object *load_figure_object(WORLD *wp, int id)
{
    Object *obj = NULL;
    Actor *ap;
    vec4d min;
    vec4d max;
    FIGMODELDATA *p;
    Figure *fp;

    if (id >= 0x100) {
        p = &fairy_models[id & 0xFF];
    } else {
        p = &object_models[id];
    }

    fp = load_figure(wp, &p->model_file, &min, &max);
    if (fp) {
        load_figure_animation(wp, fp, &p->anim_file);
        obj = OBJ_add_object(wp->object);
        obj->min = min;
        obj->max = max;

        V3D_SET(&obj->axis[0], 1.0f, 0.0f, 0.0f);
        V3D_SET(&obj->axis[1], 0.0f, 1.0f, 0.0f);
        V3D_SET(&obj->axis[2], 0.0f, 0.0f, 1.0f);
        obj->scale.x = 1.0f;
        obj->scale.y = 1.0f;
        obj->scale.z = 1.0f;

        obj->h.id = 0;
        obj->h.type = OBJT_ACTOR;
        OBJ_attach_to_parent(wp->root_object, obj);
        ap = OBJ_add_data(obj, sizeof(Actor), 0);
        ap->who = id;
        ap->mass = 1.0f;
        ap->radius = p->radius;
        ap->height = p->height;
        ap->nextChan = -1;
        ap->ratio = 1.0f;
        ap->fp = fp;
        ap->TmapOffs = TmapOffs;
        ap->MatOffs = MatOffs;

        FIG_set_anim(obj, 0);
    }
    return obj;
}

/*
================
FIG_release

Frees the actor's figure, including its vertex buffer, bitmaps and both sets of animations. Clears the actor's figure pointer.
================
*/
void FIG_release(Object *obj)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;

    Skeleton_destroy(&fp->skeleton);
    Skeleton_destroy(&fp->skel2);

    if (fp->vertex_pool) {
        Z_Free(fp->vertex_pool);
    }
    if (fp->bitmap_pool) {
        Z_Free(fp->bitmap_pool);
    }
    if (fp->saf) {
        Z_Free(fp->saf);
    }
    if (fp->saf2) {
        Z_Free(fp->saf2);
    }

    Z_Free(fp);
    ap->fp = NULL;
}

/*
================
FIG_set_anim

Starts an animation from the beginning. Channel numbers from 0x8000 up select the actor's event animations.
================
*/
void FIG_set_anim(Object *obj, int chan)
{
    Actor *ap = obj->pUser;

    ap->curChan = chan;
    ap->curTime = 0;
    ap->nextsfx = 0;
    ap->flags &= ~0x8000;
    if (chan < 0x8000) {
        ap->sp = &ap->fp->skeleton;
    } else {
        ap->sp = &ap->fp->skel2;
    }

    ap->limitTime = Skeleton_GetChannelTimeLimit(ap->sp, chan & 0x7FFF);
    ap->offset_last = *Skeleton_GetInitialPosition(ap->sp, chan & 0x7FFF);
}

/*
================
FIG_set_anim_from

Starts the animation at the given time in milliseconds. The starting position for measuring movement is still the first pose.
================
*/
void FIG_set_anim_from(Object *obj, int chan, int time)
{
    FIG_set_anim(obj, chan);
    ((Actor *) obj->pUser)->curTime = time;
}

/*
================
FIG_update

Advances the animation by ftime seconds at the actor's playback speed, plays sound cues and records the root bone's movement.
At the end the actor holds the last pose, starts the queued animation or repeats the current one.
================
*/
void FIG_update(WORLD *wp, Object *obj, float ftime)
{
    Actor *ap = obj->pUser;
    Skeleton *sp = ap->sp;
    vec4d *v;

    ap->curTime += (int) (ftime * ap->ratio * 1000.0f);
    SND_sfxplay_anim(ap);

    if (ap->curTime > ap->limitTime) {
        if (ap->flags & 0x4000) {
            ap->curTime = ap->limitTime;
            ap->flags |= 0x8000;
        } else {
            if (ap->nextChan >= 0) {
                FIG_set_anim(obj, ap->nextChan);
                ap->nextChan = -1;
                sp = ap->sp;
            } else {
                ap->curTime -= ap->limitTime;
                ap->offset_last = *Skeleton_GetInitialPosition(sp, ap->curChan & 0x7FFF);
                ap->nextsfx = 0;
            }
        }
    }

    Skeleton_CalcBoneTransforms(sp, ap->curChan & 0x7FFF, ap->curTime);

    v = (vec4d *) &sp->children[0]->cacheTM.m30;
    V3D_SUB(&ap->offset_anim, v, &ap->offset_last);
    ap->offset_last = *v;
}

/*
================
FIG_start_deform

Prepares the bone matrices in scratchpad memory and rewinds the figure's vertex buffer before deforming its submodels.
With bAbsolute set, the pose keeps the root bone's movement along the figure's Z axis.
================
*/
void FIG_start_deform(WORLD *wp, Object *obj, BOOL bAbsolute)
{
    Actor *ap = obj->pUser;
    Skeleton *sp = ap->sp;
    int i;
    int chan;
    matrix t;
    matrix *m;
    Bone *bp;

    chan = ap->curChan & 0x7FFF;

    // The animation uses Z for height and the world uses Y.
    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;
    if (!bAbsolute) {
        t.m32 = -ap->offset_last.y;
    }
    // The height correction applies even when the animation gives the absolute position.
    if (ap->flags & 0x8) {
        t.m31 = -(ap->offset_last.z - ap->offset_z);
    }

    m = (matrix *) SCRATCHPAD;
    for (i = 0, bp = sp->bones; i < sp->numBones; i++, bp++) {
        m4_multiply(m, &bp->channels[chan].initTM, &bp->cacheTM);
        m4_multiply(m, m, &t);
        m++;
    }

    ap->fp->vbuff = ap->fp->vertex_pool;
}

/*
================
FIG_deform_submodel

Uses the matrices from FIG_start_deform to pose the submodel's vertices and normals, keeping their texture coordinates.
Returns the start of this submodel's part of the figure's vertex buffer. The two corners of its bounding box go in pminmax.
================
*/
void *FIG_deform_submodel(Figure *fp, SubModel *p, vec4d *pminmax)
{
    DWORD *wp;
    ModelVertex *vp;
    ModelVertex *dp;
    ModelVertex *vbuff = fp->vbuff;
    int i;
    int j;

    fp->vbuff = vbuff + p->num_verts;

    // The vertices are followed by one list of bone weights per vertex.
    vp = (ModelVertex *) (p + 1);
    wp = (DWORD *) (vp + p->num_verts);

    // Write through the uncached address and return the original one.
    dp = UNCACHED(vbuff);

    // Keep the two corners in vf11 and vf12 for the whole submodel.
    __asm__ __volatile__(
            "lqc2 vf11, 0(%0)\n"
            "lqc2 vf12, 0x10(%0)" : : "r"(PS2_minmax));

    for (i = 0; i < p->num_verts; i++, dp++) {
        int num_weights = *wp++;
        IndexWeight *q;

        // The fourth components hold the texture coordinates for the new vertex.
        __asm__ __volatile__(
                "lqc2 vf1, 0(%0)\n"
                "lqc2 vf2, 0x10(%0)\n"
                "vsub.xyz vf7, vf0, vf0\n"
                "vsub.xyz vf8, vf0, vf0\n"
                "vmove.w vf7, vf1\n"
                "vmove.w vf8, vf2" : : "r"(vp));
        vp++;

        for (j = 0, q = (IndexWeight *) wp; j < num_weights; j++, q++) {
            matrix *m = (matrix *) SCRATCHPAD + q->index;

            // Each bone contributes to both sums. Only the position takes the translation in vf6.
            __asm__ __volatile__(
                    "lw $8, %1\n"
                    "lqc2 vf3, 0(%0)\n"
                    "lqc2 vf4, 0x10(%0)\n"
                    "lqc2 vf5, 0x20(%0)\n"
                    "lqc2 vf6, 0x30(%0)\n"
                    "ctc2 $8, $vi21\n"
                    "vmulax.xyz ACC, vf3, vf1x\n"
                    "vmadday.xyz ACC, vf4, vf1y\n"
                    "vmaddaz.xyz ACC, vf5, vf1z\n"
                    "vmaddw.xyz vf9, vf6, vf0w\n"
                    "vmulax.xyz ACC, vf3, vf2x\n"
                    "vmadday.xyz ACC, vf4, vf2y\n"
                    "vmaddz.xyz vf10, vf5, vf2z\n"
                    "vmuli.xyz vf9, vf9, I\n"
                    "vmuli.xyz vf10, vf10, I\n"
                    "vadd.xyz vf7, vf7, vf9\n"
                    "vadd.xyz vf8, vf8, vf10" : : "r"(m), "m"(q->weight) : "$8");
        }
        wp = (DWORD *) q;

        __asm__ __volatile__(
                "vmini.xyz vf11, vf11, vf7\n"
                "vmax.xyz vf12, vf12, vf7\n"
                "sqc2 vf7, 0(%0)\n"
                "sqc2 vf8, 0x10(%0)" : : "r"(dp));
    }

    __asm__ __volatile__(
            "sqc2 vf11, 0(%0)\n"
            "sqc2 vf12, 0x10(%0)" : : "r"(pminmax));
    return vbuff;
}

/*
================
FIG_deform_submodel2

Uses the matrices from FIG_start_deform to write just the posed vertex positions into vbuff.
Returns vbuff and leaves the figure's own vertex buffer untouched.
================
*/
void *FIG_deform_submodel2(Figure *fp, SubModel *p, vec4d *vbuff)
{
    DWORD *wp;
    ModelVertex *vp;
    vec4d *dp;
    int i;
    int j;

    vp = (ModelVertex *) (p + 1);
    wp = (DWORD *) (vp + p->num_verts);
    dp = vbuff;

    for (i = 0; i < p->num_verts; i++, dp++) {
        int num_weights = *wp++;
        IndexWeight *q;

        __asm__ __volatile__(
                "lqc2 vf1, 0(%0)\n"
                "vsub.xyzw vf7, vf0, vf0" : : "r"(vp));
        vp++;

        for (j = 0, q = (IndexWeight *) wp; j < num_weights; j++, q++) {
            matrix *m = (matrix *) SCRATCHPAD + q->index;

            // Accumulate the weighted positions in vf7, leaving its fourth component zero.
            __asm__ __volatile__(
                    "lw $8, %1\n"
                    "lqc2 vf3, 0(%0)\n"
                    "lqc2 vf4, 0x10(%0)\n"
                    "lqc2 vf5, 0x20(%0)\n"
                    "lqc2 vf6, 0x30(%0)\n"
                    "ctc2 $8, $vi21\n"
                    "vmulax.xyz ACC, vf3, vf1x\n"
                    "vmadday.xyz ACC, vf4, vf1y\n"
                    "vmaddaz.xyz ACC, vf5, vf1z\n"
                    "vmaddw.xyz vf9, vf6, vf0w\n"
                    "vmuli.xyz vf9, vf9, I\n"
                    "vadd.xyz vf7, vf7, vf9" : : "r"(m), "m"(q->weight) : "$8");
        }
        wp = (DWORD *) q;

        __asm__ __volatile__("sqc2 vf7, 0(%0)" : : "r"(dp));
    }
    return vbuff;
}

/*
================
FIG_get_refpoint

Finds a point on the posed figure in world coordinates. Pass a nonnegative point number.
Returns TRUE and writes the position to out if the figure has that point, or FALSE otherwise.
================
*/
BOOL FIG_get_refpoint(Object *obj, int ref_id, vec4d *out)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;
    Skeleton *sp = ap->sp;
    matrix m;
    matrix t;
    vec4d v;
    vec4d in;
    REFVERT *p;
    int i;
    int num_weights;
    int chan;
    IndexWeight *q;
    Bone *bp;

    p = fp->ref_vertex;
    if (!p || ref_id >= fp->num_ref_verts) {
        return FALSE;
    }

    // Each point has its own list of bone weights, so the records vary in size.
    for (i = 0; i != ref_id; i++) {
        p = (REFVERT *) ((BYTE *) p + (sizeof(REFVERT) + p->num_weights * sizeof(IndexWeight)));
    }

    V3D_SET(&in, p->x, p->y, p->z);
    num_weights = p->num_weights;
    q = (IndexWeight *) p->weights;

    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;
    if (obj->h.motion != 6) {
        t.m32 = -ap->offset_last.y;
    }
    if (ap->flags & 0x8) {
        t.m31 = -(ap->offset_last.z - ap->offset_z);
    }

    chan = ap->curChan & 0x7FFF;
    bp = sp->bones;

    V3D_SET(out, 0.0f, 0.0f, 0.0f);

    for (i = 0; i < num_weights; i++, q++) {
        m4_multiply(&m, &bp[q->index].channels[chan].initTM, &bp[q->index].cacheTM);
        m4_multiply(&m, &m, &t);

        v3d_transform(&v, &in, &m);
        V3D_SCALE_ADD2(out, &v, q->weight);
    }

    OBJ_local2world_matrix(&m, obj);
    v3d_transform(out, out, &m);
    return TRUE;
}

/*
================
FIG_get_refpoints

Finds points such as the player's feet in world coordinates.
Writes them to out in the order given by refs, using the figure's origin for an out-of-range number.
Returns FALSE if the figure has no reference table and TRUE otherwise.
================
*/
BOOL FIG_get_refpoints(Object *obj, int num_refs, WORD *refs, vec4d *out)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;
    Skeleton *sp = ap->sp;
    matrix m;
    matrix t;
    vec4d v;
    vec4d in;
    REFVERT *p;
    int i;
    int j;
    int num_weights;
    int chan;
    IndexWeight *q;
    Bone *bp;

    if (!fp->ref_vertex) {
        return FALSE;
    }

    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;
    if (obj->h.motion != 6) {
        t.m32 = -ap->offset_last.y;
    }
    if (ap->flags & 0x8) {
        t.m31 = -(ap->offset_last.z - ap->offset_z);
    }

    for (i = 0; i < num_refs; i++) {
        int ref_id = *refs++;

        V3D_SET(&out[i], 0.0f, 0.0f, 0.0f);
        if (ref_id >= fp->num_ref_verts) {
            continue;
        }

        p = fp->ref_vertex;
        for (j = 0; j != ref_id; j++) {
            p = (REFVERT *) ((BYTE *) p + (sizeof(REFVERT) + p->num_weights * sizeof(IndexWeight)));
        }

        V3D_SET(&in, p->x, p->y, p->z);
        num_weights = p->num_weights;
        q = (IndexWeight *) p->weights;

        chan = ap->curChan & 0x7FFF;
        bp = sp->bones;

        for (j = 0; j < num_weights; j++, q++) {
            m4_multiply(&m, &bp[q->index].channels[chan].initTM, &bp[q->index].cacheTM);
            m4_multiply(&m, &m, &t);

            v3d_transform(&v, &in, &m);
            V3D_SCALE_ADD2(&out[i], &v, q->weight);
        }
    }

    OBJ_local2world_matrix(&m, obj);
    m4_transform_vector(&m, out, out, num_refs);
    return TRUE;
}

/*
================
FIG_get_refpoints_local

Finds points in the figure's local coordinates, as used for cloth collision.
Writes them to out in the order given by refs, using a zero vector for an out-of-range number.
Returns FALSE if the figure has no reference table and TRUE otherwise.
================
*/
BOOL FIG_get_refpoints_local(Object *obj, int num_refs, WORD *refs, vec4d *out)
{
    Actor *ap = obj->pUser;
    Figure *fp = ap->fp;
    Skeleton *sp = ap->sp;
    matrix m;
    matrix t;
    vec4d v;
    vec4d in;
    REFVERT *p;
    int i;
    int j;
    int num_weights;
    int chan;
    IndexWeight *q;
    Bone *bp;

    if (!fp->ref_vertex) {
        return FALSE;
    }

    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;
    if (obj->h.motion != 6) {
        t.m32 = -ap->offset_last.y;
    }
    if (ap->flags & 0x8) {
        t.m31 = -(ap->offset_last.z - ap->offset_z);
    }

    for (i = 0; i < num_refs; i++) {
        int ref_id = *refs++;

        V3D_SET(&out[i], 0.0f, 0.0f, 0.0f);
        if (ref_id >= fp->num_ref_verts) {
            continue;
        }

        p = fp->ref_vertex;
        for (j = 0; j != ref_id; j++) {
            p = (REFVERT *) ((BYTE *) p + (sizeof(REFVERT) + p->num_weights * sizeof(IndexWeight)));
        }

        V3D_SET(&in, p->x, p->y, p->z);
        num_weights = p->num_weights;
        q = (IndexWeight *) p->weights;

        chan = ap->curChan & 0x7FFF;
        bp = sp->bones;

        for (j = 0; j < num_weights; j++, q++) {
            m4_multiply(&m, &bp[q->index].channels[chan].initTM, &bp[q->index].cacheTM);
            m4_multiply(&m, &m, &t);

            v3d_transform(&v, &in, &m);
            V3D_SCALE_ADD2(&out[i], &v, q->weight);
        }
    }
    return TRUE;
}
