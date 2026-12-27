// nameent.c -- the name-entry menu for the nine miracle fairies

#include "common.h"

static void _position(MENULIST *ml);
static UINT8 *_letpage[3] = {
    "アイウエオマミムメモガギグゲゴンカキクケコヤ　ユ　ヨザジズゼゾヴサシスセソ\ラリルレロダヂヅデドヵタチツテトワヰ　ヱヲバビブベボヶナニヌネノァィゥェォパピプペポ゛ハヒフヘホャュョッヮゝゞ・ー～゜",
    "あいうえおまみむめもがぎぐげごんかきくけこや　ゆ　よざじずぜぞ　さしすせそらりるれろだぢづでど　たちつてとわゐ　ゑをばびぶべぼ　なにぬねのぁぃぅぇぉぱぴぷぺぽ゛はひふへほゃゅょっゎゝゞ・ー～゜",
    "ＡＢＣＤＥＦＧＨＩＪＫＬＭ？！…ＮＯＰＱＲＳＴＵＶＷＸＹＺ＆＠％ａｂｃｄｅｆｇｈｉｊｋｌｍ＃＊※ｎｏｐｑｒｓｔｕｖｗｘｙｚ♂♀☆０１２３４５６７８９＋－×÷＝∞ⅠⅡⅢⅣⅤⅥⅦⅧⅨ\Ⅹ○◎□◇△▽"
};

/*
================
_position

Fills in the default position, size and colour where the menu entry leaves them unset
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
NENT_create

Opens the name-entry menu below elte, showing the character grid, the current name and the button guide.
All nine miracle-fairy names are padded to eight full-width characters while editing. Returns the new menu.
================
*/
void *NENT_create(void *elte)
{
    NENT *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_NAMEENT];
    MFNAME *nt;
    int i;
    int n;

    if (ml->lut) {
        NENT_kill(ml->lut);
    }
    mt = MENU_const(sizeof(NENT));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at0, &mt->wv0, 0, 0, 384, 168, 20, 24, 640, 224, 4, 4);
    FNT_winsetup(&mt->at1, &mt->wv1, 0, 0, 8, 1, 30, 36, 640, 224, 0, 0);
    FNT_winsetup(&mt->at2, &mt->wv2, 0, 0, 24, 3, 20, 24, 640, 224, 0, 0);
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

    mt->at0.ref = 1;
    mt->at0.w = 256;
    mt->at0.h = 256;
    mt->at0.f = 0x11;
    mt->at0.sx = 1;
    mt->at0.sy = 1;
    mt->wv0.lwait = 0;

    mt->at1.ref = 1;
    mt->at1.w = 384;
    mt->at1.h = 384;
    mt->at1.f = 0x11;
    mt->at1.sx = 1;
    mt->at1.sy = 1;
    mt->wv1.lwait = 0;

    mt->at2.ref = 1;
    mt->at2.w = 192;
    mt->at2.h = 192;
    mt->at2.f = 0x11;
    mt->at2.sx = 1;
    mt->at2.sy = 1;
    mt->wv2.lwait = 0;

    mt->m.ctrl = NENT_ctrl;
    mt->m.draw = NENT_draw;

    mt->ncx = 0;
    mt->lcx = 0;
    mt->lcy = 0;

    for (i = 0, nt = pWorld->cnf->mfname; i < 9; i++, nt++) {
        n = nt->len;
        for (; n < 8; n++) {
            ((UINT16 *) nt->s)[n] = 0x4081;
        }
        nt->len = 8;
    }

    NENT_updatetext(mt, ml0, pWorld->font, pWorld->cnf);
    return mt;
}

/*
================
NENT_close

Strips trailing full-width spaces from all nine miracle-fairy names and starts fading the menu out
================
*/
void NENT_close(void *menu)
{
    NENT *mt = menu;
    MFNAME *nt;
    int i;
    int n;

    for (i = 0, nt = pWorld->cnf->mfname; i < 9; i++, nt++) {
        for (n = 8; n; n--) {
            if (((UINT16 *) nt->s)[n - 1] != 0x4081) {
                break;
            }
        }
        nt->s[n * 2] = 0;
        nt->len = n;
    }
    mt->m.ctrl = NENT_ctrl_close;
}

/*
================
NENT_kill

Releases the menu's text cells and removes the menu immediately
================
*/
void NENT_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_NAMEENT];

    FNT_relcell(&((NENT *) menu)->wv0);
    FNT_relcell(&((NENT *) menu)->wv1);
    FNT_relcell(&((NENT *) menu)->wv2);

    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
NENT_updatetext

Rebuilds the three text windows: the current character page, the edited name chosen by post[0] and the button guide
================
*/
void NENT_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    NENT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_NAMEENT];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at0;
    GAMECNF *cnf = gcnf;
    UINT8 *lp;
    int i;
    int ku;

    ku = mt->pg;
    lp = _letpage[ku];

    FNT_relcell(&mt->wv0);
    for (i = 0; i < 96; i++) {
        ap->x = (i & 0xF) * 384;
        ap->y = (i >> 4) * 224;
        FNT_ch(fp, ap, 1, STR_sjis2ktn(lp[i * 2 + 1] | (lp[i * 2] << 8)));
    }

    ap = &mt->at1;
    FNT_relcell(&mt->wv1);
    ap->x = 0;
    ap->y = 0;
    FNT_str(fp, ap, 1, cnf->mfname[ml->post[0]].s);

    ap = &mt->at2;
    FNT_relcell(&mt->wv2);
    ap->x = 0;
    ap->y = 0;
    FNT_printf(fp, ap, 1, "鰈鰒鰊鰄鰮鯔鯡鰺鯲＝文字カーソ\ル移動\n", NULL);
    FNT_printf(fp, ap, 1, "○ボタン＝書込　×ボタン＝取消　Ｌ２,Ｒ２ボタン＝文字ページ\n", NULL);
    FNT_printf(fp, ap, 1, "Ｌ１,Ｒ１ボタン＝名前カーソ\ル移動　鯊鮹鯆鯏ボタン＝決定\n", NULL);
}

/*
================
NENT_ctrl

Moves the menu towards its entry's target position and colour, and handles controller input while the menu has control.
Lets the player pick characters, switch pages, delete and confirm a non-empty name with Start. Always returns 0.
================
*/
int NENT_ctrl(void *menu, void *mlist, int tick)
{
    NENT *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_NAMEENT];
    GAMECNF *cnf = pWorld->cnf;
    UINT8 *name = cnf->mfname[ml->post[0]].s;
    int i;
    int sf;

    for (i = 0, sf = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 5, MLF_ALL);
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
                    SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft | SCE_PADR1 | SCE_PADL1 | SCE_PADR2 | SCE_PADL2);
        }
        Pad0->trigger &= 0x0600;

        FNT_updatewin(pWorld->font, &mt->wv0, &mt->at0, tick);
        FNT_updatewin(pWorld->font, &mt->wv1, &mt->at1, tick);

        if (pd & SCE_PADLdown) {
            mt->lcy = (mt->lcy + 1) % 6;
            sf = 1;
        } else if (pd & SCE_PADLup) {
            mt->lcy = (mt->lcy + 5) % 6;
            sf = 1;
        }
        if (pd & SCE_PADLright) {
            mt->lcx = (mt->lcx + 1) & 0xF;
            sf = 1;
        } else if (pd & SCE_PADLleft) {
            mt->lcx = (mt->lcx + 15) & 0xF;
            sf = 1;
        }
        if (pd & SCE_PADR1) {
            mt->ncx = (mt->ncx + 1) & 7;
            sf = 1;
        } else if (pd & SCE_PADL1) {
            mt->ncx = (mt->ncx + 7) & 7;
            sf = 1;
        }
        if (pd & SCE_PADR2) {
            mt->pg = (mt->pg + 1) % 3;
            sf = 1;
            NENT_updatetext(mt, ml0, pWorld->font, cnf);
        } else if (pd & SCE_PADL2) {
            mt->pg = (mt->pg + 2) % 3;
            sf = 1;
            NENT_updatetext(mt, ml0, pWorld->font, cnf);
        }

        if (sf) {
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }
        if (pd & SCE_PADRright) {
            int n = mt->ncx * 2;
            int m = (mt->lcy << 4) + mt->lcx;
            int ku = mt->pg;
            UINT8 *lp = _letpage[ku];

            name[n] = *(lp += m * 2);
            name[n + 1] = lp[1];
            NENT_updatetext(mt, ml0, pWorld->font, cnf);
            mt->ncx = (mt->ncx + 1) & 7;
            SND_sfxplay2d_inst(0x100, 0, 256, 0);
        } else if (pd & SCE_PADRdown) {
            int n;

            mt->ncx = (mt->ncx + 7) & 7;
            n = mt->ncx * 2;
            name[n] = 0x81;
            name[n + 1] = 0x40;
            NENT_updatetext(mt, ml0, pWorld->font, cnf);
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADstart) {
            int n;

            for (n = 8; n; n--) {
                if (((UINT16 *) name)[n - 1] != 0x4081) {
                    break;
                }
            }
            if (!n) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            } else {
                ml->ctrl = 0;
                SND_sfxplay2d_inst(0x101, 0, 256, 0);
            }
        }
    }
    return 0;
}

/*
================
NENT_ctrl_close

Fades the name-entry menu out and removes it once transparent. Returns 1 when closed, 0 while still visible.
================
*/
int NENT_ctrl_close(void *menu, void *mlist, int tick)
{
    NENT *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_NAMEENT];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_X | MLF_Y | MLF_Z | MLF_W | MLF_H | MLF_R | MLF_G | MLF_B);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        NENT_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
NENT_draw

Draws the character grid, the name field, the button guide and both selection cursors unless fully transparent.
Always returns 0.
================
*/
int NENT_draw(void *menu, void *mlist, int tick)
{
    NENT *mt = menu;
    FontContainer *fp;

    if (!mt->m.nf.a) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv0.nf = mt->m.nf;
    mt->wv1.nf = mt->m.nf;
    mt->wv2.nf = mt->m.nf;
    mt->wv1.nf.y -= 976;
    mt->wv2.nf.y += 1152;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        FNT_updwinvtx(fp, &mt->wv0);
        FNT_updwinvtx(fp, &mt->wv1);
        FNT_updwinvtx(fp, &mt->wv2);
    }

    FNT_updcurvtx(fp, &mt->wv0, ((mt->lcx * 384) & 0xFFFF) | (((mt->lcy * 224) & 0xFFFF) << 16), (192 << 16) | 320);
    FNT_updcurvtx(fp, &mt->wv1, (mt->ncx * 480) & 0xFFFF, (288 << 16) | 480);

    GRBAT_reset();
    GRBAT_set_bgn();
    FNT_stdback_prims(fp, &mt->wv0);
    FNT_stdback_prims(fp, &mt->wv1);
    FNT_stdback_prims(fp, &mt->wv2);
    FNT_stdcursor_prims(fp, &mt->wv0);
    FNT_stdcursor_prims(fp, &mt->wv1);
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv0, &mt->at0);
    FNT_renderwin(fp, &mt->wv1, &mt->at1);
    FNT_renderwin(fp, &mt->wv2, &mt->at2);
    return 0;
}

/*
================
NENT_dispat

Handles commands in the name-entry menu's entry. Showing an open menu again
also refreshes its text windows.
================
*/
void NENT_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    NENT *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = NENT_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            NENT_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            NENT_kill(mt);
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
            NENT_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = NENT_create(root);
        }
        break;
    }
}
