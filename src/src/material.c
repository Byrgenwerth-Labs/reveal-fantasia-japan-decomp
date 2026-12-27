// material.c -- stores the world's materials and prepares their colours for drawing

#include "common.h"

/*
================
MTRL_create

Reserves space for a fixed number of materials. Returns the empty container or NULL if allocation fails.
================
*/
MaterialContainer *MTRL_create(int num_materials)
{
    MaterialContainer *p;
    INT32 size;

    size = num_materials * sizeof(MATERIAL) + sizeof(MaterialContainer);

    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_materials = num_materials;
    }
    return p;
}

/*
================
MTRL_close

Frees the container and all its materials in one block
================
*/
void MTRL_close(MaterialContainer *mp)
{
    Z_Free(mp);
}

/*
================
MTRL_reset

Makes all slots available again without clearing their contents. The next material goes into slot zero.
================
*/
void MTRL_reset(MaterialContainer *mp)
{
    mp->num_material_used = 0;
}

/*
================
MTRL_add_material

Stores a copy for drawing and returns a pointer to it, or NULL if the container is full.
The copy uses translucency to set both diffuse and emissive alpha.
================
*/
MATERIAL *MTRL_add_material(MaterialContainer *mp, MATERIAL *new)
{
    MATERIAL *p = NULL;

    if (mp->num_material_used < mp->num_materials) {
        p = &mp->material[mp->num_material_used++];
        *p = *new;

        p->Diffuse.a = p->Emissive.a = 1.0f - p->Translucency;

        p->Da = (int) (p->Diffuse.a * 128.0f);
        p->Dr = (int) (p->Diffuse.r * 255.0f);
        p->Dg = (int) (p->Diffuse.g * 255.0f);
        p->Db = (int) (p->Diffuse.b * 255.0f);
    }
    return p;
}

/*
================
MTRL_get_material

Returns a pointer to the material at the zero-based index mat_id without checking the bounds
================
*/
MATERIAL *MTRL_get_material(MaterialContainer *mp, int mat_id)
{
    return &mp->material[mat_id];
}

/*
================
InitMaterial

Sets the diffuse and ambient colours from the supplied RGBA values.
All other properties, including translucency, start at zero.
================
*/
VOID InitMaterial(MATERIAL *lpMtrl, FLOAT r, FLOAT g, FLOAT b, FLOAT a)
{
    memset(lpMtrl, 0, sizeof(MATERIAL));
    lpMtrl->Diffuse.r = lpMtrl->Ambient.r = r;
    lpMtrl->Diffuse.g = lpMtrl->Ambient.g = g;
    lpMtrl->Diffuse.b = lpMtrl->Ambient.b = b;
    lpMtrl->Diffuse.a = lpMtrl->Ambient.a = a;
}
