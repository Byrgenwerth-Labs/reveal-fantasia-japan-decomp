// optional.c -- the options menu for vibration, sound, text speed and window colour

#include "common.h"

static void _getwcol(OPTNL *mt);
static void _position(MENULIST *ml);
static UINT8 *_onoff[] = { "OFF", "O N" };
static UINT8 *_yesno[] = { "N O", "YES" };
static UINT8 *_sndch[] = { "ステレオ", "モノラル" };
static UINT8 *_wcpos[] = {
    "　全体", "　中央", "　上中", "　右上", "　右中", "　右下", "　下中", "　左下",
    "　左中", "　左上", "　上辺", "中央横", "　下辺", "上下辺", "　左辺", "中央縦",
    "　右辺", "左右辺", "　周囲"
};
static UINT16 _wcpf[] = { 511, 1, 2, 4, 8, 16, 32, 64, 128, 256, 262, 137, 112, 374, 448, 35, 28, 476, 510 };
static UINT8 *_optrem[] = {
    "ＯＮにするとコントローラの振動機能\を有効にします",
    "ＯＮにすると方向キーを押す強さでメニューカーソ\ルの移動速度が変わります\n（鯱鯰鰕鰔鰉鰓２が必要です）",
    "ステレオにするとサウンドを左右別に出力します",
    "ステレオ時、左右の音量を調節します", "ＢＧＭの音量を調節します",
    "効果音の音量を調節します", "ボイスの音量を調節します",
    "会話時の文字表\示スピードを変更します",
    "詳細設定にすると細かいカスタマイズができます",
    "色相，彩度，明度，濃度を変更するポイントを選択します",
    "色合いを変化させます", "大きくするほど色みが強くなります",
    "大きくするほど白に近づきます", "大きくするほど透明感がなくなります"
};
static UINT16 _wcback[9][4] = {
    { 0, 0, 1500, 1500 },
    { 0, 0, 500, 2000 },
    { 0, 0, 0, 2500 },
    { 0, 0, 700, 2000 },
    { 0, 0, 0, 2500 },
    { 0, 0, 500, 2000 },
    { 0, 0, 0, 2500 },
    { 0, 0, 700, 2000 },
    { 0, 0, 0, 2500 }
};
static UINT8 *_wcez[] = {
    "詳細設定", "　　標準", "　透明黒", "　真っ黒", "　ほたる", "地平線？", "カラフル"
};
static UINT16 _wcpg[][9][4] = {
    {
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 },
        { 2665, 2200, 1461, 2440 }
    },
    {
        { 0, 0, 1000, 2000 },
        { 0, 0, 600, 2300 },
        { 0, 0, 0, 2700 },
        { 0, 0, 600, 2300 },
        { 0, 0, 0, 2700 },
        { 0, 0, 600, 2300 },
        { 0, 0, 0, 2700 },
        { 0, 0, 600, 2300 },
        { 0, 0, 0, 2700 }
    },
    {
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 },
        { 0, 0, 0, 4095 }
    },
    {
        { 736, 2288, 1720, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 },
        { 816, 2288, 1350, 2300 }
    },
    {
        { 2048, 500, 2000, 2700 },
        { 3072, 800, 1400, 3200 },
        { 2560, 1000, 1000, 3600 },
        { 2048, 800, 1400, 3000 },
        { 1536, 1000, 1000, 3600 },
        { 1024, 800, 1400, 3200 },
        { 1536, 1000, 1000, 3600 },
        { 2048, 800, 1400, 3000 },
        { 2560, 1000, 1000, 3600 }
    },
    {
        { 0, 0, 2240, 2700 },
        { 2560, 1280, 1380, 2700 },
        { 2048, 1280, 1380, 2700 },
        { 1536, 1280, 1380, 2700 },
        { 1024, 1280, 1380, 2700 },
        { 512, 1280, 1380, 2700 },
        { 0, 1280, 1380, 2700 },
        { 3584, 1280, 1380, 2700 },
        { 3072, 1280, 1380, 2700 }
    }
};

/*
================
_getwcol

Averages the colour and opacity of the selected window control points into the menu's sliders
================
*/
static void _getwcol(OPTNL *mt)
{
    int n;
    UINT32 f;
    int h;
    int s;
    int v;
    int a;
    int i;
    int j;
    int k;

    n = mt->wcc;
    f = _wcpf[n];

    for (h = s = v = a = 0, k = 0, i = 0, j = 1; i < 9; i++, j <<= 1) {
        if (f & j) {
            h += mt->wcol[i][0];
            s += mt->wcol[i][1];
            v += mt->wcol[i][2];
            a += mt->wcol[i][3];
            k++;
        }
    }

    if (k) {
        h /= k;
        s /= k;
        v /= k;
        a /= k;
    }
    mt->wch = h >> 4;
    mt->wcs = s >> 4;
    mt->wcv = v >> 4;
    mt->wca = a >> 4;
}

/*
================
_changewcol

Applies the current colour preset or the edited slider (reg 0..3 for hue, saturation, value, opacity) to the preview window
================
*/
void _changewcol(OPTNL *mt, int reg)
{
    int z;
    int f;
    int i;
    int j;

    z = mt->wcz - 1;
    f = _wcpf[mt->wcc];

    if (z < 0) {
        for (i = 0, j = 1; i < 9; i++, j <<= 1) {
            if (j & f) {
                switch (reg) {
                case 0:
                    mt->wcol[i][0] = mt->wch << 4;
                    break;
                case 1:
                    mt->wcol[i][1] = mt->wcs << 4;
                    break;
                case 2:
                    mt->wcol[i][2] = mt->wcv << 4;
                    break;
                case 3:
                    mt->wcol[i][3] = mt->wca << 4;
                    break;
                }
            }
        }
        memcpy(mt->wv1.hsva, mt->wcol, sizeof(mt->wcol));
    } else {
        memcpy(mt->wv1.hsva, _wcpg[z], sizeof(mt->wv1.hsva));
    }
    FNT_updwincol(&mt->wv1);
}

/*
================
_position

Fills in the options menu's default position, size and colour where the caller left them out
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
OPTNL_create

Replaces any open options menu under elte, loads the current settings from the game configuration and sets up its two windows.
Returns the new menu.
================
*/
void *OPTNL_create(void *elte)
{
    OPTNL *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_OPTIONAL];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        OPTNL_kill(ml->lut);
    }
    mt = MENU_const(sizeof(OPTNL));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at0, &mt->wv0, 0, 0, 600, 300, 20, 24, 640, 224, 0, 4);
    FNT_winsetup2(&mt->at1, &mt->wv1, 0, 0, 600, 80, 20, 24, 640, 224, 0, 4);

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
    memcpy(mt->wv0.hsva, _wcback, sizeof(_wcback));
    FNT_updwincol(&mt->wv0);

    mt->at1.ref = 1;
    mt->at1.w = 256;
    mt->at1.h = 256;
    mt->at1.f = 0x11;
    mt->at1.sx = 1;
    mt->at0.sy = 1;    // BUG: at0 instead of at1

    mt->m.ctrl = OPTNL_ctrl;
    mt->m.draw = OPTNL_draw;

    mt->cur = 0;
    mt->rcur = 255;
    mt->wcc = 0;
    mt->wcz = 0;
    mt->lwait = cnf->lwait;
    mt->shock = cnf->shock;
    mt->press = cnf->press;
    mt->mono = cnf->mono;
    mt->lwait = cnf->lwait;
    mt->volbgm = (cnf->volbgm * 100 + 0x2000) >> 14;
    mt->volsfx = (cnf->volsfx * 100 + 0x2000) >> 14;
    mt->volvox = (cnf->volvox * 100 + 0x2000) >> 14;
    mt->pan = (cnf->pan * 100) >> 14;
    memcpy(mt->wcol, cnf->wcol, sizeof(mt->wcol));
    _getwcol(mt);

    OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
OPTNL_close

Starts fading the options menu out so it closes once transparent
================
*/
void OPTNL_close(void *menu)
{
    ((MENU *) menu)->ctrl = OPTNL_ctrl_close;
}

/*
================
OPTNL_kill

Frees the menu's text windows and removes the options menu immediately
================
*/
void OPTNL_kill(void *menu)
{
    MENULIST *ml = &((MENUROOT *) ((MENU *) menu)->root)->ml[ML_OPTIONAL];

    FNT_relcell(&((OPTNL *) menu)->wv0);
    FNT_relcell(&((OPTNL *) menu)->wv1);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
OPTNL_updatetext

Redraws the options list and, when the cursor has moved, the description for the highlighted item
================
*/
void OPTNL_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    OPTNL *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at0;
    UINT32 args[4];

    FNT_relcell(&mt->wv0);
    mt->at0.w = 256;
    mt->at0.h = 256;
    mt->at0.x = 192;
    ap->ind = 192;
    ap->y = 320;
    ap->r0 = ap->g0 = ap->b0 = 200;

    args[0] = (UINT32) _onoff[mt->shock];
    FNT_printf(fp, ap, 1, "振動　　　　　　　　%s\n", args);
    args[0] = (UINT32) _onoff[mt->press];
    FNT_printf(fp, ap, 1, "鰡鰰鱇鰲鱆鰾鱚鱠　　%s\n", args);
    args[0] = (UINT32) _sndch[mt->mono];
    FNT_printf(fp, ap, 1, "サウンドモード　　%s\n", args);
    args[0] = mt->pan;
    FNT_printf(fp, ap, 1, "バランス　　　　　%4d\n", args);
    args[0] = mt->volbgm;
    FNT_printf(fp, ap, 1, "ＢＧＭ音量　　　　　%3d\n", args);
    args[0] = mt->volsfx;
    FNT_printf(fp, ap, 1, "ＳＥ音量　　　　　　%3d\n", args);
    args[0] = mt->volvox;
    FNT_printf(fp, ap, 1, "Ｖｏｉｃｅ音量　　　%3d\n", args);

    mt->at0.x = 5120;
    ap->ind = 5120;
    ap->y = 320;
    args[0] = mt->lwait;
    FNT_printf(fp, ap, 1, "文字表\示ウェイト　　%3d\n", args);
    args[0] = (UINT32) _wcez[mt->wcz];
    FNT_printf(fp, ap, 1, "ウィンドウ色　　　%s\n", args);
    if (mt->init) {
        ap->r0 = ap->g0 = ap->b0 = 100;
    } else if (mt->wcz) {
        ap->r0 = ap->g0 = ap->b0 = 100;
    }
    args[0] = (UINT32) _wcpos[mt->wcc];
    FNT_printf(fp, ap, 1, "設定対象　　　　　　%s\n", args);
    args[0] = mt->wch;
    FNT_printf(fp, ap, 1, "色相　　　　　　　　%3d\n", args);
    args[0] = mt->wcs;
    FNT_printf(fp, ap, 1, "彩度　　　　　　　　%3d\n", args);
    args[0] = mt->wcv;
    FNT_printf(fp, ap, 1, "明度　　　　　　　　%3d\n", args);
    args[0] = mt->wca;
    FNT_printf(fp, ap, 1, "濃度　　　　　　　　%3d\n", args);

    mt->at0.w = 192;
    mt->at0.h = 192;
    ap->x = 192;
    ap->ind = 192;
    ap->y = 1920;
    ap->r0 = 140;
    ap->g0 = ap->b0 = 200;
    FNT_printf(fp, ap, 1, "鰈鰒鰊鰄鰮鯔鯡鰺鯲上下，Ｌ１，Ｌ２，Ｒ１，Ｒ２ボタン：項目選択\n", args);
    FNT_printf(fp, ap, 1, "鰈鰒鰊鰄鰮鯔鯡鰺鯲左右：値変更　　○ボタン：設定反映　×ボタン：設定取消\n", args);

    ap = &mt->at1;
    if (mt->cur != mt->rcur) {
        FNT_relcell(&mt->wv1);
        mt->at1.x = 0;
        ap->y = 0;
        mt->wv1.lwait = mt->cur == 7 ? mt->lwait : 0;
        FNT_printf(fp, ap, 1, _optrem[mt->cur], NULL);
        mt->rcur = mt->cur;
    }
}

/*
================
OPTNL_ctrl

Updates the options menu's fade and handles controller input to edit, apply or cancel settings.
Restores the top menu on close when post[0] is 0, and always returns 0.
================
*/
int OPTNL_ctrl(void *menu, void *mlist, int tick)
{
    OPTNL *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_OPTIONAL];
    GAMECNF *cnf = pWorld->cnf;
    int i;
    int sf = 0;

    for (i = 0; i < tick; i++) {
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
            pd |= PAD_trig_repeat(Pad0, SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);
        }
        Pad0->trigger &= 0x0600;

        FNT_updatewin(pWorld->font, &mt->wv0, &mt->at0, tick);
        FNT_updatewin(pWorld->font, &mt->wv1, &mt->at1, tick);

        if (pd & SCE_PADLdown) {
            mt->cur = (mt->cur + 1) % 14;
            OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            sf = 1;
        } else if (pd & SCE_PADLup) {
            mt->cur = (mt->cur + 13) % 14;
            OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            sf = 1;
        }

        if (pd & (SCE_PADR1 | SCE_PADR2)) {
            mt->cur = mt->cur % 7 + 7;
            OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            sf = 1;
        } else if (pd & (SCE_PADL1 | SCE_PADL2)) {
            mt->cur = mt->cur % 7;
            OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            sf = 1;
        }

        switch (mt->cur) {
        case 0:
            if (pd & (SCE_PADLleft | SCE_PADLright)) {
                mt->shock ^= 1;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 1:
            if (mt->init) {
                break;
            }
            if (pd & (SCE_PADLleft | SCE_PADLright)) {
                mt->press ^= 1;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 2:
            if (mt->init) {
                break;
            }
            if (pd & (SCE_PADLleft | SCE_PADLright)) {
                mt->mono ^= 1;
                SND_mono(mt->mono);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 3:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->pan = MAX(mt->pan - 1, -100);
                sndctrl.vpan = (mt->pan << 14) / 100;
                SND_bgmreverb(sndctrl.lbrev);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->pan = MIN(mt->pan + 1, 100);
                sndctrl.vpan = (mt->pan << 14) / 100;
                SND_bgmreverb(sndctrl.lbrev);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 4:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->volbgm = MAX(mt->volbgm - 1, 0);
                sndctrl.vbgm = (mt->volbgm << 14) / 100;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            } else if (pd & SCE_PADLright) {
                mt->volbgm = MIN(mt->volbgm + 1, 100);
                sndctrl.vbgm = (mt->volbgm << 14) / 100;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            }
            break;
        case 5:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->volsfx = MAX(mt->volsfx - 1, 0);
                sndctrl.vsfx = (mt->volsfx << 14) / 100;
                SND_updsfxvol();
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->volsfx = MIN(mt->volsfx + 1, 100);
                sndctrl.vsfx = (mt->volsfx << 14) / 100;
                SND_updsfxvol();
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 6:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->volvox = MAX(mt->volvox - 1, 0);
                sndctrl.vvox = (mt->volvox << 14) / 100;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            } else if (pd & SCE_PADLright) {
                mt->volvox = MIN(mt->volvox + 1, 100);
                sndctrl.vvox = (mt->volvox << 14) / 100;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
            }
            break;
        case 7:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->lwait = MAX(mt->lwait - 1, 1);
                mt->wv1.lwait = mt->lwait;
                mt->rcur = 255;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->lwait = MIN(mt->lwait + 1, 9);
                mt->wv1.lwait = mt->lwait;
                mt->rcur = 255;
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 8:
            if (mt->init) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wcz = (mt->wcz + 6) % 7;
                _changewcol(mt, -1);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wcz = (mt->wcz + 1) % 7;
                _changewcol(mt, -1);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 9:
            if (mt->init) {
                break;
            }
            if (mt->wcz) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wcc = (mt->wcc + 18) % 19;
                _getwcol(mt);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wcc = (mt->wcc + 1) % 19;
                _getwcol(mt);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 10:
            if (mt->init) {
                break;
            }
            if (mt->wcz) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wch = (mt->wch + 255) & 0xFF;
                _changewcol(mt, 0);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wch = (mt->wch + 1) & 0xFF;
                _changewcol(mt, 0);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 11:
            if (mt->init) {
                break;
            }
            if (mt->wcz) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wcs = MAX(mt->wcs - 1, 0);
                _changewcol(mt, 1);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wcs = MIN(mt->wcs + 1, 255);
                _changewcol(mt, 1);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 12:
            if (mt->init) {
                break;
            }
            if (mt->wcz) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wcv = MAX(mt->wcv - 1, 0);
                _changewcol(mt, 2);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wcv = MIN(mt->wcv + 1, 255);
                _changewcol(mt, 2);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        case 13:
            if (mt->init) {
                break;
            }
            if (mt->wcz) {
                break;
            }
            if (pd & SCE_PADLleft) {
                mt->wca = MAX(mt->wca - 1, 0);
                _changewcol(mt, 3);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            } else if (pd & SCE_PADLright) {
                mt->wca = MIN(mt->wca + 1, 255);
                _changewcol(mt, 3);
                OPTNL_updatetext(mt, ml0, pWorld->font, cnf);
                sf = 1;
            }
            break;
        }

        if (sf) {
            SND_sfxplay2d_inst(262, 0, 256, 0);
        }

        if (pd & SCE_PADRright) {
            if (mt->init) {
                GCNF_defopt(cnf);
            } else {
                cnf->shock = mt->shock;
                cnf->press = mt->press;
                cnf->mono = mt->mono;
                cnf->lwait = mt->lwait;
                cnf->pan = (mt->pan << 14) / 100;
                cnf->volbgm = (mt->volbgm << 14) / 100;
                cnf->volsfx = (mt->volsfx << 14) / 100;
                cnf->volvox = (mt->volvox << 14) / 100;
                if (!mt->wcz) {
                    memcpy(cnf->wcol, mt->wcol, sizeof(cnf->wcol));
                } else {
                    memcpy(cnf->wcol, _wcpg[mt->wcz - 1], sizeof(cnf->wcol));
                }
                GCNF_updopt(cnf);
            }
            SND_sfxplay2d_inst(256, 0, 256, 0);
            ml0[ML_OPTIONAL].cmd = MLC_CLOSE;
            ml0[ML_OPTIONAL].ctrl = 0;
            if (!ml->post[0]) {
                ml0[ML_HAPBAR].cmd = MLC_SHOW;
                ml0[ML_R12BAR_R1].cmd = MLC_SHOW;
                ml0[ML_R12BAR_R2].cmd = MLC_SHOW;
                ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
                ml0[ML_STATWIN].cmd = MLC_SHOW;
                ml0[ML_TOPMENU].cmd = MLC_SHOW;
                ml0[ML_TOPMENU].ctrl = 1;
            }
        } else if (pd & SCE_PADRdown) {
            GCNF_updopt(cnf);
            SND_sfxplay2d_inst(258, 0, 256, 0);
            ml0[ML_OPTIONAL].cmd = MLC_CLOSE;
            ml0[ML_OPTIONAL].ctrl = 0;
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
    }

    return 0;
}

/*
================
OPTNL_ctrl_close

Fades the options menu out while still updating its position and colour from the menu entry.
Returns 1 once the menu has become transparent and closed, or 0 while it is still visible.
================
*/
int OPTNL_ctrl_close(void *menu, void *mlist, int tick)
{
    OPTNL *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_OPTIONAL];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_X | MLF_Y | MLF_Z | MLF_W | MLF_H | MLF_R | MLF_G | MLF_B);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        OPTNL_kill(menu);
        return 1;
    }

    return 0;
}

/*
================
OPTNL_draw

Draws the options list window, the description window below it and the selection cursor, unless the menu is fully transparent.
Always returns 0.
================
*/
int OPTNL_draw(void *menu, void *mlist, int tick)
{
    OPTNL *mt = menu;
    FontContainer *fp;

    if (mt->m.nf.a) {
        fp = pWorld->font;
        mt->wv0.nf = mt->m.nf;
        mt->wv1.nf = mt->m.nf;
        mt->wv0.nf.y -= 432;
        mt->wv1.nf.y += 1248;

        if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
            FNT_updwinvtx(fp, &mt->wv0);
            FNT_updwinvtx(fp, &mt->wv1);
        }

        if (mt->cur < 7) {
            FNT_updcurvtx(fp, &mt->wv0, ((mt->cur * 224 + 320) << 16) | 192, (192 << 16) | 4160);
        } else {
            FNT_updcurvtx(fp, &mt->wv0, (((mt->cur - 7) * 224 + 320) << 16) | 5120, (192 << 16) | 4160);
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        FNT_stdback_prims(fp, &mt->wv0);
        FNT_stdback_prims(fp, &mt->wv1);
        FNT_stdcursor_prims(fp, &mt->wv0);
        GRBAT_flush();

        FNT_renderwin(fp, &mt->wv0, &mt->at0);
        FNT_renderwin(fp, &mt->wv1, &mt->at1);
    }
    return 0;
}

/*
================
OPTNL_dispat

Handles commands in the options menu entry to create, close, kill, hide or show the menu.
Showing an already open options menu also refreshes its text.
================
*/
void OPTNL_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    OPTNL *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = OPTNL_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            OPTNL_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            OPTNL_kill(mt);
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
            OPTNL_updatetext(mt, root->ml, pWorld->font, pWorld->cnf);
        } else {
            ml->ut = OPTNL_create(root);
        }
        break;
    }
}
