// warp.c -- fades the picture and sound effects as the player moves to a new location

#include "common.h"

static void _fadeparamdef(void);

FADEPRM w_fadeout = { { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f, 1, 0, 0, 0 };
FADEPRM w_fadein = { { 0.0f, 0.0f, 0.0f, 0.0f }, 2.0f, 1, 0, 0, 0 };

/*
================
_fadeparamdef

Restores the usual fade to black and back for the next warp
================
*/
static void _fadeparamdef(void)
{
    w_fadeout.col.r = 0.0f;
    w_fadeout.col.g = 0.0f;
    w_fadeout.col.b = 0.0f;
    w_fadeout.col.a = 1.0f;
    w_fadein.col.r = 0.0f;
    w_fadein.col.g = 0.0f;
    w_fadein.col.b = 0.0f;
    w_fadein.col.a = 0.0f;
    w_fadeout.wmode = w_fadein.wmode = 1;
    w_fadeout.cmode = w_fadein.cmode = 0;
    w_fadeout.imode = w_fadein.imode = 0;
    w_fadeout.time = 0.5f;
    w_fadein.time = 1.0f;
}

/*
================
warp_init

Starts fading out the picture and sound effects. A warp within the same map skips loading it again unless forced.
================
*/
void warp_init(void)
{
    COLORVALUE src;
    FADE *fade = pWorld->fade;

    bWarpNoUpdate = FALSE;
    bCameraFromBack = 1;
    if (current_map == next_map) {
        if (!bWarpForceUpdate) {
            bWarpNoUpdate = TRUE;
        }
    } else if ((next_map < 9 || next_map == 30) && (current_map >= 9 && current_map < 30)) {
        bCameraFromBack = 0;
    }
    last_map = current_map;
    current_map = next_map;

    SND_sfxfade(0, (int) (w_fadeout.time * 60.0f));
    src.r = fade->current.r;
    src.g = fade->current.g;
    src.b = fade->current.b;
    src.a = fade->current.a;
    FADE_set_fade_prm(fade, &w_fadeout, &src);
}

/*
================
warp_exit

Does nothing on exit. The fade-in continues during play.
================
*/
void warp_exit(void)
{
}

/*
================
warp_loop

Advances the fade-out one frame per call. When the picture fades out, the game loads the new map or moves the player
and camera within the current one. Play resumes as the picture and sound effects fade back in.
================
*/
void warp_loop(int num_ticks)
{
    WORLD *wp = pWorld;

    wp->fTime = 1.0f / 60.0f;
    wp->curTime += wp->fTime;
    Pad0 = PAD_read(0);

    if (!FADE_finished(wp->fade)) {
        int cf = wp->menu->ml[0].ctrl;

        FADE_update(wp->fade, 1);
        wp->menu->ml[0].ctrl = 0;
        MENU_update(wp->menu, wp->menu->ml, 1);
        wp->menu->ml[0].ctrl = cf;
        WORLD_render(wp);
        SND_ctrl(wp->fTime);
    } else {
        FADE *fade = wp->fade;

        if (!bWarpNoUpdate) {
            WORLD_load(&mapdata[current_map]);
        } else {
            matrix m;
            Object *q = npc[0];

            if (q) {
                vec4d u, v;

                q->h.motion = 1;
                q->location = warp_pos;
                m4_rotation_matrix_Y(&m, warp_dir);
                V3D_SET(&q->axis[0], m.m00, m.m01, m.m02);
                V3D_SET(&q->axis[1], m.m10, m.m11, m.m12);
                V3D_SET(&q->axis[2], m.m20, m.m21, m.m22);

                reset_player_action(q, q->pUser, 0, 0);
                ((Actor *) q->pUser)->floor = NULL;
                bCloseUp = FALSE;
                update_object_cell(q);

                wp->active_camera->mode = CAMM_FOLLOW_PC;
                V3D_SET(&v, 0.0f, 1.0f, 0.0f);
                CAM_set_target(wp->active_camera, q, &v);

                // Tilt the offset about the player's X axis.
                V3D_ADD2(&v, &q->location);
                m4_from_axisangle(&m, q->axis, -15.0f * 3.1415927f / 180.0f);
                v3d_rotate(&u, &q->axis[2], &m);
                V3D_SCALE_ADD2(&v, &u, 4.5f);
                CAM_set_position(wp->active_camera, v.x, v.y, v.z);
            }
            if (nWarpFunc != 0xFFFFFFFF) {
                SCR_init_script_pc(wp->script, nWarpFunc, 0, 0);
            }
        }
        nWarpFunc = 0xFFFFFFFF;
        wp->curTime = 0.0f;

        SND_sfxfade(0x4000, (int) (w_fadein.time * 60.0f));
        FADE_set_fade_prm(fade, &w_fadein, &w_fadeout.col);
        _fadeparamdef();

        if (m_mant) {
            FIG_update(wp, npc[0], 0.0f);
            CLOTH_reset(wp, (ClothObject *) m_mant, 60);
        }
        bWarpNoUpdate = bWarpForceUpdate = FALSE;
        n_pad_inactive = 4;
        _change_flag |= 0x1000;
        _new_mode = 2;
    }
}
