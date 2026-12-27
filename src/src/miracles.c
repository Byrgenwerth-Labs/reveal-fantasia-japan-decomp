// miracles.c -- the menu that picks one of the player's miracle fairies

#include "common.h"

/*
================
_position

Fills in the default position, size and colour where the caller left them out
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
MRCLS_create

Opens the miracle-fairy ring below elte, placing the unlocked fairies around it, all but the seventh.
Starts with the fairy in post[0] selected and returns the new menu.
================
*/
void *MRCLS_create(void *elte)
{
    MRCLS *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_MIRACLES];
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int j;
    float a;

    if (ml->lut) {
        MRCLS_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MRCLS));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[15]);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    j = 0;
    a = 0.0f;
    for (i = 0; i < 9; i++) {
        mt->crot[i] = a;
        if (i == 6) {
            continue;
        }
        if (GCNF_FLAG(cnf, i + 30)) {
            mt->p2f[j] = i;
            mt->f2p[i] = j;
            j++;
            a += 1.0f;
        }
    }
    mt->cmax = j;
    if (j) {
        a = 3.1415927f * 2.0f / a;
        for (i = 0; i < 9; i++) {
            mt->crot[i] = a * mt->crot[i];
        }
        mt->cstp = a;
    }
    mt->cur = mt->f2p[ml->post[0]];
    mt->trot = -mt->crot[mt->cur];
    mt->nrot = mt->trot - 3.1415927f * 2.0f;

    mt->m.ctrl = MRCLS_ctrl;
    mt->m.draw = MRCLS_draw;
    return mt;
}

/*
================
MRCLS_close

Starts fading the ring out so it closes when it disappears
================
*/
void MRCLS_close(void *menu)
{
    ((MENU *) menu)->ctrl = MRCLS_ctrl_close;
}

/*
================
MRCLS_kill

Ends the menu at once
================
*/
void MRCLS_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MIRACLES].lut = NULL;
    MENU_close(menu);
}

/*
================
MRCLS_ctrl

Rotates the ring towards the chosen fairy and handles up, down, confirm and cancel input.
Writes the chosen fairy to post[0], sets post[1] to 1 on confirm or 0 on cancel, and returns 0.
================
*/
int MRCLS_ctrl(void *menu, void *mlist, int tick)
{
    MRCLS *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_MIRACLES];
    GAMECNF *cnf = pWorld->cnf;
    int i;

    for (i = 0; i < tick; i++) {
        mt->nrot = (mt->trot - mt->nrot) * 0.1f + mt->nrot;
        MENU_updfld_ml(mt, ml, 4, MLF_ALL);

        if (ml->ctrl) {
            int pd = Pad0->trigger;

            if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
                pd &= 0x0FFF;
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
            Pad0->trigger &= 0x0600;

            if (mt->cmax) {
                if (pd & SCE_PADLdown) {
                    mt->cur = (mt->cur + 1) % mt->cmax;
                    ml->post[0] = mt->p2f[mt->cur];
                    mt->trot -= mt->cstp;
                    SND_sfxplay2d_inst(0x106, 0, 256, 0);
                } else if (pd & SCE_PADLup) {
                    mt->cur = (mt->cur + mt->cmax - 1) % mt->cmax;
                    ml->post[0] = mt->p2f[mt->cur];
                    mt->trot += mt->cstp;
                    SND_sfxplay2d_inst(0x106, 0, 256, 0);
                }
            }

            if (pd & (SCE_PADRright | SCE_PADRdown)) {
                if (pd & SCE_PADRdown) {
                    SND_sfxplay2d_inst(0x102, 0, 256, 0);
                    ml->post[1] = 0;
                } else {
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    ml->post[1] = 1;
                }
                ml0[ML_MIRACLES].cmd = MLC_CLOSE;
                ml0[ML_MIRACLES].ctrl = 0;
            }
        }
    }
    ml->f = 0;
    return 0;
}

/*
================
MRCLS_ctrl_close

Spins and expands the ring while it fades out. Returns 1 once the menu has closed, or 0 while it is still visible.
================
*/
int MRCLS_ctrl_close(void *menu, void *mlist, int tick)
{
    MRCLS *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIRACLES];
    int i;

    for (i = 0; i < tick; i++) {
        mt->nrot += ml->post[1] ? (mt->trot - mt->nrot) * 0.2f : 0.15f;
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 4, 1);
        mt->m.nf.w += 2;
        mt->m.nf.h += 2;
    }

    if (mt->m.nf.a == 0) {
        MRCLS_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MRCLS_dispat

Handles commands in the menu's entry
================
*/
void MRCLS_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MRCLS *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MRCLS_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MRCLS_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MRCLS_kill(mt);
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
            ml->ut = MRCLS_create(root);
        }
        break;
    }
}
