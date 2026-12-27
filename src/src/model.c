// model.c -- stores pointers to the world's models

#include "common.h"

/*
================
MC_create

Returns an empty container with room for max_models model pointers, or NULL if allocation fails
================
*/
ModelContainer *MC_create(int max_models)
{
    ModelContainer *p;
    int size;

    size = sizeof(ModelContainer) + max_models * sizeof(Model *);
    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_models = max_models;
    }
    return p;
}

/*
================
MC_close

Frees the container without freeing any models it holds. Call MC_reset first to release owned models.
================
*/
void MC_close(ModelContainer *mp)
{
    Z_Free(mp);
}

/*
================
MC_reset

Frees every model marked with flag 0x40, clears all slots and empties the container so the next model gets ID zero
================
*/
void MC_reset(ModelContainer *mp)
{
    int i;

    for (i = 0; i < mp->num_models_used; i++) {
        if (mp->model[i]->flags & 0x40) {
            Z_Free(mp->model[i]);
        }
        mp->model[i] = NULL;
    }
    mp->num_models_used = 0;
}

/*
================
MC_add_model

Stores a model pointer in the next slot, clears flag 0x80 on the model and returns its zero-based ID.
The container must have room for another model.
================
*/
INT32 MC_add_model(ModelContainer *mp, Model *model)
{
    int i = mp->num_models_used;

    mp->model[i] = model;
    mp->num_models_used = i + 1;
    model->flags &= 0x7F;
    return i;
}

/*
================
MC_copy_model

Unimplemented; prints a notice and returns -1
================
*/
INT32 MC_copy_model(ModelContainer *mp, INT32 id)
{
    printf("MC_copy_model: not supported yet!");
    return -1;
}
