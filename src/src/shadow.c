// shadow.c -- the round shadow on the floor under the player and the figures

#include "common.h"

static int shadow_material;

/*
================
init_shadow

Makes the translucent material that all shadows share. The particle textures must have been loaded.
================
*/
void init_shadow(WORLD *wp)
{
    MATERIAL m;

    shadow_material = wp->material->num_material_used;

    InitMaterial(&m, 1.0f, 1.0f, 1.0f, 1.0f);
    m.TmapId = PS_GetTexture(wp->particle, 12);
    m.Flags = 0xC052;
    m.Translucency = 0.7f;
    MTRL_add_material(wp->material, &m);
}

/*
================
RenderShadow

Draws an actor's shadow as a level square around its shadow_pos, a little above the floor. The square's sides are three times the actor's radius.
================
*/
void RenderShadow(WORLD *wp, Object *obj)
{
    static ModelVertex Mesh[4] = {
        { { -1.0f, 0.0f, 1.0f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.0f },
        { { 1.0f, 0.0f, 1.0f }, 0.5f, { 0.0f, 1.0f, 0.0f }, 0.0f },
        { { 1.0f, 0.0f, -1.0f }, 0.5f, { 0.0f, 1.0f, 0.0f }, 0.5f },
        { { -1.0f, 0.0f, -1.0f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.5f }
    };
    matrix m;
    Actor *ap = obj->pUser;
    float size = ap->radius * 1.5f;
    SubModel sm;    // nothing reads it

    m4_set_identity(&m);
    RenderEngine_set_matrix(0, &m);
    RenderEngine_set_state(RS_LIGHTING, FALSE);

    Mesh[0].v.x = Mesh[3].v.x = ap->shadow_pos.x - size;
    Mesh[2].v.z = Mesh[3].v.z = ap->shadow_pos.z - size;
    Mesh[1].v.x = Mesh[2].v.x = ap->shadow_pos.x + size;
    Mesh[0].v.z = Mesh[1].v.z = ap->shadow_pos.z + size;
    Mesh[0].v.y = Mesh[1].v.y = Mesh[2].v.y = Mesh[3].v.y = ap->shadow_pos.y + 0.002f;

    RenderEngine_set_material(shadow_material);
    render_poly(4, Mesh);
    RenderEngine_set_state(RS_LIGHTING, TRUE);
}
