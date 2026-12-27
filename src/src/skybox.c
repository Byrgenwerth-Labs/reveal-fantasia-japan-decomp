// skybox.c -- the sky: a box of up to six pictures around the camera

#include "common.h"

static vec4d sv[] = {
    { -256.0f, 96.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, 256.0f, 0.0f },
    { 256.0f, -128.0f, 256.0f, 0.0f },
    { -256.0f, -128.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, -256.0f, 0.0f },
    { 256.0f, -128.0f, -256.0f, 0.0f },
    { 256.0f, -128.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, -256.0f, 0.0f },
    { -256.0f, 96.0f, -256.0f, 0.0f },
    { -256.0f, -128.0f, -256.0f, 0.0f },
    { 256.0f, -128.0f, -256.0f, 0.0f },
    { -256.0f, 96.0f, -256.0f, 0.0f },
    { -256.0f, 96.0f, 256.0f, 0.0f },
    { -256.0f, -128.0f, 256.0f, 0.0f },
    { -256.0f, -128.0f, -256.0f, 0.0f },
    { 256.0f, 96.0f, 256.0f, 0.0f },
    { -256.0f, 96.0f, 256.0f, 0.0f },
    { -256.0f, 96.0f, -256.0f, 0.0f },
    { 256.0f, 96.0f, -256.0f, 0.0f },
    { -256.0f, 96.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, 256.0f, 0.0f },
    { 256.0f, 96.0f, -256.0f, 0.0f },
    { -256.0f, 96.0f, -256.0f, 0.0f }
};
static vec4d sv_n[] = {
    { 0.0f, 0.0f, -1.0f, 0.0f },
    { -1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f }
};

/*
================
SKYBOX_create

Returns NULL if there is no memory.
================
*/
SKYBOX *SKYBOX_create(void)
{
    SKYBOX *sp = Z_Alloc(sizeof(SKYBOX));

    if (sp) {
        memset(sp, 0, sizeof(SKYBOX));
        sp->sun_height = 0.1f;
        sp->sun_size = 0.25f;
    }
    return sp;
}

/*
================
SKYBOX_close
================
*/
void SKYBOX_close(SKYBOX *sp)
{
    Z_Free(sp);
}

/*
================
SKYBOX_reset

Forgets all pictures, without giving their materials back
================
*/
void SKYBOX_reset(SKYBOX *sp)
{
    int i;

    for (i = 0; i < 6; i++) {
        sp->Materials[i] = -1;
    }
    SKYBOX_colour(sp, 1.0f, 1.0f, 1.0f);
    sp->SunBaseTexture = -1;
    sp->TexFlags = 0;
}

/*
================
SKYBOX_enable
================
*/
void SKYBOX_enable(SKYBOX *sp, BOOL bEnable)
{
    sp->enable = bEnable;
}

/*
================
SKYBOX_colour

Gives all pictures of the sky a colour of their own, 1 for each part to show them as they are
================
*/
void SKYBOX_colour(SKYBOX *sp, float r, float g, float b)
{
    int i;

    for (i = 0; i < 6; i++) {
        INT32 *p = &sp->Materials[i];

        if (*p >= 0) {
            MATERIAL *mp = MTRL_get_material(pWorld->material, *p);

            // BUG: green gets the value for blue, and g is never used
            mp->Diffuse.r = r;
            mp->Diffuse.g = b;
            mp->Diffuse.b = b;
            mp->Diffuse.a = 1.0f;
        }
    }
}

/*
================
SKYBOX_update

Does nothing
================
*/
void SKYBOX_update(WORLD *wp, SKYBOX *sp)
{
}

/*
================
SKYBOX_render

Draws the sky behind everything else: without lights, without fog in the distance and without a trace in the depth buffer
================
*/
void SKYBOX_render(WORLD *wp, SKYBOX *sp)
{
    matrix m;
    int i;

    if (sp->enable && sp->TexFlags) {
        matrix world2screen;

        m4_set_identity(&m);
        RenderEngine_set_matrix(0, &m);
        RenderEngine_set_state(RS_LIGHTING, FALSE);
        RenderEngine_set_state(RS_ZWRITEENABLE, FALSE);
        RenderEngine_set_state(RS_ZENABLE, FALSE);

        RenderEngine_get_matrix(2, &m);
        RenderEngine_get_matrix(1, &world2screen);
        m4_multiply(&world2screen, &world2screen, &m);

        for (i = 0; i < 6; i++) {
            if (sp->Materials[i] >= 0) {
                render_skyplane(wp->active_camera, &sv[i * 4], &sv_n[i], sp->Materials[i], &world2screen);
            }
        }

        RenderEngine_set_state(RS_LIGHTING, TRUE);
        RenderEngine_set_state(RS_ZWRITEENABLE, TRUE);
        RenderEngine_set_state(RS_ZENABLE, TRUE);
    }
}

/*
================
SKYBOX_set_textures

Puts a picture on one side of the sky, or on the sun for index 6, and switches the sky on. The side keeps its material when its picture changes.
================
*/
BOOL SKYBOX_set_textures(SKYBOX *sp, WORLD *wp, int index, int texture)
{
    INT32 *p;

    if (index == 6) {
        p = &sp->SunBaseTexture;
    } else {
        p = &sp->Materials[index];
    }

    if (*p < 0) {
        MATERIAL mat;

        memset(&mat, 0, sizeof(MATERIAL));
        mat.Diffuse.a = mat.Diffuse.b = mat.Diffuse.g = mat.Diffuse.r = 1.0f;
        mat.TmapId = texture;
        mat.Flags |= 0xC128;
        *p = wp->material->num_material_used;
        MTRL_add_material(wp->material, &mat);
    } else {
        MTRL_get_material(wp->material, *p)->TmapId = texture;
    }

    sp->TexFlags |= 1 << index;
    sp->enable = TRUE;
    return TRUE;
}

static float def_plane_uv[4][2] = {
    { 0.0f, 0.0f },
    { 1.0f, 0.0f },
    { 1.0f, 2.0f },
    { 0.0f, 2.0f }
};

/*
================
render_skyplane

Draws one side of the sky, a square with the corners pnts that faces norm, unless the camera is behind it. It is cut off at the first five planes
of the view.
================
*/
void render_skyplane(Camera *cam, vec4d *pnts, vec4d *norm, int mat_id, matrix *mp)
{
    int i;
    int n;
    ModelVertex *pa;
    ModelVertex *pb;
    vec4d v;

    V3D_SUB(&v, &cam->location, pnts);
    if (V3D_DOT(&v, norm) < 0.0f) {
        return;
    }

    pa = (ModelVertex *) SCRATCHPAD;
    pb = (ModelVertex *) (SCRATCHPAD + 0x200);

    for (i = 0; i < 4; i++, pnts++) {
        V3D_COPY3(&pa[i].v, pnts);
        V3D_COPY3(&pa[i].n, norm);
        pa[i].tu = def_plane_uv[i][0];
        pa[i].tv = def_plane_uv[i][1];
    }

    n = 4;
    for (i = 0; i < 5; i++) {
        ModelVertex *c;

        n = clip_poly(n, pa, &cam->w_frus[i], pb);
        if (n < 3) {
            return;
        }

        c = pa;
        pa = pb;
        pb = c;
    }
    RenderPolygon(n, pa, mat_id, mp);
}
