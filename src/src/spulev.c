// spulev.c -- the sound level meters for the extra menu and the sound test

#include "common.h"

/*
================
SPUL_create

Opens the meters under elte and returns the new display. This replaces any meters already open.
================
*/
void *SPUL_create(void *elte)
{
    SPUL *mt;
    MENULIST *ml = ((MENUROOT *) ((MENU *) elte)->root)->ml;

    if (ml[ML_SPULEV].lut) {
        SPUL_kill(ml[ML_SPULEV].lut);
    }
    mt = MENU_const(sizeof(SPUL));
    ml[ML_SPULEV].lut = mt;
    MENU_setup_sohn(mt, elte);

    mt->nf.x = 0x8000;
    mt->nf.y = 0x84A8;
    mt->nf.w = 256;
    mt->nf.h = 256;
    mt->nf.z = 0xFFFF36;

    // Force the first draw to lay out the meters.
    mt->lf.x = mt->lf.y = mt->lf.z = 999999;
    mt->lf.w = mt->lf.h = 256;
    mt->nf.r = mt->nf.g = mt->nf.b = mt->nf.a = 128;
    mt->lf.r = mt->lf.g = mt->lf.b = mt->lf.a = 0;

    mt->m.ctrl = SPUL_ctrl;
    mt->m.draw = SPUL_draw;
    return mt;
}

/*
================
SPUL_close

Closes the meters at once, without a fade
================
*/
void SPUL_close(void *menu)
{
    SPUL_kill(menu);
}

/*
================
SPUL_kill

Frees the display and clears its link in the menu. SPUL_dispat clears ut when it closes the meters.
================
*/
void SPUL_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_SPULEV].lut = NULL;
    MENU_close(menu);
}

/*
================
SPUL_ctrl

Keeps the meters open by returning 0. SPUL_draw reads the levels each time it draws them.
================
*/
int SPUL_ctrl(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
SPUL_ctrl_enter

Returns 0 without changing the display. The meters start with SPUL_ctrl.
================
*/
int SPUL_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
SPUL_ctrl_close

Returns 0 without changing the display. SPUL_close frees the meters without waiting for an update.
================
*/
int SPUL_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
SPUL_draw

Draws two meters for each of the 48 voices: the left channel's run from the middle to the left, the right channel's to the right.
The innermost pair isn't a voice's: it shows xlv and xrv. Seven pairs of bars below show volumes. Returns 0, also when the menu is hidden.
================
*/
int SPUL_draw(void *menu, void *mlist, int tick)
{
    ISNDSTA *st = &sndctrl.st;    // our name
    SPUL *mt = menu;
    UINT16 lev[49][4];
    UINT32 rgbat[49][6][4];
    int i;
    int j;
    int alp;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->nf.a == 0) {
        return 0;
    }

    alp = mt->nf.a;

    // Each rectangle takes two vertices in v. The panel takes the first two.
    // Four sets of 49 lights start at 2, six sets of 49 bars at 394 and two sets of 14 volume bars at 982.
    if (MISC_CompareFLD(&mt->nf, &mt->lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->nf, -298 * 16, -57 * 8, 596 * 16, 114 * 8);

        for (i = 0; i < 14; i++) {
            j = (i & 1) ? 292 * 16 : -292 * 16;
            TXS_updvtx2(&mt->v[982 + (i << 1)], &mt->nf,
                    (i & 1) ? 2 * 16 : -2 * 16, 25 * 8 + (i >> 1) * (4 * 8), j, 3 * 8);
        }

        for (i = 0; i < 49; i++) {
            TXS_updvtx2(&mt->v[2 + (i << 1)], &mt->nf,
                    i * 6 << 4, 13 * 8, 5 * 16, 5 * 8);
            TXS_updvtx2(&mt->v[2 + ((49 + i) << 1)], &mt->nf,
                    i * 6 << 4, 19 * 8, 5 * 16, 5 * 8);
            TXS_updvtx2(&mt->v[2 + ((49 * 2 + i) << 1)], &mt->nf,
                    (-1 - i * 6) * 16, 13 * 8, -5 * 16, 5 * 8);
            TXS_updvtx2(&mt->v[2 + ((49 * 3 + i) << 1)], &mt->nf,
                    (-1 - i * 6) * 16, 19 * 8, -5 * 16, 5 * 8);
            TXS_updvtx2(&mt->v[394 + (i << 1)], &mt->nf,
                    i * 6 << 4, 11 * 8, 5 * 16, -64 * 8);
            TXS_updvtx2(&mt->v[394 + ((49 * 3 + i) << 1)], &mt->nf,
                    (-1 - i * 6) * 16, 11 * 8, -5 * 16, -64 * 8);
        }
    }

    {
        int lv;
        int rv;
        int le;
        int re;

        // Each row of lev holds left and right volumes, then the two levels after scaling.
        // The centre pair uses xlv and xrv in place of a voice's envelope.
        lv = st->xlv >> 16;
        rv = st->xrv >> 16;
        le = abs(st->vol[10]);
        re = abs(st->vol[11]);
        lev[0][0] = le >> 6;
        lev[0][1] = re >> 6;
        lev[0][2] = lv * le >> 21;
        lev[0][3] = rv * re >> 21;

        TXS_updvtx2(&mt->v[394 + 49 * 2], &mt->nf, 0, 11 * 8, 5 * 16, -lev[0][1]);
        TXS_updvtx2(&mt->v[394 + 49 * 2 * 2], &mt->nf, 0, 11 * 8, 5 * 16, -lev[0][3]);
        TXS_updvtx2(&mt->v[394 + 49 * 4 * 2], &mt->nf, -16, 11 * 8, -5 * 16, -lev[0][0]);
        TXS_updvtx2(&mt->v[394 + 49 * 5 * 2], &mt->nf, -16, 11 * 8, -5 * 16, -lev[0][2]);

        // The two cores alternate in v.
        for (i = 1; i < 49; i++) {
            int i0 = i - 1;

            lv = abs(st->v[0][i0].lvx);
            rv = abs(st->v[0][i0].rvx);
            re = abs(st->v[0][i0].evx);
            if (st->dl[i0 & 1] & (1 << (i0 >> 1))) {
                lev[i][0] = lv >> 6;
                lev[i][2] = lv * re >> 21;
            } else {
                lev[i][0] = lev[i][2] = 0;
            }
            if (st->dl[i0 & 1] & (1 << (i0 >> 1))) {    // BUG: the right side should test dr
                lev[i][1] = rv >> 6;
                lev[i][3] = rv * re >> 21;
            } else {
                lev[i][1] = lev[i][3] = 0;
            }

            TXS_updvtx2(&mt->v[394 + ((49 + i) << 1)], &mt->nf,
                    i * 6 << 4, 11 * 8, 5 * 16, -lev[i][1]);
            TXS_updvtx2(&mt->v[394 + ((49 * 2 + i) << 1)], &mt->nf,
                    i * 6 << 4, 11 * 8, 5 * 16, -lev[i][3]);
            TXS_updvtx2(&mt->v[394 + ((49 * 4 + i) << 1)], &mt->nf,
                    (-1 - i * 6) * 16, 11 * 8, -5 * 16, -lev[i][0]);
            TXS_updvtx2(&mt->v[394 + ((49 * 5 + i) << 1)], &mt->nf,
                    (-1 - i * 6) * 16, 11 * 8, -5 * 16, -lev[i][2]);
        }

        for (i = 0; i < 14; i++) {
            j = (i & 1) ? 292 * 16 : -292 * 16;
            switch (i) {
            case 0:
            case 1:
            case 2:
            case 3:
                j = abs(st->vol[i]) * j >> 14;
                break;
            default:
                j = abs(st->vol[i]) * j >> 15;
                break;
            }
            TXS_updvtx2(&mt->v[982 + ((14 + i) << 1)], &mt->nf,
                    (i & 1) ? 2 * 16 : -2 * 16, 25 * 8 + (i >> 1) * (4 * 8), j, 3 * 8);
        }
    }

    {
        static UINT32 _cvol[14] = {
            0xE040E0, 0xE040E0, 0xE040E0, 0xE040E0,
            0xE0E040, 0xE0E040, 0xE0E040, 0xE0E040,
            0x40E0E0, 0x40E0E0, 0x40E0E0, 0x40E0E0,
            0xC0C0C0, 0xC0C0C0
        };
        UINT32 cl00 = 0x32B419;    // our name
        UINT32 cl01 = 0x32AA14;    // our name
        UINT32 cl10 = 0x282D96;    // our name
        UINT32 cl11 = 0x28288C;    // our name
        UINT32 cvl0 = 0x6E46AA;    // our name
        UINT32 cvl1 = 0xAA6E46;    // our name
        UINT32 cl20;
        UINT32 cl21;
        UINT32 cl30;
        UINT32 cl31;
        int i;
        int adl;
        int adr;
        int awl;
        int awr;

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_fa(mt->v, GRB_RECT, 0x40000000, alp);

        adl = 10 << 24;
        adr = 30 << 24;
        for (i = 0; i < 14; i++) {
            GRBAT_set_fa(&mt->v[982 + (i << 1)], GRB_RECT, adl | _cvol[i], alp);
            GRBAT_set_fa(&mt->v[982 + ((14 + i) << 1)], GRB_RECT, adr | _cvol[i], alp);
        }

        if (st->wmode > 1) {
            adl = 90 << 24;
        } else if (st->wmode) {
            adl = 65 << 24;
        } else {
            adl = 15 << 24;
        }
        GRBAT_set_fa(&mt->v[2], GRB_RECT, cvl0 | adl, alp);
        GRBAT_set_fa(&mt->v[2 + 49 * 2], GRB_RECT, cvl1 | adl, alp);
        GRBAT_set_fa(&mt->v[2 + 49 * 2 * 2], GRB_RECT, cvl0 | adl, alp);
        GRBAT_set_fa(&mt->v[2 + 49 * 3 * 2], GRB_RECT, cvl1 | adl, alp);

        // A voice's bit in k brightens the lights selected by dl, dr, wl and wr.
        for (i = 1; i < 49; i++) {
            int i0 = i - 1;

            if (st->k[i0 & 1] & (1 << (i0 >> 1))) {
                adl = (st->dl[i0 & 1] & (1 << (i0 >> 1))) ? 80 << 24 : 12 << 24;
                adr = (st->dr[i0 & 1] & (1 << (i0 >> 1))) ? 80 << 24 : 12 << 24;
                awl = (st->wl[i0 & 1] & (1 << (i0 >> 1))) ? 80 << 24 : 12 << 24;
                awr = (st->wr[i0 & 1] & (1 << (i0 >> 1))) ? 80 << 24 : 12 << 24;
            } else {
                adl = (st->dl[i0 & 1] & (1 << (i0 >> 1))) ? 50 << 24 : 12 << 24;
                adr = (st->dr[i0 & 1] & (1 << (i0 >> 1))) ? 50 << 24 : 12 << 24;
                awl = (st->wl[i0 & 1] & (1 << (i0 >> 1))) ? 50 << 24 : 12 << 24;
                awr = (st->wr[i0 & 1] & (1 << (i0 >> 1))) ? 50 << 24 : 12 << 24;
            }
            GRBAT_set_fa(&mt->v[2 + (i << 1)], GRB_RECT, cvl0 | adl, alp);
            GRBAT_set_fa(&mt->v[2 + ((49 + i) << 1)], GRB_RECT, cvl1 | awl, alp);
            GRBAT_set_fa(&mt->v[2 + ((49 * 2 + i) << 1)], GRB_RECT, cvl0 | adr, alp);
            GRBAT_set_fa(&mt->v[2 + ((49 * 3 + i) << 1)], GRB_RECT, cvl1 | awr, alp);
        }

        for (i = 0; i < 49; i++) {
            adl = 15 << 24;
            rgbat[i][0][0] = cl00 | adl;
            rgbat[i][0][1] = cl01 | adl;
            rgbat[i][0][2] = cl10 | adl;
            rgbat[i][0][3] = cl11 | adl;
            rgbat[i][1][0] = cl00 | adl;
            rgbat[i][1][1] = cl01 | adl;
            rgbat[i][1][2] = cl10 | adl;
            rgbat[i][1][3] = cl11 | adl;

            GRBAT_set_ga(&mt->v[394 + (i << 1)], GRB_RECT, rgbat[i][0], alp);
            GRBAT_set_ga(&mt->v[394 + ((49 * 3 + i) << 1)], GRB_RECT, rgbat[i][1], alp);

            // The top corners of each bar take their colours from the scale behind it: bottom + (top - bottom) * (height / 4) / 128,
            // for red, green and blue at once, and for the bar of the volume and that of the level together.
            adl = 50 << 24;
            adr = 80 << 24;

            __asm__ __volatile__(
                    "pextlb $8, $0, %4\n"
                    "pextlb $9, $0, %5\n"
                    "pcpyh $10, %2\n"
                    "pcpyh $11, %3\n"
                    "pextlh $12, $0, $8\n"
                    "pextlh $8, $8, $8\n"
                    "pextlh $9, $9, $9\n"
                    "pextlh $10, $11, $10\n"
                    "psubsh $8, $9, $8\n"
                    "psrah $9, $10, 2\n"
                    "pmulth $0, $8, $9\n"
                    "pmfhl.lw $8\n"
                    "pmfhl.uw $9\n"
                    "psraw $8, $8, 7\n"
                    "psraw $9, $9, 7\n"
                    "paddw $8, $8, $12\n"
                    "paddw $9, $9, $12\n"
                    "ppach $8, $0, $8\n"
                    "ppach $9, $0, $9\n"
                    "ppacb %0, $0, $8\n"
                    "ppacb %1, $0, $9" : "=r"(cl20), "=r"(cl21) : "r"(lev[i][0]), "r"(lev[i][2]), "r"(cl00), "r"(cl10)
                    : "$8", "$9", "$10", "$11", "$12");
            __asm__ __volatile__(
                    "pextlb $8, $0, %4\n"
                    "pextlb $9, $0, %5\n"
                    "pcpyh $10, %2\n"
                    "pcpyh $11, %3\n"
                    "pextlh $12, $0, $8\n"
                    "pextlh $8, $8, $8\n"
                    "pextlh $9, $9, $9\n"
                    "pextlh $10, $11, $10\n"
                    "psubsh $8, $9, $8\n"
                    "psrah $9, $10, 2\n"
                    "pmulth $0, $8, $9\n"
                    "pmfhl.lw $8\n"
                    "pmfhl.uw $9\n"
                    "psraw $8, $8, 7\n"
                    "psraw $9, $9, 7\n"
                    "paddw $8, $8, $12\n"
                    "paddw $9, $9, $12\n"
                    "ppach $8, $0, $8\n"
                    "ppach $9, $0, $9\n"
                    "ppacb %0, $0, $8\n"
                    "ppacb %1, $0, $9" : "=r"(cl30), "=r"(cl31) : "r"(lev[i][0]), "r"(lev[i][2]), "r"(cl01), "r"(cl11)
                    : "$8", "$9", "$10", "$11", "$12");

            rgbat[i][4][0] = cl00 | adl;
            rgbat[i][4][1] = cl01 | adl;
            rgbat[i][4][2] = cl20 | adl;
            rgbat[i][4][3] = cl30 | adl;
            rgbat[i][5][0] = cl00 | adr;
            rgbat[i][5][1] = cl01 | adr;
            rgbat[i][5][2] = cl21 | adr;
            rgbat[i][5][3] = cl31 | adr;

            GRBAT_set_ga(&mt->v[394 + ((49 * 4 + i) << 1)], GRB_RECT, rgbat[i][4], alp);
            GRBAT_set_ga(&mt->v[394 + ((49 * 5 + i) << 1)], GRB_RECT, rgbat[i][5], alp);

            __asm__ __volatile__(
                    "pextlb $8, $0, %4\n"
                    "pextlb $9, $0, %5\n"
                    "pcpyh $10, %2\n"
                    "pcpyh $11, %3\n"
                    "pextlh $12, $0, $8\n"
                    "pextlh $8, $8, $8\n"
                    "pextlh $9, $9, $9\n"
                    "pextlh $10, $11, $10\n"
                    "psubsh $8, $9, $8\n"
                    "psrah $9, $10, 2\n"
                    "pmulth $0, $8, $9\n"
                    "pmfhl.lw $8\n"
                    "pmfhl.uw $9\n"
                    "psraw $8, $8, 7\n"
                    "psraw $9, $9, 7\n"
                    "paddw $8, $8, $12\n"
                    "paddw $9, $9, $12\n"
                    "ppach $8, $0, $8\n"
                    "ppach $9, $0, $9\n"
                    "ppacb %0, $0, $8\n"
                    "ppacb %1, $0, $9" : "=r"(cl20), "=r"(cl21) : "r"(lev[i][1]), "r"(lev[i][3]), "r"(cl00), "r"(cl10)
                    : "$8", "$9", "$10", "$11", "$12");
            __asm__ __volatile__(
                    "pextlb $8, $0, %4\n"
                    "pextlb $9, $0, %5\n"
                    "pcpyh $10, %2\n"
                    "pcpyh $11, %3\n"
                    "pextlh $12, $0, $8\n"
                    "pextlh $8, $8, $8\n"
                    "pextlh $9, $9, $9\n"
                    "pextlh $10, $11, $10\n"
                    "psubsh $8, $9, $8\n"
                    "psrah $9, $10, 2\n"
                    "pmulth $0, $8, $9\n"
                    "pmfhl.lw $8\n"
                    "pmfhl.uw $9\n"
                    "psraw $8, $8, 7\n"
                    "psraw $9, $9, 7\n"
                    "paddw $8, $8, $12\n"
                    "paddw $9, $9, $12\n"
                    "ppach $8, $0, $8\n"
                    "ppach $9, $0, $9\n"
                    "ppacb %0, $0, $8\n"
                    "ppacb %1, $0, $9" : "=r"(cl30), "=r"(cl31) : "r"(lev[i][1]), "r"(lev[i][3]), "r"(cl01), "r"(cl11)
                    : "$8", "$9", "$10", "$11", "$12");

            rgbat[i][2][0] = cl00 | adl;
            rgbat[i][2][1] = cl01 | adl;
            rgbat[i][2][2] = cl20 | adl;
            rgbat[i][2][3] = cl30 | adl;
            rgbat[i][3][0] = cl00 | adr;
            rgbat[i][3][1] = cl01 | adr;
            rgbat[i][3][2] = cl21 | adr;
            rgbat[i][3][3] = cl31 | adr;

            GRBAT_set_ga(&mt->v[394 + ((49 + i) << 1)], GRB_RECT, rgbat[i][2], alp);
            GRBAT_set_ga(&mt->v[394 + ((49 * 2 + i) << 1)], GRB_RECT, rgbat[i][3], alp);
        }
        GRBAT_flush();
    }
    return 0;
}

/*
================
SPUL_dispat

Handles requests to open, close, hide or show the meters. Showing them opens the display if it is closed.
================
*/
void SPUL_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    SPUL *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = SPUL_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            SPUL_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            SPUL_kill(mt);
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
            ml->ut = SPUL_create(root);
        }
        break;
    }
}
