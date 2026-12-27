// comswin.c -- the window that lists the player's unfinished commissions

#include "common.h"

/*
================
_position

Fills in any position, size or colour the caller left unset, then clears the entry's flags
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8010;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8158;
    }
    if (!(f & MLF_Z)) {
        ml->z = 4;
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
CMSW_create

Opens the list of unfinished commissions, replacing any previous window.
Returns the new window as a child of elte.
================
*/
void *CMSW_create(void *elte)
{
    CMSW *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_COMSWIN];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        CMSW_kill(ml->lut);
    }
    mt = MENU_const(sizeof(CMSW));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[16]);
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 564, 302, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 40 * 8;
    mt->wv.y1 = 272 * 8;

    mt->fct = 0;
    mt->m.ctrl = CMSW_ctrl;
    mt->m.draw = CMSW_draw;

    CMSW_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
CMSW_close

Starts the closing animation. The window stays alive until it fades out.
================
*/
void CMSW_close(void *menu)
{
    ((MENU *) menu)->ctrl = CMSW_ctrl_close;
}

/*
================
CMSW_kill

Releases the text and removes the commission window immediately
================
*/
void CMSW_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_COMSWIN];

    FNT_relcell(&((CMSW *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
CMSW_updatetext

Lists the player's unfinished commissions by title and the name of the person who asked.
A commission drops off the list when its deadline month arrives.
================
*/
void CMSW_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    CMSW *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    int i;
    int j;

    // g[80] is the current month. ef and sf are the bit numbers of the end and start flags.
    for (i = j = 0; i < 22; i++) {
        if (cnf->g[80] < comision[i].lim) {
            if (!GCNF_FLAG(cnf, comision[i].ef)) {
                if (GCNF_FLAG(cnf, comision[i].sf)) {
                    mt->w2d[j] = i;
                    j++;
                }
            }
        }
        mt->maxw = j;
    }

    FNT_relcell(wv);
    ap->y = 40 * 8;

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 256;
    mt->at.h = 256;

    for (i = 0; i < j; i++) {
        ap->x = 38 * 16;
        FNT_printf(fp, ap, 1, comision[mt->w2d[i]].title, NULL);
        ap->x = 380 * 16;
        FNT_str(fp, ap, 1, comision[mt->w2d[i]].name);
        FNT_cr(fp, ap);
    }

    mt->wv.f |= 4;
    FNT_updatewin(fp, wv, ap, 0);
}

/*
================
_ctrl_comm

Scrolls the nine-row list as the selection moves up or down, wrapping at either end.
Cross closes the window and gives control back to the top menu.
================
*/
static void _ctrl_comm(CMSW *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_COMSWIN];
    int n;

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

        if (mt->maxw) {
            if (pd & SCE_PADLdown) {
                ml->pos[0] = (ml->pos[0] + 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }

            if (mt->maxw <= 9) {
                mt->homew = 0;
            } else {
                // Leave two rows above and below the selection where the list allows it.
                n = mt->homew;
                n = MIN(MAX(n, ml->pos[0] - 6), ml->pos[0] - 2);
                mt->homew = MIN(MAX(n, 0), mt->maxw - 9);
            }
        } else {
            mt->homew = 0;
        }
        mt->wv.sy = mt->homew * (28 * 8);

        if (pd & SCE_PADRdown) {
            ml0[ML_COMSWIN].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;
            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_COMSWIN].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        }
    }
}

/*
================
CMSW_ctrl

Animates the window and the highlight, and handles input when the window has control.
Returns 0 to keep the window open.
================
*/
int CMSW_ctrl(void *menu, void *mlist, int tick)
{
    CMSW *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_COMSWIN];
    int i;
    int n;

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
CMSW_ctrl_close

Shrinks the window as it fades out. Returns 0 while it is visible and 1 once it has closed.
================
*/
int CMSW_ctrl_close(void *menu, void *mlist, int tick)
{
    CMSW *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_COMSWIN];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 2);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        CMSW_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
CMSW_draw

Draws the commission list with a pulsing highlight on the selected row.
Arrows show which way the player can scroll. Always returns 0.
================
*/
int CMSW_draw(void *menu, void *mlist, int tick)
{
    CMSW *mt = menu;
    MENUROOT *root;
    FontContainer *fp;
    int cury;
    int alp;
    int udf;
    UINT32 rgba;
    UINT32 rgbat;

    cury = (((MENULIST *) mlist)[ML_COMSWIN].pos[0] - mt->homew) * (28 * 8) + 38 * 8;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    fp = pWorld->font;

    if (mt->maxw) {
        udf = mt->homew ? 1 : 0;
        if (mt->homew < mt->maxw - 9) {
            udf |= 2;
        }
    } else {
        udf = 0;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -282 * 16, -151 * 8);
    }
    if (mt->maxw) {
        TXS_updvtx2(&mt->v[500], &mt->m.nf, -248 * 16, cury - 151 * 8, 208 * 16, 28 * 8);
    }
    if (udf & 1) {
        TXS_updvtx(&mt->v[502], &mt->m.nf, MENU_TEXTURE(root, 15), 238 * 16, -159 * 8);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[504], &mt->m.nf, MENU_TEXTURE(root, 16), 238 * 16, 141 * 8);
    }

    rgba = FLD_RGBA(mt->m.nf);
    rgbat = 0xFFFFFF;
    if (mt->fct & 0x10) {
        rgbat |= (40 + 4 * (16 - (mt->fct & 0xF))) << 24;
    } else {
        rgbat |= (40 + 4 * (mt->fct & 0xF)) << 24;
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
    if (mt->maxw) {
        GRBAT_set_fa(&mt->v[500], GRB_RECT, rgbat, alp);
    }
    if (udf & 1) {
        GRBAT_set_txs(&mt->v[502], MENU_TEXTURE(root, 15), rgba);
    }
    if (udf & 2) {
        GRBAT_set_txs(&mt->v[504], MENU_TEXTURE(root, 16), rgba);
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
CMSW_dispat

Handles commands for the commission window. Both create and show refresh the list if the window is already open.
================
*/
void CMSW_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    CMSW *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            CMSW_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = CMSW_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            CMSW_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            CMSW_kill(mt);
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
            CMSW_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = CMSW_create(root);
        }
        break;
    }
}
