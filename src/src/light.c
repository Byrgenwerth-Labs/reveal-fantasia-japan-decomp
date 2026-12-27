// light.c -- lights for the whole scene and for individual cells

#include "common.h"

/*
================
LIGHT_create

Returns an empty list with room for num_lights lights, or NULL if allocation fails
================
*/
LightContainer *LIGHT_create(int num_lights)
{
    LightContainer *p;
    int size;

    size = sizeof(LightContainer) + num_lights * sizeof(LIGHT);
    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_lights = num_lights;
    }
    return p;
}

/*
================
LIGHT_close

Frees the list and all its lights
================
*/
void LIGHT_close(LightContainer *lp)
{
    Z_Free(lp);
}

/*
================
LIGHT_reset

Empties the list so the next light gets ID zero. The slots keep their old contents until reused.
================
*/
void LIGHT_reset(LightContainer *lp)
{
    lp->num_lights_used = 0;
}

/*
================
LIGHT_add

Adds a copy of the light, enables it for the scene and returns the copy's address.
If supplied, pos overrides the copy's position. The list must have room for another light.
================
*/
LIGHT *LIGHT_add(LightContainer *lp, LIGHT *l, vec4d *pos)
{
    LIGHT *p;

    p = &lp->light[lp->num_lights_used++];
    *p = *l;
    if (pos) {
        p->Position = *pos;
    }
    p->flags |= 0x8000;
    return p;
}

/*
================
LIGHT_add_entry

Reserves the next slot and returns it without clearing it. The list must have room for another light.
================
*/
LIGHT *LIGHT_add_entry(LightContainer *lp)
{
    return &lp->light[lp->num_lights_used++];
}

/*
================
LIGHT_get_light

Returns the light with this ID, or NULL if no light has that ID
================
*/
LIGHT *LIGHT_get_light(LightContainer *lp, int id)
{
    if (id < 0 || id >= lp->num_lights_used) {
        return NULL;
    } else {
        return &lp->light[id];
    }
}

/*
================
LIGHT_get_id

Returns the light's slot number as its ID, or -1 if the slot is outside the current list
================
*/
int LIGHT_get_id(LightContainer *lp, LIGHT *l)
{
    int id = l - lp->light;

    if (id < 0 || id >= lp->num_lights_used) {
        return -1;
    } else {
        return id;
    }
}

/*
================
LIGHT_enable

Switches a light on or off for the next LIGHT_setup. LIGHT_append uses a separate flag for cell lights.
The caller must supply a valid ID.
================
*/
void LIGHT_enable(LightContainer *lp, int id, BOOL enable)
{
    if (enable) {
        lp->light[id].flags |= 0x8000;
    } else {
        lp->light[id].flags &= ~0x8000;
    }
}

/*
================
LIGHT_setup

Lights the scene with the first six enabled lights in the list. Type 4 lights follow the active camera's Z axis.
================
*/
void LIGHT_setup(WORLD *wp, LightContainer *lp)
{
    int i;
    int j;
    LIGHT *p;

    RenderEngine_remove_light_all();

    for (p = lp->light, i = 0, j = 0; i < lp->num_lights_used; i++, p++) {
        if (p->flags & 0x8000) {
            if (p->Type == 4) {
                p->Type = 3;
                p->Direction = wp->active_camera->axis[2];
                RenderEngine_set_light(j, p);
                p->Type = 4;
            } else {
                RenderEngine_set_light(j, p);
            }

            if (++j >= 6) {
                break;
            }
        }
    }
    lp->num_lights_set = j;
}

/*
================
LIGHT_append

Adds the cell's lights in table order until the scene has six lights or the table runs out.
Returns the previous light count for LIGHT_restore, or -1 if all six slots were already in use.
================
*/
int LIGHT_append(LightContainer *lp, int num_append, WORD *ltab)
{
    int i;
    int j;
    int k;

    k = j = lp->num_lights_set;
    if (k < 6) {
        for (i = 0; i < num_append; i++) {
            LIGHT *p = &lp->light[ltab[i]];

            if (p->flags & 0x4000) {
                RenderEngine_set_light(j, p);

                if (++j >= 6) {
                    break;
                }
            }
        }
        lp->num_lights_set = j;
        return k;
    }
    return -1;
}

/*
================
LIGHT_restore

Removes the extra lights after the cell is drawn. Pass the count returned by LIGHT_append only if it is nonnegative.
================
*/
void LIGHT_restore(LightContainer *lp, int old)
{
    if (old < lp->num_lights_set) {
        int i;

        for (i = old; i < lp->num_lights_set; i++) {
            RenderEngine_remove_light(i);
        }
        lp->num_lights_set = old;
    }
}

/*
================
InitLight

Prepares a light with white diffuse and specular colours and a range of 1000.
The coordinates give both its position and its direction. The light starts disabled.
================
*/
VOID InitLight(LIGHT *lpLight, INT32 ltType, FLOAT x, FLOAT y, FLOAT z)
{
    memset(lpLight, 0, sizeof(LIGHT));
    lpLight->Type = ltType;
    lpLight->Diffuse.a = lpLight->Diffuse.b = lpLight->Diffuse.g = lpLight->Diffuse.r = 1.0f;
    lpLight->Specular = lpLight->Diffuse;
    lpLight->Position.x = lpLight->Direction.x = x;
    lpLight->Position.y = lpLight->Direction.y = y;
    lpLight->Position.z = lpLight->Direction.z = z;
    lpLight->Attenuation0 = 1.0f;
    lpLight->Range = 1000.0f;
}
