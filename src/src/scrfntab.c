// scrfntab.c -- script commands and their dispatch table

#include "common.h"

static char *yes_no = "はい\nいいえ";

/*
================
sel_win_common

Opens a window for n choices, one per line, with the cursor on row pos. The longest line sets the width.
Returns the window or NULL if none is free.
================
*/
WINDOW *sel_win_common(WORLD *wp, char *s, int n, int pos)
{
    WINDOW *win;
    char *p;
    int i;
    int c;
    int x;
    int y;
    int w;

    for (p = s, i = 0, w = 0; (c = *p++ & 0xFF) != 0; ) {
        if (c == '\n') {
            if (w < i) {
                w = i;
            }
            i = 0;
        } else {
            // A two-byte Shift-JIS character takes one place on the line.
            if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFB)) {
                p++;
            }
            i++;
        }
    }
    if (w < i) {
        w = i;
    }

    // The middle of the screen, which has 640 by 224 points. A character takes 20 by 12 of them, so the height is counted in half points.
    x = 640 - (w + 1) * 20;
    y = 448 - n * 24;

    if ((win = WND_open_select_window(wp->window, x / 2, y / 4, w, n))) {
        win->fontwv.sel = pos;
        WND_printf(win, s, NULL);
    }
    return win;
}

/*
================
x_askyn

Asks the player to choose Yes or No, starting on Yes. The script waits for an answer only if the window opens.
================
*/
void x_askyn(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *win;

    SCR_close_window(s->pContainer, 1);

    if ((win = sel_win_common(s->wp, yes_no, 2, 0))) {
        SCR_set_window(s->pContainer, 1, win);

        s->value = 0;
        s->flag |= SCRF_YESNO;
        s->state |= SCRS_WINDOW;
    }
}

/*
================
x_vsyncwait

Pauses this script track for the requested number of screen refreshes
================
*/
void x_vsyncwait(SCRIPT_TRACK *s, INT32 *args)
{
    s->flag |= SCRF_TIME;
    s->value = args[-1];
}

/*
================
x_select

If the window opens, the script waits for the player to pick a line.
The list must have at most 32 choices, numbered from zero.
================
*/
void x_select(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *wp;

    SCR_close_window(s->pContainer, 1);

    if ((wp = sel_win_common(s->wp, SCR_get_string(s->pContainer, args[-1]), args[-3], args[-2]))) {
        int i;

        for (i = 0; i < args[-3]; i++) {
            s->pContainer->menu_xlat[i] = i;
        }
        SCR_set_window(s->pContainer, 1, wp);

        s->value = 0;
        s->flag |= SCRF_SELECT;
        s->state |= SCRS_WINDOW;
    }
}

/*
================
x_effect

This script command does nothing
================
*/
void x_effect(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_warp

Requests a map change and sets where the player arrives. The script gives the facing direction in degrees.
================
*/
void x_warp(SCRIPT_TRACK *s, INT32 *args)
{
    next_map = args[-5];
    V3D_SET(&warp_pos, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    warp_dir = *(float *) &args[-1] * 3.1415927f / 180.0f;

    _change_flag |= 0x1000;
    _new_mode = 1;
}

/*
================
x_fade

This script command does nothing. Scripts use x_set_fade to start a fade.
================
*/
void x_fade(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_close_window

Closes the script's dialogue window and leaves the choices open
================
*/
void x_close_window(SCRIPT_TRACK *s, INT32 *args)
{
    SCR_close_window(s->pContainer, 0);
}

/*
================
x_cr

Starts a new line in the script's dialogue window if it is open
================
*/
void x_cr(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *wp;

    if ((wp = s->pContainer->win[0])) {
        FNT_cr(pWorld->font, &wp->fontdef);
    }
}

/*
================
x_start_event

Locks player control for the event. The player keeps floating or diving, but otherwise returns to the normal action.
================
*/
void x_start_event(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap;
    int next_action;

    s->state |= SCRS_EVENT;
    lock_player = TRUE;

    ap = npc[0]->pUser;
    next_action = ap->action;

    switch (next_action) {
    case 0:
    case 14:
    case 15:
        break;
    default:
        next_action = 0;
        break;
    }
    reset_player_action(npc[0], ap, next_action, 0);
}

/*
================
x_finish_event

Restores the player's saved action and returns control if this track started an event or opened a dialogue
================
*/
void x_finish_event(SCRIPT_TRACK *s, INT32 *args)
{
    if (s->state & (SCRS_EVENT | SCRS_WINDOW)) {
        s->state &= ~(SCRS_EVENT | SCRS_WINDOW);
        restore_player_action(npc[0]);
        lock_player = FALSE;
    }
}

/*
================
x_trig

Returns a bit for each button just pressed on the first controller
================
*/
void x_trig(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = Pad0->trigger;
}

/*
================
x_pad

Returns a bit for each button held down on the first controller
================
*/
void x_pad(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = Pad0->button;
}

/*
================
x_rotate_object

Turns the object by the given angle in degrees. Axes 0, 1 and 2 are the world's X, Y and Z axes.
================
*/
void x_rotate_object(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-3];    // our name
    int axis = args[-2];
    float angle = *(float *) &args[-1] * 3.1415927f / 180.0f;

    rotate_object_around_axis(p, &orth_axis[axis], angle);
}

/*
================
x_camera_mode

Changes the active camera mode. Mode 6 finds the camera area for the target.
Mode 4 starts a first-person view in the direction the player faces.
================
*/
void x_camera_mode(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    cp->mode = args[-1];

    if (cp->mode == CAMM_FIX_LOOKAT) {
        CAM_reset_area(cp);
    } else if (cp->mode == CAMM_FIRST_PERSON) {
        V3D_SET(&cp->location, npc[0]->location.x, npc[0]->location.y + 1.4f, npc[0]->location.z);
        memcpy(cp->axis, npc[0]->axis, sizeof(cp->axis));
        first_person_phi = first_person_theta = 0.0f;
    }
}

/*
================
x_camera_target

Makes the active camera follow the given NPC. The last argument sets how far above the NPC's position the camera aims.
================
*/
void x_camera_target(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    vec4d v;

    V3D_SET(&v, 0.0f, *(float *) &args[-1], 0.0f);
    CAM_set_target(cp, npc[args[-2]], &v);
}

/*
================
x_camera_pos

Places the active camera at the given coordinates without changing the direction it faces
================
*/
void x_camera_pos(SCRIPT_TRACK *s, INT32 *args)
{
    CAM_set_position(s->wp->active_camera,
            *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_camera_look_at

Aims the active camera at the given point from its current position, using the world's Y axis as up
================
*/
void x_camera_look_at(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    vec4d v;

    V3D_SET(&v, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    CAM_look_at(cp, &cp->location, &v, &orth_axis[1]);
}

/*
================
x_npc_pos

Places the NPC at the given coordinates and adjusts it to the floor. Does nothing if the NPC slot is empty.
================
*/
void x_npc_pos(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-4]];

    if (p) {
        V3D_SET(&p->location, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);

        init_to_floor(s->wp, p);
    }
}

/*
================
x_set_name

This script command does nothing
================
*/
void x_set_name(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_npc_move_to

Starts the NPC walking toward the given point. The script continues while the NPC moves.
================
*/
void x_npc_move_to(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-4]];
    vec4d v;

    V3D_SET(&v, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    OBJ_moveto(p, &v);
}

/*
================
x_wait_npc_move

Pauses this script track until the NPC finishes the move started by x_npc_move_to
================
*/
void x_wait_npc_move(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-1]];

    s->flag |= SCRF_MOVE;
    s->value = (INT32) p;
}

/*
================
x_npc_look_to

Turns the first NPC to face the second. Both NPCs must be present.
================
*/
void x_npc_look_to(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_look_to(npc[args[-2]], npc[args[-1]]);
}

/*
================
x_npc_set_flag

Sets the requested flags on the NPC and leaves its other flags alone. Does nothing if the NPC slot is empty.
================
*/
void x_npc_set_flag(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];

    if (p) {
        p->h.flags |= args[-1];
    }
}

/*
================
x_npc_distance

Returns the horizontal distance between two NPCs as a float. Both NPCs must be present.
================
*/
void x_npc_distance(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p0;
    Object *p1;
    vec2d v0;
    vec2d v1;

    p0 = npc[args[-2]];
    p1 = npc[args[-1]];

    v0.x = p0->location.x;
    v0.y = p0->location.z;
    v1.x = p1->location.x;
    v1.y = p1->location.z;
    *(float *) &s->reg = v2d_dist(&v0, &v1);
}

/*
================
x_npc_close_to

Moves the first NPC by the given distance along the line between the two NPCs, keeping its height.
Both NPCs must be present.
================
*/
void x_npc_close_to(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p0;
    Object *p1;
    vec2d v0;
    vec2d v1;
    vec2d v2;
    float d = *(float *) &args[-1];

    p0 = npc[args[-3]];
    p1 = npc[args[-2]];

    v0.x = p0->location.x;
    v0.y = p0->location.z;
    v1.x = p1->location.x;
    v1.y = p1->location.z;

    v2d_normalized_dir(&v2, &v1, &v0);
    p0->location.x += d * v2.x;
    p0->location.z += d * v2.y;
}

/*
================
x_npc_set_motion

Changes how the NPC moves if its slot is occupied. Motion 6 also puts it at the origin and aligns its axes with the world.
================
*/
void x_npc_set_motion(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];

    if (p) {
        p->h.motion = args[-1];

        if (args[-1] == 6) {
            V3D_SET(&p->location, 0.0f, 0.0f, 0.0f);
            V3D_SET(&p->axis[0], 1.0f, 0.0f, 0.0f);
            V3D_SET(&p->axis[1], 0.0f, 1.0f, 0.0f);
            V3D_SET(&p->axis[2], 0.0f, 0.0f, 1.0f);
        }
    }
}

/*
================
x_npc_set_target

Sets the first NPC's target to the second NPC, or clears it if the second slot is empty.
The first NPC must be present and needs actor data to take a target.
================
*/
void x_npc_set_target(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *q = npc[args[-2]]->pUser;

    if (q) {
        q->target = npc[args[-1]];
    }
}

/*
================
x_npc_look_at

Turns the NPC to face a point
================
*/
void x_npc_look_at(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];    // BUG: this is the point's Y. The NPC's number would be args[-4], as in x_npc_move_to()
    vec4d v;

    V3D_SET(&v, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    axis_look_at(p->axis, &p->location, &v, &orth_axis[1]);
}

/*
================
x_get_object

Returns a child of the given cell, counting from zero, or the cell itself for a negative child index.
The cell number must be nonnegative. A number past the last cell or child gives zero.
================
*/
void x_get_object(SCRIPT_TRACK *s, INT32 *args)
{
    Object *cp;
    Object *p;
    int i;

    s->reg = 0;
    if (args[-2] < num_cells) {
        cp = cell[args[-2]];
        if (args[-1] < 0) {
            s->reg = (INT32) cp;
        } else {
            for (p = (Object *) cp->h.child, i = 0; i < args[-1] && p; i++) {
                p = (Object *) p->h.sibling;
            }
            s->reg = (INT32) p;
        }
    }
}

/*
================
x_npc_reset_flag

Clears the requested flags on the NPC and leaves its other flags alone. Does nothing if the NPC slot is empty.
================
*/
void x_npc_reset_flag(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];

    if (p) {
        p->h.flags &= ~args[-1];
    }
}

/*
================
x_run

Starts another script track at the given instruction with two arguments. Returns its number, or -1 if none is free or a script can't start there.
================
*/
void x_run(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SCR_init_script_pc(s->pContainer, args[-3], args[-2], args[-1]);
}

/*
================
x_is_track_end

Returns 1 if the given script track is idle and 0 if it still has code to run
================
*/
void x_is_track_end(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = !s->pContainer->track[args[-1]].code;
}

/*
================
x_add_particle

Creates a particle emitter at the given point using the particle limit and settings from the script.
Returns the new object or zero if no object is free.
================
*/
void x_add_particle(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;

    V3D_SET(&v, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);

    s->reg = (INT32) OBJ_create_particle_object(s->wp, args[-5], &v, SCR_get_string(s->pContainer, args[-1]));
}

/*
================
x_npc_set_anim

Starts an animation at normal speed and queues the next one unless its number is negative.
The NPC must be present. Slot zero is Mariel.
================
*/
void x_npc_set_anim(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-3]];
    Actor *ap;

    ap = p->pUser;
    if (ap) {
        if (args[-3] == 0) {
            mariel_set_anim(s->wp, p, ap, args[-2]);
        } else {
            FIG_set_anim(p, args[-2]);
        }
        ap->nextChan = -1;
        ap->ratio = 1.0f;

        if (args[-1] >= 0) {
            ap->nextChan = args[-1];
            ap->flags &= ~0x4000;
        } else {
            ap->flags |= 0x4000;
        }
    }
}

/*
================
x_npc_set_next_anim

Chooses which animation plays after the current one. A negative number cancels the queued animation.
The NPC must be present.
================
*/
void x_npc_set_next_anim(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[args[-2]]->pUser;

    if (ap) {
        ap->nextChan = args[-1];
        if (args[-1] >= 0) {
            ap->flags &= ~0x4000;
        } else {
            ap->flags |= 0x4000;
        }
    }
}

/*
================
x_npc_get_anim

Returns the NPC's current animation number or -1 if it has no actor data. The NPC must be present.
================
*/
void x_npc_get_anim(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[args[-1]]->pUser;

    if (ap) {
        s->reg = ap->curChan;
    } else {
        s->reg = -1;
    }
}

/*
================
x_npc_get_anim_flag

Returns all of the NPC's actor flags or zero if it has no actor data. The NPC must be present.
================
*/
void x_npc_get_anim_flag(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[args[-1]]->pUser;

    if (ap) {
        s->reg = ap->flags;
    } else {
        s->reg = 0;
    }
}

/*
================
x_camera_get_fov

Returns the active camera's field of view in degrees as a float
================
*/
void x_camera_get_fov(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    *(float *) &s->reg = cp->fov * 360.0f / (cp->aspect * 3.1415927f);
}

/*
================
x_camera_set_fov

Sets the active camera's field of view in degrees and updates the viewport immediately
================
*/
void x_camera_set_fov(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    float d = *(float *) &args[-1];

    cp->fov = d * cp->aspect * 3.1415927f / 360.0f;
    CAM_init_viewport(cp);
}

/*
================
x_npc_set_pos_from_anim

Moves the NPC to the last horizontal position from its animation and keeps its current height.
The NPC must have actor data.
================
*/
void x_npc_set_pos_from_anim(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-1]];
    Actor *ap = p->pUser;

    p->location.x = ap->offset_last.x;
    p->location.z = ap->offset_last.y;
}

/*
================
x_particle_stop

Stops the object from emitting new particles. Other object types are ignored.
================
*/
void x_particle_stop(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-1];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->flags |= 0x4;
    }
}

/*
================
x_particle_start

Starts particle emission. A zero second argument clears the emitter's accumulated remainder.
================
*/
void x_particle_start(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        if (args[-1] == 0) {
            ((PARTICLEEMITTER *) p->pUser)->fEmissionResidue = 0.0f;
        }
        ((PARTICLEEMITTER *) p->pUser)->flags &= ~0x4;
    }
}

/*
================
x_npc_reset_figure

Marks the NPC's figure for reset. The NPC must have actor data.
================
*/
void x_npc_reset_figure(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[args[-1]]->pUser;

    ap->flags |= 0x1;
}

/*
================
x_camera_set_params

Places and aims the active camera immediately. The script gives the field of view in degrees.
================
*/
void x_camera_set_params(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    vec4d v;
    vec4d t;

    V3D_SET(&v, *(float *) &args[-7], *(float *) &args[-6], *(float *) &args[-5]);
    V3D_SET(&t, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);

    CAM_set_params(cp, &v, &t, cp->aspect * *(float *) &args[-1] * 3.1415927f / 360.0f);
}

/*
================
x_camera_interpolate

Starts a timed change of the active camera's position, aim and field of view.
The script gives the angle in degrees. This command leaves it unadjusted for the aspect ratio.
================
*/
void x_camera_interpolate(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d t;
    vec4d v;

    V3D_SET(&v, *(float *) &args[-7], *(float *) &args[-6], *(float *) &args[-5]);
    V3D_SET(&t, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);

    CAM_interpolate(s->wp->active_camera, *(float *) &args[-8], &v, &t,
            *(float *) &args[-1] * 3.1415927f / 360.0f);
}

/*
================
x_camera_set_params_max

Places and aims the active camera immediately. The script gives both points in X, Z, Y order and the field of view in degrees.
================
*/
void x_camera_set_params_max(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    vec4d v;
    vec4d t;

    V3D_SET(&v, *(float *) &args[-7], *(float *) &args[-5], *(float *) &args[-6]);
    V3D_SET(&t, *(float *) &args[-4], *(float *) &args[-2], *(float *) &args[-3]);

    CAM_set_params(cp, &v, &t, *(float *) &args[-1] * 1.3f * 3.1415927f / 360.0f / cp->aspect);
}

/*
================
x_camera_interpolate_max

Starts a timed camera move. The duration comes first, followed by the position, aim point and field of view
in the same order and units as x_camera_set_params_max.
================
*/
void x_camera_interpolate_max(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    vec4d v;
    vec4d t;

    V3D_SET(&v, *(float *) &args[-7], *(float *) &args[-5], *(float *) &args[-6]);
    V3D_SET(&t, *(float *) &args[-4], *(float *) &args[-2], *(float *) &args[-3]);

    CAM_interpolate(cp, *(float *) &args[-8], &v, &t,
            *(float *) &args[-1] * 1.3f * 3.1415927f / 360.0f / cp->aspect);
}

/*
================
x_npc_add_particle

This script command does nothing
================
*/
void x_npc_add_particle(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_npc_particle_rotate

This script command does nothing
================
*/
void x_npc_particle_rotate(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_show_menu

Asks the game to show the selected menus. Bits 0 through 31 select menus 1 through 32.
================
*/
void x_show_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            MENU_setcmd(s->wp->menu, i + 1, MLC_SHOW);
        }
    }
}

/*
================
x_hide_menu

Asks the game to hide the selected menus. Bits 0 through 31 select menus 1 through 32.
================
*/
void x_hide_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            MENU_setcmd(s->wp->menu, i + 1, MLC_HIDE);
        }
    }
}

/*
================
x_open_talk_window

This script command does nothing
================
*/
void x_open_talk_window(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_npc_turn_to

Starts a turn toward the second NPC's current position, ignoring the difference in height.
The last argument gives the duration. Both NPCs must be present and the first needs actor data to turn.
================
*/
void x_npc_turn_to(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-3]];
    Object *q = npc[args[-2]];
    Actor *ap = p->pUser;

    if (ap) {
        vec4d to;
        vec4d axis[3];

        quat_from_orientation(&ap->u.i.i_start_q, p->axis);

        V3D_SET(&to, q->location.x, p->location.y, q->location.z);
        axis_look_at(axis, &p->location, &to, &orth_axis[1]);
        quat_from_orientation(&ap->u.i.i_target_q, axis);

        ap->inter_t = 0.0f;
        ap->inter_t_len = *(float *) &args[-1];
        p->h.motion = 7;
    }
}

/*
================
x_reset_time

Requests a reset of the world clock
================
*/
void x_reset_time(SCRIPT_TRACK *s, INT32 *args)
{
    WORLD_reset_time(s->wp);
}

/*
================
x_obj_from_npc

Returns the object in the given NPC slot or zero if the slot is empty
================
*/
void x_obj_from_npc(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = (INT32) npc[args[-1]];
}

/*
================
x_npc_turn

Turns the NPC by the given number of whole degrees around the world's Y axis. The last argument sets the duration.
The NPC must be present and needs actor data to turn.
================
*/
void x_npc_turn(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-3]];
    Actor *ap = p->pUser;

    if (ap) {
        matrix m;
        vec4d axis[3];

        quat_from_orientation(&ap->u.i.i_start_q, p->axis);
        m4_from_axisangle(&m, &orth_axis[1], args[-2] * 3.1415927f / 180.0f);
        m4_rotate_vector(&m, axis, p->axis, 3);
        quat_from_orientation(&ap->u.i.i_target_q, axis);

        ap->inter_t = 0.0f;
        ap->inter_t_len = *(float *) &args[-1];
        p->h.motion = 7;
    }
}

/*
================
x_npc_get_motion

Returns the NPC's current motion number. The NPC must be present.
================
*/
void x_npc_get_motion(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = npc[args[-1]]->h.motion;
}

/*
================
x_effector

Creates an effector of the requested type and returns its object or zero if no object is free.
A parent of zero or -1 attaches it to the root of the world.
================
*/
void x_effector(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = (INT32) CreateEffector(s->wp, args[-2], (Object *) args[-1]);
}

/*
================
x_effector_add_key

Replaces the effector's position and rotation keyframes and restarts its clock.
A zero or negative index clears the corresponding set of keyframes.
================
*/
void x_effector_add_key(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-3])->pUser;

    AsePosKey_create(&p->u.k, args[-2] > 0 ? (INT32 *) SCR_get_string(s->pContainer, args[-2]) + 1 : NULL);
    AseRotKey_create(&p->u.k, args[-1] > 0 ? (INT32 *) SCR_get_string(s->pContainer, args[-1]) + 1 : NULL);

    p->inter_t = 0.0f;
}

/*
================
x_effector_target

Chooses the object the effector acts on. For keyframe animation, -1 selects the active camera and zero clears the target.
================
*/
void x_effector_target(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-2])->pUser;

    p->pTarget = (Object *) args[-1];
}

/*
================
x_set_window_param

Saves the position and size of a dialogue window for use with x_set_window_id. The layout number must be 0 to 7.
================
*/
void x_set_window_param(SCRIPT_TRACK *s, INT32 *args)
{
    SCR_set_window_param(s->pContainer, args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_set_window_id

Selects which of the script's eight layouts to use for new dialogue windows
================
*/
void x_set_window_id(SCRIPT_TRACK *s, INT32 *args)
{
    s->pContainer->win_id = args[-1];
}

/*
================
x_camera_orientation_max

Sets the active camera's orientation from a rotation axis and an angle in radians.
Converts from Max coordinates by swapping Y and Z and reversing the viewing direction.
================
*/
void x_camera_orientation_max(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    matrix m;
    vec4d v;

    V3D_SET(&v, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    m4_from_axisangle(&m, &v, *(float *) &args[-1]);

    V3D_SET(&cp->axis[0], m.m00, m.m20, m.m10);
    V3D_SET(&cp->axis[1], m.m01, m.m21, m.m11);
    V3D_SET(&cp->axis[2], -m.m02, -m.m22, -m.m12);
}

/*
================
x_camera_orientation

Sets the active camera's orientation from a rotation axis in world coordinates and an angle in radians
================
*/
void x_camera_orientation(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    matrix m;
    vec4d v;

    V3D_SET(&v, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    m4_from_axisangle(&m, &v, *(float *) &args[-1]);

    V3D_SET(&cp->axis[0], m.m00, m.m10, m.m20);
    V3D_SET(&cp->axis[1], m.m01, m.m11, m.m21);
    V3D_SET(&cp->axis[2], m.m02, m.m12, m.m22);
}

/*
================
x_camera_pos_max

Places the active camera at the given point. The script gives the coordinates in X, Z, Y order.
================
*/
void x_camera_pos_max(SCRIPT_TRACK *s, INT32 *args)
{
    CAM_set_position(s->wp->active_camera,
            *(float *) &args[-3], *(float *) &args[-1], *(float *) &args[-2]);
}

/*
================
x_camera_set_fov_rad

Sets the active camera's field of view in radians and updates the viewport immediately
================
*/
void x_camera_set_fov_rad(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    float d = *(float *) &args[-1];

    cp->fov = d * cp->aspect;
    CAM_init_viewport(cp);
}

/*
================
x_npc_bitmap

Changes the texture on one of the NPC's materials. The script numbers both materials and textures relative to that NPC.
================
*/
void x_npc_bitmap(SCRIPT_TRACK *s, INT32 *args)
{
    WORLD *wp = s->wp;
    Object *p = npc[args[-3]];
    MATERIAL *mp;    // our name

    mp = MTRL_get_material(wp->material, ((Actor *) p->pUser)->MatOffs + args[-2]);
    mp->TmapId = ((Actor *) p->pUser)->TmapOffs + args[-1];
}

/*
================
x_effector_fov_setting

Sets up a change in the camera's field of view and restarts the effector's clock.
The script gives a time and an angle for each end of the change.
================
*/
void x_effector_fov_setting(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;
    Effector *p = ((Object *) args[-5])->pUser;

    p->u.f.start_time = args[-4];
    p->u.f.start_fov = cp->aspect * *(float *) &args[-3];
    p->u.f.target_time = args[-2];
    p->u.f.target_fov = cp->aspect * *(float *) &args[-1];

    p->inter_t = 0.0f;
}

/*
================
x_effector_set_parent

Moves the effector to a new parent. A parent of zero attaches it to the root of the world.
================
*/
void x_effector_set_parent(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.parent) {
        OBJ_unlink(p);
    }

    if (args[-1] == 0) {
        OBJ_attach_to_parent(s->wp->root_object, p);
    } else {
        OBJ_attach_to_parent((Object *) args[-1], p);
    }
}

/*
================
x_npc_get_effector

Returns the first effector of the requested type among the NPC's direct children or zero if none matches.
The NPC must be present.
================
*/
void x_npc_get_effector(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];
    Object *q;

    s->reg = 0;
    for (q = (Object *) p->h.child; q; q = (Object *) q->h.sibling) {
        if (q->h.type != OBJT_EFFECTOR) {
            continue;
        }
        if (q->pUser && ((Effector *) q->pUser)->e_type == args[-1]) {
            s->reg = (INT32) q;
            break;
        }
    }
}

/*
================
x_effector_destroy

Removes the effector from the world if it has no children
================
*/
void x_effector_destroy(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_remove_object(s->wp->object, (Object *) args[-1]);
}

/*
================
x_effector_set_flyer

Restarts the flyer's vertical motion with the given height, period scale and amplitude
================
*/
void x_effector_set_flyer(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-4])->pUser;

    p->u.fl.fly_height = *(float *) &args[-3];
    p->u.fl.fly_period_scale = *(float *) &args[-2];
    p->u.fl.fly_amplitude = *(float *) &args[-1];
    p->u.fl.fly_period = p->u.fl.fly_elevation = 0.0f;
}

/*
================
x_effector_flyer_height

Changes the flyer's height without restarting its motion
================
*/
void x_effector_flyer_height(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-2])->pUser;

    p->u.fl.fly_height = *(float *) &args[-1];
}

/*
================
x_volume_fog

Sets the radius, reference distance and centre of the fog. The last three arguments give red, green and blue, one byte each.
================
*/
void x_volume_fog(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;
    DWORD c;

    V3D_SET(&v, *(float *) &args[-6], *(float *) &args[-5], *(float *) &args[-4]);
    c = ((BYTE) args[-1] << 16) | ((BYTE) args[-2] << 8) | (BYTE) args[-3];
    FOG_set_attribute(s->wp->fog, &v, c, *(float *) &args[-8], *(float *) &args[-7]);
}

/*
================
x_effector_translate

Starts a timed move from the parent's current position to the given point. Does nothing if the effector has no parent.
================
*/
void x_effector_translate(SCRIPT_TRACK *s, INT32 *args)
{
    Object *q;
    Object *ep = (Object *) args[-5];
    Effector *p = ep->pUser;

    if ((q = (Object *) ep->h.parent)) {
        p->u.u.prev_translation = q->location;
        V3D_COPY3(&p->u.u.inter_start_pos, &q->location);

        p->u.u.inter_target_pos.x = *(float *) &args[-3];
        p->u.u.inter_target_pos.y = *(float *) &args[-2];
        p->u.u.inter_target_pos.z = *(float *) &args[-1];

        p->inter_t_len = *(float *) &args[-4];
        p->inter_t = 0.0f;
    }
}

/*
================
x_effector_rotate

Starts a timed turn by the given number of degrees relative to the parent's current orientation.
Axes 0, 1 and 2 select the world's X, Y and Z axes. Does nothing if the effector has no parent.
================
*/
void x_effector_rotate(SCRIPT_TRACK *s, INT32 *args)
{
    Object *q;
    Object *ep = (Object *) args[-4];
    Effector *p = ep->pUser;

    if ((q = (Object *) ep->h.parent)) {
        vec4d axis[3];
        matrix m;

        quat_from_orientation(&p->u.u.inter_start_q, q->axis);
        p->u.u.prev_rotation = p->u.u.inter_start_q;

        m4_from_axisangle(&m, &orth_axis[args[-2]], *(float *) &args[-1] * 3.1415927f / 180.0f);
        m4_rotate_vector(&m, axis, q->axis, 3);
        quat_from_orientation(&p->u.u.inter_target_q, axis);

        p->inter_t_len = *(float *) &args[-3];
        p->inter_t = 0.0f;
    }
}

/*
================
x_effector_rotate_orientation

Starts a timed turn from the parent's current orientation. The axis and angle in radians specify the final orientation.
Does nothing if the effector has no parent.
================
*/
void x_effector_rotate_orientation(SCRIPT_TRACK *s, INT32 *args)
{
    Object *q;
    Object *ep = (Object *) args[-6];
    Effector *p = ep->pUser;

    if ((q = (Object *) ep->h.parent)) {
        vec4d v;

        quat_from_orientation(&p->u.u.inter_start_q, q->axis);
        p->u.u.prev_rotation = p->u.u.inter_start_q;

        v.x = *(float *) &args[-4];
        v.y = *(float *) &args[-3];
        v.z = *(float *) &args[-2];
        v.w = *(float *) &args[-1];
        quat_from_axis_angle(&p->u.u.inter_target_q, &v.x);

        p->inter_t_len = *(float *) &args[-5];
        p->inter_t = 0.0f;
    }
}

/*
================
x_load_saf

Replaces the NPC's event animations and sets up their sound effects. The NPC must be present and have a figure.
================
*/
void x_load_saf(SCRIPT_TRACK *s, INT32 *args)
{
    load_figure_animation2(npc[args[-2]], args[-1]);
    SND_animset_saf(args[-2], args[-1]);
}

/*
================
x_get_value

Returns the value of the script's global variable at the given index
================
*/
void x_get_value(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = s->pGlobals[args[-1]];
}

/*
================
x_set_value

Stores the second argument in the script's global variable indexed by the first
================
*/
void x_set_value(SCRIPT_TRACK *s, INT32 *args)
{
    s->pGlobals[args[-2]] = args[-1];
}

/*
================
x_iadd

Returns the sum of two integers
================
*/
void x_iadd(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = args[-2] + args[-1];
}

/*
================
x_isub

Subtracts the second integer from the first and returns the difference
================
*/
void x_isub(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = args[-2] - args[-1];
}

/*
================
x_fadd

Returns the sum of two floats
================
*/
void x_fadd(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = *(float *) &args[-2] + *(float *) &args[-1];
}

/*
================
x_fsub

Subtracts the second float from the first and returns the difference
================
*/
void x_fsub(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = *(float *) &args[-2] - *(float *) &args[-1];
}

/*
================
x_imul

Returns the product of two integers
================
*/
void x_imul(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = args[-2] * args[-1];
}

/*
================
x_idiv

Returns the first integer divided by the second, rounding toward zero. The divisor must be nonzero.
================
*/
void x_idiv(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = args[-2] / args[-1];
}

/*
================
x_fmul

Returns the product of two floats
================
*/
void x_fmul(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = *(float *) &args[-2] * *(float *) &args[-1];
}

/*
================
x_fdiv

Returns the first float divided by the second. The divisor must be nonzero.
================
*/
void x_fdiv(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = *(float *) &args[-2] / *(float *) &args[-1];
}

/*
================
x_itof

Returns the script's integer argument as a float
================
*/
void x_itof(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = args[-1];
}

/*
================
x_ftoi

Returns the float as an integer, rounding toward zero
================
*/
void x_ftoi(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = *(float *) &args[-1];
}

/*
================
x_release_saf

Frees the NPC's event animations loaded by x_load_saf. The NPC must be present and have a figure.
An NPC in motion 6 returns to motion 2 and animation 0.
================
*/
void x_release_saf(SCRIPT_TRACK *s, INT32 *args)
{
    release_figure_animation(npc[args[-1]]);
}

/*
================
x_get_hp

Returns the player's current HP
================
*/
void x_get_hp(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->hp;
}

/*
================
x_set_hp

Sets the player's HP, limiting it to the range from zero to the player's maximum HP
================
*/
void x_set_hp(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->hp = MIN(MAX(args[-1], 0), pWorld->cnf->mhp);
}

/*
================
x_get_ap

Returns the player's current AP
================
*/
void x_get_ap(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->ap;
}

/*
================
x_set_ap

Sets the player's AP, limiting it to the range from zero to the player's maximum AP
================
*/
void x_set_ap(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->ap = MIN(MAX(args[-1], 0), pWorld->cnf->map);
}

/*
================
x_get_maxap

Returns the player's maximum AP
================
*/
void x_get_maxap(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->map;
}

/*
================
x_set_maxap

Sets the player's maximum AP, limiting it to the range from 0 to 100. The player's current AP stays unchanged.
================
*/
void x_set_maxap(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->map = MIN(MAX(args[-1], 0), 100);
}

/*
================
x_get_credit

Returns the amount of money the player has
================
*/
void x_get_credit(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->credit;
}

/*
================
x_set_credit

Sets the player's money, limiting the amount to the range from 0 to 9999
================
*/
void x_set_credit(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->credit = MIN(MAX(args[-1], 0), 9999);
}

/*
================
x_get_equipfairy

Returns the number of the fairy equipped in slot 0 or 1, or -1 if the slot is empty
================
*/
void x_get_equipfairy(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->eqfairy[args[-1]] - 1;
}

/*
================
x_set_equipfairy

Equips a fairy in slot 0 or 1. The second argument is the fairy number, counting from zero, or -1 to clear the slot.
================
*/
void x_set_equipfairy(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->eqfairy[args[-2]] = args[-1] + 1;
}

/*
================
x_get_material

Returns how many units of the given material the player has. The inventory slot must be 0 to 63.
================
*/
void x_get_material(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->mater[args[-1]];
}

/*
================
x_set_material

Sets the quantity of a material in the player's inventory. The first argument selects a slot from 0 to 63.
The second gives the quantity, limited to the range from 0 to 99.
================
*/
void x_set_material(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->cnf->mater[args[-2]] = MIN(MAX(args[-1], 0), 99);
}

/*
================
x_bgm_entry

Queues the next background track with the requested playback mode, volume, reverb, pitch, tempo and mute settings
================
*/
void x_bgm_entry(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgment2(args[-7], args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_sfx_reset

Stops persistent 2D and 3D sound effects and resets the sounds assigned to animations
================
*/
void x_sfx_reset(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxreset();
}

/*
================
x_sfx_reverb

Sets the reverb level for sound effects
================
*/
void x_sfx_reverb(SCRIPT_TRACK *s, INT32 *args)
{
    sndctrl.rev1 = args[-1];
}

/*
================
x_sfx_inst2d

Plays a sound effect with the requested stereo pan. The script gets no group number for later changes.
================
*/
void x_sfx_inst2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxplay2d_inst2(args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_sfx_perm2d

Starts a persistent 2D sound effect and returns the group number the script uses to adjust or stop it
================
*/
void x_sfx_perm2d(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SND_sfxplay2d_perm2(args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
    SND_sfxset(s->reg);
}

/*
================
x_sfx_stop2d

Stops a 2D sound effect by the group number returned by x_sfx_perm2d
================
*/
void x_sfx_stop2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxstop2d_perm(args[-1]);
}

/*
================
x_sfx_inst3d

Plays a 3D sound effect without returning a group number. The first three arguments select the source and the fourth selects the sound.
================
*/
void x_sfx_inst3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxplay3d_inst2(args[-8], args[-7], args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_sfx_perm3d

Starts a persistent sound effect at an object and returns the group number the script uses to adjust or stop it
================
*/
void x_sfx_perm3d(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SND_sfxplay3d_perm2(args[-8], args[-7], args[-6], args[-5], args[-4], args[-3], args[-2], args[-1]);
    SND_sfxset(s->reg);
}

/*
================
x_sfx_stop3d

Stops a 3D sound effect by the group number returned by x_sfx_perm3d
================
*/
void x_sfx_stop3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxstop3d_perm(args[-1]);
}

/*
================
x_vox_play2d

Plays the requested voice clip without tying it to an object
================
*/
void x_vox_play2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_voxplay(args[-1]);
}

/*
================
x_vox_play3d

Plays a voice clip at an object. The script gives the mode, object, vertex and clip number in that order.
================
*/
void x_vox_play3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_voxplay_3d(args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_vox_stop

Asks the sound system to stop the current voice clip
================
*/
void x_vox_stop(SCRIPT_TRACK *s, INT32 *args)
{
    SND_voxstop(0);
}

/*
================
x_sell_reset

This script command does nothing
================
*/
void x_sell_reset(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_sell_append

This script command does nothing
================
*/
void x_sell_append(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_sell_items

Returns zero to the script without selling anything
================
*/
void x_sell_items(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = 0;
}

/*
================
x_bann_topmenu

Sets whether the player can open the top menu
================
*/
void x_bann_topmenu(SCRIPT_TRACK *s, INT32 *args)
{
    MENU_ban(s->wp->menu, args[-1]);
}

/*
================
x_open_menu

Asks the game to open the selected menus. Bits 0 through 31 select menus 1 through 32.
================
*/
void x_open_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            MENU_setcmd(s->wp->menu, i + 1, MLC_CREATE);
        }
    }
}

/*
================
x_close_menu

Asks the game to close the selected menus. Bits 0 through 31 select menus 1 through 32.
================
*/
void x_close_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            MENU_setcmd(s->wp->menu, i + 1, MLC_CLOSE);
        }
    }
}

/*
================
x_proc_menu

Enables player input for the selected menus. Bits 0 through 31 select menus 1 through 32.
================
*/
void x_proc_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            s->wp->menu->ml[i + 1].ctrl = 1;
        }
    }
}

/*
================
x_sync_menu

Returns the combined control flags of the selected menus. Zero means none still has control.
================
*/
void x_sync_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    s->reg = 0;

    for (i = 0; i < 32; i++) {
        if ((args[-1] >> i) & 1) {
            s->reg |= s->wp->menu->ml[i + 1].ctrl;
        }
    }
}

/*
================
x_result_menu

Returns a value from the lowest numbered menu selected by the first argument, or zero if no menu is selected.
The second argument selects a slot from 0 to 7.
================
*/
void x_result_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-2] >> i) & 1) {
            s->reg = s->wp->menu->ml[i + 1].post[args[-1]];
            return;
        }
    }
    s->reg = 0;
}

/*
================
x_bgm_volume

Sets the volume of the background music
================
*/
void x_bgm_volume(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgmvolume(args[-1]);
}

/*
================
x_bgm_pitch

Sets the pitch of the background music
================
*/
void x_bgm_pitch(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgmpitch(args[-1]);
}

/*
================
x_bgm_tempo

Sets the tempo of the background music
================
*/
void x_bgm_tempo(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgmtempo(args[-1]);
}

/*
================
x_bgm_reverb

Sets the reverb level for the background music
================
*/
void x_bgm_reverb(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgmreverb(args[-1]);
}

/*
================
x_bgm_mute

Changes the mute setting for the background music
================
*/
void x_bgm_mute(SCRIPT_TRACK *s, INT32 *args)
{
    SND_bgmmute(args[-1]);
}

/*
================
x_post_menu

Stores a value for the lowest numbered menu selected by the first argument. The second argument selects a slot from 0 to 7.
================
*/
void x_post_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-3] >> i) & 1) {
            s->wp->menu->ml[i + 1].post[args[-2]] = args[-1];
            return;
        }
    }
}

/*
================
x_move_menu

Sets the position and size of each selected menu. The second argument chooses which of X, Y, Z, width and height to change.
================
*/
void x_move_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-7] >> i) & 1) {
            MENUROOT *mt = pWorld->menu;
            MENULIST *ml = &mt->ml[i + 1];
            int f = args[-6];

            if (f & MLF_X) {
                ml->x = args[-5] * 16 + 0x6C00;
            }
            if (f & MLF_Y) {
                ml->y = args[-4] * 8 + 0x7900;
            }
            if (f & MLF_Z) {
                ml->z = args[-3];
            }
            if (f & MLF_W) {
                ml->w = args[-2];
            }
            if (f & MLF_H) {
                ml->h = args[-1];
            }
            ml->f |= f & (MLF_X | MLF_Y | MLF_Z | MLF_W | MLF_H);
        }
    }
}

/*
================
x_set_fade

Starts a screen fade. The script gives the duration, then the starting and ending colours as four floats each in RGBA order.
================
*/
void x_set_fade(SCRIPT_TRACK *s, INT32 *args)
{
    COLORVALUE src;
    COLORVALUE dst;

    FADE_change(s->wp->fade, 1, 0);
    s->wp->fade->interp_type = 0;

    src.r = *(float *) &args[-8];
    src.g = *(float *) &args[-7];
    src.b = *(float *) &args[-6];
    src.a = *(float *) &args[-5];

    dst.r = *(float *) &args[-4];
    dst.g = *(float *) &args[-3];
    dst.b = *(float *) &args[-2];
    dst.a = *(float *) &args[-1];

    FADE_set_fade(s->wp->fade, &dst, &src, *(float *) &args[-9]);
}

/*
================
x_is_fade_finished

Returns 1 when the screen fade is complete and 0 while it is in progress
================
*/
void x_is_fade_finished(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = FADE_finished(s->wp->fade);
}

/*
================
x_fade_enable

Enables or disables the screen fade without restarting it
================
*/
void x_fade_enable(SCRIPT_TRACK *s, INT32 *args)
{
    FADE_enable(s->wp->fade, args[-1]);
}

/*
================
x_col_menu

Changes the requested colour channels of each selected menu. The last argument packs red in the lowest byte and alpha in the highest.
================
*/
void x_col_menu(SCRIPT_TRACK *s, INT32 *args)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((args[-3] >> i) & 1) {
            MENUROOT *mt = pWorld->menu;
            MENULIST *ml = &mt->ml[i + 1];
            int f = args[-2];
            UINT32 col = args[-1];

            if (f & MLF_R) {
                ml->r = col;
            }
            if (f & MLF_G) {
                ml->g = col >> 8;
            }
            if (f & MLF_B) {
                ml->b = col >> 16;
            }
            if (f & MLF_A) {
                ml->a = col >> 24;
            }
            ml->f |= f & (MLF_R | MLF_G | MLF_B | MLF_A);
        }
    }
}

/*
================
x_sfx_loadfile

This script command does nothing
================
*/
void x_sfx_loadfile(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_ease

Returns a float that eases motion in and out as the input goes from 0 to 1. The input is not clamped.
================
*/
void x_ease(SCRIPT_TRACK *s, INT32 *args)
{
    float t = *(float *) &args[-1];

    *(float *) &s->reg = t * t * (3.0f - (t + t));
}

/*
================
x_sin

Returns the sine of an angle as a float. The script gives the angle in degrees.
================
*/
void x_sin(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = f_sin(*(float *) &args[-1] * 3.1415927f / 180.0f);
}

/*
================
x_cos

Returns the cosine of an angle as a float. The script gives the angle in degrees.
================
*/
void x_cos(SCRIPT_TRACK *s, INT32 *args)
{
    *(float *) &s->reg = f_cos(*(float *) &args[-1] * 3.1415927f / 180.0f);
}

/*
================
x_effector_attach_index

Sets the three reference indices for an attachment. Only the low 16 bits of each index are used.
================
*/
void x_effector_attach_index(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-4];
    Effector *p = ep->pUser;

    p->u.a.ref[0] = args[-3];
    p->u.a.ref[1] = args[-2];
    p->u.a.ref[2] = args[-1];
}

/*
================
x_effector_reset_fairytail

Resets the fairy tail effect to zero speed. The script gives two reference indices followed by the minimum and maximum speeds.
================
*/
void x_effector_reset_fairytail(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-5];
    Effector *p = ep->pUser;

    p->u.ft.ref[0] = args[-4];
    p->u.ft.ref[1] = args[-3];
    p->u.ft.min_velocity = *(float *) &args[-2];
    p->u.ft.max_velocity = *(float *) &args[-1];
    p->u.ft.cur_velocity = 0.0f;
    p->u.ft.count = 0;
}

/*
================
x_obj_set_flag

Sets the requested flags on the object and all its descendants. A zero object argument does nothing.
================
*/
void x_obj_set_flag(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-2]) {
        OBJ_set_flag((Object *) args[-2], args[-1], FALSE);
    }
}

/*
================
x_obj_reset_flag

Clears the requested flags on the object and all its descendants. A zero object argument does nothing.
================
*/
void x_obj_reset_flag(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-2]) {
        OBJ_reset_flag((Object *) args[-2], args[-1], FALSE);
    }
}

/*
================
x_obj_move

Moves the object by the given X, Y and Z distances. Children move with their parent unless the parent is of type 21.
================
*/
void x_obj_move(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;

    V3D_SET(&v, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    OBJ_translate((Object *) args[-4], &v, FALSE);
}

/*
================
x_obj_rotate

Turns the object in place by the given number of degrees. Axes 0, 1 and 2 select the world's X, Y and Z axes.
Children turn with their parent unless the parent is of type 21.
================
*/
void x_obj_rotate(SCRIPT_TRACK *s, INT32 *args)
{
    matrix m;

    m4_from_axisangle(&m, &orth_axis[args[-2]], *(float *) &args[-1] * 3.1415927f / 180.0f);
    OBJ_rotate((Object *) args[-3], &m, FALSE);
}

/*
================
x_get_effector_target

Returns the effector's target or zero if none is set. For keyframe animation, -1 means the active camera.
================
*/
void x_get_effector_target(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-1];
    Effector *p = ep->pUser;

    s->reg = (INT32) p->pTarget;
}

/*
================
x_effector_attach_vector

Sets the X, Y and Z offsets from the attachment point
================
*/
void x_effector_attach_vector(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-4];
    Effector *p = ep->pUser;

    V3D_SET(&p->u.a.dist, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_printf

Displays formatted dialogue if the window opens. The script must give the text index first, followed by at most 128 values.
================
*/
void x_printf(SCRIPT_TRACK *s, INT32 *args)
{
    int i;
    int count;
    WINDOW *w;
    int param[128];

    if ((count = *args) > 0) {
        for (i = 1; i < count; i++) {
            param[i - 1] = args[-count + i];
        }
        if ((w = SCR_open_window(s->pContainer, 0))) {
            char *text = SCR_get_string(s->pContainer, args[-count]);    // our name

            s->flag |= SCRF_WINDOW;
            s->state |= SCRS_EVENT | SCRS_WINDOW;
            WND_printf(w, text, param);
        }
    }
}

/*
================
x_selllist_clear

Clears the list of materials for sale without changing the player's inventory
================
*/
void x_selllist_clear(SCRIPT_TRACK *s, INT32 *args)
{
    selllistmax = 0;
}

/*
================
x_selllist_add

Adds the material named by the second argument (slot 0 to 63) to the sale list.
A nonzero first argument skips the material if the player has none. Returns the list size, up to 64, even if nothing was added.
================
*/
void x_selllist_add(SCRIPT_TRACK *s, INT32 *args)
{
    if (selllistmax >= 64) {
        s->reg = 64;
        return;
    }
    if (args[-2] && pWorld->cnf->mater[args[-1]] == 0) {
        s->reg = selllistmax;
        return;
    }

    selllist[selllistmax] = args[-1];
    selllistmax++;
    s->reg = selllistmax;
}

/*
================
x_material_mixing

Asks the menu to mix materials and returns the result to the script
================
*/
void x_material_mixing(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MMIX0_enforce();
}

/*
================
x_fairy_birth

Uses the materials selected in the menu to bring a fairy to life. Returns 1 on success or 0 if the fairy cannot be born.
================
*/
void x_fairy_birth(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = TRFY_enforce();
}

/*
================
x_get_synchro

Returns the synchronisation score for a fairy numbered 0 to 8
================
*/
void x_get_synchro(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->sync[args[-1]];
}

/*
================
x_set_synchro

Sets the synchronisation score for a fairy numbered 0 to 8, limiting the score to 0 through 100.
If the fairy ties for first place at 70 or above, the other tied fairies lose four points.
================
*/
void x_set_synchro(SCRIPT_TRACK *s, INT32 *args)
{
    GCNF_synchro(pWorld->cnf, args[-2], args[-1]);
}

/*
================
x_top_synchro

Returns the number of the fairy with the highest synchronisation score or -1 if no fairy reaches 70
================
*/
void x_top_synchro(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = pWorld->cnf->msync;
}

/*
================
x_movie_attach

Prepares the movie menu for playback with the two script arguments. The script opens the menu separately.
================
*/
void x_movie_attach(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml = &s->wp->menu->ml[ML_MOVIE];

    ml->post[2] = args[-2];
    ml->post[3] = args[-1];
    ml->post[4] = 1;
    ml->post[0] = 0;
    ml->post[5] = 0;
}

/*
================
x_get_materialvalue

Returns the sale price of one unit of the given material. The table has entries 0 through 58.
================
*/
void x_get_materialvalue(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = mater[args[-1]].val;
}

/*
================
x_set_material_color

Sets a material's colour from three floats in RGB order. The second argument selects ambient (0), diffuse (1), specular (2) or emissive (3).
The colour is active if any channel is positive.
================
*/
void x_set_material_color(SCRIPT_TRACK *s, INT32 *args)
{
    MATERIAL *p = MTRL_get_material(s->wp->material, args[-5]);

    switch (args[-4]) {
    case 0:
        p->Ambient.r = *(float *) &args[-3];
        p->Ambient.g = *(float *) &args[-2];
        p->Ambient.b = *(float *) &args[-1];
        if (p->Ambient.r > 0.0f || p->Ambient.g > 0.0f || p->Ambient.b > 0.0f) {
            p->Flags |= 0x1;
        } else {
            p->Flags &= ~0x1;
        }
        break;
    case 1:
        p->Diffuse.r = *(float *) &args[-3];
        p->Diffuse.g = *(float *) &args[-2];
        p->Diffuse.b = *(float *) &args[-1];

        p->Dr = p->Diffuse.r * 255.0f;
        p->Dg = p->Diffuse.g * 255.0f;
        p->Db = p->Diffuse.b * 255.0f;

        if (p->Diffuse.r > 0.0f || p->Diffuse.g > 0.0f || p->Diffuse.b > 0.0f) {
            p->Flags |= 0x2;
        } else {
            p->Flags &= ~0x2;
        }
        break;
    case 2:
        p->Specular.r = *(float *) &args[-3];
        p->Specular.g = *(float *) &args[-2];
        p->Specular.b = *(float *) &args[-1];
        if (p->Specular.r > 0.0f || p->Specular.g > 0.0f || p->Specular.b > 0.0f) {
            p->Flags |= 0x4;
        } else {
            p->Flags &= ~0x4;
        }
        break;
    case 3:
        p->Emissive.r = *(float *) &args[-3];
        p->Emissive.g = *(float *) &args[-2];
        p->Emissive.b = *(float *) &args[-1];
        if (p->Emissive.r > 0.0f || p->Emissive.g > 0.0f || p->Emissive.b > 0.0f) {
            p->Flags |= 0x8;
        } else {
            p->Flags &= ~0x8;
        }
        break;
    }
}

/*
================
x_set_material_alpha

Sets the material's opacity as a float. Only 1.0 turns off translucency.
================
*/
void x_set_material_alpha(SCRIPT_TRACK *s, INT32 *args)
{
    MATERIAL *p = MTRL_get_material(s->wp->material, args[-2]);
    float a;

    a = *(float *) &args[-1];

    p->Translucency = 1.0f - a;
    if (a != 1.0f) {
        p->Flags |= 0x10;
    } else {
        p->Flags &= ~0x10;
    }

    p->Diffuse.a = p->Emissive.a = a;
    p->Da = a * 128.0f;
}

/*
================
x_set_ambient

Sets the scene's ambient light colour from a single packed value
================
*/
void x_set_ambient(SCRIPT_TRACK *s, INT32 *args)
{
    RenderEngine_set_state(RS_AMBIENT, args[-1]);
}

/*
================
x_get_ambient

Returns the scene's ambient light colour in the format x_set_ambient accepts
================
*/
void x_get_ambient(SCRIPT_TRACK *s, INT32 *args)
{
    ULONG64 t;

    RenderEngine_get_state(RS_AMBIENT, &t);
    s->reg = t;
}

/*
================
x_effector_itype

Chooses how the effect progresses over time. Mode 0 is linear, 1 eases in and out, 2 eases out and 3 eases in.
================
*/
void x_effector_itype(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->i_type = args[-1];
}

/*
================
x_effector_set_iflag

Sets the effector's interpolation flags selected by the 16-bit mask and leaves the others unchanged
================
*/
void x_effector_set_iflag(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->i_flag |= args[-1];
}

/*
================
x_effector_reset_iflag

Clears the effector's interpolation flags selected by the 16-bit mask and leaves the others unchanged
================
*/
void x_effector_reset_iflag(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->i_flag &= ~args[-1];
}

/*
================
x_effector_color_source

Sets the effector's starting colour from four floats in RGBA order
================
*/
void x_effector_color_source(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-5];
    Effector *p = ep->pUser;

    p->u.c.source.r = *(float *) &args[-4];
    p->u.c.source.g = *(float *) &args[-3];
    p->u.c.source.b = *(float *) &args[-2];
    p->u.c.source.a = *(float *) &args[-1];
}

/*
================
x_effector_color_target

Sets the effector's ending colour from four floats in RGBA order
================
*/
void x_effector_color_target(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-5];
    Effector *p = ep->pUser;

    p->u.c.target.r = *(float *) &args[-4];
    p->u.c.target.g = *(float *) &args[-3];
    p->u.c.target.b = *(float *) &args[-2];
    p->u.c.target.a = *(float *) &args[-1];
}

/*
================
x_effector_rgb_to_hsv

Converts the effector's starting and ending colours from RGB to HSV in place. Both alpha values stay unchanged.
================
*/
void x_effector_rgb_to_hsv(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-1];
    Effector *p = ep->pUser;
    COLORVALUEHSV hsv;

    rgb_to_hsv(&hsv, &p->u.c.source);
    p->u.c.source.r = hsv.h;
    p->u.c.source.g = hsv.s;
    p->u.c.source.b = hsv.v;

    rgb_to_hsv(&hsv, &p->u.c.target);
    p->u.c.target.r = hsv.h;
    p->u.c.target.g = hsv.s;
    p->u.c.target.b = hsv.v;
}

/*
================
x_effector_target_material

Selects the effector's target by its index in the world's material table
================
*/
void x_effector_target_material(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->pTarget = (Object *) MTRL_get_material(s->wp->material, args[-1]);
    p->i_flag |= EFFF_MATERIAL;
}

/*
================
x_effector_target_light

Selects the effector's target light by ID. An invalid ID clears the target.
================
*/
void x_effector_target_light(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->pTarget = (Object *) LIGHT_get_light(s->wp->light, args[-1]);
    p->i_flag = (p->i_flag & ~EFFF_MATERIAL) | EFFF_LIGHT;
}

/*
================
x_effector_start

Restarts the effect with the given duration and clears its finished flag
================
*/
void x_effector_start(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-2];
    Effector *p = ep->pUser;

    p->inter_t_len = *(float *) &args[-1];
    p->inter_t = 0.0f;
    p->i_flag &= ~EFFF_FINISHED;
}

/*
================
x_light_enable

The first argument must be a valid light ID. The second turns the light off for zero and on for any other value.
================
*/
void x_light_enable(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT_enable(s->wp->light, args[-2], args[-1]);
}

/*
================
x_light_add

Adds a point light (1), spotlight (2) or directional light (3) from the script's data.
Returns the new light's address or zero on failure.
================
*/
void x_light_add(SCRIPT_TRACK *s, INT32 *args)
{
    INT32 *p = SCR_get_string(s->pContainer, args[-1]);
    LIGHT *l;

    l = LIGHT_add_entry(s->wp->light);

    if (l) {
        l->Type = p[1];
        l->Diffuse.r = *(float *) &p[2];
        l->Diffuse.g = *(float *) &p[3];
        l->Diffuse.b = *(float *) &p[4];
        l->Diffuse.a = 0.0f;

        l->Specular.r = *(float *) &p[5];
        l->Specular.g = *(float *) &p[6];
        l->Specular.b = *(float *) &p[7];
        l->Specular.a = 0.0f;

        l->Ambient.r = *(float *) &p[8];
        l->Ambient.g = *(float *) &p[9];
        l->Ambient.b = *(float *) &p[10];
        l->Ambient.a = 0.0f;

        switch (p[1]) {
        case 1:
            V3D_SET(&l->Position, *(float *) &p[11], *(float *) &p[12], *(float *) &p[13]);
            l->Range = *(float *) &p[14];
            l->Falloff = *(float *) &p[15];
            l->Attenuation0 = *(float *) &p[16];
            l->Attenuation1 = *(float *) &p[17];
            l->Attenuation2 = *(float *) &p[18];
            l->flags = p[19];
            break;
        case 2:
            V3D_SET(&l->Position, *(float *) &p[11], *(float *) &p[12], *(float *) &p[13]);
            V3D_SET(&l->Direction, *(float *) &p[14], *(float *) &p[15], *(float *) &p[16]);
            l->Range = *(float *) &p[17];
            l->Falloff = *(float *) &p[18];
            l->Attenuation0 = *(float *) &p[19];
            l->Attenuation1 = *(float *) &p[20];
            l->Attenuation2 = *(float *) &p[21];
            l->Theta = *(float *) &p[22];
            l->Phi = *(float *) &p[23];
            l->flags = p[24];
            break;
        case 3:
            V3D_SET(&l->Direction, *(float *) &p[11], *(float *) &p[12], *(float *) &p[13]);
            l->flags = p[14];
            break;
        }
    }
    s->reg = (INT32) l;
}

/*
================
x_light_set_color

Takes a light pointer and applies one RGB colour to any combination of ambient (1), diffuse (2) and specular (4) light.
Black turns off the selected components.
================
*/
void x_light_set_color(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-5];

    if (args[-4] & 0x1) {
        l->Ambient.r = *(float *) &args[-3];
        l->Ambient.g = *(float *) &args[-2];
        l->Ambient.b = *(float *) &args[-1];
        l->Ambient.a = 0.0f;
        if (l->Ambient.r == 0.0f && l->Ambient.g == 0.0f && l->Ambient.b == 0.0f) {
            l->flags &= ~0x1;
        } else {
            l->flags |= 0x1;
        }
    }

    if (args[-4] & 0x2) {
        l->Diffuse.r = *(float *) &args[-3];
        l->Diffuse.g = *(float *) &args[-2];
        l->Diffuse.b = *(float *) &args[-1];
        l->Diffuse.a = 0.0f;
        if (l->Diffuse.r == 0.0f && l->Diffuse.g == 0.0f && l->Diffuse.b == 0.0f) {
            l->flags &= ~0x2;
        } else {
            l->flags |= 0x2;
        }
    }

    if (args[-4] & 0x4) {
        l->Specular.r = *(float *) &args[-3];
        l->Specular.g = *(float *) &args[-2];
        l->Specular.b = *(float *) &args[-1];
        l->Specular.a = 0.0f;
        if (l->Specular.r == 0.0f && l->Specular.g == 0.0f && l->Specular.b == 0.0f) {
            l->flags &= ~0x4;
        } else {
            l->flags |= 0x4;
        }
    }
}

/*
================
x_light_set_attenuation

Sets how the light fades with distance. The script gives a light pointer followed by three attenuation coefficients.
================
*/
void x_light_set_attenuation(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-4];

    l->Attenuation0 = *(float *) &args[-3];
    l->Attenuation1 = *(float *) &args[-2];
    l->Attenuation2 = *(float *) &args[-1];
}

/*
================
x_light_set_range

Sets how far the light reaches. The script gives a light pointer and a distance.
================
*/
void x_light_set_range(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-2];

    l->Range = *(float *) &args[-1];
}

/*
================
x_light_set_falloff

Sets the light's falloff. The script gives a light pointer followed by a float.
================
*/
void x_light_set_falloff(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-2];

    l->Falloff = *(float *) &args[-1];
}

/*
================
x_light_set_position

Moves the light to the given point. The script gives a light pointer followed by the X, Y and Z coordinates.
================
*/
void x_light_set_position(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-4];

    V3D_SET(&l->Position, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_light_set_direction

Aims the light along the given vector. The script gives a light pointer followed by the X, Y and Z components.
================
*/
void x_light_set_direction(SCRIPT_TRACK *s, INT32 *args)
{
    LIGHT *l = (LIGHT *) args[-4];

    V3D_SET(&l->Direction, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_light_from_id

Returns a pointer to the light with the given ID or zero if the ID is out of range
================
*/
void x_light_from_id(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = (INT32) LIGHT_get_light(s->wp->light, args[-1]);
}

/*
================
x_npc_material

Returns the index of the NPC's first material in the world's material table.
The third argument from the end must name an NPC with actor data.
================
*/
void x_npc_material(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-3]];

    s->reg = ((Actor *) p->pUser)->MatOffs;
}

/*
================
x_camera_set_flag

Sets the requested flags on the active camera and leaves the other flags unchanged
================
*/
void x_camera_set_flag(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    cp->h.flags |= args[-1];
}

/*
================
x_camera_reset_flag

Clears the requested flags on the active camera and leaves the other flags unchanged
================
*/
void x_camera_reset_flag(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    cp->h.flags &= ~args[-1];
}

/*
================
x_change_camera

Makes the selected camera active. The camera number must be 0 to 3.
================
*/
void x_change_camera(SCRIPT_TRACK *s, INT32 *args)
{
    s->wp->active_camera = CAM_get_camera(args[-1]);
}

/*
================
x_attach_skill

Sets the script entry point for a skill numbered 0 to 29. An entry point of zero clears the assignment.
================
*/
void x_attach_skill(SCRIPT_TRACK *s, INT32 *args)
{
    SKILL_attach(s->pContainer, args[-2], args[-1]);
}

/*
================
x_player_action

Requests a player action by number and target object. Returns nonzero if the action starts or zero if it fails.
================
*/
void x_player_action(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = player_action_start(args[-2], (Object *) args[-1]);
}

/*
================
x_sfx_pan2d

Sets the stereo pan of a 2D sound effect by the group number returned by x_sfx_perm2d
================
*/
void x_sfx_pan2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxpan2d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_volume2d

Sets the volume of a 2D sound effect by the group number returned by x_sfx_perm2d.
A value of 256 uses the full sound effects volume.
================
*/
void x_sfx_volume2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxvolume2d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_volume3d

Sets the volume of a 3D sound effect by the group number returned by x_sfx_perm3d.
A value of 256 uses the full sound effects volume.
================
*/
void x_sfx_volume3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxvolume3d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_pitch2d

Sets the pitch of a 2D sound effect by the group number returned by x_sfx_perm2d
================
*/
void x_sfx_pitch2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxpitch2d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_pitch3d

Sets the pitch of a 3D sound effect by the group number returned by x_sfx_perm3d
================
*/
void x_sfx_pitch3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxpitch3d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_tempo2d

Sets the tempo of a 2D sound effect by the group number returned by x_sfx_perm2d
================
*/
void x_sfx_tempo2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxtempo2d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_tempo3d

Sets the tempo of a 3D sound effect by the group number returned by x_sfx_perm3d
================
*/
void x_sfx_tempo3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxtempo3d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_mute2d

Changes the mute setting of a 2D sound effect by the group number returned by x_sfx_perm2d
================
*/
void x_sfx_mute2d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxmute2d_perm(args[-2], args[-1]);
}

/*
================
x_sfx_mute3d

Changes the mute setting of a 3D sound effect by the group number returned by x_sfx_perm3d
================
*/
void x_sfx_mute3d(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxmute3d_perm(args[-2], args[-1]);
}

/*
================
x_randmat_issucc

Returns the result of the random material check to the script
================
*/
void x_randmat_issucc(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = RMAT_enforce(args[-3], args[-2], args[-1]);
}

/*
================
x_start_skill_effect

This script command does nothing
================
*/
void x_start_skill_effect(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_stop_skill_effect

This script command does nothing
================
*/
void x_stop_skill_effect(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_obj_to_thing

Turns a type 4 object into a movable object that can carry an actor. Other object types are unchanged.
================
*/
void x_obj_to_thing(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_to_thing((Object *) args[-1]);
}

/*
================
x_set_camera_z

Sets the active camera's near and far clipping distances and updates the viewport immediately
================
*/
void x_set_camera_z(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    CAM_set_zplane(cp, *(float *) &args[-2], *(float *) &args[-1]);
    CAM_init_viewport(cp);
}

/*
================
x_reset_camera_z

Restores the active camera's near and far clipping distances for the current map and updates the viewport immediately
================
*/
void x_reset_camera_z(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    CAM_set_zplane(cp, database.towndata.view_near_z, database.towndata.view_far_z);
    CAM_init_viewport(cp);
}

/*
================
x_set_fade_ext

Starts a screen fade with the chosen effect, colour mode and interpolation.
The remaining arguments give the duration, then the starting and ending colours.
Each colour has three floats for RGB or HSV followed by alpha.
================
*/
void x_set_fade_ext(SCRIPT_TRACK *s, INT32 *args)
{
    COLORVALUE src;
    COLORVALUE dst;

    FADE_change(s->wp->fade, args[-12], args[-11]);
    s->wp->fade->interp_type = args[-10];

    src.r = *(float *) &args[-8];
    src.g = *(float *) &args[-7];
    src.b = *(float *) &args[-6];
    src.a = *(float *) &args[-5];

    dst.r = *(float *) &args[-4];
    dst.g = *(float *) &args[-3];
    dst.b = *(float *) &args[-2];
    dst.a = *(float *) &args[-1];

    FADE_set_fade(s->wp->fade, &dst, &src, *(float *) &args[-9]);
}

/*
================
x_randomset

Sets a random selection of script flags and clears the rest of the range.
The script gives the first flag, the length of the range and how many flags to set, up to the whole range.
================
*/
void x_randomset(SCRIPT_TRACK *s, INT32 *args)
{
    GAMECNF *cnf = pWorld->cnf;
    int base = args[-3];
    int k = args[-2];
    int i;
    int n;
    int j = args[-1];

    if (j >= k) {
        for (i = 0; i < k; i++) {
            GCNF_SETFLAG(cnf, base + i);
        }
    } else {
        for (i = 0; i < k; i++) {
            GCNF_CLRFLAG(cnf, base + i);
        }
        for (i = 0; i < j; i++) {
            while (1) {
                n = base + (MT_rand32() & 0x7FFFFFFF) % k;
                if (!GCNF_FLAG(cnf, n)) {
                    break;
                }
            }
            GCNF_SETFLAG(cnf, n);
        }
    }
}

/*
================
x_find_front_object

Returns the object found in front of the given NPC. The script gives the search distance and the angle in degrees.
================
*/
void x_find_front_object(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = (INT32) find_forward_object(s->wp, npc[args[-4]], *(float *) &args[-3],
            *(float *) &args[-2] * 3.1415927f / 180.0f, args[-1]);
}

/*
================
x_set_object_id

Gives the object a script ID. IDs 1 through 512 also let the script look up the object by number.
================
*/
void x_set_object_id(SCRIPT_TRACK *s, INT32 *args)
{
    DWORD n;

    if (args[-2]) {
        n = args[-1];
        ((Object *) args[-2])->h.user_id = n;
        if (n <= 512) {
            // BUG: An ID of zero writes just before obj_array.
            obj_array[n - 1] = (Object *) args[-2];
        }
    }
}

/*
================
x_get_object_id

Returns the object's 16-bit script ID
================
*/
void x_get_object_id(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = ((Object *) args[-1])->h.user_id;
}

/*
================
x_camera_position_from_target

Places the active camera relative to its target, or the player if it has no target.
The script gives yaw and pitch in degrees, then the distance.
================
*/
void x_camera_position_from_target(SCRIPT_TRACK *s, INT32 *args)
{
    CAM_position_from_target(s->wp->active_camera,
            *(float *) &args[-3] * 3.1415927f / 180.0f,
            -*(float *) &args[-2] * 3.1415927f / 180.0f,
            *(float *) &args[-1]);
}

/*
================
x_copy_npc_axis

Gives the first NPC the second NPC's orientation without moving either one. Both NPCs must be present.
================
*/
void x_copy_npc_axis(SCRIPT_TRACK *s, INT32 *args)
{
    Object *src;
    Object *dst;

    dst = npc[args[-2]];
    src = npc[args[-1]];

    dst->axis[0] = src->axis[0];
    dst->axis[1] = src->axis[1];
    dst->axis[2] = src->axis[2];
}

/*
================
x_climb_top

Sets the upper end of the player's climb to the given X, Y and Z coordinates
================
*/
void x_climb_top(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[0]->pUser;

    V3D_SET(&ap->u.c.climb_top, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_climb_bottom

Sets the lower end of the player's climb to the given X, Y and Z coordinates
================
*/
void x_climb_bottom(SCRIPT_TRACK *s, INT32 *args)
{
    Actor *ap = npc[0]->pUser;

    V3D_SET(&ap->u.c.climb_bottom, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_post_fade

Stores a value for the current screen fade. The first argument selects a slot from 0 to 3.
================
*/
void x_post_fade(SCRIPT_TRACK *s, INT32 *args)
{
    FADE *fade = pWorld->fade;

    fade->post[args[-2]] = args[-1];
}

/*
================
x_set_warpfadeout

Sets how the screen fades out at the start of the next warp.
The script gives the effect, colour mode, interpolation, duration in seconds and final colour including alpha.
================
*/
void x_set_warpfadeout(SCRIPT_TRACK *s, INT32 *args)
{
    FADEPRM *fprm = &w_fadeout;

    fprm->wmode = args[-8];
    fprm->cmode = args[-7];
    fprm->imode = args[-6];
    fprm->time = *(float *) &args[-5];
    fprm->col.r = *(float *) &args[-4];
    fprm->col.g = *(float *) &args[-3];
    fprm->col.b = *(float *) &args[-2];
    fprm->col.a = *(float *) &args[-1];
}

/*
================
x_set_warpfadein

Sets how the screen fades back in after the next warp, starting from the fade-out colour.
The script gives the effect, colour mode, interpolation, duration in seconds and final colour including alpha.
================
*/
void x_set_warpfadein(SCRIPT_TRACK *s, INT32 *args)
{
    FADEPRM *fprm = &w_fadein;

    fprm->wmode = args[-8];
    fprm->cmode = args[-7];
    fprm->imode = args[-6];
    fprm->time = *(float *) &args[-5];
    fprm->col.r = *(float *) &args[-4];
    fprm->col.g = *(float *) &args[-3];
    fprm->col.b = *(float *) &args[-2];
    fprm->col.a = *(float *) &args[-1];
}

/*
================
x_particle_rotate_enable

Turns the particle emitter's rotation on for a nonzero second argument and off for zero.
Other object types are ignored.
================
*/
void x_particle_rotate_enable(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        if (args[-1]) {
            ((PARTICLEEMITTER *) p->pUser)->flags |= 0x10;
        } else {
            ((PARTICLEEMITTER *) p->pUser)->flags &= ~0x10;
        }
    }
}

/*
================
x_create_null_object

Creates an empty object at the origin under the root of the world.
Returns the new object to the script or zero if no object is free.
================
*/
void x_create_null_object(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p;

    if ((p = OBJ_add_object(s->wp->object))) {
        p->h.type = OBJT_NULL;
        V3D_SET(&p->axis[0], 1.0f, 0.0f, 0.0f);
        V3D_SET(&p->axis[1], 0.0f, 1.0f, 0.0f);
        V3D_SET(&p->axis[2], 0.0f, 0.0f, 1.0f);

        p->scale.x = 1.0f;
        p->scale.y = 1.0f;
        p->scale.z = 1.0f;
        p->h.flags |= 0x40;
        OBJ_attach_to_parent(s->wp->root_object, p);

        s->reg = (INT32) p;
    } else {
        s->reg = 0;
    }
}

/*
================
x_effector_attacher_axis

Sets the orientation of an attachment from an axis and an angle in degrees.
Axes 0, 1 and 2 select X, Y and Z.
================
*/
void x_effector_attacher_axis(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-3];
    Effector *p = ep->pUser;
    matrix m;

    m4_from_axisangle(&m, &orth_axis[args[-2]], *(float *) &args[-1] * 3.1415927f / 180.0f);

    V3D_SET(&p->u.a.axis[0], m.m00, m.m10, m.m20);
    V3D_SET(&p->u.a.axis[1], m.m01, m.m11, m.m21);
    V3D_SET(&p->u.a.axis[2], m.m02, m.m12, m.m22);
}

/*
================
x_effector_morph_object

Selects the models for a morph. The script gives the effector, then the objects that supply the starting and ending shapes.
================
*/
void x_effector_morph_object(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-3];
    Effector *p = ep->pUser;
    Object *t;
    ModelContainer *mp;

    mp = s->wp->model;

    t = (Object *) args[-2];
    p->u.m.pSrc = mp->model[t->h.id];
    t = (Object *) args[-1];
    p->u.m.pDest = mp->model[t->h.id];
}

/*
================
x_effector_is_finished

Returns 1 if the effector's finished flag is set and 0 otherwise
================
*/
void x_effector_is_finished(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-1];
    Effector *p = ep->pUser;

    s->reg = (p->i_flag >> 13) & 1;
}

/*
================
x_volume_fog_radius

Changes the radius of the fog without moving its centre. The radius must be nonzero.
================
*/
void x_volume_fog_radius(SCRIPT_TRACK *s, INT32 *args)
{
    FOG_set_volume_radius(s->wp->fog, *(float *) &args[-1]);
}

/*
================
x_skybox_enable

Zero hides the skybox. A nonzero value lets the game draw it if it has textures.
================
*/
void x_skybox_enable(SCRIPT_TRACK *s, INT32 *args)
{
    SKYBOX_enable(s->wp->sky, args[-1]);
}

/*
================
x_skybox_color

Sets the skybox colour from three floats in red, green and blue order
================
*/
void x_skybox_color(SCRIPT_TRACK *s, INT32 *args)
{
    SKYBOX_colour(s->wp->sky, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_is_distance_near

Returns 1 if the 3D distance from the object to the given point is less than the limit and 0 otherwise
================
*/
void x_is_distance_near(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;
    float distance;    // our name

    V3D_SET(&v, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    distance = v3d_dist(&((Object *) args[-5])->location, &v);
    s->reg = distance < *(float *) &args[-1];
}

/*
================
x_particle_deviation

Sets how widely the emitter spreads its particles. Other object types are ignored.
================
*/
void x_particle_deviation(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->fDeviation = *(float *) &args[-1];
    }
}

/*
================
x_particle_gravity_delta

Sets the emitter's gravity delta without changing the starting or target gravity. Other object types are ignored.
================
*/
void x_particle_gravity_delta(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->fGravityDelta = *(float *) &args[-1];
    }
}

/*
================
x_particle_color_delta

Sets the emitter's colour variation from four floats in RGBA order. Other object types are ignored.
================
*/
void x_particle_color_delta(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-5];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->ColorDelta.r = *(float *) &args[-4];
        ((PARTICLEEMITTER *) p->pUser)->ColorDelta.g = *(float *) &args[-3];
        ((PARTICLEEMITTER *) p->pUser)->ColorDelta.b = *(float *) &args[-2];
        ((PARTICLEEMITTER *) p->pUser)->ColorDelta.a = *(float *) &args[-1];
    }
}

/*
================
x_particle_size_delta

Sets how much particle size can vary without changing the emitter's starting or target size. Other object types are ignored.
================
*/
void x_particle_size_delta(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->fSizeDelta = *(float *) &args[-1];
    }
}

/*
================
x_particle_speed_delta

Sets how much particle speed can vary from the emitter's base speed. Other object types are ignored.
================
*/
void x_particle_speed_delta(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_EMITTER) {
        ((PARTICLEEMITTER *) p->pUser)->fSpeedDelta = *(float *) &args[-1];
    }
}

/*
================
x_add_flare

Creates a flare at the given X, Y and Z coordinates using the settings indexed by the last argument.
Returns the new object to the script or zero on failure.
================
*/
void x_add_flare(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;

    V3D_SET(&v, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    s->reg = (INT32) OBJ_flare_create(s->wp, &v, SCR_get_string(s->pContainer, args[-1]));
}

/*
================
x_sfx_deadline

Sets a time limit for a persistent sound effect by group number. An existing limit stays in effect.
================
*/
void x_sfx_deadline(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxdeadline_perm(args[-2], args[-1]);
}

/*
================
x_sfx_animreset

Clears the sound assignments for all NPC animations and restores the defaults for footsteps, climbing and pushing
================
*/
void x_sfx_animreset(SCRIPT_TRACK *s, INT32 *args)
{
    SND_animreset();
}

/*
================
x_sfx_animset

Assigns a sound effect to an NPC animation. The script gives the NPC slot, animation number and sound ID in that order.
================
*/
void x_sfx_animset(SCRIPT_TRACK *s, INT32 *args)
{
    SND_animset(args[-3], args[-2], args[-1]);
}

/*
================
x_sfx_animfoot

Chooses the sound effect that plays for footsteps
================
*/
void x_sfx_animfoot(SCRIPT_TRACK *s, INT32 *args)
{
    SND_animfoot(args[-1]);
}

/*
================
x_create_water_surface

Creates a water surface from a template object and returns the water object to the script.
Width and height count grid points. The grid spacing must be nonzero.
================
*/
void x_create_water_surface(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = (INT32) OBJ_water_create((Object *) args[-7], args[-6], args[-5],
            *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2], args[-1]);
}

/*
================
x_set_water_flow

Sets how fast the water texture scrolls along its U and V axes
================
*/
void x_set_water_flow(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_set_flow((Object *) args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_set_water_reflection

Chooses a material for one layer of the water surface. The script gives the water object, a slot from 0 to 2 and the material number.
================
*/
void x_set_water_reflection(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_material((Object *) args[-3], args[-2], args[-1]);
}

/*
================
x_effector_set_drip

Sets where drops hit the parent water surface and how strong the ripples are.
The script gives the dripper object, the X and Z offsets and the strength.
================
*/
void x_effector_set_drip(SCRIPT_TRACK *s, INT32 *args)
{
    Object *ep = (Object *) args[-4];
    Effector *p = ep->pUser;

    V3D_SET(&p->u.d.offset, *(float *) &args[-3], 0.0f, *(float *) &args[-2]);
    p->u.d.strength = *(float *) &args[-1];
}

/*
================
x_set_water_def_damping

Sets the default rate at which waves die away, leaving the damping at individual grid points unchanged
================
*/
void x_set_water_def_damping(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_set_def_damping((Object *) args[-2], *(float *) &args[-1]);
}

/*
================
x_set_water_morph

Reshapes the water surface by shifting and stretching rows of its grid along X.
The second argument indexes the shape data in the script.
================
*/
void x_set_water_morph(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_morph((Object *) args[-2], SCR_get_string(s->pContainer, args[-1]));
}

/*
================
x_fill_water_damping

Sets the damping in a rectangle of the water grid, including both corners. The script gives the water object,
two pairs of X and Z indices and the damping factor. Does nothing if the surface has no damping grid.
================
*/
void x_fill_water_damping(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_fill_damping((Object *) args[-6], args[-5], args[-4], args[-3], args[-2],
            *(float *) &args[-1]);
}

/*
================
x_set_water_perturbation

Sets how much the water surface is disturbed without changing its flow speed
================
*/
void x_set_water_perturbation(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_set_perturbation((Object *) args[-2], *(float *) &args[-1]);
}

/*
================
x_water_circular

Shapes the water surface into a circle of the given radius
================
*/
void x_water_circular(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_water_circular((Object *) args[-2], *(float *) &args[-1]);
}

/*
================
x_set_npc_transparency

Sets the NPC's transparency as a float. The NPC must be present, but the command does nothing if it has no actor data.
================
*/
void x_set_npc_transparency(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-2]];
    Actor *ap;

    ap = p->pUser;
    if (ap) {
        ap->transparency = *(float *) &args[-1];
    }
}

/*
================
x_add_foggy_bitmap

Requests a noise texture for the fog with separate scales for X, Y and Z
================
*/
void x_add_foggy_bitmap(SCRIPT_TRACK *s, INT32 *args)
{
    WORLD *wp = s->wp;

    FOG_add_noise(wp, wp->fog, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_load_npc

Loads an NPC from the current map and sets up its animation sounds. The script numbers map NPCs from 1.
Returns 1 if the NPC was loaded or 0 if the slot is occupied or past the last NPC.
================
*/
void x_load_npc(SCRIPT_TRACK *s, INT32 *args)
{
    int who = args[-1];

    s->reg = 0;

    if (who <= database.towndata.num_npcs && !npc[who]) {
        npcdesc *p = &database.towndata.npc[who - 1];
        Object *q;
        matrix m;

        q = load_figure_object(s->wp, p->who);
        q->h.script = p->script;
        q->h.flags = p->flags & 0x7FFF;
        if (q->h.script >= 0) {
            q->h.flags |= 0x20000000;
        }
        q->h.motion = p->motion;

        V3D_COPY3(&q->location, p);
        q->location.w = 0.0f;

        m4_rotation_matrix_Y(&m, p->angle);
        V3D_SET(&q->axis[0], m.m00, m.m01, m.m02);
        V3D_SET(&q->axis[1], m.m10, m.m11, m.m12);
        V3D_SET(&q->axis[2], m.m20, m.m21, m.m22);

        init_to_floor(s->wp, q);
        npc[who] = q;
        s->reg = 1;

        SND_animset_mdl(who, p->who);
    }
}

/*
================
x_npc_turn_to_obj

Starts a turn toward the object's current position, ignoring the difference in height.
The script gives the NPC number, an object pointer and the duration. The NPC must be present and needs actor data to turn.
================
*/
void x_npc_turn_to_obj(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-3]];
    Object *q = (Object *) args[-2];
    Actor *ap = p->pUser;

    if (ap) {
        vec4d to;
        vec4d axis[3];

        quat_from_orientation(&ap->u.i.i_start_q, p->axis);

        V3D_SET(&to, q->location.x, p->location.y, q->location.z);
        axis_look_at(axis, &p->location, &to, &orth_axis[1]);
        quat_from_orientation(&ap->u.i.i_target_q, axis);

        ap->inter_t = 0.0f;
        ap->inter_t_len = *(float *) &args[-1];
        p->h.motion = 7;
    }
}

/*
================
x_object_pos

Places the object at the given X, Y and Z coordinates and adjusts it to the floor
================
*/
void x_object_pos(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-4];

    V3D_SET(&p->location, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    init_to_floor(s->wp, p);
}

/*
================
x_movie_stop

Asks the movie menu to stop playback
================
*/
void x_movie_stop(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml = &s->wp->menu->ml[ML_MOVIE];    // our name

    ml->post[1] = 1;
}

/*
================
x_movie_pause

Asks the movie menu to pause playback
================
*/
void x_movie_pause(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml = &s->wp->menu->ml[ML_MOVIE];    // our name

    ml->post[1] = 2;
}

/*
================
x_movie_rst

guess: This resumes a paused movie. The script sends command 3 to the movie menu.
================
*/
void x_movie_rst(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml = &s->wp->menu->ml[ML_MOVIE];    // our name

    ml->post[1] = 3;
}

/*
================
x_effector_add_lwkey

Loads motion keyframes from the script and restarts the effector's clock.
A zero or negative index supplies no keyframe data.
================
*/
void x_effector_add_lwkey(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-2])->pUser;

    LWKey_create(&p->u.l, args[-1] > 0 ? (INT32 *) SCR_get_string(s->pContainer, args[-1]) + 1 : NULL);

    p->inter_t = 0.0f;
}

/*
================
x_swap_npc

Swaps the contents of two NPC slots without moving either character
================
*/
void x_swap_npc(SCRIPT_TRACK *s, INT32 *args)
{
    Object *t;

    t = npc[args[-1]];
    npc[args[-1]] = npc[args[-2]];
    npc[args[-2]] = t;
}

/*
================
x_obj_push_direction

The low four bits of the second argument choose which way the player can push a movable object.
Other object types are ignored.
================
*/
void x_obj_push_direction(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p->h.type == OBJT_THING) {
        Thing *tp = p->pUser;
        DWORD f = tp->flags & ~0xF0000;

        // The script lists the directions in reverse order, with a clear bit for each flag to set.
        if (!(args[-1] & 0x1)) {
            f |= 0x80000;
        }
        if (!(args[-1] & 0x2)) {
            f |= 0x40000;
        }
        if (!(args[-1] & 0x4)) {
            f |= 0x20000;
        }
        if (!(args[-1] & 0x8)) {
            f |= 0x10000;
        }
        tp->flags = f;
    }
}

/*
================
x_get_obj_from_id

Returns the object registered under a script ID from 1 to 512.
An empty slot, a negative ID or an ID above 512 gives zero. The script must never pass ID zero.
================
*/
void x_get_obj_from_id(SCRIPT_TRACK *s, INT32 *args)
{
    DWORD n = args[-1];

    if (n <= 512) {
        // BUG: An ID of zero reads just before obj_array.
        s->reg = (INT32) obj_array[n - 1];
    } else {
        s->reg = 0;
    }
}

/*
================
x_obj_get_above_obj

Returns the object resting on the given actor or movable object, or zero if there is none.
Other object types return zero.
================
*/
void x_obj_get_above_obj(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-1];

    s->reg = 0;

    switch (p->h.type) {
    case OBJT_ACTOR:
    case OBJT_THING:
        s->reg = (INT32) ((Thing *) p->pUser)->above;
        break;
    }
}

/*
================
x_obj_get_below_obj

Returns the object supporting the given actor or movable object, or zero if there is none.
Other object types return zero.
================
*/
void x_obj_get_below_obj(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-1];

    s->reg = 0;

    switch (p->h.type) {
    case OBJT_ACTOR:
    case OBJT_THING:
        s->reg = (INT32) ((Thing *) p->pUser)->below;
        break;
    }
}

/*
================
x_npc_get_below_obj

Returns the object the NPC stands on, or zero if there is none or the NPC slot is empty
================
*/
void x_npc_get_below_obj(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-1]];

    if (p) {
        s->reg = (INT32) ((Actor *) p->pUser)->below;
    } else {
        s->reg = 0;
    }
}

/*
================
x_sfx_animclimb

Chooses the sound effect that plays while climbing
================
*/
void x_sfx_animclimb(SCRIPT_TRACK *s, INT32 *args)
{
    SND_animclimb(args[-1]);
}

/*
================
x_skill_byebye

Unequips each fairy and requests removal of its skill. Updates the corresponding R1 or R2 label if the bar is open.
================
*/
void x_skill_byebye(SCRIPT_TRACK *s, INT32 *args)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = pWorld->menu->ml;
    int eq1 = cnf->eqfairy[0];
    int eq2 = cnf->eqfairy[1];

    if (eq1) {
        SKILL_remove(eq1 - 1);
        cnf->eqfairy[0] = 0;
        if (ml[ML_R12BAR_R1].ut) {
            R12BAR_updatetext_r1(ml[ML_R12BAR_R1].ut, ml, pWorld->font, cnf);
        }
    }
    if (eq2) {
        SKILL_remove(eq2 - 1);
        cnf->eqfairy[1] = 0;
        if (ml[ML_R12BAR_R2].ut) {
            R12BAR_updatetext_r2(ml[ML_R12BAR_R2].ut, ml, pWorld->font, cnf);
        }
    }
}

/*
================
x_map_reset

Unloads all dungeon map layers, clears the fairy and treasure markers and restores the default colours
================
*/
void x_map_reset(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_reset(pWorld->dmapc);
}

/*
================
x_map_load

Loads a dungeon map into a layer, replacing any map already there.
The script gives the layer number (0 to 11) followed by the map ID (0 to 43).
================
*/
void x_map_load(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_load(pWorld->dmapc, args[-2], args[-1]);
}

/*
================
x_map_current

Selects the layer of the dungeon map, from 0 to 11, that the map menus show
================
*/
void x_map_current(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->dmapc->act = args[-1];
}

/*
================
x_map_fairy

Marks a fairy's position on the dungeon map.
The script gives the marker number (0 to 99), the layer (0 to 11) and the X and Z coordinates.
================
*/
void x_map_fairy(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_fairy(pWorld->dmapc, args[-4], args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_map_unfairy

Removes the fairy marker with the given number (0 to 99) from the dungeon map
================
*/
void x_map_unfairy(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_unfairy(pWorld->dmapc, args[-1]);
}

/*
================
x_map_treasure

Marks the location of treasure on the dungeon map.
The script gives the marker number (0 to 63), the layer (0 to 11) and the X and Z coordinates.
================
*/
void x_map_treasure(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_treasure(pWorld->dmapc, args[-4], args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_map_untreasure

Removes the treasure marker with the given number (0 to 63) from the dungeon map
================
*/
void x_map_untreasure(SCRIPT_TRACK *s, INT32 *args)
{
    DMAPC_untreasure(pWorld->dmapc, args[-1]);
}

/*
================
x_map_color

Sets one of the four dungeon map colours. The script gives the slot number (0 to 3) followed by the packed colour.
================
*/
void x_map_color(SCRIPT_TRACK *s, INT32 *args)
{
    UINT32 *col = &pWorld->dmapc->mapcol;    // our name

    col[args[-2]] = args[-1];
}

/*
================
x_get_obj_pos

Returns one component of the object's position as a float, or zero if the object pointer is null.
Indices 0 to 3 select X, Y, Z and W in that order.
================
*/
void x_get_obj_pos(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    if (p) {
        *(float *) &s->reg = (&p->location.x)[args[-1]];
    } else {
        s->reg = 0;
    }
}

/*
================
x_f_le

Returns 1 if the first float is less than or equal to the second and 0 otherwise
================
*/
void x_f_le(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = *(float *) &args[-2] <= *(float *) &args[-1];
}

/*
================
x_f_ge

Returns 1 if the first float is greater than or equal to the second and 0 otherwise
================
*/
void x_f_ge(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = *(float *) &args[-2] >= *(float *) &args[-1];
}

/*
================
x_f_lt

Returns 1 if the first float is less than the second and 0 otherwise
================
*/
void x_f_lt(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = *(float *) &args[-2] < *(float *) &args[-1];
}

/*
================
x_f_gt

Returns 1 if the first float is greater than the second and 0 otherwise
================
*/
void x_f_gt(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = *(float *) &args[-2] > *(float *) &args[-1];
}

/*
================
x_map_enable

Sets whether the dungeon map is enabled. Only the low byte of the argument is used.
================
*/
void x_map_enable(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->dmapc->enbl = args[-1];
}

/*
================
x_map_mini

Asks the game to open the dungeon minimap for a nonzero argument or close it for zero
================
*/
void x_map_mini(SCRIPT_TRACK *s, INT32 *args)
{
    pWorld->menu->ml[ML_DUNMAPS].cmd = args[-1] ? MLC_CREATE : MLC_CLOSE;
}

/*
================
x_show_mant

Shows Mariel's cape for a nonzero argument and hides it for zero. Does nothing if the cape is absent.
================
*/
void x_show_mant(SCRIPT_TRACK *s, INT32 *args)
{
    if (m_mant) {
        if (args[-1]) {
            m_mant->h.flags &= ~0x40;
        } else {
            m_mant->h.flags |= 0x40;
        }
    }
}

/*
================
x_thing_set_notify

Sets the flags selected by the 24-bit mask on an actor or movable object. Other object types are ignored.
================
*/
void x_thing_set_notify(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    switch (p->h.type) {
    case OBJT_ACTOR:
    case OBJT_THING:
        ((Thing *) p->pUser)->flags |= args[-1];
        break;
    }
}

/*
================
x_thing_reset_notify

Clears the flags selected by the 24-bit mask on an actor or movable object. Other object types are ignored.
================
*/
void x_thing_reset_notify(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    switch (p->h.type) {
    case OBJT_ACTOR:
    case OBJT_THING:
        ((Thing *) p->pUser)->flags &= ~args[-1];
        break;
    }
}

/*
================
x_rain

Zero stops the rain. A nonzero argument starts it unless it is already raining.
================
*/
void x_rain(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-1]) {
        if (!pWorld->rain) {
            pWorld->rain = RAIN_create();
        }
    } else {
        if (pWorld->rain) {
            RAIN_close(pWorld->rain);
            pWorld->rain = NULL;
        }
    }
}

/*
================
x_obj_rotate_local

Turns the object by the given number of degrees around its own X, Y or Z axis (0, 1 or 2).
Its children keep their orientation.
================
*/
void x_obj_rotate_local(SCRIPT_TRACK *s, INT32 *args)
{
    matrix m;

    m4_from_axisangle(&m, &orth_axis[args[-2]], *(float *) &args[-1] * 3.1415927f / 180.0f);
    OBJ_rotate_local((Object *) args[-3], &m);
}

/*
================
x_obj_reset_rotation

Aligns the object's axes with the world axes. The reset extends to children unless their parent is of type 21.
================
*/
void x_obj_reset_rotation(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_reset_rotation((Object *) args[-1], FALSE);
}

/*
================
x_sfx_animpush

Chooses the sound effect that plays when the player pushes an object
================
*/
void x_sfx_animpush(SCRIPT_TRACK *s, INT32 *args)
{
    SND_animpush(args[-1]);
}

/*
================
x_name_set

Sets the speaker's name and asks the dialogue window to show the nameplate.
The command reads 16 bytes from the script string even if the name is shorter.
================
*/
void x_name_set(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *wt = &pWorld->window->window[0];
    char *sp = SCR_get_string(s->pContainer, args[-1]);
    char *dp = (char *) wt->name;
    int i;

    for (i = 16; i; i--, sp++, dp++) {
        *dp = *sp;
    }
    *dp = '\0';
    wt->nwdf = 1;
}

/*
================
x_name_reset

Hides the dialogue window's nameplate without clearing the speaker's name
================
*/
void x_name_reset(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *wt = &pWorld->window->window[0];    // our name

    wt->nwdf = 0;
}

/*
================
x_effector_bubble

Restarts the bubble effect along a vertical path.
The script gives the effector, the speed, the starting X, Y and Z coordinates and the ending height.
================
*/
void x_effector_bubble(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-6])->pUser;

    p->u.b.speed = *(float *) &args[-5];
    V3D_SET(&p->u.b.origin, *(float *) &args[-4], *(float *) &args[-3], *(float *) &args[-2]);
    V3D_SET(&p->u.b.destination, p->u.b.origin.x, *(float *) &args[-1], p->u.b.origin.z);

    p->inter_t_len = 1.0f;
    p->inter_t = 0.0f;
}

/*
================
x_cell_ambient

Sets the cell's ambient light from the low bytes of the red, green and blue arguments.
Black makes the cell use the scene's ambient light.
================
*/
void x_cell_ambient(SCRIPT_TRACK *s, INT32 *args)
{
    Cell *cp = (Cell *) cell[args[-4]];

    if (cp && cp->h.type == OBJT_CELL) {
        cp->ambient = ((BYTE) args[-1] << 16) | ((BYTE) args[-2] << 8) | (BYTE) args[-3];
    }
}

/*
================
x_cell_add_light

Adds a light by ID to the given cell. A cell can hold up to four lights and ignores any further requests.
================
*/
void x_cell_add_light(SCRIPT_TRACK *s, INT32 *args)
{
    Cell *cp = (Cell *) cell[args[-2]];

    if (cp && cp->h.type == OBJT_CELL && cp->num_lights < 4) {
        cp->Light[cp->num_lights++] = args[-1];
    }
}

/*
================
x_cell_reset_light

Clears the cell's list of lights without changing its ambient light
================
*/
void x_cell_reset_light(SCRIPT_TRACK *s, INT32 *args)
{
    Cell *cp = (Cell *) cell[args[-1]];

    if (cp && cp->h.type == OBJT_CELL) {
        cp->num_lights = 0;
    }
}

/*
================
x_light_id

Takes a light pointer and returns the numeric ID used by x_cell_add_light and x_light_enable
================
*/
void x_light_id(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = LIGHT_get_id(s->wp->light, (LIGHT *) args[-1]);
}

/*
================
x_light_set_flag

Takes a light pointer and sets the flags selected by the second argument, leaving the other flags unchanged
================
*/
void x_light_set_flag(SCRIPT_TRACK *s, INT32 *args)
{
    ((LIGHT *) args[-2])->flags |= args[-1];
}

/*
================
x_light_reset_flag

Takes a light pointer and clears the flags selected by the second argument, leaving the other flags unchanged
================
*/
void x_light_reset_flag(SCRIPT_TRACK *s, INT32 *args)
{
    ((LIGHT *) args[-2])->flags &= ~args[-1];
}

/*
================
x_sfx_inst3dpos

Plays a sound effect at a fixed point without returning a group number.
The script gives X, Y and Z, then the sound ID, volume, pitch, tempo and mute setting.
================
*/
void x_sfx_inst3dpos(SCRIPT_TRACK *s, INT32 *args)
{
    SND_sfxplay3d_inst2p(*(float *) &args[-8], *(float *) &args[-7], *(float *) &args[-6],
            args[-5], args[-4], args[-3], args[-2], args[-1]);
}

/*
================
x_sfx_perm3dpos

Starts a persistent sound effect at the given X, Y and Z coordinates.
Returns the group number the script uses to adjust or stop it.
================
*/
void x_sfx_perm3dpos(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SND_sfxplay3d_perm2p(*(float *) &args[-8], *(float *) &args[-7], *(float *) &args[-6],
            args[-5], args[-4], args[-3], args[-2], args[-1]);
    SND_sfxset(s->reg);
}

/*
================
x_effector_explode

Prepares the target rock to break apart. The script gives the effector, the duration and the speed of the fragments.
================
*/
void x_effector_explode(SCRIPT_TRACK *s, INT32 *args)
{
    Effector *p = ((Object *) args[-3])->pUser;

    p->inter_t = 0.0f;
    p->inter_t_len = *(float *) &args[-2];
    p->u.x.speed = *(float *) &args[-1];
    EFF_ROCK_init(s->wp, (Object *) args[-3], p);
}

/*
================
x_copy_obj_pos

Copies the second object's position to the first without adjusting it to the floor
================
*/
void x_copy_obj_pos(SCRIPT_TRACK *s, INT32 *args)
{
    ((Object *) args[-2])->location = ((Object *) args[-1])->location;
}

/*
================
x_memc_sync

Returns nonzero while a memory card operation is in progress and zero when the card system is idle
================
*/
void x_memc_sync(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_sync();
}

/*
================
x_memc_check

Starts a check of memory card slot 0 or 1. The script can poll x_memc_sync until it returns zero.
================
*/
void x_memc_check(SCRIPT_TRACK *s, INT32 *args)
{
    MEMC_check(args[-1]);
}

/*
================
x_memc_gettype

Returns the card type recorded for slot 0 or 1, or zero if the slot has no check result
================
*/
void x_memc_gettype(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_gettype(args[-1]);
}

/*
================
x_memc_getfree

Returns the free space in KB from the last check of card slot 0 or 1, less 2 KB.
An unchecked slot or a card with 2 KB or less free gives zero.
================
*/
void x_memc_getfree(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_getfree(args[-1]);
}

/*
================
x_memc_getform

Returns the format status recorded for memory card slot 0 or 1, or zero if the slot has no check result
================
*/
void x_memc_getform(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_getform(args[-1]);
}

/*
================
x_memc_sysfilesize

Returns the space in KB needed for the game's system files. The first save also needs room for one save file.
================
*/
void x_memc_sysfilesize(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_sysfilesize();
}

/*
================
x_memc_userfilesize

Returns the space in KB needed for one save file
================
*/
void x_memc_userfilesize(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_userfilesize();
}

/*
================
x_memc_sysfileusing

Returns 1 if the directory check reports system data for this game on the card in slot 0 or 1 and 0 otherwise
================
*/
void x_memc_sysfileusing(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_sysfiles(args[-1]);
}

/*
================
x_memc_userfileusing

Returns the number of save files in use on the card in slot 0 or 1, up to 15
================
*/
void x_memc_userfileusing(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = MEMC_userfiles(args[-1]);
}

/*
================
x_initialize

Resets the game configuration and clears the values that scripts and menus pass to each other
================
*/
void x_initialize(SCRIPT_TRACK *s, INT32 *args)
{
    GCNF_reset(pWorld->cnf);
    MENU_clrpost(pWorld->menu);
}

/*
================
x_obj_set_pos

Places the object at the given X, Y and Z coordinates without adjusting its height to the floor
================
*/
void x_obj_set_pos(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-4];

    V3D_SET(&p->location, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_obj_set_x

Moves the object to the given X coordinate without changing its height or Z coordinate
================
*/
void x_obj_set_x(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    p->location.x = *(float *) &args[-1];
}

/*
================
x_obj_set_y

Sets the object's height without adjusting it to the floor
================
*/
void x_obj_set_y(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    p->location.y = *(float *) &args[-1];
}

/*
================
x_obj_set_z

Moves the object to the given Z coordinate without changing its height or X coordinate
================
*/
void x_obj_set_z(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    p->location.z = *(float *) &args[-1];
}

/*
================
x_effector_uvslider

Sets up texture scrolling. The script gives the effector object followed by the U and V speeds.
================
*/
void x_effector_uvslider(SCRIPT_TRACK *s, INT32 *args)
{
    EFF_init_UVSlider(s->wp, (Object *) args[-3], *(float *) &args[-2], *(float *) &args[-1]);
}

/*
================
x_obj_set_mass

Sets the mass of an actor or movable object. Other object types are ignored.
================
*/
void x_obj_set_mass(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];

    switch (p->h.type) {
    case OBJT_ACTOR:
    case OBJT_THING:
        ((Thing *) p->pUser)->mass = *(float *) &args[-1];
        break;
    }
}

/*
================
x_cell_set_flag

Sets the requested flags on the cell alone, leaving its children unchanged. A null cell pointer does nothing.
================
*/
void x_cell_set_flag(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-2]) {
        ((Cell *) args[-2])->h.flags |= args[-1];
    }
}

/*
================
x_cell_reset_flag

Clears the requested flags on the cell alone, leaving its children unchanged. A null cell pointer does nothing.
================
*/
void x_cell_reset_flag(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-2]) {
        ((Cell *) args[-2])->h.flags &= ~args[-1];
    }
}

/*
================
x_obj_get_flag

Returns all the object's flags or zero if the object pointer is null
================
*/
void x_obj_get_flag(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-1]) {
        s->reg = ((Object *) args[-1])->h.flags;
    } else {
        s->reg = 0;
    }
}

/*
================
x_obj_get_x

Returns the object's X coordinate as a float, or zero if the object pointer is null
================
*/
void x_obj_get_x(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-1]) {
        s->reg = *(INT32 *) &((Object *) args[-1])->location.x;
    } else {
        s->reg = 0;
    }
}

/*
================
x_obj_get_y

Returns the object's Y coordinate as a float, or zero if the object pointer is null
================
*/
void x_obj_get_y(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-1]) {
        s->reg = *(INT32 *) &((Object *) args[-1])->location.y;
    } else {
        s->reg = 0;
    }
}

/*
================
x_obj_get_z

Returns the object's Z coordinate as a float, or zero if the object pointer is null
================
*/
void x_obj_get_z(SCRIPT_TRACK *s, INT32 *args)
{
    if (args[-1]) {
        s->reg = *(INT32 *) &((Object *) args[-1])->location.z;
    } else {
        s->reg = 0;
    }
}

/*
================
x_copy_camera

Copies the selected camera's state into the active camera. The camera number must be 0 to 3.
================
*/
void x_copy_camera(SCRIPT_TRACK *s, INT32 *args)
{
    memcpy(s->wp->active_camera, CAM_get_camera(args[-1]), sizeof(Camera));
}

/*
================
x_obj_get_effector

Returns the first effector of the requested type among the object's direct children or zero if none matches.
The object pointer must not be null.
================
*/
void x_obj_get_effector(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-2];
    Object *q;

    s->reg = 0;
    for (q = (Object *) p->h.child; q; q = (Object *) q->h.sibling) {
        if (q->h.type != OBJT_EFFECTOR) {
            continue;
        }
        if (q->pUser && ((Effector *) q->pUser)->e_type == args[-1]) {
            s->reg = (INT32) q;
            break;
        }
    }
}

/*
================
x_skill_lastusing

Returns the number of the skill that was most recently used
================
*/
void x_skill_lastusing(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SKILL_lastusing();
}

/*
================
x_shooter_item

Attaches an object to the player's active shooter so it is carried back on return.
Does nothing if the player has no active shooter.
================
*/
void x_shooter_item(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_shoot_set_item(npc[0], (Object *) args[-1]);
}

/*
================
x_shooter_goto

Sets the target point of the player's active shooter and pulls the player and camera toward it.
The script gives X, Y and Z as floats. Does nothing if the player has no active shooter.
================
*/
void x_shooter_goto(SCRIPT_TRACK *s, INT32 *args)
{
    vec4d v;

    V3D_SET(&v, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
    OBJ_shoot_goto(npc[0], &v);
}

/*
================
x_shooter_status

Returns the current phase of the player's active shooter, or 5 when no shooter is active
================
*/
void x_shooter_status(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = OBJ_shoot_status(npc[0]);
}

/*
================
x_shooter_wait

Pauses the player's active shooter for the given number of updates. Does nothing if the player has no active shooter.
================
*/
void x_shooter_wait(SCRIPT_TRACK *s, INT32 *args)
{
    OBJ_shoot_set_wait(npc[0], args[-1]);
}

/*
================
x_blow

Sets the force on the movable object the player stands on, opposite the player's forward direction scaled by the float argument.
Does nothing if the player is not standing on a movable object.
================
*/
void x_blow(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p;
    Object *obj;

    p = npc[0];
    if ((obj = ((Actor *) p->pUser)->below)) {
        if (obj->h.type == OBJT_THING) {
            V3D_SCALE(&((Thing *) obj->pUser)->force, &p->axis[2], -*(float *) &args[-1]);
        }
    }
}

/*
================
x_obj_get_matid

Returns the material ID of the object's first submodel. Does nothing if the object pointer is null.
================
*/
void x_obj_get_matid(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = (Object *) args[-1];
    Model *q;

    if (p) {
        q = s->wp->model->model[p->h.id];
        s->reg = ((SubModel *) (q + 1))->material;
    }
}

/*
================
x_player_jump

Starts the player's upward jump action and sets its initial upward speed to the float argument
================
*/
void x_player_jump(SCRIPT_TRACK *s, INT32 *args)
{
    if (player_action_start(13, NULL)) {
        Actor *ap = npc[0]->pUser;

        ap->u.p.speed.y = *(float *) &args[-1];
    }
}

/*
================
x_player_dive

This script command does nothing
================
*/
void x_player_dive(SCRIPT_TRACK *s, INT32 *args)
{
}

/*
================
x_shooter_finish

Ends the player's active shooter and exits first-person aiming. Does nothing if the player has no active shooter.
================
*/
void x_shooter_finish(SCRIPT_TRACK *s, INT32 *args)
{
    Object *obj;

    if ((obj = find_shoot_object(npc[0]))) {
        OBJ_shoot_end(obj);
    }
}

/*
================
x_start_time

Resets the frame counter read by x_current_time to zero
================
*/
void x_start_time(SCRIPT_TRACK *s, INT32 *args)
{
    timer_value = 0;
}

/*
================
x_current_time

Returns the frame counter reset by x_start_time
================
*/
void x_current_time(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = timer_value;
}

/*
================
x_dead_entry

Sets the script entry point started when the player's HP reaches zero. A value of -1 disables it.
================
*/
void x_dead_entry(SCRIPT_TRACK *s, INT32 *args)
{
    player_dead_entry = args[-1];
}

/*
================
x_memc_check_dir

Starts a directory and save-file check of memory card slot 0 or 1. The script can poll x_memc_sync until it returns zero.
================
*/
void x_memc_check_dir(SCRIPT_TRACK *s, INT32 *args)
{
    MEMC_fileinfo(args[-1]);
}

/*
================
x_get_level

Recalculates the fairy count and returns the player's current level
================
*/
void x_get_level(SCRIPT_TRACK *s, INT32 *args)
{
    GAMECNF *cnf = pWorld->cnf;

    GCNF_nfairyreculc(cnf);
    s->reg = cnf->lev;
}

/*
================
x_player_damage

Starts the player's damage knockback with the upward speed given by the second float argument.
If the first argument is positive, deals that much damage and returns the remaining HP; otherwise returns zero.
================
*/
void x_player_damage(SCRIPT_TRACK *s, INT32 *args)
{
    if (player_action_start(16, NULL)) {
        Actor *ap = npc[0]->pUser;

        V3D_SCALE(&ap->u.p.speed, &npc[0]->axis[2], -0.5f);
        ap->u.p.speed.y = *(float *) &args[-1];
    }

    s->reg = 0;

    if (args[-2] > 0) {
        s->reg = player_add_damage(s->wp, args[-2]);
    }
}

/*
================
x_reset_mant

Requests a reset of Mariel's cape simulation on the next update. Does nothing if the cape is absent.
================
*/
void x_reset_mant(SCRIPT_TRACK *s, INT32 *args)
{
    if (m_mant) {
        m_mant->h.flags |= 0x10;
    }
}

/*
================
x_zukan

Opens the encyclopedia at the given entry, or at the cover if the argument is negative.
Closing it does not return to the top menu.
================
*/
void x_zukan(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml0 = pWorld->menu->ml;

    ml0[ML_BOOK].post[1] = 1;
    ml0[ML_BOOK].cmd = MLC_CREATE;
    ml0[ML_BOOKC].cmd = MLC_CREATE;
    ml0[ML_BKMANUAL].cmd = MLC_CREATE;
    ml0[ML_BKMANUAL].post[0] = 3;
    ml0[ML_BOOK].post[0] = args[-1];
}

/*
================
x_zukan_isctrl

Returns 1 while the encyclopedia or its entry list has player control and 0 otherwise
================
*/
void x_zukan_isctrl(SCRIPT_TRACK *s, INT32 *args)
{
    MENULIST *ml0 = pWorld->menu->ml;
    int f = 0;

    if (ml0[ML_BOOK].ctrl) {
        f = 1;
    }
    if (ml0[ML_BKFAIRY].ctrl) {
        f = 1;
    }
    s->reg = f;
}

/*
================
x_bgm_loadsync

Returns the background music load status, which is always zero
================
*/
void x_bgm_loadsync(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = SND_bgmloadsync();
}

/*
================
x_time_slow

Slows world time to half speed for the given number of updates. Zero restores normal speed.
================
*/
void x_time_slow(SCRIPT_TRACK *s, INT32 *args)
{
    dwTimeSlow = args[-1];
}

/*
================
x_close_up

Turns close-up rendering on when the argument is nonzero and off when it is zero.
While on, only the player character is rendered, without a shadow.
================
*/
void x_close_up(SCRIPT_TRACK *s, INT32 *args)
{
    bCloseUp = args[-1] != 0;
}

/*
================
x_npc_set_to_floor

Adjusts the NPC's height to the floor and updates the cell it belongs to. Does nothing if the NPC slot is empty.
================
*/
void x_npc_set_to_floor(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p;

    if ((p = npc[args[-1]])) {
        init_to_floor(s->wp, p);
    }
}

/*
================
x_camera_tangent

Sets the follow camera's vertical elevation slope from the given angle in degrees
================
*/
void x_camera_tangent(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    cp->follow_tangent = f_tan(*(float *) &args[-1] * 3.1415927f / 180.0f);
}

/*
================
x_name_clear

Clears the custom name and recorded length of the given miracle fairy slot (0 to 8)
================
*/
void x_name_clear(SCRIPT_TRACK *s, INT32 *args)
{
    MFNAME *nt = &pWorld->cnf->mfname[args[-1]];

    memset(nt->s, 0, sizeof(nt->s));
    nt->len = 0;
}

/*
================
x_startup_patch

Updates the debug flags in the game's script flag array according to the debug switch
================
*/
void x_startup_patch(SCRIPT_TRACK *s, INT32 *args)
{
    GAMECNF *cnf = pWorld->cnf;

    startup_patch(cnf->f);
}

/*
================
x_npc_shadow

Shows or hides the NPC's shadow. A nonzero second argument enables the shadow and zero hides it.
Does nothing if the NPC slot is empty or has no actor data.
================
*/
void x_npc_shadow(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p;

    if ((p = npc[args[-2]])) {
        if (p->pUser) {
            if (args[-1]) {
                ((Actor *) p->pUser)->flags &= ~0x2000;
            } else {
                ((Actor *) p->pUser)->flags |= 0x2000;
            }
        }
    }
}

/*
================
x_staffroll

Starts the staff roll together with its accompanying movie
================
*/
void x_staffroll(SCRIPT_TRACK *s, INT32 *args)
{
    MENUROOT *mt = pWorld->menu;
    MENULIST *ml = mt->ml;

    ml[ML_MOVIE].x = 0x6C00;
    ml[ML_MOVIE].y = 0x7C80;
    ml[ML_MOVIE].z = 0;
    ml[ML_MOVIE].w = 128;
    ml[ML_MOVIE].h = 128;
    ml[ML_MOVIE].f |= MLF_X | MLF_Y | MLF_Z | MLF_W | MLF_H;
    ml[ML_STFROL].post[0] = 1;

    ml[ML_MOVIE].cmd = MLC_CREATE;
    ml[ML_STFROL].cmd = MLC_CREATE;
    SND_movplay(14, 8);
}

/*
================
x_staffroll_sync

Returns 1 while the staff roll is still running and 0 once it has finished
================
*/
void x_staffroll_sync(SCRIPT_TRACK *s, INT32 *args)
{
    MENUROOT *mt = pWorld->menu;

    s->reg = mt->ml[ML_STFROL].post[0];
}

/*
================
x_staffroll_rel

Closes the staff roll and its accompanying movie
================
*/
void x_staffroll_rel(SCRIPT_TRACK *s, INT32 *args)
{
    MENUROOT *mt = pWorld->menu;
    MENULIST *ml = mt->ml;

    ml[ML_MOVIE].cmd = MLC_CLOSE;
    ml[ML_STFROL].cmd = MLC_CLOSE;
}

/*
================
x_warphook

Sets the script entry point run when the player warps from the world map or return menu. Zero disables it.
================
*/
void x_warphook(SCRIPT_TRACK *s, INT32 *args)
{
    WHOK_set(args[-1]);
}

/*
================
x_last_map

Returns the map number the player came from before the last map change
================
*/
void x_last_map(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = last_map;
}

/*
================
x_camera_set_spring

Sets the active camera's follow spring length, stiffness and damping from three float arguments
================
*/
void x_camera_set_spring(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    cp->stable_spring_len = cp->current_spring_len = *(float *) &args[-3];
    cp->spring_const = *(float *) &args[-2];
    cp->spring_damping = *(float *) &args[-1];
}

/*
================
x_camera_set_collision

Enables or disables collision checks on the active camera. A nonzero argument turns them on and zero turns them off.
================
*/
void x_camera_set_collision(SCRIPT_TRACK *s, INT32 *args)
{
    Camera *cp = s->wp->active_camera;

    if (args[-1]) {
        cp->h.flags |= 0x10;
    } else {
        cp->h.flags &= ~0x10;
    }
}

/*
================
x_shadow_on

Turns character shadows on when the argument is nonzero and off when it is zero
================
*/
void x_shadow_on(SCRIPT_TRACK *s, INT32 *args)
{
    bShadowOn = args[-1];
}

/*
================
x_warp2

Requests a map change and sets where the player arrives, with the facing direction in degrees.
The last argument is a script entry point to run after a same-map warp, or -1 for none.
================
*/
void x_warp2(SCRIPT_TRACK *s, INT32 *args)
{
    next_map = args[-6];
    V3D_SET(&warp_pos, *(float *) &args[-5], *(float *) &args[-4], *(float *) &args[-3]);
    warp_dir = *(float *) &args[-2] * 3.1415927f / 180.0f;
    nWarpFunc = args[-1];

    _change_flag |= 0x1000;
    _new_mode = 1;
}

/*
================
x_npc_floor_reset

Clears the NPC's current floor and updates the cell it belongs to. Does nothing if the NPC slot is empty or has no actor data.
================
*/
void x_npc_floor_reset(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-1]];

    if (p && p->pUser) {
        ((Actor *) p->pUser)->floor = NULL;
        update_object_cell(p);
    }
}

/*
================
x_get_player_action

Returns the player's current action number
================
*/
void x_get_player_action(SCRIPT_TRACK *s, INT32 *args)
{
    s->reg = ((Actor *) npc[0]->pUser)->action;
}

/*
================
x_kill_player_speed

Clears the player's sliding force so the player stops sliding. Does nothing if the player or its actor data is absent.
================
*/
void x_kill_player_speed(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[0];
    Actor *ap;

    if (p && (ap = p->pUser)) {
        ap->flags &= ~0x200;
        V3D_SET(&ap->force, 0.0f, 0.0f, 0.0f);
    }
}

/*
================
x_eventugokasichadameyo

Returns 1 if a menu is open, player control is locked, or the player is in first-person or targeting mode, and 0 otherwise
================
*/
void x_eventugokasichadameyo(SCRIPT_TRACK *s, INT32 *args)
{
    if (in_menu) {
        s->reg = 1;
    } else if (lock_player) {
        s->reg = 1;
    } else if (in_first_person) {
        s->reg = 1;
    } else if (targeting) {
        s->reg = 1;
    } else {
        s->reg = 0;
    }
}

/*
================
x_opt_backup

Saves a copy of the current option settings so x_opt_restore can undo later changes
================
*/
void x_opt_backup(SCRIPT_TRACK *s, INT32 *args)
{
    GCNF_backup(pWorld->cnf);
}

/*
================
x_opt_restore

Restores the option settings saved by x_opt_backup and applies them
================
*/
void x_opt_restore(SCRIPT_TRACK *s, INT32 *args)
{
    GCNF_restore(pWorld->cnf);
}

/*
================
x_npc_pos_noinit

Places the NPC at the given coordinates without adjusting it to the floor.
If the NPC has actor data, clears its current floor and updates the cell it belongs to. Does nothing if the NPC slot is empty.
================
*/
void x_npc_pos_noinit(SCRIPT_TRACK *s, INT32 *args)
{
    Object *p = npc[args[-4]];

    if (p) {
        V3D_SET(&p->location, *(float *) &args[-3], *(float *) &args[-2], *(float *) &args[-1]);
        if (p->pUser) {
            ((Actor *) p->pUser)->floor = NULL;
            update_object_cell(p);
        }
    }
}

void (*scr_func_tab[])() = {
    x_print, x_random, x_test, x_set, x_event, x_music, x_clear, x_askyn, x_vsyncwait, x_select, x_effect, x_warp,
    x_fade, x_close_window, x_cr, x_start_event, x_finish_event, x_trig, x_pad, x_rotate_object, x_camera_mode,
    x_camera_target, x_camera_pos, x_camera_look_at, x_npc_pos, x_set_name, x_npc_move_to, x_wait_npc_move,
    x_npc_look_to, x_npc_set_flag, x_effector_set_flyer, x_npc_distance, x_npc_close_to, x_npc_set_motion,
    x_npc_set_target, x_npc_look_at, x_get_object, x_npc_reset_flag, x_run, x_is_track_end, x_add_particle,
    x_npc_set_anim, x_npc_set_next_anim, x_npc_get_anim, x_npc_get_anim_flag, x_camera_get_fov, x_camera_set_fov,
    x_npc_set_pos_from_anim, x_particle_stop, x_particle_start, x_npc_reset_figure, x_camera_set_params,
    x_camera_interpolate, x_camera_set_params_max, x_camera_interpolate_max, x_effector_flyer_height,
    x_npc_add_particle, x_npc_particle_rotate, x_show_menu, x_hide_menu, x_open_talk_window, x_npc_turn_to,
    x_reset_time, x_obj_from_npc, x_npc_turn, x_npc_get_motion, x_effector, x_effector_add_key, x_effector_target,
    x_set_window_param, x_set_window_id, x_camera_orientation_max, x_camera_pos_max, x_camera_set_fov_rad,
    x_npc_bitmap, x_effector_fov_setting, x_effector_set_parent, x_npc_get_effector, x_effector_destroy,
    x_volume_fog, x_effector_translate, x_effector_rotate, x_effector_rotate_orientation, x_camera_orientation,
    x_load_saf, x_get_value, x_set_value, x_iadd, x_isub, x_fadd, x_fsub, x_imul, x_idiv, x_fmul, x_fdiv, x_itof,
    x_ftoi, x_release_saf, x_get_hp, x_set_hp, x_get_ap, x_set_ap, x_get_maxap, x_set_maxap, x_get_credit,
    x_set_credit, x_get_equipfairy, x_set_equipfairy, x_get_material, x_set_material, x_bgm_entry, x_sfx_reset,
    x_sfx_reverb, x_sfx_inst2d, x_sfx_perm2d, x_sfx_stop2d, x_sfx_inst3d, x_sfx_perm3d, x_sfx_stop3d, x_vox_play2d,
    x_vox_play3d, x_vox_stop, x_sell_reset, x_sell_append, x_sell_items, x_bann_topmenu, x_open_menu, x_close_menu,
    x_proc_menu, x_sync_menu, x_result_menu, x_bgm_volume, x_bgm_pitch, x_bgm_tempo, x_bgm_reverb, x_bgm_mute,
    x_post_menu, x_move_menu, x_set_fade, x_is_fade_finished, x_fade_enable, x_col_menu, x_sfx_loadfile, x_ease,
    x_sin, x_cos, x_effector_attach_index, x_effector_reset_fairytail, x_obj_set_flag, x_obj_reset_flag,
    x_obj_move, x_obj_rotate, x_get_effector_target, x_effector_attach_vector, x_printf, x_selllist_clear,
    x_selllist_add, x_material_mixing, x_fairy_birth, x_get_synchro, x_set_synchro, x_top_synchro, x_movie_attach,
    x_get_materialvalue, x_set_material_color, x_set_material_alpha, x_set_ambient, x_get_ambient,
    x_effector_itype, x_effector_set_iflag, x_effector_reset_iflag, x_effector_color_source,
    x_effector_color_target, x_effector_rgb_to_hsv, x_effector_target_material, x_effector_target_light,
    x_effector_start, x_light_enable, x_light_add, x_light_set_color, x_light_set_attenuation, x_light_set_range,
    x_light_set_falloff, x_light_set_position, x_light_set_direction, x_light_from_id, x_npc_material,
    x_camera_set_flag, x_camera_reset_flag, x_change_camera, x_attach_skill, x_player_action, x_sfx_pan2d,
    x_sfx_volume2d, x_sfx_volume3d, x_sfx_pitch2d, x_sfx_pitch3d, x_sfx_tempo2d, x_sfx_tempo3d, x_sfx_mute2d,
    x_sfx_mute3d, x_randmat_issucc, x_start_skill_effect, x_stop_skill_effect, x_obj_to_thing, x_set_camera_z,
    x_reset_camera_z, x_set_fade_ext, x_randomset, x_find_front_object, x_set_object_id, x_get_object_id,
    x_camera_position_from_target, x_copy_npc_axis, x_climb_top, x_climb_bottom, x_post_fade, x_set_warpfadeout,
    x_set_warpfadein, x_particle_rotate_enable, x_create_null_object, x_effector_attacher_axis,
    x_effector_morph_object, x_effector_is_finished, x_volume_fog_radius, x_skybox_enable, x_skybox_color,
    x_is_distance_near, x_particle_deviation, x_particle_gravity_delta, x_particle_color_delta,
    x_particle_size_delta, x_particle_speed_delta, x_add_flare, x_sfx_deadline, x_sfx_animreset, x_sfx_animset,
    x_sfx_animfoot, x_create_water_surface, x_set_water_flow, x_set_water_reflection, x_effector_set_drip,
    x_set_water_def_damping, x_set_water_morph, x_fill_water_damping, x_set_water_perturbation, x_water_circular,
    x_set_npc_transparency, x_add_foggy_bitmap, x_load_npc, x_npc_turn_to_obj, x_object_pos, x_movie_stop,
    x_movie_pause, x_movie_rst, x_effector_add_lwkey, x_swap_npc, x_obj_push_direction, x_get_obj_from_id,
    x_obj_get_above_obj, x_obj_get_below_obj, x_npc_get_below_obj, x_sfx_animclimb, x_skill_byebye, x_map_reset,
    x_map_load, x_map_current, x_map_fairy, x_map_unfairy, x_map_treasure, x_map_untreasure, x_map_color,
    x_get_obj_pos, x_f_le, x_f_ge, x_f_lt, x_f_gt, x_map_enable, x_map_mini, x_show_mant, x_thing_set_notify,
    x_thing_reset_notify, x_rain, x_obj_rotate_local, x_obj_reset_rotation, x_sfx_animpush, x_name_set,
    x_name_reset, x_effector_bubble, x_cell_ambient, x_cell_add_light, x_cell_reset_light, x_light_id,
    x_light_set_flag, x_light_reset_flag, x_sfx_inst3dpos, x_sfx_perm3dpos, x_effector_explode, x_copy_obj_pos,
    x_memc_sync, x_memc_check, x_memc_gettype, x_memc_getfree, x_memc_getform, x_memc_sysfilesize,
    x_memc_userfilesize, x_memc_sysfileusing, x_memc_userfileusing, x_initialize, x_obj_set_pos, x_obj_set_x,
    x_obj_set_y, x_obj_set_z, x_effector_uvslider, x_obj_set_mass, x_cell_set_flag, x_cell_reset_flag,
    x_obj_get_flag, x_obj_get_x, x_obj_get_y, x_obj_get_z, x_copy_camera, x_obj_get_effector, x_skill_lastusing,
    x_shooter_item, x_shooter_goto, x_shooter_status, x_shooter_wait, x_blow, x_obj_get_matid, x_player_jump,
    x_player_dive, x_shooter_finish, x_start_time, x_current_time, x_dead_entry, x_memc_check_dir, x_get_level,
    x_player_damage, x_reset_mant, x_zukan, x_zukan_isctrl, x_bgm_loadsync, x_time_slow, x_close_up,
    x_npc_set_to_floor, x_camera_tangent, x_name_clear, x_startup_patch, x_npc_shadow, x_staffroll,
    x_staffroll_sync, x_staffroll_rel, x_warphook, x_last_map, x_camera_set_spring, x_camera_set_collision,
    x_shadow_on, x_warp2, x_npc_floor_reset, x_get_player_action, x_kill_player_speed, x_eventugokasichadameyo,
    x_opt_backup, x_opt_restore, x_npc_pos_noinit
};
