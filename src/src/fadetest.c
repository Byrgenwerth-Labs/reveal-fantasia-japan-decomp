// fadetest.c -- the menu for trying screen fades and wipes

#include "common.h"

/*
================
FTES_create

Replaces any open fade test and returns the new menu under elte.
The default preview fades the screen to white.
================
*/
void *FTES_create(void *elte)
{
    FTES *mt;
    MENULIST *ml = ((MENUROOT *) ((MENU *) elte)->root)->ml;

    if (ml[ML_FADETEST].lut) {
        FTES_kill(ml[ML_FADETEST].lut);
    }
    mt = MENU_const(sizeof(FTES));
    ml[ML_FADETEST].lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 588, 384, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = 1;
    mt->at.gy = 2;
    mt->wv.lwait = 0;
    mt->wv.x0 = 8 * 16;
    mt->wv.x1 = 580 * 16;
    mt->wv.y0 = 4 * 16;
    mt->wv.y1 = 190 * 16;

    mt->nf.x = 0x8000;
    mt->nf.y = 0x7FD0;
    mt->nf.w = 256;
    mt->nf.h = 256;
    mt->nf.z = 0xFFFF36;
    mt->lf.x = mt->lf.y = mt->lf.z = 999999;
    mt->lf.w = mt->lf.h = 256;
    mt->nf.r = mt->nf.g = mt->nf.b = mt->nf.a = 128;
    mt->lf.r = mt->lf.g = mt->lf.b = mt->lf.a = 0;

    mt->m.ctrl = FTES_ctrl;
    mt->m.draw = FTES_draw;

    mt->cur = 0;
    mt->isrun = 0;
    mt->scol.r = mt->scol.g = mt->scol.b = 1.0f;
    mt->dcol.r = mt->dcol.g = mt->dcol.b = mt->dcol.a = 1.0f;
    mt->scol.a = 0.0f;
    mt->ftime = 3.0f;
    return mt;
}

/*
================
FTES_close

Closes the menu at once without stopping a fade in progress
================
*/
void FTES_close(void *menu)
{
    FTES_kill(menu);
}

/*
================
FTES_kill

Frees the text and removes the fade test from the menu tree.
The dispatcher clears the menu entry's ut pointer.
================
*/
void FTES_kill(void *menu)
{
    MENULIST *ml = ((MENUROOT *) ((MENU *) menu)->root)->ml;

    FNT_relcell(&((FTES *) menu)->wv);
    ml[ML_FADETEST].lut = NULL;
    MENU_close(menu);
}

/*
================
FTES_ctrl

Up and down select a setting, and left and right change it.
Circle starts a preview that ignores input until the fade ends.
Returns 0 even when Cross requests a return to the game.
================
*/
int FTES_ctrl(void *menu, void *mlist, int tick)
{
    FTES *mt = menu;
    MENULIST *ml = mlist;
    FADE *fade = pWorld->fade;
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int n;

    n = mt->fct + tick;
    mt->fct = n;

    if (mt->isrun) {
        if (FADE_finished(fade)) {
            FADE_enable(fade, FALSE);
            mt->isrun = 0;
        }
    } else if (ml[ML_FADETEST].ctrl) {
        int pd = Pad0->trigger;
        int pn = Pad0->button;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= ~(SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);

            // Keep the low half of each stick count for the next update.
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
        Pad0->trigger &= 0x600;

        for (i = 0; i < tick; i++) {
            // Nothing happens here: the input is handled once for all ticks.
        }

        if (pd & SCE_PADRright) {
            FADE_change(fade, mt->wmod + 1, mt->cmod);
            FADE_set_fade(fade, &mt->dcol, &mt->scol, mt->ftime);
            mt->isrun = 1;
        } else if (pd & SCE_PADLdown) {
            mt->cur = (mt->cur + 1) % 11;
        } else if (pd & SCE_PADLup) {
            mt->cur = (mt->cur + 10) % 11;
        } else {
            // The wipe changes on a press or repeat. The other rows use held buttons.
            switch (mt->cur) {
            case 0:
                if (pd & SCE_PADLright) {
                    mt->wmod = (mt->wmod + 1) % 7;
                } else if (pd & SCE_PADLleft) {
                    mt->wmod = (mt->wmod + 6) % 7;
                }
                break;
            case 1:
                if (pn & SCE_PADLright) {
                    mt->cmod = 1;
                } else if (pn & SCE_PADLleft) {
                    mt->cmod = 0;
                }
                break;
            case 2:
                if (pn & SCE_PADLright) {
                    mt->ftime = MIN(mt->ftime + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->ftime = MAX(mt->ftime - 0.01f, 0.01f);
                }
                break;

            case 3:
                if (pn & SCE_PADLright) {
                    mt->scol.r = MIN(mt->scol.r + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->scol.r = MAX(mt->scol.r - 0.01f, 0.0f);
                }
                break;
            case 4:
                if (pn & SCE_PADLright) {
                    mt->scol.g = MIN(mt->scol.g + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->scol.g = MAX(mt->scol.g - 0.01f, 0.0f);
                }
                break;
            case 5:
                if (pn & SCE_PADLright) {
                    mt->scol.b = MIN(mt->scol.b + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->scol.b = MAX(mt->scol.b - 0.01f, 0.0f);
                }
                break;
            case 6:
                if (pn & SCE_PADLright) {
                    mt->scol.a = MIN(mt->scol.a + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->scol.a = MAX(mt->scol.a - 0.01f, 0.0f);
                }
                break;

            case 7:
                if (pn & SCE_PADLright) {
                    mt->dcol.r = MIN(mt->dcol.r + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->dcol.r = MAX(mt->dcol.r - 0.01f, 0.0f);
                }
                break;
            case 8:
                if (pn & SCE_PADLright) {
                    mt->dcol.g = MIN(mt->dcol.g + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->dcol.g = MAX(mt->dcol.g - 0.01f, 0.0f);
                }
                break;
            case 9:
                if (pn & SCE_PADLright) {
                    mt->dcol.b = MIN(mt->dcol.b + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->dcol.b = MAX(mt->dcol.b - 0.01f, 0.0f);
                }
                break;
            case 10:
                if (pn & SCE_PADLright) {
                    mt->dcol.a = MIN(mt->dcol.a + 0.01f, 5.0f);
                } else if (pn & SCE_PADLleft) {
                    mt->dcol.a = MAX(mt->dcol.a - 0.01f, 0.0f);
                }
                break;
            }
        }

        if (pd & SCE_PADRdown) {
            // Bring back the status bar and the R1 and R2 bars.
            ml[ML_HAPBAR].cmd = MLC_CREATE;
            ml[ML_R12BAR_R1].cmd = MLC_CREATE;
            ml[ML_R12BAR_R2].cmd = MLC_CREATE;
            ml[ML_FADETEST].cmd = MLC_CLOSE;
            ml[0].ctrl = 1;
            ml[ML_FADETEST].ctrl = 0;
            in_menu = FALSE;
        }
    }
    return 0;
}

/*
================
FTES_ctrl_enter

The fade test starts directly in FTES_ctrl. This callback just returns 0.
================
*/
int FTES_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
FTES_ctrl_close

FTES_close removes the menu immediately. This callback just returns 0.
================
*/
int FTES_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
FTES_draw

Shows the wipe, duration and colours in RGBA or HSVA, with the selected row highlighted.
Hides the settings during a preview. Always returns 0.
================
*/
int FTES_draw(void *menu, void *mlist, int tick)
{
    FTES *mt = menu;
    FontContainer *fp;
    int alp;
    UINT32 args[16];

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->nf.a == 0) {
        return 0;
    }
    if (mt->isrun) {
        return 0;
    }

    fp = pWorld->font;
    // guess: the other menus use fct in this way to make a colour pulse. Nothing reads the value here, the next one replaces it
    alp = (mt->fct & 0x10) ? 16 - (mt->fct & 0xF) : mt->fct & 0xF;

    mt->wv.nf = mt->nf;
    alp = mt->nf.a;

    if (MISC_CompareFLD(&mt->nf, &mt->lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->nf, -298 * 16, -98 * 16, 596 * 16, 196 * 16);
    }
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x38000000, alp);
    GRBAT_flush();

    mt->at.r1 = mt->at.g1 = mt->at.b1 = 60;
    mt->at.x = 0;
    mt->at.y = 400;
    mt->at.w = 192;
    mt->at.h = 213;

    args[0] = mt->wmod + 1;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 0 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Wipe  :%4d\n", args);

    args[0] = (UINT32) (mt->cmod ? "HSVA" : "RGBA");
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 1 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Color :%s\n", args);

    *(float *) &args[0] = mt->ftime;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 2 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Time  :%1.2f\n\r", args);

    args[0] = mt->cmod ? 'H' : 'R';
    *(float *) &args[1] = mt->scol.r;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 3 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Src.%c :%1.2f\n", args);

    args[0] = mt->cmod ? 'S' : 'G';
    *(float *) &args[1] = mt->scol.g;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 4 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Src.%c :%1.2f\n", args);

    args[0] = mt->cmod ? 'V' : 'B';
    *(float *) &args[1] = mt->scol.b;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 5 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Src.%c :%1.2f\n", args);

    *(float *) &args[0] = mt->scol.a;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 6 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Src.A :%1.2f\n\r", args);

    args[0] = mt->cmod ? 'H' : 'R';
    *(float *) &args[1] = mt->dcol.r;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 7 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Dest.%c:%1.2f\n", args);

    args[0] = mt->cmod ? 'S' : 'G';
    *(float *) &args[1] = mt->dcol.g;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 8 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Dest.%c:%1.2f\n", args);

    args[0] = mt->cmod ? 'V' : 'B';
    *(float *) &args[1] = mt->dcol.b;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 9 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Dest.%c:%1.2f\n", args);

    *(float *) &args[0] = mt->dcol.a;
    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 10 ? 250 : 150;
    FNT_printf(fp, &mt->at, 0, "Dest.A:%1.2f\n", args);
    return 0;
}

/*
================
FTES_dispat

Handles requests to open, close, hide or show the fade test.
Opening an existing menu leaves it alone. Showing it makes it visible or creates it if needed.
================
*/
void FTES_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    FTES *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = FTES_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            FTES_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            FTES_kill(mt);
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
            ml->ut = FTES_create(root);
        }
        break;
    }
}
