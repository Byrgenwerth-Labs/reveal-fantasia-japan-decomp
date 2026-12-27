// renderlist.c -- draws model parts, effects and shadows in order of depth

#include "common.h"

static void RenderList_render_leaf(WORLD *wp, RenderListLeaf *r);

/*
================
RenderList_create

Returns an empty list for the world, or NULL if allocation fails. The list holds 1024 entries and the add functions assume there is room.
================
*/
RenderList *RenderList_create(WORLD *wp)
{
    RenderList *r;

    r = Z_Alloc(sizeof(RenderList));
    if (r) {
        memset(r, 0, sizeof(RenderList));
        r->wp = wp;
    }
    return r;
}

/*
================
RenderList_close

Frees the list without freeing the objects it refers to
================
*/
void RenderList_close(RenderList *r)
{
    Z_Free(r);
}

/*
================
RenderList_clear

Empties the list for reuse and clears its world pointer
================
*/
void RenderList_clear(RenderList *r)
{
    memset(r, 0, sizeof(RenderList));
}

/*
================
RenderList_insert

Inserts a leaf in the tree rooted at p. Entries at the same depth are drawn in the order they were added.
================
*/
void RenderList_insert(RenderListLeaf *p, RenderListLeaf *l)
{
    if (l->z <= p->z) {
        if (!p->left) {
            p->left = l;
        } else {
            RenderList_insert(p->left, l);
        }
    } else {
        if (!p->right) {
            p->right = l;
        } else {
            RenderList_insert(p->right, l);
        }
    }
}

/*
================
RenderList_add_submodel

Queues a model part or an effect at depth z. The object and model must stay in memory until the list is drawn.
================
*/
void RenderList_add_submodel(RenderList *r, Object *obj, SubModel *sm, float z)
{
    RenderListLeaf *l;

    l = &r->render_leaf_buff[r->num_render_list_used++];
    l->z = z;
    l->obj = obj;
    l->model = sm;
    l->left = l->right = NULL;

    if (!r->root) {
        r->root = l;
    } else {
        RenderList_insert(r->root, l);
    }
}

/*
================
RenderList_add_submodel2

Queues a model part at depth z. For an actor, pass the figure data in extra or NULL to draw the part on its own.
================
*/
void RenderList_add_submodel2(RenderList *r, Object *obj, SubModel *sm, float z, void *extra)
{
    RenderListLeaf *l;

    l = &r->render_leaf_buff[r->num_render_list_used++];
    l->z = z;
    l->obj = obj;
    l->model = sm;
    l->extra = extra;
    l->left = l->right = NULL;

    if (!r->root) {
        r->root = l;
    } else {
        RenderList_insert(r->root, l);
    }
}

/*
================
RenderList_add_shadow

Queues an actor's shadow at its own depth so it can be drawn separately from the actor
================
*/
void RenderList_add_shadow(RenderList *r, Object *obj, float z)
{
    static WORLD_OBJECT_HEADER o_shadow = { NULL, NULL, NULL, NULL, NULL, 0, OBJT_SHADOW, 0, 0, -1, 0 };
    RenderListLeaf *l;

    // All shadows share one header. The object that casts the shadow is in extra
    l = &r->render_leaf_buff[r->num_render_list_used++];
    l->z = z;
    l->obj = (Object *) &o_shadow;
    l->model = NULL;
    l->extra = obj;
    l->left = l->right = NULL;

    if (!r->root) {
        r->root = l;
    } else {
        RenderList_insert(r->root, l);
    }
}

/*
================
RenderList_render_leaf

Draws the subtree rooted at r from greatest to least z. Consecutive parts of the same object can share its transform.
================
*/
static void RenderList_render_leaf(WORLD *wp, RenderListLeaf *r)
{
    if (r->right) {
        RenderList_render_leaf(wp, r->right);
    }

    {
        Camera *cp = wp->active_camera;

        switch (r->obj->h.type) {
        case OBJT_EMITTER: {
            LPPARTICLEEMITTER p = r->obj->pUser;

            cp->render_object = r->obj;
            ParticleEmitter_Draw(p->ps, p);
            break;
        }

        case OBJT_FLARE:
            cp->render_object = r->obj;
            OBJ_flare_render(r->obj);
            break;

        case OBJT_JEWEL:
            cp->render_object = r->obj;
            OBJ_flare_render(r->obj);

            OBJ_local2world_matrix(&cp->m_local_world, r->obj);
            RenderEngine_set_matrix(0, &cp->m_local_world);
            {
                Model *mp = wp->model->model[r->obj->h.id];
                int i;
                SubModel *p;

                // BUG: p never moves on to the next submodel, so every pass draws the first one
                p = (SubModel *) (mp + 1);
                for (i = 0; i < mp->num_submodel; i++) {
                    if (mp->type == 0) {
                        RenderSubModel(p);
                    } else {
                        RenderPolySubModel(cp, p);
                    }
                }
            }
            break;

        case OBJT_WATER:
            cp->render_object = r->obj;
            OBJ_water_render(r->obj);
            break;

        case OBJT_ACTOR:
            if (cp->render_object != r->obj) {
                cp->render_object = r->obj;
                OBJ_local2world_matrix(&cp->m_local_world, r->obj);
                RenderEngine_set_matrix(0, &cp->m_local_world);
            }
            {
                Actor *ap = r->obj->pUser;

                RenderEngine_set_global_transparency(ap->transparency);
                if (r->extra) {
                    RenderFigureSubModel(ap->fp, r->model, r->extra);
                } else {
                    RenderSubModel(r->model);
                }
            }
            RenderEngine_set_global_transparency(0.0f);
            break;

        case OBJT_SHADOW:
            RenderShadow(wp, r->extra);
            break;

        default:
            if (cp->render_object != r->obj) {
                cp->render_object = r->obj;
                OBJ_local2world_matrix(&cp->m_local_world, r->obj);
                RenderEngine_set_matrix(0, &cp->m_local_world);
            }
            {
                Model *mp = wp->model->model[r->obj->h.id];

                if (mp->type == 1) {
                    if ((r->obj->h.flags & 1) && !(r->obj->h.flags & (2 | 0x10))) {
                        RenderPlanarModel(cp, r->obj, (PlanarModel *) mp, NULL);
                    } else {
                        RenderPolySubModel(cp, r->model);
                    }
                } else {
                    RenderSubModel(r->model);
                }
            }
        }
    }

    if (r->left) {
        RenderList_render_leaf(wp, r->left);
    }
}

/*
================
RenderList_render

Draws the entries from greatest to least z without emptying the list. An empty list leaves the camera's current object alone.
================
*/
void RenderList_render(WORLD *wp, RenderList *r)
{
    Camera *cam = wp->active_camera;

    if (r->root) {
        cam->render_object = NULL;
        RenderList_render_leaf(wp, r->root);
    }
}
