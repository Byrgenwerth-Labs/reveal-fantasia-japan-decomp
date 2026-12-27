// extmenu.c -- the extra menu for screen brightness and test menus

#include "common.h"

static UINT8 *hostsavefile = "host0:__save.bin";
static UINT8 *_cdx = "";

/*
================
EXTM_create

Opens the extra menu under elte with its main selection list and brightness prompt.
Replaces any existing instance and returns the new menu.
================
*/
void *EXTM_create(void *elte)
{
    EXTM *mt;
    MENULIST *ml = ((MENUROOT *) ((MENU *) elte)->root)->ml;

    if (ml[ML_EXTMENU].lut) {
        EXTM_kill(ml[ML_EXTMENU].lut);
    }
    mt = MENU_const(sizeof(EXTM));
    ml[ML_EXTMENU].lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup(&mt->at, &mt->wv, 0, 0, 10, 10, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = 1;
    mt->at.sy = 1;
    mt->wv.lwait = 0;
    mt->wv.hook = FNT_ctrlselect;
    mt->wv.f = 0xA8;
    mt->wv.sel = 0;
    mt->wv.cur = 0;

    FNT_winsetup(&mt->at_b, &mt->wv_b, 0, 0, 17, 3, 20, 24, 640, 224, 0, 0);
    mt->at_b.ref = 1;
    mt->at_b.w = 256;
    mt->at_b.h = 256;
    mt->at_b.f = 0x11;
    mt->at_b.sx = 1;
    mt->at_b.sy = 1;
    mt->wv_b.lwait = 0;
    mt->wv_b.hook = FNT_ctrlselect;
    mt->wv_b.f = 0x28;
    mt->wv_b.sel = 0;
    mt->wv_b.cur = 0;

    mt->nf.x = 0x74C0;
    mt->nf.y = 0x7F40;
    mt->nf.w = 256;
    mt->nf.h = 256;
    mt->nf.z = 0xFFFF29;
    mt->lf.x = mt->lf.y = mt->lf.z = 999999;
    mt->lf.w = mt->lf.h = 256;
    mt->nf.r = mt->nf.g = mt->nf.b = mt->nf.a = 128;
    mt->lf.r = mt->lf.g = mt->lf.b = mt->lf.a = 0;

    mt->m.ctrl = EXTM_ctrl;
    mt->m.draw = EXTM_draw;

    _cdx = "";
    EXTM_updatetext(mt, ml, pWorld->font, pWorld->cnf);
    return mt;
}

/*
================
EXTM_close

Closes the extra menu immediately
================
*/
void EXTM_close(void *menu)
{
    EXTM_kill(menu);
}

/*
================
EXTM_kill

Releases the menu's text windows and removes the menu
================
*/
void EXTM_kill(void *menu)
{
    MENULIST *ml = ((MENUROOT *) ((MENU *) menu)->root)->ml;

    FNT_relcell(&((EXTM *) menu)->wv);
    FNT_relcell(&((EXTM *) menu)->wv_b);
    ml[ML_EXTMENU].lut = NULL;
    MENU_close(menu);
}

/*
================
EXTM_updatetext

Populates the main selection list and the brightness adjustment prompt
================
*/
void EXTM_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FONTATTR *ap = &((EXTM *) menu)->at;

    FNT_relcell(&((EXTM *) menu)->wv);
    FNT_printf(fonc, ap, 1, "画面の明るさ \n", NULL);
    FNT_printf(fonc, ap, 1, "サウンドテスト\n", NULL);
    FNT_printf(fonc, ap, 1, "レヴェルメータ\n", NULL);
    FNT_printf(fonc, ap, 1, "ムービーテスト\n", NULL);
    FNT_printf(fonc, ap, 1, "フェードテスト\n", NULL);
    FNT_printf(fonc, ap, 1, "$W[40,]いぢくる$W[,]\n", NULL);

    ((EXTM *) menu)->wv.sel = 0;
    ((EXTM *) menu)->wv.cur = 6;
    ((EXTM *) menu)->wv.smax = 6;

    ap = &((EXTM *) menu)->at_b;
    FNT_relcell(&((EXTM *) menu)->wv_b);
    FNT_printf(fonc, ap, 1, "方向キー左右で明るさを調節し、\n○ボタンを押してください。\n×ボタンを押すと初期値に戻ります。", NULL);
}

/*
================
EXTM_ctrl

Handles selection in the extra menu, switching to brightness adjustment, toggling the level meter, or opening the chosen test menu.
Cancelling restores the normal HUD and leaves menu mode. Returns 0.
================
*/
int EXTM_ctrl(void *menu, void *mlist, int tick)
{
    EXTM *mt = menu;
    MENUROOT *root = mt->m.root;
    MENULIST *ml = root->ml;

    if (ml[ML_EXTMENU].ctrl) {
        FNT_updatewin(pWorld->font, &mt->wv, &mt->at, tick);
        switch (mt->wv.sel) {
        case 0:
            break;
        case 1:
            mt->m.ctrl = EXTM_ctrl_b;
            mt->m.draw = EXTM_draw_b;
            break;
        case 2:
            ml[ML_HAPBAR].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R1].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R2].cmd = MLC_CLOSE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[ML_SPULEV].cmd = MLC_CREATE;
            ml[ML_SNDTEST].cmd = MLC_CREATE;
            ml[ML_SNDTEST].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            break;
        case 3:
            ml[ML_SPULEV].cmd = ml[ML_SPULEV].ut ? MLC_CLOSE : MLC_CREATE;
            mt->wv.sel = 0;
            break;
        case 4:
            ml[ML_HAPBAR].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R1].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R2].cmd = MLC_CLOSE;
            ml[ML_MOVIE].cmd = MLC_CREATE;
            ml[ML_MOVTEST].cmd = MLC_CREATE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[ML_MOVTEST].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            break;
        case 5:
            ml[ML_HAPBAR].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R1].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R2].cmd = MLC_CLOSE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[ML_FADETEST].cmd = MLC_CREATE;
            ml[ML_FADETEST].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            break;
        case 6:
            ml[ML_HAPBAR].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R1].cmd = MLC_CLOSE;
            ml[ML_R12BAR_R2].cmd = MLC_CLOSE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[ML_DBGMENU].cmd = MLC_CREATE;
            ml[ML_DBGMENU].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            break;
        default:
            ml[ML_HAPBAR].cmd = MLC_CREATE;
            ml[ML_R12BAR_R1].cmd = MLC_CREATE;
            ml[ML_R12BAR_R2].cmd = MLC_CREATE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[0].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            in_menu = FALSE;
            break;
        }
    }
    return 0;
}

/*
================
EXTM_ctrl_b

Handles input during brightness adjustment: left and right change brightness, cross resets it to 0, and circle confirms and closes the menu.
Returns 0.
================
*/
int EXTM_ctrl_b(void *menu, void *mlist, int tick)
{
    EXTM *mt = menu;
    MENUROOT *root = mt->m.root;
    MENULIST *ml = root->ml;
    GAMECNF *cnf = pWorld->cnf;

    if (ml[ML_EXTMENU].ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;
            if (STICK_STEPS(mt->stick[1])) {
                pd |= SCE_PADLright;
                STICK_STEPS(mt->stick[1]) = 0;
            }
            if (STICK_STEPS(mt->stick[3])) {
                pd |= SCE_PADLleft;
                STICK_STEPS(mt->stick[3]) = 0;
            }
        } else {
            pd |= PAD_trig_repeat(Pad0, SCE_PADLleft | SCE_PADLright);
        }
        Pad0->trigger &= 0x0600;

        if ((pd & SCE_PADLleft) && cnf->bri > -64) {
            cnf->bri--;
        }
        if ((pd & SCE_PADLright) && cnf->bri < 64) {
            cnf->bri++;
        }
        if (pd & SCE_PADRdown) {
            cnf->bri = 0;
        } else if (pd & SCE_PADRright) {
            ml[ML_HAPBAR].cmd = MLC_CREATE;
            ml[ML_R12BAR_R1].cmd = MLC_CREATE;
            ml[ML_R12BAR_R2].cmd = MLC_CREATE;
            ml[ML_EXTMENU].cmd = MLC_CLOSE;
            ml[0].ctrl = 1;
            ml[ML_EXTMENU].ctrl = 0;
            in_menu = FALSE;
        }
    }
    return 0;
}

/*
================
EXTM_draw

Draws the main extra menu window unless hidden or fully transparent.
Returns 0.
================
*/
int EXTM_draw(void *menu, void *mlist, int tick)
{
    EXTM *mt = menu;
    FontContainer *fp;

    if (!(mt->m.f & MENUF_HIDDEN)) {
        if (mt->nf.a) {
            fp = pWorld->font;
            mt->wv.nf = mt->nf;
            FNT_renderwin(fp, &mt->wv, &mt->at);
        }
    }
    return 0;
}

/*
================
EXTM_draw_b

Draws the brightness adjustment prompt window unless hidden or fully transparent.
Returns 0.
================
*/
int EXTM_draw_b(void *menu, void *mlist, int tick)
{
    EXTM *mt = menu;
    FontContainer *fp;

    if (!(mt->m.f & MENUF_HIDDEN)) {
        if (mt->nf.a) {
            fp = pWorld->font;
            mt->wv_b.nf = mt->nf;
            mt->wv_b.nf.x += 0xAA0;
            FNT_renderwin(fp, &mt->wv_b, &mt->at);
        }
    }
    return 0;
}

/*
================
EXTM_dispat

Handles create, close, kill, hide and show commands for the extra menu
================
*/
void EXTM_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    EXTM *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = EXTM_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            EXTM_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            EXTM_kill(mt);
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
            ml->ut = EXTM_create(root);
        }
        break;
    }
}

