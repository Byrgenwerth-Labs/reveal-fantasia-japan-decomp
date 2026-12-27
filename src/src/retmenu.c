// retmenu.c -- the menu that asks whether to return to the Tree Hut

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
        ml->y = 0x7F60;
    }
    if (!(f & MLF_Z)) {
        ml->z = 3;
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
RETM_create

Opens the confirmation menu under elte, replacing any previous copy.
Selects "No" by default and returns the new menu.
================
*/
void *RETM_create(void *elte)
{
    RETM *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_RETMENU];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        RETM_kill(ml->lut);
    }
    mt = MENU_const(sizeof(RETM));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w >> 2;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 400, 120, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->wv.lwait = 0;
    mt->wv.f = 0x28;

    mt->m.ctrl = RETM_ctrl;
    mt->m.draw = RETM_draw;

    mt->cur = 1;
    mt->wv.sel = 0;
    mt->wv.cur = 5;
    mt->wv.smax = 5;
    RETM_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
RETM_close

Starts closing the menu so it shrinks and fades out
================
*/
void RETM_close(void *menu)
{
    ((MENU *) menu)->ctrl = RETM_ctrl_close;
}

/*
================
RETM_kill

Releases the menu's text cells and ends it at once
================
*/
void RETM_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_RETMENU];

    FNT_relcell(&((RETM *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
RETM_updatetext

Writes the prompt and the "Yes" and "No" choices into the menu's text window
================
*/
void RETM_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp = fonc;
    FONTATTR *ap = &((RETM *) menu)->at;
    FONTWV *wv = &((RETM *) menu)->wv;

    FNT_relcell(wv);

    ap->x = 100 * 16;
    ap->y = 0;
    FNT_str(fp, ap, 1, "樹の小屋へ戻ります。");
    ap->x = 120 * 16;
    ap->y = 24 * 8;
    FNT_str(fp, ap, 1, "よろしいですか？");
    ap->x = 170 * 16;
    ap->y = 72 * 8;
    FNT_str(fp, ap, 1, "はい");
    ap->x = 170 * 16;
    ap->y = 96 * 8;
    FNT_str(fp, ap, 1, "いいえ");

    while (1) {
        FNT_updatewin(fp, wv, ap, 1);
        if (wv->f & 1) {
            break;
        }
    }
}

/*
================
RETM_ctrl

Handles input to choose between "Yes" and "No", returning to the top menu on
cancel or warping to the Tree Hut on confirmation. Always returns 0.
================
*/
int RETM_ctrl(void *menu, void *mlist, int tick)
{
    RETM *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_RETMENU];
    int i;

    if (mt->isset) {
        _change_flag |= 0x1000;
        _new_mode = 1;
        in_menu = FALSE;
        ml0[ML_RETMENU].cmd = MLC_CLOSE;
        ml0[ML_TOPMENU].cmd = MLC_CLOSE;
        ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
        ml0[ML_STATWIN].cmd = MLC_CLOSE;
        ml0[0].ctrl = 1;
        ml0[ML_RETMENU].ctrl = 0;
    } else if (ml->ctrl) {
        int pd = Pad0->trigger;
        int pn = Pad0->button;
        int ly = Pad0->l3v;
        int ud = 0;

        Pad0->trigger &= 0x0600;

        if (pn & SCE_PADLup) {
            ud--;
        }
        if (pn & SCE_PADLdown) {
            ud++;
        }
        if (ly < -40) {
            ud--;
        }
        if (ly > 40) {
            ud++;
        }

        if ((pd & SCE_PADRdown) || ((pd & SCE_PADRright) && mt->cur)) {
            ml0[ML_RETMENU].cmd = MLC_CLOSE;
            ml0[ML_TOPMENU].x = 0x7230;
            ml0[ML_TOPMENU].y = 0x7C88;
            ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
            ml0[ML_STATWIN].cmd = MLC_SHOW;
            ml0[ML_TOPMENU].ctrl = 1;
            ml0[ML_RETMENU].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            MOVELIST *mov = movelist;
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
        } else if (ud > 0 && mt->cur != 1) {
            mt->cur = 1;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if (ud < 0 && mt->cur != 0) {
            mt->cur = 0;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        mt->wv.time += tick;
        mt->wv.cur = mt->cur + 4;
    }

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
RETM_ctrl_close

Shrinks and fades the menu out. Returns 1 once it has ended, 0 while it is
still visible.
================
*/
int RETM_ctrl_close(void *menu, void *mlist, int tick)
{
    RETM *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_RETMENU];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 3);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        RETM_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
RETM_draw

Draws the menu's text window while it is visible. Always returns 0.
================
*/
int RETM_draw(void *menu, void *mlist, int tick)
{
    RETM *mt = menu;
    FontContainer *fp;

    if (mt->m.nf.a) {
        fp = pWorld->font;
        mt->wv.nf = mt->m.nf;
        FNT_renderwin(fp, &mt->wv, &mt->at);
    }
    return 0;
}

/*
================
RETM_dispat

Carries out the command in the menu's entry, creating, closing, hiding or
showing the confirmation menu. Refreshes the prompt text when creating or
showing a menu that is already open.
================
*/
void RETM_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    RETM *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            RETM_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RETM_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            RETM_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            RETM_kill(mt);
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
            RETM_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = RETM_create(root);
        }
        break;
    }
}

