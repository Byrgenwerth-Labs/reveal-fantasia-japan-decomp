// worldmap.c -- the world map and its destination selector

#include "common.h"

/*
================
_position

Fills in defaults for the map's position, size and colour where the caller left them out.
Clears the flags that tell which values the caller supplied.
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8000;
    }
    if (!(f & MLF_Z)) {
        ml->z = -1;
    }
    if (!(f & MLF_W)) {
        ml->w = 256;
    }
    if (!(f & MLF_H)) {
        ml->h = 256;
    }
    if (!(f & MLF_R)) {
        ml->r = 255;
    }
    if (!(f & MLF_G)) {
        ml->g = 255;
    }
    if (!(f & MLF_B)) {
        ml->b = 255;
    }
    if (!(f & MLF_A)) {
        ml->a = 255;
    }
    ml->f = 0;
}

/*
================
_reset

Refreshes the place names and moves the cursor to the first visible one.
If none are visible, the cursor stays where it was.
================
*/
static void _reset(WMAP *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
    WMAP_updatetext(mt, ml0, pWorld->font, cnf);

    {
        WMAPCEL *ct;
        int i;

        for (i = 1, ct = &mt->wc[1]; i < 19; i++, ct++) {
            if (ct->mov) {
                mt->cur = i;
                break;
            }
        }
    }
}

/*
================
WMAP_create

Opens the world map under elte and returns the new menu, replacing any previous map.
The game stops drawing the world until the map starts to close.
================
*/
void *WMAP_create(void *elte)
{
    WMAP *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_WORLDMAP];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        WMAP_kill(ml->lut);
    }
    mt = MENU_const(sizeof(WMAP));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[13]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 640, 448, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x13;
    mt->wv.lwait = 0;

    mt->m.ctrl = WMAP_ctrl;
    mt->m.draw = WMAP_draw;
    mt->fct = 0;

    _reset(mt, ml, ml0, cnf);
    pWorld->active_camera->h.flags |= 0x4000000;
    return mt;
}

/*
================
WMAP_close

Starts fading out the map and lets the world show through until the menu closes
================
*/
void WMAP_close(void *menu)
{
    pWorld->active_camera->h.flags &= ~0x4000000;
    ((MENU *) menu)->ctrl = WMAP_ctrl_close;
}

/*
================
WMAP_kill

Closes the map immediately, frees its labels and restores the view of the world
================
*/
void WMAP_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_WORLDMAP];

    FNT_relcell(&((WMAP *) menu)->wv);
    pWorld->active_camera->h.flags &= ~0x4000000;
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
_seek_up

Returns the distance up plus the distance across to a place above the cursor.
With mode set, the place can be at most 1.3 times as far across as it is up.
For a rejected place the result exceeds any distance on the map.
================
*/
static float _seek_up(MOVELIST *src, MOVELIST *dst, int mode)
{
    if (src->my <= dst->my) {
        return 100000000000.0f;
    }
    if (mode && (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx) >
            (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my) * 1.3f) {
        return 100000000000.0f;
    }

    return (float) (src->my - dst->my) +
            (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx);
}

/*
================
_seek_right

Returns the distance across plus the vertical distance to a place right of the cursor.
With mode set, the vertical distance can be at most 1.3 times the horizontal distance.
For a rejected place the result exceeds any distance on the map.
================
*/
static float _seek_right(MOVELIST *src, MOVELIST *dst, int mode)
{
    if (src->mx >= dst->mx) {
        return 100000000000.0f;
    }
    if (mode && (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my) >
            (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx) * 1.3f) {
        return 100000000000.0f;
    }

    return (float) (dst->mx - src->mx) +
            (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my);
}

/*
================
_seek_down

Returns the distance down plus the distance across to a place below the cursor.
With mode set, the place can be at most 1.3 times as far across as it is down.
For a rejected place the result exceeds any distance on the map.
================
*/
static float _seek_down(MOVELIST *src, MOVELIST *dst, int mode)
{
    if (src->my >= dst->my) {
        return 100000000000.0f;
    }
    if (mode && (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx) >
            (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my) * 1.3f) {
        return 100000000000.0f;
    }

    return (float) (dst->my - src->my) +
            (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx);
}

/*
================
_seek_left

Returns the distance across plus the vertical distance to a place left of the cursor.
With mode set, the vertical distance can be at most 1.3 times the horizontal distance.
For a rejected place the result exceeds any distance on the map.
================
*/
static float _seek_left(MOVELIST *src, MOVELIST *dst, int mode)
{
    if (src->mx <= dst->mx) {
        return 100000000000.0f;
    }
    if (mode && (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my) >
            (dst->mx - src->mx >= 0 ? dst->mx - src->mx : src->mx - dst->mx) * 1.3f) {
        return 100000000000.0f;
    }

    return (float) (src->mx - dst->mx) +
            (dst->my - src->my >= 0 ? dst->my - src->my : src->my - dst->my);
}

/*
================
_seek

Returns 0 if place n is hidden. Otherwise measures its label, finds the next place
in each direction and returns 1. The cursor stays at n where there is no such place.
================
*/
static int _seek(WMAP *mt, WMAPCEL *ct, GAMECNF *cnf, int n)
{
    MOVELIST *mov = &movelist[n];
    int i;
    float k1, k2;

    // Flag 340 + n determines whether place n appears on the map.
    if (!GCNF_FLAG(cnf, n + 340)) {
        ct->mov = NULL;
        return 0;
    }

    ct->nc[0] = ct->nc[1] = ct->nc[2] = ct->nc[3] = n;
    ct->mov = mov;
    ct->len = STR_length(mov->name, 1) * 10 - 16;

    // Each search starts just after n and wraps around. The last place wins a tie.
    k1 = 1000000000.0f;
    for (i = n + 1; i < 19; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_up(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[0] = i;
            k1 = k2;
        }
    }
    for (i = 1; i < n; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_up(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[0] = i;
            k1 = k2;
        }
    }

    // If no place fits the angle limit, try again without it.
    if (k1 > 900000000.0f) {
        for (i = n + 1; i < 19; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_up(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[0] = i;
                k1 = k2;
            }
        }
        for (i = 1; i < n; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_up(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[0] = i;
                k1 = k2;
            }
        }
    }

    k1 = 1000000000.0f;
    for (i = n + 1; i < 19; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_right(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[1] = i;
            k1 = k2;
        }
    }
    for (i = 1; i < n; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_right(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[1] = i;
            k1 = k2;
        }
    }

    if (k1 > 900000000.0f) {
        for (i = n + 1; i < 19; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_right(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[1] = i;
                k1 = k2;
            }
        }
        for (i = 1; i < n; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_right(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[1] = i;
                k1 = k2;
            }
        }
    }

    k1 = 1000000000.0f;
    for (i = n + 1; i < 19; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_down(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[2] = i;
            k1 = k2;
        }
    }
    for (i = 1; i < n; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_down(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[2] = i;
            k1 = k2;
        }
    }

    if (k1 > 900000000.0f) {
        for (i = n + 1; i < 19; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_down(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[2] = i;
                k1 = k2;
            }
        }
        for (i = 1; i < n; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_down(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[2] = i;
                k1 = k2;
            }
        }
    }

    k1 = 1000000000.0f;
    for (i = n + 1; i < 19; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_left(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[3] = i;
            k1 = k2;
        }
    }
    for (i = 1; i < n; i++) {
        if (!GCNF_FLAG(cnf, i + 340)) {
            continue;
        }
        k2 = _seek_left(mov, &movelist[i], 1);
        if (k2 <= k1) {
            ct->nc[3] = i;
            k1 = k2;
        }
    }

    if (k1 > 900000000.0f) {
        for (i = n + 1; i < 19; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_left(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[3] = i;
                k1 = k2;
            }
        }
        for (i = 1; i < n; i++) {
            if (!GCNF_FLAG(cnf, i + 340)) {
                continue;
            }
            k2 = _seek_left(mov, &movelist[i], 0);
            if (k2 <= k1) {
                ct->nc[3] = i;
                k1 = k2;
            }
        }
    }
    return 1;
}

/*
================
WMAP_updatetext

Rebuilds the cursor paths and centres each visible name on the map.
Places without map data appear in pink and cannot be chosen for travel.
================
*/
void WMAP_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    WMAP *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;

    FNT_relcell(wv);

    mt->wc[0].mov = NULL;
    {
        WMAPCEL *ct = &mt->wc[1];
        MOVELIST *mov;
        int i, j = 0;

        for (i = 1, mov = &movelist[1]; i < 19; i++, mov++) {
            if (_seek(mt, ct, cnf, i)) {
                if ((mapdata + mov->map)->pos && (mapdata + mov->map)->size) {
                    mt->at.r0 = 200;
                    mt->at.r1 = 0;
                    mt->at.g0 = 200;
                    mt->at.g1 = 0;
                    mt->at.b0 = 200;
                    mt->at.b1 = 0;
                } else {
                    mt->at.r0 = 250;
                    mt->at.r1 = 0;
                    mt->at.g0 = 150;
                    mt->at.g1 = 0;
                    mt->at.b0 = 150;
                    mt->at.b1 = 0;
                }

                ap->x = (mov->mx - (ct->len >> 1)) << 4;
                ap->y = (mov->my - 12) << 3;
                FNT_str(fp, ap, 1, mov->name);
                j++;
            }
            ct++;
        }
        mt->cmax = j;
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
_ctrl_comm

Moves the cursor and lets the player return to the top menu or choose a destination.
Some dungeons ask for confirmation in a second menu.
For direct travel, the next update requests the map change and closes the menus.
================
*/
static void _ctrl_comm(WMAP *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_WORLDMAP];

    if (mt->isset) {
        _change_flag |= 0x1000;
        _new_mode = 1;
        in_menu = FALSE;

        ml0[ML_WORLDMAP].cmd = MLC_CLOSE;
        ml0[ML_WMAPMAN].cmd = MLC_CLOSE;
        ml0[ML_TOPMENU].cmd = MLC_CLOSE;
        ml0[ML_HAPBAR].cmd = MLC_CLOSE;
        ml0[ML_R12BAR_R1].cmd = MLC_CLOSE;
        ml0[ML_R12BAR_R2].cmd = MLC_CLOSE;
        ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
        ml0[ML_STATWIN].cmd = MLC_CLOSE;
        ml0[0].ctrl = 1;
        ml0[ML_WORLDMAP].ctrl = 0;
    } else if (ml->ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;

            // The high half of each entry signals a move in that direction.
            if (STICK_STEPS(mt->stick[0])) {
                pd |= SCE_PADLup;
                STICK_STEPS(mt->stick[0]) = 0;
            }
            if (STICK_STEPS(mt->stick[1])) {
                pd |= SCE_PADLright;
                STICK_STEPS(mt->stick[1]) = 0;
            }
            if (STICK_STEPS(mt->stick[2])) {
                pd |= SCE_PADLdown;
                STICK_STEPS(mt->stick[2]) = 0;
            }
            if (STICK_STEPS(mt->stick[3])) {
                pd |= SCE_PADLleft;
                STICK_STEPS(mt->stick[3]) = 0;
            }
        } else {
            pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);
        }
        Pad0->trigger &= 0x0600;

        if (mt->cmax) {
            if (pd & (SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft)) {
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }
            if (pd & SCE_PADLup) {
                mt->cur = mt->wc[mt->cur].nc[0];
            }
            if (pd & SCE_PADLright) {
                mt->cur = mt->wc[mt->cur].nc[1];
            }
            if (pd & SCE_PADLdown) {
                mt->cur = mt->wc[mt->cur].nc[2];
            }
            if (pd & SCE_PADLleft) {
                mt->cur = mt->wc[mt->cur].nc[3];
            }
        }

        if (pd & SCE_PADRdown) {
            ml0[ML_WORLDMAP].cmd = MLC_CLOSE;
            ml0[ML_WMAPMAN].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_HAPBAR].cmd = MLC_SHOW;
            ml0[ML_R12BAR_R1].cmd = MLC_SHOW;
            ml0[ML_R12BAR_R2].cmd = MLC_SHOW;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;
            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_WORLDMAP].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            MOVELIST *mov = mt->wc[mt->cur].mov;

            if (!mov) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            } else if (!(mapdata + mov->map)->pos || !(mapdata + mov->map)->size) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            } else if (mov->dung >= 0 && ((UINT8 *) cnf->f)[45 + mov->dung]) {
                ml0[ML_RANDMAT].cmd = MLC_CREATE;
                ml0[ML_RANDMAT].ctrl = 1;
                ml0[ML_WORLDMAP].ctrl = 0;
                ml0[ML_WORLDMAP].post[0] = mt->cur;
                ml0[ML_RANDMAT].post[0] = mov->dung;
                ml0[ML_RANDMAT].x = (mov->wx << 4) + 0x6C00;
                ml0[ML_RANDMAT].y = (mov->wy << 3) + 0x7900;
                ml0[ML_RANDMAT].f |= MLF_X | MLF_Y;

                SND_sfxplay2d_inst(0x100, 0, 256, 0);
            } else {
                int hook = WHOK_get();

                if (hook) {
                    SCR_init_script_pc(pWorld->script, hook, mov->map, 0);
                    WHOK_reset();
                }
                SND_sfxplay2d_inst(0x100, 0, 256, 0);

                next_map = mov->map;
                V3D_SET(&warp_pos, mov->x, mov->z, mov->y);
                warp_dir = mov->dir * 3.1415927f / 180.0f;
                mt->isset = 1;
            }
        }
    }
}

/*
================
WMAP_ctrl

Moves the map towards the position, size and colour in its menu entry.
Advances the highlight, handles input and returns 0 to keep the menu open.
================
*/
int WMAP_ctrl(void *menu, void *mlist, int tick)
{
    WMAP *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_WORLDMAP];
    int i, n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
WMAP_ctrl_close

Fades out the map. Returns 0 while the map is visible and 1 once the menu closes.
================
*/
int WMAP_ctrl_close(void *menu, void *mlist, int tick)
{
    WMAP *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_WORLDMAP];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        WMAP_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
WMAP_draw

Draws the map, a dark plate behind the name of each place, a pulsing one behind the place under the cursor, and the names.
Does nothing while the map is fully transparent. Returns 0.
================
*/
int WMAP_draw(void *menu, void *mlist, int tick)
{
    WMAP *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_WORLDMAP];    // guess: nothing reads it
    FontContainer *fp;
    WMAPCEL *ct;
    MOVELIST *mov;
    int i;
    int jl, jm, jr;
    int ox1, ox2, oy;
    int alp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -320 * 16, -112 * 16);

        // Each name has two end pieces and a middle stretched to fit the text.
        // Each piece has its own row of 19 sets of four vertices.
        for (i = jl = jm = jr = 0, ct = mt->wc; i < 19;
                i++, ct++, jl += 4, jm += 4, jr += 4) {
            mov = ct->mov;
            if (mov) {
                ox1 = ((mov->mx - (ct->len >> 1)) << 4) - (320 + 8) * 16;
                ox2 = ((mov->mx + (ct->len >> 1)) << 4) - (320 - 8) * 16;
                oy = ((mov->my - 16) << 4) / 2 - 112 * 16;
                TXS_updvtx(&mt->v[140 + jl], &mt->m.nf, MENU_TEXTURE(menu, 3), ox1, oy);
                TXS_updvtx_size(&mt->v[216 + jm], &mt->m.nf, MENU_TEXTURE(menu, 4),
                        ox1 + 16 * 16, oy, (ct->len * 256) >> 4, 256);
                TXS_updvtx(&mt->v[292 + jr], &mt->m.nf, MENU_TEXTURE(menu, 5), ox2, oy);
            }
        }
    }

    // The first set of each row belongs to place 0, the Tree Hut, which the map never shows. So the highlight has it: at the place under the
    // cursor, in every picture, even when the map hasn't moved.
    if (mt->cmax) {
        i = mt->cur;
        ct = &mt->wc[i];
        mov = ct->mov;
        if (mov) {
            ox1 = ((mov->mx - (ct->len >> 1)) << 4) - (320 + 8) * 16;
            ox2 = ((mov->mx + (ct->len >> 1)) << 4) - (320 - 8) * 16;
            oy = ((mov->my - 16) << 3) - 112 * 16;
            TXS_updvtx(&mt->v[140], &mt->m.nf, MENU_TEXTURE(menu, 3), ox1, oy);
            TXS_updvtx_size(&mt->v[216], &mt->m.nf, MENU_TEXTURE(menu, 4),
                    ox1 + 16 * 16, oy, (ct->len * 256) >> 4, 256);
            TXS_updvtx(&mt->v[292], &mt->m.nf, MENU_TEXTURE(menu, 5), ox2, oy);
        }
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);
        UINT32 rgbat = 0xFFFFFF;

        if (mt->fct & 0x10) {
            rgbat |= (40 + (16 - (mt->fct & 0xF)) * 4) << 24;
        } else {
            rgbat |= (40 + (mt->fct & 0xF) * 4) << 24;
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);

        for (i = jl = jm = jr = 0, ct = mt->wc; i < 19;
                i++, ct++, jl += 4, jm += 4, jr += 4) {
            mov = ct->mov;
            if (mov) {
                GRBAT_set_txsa(&mt->v[140 + jl], MENU_TEXTURE(menu, 3), 0x40000000, alp);
                GRBAT_set_txsa(&mt->v[216 + jm], MENU_TEXTURE(menu, 4), 0x40000000, alp);
                GRBAT_set_txsa(&mt->v[292 + jr], MENU_TEXTURE(menu, 5), 0x40000000, alp);
            }
        }
        GRBAT_set_txsa(&mt->v[140], MENU_TEXTURE(menu, 3), rgbat, alp);
        GRBAT_set_txsa(&mt->v[216], MENU_TEXTURE(menu, 4), rgbat, alp);
        GRBAT_set_txsa(&mt->v[292], MENU_TEXTURE(menu, 5), rgbat, alp);
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
WMAP_dispat

Handles commands for the world map. Creating or showing an existing map refreshes
the names and selects the first visible place.
================
*/
void WMAP_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    WMAP *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = WMAP_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            WMAP_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            WMAP_kill(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_HIDE:
        if (mt) {
            mt->m.f |= MENUF_HIDDEN;
        }
        break;
    case MLC_SHOW:
        if (mt) {
            mt->m.f &= ~MENUF_HIDDEN;
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = WMAP_create(root);
        }
        break;
    }
}
