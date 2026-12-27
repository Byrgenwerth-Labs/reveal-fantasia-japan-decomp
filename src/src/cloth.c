// cloth.c -- the cape on the back of Mariel, the player's figure: a net of springs that hangs at nine points of her shoulders

#include "common.h"

static void update_mariel_collision_planes(WORLD *wp, ClothObject *obj);
static BOOL add_cloth_patch(ClothObject *cobj, CLOTHPARAM *p, BOOL bUseShear, BOOL bUseBend);
static void CLOTH_setup_vertices(ClothPhysEnv *cp, int nu, int nv, ModelVertex *vp, int stride);
static void PatchMarielSubModel(WORLD *wp, Object *p);

// The points of the figure that the cloth uses, by their numbers: where the cape hangs, the two sleeves, the body
static WORD m_mant_ref_indices[] = { 1, 2, 3, 4, 5, 6, 7, 21, 22 };
static WORD m_l_sleev_refs[] = { 23, 24 };
static WORD m_r_sleev_refs[] = { 25, 26 };
static WORD m_body_refs[] = { 27, 28, 29, 30, 31, 32, 33, 34 };
static CLOTHPARAM mm_param = { 9, 8, 0.1f, 0.08f, -0.2f, 1.0f, 0.002f, 32.0f, 1.0f, 32.0f, 1.0f, 19.2f, 1.0f };

/*
================
CLOTH_create

Hangs a cape with the material mat on the figure p. Only id 0 is a cape; for other ones the object stays empty.
Returns the new object, or NULL if there is no room for it.
================
*/
void *CLOTH_create(WORLD *wp, Object *p, int id, int mat)
{
    ClothObject *cobj;

    cobj = (ClothObject *) OBJ_add_object(wp->object);
    if (cobj) {
        OBJ_attach_to_parent(p, (Object *) cobj);

        cobj->h.type = OBJT_CLOTH;
        if ((cobj->pUser = ClothPhysEnv_create())) {
            cobj->h.flags |= 0x40000000;
            if ((cobj->h.id = id) == 0) {
                FIG_update(wp, p, 0.0f);
                if (add_cloth_patch(cobj, &mm_param, TRUE, TRUE)) {
                    tParticle *q;
                    int i;

                    // The points of the first row have no mass: nothing but the figure moves them
                    for (i = 0, q = ((ClothPhysEnv *) cobj->pUser)->ParticleSys; i < 9; i++) {
                        q[i].oneOverM = 0.0f;
                    }
                    ClothPhysEnv_ResetWorld(cobj->pUser);
                    ClothPhysEnv_AllocCollisionPlane(cobj->pUser, 2);
                    ClothPhysEnv_AllocSphere(cobj->pUser, 6);

                    cobj->nu = mm_param.nu;
                    cobj->nv = mm_param.nv;
                    cobj->material = mat;
                    CLOTH_create_vb(wp, cobj);
                    PatchMarielSubModel(wp, p);
                }
            }
        }
    }

    return cobj;
}

/*
================
CLOTH_destroy

Frees what belongs to the cloth. The object itself stays.
================
*/
void CLOTH_destroy(ClothObject *cobj)
{
    if (cobj->pVB) {
        Z_Free(cobj->pVB);
    }
    if (cobj->pIB) {
        Z_Free(cobj->pIB);
    }
    if (cobj->pUser) {
        ClothPhysEnv_close(cobj->pUser);
    }
    cobj->pUser = NULL;
}

/*
================
CLOTH_update

Moves the cloth on, in steps of at most a hundredth of a second. While the player walks, a wind from the front blows on it.
It stands still in menus and in the views through the player's eyes. Always returns 0.
================
*/
int CLOTH_update(WORLD *wp, ClothObject *obj)
{
    float f;
    float fTime;
    int i;
    Object *parent = (Object *) obj->h.parent;
    ClothPhysEnv *cp = obj->pUser;

    if (targeting || in_menu || in_first_person) {
        return 0;
    }

    if (obj->h.id == 0) {
        // The figure has jumped into another position: let the cloth settle
        if (obj->h.flags & 0x10) {
            obj->h.flags &= ~0x10;
            CLOTH_reset(wp, obj, 60);
        }

        if (dwTimeSlow) {
            fTime = wp->fTime * 2.0f;
        } else {
            fTime = wp->fTime;
        }

        {
            tParticle *q = cp->CurrentSys;
            vec4d *v = (vec4d *) SCRATCHPAD;

            FIG_get_refpoints_local(parent, 9, m_mant_ref_indices, v);
            for (i = 0; i < 9; i++) {
                q[i].pos = v[i];
            }
        }

        update_mariel_collision_planes(wp, obj);

        if (parent->h.motion != 6) {
            f = ((Actor *) parent->pUser)->offset_anim.y;
            if (FABS(f) > 0.0000001f) {
                cp->Pick[0] = 47;
                cp->Pick[1] = 51;
                V3D_SCALE(&cp->UserForce, &orth_axis[2], -f * 1.2f / fTime);
                cp->UserForceActive = TRUE;
            }
        }

        for (f = fTime; f > 0.0f;) {
            float dt = f;

            if (dt > 0.01f) {
                dt = 0.01f;
            }
            f -= dt;
            ClothPhysEnv_Simulate(cp, dt * 10.0f, TRUE);
        }
    }

    return 0;
}

/*
================
GetParentBoneMatrix

Puts the place and direction of the figure's first bone at the start of its movement into mp, with the y and z axes exchanged
================
*/
void GetParentBoneMatrix(matrix *mp, Object *obj)
{
    Actor *ap = obj->pUser;
    Bone *bp0 = ap->sp->children[0];
    matrix t;

    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;

    if (obj->h.motion != 6) {
        t.m32 = -ap->offset_last.y;
    }
    if (ap->flags & 0x8) {
        t.m31 = -(ap->offset_last.z - ap->offset_z);
    }

    m4_multiply(mp, &bp0->channels[ap->curChan & 0x7FFF].initTM, &bp0->cacheTM);
    m4_multiply(mp, mp, &t);
}

/*
================
CLOTH_reset

Hangs the cloth up anew and lets it settle for n steps. Always returns 0.
================
*/
int CLOTH_reset(WORLD *wp, ClothObject *obj, int n)
{
    int i;

    if (obj->h.id == 0) {
        ClothPhysEnv_ResetWorld(obj->pUser);

        {
            tParticle *q = ((ClothPhysEnv *) obj->pUser)->CurrentSys;
            vec4d *v = (vec4d *) SCRATCHPAD;
            matrix m;

            // The place of the cape at its beginning, half a unit behind the bone
            GetParentBoneMatrix(&m, (Object *) obj->h.parent);
            m.m30 -= m.m20 * 0.5f;
            m.m31 -= m.m21 * 0.5f;
            m.m32 -= m.m22 * 0.5f;

            FIG_get_refpoints_local((Object *) obj->h.parent, 9, m_mant_ref_indices, v);
            for (i = 0; i < 9; i++) {
                q[i].pos = v[i];
            }
            while (i < ((ClothPhysEnv *) obj->pUser)->ParticleCnt) {
                v3d_transform(&q[i].pos, &q[i].pos, &m);
                i++;
            }
        }

        update_mariel_collision_planes(wp, obj);

        ((ClothPhysEnv *) obj->pUser)->NeedFrontBackTest = TRUE;
        for (i = 0; i < n; i++) {
            ClothPhysEnv_Simulate(obj->pUser, 0.1f, TRUE);
        }
        ((ClothPhysEnv *) obj->pUser)->NeedFrontBackTest = FALSE;
    }

    return 0;
}

/*
================
update_mariel_collision_planes

Puts six balls where the figure's sleeves and body are now, which the cloth can't enter
================
*/
static void update_mariel_collision_planes(WORLD *wp, ClothObject *obj)
{
    Object *parent = (Object *) obj->h.parent;
    ClothPhysEnv *cp = obj->pUser;
    vec4d v[8];
    vec4d t;
    vec4d dir;

    ClothPhysEnv_ResetPlane(cp);
    ClothPhysEnv_ResetSphere(cp);

    if (FIG_get_refpoints_local(parent, 2, m_l_sleev_refs, v)) {
        V3D_MIDPOINT(&t, &v[0], &v[1]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[1]) * 1.1f);
    }

    if (FIG_get_refpoints_local(parent, 2, m_r_sleev_refs, v)) {
        V3D_MIDPOINT(&t, &v[0], &v[1]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[1]) * 1.1f);
    }

    if (FIG_get_refpoints_local(parent, 8, m_body_refs, v)) {
        V3D_MIDPOINT(&t, &v[0], &v[1]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[1]) * 1.35f);
        V3D_MIDPOINT(&t, &v[2], &v[3]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[3]) * 1.4f);
        V3D_MIDPOINT(&t, &v[4], &v[5]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[5]) * 1.5f);
        V3D_MIDPOINT(&t, &v[6], &v[7]);
        ClothPhysEnv_AddSphere(cp, &t, &dir, v3d_normalized_dir(&dir, &t, &v[7]) * 2.0f);
    }
}

/*
================
CLOTH_render

Draws the cloth from both sides, as one strip of triangles
================
*/
void CLOTH_render(WORLD *wp, ClothObject *obj)
{
    ClothPhysEnv *cp = obj->pUser;
    matrix m;

    if (targeting || in_first_person) {
        return;
    }

    CLOTH_setup_vertices(cp, obj->nu, obj->nv, (ModelVertex *) obj->pVB, sizeof(ModelVertex));
    FlushCache(WRITEBACK_DCACHE);

    OBJ_local2world_matrix(&m, (Object *) obj->h.parent);
    RenderEngine_set_matrix(0, &m);

    {
        int n;
        int nv;
        int ni;
        RenderState *prs;
        ULONG64 *tags;
        ULONG64 *q;
        DWORD base;

        nv = obj->nu * obj->nv;
        ni = (obj->nu * 2 + 2) * (obj->nv - 1) - 2;
        prs = &rs;

        RenderEngine_set_state(RS_CULLMODE, 1);
        RenderEngine_set_material(obj->material);

        n = nv * 2;
        tags = get_packet(calc_tag_size(n) + 1);

        q = UNCACHED(tags);
        q = RenderEngine_flush(q);

        base = GetVertexMem(prs, n);
        SendVertexToVU1withMPGInit(q, base, obj->pVB, n, (UINT32) VU1draw_init >> 3, TRUE);
        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);

        prs->iTop = 0;
        prs->iTopPrev = 0xFFFF;

        n = (ni + 8) / 8;
        base = GetIndexMem(prs, n);

        tags = get_packet(2);
        q = UNCACHED(tags);

        *q = DMA_TAG_REF | n | (ULONG64) (UINT32) obj->pIB << 32;
        ((UINT32 *) q)[2] = prs->iNeedWaitPrevExecution ? SCE_VIF1_SET_FLUSH(0) : 0;
        ((UINT32 *) q)[3] = SCE_VIF1_SET_UNPACK(base, n * 2, UNPACK_V4_16, 0);

        q[2] = DMA_TAG_END;
        ((UINT32 *) q)[6] = SCE_VIF1_SET_ITOP(base, 0);
        ((UINT32 *) q)[7] = SCE_VIF1_SET_MSCAL((UINT32) VU1draw_strip >> 3, 0);

        add_dma_queue(SCE_DMA_VIF1, DMA_FROM_MEMORY | DMA_CHAIN | DMA_TAGS, 0, tags);
    }

    RenderEngine_set_state(RS_CULLMODE, 3);
}

/*
================
add_cloth_patch

Makes the net of p->nu columns and p->nv rows: the first row at the figure's points, the others below it and spread out to both sides. Springs join
each point to its neighbours, with bUseShear also across, and with bUseBend to the next but one. Returns FALSE if there is no memory.
================
*/
static BOOL add_cloth_patch(ClothObject *cobj, CLOTHPARAM *p, BOOL bUseShear, BOOL bUseBend)
{
    ClothPhysEnv *cp = cobj->pUser;
    vec4d *vp;
    vec4d *x_dir;
    vec4d *z_dir;
    int num_spring;
    int i;
    int j;
    int u;
    int v;

    u = p->nu;
    v = p->nv;

    vp = Z_Alloc(u * v * sizeof(vec4d));
    if (!vp) {
        return FALSE;
    }

    FIG_get_refpoints_local((Object *) cobj->h.parent, 9, m_mant_ref_indices, vp);

    {
        vec4d s;
        vec4d t;
        int mid = u / 2;

        x_dir = &orth_axis[0];
        z_dir = &orth_axis[2];

        // The column in the middle hangs straight down
        for (j = 1; j < v; j++) {
            V3D_SCALE_ADD(&vp[j * u + mid], &vp[mid], z_dir, j * p->dv);
        }

        for (i = 1; i <= mid; i++) {
            V3D_SCALE_ADD(&s, &vp[(v - 1) * u + mid], x_dir, i * p->du);
            v3d_normalized_dir(&t, &vp[mid - i], &s);
            for (j = 1; j < v; j++) {
                V3D_SCALE_ADD(&vp[j * u + mid - i], &vp[mid - i], &t, j * p->dv);
            }

            V3D_SCALE_ADD(&s, &vp[(v - 1) * u + mid], x_dir, -p->du * i);
            v3d_normalized_dir(&t, &vp[mid + i], &s);
            for (j = 1; j < v; j++) {
                V3D_SCALE_ADD(&vp[j * u + mid + i], &vp[mid + i], &t, j * p->dv);
            }
        }
    }

    i = ClothPhysEnv_SetWorldParticles(cp, vp, u * v, p->mass);
    Z_Free(vp);
    if (!i) {
        return FALSE;
    }

    cp->UseDamping = TRUE;
    cp->Kd = p->Kd;
    cp->Gravity.y = p->gravity;

    num_spring = (u - 1) * v + u * (v - 1);
    if (bUseShear) {
        num_spring += (u - 1) * (v - 1) * 2;
    }
    if (bUseBend) {
        num_spring += (u - 1) * v + u * (v - 1);
    }
    if (!ClothPhysEnv_AllocSpring(cp, num_spring)) {
        return FALSE;
    }

    for (i = 0; i < v; i++) {
        for (j = 0; j < u - 1; j++) {
            ClothPhysEnv_AddSpring(cp, i * u + j, i * u + j + 1, p->stK, p->stD);
        }
    }
    for (i = 0; i < u; i++) {
        for (j = 0; j < v - 1; j++) {
            ClothPhysEnv_AddSpring(cp, j * u + i, (j + 1) * u + i, p->stK, p->stD);
        }
    }

    if (bUseShear) {
        for (i = 0; i < v - 1; i++) {
            for (j = 0; j < u - 1; j++) {
                ClothPhysEnv_AddSpring(cp, i * u + j, (i + 1) * u + j + 1, p->shK, p->shD);
                ClothPhysEnv_AddSpring(cp, (i + 1) * u + j, i * u + j + 1, p->shK, p->shD);
            }
        }
    }

    if (bUseBend) {
        for (i = 0; i < v; i++) {
            for (j = 0; j < u - 2; j++) {
                ClothPhysEnv_AddSpring(cp, i * u + j, i * u + j + 2, p->beK, p->beD);
            }
            ClothPhysEnv_AddSpring(cp, i * u + (u - 3), i * u + (u - 1), p->beK, p->beD);
        }
        for (i = 0; i < u; i++) {
            for (j = 0; j < v - 2; j++) {
                ClothPhysEnv_AddSpring(cp, j * u + i, (j + 2) * u + i, p->beK, p->beD);
            }
            ClothPhysEnv_AddSpring(cp, (v - 3) * u + i, (v - 1) * u + i, p->beK, p->beD);
        }
    }

    return TRUE;
}

/*
================
CreateStrippedLatticeIndexBuffer

Returns the indices of one strip of triangles over a net of nu x nv points, with their number in front. Two extra points between the rows bring
the strip back
to the first column. Returns NULL if there is no memory.
================
*/
void *CreateStrippedLatticeIndexBuffer(int nu, int nv)
{
    int i;
    int j;
    int num_idx;
    WORD *pIdx;
    void *data;

    num_idx = (nu * 2 + 2) * (nv - 1) - 2;

    data = Z_Alloc(((num_idx + 8) & ~7) * sizeof(WORD));
    pIdx = data;
    *pIdx++ = num_idx;
    for (i = 0; i < nv - 1; i++) {
        for (j = 0; j < nu; j++) {
            *pIdx++ = (i + 1) * nu + j;
            *pIdx++ = i * nu + j;
        }
        if (i < nv - 2) {
            *pIdx++ = i * nu + nu - 1;
            *pIdx++ = (i + 2) * nu;
        }
    }
    return data;
}

/*
================
CLOTH_setup_vertices

Writes the points of the cloth with their normals into vp, which are stride bytes apart. The normal of a point is the mean of those of the
triangles around it.
================
*/
static void CLOTH_setup_vertices(ClothPhysEnv *cp, int nu, int nv, ModelVertex *vp, int stride)
{
    int i;
    int j;
    int k;
    tParticle *sp;
    vec4d *q;
    vec4d *normals = (vec4d *) SCRATCHPAD;    // our name. Two for each field

    sp = cp->CurrentSys;
    q = normals;

    // Two triangles for each field of the net. A row of q has room for one field more
    for (i = 0, k = 0; i < nv - 1; i++, k += nu) {
        tParticle *t0;
        tParticle *t1;

        t0 = &sp[k];
        t1 = t0 + nu;
        for (j = 0; j < nu - 1; j++, t1++) {
            v3d_normal(&q[1], &t0[0].pos, &t0[1].pos, &t1[1].pos);
            v3d_normal(&q[0], &t0[0].pos, &t1[1].pos, &t1[0].pos);
            q += 2;
            t0++;
        }
        q += 2;
    }

    q = normals;

    // The first row: its corner, the points in between, the other corner
    vp->v = *(vec3d *) &sp->pos;
    sp++;
    V3D_MIDPOINT(&vp->n, &q[0], &q[1]);
    vp = (ModelVertex *) ((BYTE *) vp + stride);
    q += 2;
    for (j = 1; j < nu - 1; j++) {
        vp->v = *(vec3d *) &sp->pos;
        sp++;
        V3D_ADD(&vp->n, &q[-1], &q[0]);
        V3D_ADD2(&vp->n, &q[1]);
        v3d_normalize((vec4d *) &vp->n);
        vp = (ModelVertex *) ((BYTE *) vp + stride);
        q += 2;
    }
    vp->v = *(vec3d *) &sp->pos;
    sp++;
    vp->n = *(vec3d *) &q[-1];
    vp = (ModelVertex *) ((BYTE *) vp + stride);
    q += 2;

    for (i = 1; i < nv - 1; i++) {
        vp->v = *(vec3d *) &sp->pos;
        sp++;
        V3D_ADD(&vp->n, &q[-nu * 2], &q[0]);
        V3D_ADD2(&vp->n, &q[1]);
        v3d_normalize((vec4d *) &vp->n);
        q += 2;
        vp = (ModelVertex *) ((BYTE *) vp + stride);

        for (j = 1; j < nu - 1; j++) {
            vp->v = *(vec3d *) &sp->pos;
            sp++;
            V3D_ADD(&vp->n, &q[-nu * 2 - 2], &q[-nu * 2 - 1]);
            V3D_ADD2(&vp->n, &q[-nu * 2]);
            V3D_ADD2(&vp->n, &q[-1]);
            V3D_ADD2(&vp->n, &q[0]);
            V3D_ADD2(&vp->n, &q[1]);
            v3d_normalize((vec4d *) &vp->n);
            q += 2;
            vp = (ModelVertex *) ((BYTE *) vp + stride);
        }

        vp->v = *(vec3d *) &sp->pos;
        sp++;
        V3D_ADD(&vp->n, &q[-nu * 2 - 2], &q[-nu * 2 - 1]);
        V3D_ADD2(&vp->n, &q[-1]);
        v3d_normalize((vec4d *) &vp->n);
        q += 2;
        vp = (ModelVertex *) ((BYTE *) vp + stride);
    }

    // The last row
    vp->v = *(vec3d *) &sp->pos;
    sp++;
    vp->n = *(vec3d *) &q[-nu];
    vp = (ModelVertex *) ((BYTE *) vp + stride);
    q += 2;
    for (j = 1; j < nu - 1; j++) {
        vp->v = *(vec3d *) &sp->pos;
        sp++;
        V3D_ADD(&vp->n, &q[-nu * 2 - 2], &q[-nu * 2 - 1]);
        V3D_ADD2(&vp->n, &q[-nu * 2]);
        v3d_normalize((vec4d *) &vp->n);
        vp = (ModelVertex *) ((BYTE *) vp + stride);
        q += 2;
    }
    vp->v = *(vec3d *) &sp->pos;
    V3D_MIDPOINT(&vp->n, &q[-nu * 2 - 2], &q[-nu * 2 - 1]);
}

/*
================
CLOTH_create_vb

Gives the cloth its vertices and indices for the drawing. Returns FALSE if there is no memory.
================
*/
BOOL CLOTH_create_vb(WORLD *wp, ClothObject *cobj)
{
    int num_verts = cobj->nu * cobj->nv;

    cobj->pVB = Z_Alloc(num_verts * sizeof(ModelVertex));
    cobj->pIB = CreateStrippedLatticeIndexBuffer(cobj->nu, cobj->nv);

    if (!cobj->pVB || !cobj->pIB) {
        if (cobj->pVB) {
            Z_Free(cobj->pVB);
        }
        if (cobj->pIB) {
            Z_Free(cobj->pIB);
        }
        return FALSE;
    }
    return TRUE;
}

/*
================
PatchMarielSubModel

Marks the second model of the figure, so that render_animate_object leaves it out.
guess: that is the cape that the figure's own file has
================
*/
static void PatchMarielSubModel(WORLD *wp, Object *p)
{
    Figure *fp = ((Actor *) p->pUser)->fp;

    fp->model_table[1]->flags |= 0x2;
}

/*
================
mariel_set_anim

Lets the player's figure begin another movement. If that turns her back by more than 45 degrees at once, the cape is hung up anew.
================
*/
void mariel_set_anim(WORLD *wp, Object *obj, Actor *ap, int anim_id)
{
    matrix m0;
    matrix m1;

    GetParentBoneMatrix(&m0, obj);
    FIG_set_anim(obj, anim_id);

    if (!(m_mant->h.flags & 0x10)) {
        vec4d u;
        vec4d v;

        FIG_update(wp, obj, 0.0f);
        GetParentBoneMatrix(&m1, obj);

        V3D_SET(&u, m0.m02, m0.m12, m0.m22);
        V3D_SET(&v, m1.m02, m1.m12, m1.m22);
        if (V3D_DOT(&u, &v) < 0.7071068f) {
            m_mant->h.flags |= 0x10;
        }
    }
}
