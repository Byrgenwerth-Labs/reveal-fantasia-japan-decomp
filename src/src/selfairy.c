// selfairy.c -- choosing which of the two fairy slots to change

#include "common.h"

/*
================
SELFY_create

Opens the slot selector under elte and returns it. It starts on R1 unless the game remembers the last choice.
================
*/
void *SELFY_create(void *elte)
{
    SELFY *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_SELFAIRY];
    GAMECNF *cnf;

    if (ml->lut) {
        SELFY_kill(ml->lut);
    }
    mt = MENU_const(sizeof(SELFY));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);
    MENU_loadtex(mt, &menutexdata[2]);

    cnf = pWorld->cnf;
    if (!cnf->fcursor) {
        ml->pos[0] = 0;
    }

    mt->m.ctrl = SELFY_ctrl;
    return mt;
}

/*
================
SELFY_close

Closes the slot selector at once
================
*/
void SELFY_close(void *menu)
{
    SELFY_kill(menu);
}

/*
================
SELFY_kill

Frees the slot selector and its textures
================
*/
void SELFY_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SELFAIRY].lut = NULL;
    MENU_close(menu);
}

/*
================
SELFY_ctrl

Up selects R1 and down selects R2. Circle opens the fairy list for that slot and cross returns to the top menu.
Returns 0 even when the selector asks to close.
================
*/
int SELFY_ctrl(void *menu, void *mlist, int tick)
{
    SELFY *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_SELFAIRY];
    GAMECNF *cnf = pWorld->cnf;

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
        }
        Pad0->trigger &= 0x600;

        if (pd & SCE_PADLdown) {
            ml->pos[0] = 1;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if (pd & SCE_PADLup) {
            ml->pos[0] = 0;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if (pd & SCE_PADRdown) {
            ml0[ML_SELFAIRY].cmd = MLC_CLOSE;
            ml0[ML_EQFAIRY].cmd = MLC_KILL;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;

            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_R12BAR_R1].x = 0x8C80;
            ml0[ML_R12BAR_R1].y = 0x7A20;
            ml0[ML_R12BAR_R2].x = 0x8C80;
            ml0[ML_R12BAR_R2].y = 0x7B20;

            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_SELFAIRY].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            ml0[ML_EQFAIRY].cmd = MLC_CREATE;
            ml0[ML_TOPMENU].x = 0x7370;
            ml0[ML_TOPMENU].y = 0x7C88;
            if (ml->pos[0]) {
                ml0[ML_R12BAR_R1].x = 0x8C80;
                ml0[ML_R12BAR_R1].y = 0x7A20;
                ml0[ML_R12BAR_R2].x = 0x8100;
                ml0[ML_R12BAR_R2].y = 0x7C70;
            } else {
                ml0[ML_R12BAR_R1].x = 0x8100;
                ml0[ML_R12BAR_R1].y = 0x7C70;
                ml0[ML_R12BAR_R2].x = 0x8C80;
                ml0[ML_R12BAR_R2].y = 0x7B20;
            }

            ml0[ML_EQFAIRY].ctrl = 1;
            ml0[ML_SELFAIRY].ctrl = 0;
            SND_sfxplay2d_inst(0x100, 0, 256, 0);
        }
    }
    return 0;
}

/*
================
SELFY_dispat

Handles commands for the slot selector. Both create and show reuse an open selector.
================
*/
void SELFY_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SELFY *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = SELFY_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SELFY_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SELFY_kill(mt);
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
            ml->ut = SELFY_create(root);
        }
        break;
    }
}
