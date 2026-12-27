// topmenu.c -- the nine choices on the in-game menu

#include "common.h"

/*
================
_position

Fills in the position, size and colour the caller left unset
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x7230;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7C88;
    }
    if (!(f & MLF_Z)) {
        ml->z = 6;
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
TOPM_create

Opens the top menu under elte and returns it. Saves the state of the bars and the small map so Cancel can restore them.
================
*/
void *TOPM_create(void *elte)
{
    TOPM *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_TOPMENU];
    GAMECNF *cnf;

    if (ml->lut) {
        TOPM_kill(ml->lut);
    }
    mt = MENU_const(sizeof(TOPM));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);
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

    mt->yo[0] = 0;
    mt->yo[1] = 0;
    mt->yo[2] = 0;
    mt->yo[3] = 0;
    mt->yo[4] = 0;
    mt->yo[5] = 0;
    mt->yo[6] = 0;
    mt->yo[7] = 0;
    mt->yo[8] = 0;

    mt->vidx[0] = 0;
    mt->vidx[1] = 72;
    mt->vidx[2] = 144;
    mt->vidx[3] = 216;
    mt->vidx[4] = 288;
    mt->vidx[5] = 360;
    mt->vidx[6] = 432;
    mt->vidx[7] = 504;
    mt->vidx[8] = 576;

    mt->cels[0] = 36;
    mt->cels[1] = 36;
    mt->cels[2] = 36;
    mt->cels[3] = 36;
    mt->cels[4] = 36;
    mt->cels[5] = 36;
    mt->cels[6] = 36;
    mt->cels[7] = 36;
    mt->cels[8] = 36;

    cnf = pWorld->cnf;
    if (!cnf->fcursor) {
        ml->pos[0] = 0;
    }
    mt->fct = 0;
    mt->m.ctrl = TOPM_ctrl;
    mt->m.draw = TOPM_draw;

    if (ml0[ML_DUNMAPS].ut) {
        ml0[ML_DUNMAPS].cmd = MLC_HIDE;
        mt->s_mini = 1;
    } else {
        mt->s_mini = 0;
    }

    if (ml0[ML_HAPBAR].ut) {
        mt->s_hapbar0 = 0;
        mt->s_hapbar1 = ((MENU *) ml0[ML_HAPBAR].ut)->f & MENUF_HIDDEN;
    } else {
        mt->s_hapbar0 = 1;
    }
    if (ml0[ML_R12BAR_R1].ut) {
        mt->s_r1bar0 = 0;
        mt->s_r1bar1 = ((MENU *) ml0[ML_R12BAR_R1].ut)->f & MENUF_HIDDEN;
    } else {
        mt->s_r1bar0 = 1;
    }
    if (ml0[ML_R12BAR_R2].ut) {
        mt->s_r2bar0 = 0;
        mt->s_r2bar1 = ((MENU *) ml0[ML_R12BAR_R2].ut)->f & MENUF_HIDDEN;
    } else {
        mt->s_r2bar0 = 1;
    }
    ml0[ML_HAPBAR].cmd = MLC_SHOW;
    ml0[ML_R12BAR_R1].cmd = MLC_SHOW;
    ml0[ML_R12BAR_R2].cmd = MLC_SHOW;
    return mt;
}

/*
================
TOPM_close

Starts the fade that closes the top menu
================
*/
void TOPM_close(void *menu)
{
    ((MENU *) menu)->ctrl = TOPM_ctrl_close;
}

/*
================
TOPM_kill

Closes the top menu immediately
================
*/
void TOPM_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_TOPMENU].lut = NULL;
    MENU_close(menu);
}

/*
================
TOPM_ctrl

Spreads out the choices and moves the cursor up or down. Circle opens the selected menu and Cross returns to play.
Returns 0 while the top menu is still present, even when it has asked to close.
================
*/
int TOPM_ctrl(void *menu, void *mlist, int tick)
{
    TOPM *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_TOPMENU];
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int j;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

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

        if (pd & SCE_PADLdown) {
            ml->pos[0] = (ml->pos[0] + 1) % 9;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if (pd & SCE_PADLup) {
            ml->pos[0] = (ml->pos[0] + 8) % 9;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if (pd & SCE_PADRdown) {
            ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
            ml0[ML_STATWIN].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].cmd = MLC_CLOSE;
            if (mt->s_hapbar0 | mt->s_hapbar1) {
                ml0[ML_HAPBAR].cmd = MLC_HIDE;
            }
            if (mt->s_r1bar0 | mt->s_r1bar1) {
                ml0[ML_R12BAR_R1].cmd = MLC_HIDE;
            }
            if (mt->s_r2bar0 | mt->s_r2bar1) {
                ml0[ML_R12BAR_R2].cmd = MLC_HIDE;
            }
            if (mt->s_mini) {
                ml0[ML_DUNMAPS].cmd = MLC_SHOW;
            }
            ml0[0].ctrl = 1;
            ml0[ML_TOPMENU].ctrl = 0;
            in_menu = FALSE;
            SND_sfxplay2d_inst(0x105, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            // Flags 290 through 298 disable the corresponding choices.
            if (GCNF_FLAG(cnf, 290 + ml->pos[0])) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            } else {
                switch (ml->pos[0]) {
                case 0:
                    ml0[ML_SELFAIRY].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7B00;
                    ml0[ML_TOPMENU].y = 0x7E68;
                    ml0[ML_R12BAR_R1].x = 0x8100;
                    ml0[ML_R12BAR_R1].y = 0x7F80;
                    ml0[ML_R12BAR_R2].x = 0x8100;
                    ml0[ML_R12BAR_R2].y = 0x8060;
                    ml0[ML_SELFAIRY].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 1:
                    ml0[ML_MATWIN1].cmd = MLC_CREATE;
                    ml0[ML_MATWIN2].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7320;
                    ml0[ML_TOPMENU].y = 0x7C88;
                    ml0[ML_MATWIN1].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 2:
                    ml0[ML_EVITEM].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7C50;
                    ml0[ML_TOPMENU].y = 0x7C88;
                    ml0[ML_EVITEM].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 3:
                    ml0[ML_COMSWIN].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7320;
                    ml0[ML_TOPMENU].y = 0x7C88;
                    ml0[ML_COMSWIN].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 4:
                    ml0[ML_BOOK].post[1] = 0;
                    ml0[ML_BOOK].cmd = MLC_CREATE;
                    ml0[ML_BOOKC].cmd = MLC_CREATE;
                    ml0[ML_BKMANUAL].cmd = MLC_CREATE;
                    ml0[ML_BKMANUAL].post[0] = 3;
                    ml0[ML_HAPBAR].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R1].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R2].cmd = MLC_HIDE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].cmd = MLC_HIDE;
                    ml0[ML_BOOK].post[0] = -1;
                    ml0[ML_BOOK].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 5:
                    ml0[ML_WORLDMAP].cmd = MLC_CREATE;
                    ml0[ML_WMAPMAN].cmd = MLC_CREATE;
                    ml0[ML_HAPBAR].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R1].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R2].cmd = MLC_HIDE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7230;
                    ml0[ML_TOPMENU].y = 0x7A88;
                    ml0[ML_WORLDMAP].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 6: {
                    int i;

                    for (i = 0; i < 80; i++) {
                        cnf->g[i] = 0;
                    }
                    ml0[ML_RETMENU].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].x = 0x7780;
                    ml0[ML_TOPMENU].y = 0x7D28;
                    ml0[ML_RETMENU].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    mt->m.ctrl = TOPM_ctrl_cell;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                }
                case 7:
                    ml0[ML_FILER].cmd = MLC_CREATE;
                    ml0[ML_FILER].post[0] = 0;
                    ml0[ML_FILER].post[1] = 1;
                    ml0[ML_HAPBAR].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R1].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R2].cmd = MLC_HIDE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].cmd = MLC_HIDE;
                    ml0[ML_FILER].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                case 8:
                    ml0[ML_OPTIONAL].post[0] = 0;
                    ml0[ML_OPTIONAL].cmd = MLC_CREATE;
                    ml0[ML_HAPBAR].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R1].cmd = MLC_HIDE;
                    ml0[ML_R12BAR_R2].cmd = MLC_HIDE;
                    ml0[ML_GOLDCRNS].cmd = MLC_HIDE;
                    ml0[ML_STATWIN].cmd = MLC_HIDE;
                    ml0[ML_TOPMENU].cmd = MLC_HIDE;
                    ml0[ML_OPTIONAL].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    SND_sfxplay2d_inst(0x100, 0, 256, 0);
                    break;
                default:
                    ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
                    ml0[ML_STATWIN].cmd = MLC_CLOSE;
                    ml0[ML_TOPMENU].cmd = MLC_CLOSE;
                    ml0[0].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                    SND_sfxplay2d_inst(0x105, 0, 256, 0);
                    in_menu = FALSE;
                    SND_sfxplay2d_inst(0x105, 0, 256, 0);
                    break;
                }
            }
        } else if (pd & 0x400) {    // the right stick pressed in
            int h = Pad0->r3h;
            int v = Pad0->r3v;
            int p = ml->pos[0];

            if (h > 64) {
                h = 1;
            } else if (h < -64) {
                h = -1;
            } else {
                h = 0;
            }
            if (v > 64) {
                v = 1;
            } else if (v < -64) {
                v = -1;
            } else {
                v = 0;
            }

            // Each choice has a right stick direction. A wrong press clears all eight bits.
            // Flag 8185 opens the extra menu with a single press.
            if (GCNF_FLAG(cnf, 8185)) {
                ml->post[0] = 0xFF;
                p = 8;
                h = 0;
                v = 0;
            }

            switch (p) {
            case 0:
                if (h > 0 && v < 0) {
                    ml->post[0] |= 0x01;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 1:
                if (h < 0 && v == 0) {
                    ml->post[0] |= 0x02;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 2:
                if (h > 0 && v > 0) {
                    ml->post[0] |= 0x04;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 3:
                if (h == 0 && v < 0) {
                    ml->post[0] |= 0x08;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 4:
                if (h < 0 && v > 0) {
                    ml->post[0] |= 0x10;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 5:
                if (h > 0 && v == 0) {
                    ml->post[0] |= 0x20;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 6:
                if (h < 0 && v < 0) {
                    ml->post[0] |= 0x40;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 7:
                if (h == 0 && v > 0) {
                    ml->post[0] |= 0x80;
                } else {
                    ml->post[0] = 0;
                }
                break;
            case 8:
                if (h == 0 && v == 0 && ml->post[0] == 0xFF) {
                    if (mt->s_mini) {
                        ml0[ML_DUNMAPS].cmd = MLC_SHOW;
                    }
                    ml0[ML_HAPBAR].cmd = MLC_CLOSE;
                    ml0[ML_R12BAR_R1].cmd = MLC_CLOSE;
                    ml0[ML_R12BAR_R2].cmd = MLC_CLOSE;
                    ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
                    ml0[ML_STATWIN].cmd = MLC_CLOSE;
                    ml0[ML_TOPMENU].cmd = MLC_CLOSE;
                    ml0[ML_EXTMENU].cmd = MLC_CREATE;
                    ml0[ML_EXTMENU].ctrl = 1;
                    ml0[ML_TOPMENU].ctrl = 0;
                } else {
                    ml->post[0] = 0;
                }
                break;
            }
        }
    }

    // Each choice follows the one above it, one row behind.
    for (j = 0; j < tick; j++) {
        for (i = 1; i < 9; i++) {
            mt->yo[i] += (mt->yo[i - 1] + 256 - mt->yo[i]) >> 2;
            if (mt->yo[i] - mt->yo[i - 1] > 256) {
                mt->yo[i] = mt->yo[i - 1] + 256;
            }
        }
    }
    return 0;
}

/*
================
TOPM_ctrl_cell

Folds the choices together while a submenu has control. Returns 0 to keep the top menu open until the player comes back.
================
*/
int TOPM_ctrl_cell(void *menu, void *mlist, int tick)
{
    TOPM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TOPMENU];
    int i;
    int j;
    int n;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    n = mt->fct + tick;
    mt->fct = n;

    if (ml->ctrl) {
        mt->m.ctrl = TOPM_ctrl;
    }

    for (j = 0; j < tick; j++) {
        for (i = 1; i < 9; i++) {
            mt->yo[i] += (mt->yo[i - 1] - mt->yo[i]) >> 1;
            if (mt->yo[i] - mt->yo[i - 1] > 256) {
                mt->yo[i] = mt->yo[i - 1] + 256;
            }
        }
    }
    return 0;
}

/*
================
TOPM_ctrl_close

Fades out the top menu. Returns 0 while it is visible and 1 once it has closed.
================
*/
int TOPM_ctrl_close(void *menu, void *mlist, int tick)
{
    TOPM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TOPMENU];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        TOPM_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
TOPM_draw

Draws the nine choices with the selected one on top and unavailable ones dimmed.
The highlight pulses while the top menu has control. Returns 0 even when the menu is invisible.
================
*/
int TOPM_draw(void *menu, void *mlist, int tick)
{
    TOPM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TOPMENU];
    MENUROOT *root;
    GAMECNF *cnf;
    int alp;
    int sel;
    int i;
    UINT32 rgba;
    UINT32 rgba0;
    UINT32 rgbat;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    cnf = pWorld->cnf;
    root = mt->m.root;
    sel = ml->pos[0];
    alp = mt->m.nf.a;

    MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL);
    if (ml->ctrl) {
        TXS_updvtx(&mt->v[648], &mt->m.nf, MENU_TEXTURE(root, 14), -67 * 16, mt->yo[sel] - 17 * 8);
    }
    for (i = 0; i < 9; i++) {
        TXS_updvtx(&mt->v[mt->vidx[i]], &mt->m.nf, MENU_TEXTURE(root, 5 + i), -67 * 16, mt->yo[i] - 17 * 8);
    }

    // Clip each strip to the gap between two neighbouring choices.
    {
        int vxi;

        for (i = 0, vxi = 678; i < 8; i++, vxi += 8) {
            TXS_updvtx_clip(&mt->v[vxi], &mt->m.nf, MENU_TEXTURE(root, 4),
                    -59 * 16, mt->yo[i] - 9 * 8, 0, 0, 112 * 16, mt->yo[i + 1] - mt->yo[i]);
        }
    }

    rgba = FLD_RGBA(mt->m.nf);
    rgba0 = ((rgba & 0xFF) >> 1)
            | ((((rgba >> 8) & 0xFF) >> 1) << 8)
            | ((((rgba >> 16) & 0xFF) >> 1) << 16)
            | (rgba & 0xFF000000);
    rgbat = rgba & 0xFFFFFF;
    if (mt->fct & 0x10) {
        rgbat |= (16 - (mt->fct & 0xF)) << 25;
    } else {
        rgbat |= (mt->fct & 0xF) << 25;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    {
        int vxi;

        for (i = 0, vxi = 678; i < 8; i++, vxi += 8) {
            GRBAT_set_txs(&mt->v[vxi], MENU_TEXTURE(root, 4), rgba);
        }
    }
    for (i = 0; i < sel; i++) {
        GRBAT_set_txs(&mt->v[mt->vidx[i]], MENU_TEXTURE(root, 5 + i),
                GCNF_FLAG(cnf, 290 + i) ? rgba0 : rgba);
    }
    for (i = 8; i >= sel; i--) {
        GRBAT_set_txs(&mt->v[mt->vidx[i]], MENU_TEXTURE(root, 5 + i),
                GCNF_FLAG(cnf, 290 + i) ? rgba0 : rgba);
    }
    if (ml->ctrl) {
        GRBAT_set_txsa(&mt->v[648], MENU_TEXTURE(root, 14), rgbat, alp);
    }
    GRBAT_flush();
    return 0;
}

/*
================
TOPM_dispat

Handles the command in the top menu's entry. Showing the menu opens it if needed. Closing it clears ut as soon as the fade starts.
================
*/
void TOPM_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    TOPM *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = TOPM_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            TOPM_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            TOPM_kill(mt);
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
            ml->ut = TOPM_create(root);
        }
        break;
    }
}
