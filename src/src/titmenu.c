// titmenu.c -- the title screen and its menu

#include "common.h"

/*
================
_position

Fills in the title menu's default position, size and colour where the caller left them out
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
        ml->z = 2;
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
TITM_create

Replaces any previous title menu and returns the new one under elte.
The cursor starts on the second choice. A value of -1 in post[4] means the player has yet to confirm a choice.
================
*/
void *TITM_create(void *elte)
{
    TITM *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_TITMENU];

    if (ml->lut) {
        TITM_kill(ml->lut);
    }
    mt = MENU_const(sizeof(TITM));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[17]);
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

    mt->fct = 0;
    mt->cur = 1;
    mt->m.ctrl = TITM_ctrl;
    mt->m.draw = TITM_draw;

    ml->post[4] = -1;
    return mt;
}

/*
================
TITM_close

Starts fading out the title menu so it can close when it disappears
================
*/
void TITM_close(void *menu)
{
    ((MENU *) menu)->ctrl = TITM_ctrl_close;
}

/*
================
TITM_kill

Removes the title menu immediately, even during a fade
================
*/
void TITM_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_TITMENU].lut = NULL;
    MENU_close(menu);
}

/*
================
_ctrl_comm

Moves the cursor up or down while the title menu accepts input.
Circle puts the choice in post[4] and stops the menu from taking further input.
================
*/
static void _ctrl_comm(TITM *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_TITMENU];

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= ~(SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);
            if (STICK_STEPS(mt->stick[0])) {
                pd |= SCE_PADLup;
                STICK_STEPS(mt->stick[0]) = 0;
            }
            if (STICK_STEPS(mt->stick[2])) {
                pd |= SCE_PADLdown;
                STICK_STEPS(mt->stick[2]) = 0;
            }
        } else {
            pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLdown);
        }
        Pad0->trigger &= 0x600;

        if (pd & SCE_PADLup) {
            mt->cur = MAX(mt->cur - 1, 0);
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if (pd & SCE_PADLdown) {
            if (GCNF_FLAG(cnf, 8190)) {
                mt->cur = MIN(mt->cur + 1, 4);
            } else {
                mt->cur = MIN(mt->cur + 1, 3);
            }
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }
        if (pd & SCE_PADRright) {
            ml->post[4] = mt->cur;
            SND_sfxplay2d_inst(0x101, 0, 256, 0);
            ml->ctrl = 0;
        }
    }
}

/*
================
TITM_ctrl

Fades parts of the title screen in or out as requested in post[0] through post[3].
The selected choice pulses while the others stay dim. Returns 0 to keep the menu open.
================
*/
int TITM_ctrl(void *menu, void *mlist, int tick)
{
    TITM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TITMENU];
    int i;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

    if (n & 0x10) {
        n = 16 - (n & 0xF);
    } else {
        n = mt->fct & 0xF;
    }
    n *= 4;
    n += 40;

    if (ml->post[0]) {
        mt->alg = MIN(mt->alg + 3, 128);
    } else {
        mt->alg = MAX(mt->alg - 3, 0);
    }
    if (ml->post[1]) {
        mt->acr = MIN(mt->acr + 3, 128);
    } else {
        mt->acr = MAX(mt->acr - 3, 0);
    }
    if (ml->post[2]) {
        mt->ast = n;
    } else {
        mt->ast = MAX(mt->ast - 3, 0);
    }
    if (ml->post[3]) {
        for (i = 0; i < 4; i++) {
            if (i == mt->cur) {
                mt->acur[i] = n;
            } else {
                mt->acur[i] = MAX(mt->acur[i] - 3, 50);
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            mt->acur[i] = MAX(mt->acur[i] - 3, 0);
        }
    }

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
TITM_ctrl_close

Fades out the whole title menu. Returns 0 while it is visible and 1 once it has closed.
================
*/
int TITM_ctrl_close(void *menu, void *mlist, int tick)
{
    TITM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TITMENU];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        TITM_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
TITM_draw

Draws the title screen and its four menu choices, skipping the parts that have faded out.
Returns 0 even when the whole menu is invisible.
================
*/
int TITM_draw(void *menu, void *mlist, int tick)
{
    TITM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TITMENU];    // guess: nothing reads it

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -283 * 16, -189 * 8);
        TXS_updvtx(&mt->v[680], &mt->m.nf, MENU_TEXTURE(menu, 2), -145 * 16, 34 * 8);
        TXS_updvtx(&mt->v[786], &mt->m.nf, MENU_TEXTURE(menu, 3), -268 * 16, 184 * 8);
        TXS_updvtx(&mt->v[928], &mt->m.nf, MENU_TEXTURE(menu, 4), -52 * 16, 12 * 8);
        TXS_updvtx(&mt->v[970], &mt->m.nf, MENU_TEXTURE(menu, 5), -52 * 16, 41 * 8);
        TXS_updvtx(&mt->v[1012], &mt->m.nf, MENU_TEXTURE(menu, 6), -42 * 16, 72 * 8);
        TXS_updvtx(&mt->v[1048], &mt->m.nf, MENU_TEXTURE(menu, 7), -22 * 16, 101 * 8);
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);

        GRBAT_reset();
        GRBAT_set_bgn();
        if (mt->alg) {
            GRBAT_set_txsa(mt->v, MENU_TEXTURE(menu, 1), rgba, mt->alg);
        }
        if (mt->acr) {
            GRBAT_set_txsa(&mt->v[786], MENU_TEXTURE(menu, 3), rgba, mt->acr);
        }
        GRBAT_flush();

        GRBAT_reset();
        GRBAT_set_bgn();
        if (mt->ast) {
            GRBAT_set_txsa(&mt->v[680], MENU_TEXTURE(menu, 2), rgba, mt->ast);
        }
        if (mt->acur[0]) {
            GRBAT_set_txsa(&mt->v[928], MENU_TEXTURE(menu, 4), rgba, mt->acur[0]);
        }
        if (mt->acur[1]) {
            GRBAT_set_txsa(&mt->v[970], MENU_TEXTURE(menu, 5), rgba, mt->acur[1]);
        }
        if (mt->acur[2]) {
            GRBAT_set_txsa(&mt->v[1012], MENU_TEXTURE(menu, 6), rgba, mt->acur[2]);
        }
        if (mt->acur[3]) {
            GRBAT_set_txsa(&mt->v[1048], MENU_TEXTURE(menu, 7), rgba, mt->acur[3]);
        }
        GRBAT_flush();
    }
    return 0;
}

/*
================
TITM_dispat

Handles the command in the title menu's entry. Showing the menu opens it if needed.
Closing it clears the entry's ut pointer as soon as the fade starts.
================
*/
void TITM_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    TITM *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = TITM_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            TITM_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            TITM_kill(mt);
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
        } else {
            ml->ut = TITM_create(root);
        }
        break;
    }
}
