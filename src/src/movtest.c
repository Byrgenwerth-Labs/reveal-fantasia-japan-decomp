// movtest.c -- the debug menu that tests movie playback

#include "common.h"

/*
================
MTES_create

Opens the movie test menu below elte, replacing any existing one, with default white tint and
movie 0 selected. Returns the new menu.
================
*/
void *MTES_create(void *elte)
{
    MTES *mt;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MOVTEST];

    if (ml->lut) {
        MTES_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MTES));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 588, 100, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.f = 0x11;
    mt->at.sx = 1;
    mt->at.sy = 1;
    mt->at.gy = 2;
    mt->wv.lwait = 0;
    mt->wv.x0 = 128;
    mt->wv.x1 = 9280;
    mt->wv.y0 = 64;
    mt->wv.y1 = 800;

    mt->m.nf.x = 0x8000;
    mt->m.nf.y = 0x84C0;
    mt->m.nf.w = 256;
    mt->m.nf.h = 256;
    mt->m.nf.z = 0xFFFF36;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = 999999;
    mt->m.lf.w = mt->m.lf.h = 256;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = MTES_ctrl;
    mt->m.draw = MTES_draw;

    mt->cur = 0;
    mt->file = 0;
    mt->r = 255;
    mt->g = 255;
    mt->b = 255;
    mt->a = 255;
    return mt;
}

/*
================
MTES_close

Closes the movie test menu immediately
================
*/
void MTES_close(void *menu)
{
    MTES_kill(menu);
}

/*
================
MTES_kill

Frees the menu's text cells and removes the movie test menu
================
*/
void MTES_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MOVTEST];

    FNT_relcell(&((MTES *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
MTES_ctrl

Handles controller input for the movie test menu. Cross closes the test and movie menus and
returns control to the game; square hides or shows the overlay; circle starts the selected
movie; left and right pick the field, and up and down change its value. Always returns 0.
================
*/
int MTES_ctrl(void *menu, void *mlist, int tick)
{
    MTES *mt = menu;
    MENULIST *ml0 = mlist;
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int n;

    n = mt->fct + tick;
    mt->fct = n;

    if (ml0[ML_MOVTEST].ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;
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
            // nothing: the original has this loop without a body
        }

        if (pd & SCE_PADRdown) {
            ml0[ML_HAPBAR].cmd = MLC_CREATE;
            ml0[ML_R12BAR_R1].cmd = MLC_CREATE;
            ml0[ML_R12BAR_R2].cmd = MLC_CREATE;
            ml0[ML_MOVTEST].cmd = MLC_CLOSE;
            ml0[ML_MOVIE].cmd = MLC_CLOSE;
            ml0[0].ctrl = 1;
            ml0[ML_MOVTEST].ctrl = 0;
            in_menu = FALSE;
        } else if (pd & SCE_PADRleft) {
            mt->m.f ^= MENUF_HIDDEN;
        } else {
            if (mt->m.f & MENUF_HIDDEN) {
                return 0;
            }
            if (pd & SCE_PADRright) {
                MOV *mov = ml0[ML_MOVIE].ut;

                if (!mov) {
                    return 0;
                }
                ml0[ML_MOVIE].post[2] = mt->file;
                ml0[ML_MOVIE].post[3] = mt->mode;
                ml0[ML_MOVIE].post[4] = 1;
                ml0[ML_MOVIE].post[0] = 0;
                ml0[ML_MOVIE].post[5] = 0;
            } else if (pd & SCE_PADLright) {
                mt->cur = (mt->cur + 1) % 5;
            } else if (pd & SCE_PADLleft) {
                mt->cur = (mt->cur + 4) % 5;
            } else {
                switch (mt->cur) {
                case 0:
                    if (pd & SCE_PADLup) {
                        mt->file = (mt->file + 1) % movpackmax;
                    } else if (pd & SCE_PADLdown) {
                        mt->file = (mt->file + movpackmax - 1) % movpackmax;
                    }
                    break;
                case 1:
                    if (pd & SCE_PADLup) {
                        mt->r = MIN(mt->r + 1, 255);
                    } else if (pd & SCE_PADLdown) {
                        mt->r = MAX(mt->r - 1, 0);
                    }
                    ml0[ML_MOVIE].r = mt->r;
                    // BUG: the bit of the width, here and below. _position() of the movie takes the colour for unset and makes it white
                    ml0[ML_MOVIE].f |= MLF_W;
                    break;
                case 2:
                    if (pd & SCE_PADLup) {
                        mt->g = MIN(mt->g + 1, 255);
                    } else if (pd & SCE_PADLdown) {
                        mt->g = MAX(mt->g - 1, 0);
                    }
                    ml0[ML_MOVIE].g = mt->g;
                    ml0[ML_MOVIE].f |= MLF_W;
                    break;
                case 3:
                    if (pd & SCE_PADLup) {
                        mt->b = MIN(mt->b + 1, 255);
                    } else if (pd & SCE_PADLdown) {
                        mt->b = MAX(mt->b - 1, 0);
                    }
                    ml0[ML_MOVIE].b = mt->b;
                    ml0[ML_MOVIE].f |= MLF_W;
                    break;
                case 4:
                    if (pd & SCE_PADLup) {
                        mt->a = MIN(mt->a + 1, 255);
                    } else if (pd & SCE_PADLdown) {
                        mt->a = MAX(mt->a - 1, 0);
                    }
                    ml0[ML_MOVIE].a = mt->a;
                    ml0[ML_MOVIE].f |= MLF_W;
                    break;
                }
            }
        }
    }
    return 0;
}

/*
================
MTES_ctrl_enter

Unused enter-phase update hook. Always returns 0.
================
*/
int MTES_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
MTES_ctrl_close

Unused close-phase update hook. Always returns 0.
================
*/
int MTES_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
MTES_draw

Draws the test menu unless it is hidden: the number of the film and the four colour values, the chosen one brighter than the others. While the
film's own
menu is open, the picture's number, the time and the marks for start and end stand below. Always returns 0.
================
*/
int MTES_draw(void *menu, void *mlist, int tick)
{
    MENULIST *ml0 = mlist;
    MTES *mt = menu;
    FontContainer *fp;
    int alp;
    MOV *mov;
    UINT32 args[16];

    if (!(mt->m.f & MENUF_HIDDEN) && mt->m.nf.a) {
        fp = pWorld->font;
        // guess: other menus let a colour pulse with fct in this way. Here the opacity of the menu replaces the value
        alp = (mt->fct & 0x10) ? 16 - (mt->fct & 0xF) : mt->fct & 0xF;    // nothing reads it
        mt->wv.nf = mt->m.nf;
        alp = mt->m.nf.a;

        if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
            TXS_updvtx2(mt->v, &mt->m.nf, -4768, -112, 9536, 544);
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_fa(mt->v, GRB_RECT, 0x38000000, alp);
        GRBAT_flush();

        mov = ml0[ML_MOVIE].ut;
        mt->at.r1 = mt->at.g1 = mt->at.b1 = 60;
        mt->at.x = 0;
        mt->at.y = 320;
        mt->at.w = 192;
        mt->at.h = 192;

        args[0] = mt->file;
        mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 0 ? 250 : 150;
        FNT_printf(fp, &mt->at, 0, "File:%3d ", args);

        args[0] = mt->r;
        mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 1 ? 250 : 150;
        FNT_printf(fp, &mt->at, 0, "R:%3d ", args);

        args[0] = mt->g;
        mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 2 ? 250 : 150;
        FNT_printf(fp, &mt->at, 0, "G:%3d ", args);

        args[0] = mt->b;
        mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 3 ? 250 : 150;
        FNT_printf(fp, &mt->at, 0, "B:%3d ", args);

        args[0] = mt->a;
        mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->cur == 4 ? 250 : 150;
        FNT_printf(fp, &mt->at, 0, "A:%3d ", args);

        if (mov) {
            mt->at.x = 0;
            mt->at.y = 480;
            mt->at.r0 = mt->at.g0 = 200;
            mt->at.b0 = 140;

            args[0] = mov->dsta.frm + 1;
            args[1] = mov->dsta.mfrm;
            args[2] = mov->dsta.time / 3600;
            args[3] = (mov->dsta.time / 60) % 60;
            args[4] = (mov->dsta.time % 60) * 100 / 60;
            args[5] = (UINT32) (ml0[ML_MOVIE].post[5] ? "SF" : "  ");
            args[6] = (UINT32) (ml0[ML_MOVIE].post[0] ? "EF" : "  ");
            FNT_printf(fp, &mt->at, 0, "Frame %5d/%5d Time:%3d.%02d.%02d %s %s\n", args);
        }
    }
    return 0;
}

/*
================
MTES_dispat

Handles commands in the movie test menu's entry
================
*/
void MTES_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MTES *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = MTES_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MTES_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MTES_kill(mt);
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
            ml->ut = MTES_create(root);
        }
        break;
    }
}
