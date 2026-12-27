// database.c -- loads a place of the game from the disc: its objects, materials, models, pictures and script

#include "common.h"

static BOOL load_objects_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size);
static void *load_models_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size);
static void *load_script_from_db(WORLD *wp, BYTE *base, ULONG offset, DWORD size);

/*
================
WORLD_load_database

Reads the file and puts what it holds into the world. Its header stays in database; the world must be empty before.
================
*/
BOOL WORLD_load_database(WORLD *wp, cdDesc *filename)
{
    DatabaseHeader *pdb = &database;
    void *data;

    memset(obj_array, 0, 512 * sizeof(Object *));
    wp->floor_link = NULL;

    data = FS_load_zfile(filename, NULL);
    memcpy(pdb, data, sizeof(DatabaseHeader));

    if (pdb->num_objects) {
        load_objects_from_db(wp, data, pdb->num_objects, pdb->object_data, pdb->object_size);
    }

    // Before the pictures: the number of the first one is added to the materials
    if (pdb->num_materials) {
        load_materials_from_db(wp, data, pdb->num_materials, pdb->material_data, pdb->material_size, wp->texture->num_textures_used);
    }

    if (pdb->num_models) {
        wp->db_model_pool = load_models_from_db(wp, data, pdb->num_models, pdb->model_data, pdb->model_size);
    }

    if (pdb->num_bitmaps) {
        wp->db_bitmap_pool = load_bitmaps_from_db(wp, data, pdb->num_bitmaps, pdb->bitmap_data, pdb->bitmap_size);
    }

    if (pdb->script_size) {
        SCR_register(wp->script, load_script_from_db(wp, data, pdb->script_data, pdb->script_size));
    }

    Z_Free(data);
    return TRUE;
}

/*
================
load_objects_from_db

Adds the objects of the file to the world. They stand in the order of their tree, and each says how deep it hangs in it. The first one becomes
the root.
An object with a number of its own from 1 to 512 also gets into obj_array, where scripts find it.
================
*/
static BOOL load_objects_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size)
{
    int i;
    int indent;
    Object *p;
    WORLD_OBJECT_HEADER *parent;
    WORLD_OBJECT_HEADER *sibling;
    dbObject *data = (dbObject *) (base + offset);

    wp->root_object = NULL;
    parent = sibling = NULL;
    indent = 0;

    for (i = 0; i < num; i++) {
        dbObject *t = &data[i];

        p = OBJ_add_object(wp->object);

        if (!wp->root_object) {
            wp->root_object = p;
        }

        if (indent < t->indent) {
            // One step down: the object before is the parent
            indent = t->indent;
            parent = (WORLD_OBJECT_HEADER *) OBJ_get_object(wp->object, i - 1);
            sibling = NULL;
        } else if (t->indent < indent) {
            do {
                sibling = parent;
                parent = sibling->parent;
                indent--;
            } while (t->indent < indent);
        }

        p->h.parent = parent;
        if (parent && !parent->child) {
            parent->child = &p->h;
        }
        if (sibling) {
            sibling->sibling = &p->h;
        }
        sibling = &p->h;

        p->h.id = t->id;
        p->h.flags = t->flags;
        p->h.script = t->script;
        if (p->h.script >= 0) {
            p->h.flags |= 0x20000000;
        }

        if (p->h.flags & 0x8000) {
            p->h.type = OBJT_CELL;
        } else {
            p->h.type = 4;
        }

        V3D_COPY3(&p->location, &t->pos);
        p->location.w = 0.0f;
        V3D_COPY3(&p->axis[0], &t->axis[0]);
        p->axis[0].w = 0.0f;
        V3D_COPY3(&p->axis[1], &t->axis[1]);
        p->axis[1].w = 0.0f;
        V3D_COPY3(&p->axis[2], &t->axis[2]);
        p->axis[2].w = 0.0f;

        // It is turned in some way
        if (V3D_DOT(&p->axis[0], &orth_axis[0]) < 0.9999999f || V3D_DOT(&p->axis[1], &orth_axis[1]) < 0.9999999f
                || V3D_DOT(&p->axis[2], &orth_axis[2]) < 0.9999999f) {
            p->h.flags |= 0x1000000;
        }

        if (p->h.type != OBJT_CELL) {
            V3D_COPY3(&p->scale, &t->scale);
            if (t->scale.x != 1.0f || t->scale.y != 1.0f || t->scale.z != 1.0f) {
                p->h.flags |= 0x80000000;
            }
        }

        {
            int n = t->u_id;

            if (n > 0) {
                p->h.user_id = n;
                if (n <= 512) {
                    obj_array[n - 1] = p;
                }
            }
        }
    }

    wp->root_object->h.flags |= 4;
    return TRUE;
}

/*
================
load_models_from_db

Copies the models out of the file and registers them. Returns the memory that they stay in.
================
*/
static void *load_models_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size)
{
    int i;
    DWORD *table;
    void *p;
    void *data;

    data = Z_Alloc(size);
    memcpy(data, base + offset, size);

    // A table with the place of each model, and one more for the end, then from the next multiple of 16 on the models
    table = data;
    p = (void *) (((UINT32) &table[num + 1] + 15) & ~15);

    for (i = 0; i < num; i++) {
        MC_add_model(wp->model, p);
        p = (BYTE *) p + (table[i + 1] - table[i]);
    }

    return data;
}

/*
================
load_materials_from_db

Adds the materials of the file. The number of a material's picture counts within the file, so TmapOffset, the number of the file's first one, is
added.
================
*/
BOOL load_materials_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size, INT TmapOffset)
{
    int i;
    MATERIAL *data = (MATERIAL *) (base + offset);

    for (i = 0; i < num; i++) {
        MATERIAL *p = MTRL_add_material(wp->material, &data[i]);

        if (p->Flags & 0x60) {
            p->TmapId += TmapOffset;
        }
    }

    return TRUE;
}

/*
================
load_bitmaps_from_db

Copies the pictures out of the file and registers them. Returns the memory that they stay in.
================
*/
void *load_bitmaps_from_db(WORLD *wp, BYTE *base, INT32 num, ULONG offset, DWORD size)
{
    int i;
    void *data;

    data = Z_Alloc(size);
    memcpy(data, base + offset, size);

    {
        PS2BMPHEADER *h = data;

        for (i = 0; i < num; i++) {
            TEX_add_texture_ps2(wp->texture, h + 1, h);
            h = (PS2BMPHEADER *) ((BYTE *) (h + 1) + h->size);
        }
    }

    return data;
}

/*
================
load_script_from_db

Returns a copy of the file's script
================
*/
static void *load_script_from_db(WORLD *wp, BYTE *base, ULONG offset, DWORD size)
{
    void *data;

    data = Z_Alloc(size);
    memcpy(data, base + offset, size);
    return data;
}
