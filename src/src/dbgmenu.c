// dbgmenu.c -- the debug menu for editing game flags, variables and player stats

#include "common.h"

/*
================
_position

Fills in any missing position, size and colour settings, then clears the entry's flags
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7FD0;
    }
    if (!(f & MLF_Z)) {
        ml->z = 14;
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
DBGM_create

Replaces any open debug menu and returns the new one under elte. The menu keeps the page selected by post[0] in its entry.
================
*/
void *DBGM_create(void *elte)
{
    DBGM *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_DBGMENU];

    if (ml->lut) {
        DBGM_kill(ml->lut);
    }
    mt = MENU_const(sizeof(DBGM));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);
    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = ml->h;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = mt->m.nf.a = 128;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 588, 384, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.f = 0x11;
    mt->at.sx = 1;
    mt->at.sy = 1;
    mt->at.gy = 2;
    mt->wv.lwait = 0;
    mt->wv.x0 = 8 * 16;
    mt->wv.x1 = 580 * 16;
    mt->wv.y0 = 8 * 8;
    mt->wv.y1 = 380 * 8;

    mt->m.ctrl = DBGM_ctrl;
    mt->m.draw = DBGM_draw;

    mt->fcx = 0;
    mt->fcy = 0;
    mt->fcz = 0;
    mt->gcz = 0;
    mt->ccz = 0;
    return mt;
}

/*
================
DBGM_close

Closes the debug menu immediately without a fade
================
*/
void DBGM_close(void *menu)
{
    DBGM_kill(menu);
}

/*
================
DBGM_kill

Releases the text window and removes the debug menu from its parent. The dispatcher clears the entry's ut pointer.
================
*/
void DBGM_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_DBGMENU];

    FNT_relcell(&((DBGM *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
DBGM_ctrl

R1 and R2 change the page: flags, variables, money, materials, the miracle fairies' synchronisation, HP and AP. Left and right choose a digit,
up and down change it. Cross takes the buttons away from the menu, and closes it when the player doesn't have them. Returns 0.
================
*/
int DBGM_ctrl(void *menu, void *mlist, int tick)
{
    DBGM *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_DBGMENU];
    GAMECNF *cnf = pWorld->cnf;
    int n = mt->fct + tick;

    mt->fct = n;

    if (ml->ctrl) {
        int pd = Pad0->trigger;
        int pn = Pad0->button;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            // Each of the four directions has a trigger in the high half of its stick entry.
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
        Pad0->trigger &= 0x0600;

        if (pd & SCE_PADR1) {
            ml->post[0] = (ml->post[0] + 1) % 7;
        }
        if (pd & SCE_PADR2) {
            ml->post[0] = (ml->post[0] + 6) % 7;
        }

        switch (ml->post[0]) {
        case 0:
            // While Triangle is held, the digits of the first flag's number are changed. Otherwise the cursor moves over the flags, and Circle
            // turns the one under it on or off.
            if (pn & SCE_PADRup) {
                int n;

                mt->fmode = 1;
                if (pd & SCE_PADLright) {
                    mt->fcz = (mt->fcz + 1) % 4;
                }
                if (pd & SCE_PADLleft) {
                    mt->fcz = (mt->fcz + 3) % 4;
                }
                switch (mt->fcz) {
                case 0:  n = 1000; break;
                case 1:  n = 100;  break;
                case 2:  n = 10;   break;
                case 3:  n = 1;    break;
                default: n = 0;    break;
                }
                if (pd & SCE_PADLup) {
                    ml->post[1] = (ml->post[1] + n) & 0x1FFF;
                }
                if (pd & SCE_PADLdown) {
                    ml->post[1] = (ml->post[1] - n) & 0x1FFF;
                }
            } else {
                mt->fmode = 0;
                if (pd & SCE_PADLright) {
                    mt->fcx++;
                }
                if (pd & SCE_PADLleft) {
                    mt->fcx--;
                }
                if (mt->fcx >= 20) {
                    mt->fcx -= 20;
                    mt->fcy++;
                } else if (mt->fcx < 0) {
                    mt->fcx += 20;
                    mt->fcy--;
                }
                if (pd & SCE_PADLdown) {
                    mt->fcy++;
                }
                if (pd & SCE_PADLup) {
                    mt->fcy--;
                }
                while (mt->fcy >= 4) {
                    ml->post[1] = (ml->post[1] + 20) & 0x1FFF;
                    mt->fcy--;
                }
                while (mt->fcy < 0) {
                    ml->post[1] = (ml->post[1] - 20) & 0x1FFF;
                    mt->fcy++;
                }
                if (pd & SCE_PADRright) {
                    int n = (ml->post[1] + mt->fcy * 20 + mt->fcx) & 0x1FFF;

                    if (GCNF_FLAG(cnf, n)) {
                        GCNF_CLRFLAG(cnf, n);
                    } else {
                        GCNF_SETFLAG(cnf, n);
                    }
                }
            }
            break;

        case 1:
            // The variable number comes first, then the sign and the decimal and hex digits.
            if (pd & SCE_PADLright) {
                mt->gcz = (mt->gcz + 1) % 22;
            }
            if (pd & SCE_PADLleft) {
                mt->gcz = (mt->gcz + 21) % 22;
            }
            if (mt->gcz < 3) {
                int n;

                switch (mt->gcz) {
                case 0:  n = 100; break;
                case 1:  n = 10;  break;
                case 2:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    ml->post[2] = (ml->post[2] + n) & 0xFF;
                }
                if (pd & SCE_PADLdown) {
                    ml->post[2] = (ml->post[2] - n) & 0xFF;
                }
            } else if (mt->gcz == 3) {
                int m = ml->post[2];

                if (pd & SCE_PADLup) {
                    ((INT32 *) cnf->g)[m] = -((INT32 *) cnf->g)[m];
                }
                if (pd & SCE_PADLdown) {
                    ((INT32 *) cnf->g)[m] = -((INT32 *) cnf->g)[m];
                }
            } else {
                int m = ml->post[2];
                int n;

                switch (mt->gcz) {
                case 4:  n = 1000000000; break;
                case 5:  n = 100000000;  break;
                case 6:  n = 10000000;   break;
                case 7:  n = 1000000;    break;
                case 8:  n = 100000;     break;
                case 9:  n = 10000;      break;
                case 10: n = 1000;       break;
                case 11: n = 100;        break;
                case 12: n = 10;         break;
                case 14: n = 0x10000000; break;
                case 15: n = 0x1000000;  break;
                case 16: n = 0x100000;   break;
                case 17: n = 0x10000;    break;
                case 18: n = 0x1000;     break;
                case 19: n = 0x100;      break;
                case 20: n = 0x10;       break;
                case 13:
                case 21: n = 1;          break;
                default: n = 0;          break;
                }
                if (pd & SCE_PADLup) {
                    cnf->g[m] += n;
                }
                if (pd & SCE_PADLdown) {
                    cnf->g[m] -= n;
                }
            }
            break;

        case 2:
            if (pd & SCE_PADLright) {
                mt->ccz = (mt->ccz + 1) % 6;
            }
            if (pd & SCE_PADLleft) {
                mt->ccz = (mt->ccz + 5) % 6;
            }
            if (mt->ccz == 0) {
                if (pd & SCE_PADLup) {
                    cnf->credit = -cnf->credit;
                }
                if (pd & SCE_PADLdown) {
                    cnf->credit = -cnf->credit;
                }
            } else {
                int n;

                switch (mt->ccz) {
                case 1:  n = 10000; break;
                case 2:  n = 1000;  break;
                case 3:  n = 100;   break;
                case 4:  n = 10;    break;
                case 5:  n = 1;     break;
                default: n = 0;     break;
                }
                if (pd & SCE_PADLup) {
                    cnf->credit += n;
                }
                if (pd & SCE_PADLdown) {
                    cnf->credit -= n;
                }
            }
            break;

        case 3:
            // The first two digits select the material and the last two set its count.
            if (pd & SCE_PADLright) {
                mt->mcz = (mt->mcz + 1) % 4;
            }
            if (pd & SCE_PADLleft) {
                mt->mcz = (mt->mcz + 3) % 4;
            }
            if (mt->mcz < 2) {
                int n;

                switch (mt->mcz) {
                case 0:  n = 10; break;
                case 1:  n = 1;  break;
                default: n = 0;  break;
                }
                if (pd & SCE_PADLup) {
                    ml->post[3] = (ml->post[3] + n) % 59;
                }
                if (pd & SCE_PADLdown) {
                    ml->post[3] = (ml->post[3] + 59 - n) % 59;
                }
            } else {
                int m = ml->post[3];
                int n;

                switch (mt->mcz) {
                case 2:  n = 10; break;
                case 3:  n = 1;  break;
                default: n = 0;  break;
                }
                if (pd & SCE_PADLup) {
                    cnf->mater[m] = MIN(cnf->mater[m] + n, 99);
                }
                if (pd & SCE_PADLdown) {
                    cnf->mater[m] = MAX(cnf->mater[m] - n, 0);
                }
            }
            break;

        case 4:
            // Select a fairy in the first column and edit its synchronisation in the other three.
            if (pd & SCE_PADLright) {
                mt->hcz = (mt->hcz + 1) % 4;
            }
            if (pd & SCE_PADLleft) {
                mt->hcz = (mt->hcz + 3) % 4;
            }
            if (mt->hcz == 0) {
                if (pd & SCE_PADLup) {
                    ml->post[4] = (ml->post[4] + 1) % 9;
                }
                if (pd & SCE_PADLdown) {
                    ml->post[4] = (ml->post[4] + 8) % 9;
                }
            } else {
                int m = ml->post[4];
                int n;

                switch (mt->hcz) {
                case 1:  n = 100; break;
                case 2:  n = 10;  break;
                case 3:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    GCNF_synchro(cnf, m, MIN(cnf->sync[m] + n, 100));
                }
                if (pd & SCE_PADLdown) {
                    GCNF_synchro(cnf, m, MAX(cnf->sync[m] - n, 0));
                }
            }
            break;

        case 5:
            // HP and AP each have three digits for the current value and three for the maximum.
            if (pd & SCE_PADLright) {
                mt->hpc = (mt->hpc + 1) % 6;
            }
            if (pd & SCE_PADLleft) {
                mt->hpc = (mt->hpc + 5) % 6;
            }
            if (mt->hpc < 3) {
                int n;
                int m = cnf->hp;

                switch (mt->hpc) {
                case 0:  n = 100; break;
                case 1:  n = 10;  break;
                case 2:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    m += n;
                }
                if (pd & SCE_PADLdown) {
                    m -= n;
                }
                cnf->hp = MIN(MAX(m, 1), cnf->mhp);
            } else {
                int n;
                int m = cnf->mhp;

                switch (mt->hpc - 3) {
                case 0:  n = 100; break;
                case 1:  n = 10;  break;
                case 2:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    m += n;
                }
                if (pd & SCE_PADLdown) {
                    m -= n;
                }
                cnf->mhp = MIN(MAX(m, 1), 100);
                cnf->hp = MIN(MAX(cnf->hp, 1), cnf->mhp);
            }
            break;

        case 6:
            if (pd & SCE_PADLright) {
                mt->apc = (mt->apc + 1) % 6;
            }
            if (pd & SCE_PADLleft) {
                mt->apc = (mt->apc + 5) % 6;
            }
            if (mt->apc < 3) {
                int n;
                int m = cnf->ap;

                switch (mt->apc) {
                case 0:  n = 100; break;
                case 1:  n = 10;  break;
                case 2:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    m += n;
                }
                if (pd & SCE_PADLdown) {
                    m -= n;
                }
                cnf->ap = MIN(MAX(m, 1), cnf->map);
            } else {
                int n;
                int m = cnf->map;

                switch (mt->apc - 3) {
                case 0:  n = 100; break;
                case 1:  n = 10;  break;
                case 2:  n = 1;   break;
                default: n = 0;   break;
                }
                if (pd & SCE_PADLup) {
                    m += n;
                }
                if (pd & SCE_PADLdown) {
                    m -= n;
                }
                cnf->map = MIN(MAX(m, 1), 100);
                cnf->ap = MIN(MAX(cnf->ap, 1), cnf->map);
            }
            break;
        }

        if (pd & SCE_PADRdown) {
            if (!ml0[0].ctrl) {
                ml0[ML_HAPBAR].cmd = MLC_CREATE;
                ml0[ML_R12BAR_R1].cmd = MLC_CREATE;
                ml0[ML_R12BAR_R2].cmd = MLC_CREATE;
                ml0[ML_DBGMENU].cmd = MLC_CLOSE;
                ml0[0].ctrl = 1;
                in_menu = FALSE;
            }
            ml0[ML_DBGMENU].ctrl = 0;
        }
    }
    return 0;
}

/*
================
DBGM_ctrl_enter

Returns 0 without changing the menu. The debug menu starts in DBGM_ctrl.
================
*/
int DBGM_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
DBGM_ctrl_close

Returns 0 without closing the menu. DBGM_close removes it directly.
================
*/
int DBGM_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
DBGM_draw

Draws the debug page selected by post[0] and highlights the flag, sign or digit being edited.
Returns 0 even when the menu is hidden or transparent.
================
*/
int DBGM_draw(void *menu, void *mlist, int tick)
{
    DBGM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_DBGMENU];
    FontContainer *fp;
    GAMECNF *cnf = pWorld->cnf;
    int alp;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -298 * 16, -196 * 8, 596 * 16, 392 * 8);
    }
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x38000000, alp);
    GRBAT_flush();

    {
        UINT32 args[16];

        mt->at.r0 = mt->at.g0 = mt->at.b0 = 200;
        mt->at.x = 0;
        mt->at.y = 50 * 8;
        mt->at.w = 192;
        mt->at.h = 213;

        switch (ml->post[0]) {
        case 0:
            FNT_str(fp, &mt->at, 0, "Flag");
            if (mt->fmode) {
                int n = ml->post[1];

                mt->at.w = 230;
                mt->at.h = 213;
                mt->at.y = 120 * 8;
                mt->at.x = 234 * 16;
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->fcz == 0 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 1000);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->fcz == 1 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 100 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->fcz == 2 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 10 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->fcz == 3 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n % 10);

                mt->at.r0 = mt->at.b0 = 220;
                mt->at.g0 = 140;
                mt->at.x = 0;
                mt->at.y = 350 * 8;
                mt->at.w = 192;
                mt->at.h = 192;
                FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            }
            {
                int i, j, k;

                mt->at.w = 230;
                mt->at.h = 213;
                mt->at.y = 150 * 8;
                mt->at.x = 0;
                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_printf(fp, &mt->at, 0, "Addr 01234567890123456789\n", args);

                // Show two rows above and below the four rows the cursor can reach.
                for (i = (ml->post[1] - 40) & 0x1FFF, k = -2; k < 6; k++) {
                    mt->at.x = 0;
                    args[0] = i;
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = k == mt->fcy ? 220 : 130;
                    FNT_printf(fp, &mt->at, 0, "%4d ", args);
                    for (j = 0; j < 20; j++) {
                        mt->at.r0 = mt->at.g0 = mt->at.b0 = j == mt->fcx && k == mt->fcy ? 220 : 130;
                        FNT_ch(fp, &mt->at, 0, GCNF_FLAG(cnf, i) ? '1' : '0');
                        if (++i >= 8192) {
                            i = 0;
                        }
                    }
                    mt->at.y += 18 * 8;
                }
            }
            if (!mt->fmode) {
                mt->at.r0 = mt->at.b0 = 220;
                mt->at.g0 = 140;
                mt->at.x = 0;
                mt->at.y = 350 * 8;
                mt->at.w = 153;
                mt->at.h = 192;
                FNT_str(fp, &mt->at, 0, "R1,R2:Mode ↑↓←→:Cursor △:Addr ○:Switch ×:Exit");
            }
            break;

        case 1:
            FNT_str(fp, &mt->at, 0, "Global");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int n = ml->post[2];
                int i, j, k, m = cnf->g[n];

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Addr:");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == 0 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 100);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == 1 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 10 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == 2 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n % 10);
                FNT_cr(fp, &mt->at);

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Dec :");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == 3 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, m < 0 ? '-' : '+');
                // Take the absolute value one digit at a time so the most negative value also fits.
                for (i = 0, j = 1000000000; i < 10; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == i + 4 ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
                FNT_cr(fp, &mt->at);

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Hex :");
                for (i = 0; i < 8; i++) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->gcz == i + 14 ? 220 : 130;
                    k = (m >> (28 - i * 4)) & 0xF;
                    FNT_ch(fp, &mt->at, 0, k >= 10 ? 'A' + (k - 10) : '0' + k);
                }
                FNT_cr(fp, &mt->at);
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;

        case 2:
            FNT_str(fp, &mt->at, 0, "Credit");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int i, j, k, m = cnf->credit;

                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->ccz == 0 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, m < 0 ? '-' : '+');
                for (i = 0, j = 10000; i < 5; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->ccz == i + 1 ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;

        case 3:
            FNT_str(fp, &mt->at, 0, "Material");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int n = ml->post[3];
                int m = cnf->mater[n];

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Code:");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->mcz == 0 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n / 10 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->mcz == 1 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n % 10);
                FNT_ch(fp, &mt->at, 0, ' ');
                mt->at.r0 = mt->at.g0 = 220;
                mt->at.b0 = 130;
                FNT_str(fp, &mt->at, 0, mater[n].name);
                FNT_cr(fp, &mt->at);

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Much:");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->mcz == 2 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + m / 10 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->mcz == 3 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + m % 10);
                FNT_cr(fp, &mt->at);
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;

        case 4:
            FNT_str(fp, &mt->at, 0, "Harmony");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int n = ml->post[4];
                int m = cnf->sync[n];

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Code:");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hcz == 0 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + n % 10);
                FNT_ch(fp, &mt->at, 0, ' ');
                mt->at.r0 = mt->at.g0 = 220;
                mt->at.b0 = 130;
                FNT_ch(fp, &mt->at, 0, '[');
                FNT_str(fp, &mt->at, 0, artbook[n + 30].xtxt[0]);
                FNT_ch(fp, &mt->at, 0, ']');
                FNT_str(fp, &mt->at, 0, artbook[n + 30].name);
                FNT_cr(fp, &mt->at);

                mt->at.g0 = mt->at.b0 = 200;
                mt->at.r0 = 100;
                FNT_str(fp, &mt->at, 0, "Sync:");
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hcz == 1 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + m / 100 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hcz == 2 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + m / 10 % 10);
                mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hcz == 3 ? 220 : 130;
                FNT_ch(fp, &mt->at, 0, '0' + m % 10);
                FNT_cr(fp, &mt->at);
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;

        case 5:
            FNT_str(fp, &mt->at, 0, "HP");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int i, j, k, m = cnf->hp;

                for (i = 0, j = 100; i < 3; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hpc == i ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
            }
            mt->at.r0 = mt->at.g0 = mt->at.b0 = 130;
            FNT_ch(fp, &mt->at, 0, '/');
            {
                int i, j, k, m = cnf->mhp;

                for (i = 0, j = 100; i < 3; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->hpc == i + 3 ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;

        case 6:
            FNT_str(fp, &mt->at, 0, "AP");
            mt->at.w = 256;
            mt->at.h = 256;
            mt->at.y = 150 * 8;
            mt->at.x = 0;
            {
                int i, j, k, m = cnf->ap;

                for (i = 0, j = 100; i < 3; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->apc == i ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
            }
            mt->at.r0 = mt->at.g0 = mt->at.b0 = 130;
            FNT_ch(fp, &mt->at, 0, '/');
            {
                int i, j, k, m = cnf->map;

                for (i = 0, j = 100; i < 3; i++, j /= 10) {
                    mt->at.r0 = mt->at.g0 = mt->at.b0 = mt->apc == i + 3 ? 220 : 130;
                    k = m / j % 10;
                    k = abs(k);
                    FNT_ch(fp, &mt->at, 0, '0' + k);
                }
            }
            mt->at.r0 = mt->at.b0 = 220;
            mt->at.g0 = 140;
            mt->at.x = 0;
            mt->at.y = 350 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_str(fp, &mt->at, 0, "R1,R2:Mode ←→:Cursor ↑↓:Change ×:Exit");
            break;
        }
    }
    return 0;
}

/*
================
DBGM_dispat

Handles commands in the debug menu's entry. Create fills in defaults again if the menu is open.
Show opens the menu if needed.
================
*/
void DBGM_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    DBGM *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = DBGM_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            DBGM_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            DBGM_kill(mt);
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
            ml->ut = DBGM_create(root);
        }
        break;
    }
}
