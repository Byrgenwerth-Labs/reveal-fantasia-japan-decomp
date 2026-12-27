// world.c -- the world: everything that belongs to the place where the player is, how it is loaded, moved on and drawn

#include "common.h"

int cam_last_mode;

/*
================
WORLD_create

Makes the world with room for all its objects, models, materials, pictures, lights and particles. Returns NULL if there is no memory for the
world itself.
================
*/
WORLD *WORLD_create(void)
{
    WORLD *wp;

    bCameraDebug = FALSE;

    wp = Z_Alloc(sizeof(WORLD));
    if (wp) {
        memset(wp, 0, sizeof(WORLD));

        wp->font = FNT_init();
        FNT_load(wp->font, 0, &deffontfile);
        wp->window = WS_create(4);
        wp->object = OBJ_create(2048);
        wp->model = MC_create(768);
        OBJ_set_model(wp->object, wp->model);
        wp->material = MTRL_create(1024);
        wp->sky = SKYBOX_create();
        wp->fog = FOG_create();
        wp->texture = TEX_create(512);
        wp->light = LIGHT_create(64);
        wp->particle = PS_create(wp, 64);
        wp->render_list = RenderList_create(wp);
        wp->cnf = GCNF_create();
        wp->script = SCR_create(wp, 4, wp->cnf->f, wp->cnf->g);
        wp->menu = MENU_create();
        wp->fade = FADE_create();
        wp->dmapc = DMAPC_create();

        wp->active_camera = CAM_get_camera(0);

        RenderEngine_set_material_container(wp->material);
        RenderEngine_set_texture_container(wp->texture);
        RenderEngine_set_state(RS_AMBIENT, 0x404040);
        RenderEngine_set_state(RS_SPECULARENABLE, TRUE);

        FIG_init_saf();
        SKILL_init();
    }
    return wp;
}

/*
================
WORLD_close
================
*/
void WORLD_close(WORLD *wp)
{
    if (wp->rain) {
        RAIN_close(wp->rain);
    }
    if (wp->dmapc) {
        DMAPC_close(wp->dmapc);
    }
    if (wp->fade) {
        FADE_close(wp->fade);
    }
    if (wp->menu) {
        MENU_close(wp->menu);
    }
    if (wp->cnf) {
        GCNF_close(wp->cnf);
    }
    if (wp->sky) {
        SKYBOX_close(wp->sky);
    }
    if (wp->fog) {
        FOG_close(wp->fog);
    }
    if (wp->script) {
        SCR_close(wp->script);
    }
    if (wp->font) {
        FNT_rel(wp->font);
    }
    if (wp->window) {
        WS_close(wp->window);
    }
    if (wp->object) {
        OBJ_close(wp, wp->object);
    }
    if (wp->model) {
        MC_close(wp->model);
    }
    if (wp->material) {
        MTRL_close(wp->material);
    }
    if (wp->texture) {
        TEX_close(wp->texture);
    }
    if (wp->particle) {
        PS_close(wp->particle);
    }
    if (wp->render_list) {
        RenderList_close(wp->render_list);
    }
    if (wp->light) {
        LIGHT_close(wp->light);
    }
    SKILL_rel();
    Z_Free(wp);
}

/*
================
WORLD_reset

Empties the world before another place is loaded. What the player has and the state of the game stay.
================
*/
void WORLD_reset(WORLD *wp)
{
    wp->floor_link = NULL;
    SND_resettimer();
    SND_sfxreset();
    SKILL_reset();
    WHOK_reset();

    if (wp->sky) {
        SKYBOX_reset(wp->sky);
    }
    if (wp->fog) {
        FOG_reset(wp->fog);
    }
    if (wp->script) {
        SCR_reset(wp->script);
    }
    if (wp->window) {
        WS_reset(wp->window);
    }
    if (wp->object) {
        OBJ_reset(wp, wp->object);
    }
    if (wp->model) {
        MC_reset(wp->model);
    }
    if (wp->material) {
        MTRL_reset(wp->material);
    }
    if (wp->texture) {
        TEX_reset(wp->texture);
    }
    if (wp->particle) {
        PS_reset(wp->particle);
    }
    if (wp->render_list) {
        RenderList_clear(wp->render_list);
    }
    if (wp->light) {
        LIGHT_reset(wp->light);
    }
    if (wp->dmapc) {
        DMAPC_reset(wp->dmapc);
    }

    if (wp->rain) {
        RAIN_close(wp->rain);
        wp->rain = NULL;
    }

    if (wp->db_model_pool) {
        Z_Free(wp->db_model_pool);
        wp->db_model_pool = NULL;
    }
    if (wp->db_bitmap_pool) {
        Z_Free(wp->db_bitmap_pool);
        wp->db_bitmap_pool = NULL;
    }

    TCACHE_init(tcache);
    RenderEngine_remove_light_all();
    vib_reset();

    lock_player = targeting = in_menu = in_first_person = FALSE;
    dwTimeSlow = 0;
    bCloseUp = bShadowOn = FALSE;
    player_dead_entry = -1;
    n_pad_inactive = 0;
}

/*
================
WORLD_load

Loads the place in file and puts the player there, at warp_pos and turned to warp_dir, then the other figures, the camera, fog, lights and the sky.
Starts the script of the place and loads its sounds. Returns the world.
================
*/
WORLD *WORLD_load(cdDesc *file)
{
    WORLD *wp = pWorld;
    Object *q;
    int i;
    matrix m;

    WORLD_reset(wp);
    WORLD_load_database(wp, file);
    OBJ_fix_objects(wp, wp->object);

    memset(npc, 0, 32 * sizeof(Object *));

    q = load_figure_object(pWorld, 0);
    q->h.type = OBJT_ACTOR;
    q->h.motion = 1;
    q->location = warp_pos;
    m4_rotation_matrix_Y(&m, warp_dir);
    V3D_SET(&q->axis[0], m.m00, m.m01, m.m02);
    V3D_SET(&q->axis[1], m.m10, m.m11, m.m12);
    V3D_SET(&q->axis[2], m.m20, m.m21, m.m22);
    SND_animset_mdl(0, 0);
    init_to_floor(wp, q);
    npc[0] = q;
    m_mant = CLOTH_create(wp, q, 0, ((Actor *) q->pUser)->MatOffs + 7);

    for (i = 0; i < database.towndata.num_npcs; i++) {
        npcdesc *p = &database.towndata.npc[i];

        if (!(p->flags & 0x8000)) {
            q = load_figure_object(wp, p->who);
            q->h.script = p->script;
            q->h.flags = p->flags;
            if (q->h.script >= 0) {
                q->h.flags |= 0x20000000;
            }
            q->h.motion = p->motion;
            // BUG: the sounds go by the place in npc[], as in SND_animset_mdl(0, 0) for the player, so i + 1 would be right
            SND_animset_mdl(i, p->who);

            V3D_COPY3(&q->location, p);
            q->location.w = 0.0f;
            m4_rotation_matrix_Y(&m, p->angle);
            V3D_SET(&q->axis[0], m.m00, m.m01, m.m02);
            V3D_SET(&q->axis[1], m.m10, m.m11, m.m12);
            V3D_SET(&q->axis[2], m.m20, m.m21, m.m22);
            init_to_floor(wp, q);
            npc[i + 1] = q;
        }
    }

    wp->active_camera = CAM_get_camera(0);
    wp->active_camera->h.flags = 0;
    wp->active_camera->fov = 0.3926991f;
    CAM_set_depth(wp->active_camera, database.towndata.view_near_z, database.towndata.view_far_z, 16, 0xFFFF28);
    CAM_set_volume(wp->active_camera, 4000.0f, 4000.0f);
    CAM_init_viewport(wp->active_camera);
    CAM_init_follow_pc(wp->active_camera);

    {
        vec4d u;
        vec4d v;

        V3D_SET(&v, 0.0f, 1.0f, 0.0f);
        q = npc[0];
        CAM_set_target(wp->active_camera, q, &v);

        if (database.towndata.num_area) {
            wp->active_camera->mode = CAMM_FIX_LOOKAT;
            CAM_init_area(wp->active_camera, database.towndata.num_area, database.towndata.area);
        } else {
            float sign;

            wp->active_camera->mode = CAMM_FOLLOW_PC;

            // Behind the player with bCameraFromBack, otherwise in front, and 15 degrees off the level
            V3D_ADD2(&v, &q->location);
            sign = !bCameraFromBack ? -1.0f : 1.0f;
            m4_from_axisangle(&m, &q->axis[0], sign * 15.0f * 3.1415927f / 180.0f);
            v3d_rotate(&u, &q->axis[2], &m);
            V3D_SCALE_ADD2(&v, &u, sign * -4.5f);
            CAM_set_position(wp->active_camera, v.x, v.y, v.z);
        }
    }

    if (database.towndata.fog_far_z > 0.0f) {
        RenderEngine_set_state(RS_FOGENABLE, TRUE);
        RenderEngine_set_state(RS_FOGSTART, *(DWORD *) &database.towndata.fog_near_z);
        RenderEngine_set_state(RS_FOGEND, *(DWORD *) &database.towndata.fog_far_z);
        RenderEngine_set_state(RS_FOGCOLOR, database.towndata.fog_color);
    } else {
        RenderEngine_set_state(RS_FOGENABLE, FALSE);
    }

    RenderEngine_set_state(RS_AMBIENT, database.towndata.ambient);
    RenderEngine_set_state(RS_SPECULARENABLE, TRUE);
    for (i = 0; i < 3; i++) {
        if (database.towndata.light[i].Type) {
            LIGHT_add(wp->light, &database.towndata.light[i], NULL);
        }
    }

    for (i = 0; i < database.towndata.num_skybmps; i++) {
        SKYBOX_set_textures(wp->sky, wp, i, database.towndata.sky_bmp[i]);
    }

    SKILL_reload();

    if (database.towndata.script >= 0) {
        SCR_init_script(wp->script, database.towndata.script, 0, 0);
    }

    if (database.towndata.sound[0] != 0xFFFF) {
        SND_loadsrp(2, database.towndata.sound[0] + 43);
    }
    if (database.towndata.sound[1] != 0xFFFF) {
        SND_loadsrp(3, database.towndata.sound[1] + 43);
    }

    init_shadow(wp);
    return wp;
}

/*
================
WORLD_update

One step of the game, a sixtieth of a second. First come the buttons that work everywhere: the circle and the cross while the player aims, R1 and
R2 for
her two fairies, L1 to bring the camera behind her, L2 for the view through her eyes. Then everything is moved on.
Scripts and objects stand still in menus and in that view.
With flag 8184 of the game the four buttons at the front switch to a camera that the buttons move freely.
================
*/
void WORLD_update(WORLD *wp)
{
    Camera *cam = wp->active_camera;

    wp->fTime = 1.0f / 60.0f;
    wp->curTime += wp->fTime;

    // Half as fast for a while. The two flags of the game go out at its end
    if (dwTimeSlow) {
        wp->fTime = 1.0f / 120.0f;
        if (--dwTimeSlow == 0) {
            wp->cnf->f[27] &= ~0x1;
            wp->cnf->f[6] &= ~0x40;
        }
    }

    timer_value++;

    Pad0 = PAD_read(0);

    if (GCNF_FLAG(pWorld->cnf, 8184)) {
        if (Pad0->trigger & (SCE_PADL2 | SCE_PADR2 | SCE_PADL1 | SCE_PADR1)) {
            if ((Pad0->button & (SCE_PADL2 | SCE_PADR2 | SCE_PADL1 | SCE_PADR1)) == (SCE_PADL2 | SCE_PADR2 | SCE_PADL1 | SCE_PADR1)) {
                bCameraDebug = !bCameraDebug;
                if (bCameraDebug) {
                    wp->menu->ml[ML_HAPBAR].cmd = MLC_CLOSE;
                    wp->menu->ml[ML_R12BAR_R1].cmd = MLC_CLOSE;
                    wp->menu->ml[ML_R12BAR_R2].cmd = MLC_CLOSE;
                } else {
                    wp->menu->ml[ML_HAPBAR].cmd = MLC_CREATE;
                    wp->menu->ml[ML_R12BAR_R1].cmd = MLC_CREATE;
                    wp->menu->ml[ML_R12BAR_R2].cmd = MLC_CREATE;
                }
                Pad0->trigger = 0;
                Pad0->button = 0;
            }
        }
    }

    if (bCameraDebug) {
        if (Pad0->trigger & SCE_PADstart) {
            Pad0->trigger &= ~SCE_PADstart;

            if (cam_last_mode == -1) {
                cam_last_mode = cam->mode;
                cam->mode = CAMM_NONE;
            } else {
                cam->mode = cam_last_mode;
                cam_last_mode = -1;
            }
        }

        if (Pad0->button & SCE_PADR1) {
            CAM_rotate(cam, &cam->axis[0], -3.1415927f / 300.0f);
        }
        if (Pad0->button & SCE_PADR2) {
            CAM_rotate(cam, &cam->axis[0], 3.1415927f / 300.0f);
        }
        if (Pad0->button & SCE_PADL1) {
            CAM_rotate(cam, &orth_axis[1], -3.1415927f / 300.0f);
        }
        if (Pad0->button & SCE_PADL2) {
            CAM_rotate(cam, &orth_axis[1], 3.1415927f / 300.0f);
        }
        if (Pad0->button & SCE_PADRup) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[1], 0.05f);
        }
        if (Pad0->button & SCE_PADRdown) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[1], -0.05f);
        }
        if (Pad0->button & SCE_PADLleft) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[0], -0.05f);
        }
        if (Pad0->button & SCE_PADLright) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[0], 0.05f);
        }
        if (Pad0->button & SCE_PADLup) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[2], 0.05f);
        }
        if (Pad0->button & SCE_PADLdown) {
            V3D_SCALE_ADD2(&cam->location, &cam->axis[2], -0.05f);
        }

        if (cam->mode == CAMM_FIX_LOOKAT && cam->area >= 0) {
            database.towndata.area[cam->area].pos.x = cam->location.x;
            database.towndata.area[cam->area].pos.y = cam->location.y;
            database.towndata.area[cam->area].pos.z = cam->location.z;
        }

        Pad0->trigger &= 0xFA0;
    } else if (n_pad_inactive > 0) {
        n_pad_inactive--;
    } else {
        Object *p = npc[0];

        if (p) {
            if (targeting) {
                if (Pad0->trigger & SCE_PADRright) {
                    OBJ_shoot_begin(p);
                } else if (Pad0->trigger & SCE_PADRdown) {
                    OBJ_shoot_abort(p);
                }
            } else if (!lock_player && !in_menu) {
                if (in_first_person) {
                    if (cam->mode == CAMM_FIRST_PERSON && (Pad0->trigger & SCE_PADL2)) {
                        CAM_end_firstperson(wp);
                        p->h.flags &= ~0x14000000;
                        in_first_person = FALSE;
                    }
                } else if (!in_fairy_eye) {
                    switch (((Actor *) p->pUser)->action) {
                    case 0:
                    case 14:
                    case 15:
                        if (Pad0->trigger & SCE_PADR1) {
                            int sk = pWorld->cnf->eqfairy[0];

                            if (sk) {
                                SKILL_proc(sk - 1);
                            } else {
                                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                            }
                            Pad0->trigger &= 0xFF05;
                        } else if (Pad0->trigger & SCE_PADR2) {
                            int sk = pWorld->cnf->eqfairy[1];

                            if (sk) {
                                SKILL_proc(sk - 1);
                            } else {
                                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                            }
                            Pad0->trigger &= 0xFF05;
                        }
                        break;
                    }

                    if (Pad0->trigger & SCE_PADL1) {
                        if (cam->mode == CAMM_FOLLOW_PC) {
                            cam->current_tangent = cam->follow_tangent;
                            cam->mode = CAMM_GOTO_BEHIND;
                        }
                    } else if (Pad0->trigger & SCE_PADL2) {
                        if (((Actor *) p->pUser)->action == 0 && cam->mode == CAMM_FOLLOW_PC) {
                            CAM_init_firstperson(wp);
                            pause_player();
                            in_menu = FALSE;
                            in_first_person = TRUE;
                            p->h.flags |= 0x10000000;
                        }
                    }
                }
            }
        }
    }

    if (wp->cnf) {
        GCNF_update(wp->cnf);
    }

    if (!in_menu && !in_first_person) {
        if (wp->script) {
            SCR_update(wp->script);
        }
        if (wp->root_object) {
            OBJ_update(wp, wp->root_object);
        }
    }

    CAM_update(wp);
    if (wp->sky) {
        SKYBOX_update(wp, wp->sky);
    }
    if (wp->fog) {
        FOG_update(wp, wp->fog);
    }
    if (wp->particle) {
        PS_update(wp, wp->particle);
    }
    SKILL_update();

    {
        int dtime = SND_gettimer();

        if (wp->rain) {
            RAIN_update(wp->rain, dtime);
        }
        if (wp->menu) {
            MENU_update(wp->menu, wp->menu->ml, dtime);
        }
        if (wp->fade) {
            FADE_update(wp->fade, dtime);
        }
        if (wp->window) {
            WS_update(wp->window, dtime);
        }
    }

    vib_update();
    MEMC_ctrl();
    SND_ctrl(wp->fTime);
}

/*
================
WORLD_reset_time

Does nothing
================
*/
void WORLD_reset_time(WORLD *wp)
{
}

/*
================
WORLD_render

Draws one picture: the sky, the objects, the rain, and over them the fade, the menus and the windows. In a close-up only the player is drawn.
================
*/
void WORLD_render(WORLD *wp)
{
    Camera *cam = wp->active_camera;

    dma_req_call = dma_req_queued = 0;
    reset_packet();
    TCACHE_history_reset(tcache);

    RenderEngine_begin();

    if (!(cam->h.flags & 0x4000000)) {
        CAM_calc_view_matrix(cam, &cam->m_world_view);
        CAM_new_frustum(cam);

        RenderList_clear(wp->render_list);
        set_rfont_visible(TRUE);

        RenderEngine_set_state(RS_ALPHATESTENABLE, FALSE);
        RenderEngine_set_state(RS_FOGENABLE, FALSE);
        RenderEngine_set_matrix(1, &cam->m_world_view);
        RenderEngine_set_matrix(2, &cam->m_view_screen);
        RenderEngine_set_matrix(3, &cam->m_view_clip);

        if (wp->light) {
            LIGHT_setup(wp, wp->light);
        }
        if (wp->sky) {
            SKYBOX_render(wp, wp->sky);
        }

        if (database.towndata.fog_far_z > 0.0f) {
            RenderEngine_set_state(RS_FOGENABLE, TRUE);
        } else if (wp->fog) {
            FOG_set(wp, wp->fog);
        }

        if (wp->root_object) {
            if (!bCloseUp) {
                OBJ_render(wp, wp->root_object);
            } else if (npc[0]) {
                void *p = npc[0]->h.sibling;

                npc[0]->h.sibling = NULL;
                OBJ_render(wp, npc[0]);
                npc[0]->h.sibling = p;
            }
        }

        RenderList_render(wp, wp->render_list);
    }

    if (wp->rain) {
        RAIN_render(wp->rain);
    }
    if (wp->fade) {
        FADE_render(wp->fade);
    }
    if (wp->menu) {
        MENU_render(wp->menu, wp->menu->ml, 0);
    }
    if (wp->window) {
        WS_render(wp->window);
    }

    RenderEngine_end();
}
