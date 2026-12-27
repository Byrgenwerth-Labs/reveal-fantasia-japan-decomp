// filer.c -- the memory card save and load menu

#include "common.h"

static void _position(MENULIST *ml);
static char *_m_save = "セーブ";
static char *_m_load = "ロード";
static char *_m_slotsel =
        "$l[10,0]魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀が\n$l[60,0]入った差込口を選択してください\n$l[110,22]メモリーカード差込口１\n$l[110,0]メモリーカード差込口２\n";
static char *_m_nowcheck =
        "チェック中です。\n魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀を\n抜き差ししないでください。\n";
static char *_m_nowformat =
        "初期化中です。\n魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀を\n抜き差ししないでください。\n";
static char *_m_nowload =
        "ロード中です。\n魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀を\n抜き差ししないでください。\n";
static char *_m_nowsave =
        "セーブ中です。\n魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀を\n抜き差ししないでください。\n";
static char *_m_errcheck =
        "魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀の\n接続チェックに失敗しました。\n";
static char *_m_errformat = "初期化に失敗しました。\n";
static char *_m_errload = "ロードに失敗しました。\n";
static char *_m_errsave = "セーブに失敗しました。\n";
static char *_m_errempty =
        "魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀が\n差さっていません。\n";
static char *_m_errfull =
        "魴鮓鮃鮑鮖鮗鮟専用メモリーカード鮨鮴鯀の\n空き容量が足りません。\n";
static char *_m_oksave = "セーブに成功しました。\n";
static char *_m_okload = "ロードに成功しました。\n";
static char *_m_slotside = "$l[120,0]$C1F0F08080メモリーカード差込口%s$C0\n";
static char *_m_noformat =
        "$l[130,-4]初期化されていません。\n$l[70,-4]初期化して新規にセーブしますか？\n$l[120,-4]（%dＫＢが必要です）\n$l[0,24]";
static char *_m_nodata =
        "$l[40,-4]リーヴェルファンタジアのデータがセーブ\n$l[40,-4]されていません。新規にセーブしますか？\n$l[120,-4]（%dＫＢが必要です）\n$l[70,-4]［%4dＫＢの空きがあります］\n";
static char *_m_append =
        "$l[80,-4]データファイルを追加しますか？\n$l[130,-4]（%dＫＢが必要です）\n$l[70,-4]［%4dＫＢの空きがあります］\n$l[0,24]";
static char *_m_overwrite =
        "$l[90,-4]存在するデータファイルです。\n$l[120,-4]上書きセーブしますか？\n$l[0,20]\n$l[0,24]";
static char *_m_loady = "$l[160,0]ロードしますか？\n$l[0,64]";
static char *_m_yesno = "$l[210,6]は　い\n$l[210,0]いいえ\n";

/*
================
_position

Fills in the filer menu's default position, size and colour where the caller left them out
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
FLR_create

Opens the memory card save and load menu below elte, starting at the slot selection screen.
Returns the new menu.
================
*/
void *FLR_create(void *elte)
{
    FLR *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        FLR_kill(ml->lut);
    }
    mt = MENU_const(sizeof(FLR));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at_slot, &mt->wv_slot, 0, 0, 480, 150, 20, 24, 640, 224, 0, 4);
    FNT_winsetup2(&mt->at_msg, &mt->wv_msg, 0, 0, 480, 120, 20, 24, 640, 224, 0, 4);
    FNT_winsetup2(&mt->at_list, &mt->wv_list, 0, 0, 600, 380, 20, 24, 640, 224, 0, 4);
    FNT_winsetup2(&mt->at_yn, &mt->wv_yn, 0, 0, 480, 192, 20, 24, 640, 224, 0, 4);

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

    mt->at_slot.ref = 1;
    mt->at_slot.f = 0x11;
    mt->wv_slot.lwait = 0;
    mt->at_msg.ref = 1;
    mt->at_msg.f = 0x11;
    mt->wv_msg.lwait = 0;
    mt->at_list.ref = 1;
    mt->at_list.f = 0x11;
    mt->wv_list.lwait = 0;
    mt->at_yn.ref = 1;
    mt->at_yn.f = 0x11;
    mt->wv_yn.lwait = 0;

    mt->m.ctrl = FLR_ctrl_slot;
    mt->m.draw = FLR_draw_slot;

    FLR_updatetext_init(mt, ml0, pWorld->font, cnf);
    ml->post[3] = 0;
    GCNF_updopt(cnf);
    return mt;
}

/*
================
FLR_close

Ends the menu at once
================
*/
void FLR_close(void *menu)
{
    FLR_kill(menu);
}

/*
================
FLR_kill

Frees the menu's text windows and removes the menu
================
*/
void FLR_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_FILER];

    FNT_relcell(&((FLR *) menu)->wv_slot);
    FNT_relcell(&((FLR *) menu)->wv_msg);
    FNT_relcell(&((FLR *) menu)->wv_list);
    FNT_relcell(&((FLR *) menu)->wv_yn);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
FLR_updatetext_init

Fills the slot selection window with the prompt to choose memory card slot 1 or 2
================
*/
void FLR_updatetext_init(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FONTATTR *ap;
    INT32 args[4];

    ap = &((FLR *) menu)->at_slot;
    FNT_relcell(&((FLR *) menu)->wv_slot);
    ap->w = 256;
    ap->h = 256;
    ap->ind = ((FLR *) menu)->at_slot.x = 320;
    ap->y = 48;
    ap->r0 = ap->g0 = ap->b0 = 200;

    FNT_printf(fonc, ap, 1, _m_slotsel, args);
}

/*
================
FLR_updatetext_msg

Fills the status message window with the selected slot heading and the progress, error or result text for the current state
================
*/
void FLR_updatetext_msg(void *menu, void *mlist, void *fonc, void *gcnf)
{
    MENULIST *ml;
    FontContainer *fp;
    FONTATTR *ap;
    INT32 args[4];

    ml = &((MENULIST *) mlist)[ML_FILER];
    fp = fonc;
    ap = &((FLR *) menu)->at_msg;
    FNT_relcell(&((FLR *) menu)->wv_msg);
    ap->ind = ((FLR *) menu)->at_msg.x = 192;
    ap->y = 48;
    ap->r0 = ap->g0 = ap->b0 = 200;

    switch (((FLR *) menu)->msgt) {
    case 0:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_nowcheck, NULL);
        break;
    case 1:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_nowformat, NULL);
        break;
    case 2:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_nowload, NULL);
        break;
    case 3:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_nowsave, NULL);
        break;
    case 4:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errcheck, args);
        break;
    case 5:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errformat, NULL);
        break;
    case 6:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errload, NULL);
        break;
    case 7:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errsave, NULL);
        break;
    case 8:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errempty, args);
        break;
    case 9:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_errfull, args);
        break;
    case 10:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_oksave, args);
        break;
    case 11:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_okload, args);
        break;
    }
}

/*
================
FLR_updatetext_list

Fills the 15-file list window and each slot's preview data from the selected memory card.
Empty slots show EMPTY with the default window colours; saved slots show the chapter month, timestamp, stats and saved window colours.
================
*/
void FLR_updatetext_list(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FontContainer *fp;
    FONTATTR *ap;
    FONTWV *wv;
    MEMCSLOT *st;
    FLRFILE *ft;
    INT32 args[8];
    int i;
    int j;

    fp = fonc;
    st = &t_memc.slot[((MENULIST *) mlist)[ML_FILER].post[2]];
    ap = &((FLR *) menu)->at_list;
    wv = &((FLR *) menu)->wv_list;
    FNT_relcell(wv);

    for (j = 0, ft = ((FLR *) menu)->file; j < 15; j++, ft++) {
        if (st->fcdx[j] < 3) {
            ft->f = 0;
            memset(ft->text, 0, sizeof(ft->text));

            ap->r0 = ap->g0 = ap->b0 = 100;
            ap->w = 256;
            ap->h = 256;
            ap->x = ((j / 5) * 200 + 49) * 16;
            ap->y = ((j % 5) * 76 + 25) * 8;
            FNT_printf(fp, ap, 1, "ＥＭＰＴＹ", args);

            for (i = 0; i < 9; i++) {
                *(UINT32 *) ft->rgba[i] = MISC_hsv24(wv->hsva[i][0], wv->hsva[i][1], wv->hsva[i][2]);
                ft->rgba[i][3] = wv->hsva[i][3] >> 5;
            }
        } else {
            char *_month[12] = {
                "test", "January", "February", "March", "April", "May",
                "June", "July", "August", "September", "October", "completed"
            };
            GAMECNF *prv = (GAMECNF *) st->fhed[j];
            int n;

            ft->f = 1;
            ft->mth = prv->month;
            ap->r0 = ap->g0 = ap->b0 = 200;
            ap->w = 192;
            ap->h = 160;
            ap->x = ((j / 5) * 200 + 2) * 16;
            ap->y = ((j % 5) * 76 + 2) * 8;
            FNT_printf(fp, ap, 1, _month[ft->mth], args);

            n = st->ftbl[j]._Modify.Year % 100;
            ft->text[0] = n / 10 + 1;
            ft->text[1] = n % 10 + 1;
            ft->text[2] = 11;
            n = st->ftbl[j]._Modify.Month;
            ft->text[3] = n / 10 + 1;
            ft->text[4] = n % 10 + 1;
            ft->text[5] = 11;
            n = st->ftbl[j]._Modify.Day;
            ft->text[6] = n / 10 + 1;
            ft->text[7] = n % 10 + 1;
            n = st->ftbl[j]._Modify.Hour;
            ft->text[8] = n / 10 + 1;
            ft->text[9] = n % 10 + 1;
            ft->text[10] = 12;
            n = st->ftbl[j]._Modify.Min;
            ft->text[11] = n / 10 + 1;
            ft->text[12] = n % 10 + 1;
            ft->text[13] = 12;
            n = st->ftbl[j]._Modify.Sec;
            ft->text[14] = n / 10 + 1;
            ft->text[15] = n % 10 + 1;

            n = prv->credit;
            if (n >= 1000) {
                ft->text[16] = (n / 1000) % 10 + 1;
            } else {
                ft->text[16] = 0;
            }
            if (n >= 100) {
                ft->text[17] = (n / 100) % 10 + 1;
            } else {
                ft->text[17] = 0;
            }
            if (n >= 10) {
                ft->text[18] = (n / 10) % 10 + 1;
            } else {
                ft->text[18] = 0;
            }
            ft->text[19] = n % 10 + 1;

            n = prv->nfairy;
            if (n >= 100) {
                ft->text[20] = (n / 100) % 10 + 1;
            } else {
                ft->text[20] = 0;
            }
            if (n >= 10) {
                ft->text[21] = (n / 10) % 10 + 1;
            } else {
                ft->text[21] = 0;
            }
            ft->text[22] = n % 10 + 1;

            n = prv->mhp;
            if (n >= 100) {
                ft->text[23] = (n / 100) % 10 + 1;
            } else {
                ft->text[23] = 0;
            }
            if (n >= 10) {
                ft->text[24] = (n / 10) % 10 + 1;
            } else {
                ft->text[24] = 0;
            }
            ft->text[25] = n % 10 + 1;

            n = prv->map;
            if (n >= 100) {
                ft->text[26] = (n / 100) % 10 + 1;
            } else {
                ft->text[26] = 0;
            }
            if (n >= 10) {
                ft->text[27] = (n / 10) % 10 + 1;
            } else {
                ft->text[27] = 0;
            }
            ft->text[28] = n % 10 + 1;

            for (i = 0; i < 9; i++) {
                *(UINT32 *) ft->rgba[i] = MISC_hsv24(prv->wcol[i][0], prv->wcol[i][1], prv->wcol[i][2]);
                ft->rgba[i][3] = prv->wcol[i][3] >> 5;
            }
        }
        *(UINT32 *) ft->rgba[9] = *(UINT32 *) ft->rgba[1];
    }
}

/*
================
FLR_updatetext_yn

Fills the confirmation window with the selected slot, the prompt for formatting, saving or loading, and the yes/no choices.
Resets the cursor to no.
================
*/
void FLR_updatetext_yn(void *menu, void *mlist, void *fonc, void *gcnf)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at_yn;
    INT32 args[4];

    FNT_relcell(&mt->wv_yn);
    ap->w = 256;
    ap->h = 256;
    ap->ind = mt->at_yn.x = 0;
    ap->y = 32;
    ap->r0 = ap->g0 = ap->b0 = 200;

    switch (mt->ynt) {
    case 0:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        args[0] = MEMC_sysfilesize() + MEMC_userfilesize();
        FNT_printf(fp, ap, 1, _m_noformat, args);
        break;
    case 1:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        args[0] = MEMC_sysfilesize() + MEMC_userfilesize();
        args[1] = MEMC_getfree(ml->post[2]);
        FNT_printf(fp, ap, 1, _m_nodata, args);
        break;
    case 2:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        args[0] = MEMC_userfilesize();
        args[1] = MEMC_getfree(ml->post[2]);
        FNT_printf(fp, ap, 1, _m_append, args);
        break;
    case 3:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_overwrite, args);
        break;
    case 4:
        args[0] = (INT32) (ml->post[2] ? "２" : "１");
        FNT_printf(fp, ap, 1, _m_slotside, args);
        FNT_printf(fp, ap, 1, _m_loady, args);
        break;
    }

    FNT_printf(fp, ap, 1, _m_yesno, args);
    mt->yn = 1;
}

/*
================
FLR_ctrl_slot

Lets the player choose memory card slot 1 or 2 and confirm to inspect the card.
Cancelling closes the menu and returns to the top menu when opened from it.
================
*/
int FLR_ctrl_slot(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int sf;

    for (i = 0, sf = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (ml->ctrl) {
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
            pd |= PAD_trig_repeat(Pad0,
                    SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft | SCE_PADL2 | SCE_PADR2 | SCE_PADL1 | SCE_PADR1);
        }
        Pad0->trigger &= 0x0600;

        if (pd & SCE_PADLdown) {
            if (ml->post[2] == 0) {
                ml->post[2] = 1;
                sf = 1;
            }
        } else if (pd & SCE_PADLup) {
            if (ml->post[2] != 0) {
                ml->post[2] = 0;
                sf = 1;
            }
        }

        if (sf) {
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }
        if (pd & SCE_PADRright) {
            mt->m.ctrl = FLR_ctrl_s2f;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 0;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x100, 0, 256, 0);
        } else if (pd & SCE_PADRdown) {
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
            ml->cmd = MLC_CLOSE;
            ml0[ML_FILER].ctrl = 0;
            if (!ml->post[0]) {
                ml0[ML_HAPBAR].cmd = MLC_SHOW;
                ml0[ML_R12BAR_R1].cmd = MLC_SHOW;
                ml0[ML_R12BAR_R2].cmd = MLC_SHOW;
                ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
                ml0[ML_STATWIN].cmd = MLC_SHOW;
                ml0[ML_TOPMENU].cmd = MLC_SHOW;
                ml0[ML_TOPMENU].ctrl = 1;
            }
        }

        mt->wv_slot.time += tick;
    }

    return 0;
}

/*
================
FLR_ctrl_s2f

Waits for the memory card driver to finish and starts reading the file list from the selected slot
================
*/
int FLR_ctrl_s2f(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_fileinfo(ml->post[2]);
        mt->m.ctrl = FLR_ctrl_s2f_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_s2f_sync

Waits for the card inspection to finish, then opens the 15-file list if a PS2 memory card is present or shows the no-card error message
================
*/
int FLR_ctrl_s2f_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (MEMC_gettype(ml->post[2]) == 2) {
            mt->m.ctrl = FLR_ctrl_list;
            mt->m.draw = FLR_draw_list;
            FLR_updatetext_list(mt, ml0, pWorld->font, cnf);
        } else {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 8;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        }
    }

    return 0;
}

/*
================
FLR_ctrl_s2f_error

Waits for the player to press circle to dismiss a memory card error message and return to slot selection
================
*/
int FLR_ctrl_s2f_error(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (ml->ctrl) {
        if (Pad0->trigger & SCE_PADRright) {
            Pad0->trigger &= ~SCE_PADRright;
            mt->m.ctrl = FLR_ctrl_slot;
            mt->m.draw = FLR_draw_slot;
            mt->wv_msg.f &= ~0x10;
        }
    }

    return 0;
}

/*
================
FLR_ctrl_s2f_ok

Waits for the player to press circle after a save or load succeeds.
After saving it refreshes the card; after loading it closes the menu and, when opened from the top menu, queues the warp to the saved map.
================
*/
int FLR_ctrl_s2f_ok(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (ml->ctrl) {
        if (Pad0->trigger & SCE_PADRright) {
            Pad0->trigger &= ~SCE_PADRright;
            mt->wv_msg.f &= ~0x10;
            if (ml->post[1]) {
                mt->m.ctrl = FLR_ctrl_s2f;
                mt->m.draw = FLR_draw_msg;
                mt->msgt = 0;
                FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            } else {
                GCNF_updopt(cnf);
                ml->cmd = MLC_CLOSE;
                ml0[ML_FILER].ctrl = 0;
                if (!ml->post[0]) {
                    next_map = cnf->area;
                    V3D_SET(&warp_pos, cnf->x, cnf->z, cnf->y);
                    warp_dir = cnf->dir;
                    // BUG: ml stands where ml0 belongs, so entries 30 to 32 get the command and not the bars, 1 to 3
                    ml[1].cmd = MLC_CREATE;
                    ml[2].cmd = MLC_CREATE;
                    ml[3].cmd = MLC_CREATE;
                    ml0[ML_GOLDCRNS].cmd = MLC_CLOSE;
                    ml0[ML_STATWIN].cmd = MLC_CLOSE;
                    ml0[ML_TOPMENU].cmd = MLC_CLOSE;
                    ml0[0].ctrl = 1;
                    lock_player = FALSE;
                }
            }
        }
    }

    return 0;
}

/*
================
FLR_ctrl_list

Lets the player browse the 15 save slots, return to slot selection, or choose a slot to open the confirmation prompt.
Returns to an error screen if the card connection check fails.
================
*/
int FLR_ctrl_list(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_check(ml->post[2]);
    }
    if (st->chk < 2) {
        mt->m.ctrl = FLR_ctrl_s2f_error;
        mt->m.draw = FLR_draw_msg;
        mt->msgt = 4;
        mt->wv_msg.f |= 0x10;
        FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
        SND_sfxplay2d_inst(0x103, 0, 256, 0);
    } else if (ml->ctrl) {
        int pd = Pad0->trigger;
        int sf = 0;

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
        Pad0->trigger &= 0x0600;

        if (pd & SCE_PADLdown) {
            mt->fcy = (mt->fcy + 1) % 5;
            sf = 1;
        }
        if (pd & SCE_PADLup) {
            mt->fcy = (mt->fcy + 4) % 5;
            sf = 1;
        }
        if (pd & SCE_PADLleft) {
            mt->fcx = (mt->fcx + 2) % 3;
            sf = 1;
        }
        if (pd & SCE_PADLright) {
            mt->fcx = (mt->fcx + 1) % 3;
            sf = 1;
        }
        if (sf) {
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if (pd & SCE_PADRdown) {
            mt->m.ctrl = FLR_ctrl_slot;
            mt->m.draw = FLR_draw_slot;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            if (ml->post[1] || st->fcdx[mt->fcx * 5 + mt->fcy] >= 3) {
                mt->m.ctrl = FLR_ctrl_rusure;
                mt->m.draw = FLR_draw_yn;
                SND_sfxplay2d_inst(0x100, 0, 256, 0);

                if (!ml->post[1]) {
                    mt->ynt = 4;
                } else if (st->fcdx[mt->fcx * 5 + mt->fcy] >= 3) {
                    mt->ynt = 3;
                } else if (st->fdir >= 2) {
                    mt->ynt = 2;
                } else if (st->form) {
                    mt->ynt = 1;
                } else {
                    mt->ynt = 0;
                }

                FLR_updatetext_yn(mt, ml0, pWorld->font, cnf);
            } else {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            }
        }

        mt->wv_list.time += tick;
    }

    return 0;
}

/*
================
FLR_ctrl_rusure

Handles the yes/no confirmation prompt for loading, saving or formatting a slot.
Choosing no or cancel returns to the file list; choosing yes checks free space when needed and starts the card operation.
================
*/
int FLR_ctrl_rusure(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;
    int sf;

    for (i = 0, sf = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (ml->ctrl) {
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
            pd |= PAD_trig_repeat(Pad0,
                    SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft | SCE_PADL2 | SCE_PADR2 | SCE_PADL1 | SCE_PADR1);
        }
        Pad0->trigger &= 0x0600;

        if (pd & SCE_PADLdown) {
            if (mt->yn == 0) {
                mt->yn = 1;
                sf = 1;
            }
        } else if (pd & SCE_PADLup) {
            if (mt->yn != 0) {
                mt->yn = 0;
                sf = 1;
            }
        }

        if (sf) {
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if ((pd & SCE_PADRdown) || ((pd & SCE_PADRright) && mt->yn)) {
            mt->m.ctrl = FLR_ctrl_list;
            mt->m.draw = FLR_draw_list;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            if (!ml->post[1]) {
                mt->m.ctrl = FLR_ctrl_read;
                mt->m.draw = FLR_draw_msg;
                mt->msgt = 2;
                FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            } else if (st->fcdx[mt->fcx * 5 + mt->fcy] >= 3) {
                mt->m.ctrl = FLR_ctrl_unlock;
                mt->m.draw = FLR_draw_msg;
                mt->msgt = 3;
                FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            } else if (st->fdir >= 2) {
                if (MEMC_userfilesize() > MEMC_getfree(ml->post[2])) {
                    mt->m.ctrl = FLR_ctrl_s2f_error;
                    mt->m.draw = FLR_draw_msg;
                    mt->msgt = 9;
                    mt->wv_msg.f |= 0x10;
                    FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
                    SND_sfxplay2d_inst(0x103, 0, 256, 0);
                } else {
                    mt->m.ctrl = FLR_ctrl_unlock;
                    mt->m.draw = FLR_draw_msg;
                    mt->msgt = 3;
                    FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
                }
            } else if (st->form) {
                if (MEMC_sysfilesize() + MEMC_userfilesize() > MEMC_getfree(ml->post[2])) {
                    mt->m.ctrl = FLR_ctrl_s2f_error;
                    mt->m.draw = FLR_draw_msg;
                    mt->msgt = 9;
                    mt->wv_msg.f |= 0x10;
                    FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
                    SND_sfxplay2d_inst(0x103, 0, 256, 0);
                } else {
                    mt->m.ctrl = FLR_ctrl_newdir;
                    mt->m.draw = FLR_draw_msg;
                    mt->msgt = 3;
                    FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
                }
            } else {
                mt->m.ctrl = FLR_ctrl_format;
                mt->m.draw = FLR_draw_msg;
                mt->msgt = 1;
                FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            }

            SND_sfxplay2d_inst(0x100, 0, 256, 0);
        }

        mt->wv_yn.time += tick;
    }

    return 0;
}

/*
================
FLR_ctrl_format

Waits for the memory card driver to finish and starts formatting the selected memory card
================
*/
int FLR_ctrl_format(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_format(ml->post[2]);
        mt->m.ctrl = FLR_ctrl_format_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_format_sync

Waits for formatting to finish, then starts creating the save directory with the saving message or shows the format error message
================
*/
int FLR_ctrl_format_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 5;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_newdir;
            mt->msgt = 3;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
        }
    }

    return 0;
}

/*
================
FLR_ctrl_newdir

Waits for the memory card driver to finish and starts creating the game's save directory on the selected card
================
*/
int FLR_ctrl_newdir(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_newdir(ml->post[2]);
        mt->m.ctrl = FLR_ctrl_newdir_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_newdir_sync

Waits for directory creation to finish, then proceeds to unlock the chosen save file or shows the save error message on failure
================
*/
int FLR_ctrl_newdir_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 7;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_unlock;
        }
    }

    return 0;
}

/*
================
FLR_ctrl_unlock

Waits for the memory card driver to finish and starts unlocking the chosen save file on the selected card
================
*/
int FLR_ctrl_unlock(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_unlock(ml->post[2], mt->fcx * 5 + mt->fcy);
        mt->m.ctrl = FLR_ctrl_unlock_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_unlock_sync

Waits for file unlocking to finish, then proceeds to write the save data or shows the save error message on failure
================
*/
int FLR_ctrl_unlock_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 7;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_write;
        }
    }

    return 0;
}

/*
================
FLR_ctrl_write

Waits for the memory card driver to finish and starts writing the current game configuration to the chosen save file
================
*/
int FLR_ctrl_write(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_write(ml->post[2], mt->fcx * 5 + mt->fcy, cnf, sizeof(GAMECNF));
        mt->m.ctrl = FLR_ctrl_write_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_write_sync

Waits for writing to finish, then proceeds to lock the chosen save file or shows the save error message on failure
================
*/
int FLR_ctrl_write_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 7;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_lock;
        }
    }

    return 0;
}

/*
================
FLR_ctrl_lock

Waits for the memory card driver to finish and starts locking the chosen save file on the selected card
================
*/
int FLR_ctrl_lock(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_lock(ml->post[2], mt->fcx * 5 + mt->fcy);
        mt->m.ctrl = FLR_ctrl_lock_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_lock_sync

Waits for file locking to finish after a save.
Refreshes the file list and shows the save complete message on success, or shows the save error message on failure.
================
*/
int FLR_ctrl_lock_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 7;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_s2f_ok;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 10;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            FLR_updatetext_list(mt, ml0, pWorld->font, cnf);
            ml->post[3] = 1;
            SND_sfxplay2d_inst(0x110, 0, 256, 0);
        }
    }

    return 0;
}

/*
================
FLR_ctrl_read

Waits for the memory card driver to finish and starts reading the chosen save file into the load buffer
================
*/
int FLR_ctrl_read(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        MEMC_read(ml->post[2], mt->fcx * 5 + mt->fcy, &mt->load, sizeof(GAMECNF));
        mt->m.ctrl = FLR_ctrl_read_sync;
    }

    return 0;
}

/*
================
FLR_ctrl_read_sync

Waits for reading to finish, then copies the loaded save data into the game configuration.
Shows the load complete message on success, or shows the load error message on failure.
================
*/
int FLR_ctrl_read_sync(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_FILER];
    GAMECNF *cnf = pWorld->cnf;
    MEMCSLOT *st = &t_memc.slot[ml->post[2]];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 2, MLF_ALL);
    }
    ml->f = 0;

    if (MEMC_sync() == 0) {
        if (st->res) {
            mt->m.ctrl = FLR_ctrl_s2f_error;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 6;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x103, 0, 256, 0);
        } else {
            mt->m.ctrl = FLR_ctrl_s2f_ok;
            mt->m.draw = FLR_draw_msg;
            mt->msgt = 11;
            mt->wv_msg.f |= 0x10;
            FLR_updatetext_msg(mt, ml0, pWorld->font, cnf);
            ml->post[3] = 1;
            memcpy(cnf, &mt->load, sizeof(GAMECNF));
            SND_sfxplay2d_inst(0x110, 0, 256, 0);
        }
    }

    return 0;
}

/*
================
FLR_draw_slot

Draws the memory card slot selection window and its cursor unless the menu is fully transparent
================
*/
int FLR_draw_slot(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_FILER];
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv_slot.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        FNT_updwinvtx(fp, &mt->wv_slot);
    }
    FNT_updcurvtx(fp, &mt->wv_slot, (ml->post[2] * (28 * 8) + 84 * 8) << 16, ((24 * 8) << 16) | (480 * 16));

    GRBAT_reset();
    GRBAT_set_bgn();
    FNT_stdback_prims(fp, &mt->wv_slot);
    FNT_stdcursor_prims(fp, &mt->wv_slot);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv_slot, &mt->at_slot);
    return 0;
}

/*
================
FLR_draw_msg

Draws the memory card status or error message window unless the menu is fully transparent
================
*/
int FLR_draw_msg(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv_msg.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        FNT_updwinvtx(fp, &mt->wv_msg);
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    FNT_stdback_prims(fp, &mt->wv_msg);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv_msg, &mt->at_msg);
    return 0;
}

static UINT8 _letc[] = { 0, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 51 };

static INT16 _letx[] = {
    592, 736, 880, 1024, 1168, 1312, 1456, 1600, 1872, 2016, 2160, 2304, 2448, 2592, 2736, 2880, 848, 992, 1136,
    1280, 2112, 2256, 2400, 608, 752, 896, 1728, 1872, 2016
};

static INT16 _lety[] = {
    448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 448, 320, 320, 320, 320, 320, 320,
    320, 192, 192, 192, 192, 192, 192
};

/*
================
FLR_draw_list

Draws the 15-file save list with each slot's background, stat icons, digits, cursor and text unless the menu is fully transparent
================
*/
int FLR_draw_list(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    MENUROOT *root;
    FontContainer *fp;
    int alp;
    int i;
    int j;
    int k;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    fp = pWorld->font;
    mt->wv_list.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        int x;
        int y;
        int l;
        int gvp = 1110;
        int cvp = 1200;
        int hvp = 1320;
        int avp = 1410;
        FLRFILE *ft;

        x = -300 * 16;
        for (k = 0, j = 0, ft = mt->file; j < 3; j++, x += 200 * 16) {
            y = -190 * 8;
            for (i = 0; i < 5;
                    i++, k++, ft++, y += 76 * 8, gvp += 6, cvp += 8, hvp += 6, avp += 6) {
                int lvp = k * 64 + 150;

                TXS_updvtx9(&mt->v[k * 10], &mt->m.nf, x, y, 198 * 16, 74 * 8);
                if (ft->f) {
                    TXS_updvtx(&mt->v[gvp], &mt->m.nf, MENU_TEXTURE(root, 53), x + 90 * 16, y + 39 * 8);
                    TXS_updvtx(&mt->v[cvp], &mt->m.nf, MENU_TEXTURE(root, 54), x + 160 * 16, y + 40 * 8);
                    TXS_updvtx(&mt->v[hvp], &mt->m.nf, MENU_TEXTURE(root, 29), x + 10 * 16, y + 24 * 8);
                    TXS_updvtx(&mt->v[avp], &mt->m.nf, MENU_TEXTURE(root, 30), x + 80 * 16, y + 24 * 8);
                    for (l = 0; l < 29; l++, lvp += 2) {
                        if (ft->text[l]) {
                            TXS_updvtx(&mt->v[lvp], &mt->m.nf, MENU_TEXTURE(root, _letc[ft->text[l]] + 1),
                                    x + _letx[l], y + _lety[l]);
                        }
                    }
                }
            }
        }
    }

    FNT_updcurvtx(fp, &mt->wv_list, (((mt->fcx * 200) << 4) & 0xFFFF) | (((mt->fcy * 76) << 3) << 16),
            ((74 * 8) << 16) | (198 * 16));

    {
        int l;
        UINT32 rgba = FLD_RGBA(mt->m.nf);
        FLRFILE *ft;
        int gvp;
        int cvp;
        int hvp;
        int avp;

        GRBAT_reset();
        GRBAT_set_bgn();
        for (k = 0, j = 0; j < 3; j++) {
            for (i = 0; i < 5; i++, k++) {
                GRBAT_set_ga(&mt->v[k * 10], GRB_FAN9, mt->file[k].rgba, alp);
            }
        }
        FNT_stdcursor_prims(fp, &mt->wv_list);

        gvp = 1110;
        cvp = 1200;
        hvp = 1320;
        avp = 1410;
        for (k = 0, j = 0, ft = mt->file; j < 3; j++) {
            for (i = 0; i < 5;
                    i++, k++, ft++, gvp += 6, cvp += 8, hvp += 6, avp += 6) {
                int lvp = k * 64 + 150;

                if (ft->f) {
                    GRBAT_set_txs(&mt->v[gvp], MENU_TEXTURE(root, 53), rgba);
                    GRBAT_set_txs(&mt->v[cvp], MENU_TEXTURE(root, 54), rgba);
                    GRBAT_set_txs(&mt->v[hvp], MENU_TEXTURE(root, 29), rgba);
                    GRBAT_set_txs(&mt->v[avp], MENU_TEXTURE(root, 30), rgba);
                    for (l = 0; l < 29; l++, lvp += 2) {
                        if (ft->text[l]) {
                            GRBAT_set_txs(&mt->v[lvp], MENU_TEXTURE(root, _letc[ft->text[l]] + 1), rgba);
                        }
                    }
                }
            }
        }
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv_list, &mt->at_list);
    return 0;
}

/*
================
FLR_draw_yn

Draws the yes/no confirmation window and its cursor unless the menu is fully transparent
================
*/
int FLR_draw_yn(void *menu, void *mlist, int tick)
{
    FLR *mt = menu;
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv_yn.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        FNT_updwinvtx(fp, &mt->wv_yn);
    }
    FNT_updcurvtx(fp, &mt->wv_yn, (mt->yn * (28 * 8) + 132 * 8) << 16, ((24 * 8) << 16) | (480 * 16));

    GRBAT_reset();
    GRBAT_set_bgn();
    FNT_stdback_prims(fp, &mt->wv_yn);
    FNT_stdcursor_prims(fp, &mt->wv_yn);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv_yn, &mt->at_yn);
    return 0;
}

/*
================
FLR_dispat

Handles commands in the filer menu's entry
================
*/
void FLR_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    FLR *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = FLR_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            FLR_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            FLR_kill(mt);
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
            ml->ut = FLR_create(root);
        }
        break;
    }
}
