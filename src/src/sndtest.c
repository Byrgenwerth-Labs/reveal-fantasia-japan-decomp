// sndtest.c -- the sound test menu for music, sound effects and voices

#include "common.h"

// The sound effects in the order of the menu: the sound pack, and the sound's number, its bank in the upper byte
static UINT16 _sfxid[][2] = {
    { 43, 0x100 },
    { 43, 0x101 },
    { 43, 0x102 },
    { 43, 0x103 },
    { 43, 0x104 },
    { 43, 0x105 },
    { 43, 0x106 },
    { 43, 0x107 },
    { 43, 0x108 },
    { 43, 0x109 },
    { 43, 0x10A },
    { 43, 0x10B },
    { 43, 0x10C },
    { 43, 0x10D },
    { 43, 0x10E },
    { 43, 0x10F },
    { 43, 0x110 },
    { 43, 0x111 },
    { 43, 0x112 },
    { 43, 0x113 },
    { 43, 0x114 },
    { 43, 0x115 },
    { 43, 0x116 },
    { 43, 0x117 },
    { 43, 0x118 },
    { 43, 0x119 },
    { 43, 0x11A },
    { 43, 0x11B },
    { 43, 0x11C },
    { 43, 0x11D },
    { 43, 0x11E },
    { 43, 0x11F },
    { 43, 0x120 },
    { 43, 0x121 },
    { 43, 0x122 },
    { 43, 0x123 },
    { 43, 0x124 },
    { 43, 0x125 },
    { 43, 0x126 },
    { 43, 0x127 },
    { 43, 0x128 },
    { 43, 0x129 },
    { 43, 0x12A },
    { 43, 0x12B },
    { 43, 0x12D },
    { 43, 0x12E },
    { 43, 0x12F },
    { 43, 0x130 },
    { 43, 0x131 },
    { 43, 0x132 },
    { 43, 0x133 },
    { 43, 0x134 },
    { 43, 0x135 },
    { 43, 0x136 },
    { 43, 0x137 },
    { 43, 0x138 },
    { 43, 0x139 },
    { 43, 0x13A },
    { 43, 0x13B },
    { 43, 0x13C },
    { 43, 0x13D },
    { 43, 0x13E },
    { 43, 0x13F },
    { 43, 0x140 },
    { 43, 0x141 },
    { 43, 0x142 },
    { 43, 0x143 },
    { 43, 0x144 },
    { 43, 0x145 },
    { 43, 0x146 },
    { 43, 0x147 },
    { 43, 0x148 },
    { 43, 0x149 },
    { 45, 0x200 },
    { 45, 0x201 },
    { 45, 0x202 },
    { 45, 0x203 },
    { 45, 0x204 },
    { 45, 0x205 },
    { 45, 0x206 },
    { 45, 0x207 },
    { 45, 0x208 },
    { 45, 0x209 },
    { 45, 0x20A },
    { 45, 0x20B },
    { 45, 0x20C },
    { 45, 0x20D },
    { 45, 0x20E },
    { 45, 0x20F },
    { 45, 0x210 },
    { 45, 0x211 },
    { 45, 0x212 },
    { 45, 0x213 },
    { 45, 0x214 },
    { 45, 0x215 },
    { 45, 0x216 },
    { 45, 0x217 },
    { 46, 0x300 },
    { 46, 0x301 },
    { 46, 0x302 },
    { 46, 0x303 },
    { 46, 0x304 },
    { 46, 0x305 },
    { 46, 0x306 },
    { 46, 0x307 },
    { 46, 0x308 },
    { 46, 0x309 },
    { 53, 0x300 },
    { 53, 0x301 },
    { 54, 0x300 },
    { 54, 0x301 },
    { 54, 0x302 },
    { 54, 0x303 },
    { 54, 0x304 },
    { 54, 0x305 },
    { 54, 0x306 },
    { 54, 0x307 },
    { 54, 0x308 },
    { 55, 0x300 },
    { 55, 0x301 },
    { 55, 0x302 },
    { 55, 0x303 },
    { 55, 0x304 },
    { 55, 0x305 },
    { 55, 0x306 },
    { 55, 0x307 },
    { 55, 0x308 },
    { 55, 0x309 },
    { 56, 0x300 },
    { 56, 0x301 },
    { 56, 0x302 },
    { 56, 0x303 },
    { 56, 0x304 },
    { 57, 0x300 },
    { 57, 0x301 },
    { 58, 0x300 },
    { 58, 0x301 },
    { 58, 0x302 },
    { 58, 0x303 },
    { 58, 0x304 },
    { 58, 0x305 },
    { 58, 0x306 },
    { 58, 0x307 },
    { 58, 0x308 },
    { 58, 0x309 },
    { 58, 0x30A },
    { 58, 0x30B },
    { 58, 0x30C },
    { 58, 0x30D },
    { 58, 0x30E },
    { 58, 0x30F },
    { 59, 0x300 },
    { 59, 0x301 },
    { 59, 0x302 },
    { 59, 0x303 },
    { 59, 0x304 },
    { 60, 0x300 },
    { 60, 0x301 },
    { 60, 0x302 },
    { 60, 0x303 },
    { 44, 0x200 },
    { 44, 0x201 },
    { 44, 0x202 },
    { 44, 0x203 },
    { 44, 0x204 },
    { 44, 0x205 },
    { 44, 0x206 },
    { 44, 0x207 },
    { 44, 0x208 },
    { 44, 0x209 },
    { 44, 0x20A },
    { 44, 0x20B },
    { 44, 0x20C },
    { 44, 0x20F },
    { 44, 0x210 },
    { 44, 0x211 },
    { 44, 0x212 },
    { 44, 0x213 },
    { 44, 0x214 },
    { 44, 0x216 },
    { 44, 0x217 },
    { 44, 0x218 },
    { 44, 0x21A },
    { 44, 0x21B },
    { 44, 0x21C },
    { 44, 0x21D },
    { 44, 0x21E },
    { 44, 0x21F },
    { 44, 0x220 },
    { 44, 0x221 },
    { 44, 0x222 },
    { 44, 0x223 },
    { 44, 0x224 },
    { 44, 0x225 },
    { 44, 0x226 },
    { 44, 0x227 },
    { 44, 0x228 },
    { 44, 0x22A },
    { 44, 0x22B },
    { 44, 0x22C },
    { 44, 0x22D },
    { 44, 0x22E },
    { 44, 0x22F },
    { 44, 0x230 },
    { 44, 0x231 },
    { 44, 0x232 },
    { 44, 0x233 },
    { 44, 0x234 },
    { 44, 0x235 },
    { 44, 0x236 },
    { 44, 0x237 },
    { 44, 0x238 },
    { 44, 0x239 },
    { 44, 0x23A },
    { 44, 0x23B },
    { 44, 0x23C },
    { 44, 0x23D },
    { 44, 0x23E },
    { 44, 0x23F },
    { 44, 0x240 },
    { 44, 0x241 },
    { 44, 0x242 },
    { 44, 0x243 },
    { 44, 0x244 },
    { 44, 0x245 },
    { 44, 0x246 },
    { 44, 0x247 },
    { 44, 0x248 },
    { 44, 0x249 },
    { 44, 0x24A },
    { 44, 0x24B },
    { 44, 0x24C },
    { 44, 0x24D },
    { 44, 0x24E },
    { 44, 0x24F },
    { 44, 0x250 },
    { 44, 0x251 },
    { 44, 0x252 },
    { 44, 0x253 },
    { 44, 0x254 },
    { 44, 0x255 },
    { 44, 0x256 },
    { 44, 0x257 },
    { 44, 0x258 },
    { 44, 0x259 },
    { 44, 0x25A },
    { 47, 0x300 },
    { 47, 0x301 },
    { 47, 0x302 },
    { 47, 0x303 },
    { 47, 0x304 },
    { 47, 0x305 },
    { 47, 0x306 },
    { 47, 0x307 },
    { 47, 0x308 },
    { 48, 0x300 },
    { 48, 0x301 },
    { 48, 0x302 },
    { 48, 0x303 },
    { 49, 0x300 },
    { 49, 0x301 },
    { 49, 0x302 },
    { 49, 0x303 },
    { 49, 0x304 },
    { 49, 0x305 },
    { 50, 0x300 },
    { 50, 0x301 },
    { 51, 0x300 },
    { 51, 0x301 },
    { 52, 0x300 },
    { 52, 0x301 },
    { 52, 0x302 },
    { 52, 0x303 },
    { 52, 0x304 },
    { 52, 0x305 },
    { 52, 0x306 },
    { 52, 0x307 },
    { 52, 0x308 },
    { 52, 0x309 },
    { 52, 0x30A },
    { 61, 0x300 },
    { 61, 0x301 },
    { 61, 0x302 },
    { 61, 0x303 },
    { 61, 0x304 },
    { 62, 0x300 },
    { 62, 0x301 },
    { 62, 0x302 },
    { 62, 0x303 },
    { 63, 0x300 },
    { 63, 0x301 },
    { 63, 0x302 },
    { 63, 0x303 },
    { 63, 0x304 },
    { 63, 0x305 },
    { 64, 0x300 },
    { 64, 0x301 },
    { 64, 0x302 }
};
// The names of the sound packs from number 42 on
static UINT8 *_bfname[] = {
    "NULL", "SYS ", "DUNG", "TOWN", "THUT", "FRST", "CAVE", "RUIN", "SLVR", "YGDR", "CRST", "HERB", "SQRE", "CURC",
    "MINE", "RNCH", "HILL", "RVBD", "DREM", "LAND", "FIRE", "AQUA", "WIND"
};
static ISNDEZS _ezsprm;

/*
================
STES_create

Replaces any open sound test and returns the new menu under elte.
A still picture takes the place of the game world while the menu is open.
================
*/
void *STES_create(void *elte)
{
    STES *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_SNDTEST];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        STES_kill(ml->lut);
    }
    mt = MENU_const(sizeof(STES));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 588, 284, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.f = 0x13;
    mt->at.sy = mt->at.sx = 1;
    mt->at.gy = 0;
    mt->wv.lwait = 0;
    mt->wv.x0 = 8 * 16;
    mt->wv.x1 = (588 - 8) * 16;
    mt->wv.y0 = 8 * 8;
    mt->wv.y1 = (284 - 8) * 8;

    mt->nf.x = 0x8000;
    mt->nf.y = 0x7E40;
    mt->nf.w = 256;
    mt->nf.h = 256;
    mt->nf.z = 0xFFFF36;
    mt->lf.x = mt->lf.y = mt->lf.z = 999999;
    mt->lf.w = mt->lf.h = 256;
    mt->nf.r = mt->nf.g = mt->nf.b = mt->nf.a = 128;
    mt->lf.r = mt->lf.g = mt->lf.b = mt->lf.a = 0;

    mt->m.ctrl = STES_ctrl;
    mt->m.draw = STES_draw;

    mt->usfx = -1;
    mt->cbgm = 0;
    mt->csfx = 0;
    mt->cvox = 0;
    mt->vbgm = cnf->volbgm;
    mt->vsfx = cnf->volsfx;
    mt->vvox = cnf->volvox;
    mt->vrev0 = sndctrl.rev0;
    mt->vrev1 = sndctrl.rev1;
    mt->vpan = cnf->pan;
    mt->fbgm = 0;
    mt->fsfx = 0;
    mt->tbgm = 256;
    mt->tsfx = 256;

    mt->psfx.x = mt->psfx.z = 0.0f;
    mt->psfx.y = 1.0f;
    mt->pvox.x = mt->pvox.z = 0.0f;
    mt->pvox.y = 1.0f;
    mt->psx = mt->psz = 0;
    mt->psy = 100;
    mt->pvx = mt->pvz = 0;
    mt->pvy = 100;

    {
        int i;

        for (i = 1; i < 4; i++) {
            IOPC_sendrpc(&t_iopc, (i & 0xFFFF) | 0x2130000, 3, NULL, 0, NULL, 0);
        }
    }
    mt->lbgm = sndctrl.nextbgm;
    SND_bgment(0, 0, 256, 256);

    pWorld->active_camera->h.flags |= 0x4000000;
    ml0[ML_PICTURE].cmd = MLC_CREATE;
    ml0[ML_PICTURE].post[0] = 14;
    return mt;
}

/*
================
STES_close

Closes the sound test and stops any test voice or effect.
Restores volume and balance from the game settings and reverb from the levels saved on entry.
================
*/
void STES_close(void *menu)
{
    STES *mt = menu;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;
    GAMECNF *cnf = pWorld->cnf;

    SND_voxstop(1);
    if (mt->usfx >= 0) {
        SND_sfxstop2d_perm(mt->usfx);
        mt->usfx = -1;
    }
    {
        int i;

        for (i = 1; i < 4; i++) {
            IOPC_sendrpc(&t_iopc, (i & 0xFFFF) | 0x2140000, 3, NULL, 0, NULL, 0);
        }
    }

    sndctrl.vbgm = cnf->volbgm;
    sndctrl.vsfx = cnf->volsfx;
    SND_updsfxvol();
    sndctrl.vvox = cnf->volvox;
    sndctrl.vpan = cnf->pan;
    SND_bgmreverb(sndctrl.lbrev);
    sndctrl.rev0 = mt->vrev0;
    SND_bgmreverb(sndctrl.lbrev);
    sndctrl.rev1 = mt->vrev1;

    ml0[ML_PICTURE].cmd = MLC_CLOSE;
    STES_kill(menu);
}

/*
================
STES_kill

Removes the sound test and brings the game world back into view.
Use STES_close to restore the sound settings as well.
================
*/
void STES_kill(void *menu)
{
    MENULIST *ml;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name

    ml = &ml0[ML_SNDTEST];
    pWorld->active_camera->h.flags &= ~0x4000000;
    ml0[ML_PICTURE].cmd = MLC_CLOSE;

    FNT_relcell(&((STES *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
STES_updatetext

Builds the text for the page selected by post[0] and highlights the current row.
The music, sound effects and voice pages each keep their own row in post[1] through post[3].
================
*/
void STES_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    STES *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_SNDTEST];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    UINT8 buf[64];    // nothing reads it

    FNT_relcell(wv);
    {
        ISNDSTA *st;
        UINT32 args[16];
        int cur;

        st = &sndctrl.st;

        mt->at.r1 = mt->at.g1 = mt->at.b1 = 60;
        mt->at.x = 0;
        mt->at.y = 0;
        mt->at.w = 192;
        mt->at.h = 192;

        switch (ml->post[0]) {
        case 0:     // Music
            cur = ml->post[1];
            args[0] = (UINT32) bgmlist[sndctrl.nextbgm].title;
            args[1] = st->bgmlct;

            // Show the 60 Hz timer in minutes, seconds and hundredths.
            args[2] = st->bgmtime / (60 * 60);
            args[3] = (st->bgmtime / 60) % 60;
            args[4] = (st->bgmtime % 60) * 100 / 60;
            args[5] = (UINT32) (SND_bgmloadsync() ? "* sync *" : "");

            mt->at.r0 = 180;
            mt->at.g0 = mt->at.b0 = 220;
            FNT_printf(fp, &mt->at, 1, "[BGM] %s\n      loop:%3d time:%3d:%02d:%02d $C1f0c0f070%s$C0\r \r", args);

            args[0] = mt->cbgm;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 0 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Entry     :%7d\n", args);

            args[0] = mt->vpan;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 1 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "LR balance:%+7d\n", args);

            args[0] = mt->vbgm;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 2 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Volume    :%7d\n", args);

            args[0] = sndctrl.rev0;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 3 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Reverb    :%7d\n", args);

            *(float *) &args[0] = mt->fbgm * (1.0f / 128.0f);
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 4 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Transpose :%+3.3f\n", args);

            *(float *) &args[0] = mt->tbgm * (1.0f / 256.0f);
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 5 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Tempo Mul.:%3.3f\n", args);

            mt->at.r0 = mt->at.b0 = 180;
            mt->at.g0 = 150;
            mt->at.x = 0;
            mt->at.y = 210 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            // The second byte of ソ in Shift-JIS is a backslash, so it is doubled
            FNT_printf(fp, &mt->at, 1, "方向キーｏｒ左スティック：（↑↓）カーソ\ル移動、（←→）値変更\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｌ１ボタン＋値変更：ちょっととばす　Ｌ２ボタン＋値変更：もっととばす\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｒ１ボタン：ＶＯＸ　Ｒ２ボタン：ＳＦＸ　○ボタン：再生　×ボタン：終了\n", args);
            break;

        case 1:     // Sound effects
            cur = ml->post[2];
            mt->at.r0 = 180;
            mt->at.g0 = mt->at.b0 = 220;
            FNT_printf(fp, &mt->at, 1, "[SFX]\r \r \r", args);

            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 0 ? 250 : 150;
            args[0] = (UINT32) _bfname[mt->csfx ? _sfxid[mt->csfx - 1][0] - 42 : 0];
            args[1] = mt->csfx ? _sfxid[mt->csfx - 1][1] & 0xFF : 0;
            FNT_printf(fp, &mt->at, 1, "Entry     :%s%3d\n", args);

            args[0] = mt->vpan;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 1 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "LR balance:%+7d\n", args);

            args[0] = mt->vsfx;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 2 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Volume    :%7d\n", args);

            args[0] = sndctrl.rev1;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 3 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Reverb    :%7d\n", args);

            *(float *) &args[0] = mt->fsfx * (1.0f / 128.0f);
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 4 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Transpose :%+3.3f\n", args);

            *(float *) &args[0] = mt->tsfx * (1.0f / 256.0f);
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 5 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Tempo Mul.:%3.3f\n", args);

            *(float *) &args[0] = mt->psfx.x;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 6 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position X:%+4.2f\n", args);

            *(float *) &args[0] = mt->psfx.y;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 7 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position Y:%+4.2f\n", args);

            *(float *) &args[0] = mt->psfx.z;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 8 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position Z:%+4.2f\n", args);

            mt->at.r0 = mt->at.b0 = 180;
            mt->at.g0 = 150;
            mt->at.x = 0;
            mt->at.y = 210 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_printf(fp, &mt->at, 1, "方向キーｏｒ左スティック：（↑↓）カーソ\ル移動、（←→）値変更\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｌ１ボタン＋値変更：ちょっととばす　Ｌ２ボタン＋値変更：もっととばす\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｒ１ボタン：ＢＧＭ　Ｒ２ボタン：ＶＯＸ　○ボタン：再生　×ボタン：終了\n", args);
            break;

        case 2:     // Voices
            cur = ml->post[3];
            mt->at.r0 = 180;
            mt->at.g0 = mt->at.b0 = 220;
            FNT_printf(fp, &mt->at, 1, "[VOX]\r \r \r", args);

            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 0 ? 250 : 150;
            if (mt->cvox) {
                args[0] = mt->cvox - 1;
                FNT_printf(fp, &mt->at, 1, "Entry     :%7d\n", args);
            } else {
                FNT_printf(fp, &mt->at, 1, "Entry     :   STOP\n", args);
            }

            args[0] = mt->vpan;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 1 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "LR balance:%+7d\n", args);

            *(float *) &args[0] = mt->pvox.x;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 2 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position X:%+4.2f\n", args);

            *(float *) &args[0] = mt->pvox.y;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 3 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position Y:%+4.2f\n", args);

            *(float *) &args[0] = mt->pvox.z;
            mt->at.r0 = mt->at.g0 = mt->at.b0 = cur == 4 ? 250 : 150;
            FNT_printf(fp, &mt->at, 1, "Position Z:%+4.2f\n", args);

            mt->at.r0 = mt->at.b0 = 180;
            mt->at.g0 = 150;
            mt->at.x = 0;
            mt->at.y = 210 * 8;
            mt->at.w = 192;
            mt->at.h = 192;
            FNT_printf(fp, &mt->at, 1, "方向キーｏｒ左スティック：（↑↓）カーソ\ル移動、（←→）値変更\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｌ１ボタン＋値変更：ちょっととばす　Ｌ２ボタン＋値変更：もっととばす\n", args);
            FNT_printf(fp, &mt->at, 1, "Ｒ１ボタン：ＳＦＸ　Ｒ２ボタン：ＢＧＭ　○ボタン：再生　×ボタン：終了\n", args);
            break;
        }
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
STES_ctrl

R1 and R2 change the page, up and down the row, and left and right its value, in larger steps while L1 or L2 is held.
Circle plays what is chosen, and Cross closes the menu and brings the bars of the game back. Returns 0.
================
*/
int STES_ctrl(void *menu, void *mlist, int tick)
{
    STES *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_SNDTEST];
    GAMECNF *cnf = pWorld->cnf;
    int cur;
    int n;

    n = mt->fct + tick;
    mt->fct = n;

    if (ml->ctrl) {
        int pd = Pad0->trigger;
        int pn = Pad0->button;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= 0x0FFF;

            // The high half of each stick entry holds a direction until the menu takes it.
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

        if (pd & SCE_PADRdown) {
            ml0[ML_HAPBAR].cmd = MLC_CREATE;
            ml0[ML_R12BAR_R1].cmd = MLC_CREATE;
            ml0[ML_R12BAR_R2].cmd = MLC_CREATE;
            ml0[ML_SPULEV].cmd = MLC_CLOSE;
            ml0[ML_SNDTEST].cmd = MLC_CLOSE;
            ml0[0].ctrl = 1;
            ml->ctrl = 0;
            in_menu = FALSE;
        } else {
            switch (ml->post[0]) {
            case 0:     // Music
                cur = ml->post[1];

                if (pd & SCE_PADR1) {
                    ml->post[0] = 2;
                } else if (pd & SCE_PADR2) {
                    ml->post[0] = 1;
                } else if (pd & SCE_PADLdown) {
                    ml->post[1] = (cur + 1) % 6;
                } else if (pd & SCE_PADLup) {
                    ml->post[1] = (cur + 5) % 6;
                } else if (pd & SCE_PADRright) {
                    SND_voxstop(0);
                    SND_bgment2(mt->cbgm, 12, 256, 256, mt->fbgm, mt->tbgm, 0);
                } else {
                    switch (cur) {
                    case 0:     // Music entry
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->cbgm = (mt->cbgm + 10) % 44;
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cbgm = (mt->cbgm + 44 - 10) % 44;
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->cbgm = (mt->cbgm + 5) % 44;
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cbgm = (mt->cbgm + 44 - 5) % 44;
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->cbgm = (mt->cbgm + 2) % 44;
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cbgm = (mt->cbgm + 44 - 2) % 44;
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->cbgm = (mt->cbgm + 1) % 44;
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cbgm = (mt->cbgm + 44 - 1) % 44;
                            }
                            break;
                        }
                        break;

                    case 1:     // LR balance
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1024, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1024, -16384);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 256, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 256, -16384);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 32, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 32, -16384);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1, -16384);
                            }
                            break;
                        }
                        sndctrl.vpan = mt->vpan;
                        SND_bgmreverb(sndctrl.lbrev);
                        break;

                    case 2:     // Volume
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vbgm = MIN(mt->vbgm + 1000, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vbgm = MAX(mt->vbgm - 1000, 0);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vbgm = MIN(mt->vbgm + 100, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vbgm = MAX(mt->vbgm - 100, 0);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->vbgm = MIN(mt->vbgm + 10, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vbgm = MAX(mt->vbgm - 10, 0);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->vbgm = MIN(mt->vbgm + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vbgm = MAX(mt->vbgm - 1, 0);
                            }
                            break;
                        }
                        sndctrl.vbgm = mt->vbgm;
                        break;

                    case 3:     // Reverb
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev0 = MIN(sndctrl.rev0 + 1000, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev0 = MAX(sndctrl.rev0 - 1000, 0);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev0 = MIN(sndctrl.rev0 + 100, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev0 = MAX(sndctrl.rev0 - 100, 0);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev0 = MIN(sndctrl.rev0 + 10, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev0 = MAX(sndctrl.rev0 - 10, 0);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev0 = MIN(sndctrl.rev0 + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev0 = MAX(sndctrl.rev0 - 1, 0);
                            }
                            break;
                        }
                        SND_bgmreverb(256);
                        break;

                    case 4:     // Transpose
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->fbgm = MIN(mt->fbgm + 128, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fbgm = MAX(mt->fbgm - 128, -3072);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->fbgm = MIN(mt->fbgm + 32, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fbgm = MAX(mt->fbgm - 32, -3072);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->fbgm = MIN(mt->fbgm + 8, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fbgm = MAX(mt->fbgm - 8, -3072);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->fbgm = MIN(mt->fbgm + 1, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fbgm = MAX(mt->fbgm - 1, -3072);
                            }
                            break;
                        }
                        SND_bgmpitch(mt->fbgm);
                        break;

                    case 5:     // Tempo multiplier
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->tbgm = MIN(mt->tbgm + 64, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tbgm = MAX(mt->tbgm - 64, 64);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->tbgm = MIN(mt->tbgm + 16, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tbgm = MAX(mt->tbgm - 16, 64);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->tbgm = MIN(mt->tbgm + 4, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tbgm = MAX(mt->tbgm - 4, 64);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->tbgm = MIN(mt->tbgm + 1, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tbgm = MAX(mt->tbgm - 1, 64);
                            }
                            break;
                        }
                        SND_bgmtempo(mt->tbgm);
                        break;
                    }
                }
                break;

            case 1:     // Sound effects
                cur = ml->post[2];

                if (pd & SCE_PADR1) {
                    ml->post[0] = 0;
                } else if (pd & SCE_PADR2) {
                    ml->post[0] = 2;
                } else if (pd & SCE_PADLdown) {
                    ml->post[2] = (cur + 1) % 9;
                } else if (pd & SCE_PADLup) {
                    ml->post[2] = (cur + 8) % 9;
                } else if (pd & SCE_PADRright) {
                    if (mt->usfx >= 0) {
                        SND_sfxstop3d_perm(mt->usfx);
                        mt->usfx = -1;
                    }
                    if (mt->csfx) {
                        SND_voxstop(0);
                        mt->usfx = SND_sfxplay3d_perm2(3, 0, 0, _sfxid[mt->csfx - 1][1], 256, mt->fsfx, mt->tsfx, 0);
                        if (mt->usfx >= 0) {
                            SND_addload(mt->usfx, 1, _sfxid[mt->csfx - 1][0]);
                        }
                    }
                } else {
                    switch (cur) {
                    case 0:     // Sound effect entry
                        // Entry zero stops the sound. The other entries start at _sfxid[0].
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->csfx = (mt->csfx + 10) % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->csfx = (mt->csfx + sizeof(_sfxid) / sizeof(_sfxid[0]) + 1 - 10)
                                        % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->csfx = (mt->csfx + 5) % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->csfx = (mt->csfx + sizeof(_sfxid) / sizeof(_sfxid[0]) + 1 - 5)
                                        % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->csfx = (mt->csfx + 2) % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->csfx = (mt->csfx + sizeof(_sfxid) / sizeof(_sfxid[0]) + 1 - 2)
                                        % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->csfx = (mt->csfx + 1) % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->csfx = (mt->csfx + sizeof(_sfxid) / sizeof(_sfxid[0]))
                                        % (sizeof(_sfxid) / sizeof(_sfxid[0]) + 1);
                            }
                            break;
                        }
                        break;

                    case 1:     // LR balance
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1024, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1024, -16384);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 256, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 256, -16384);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 32, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 32, -16384);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1, -16384);
                            }
                            break;
                        }
                        sndctrl.vpan = mt->vpan;
                        SND_bgmreverb(sndctrl.lbrev);
                        break;

                    case 2:     // Volume
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vsfx = MIN(mt->vsfx + 1000, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vsfx = MAX(mt->vsfx - 1000, 0);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vsfx = MIN(mt->vsfx + 100, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vsfx = MAX(mt->vsfx - 100, 0);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->vsfx = MIN(mt->vsfx + 10, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vsfx = MAX(mt->vsfx - 10, 0);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->vsfx = MIN(mt->vsfx + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vsfx = MAX(mt->vsfx - 1, 0);
                            }
                            break;
                        }
                        sndctrl.vsfx = mt->vsfx;
                        SND_updsfxvol();
                        if (mt->usfx >= 0) {
                            SND_sfxvolume3d_perm(mt->usfx, 256);
                        }
                        break;

                    case 3:     // Reverb
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev1 = MIN(sndctrl.rev1 + 1000, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev1 = MAX(sndctrl.rev1 - 1000, 0);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev1 = MIN(sndctrl.rev1 + 100, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev1 = MAX(sndctrl.rev1 - 100, 0);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev1 = MIN(sndctrl.rev1 + 10, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev1 = MAX(sndctrl.rev1 - 10, 0);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                sndctrl.rev1 = MIN(sndctrl.rev1 + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                sndctrl.rev1 = MAX(sndctrl.rev1 - 1, 0);
                            }
                            break;
                        }
                        break;

                    case 4:     // Transpose
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->fsfx = MIN(mt->fsfx + 128, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fsfx = MAX(mt->fsfx - 128, -3072);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->fsfx = MIN(mt->fsfx + 32, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fsfx = MAX(mt->fsfx - 32, -3072);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->fsfx = MIN(mt->fsfx + 8, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fsfx = MAX(mt->fsfx - 8, -3072);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->fsfx = MIN(mt->fsfx + 1, 3072);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->fsfx = MAX(mt->fsfx - 1, -3072);
                            }
                            break;
                        }
                        if (mt->usfx >= 0) {
                            SND_sfxpitch3d_perm(mt->usfx, mt->fsfx);
                        }
                        break;

                    case 5:     // Tempo multiplier
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->tsfx = MIN(mt->tsfx + 64, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tsfx = MAX(mt->tsfx - 64, 64);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->tsfx = MIN(mt->tsfx + 16, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tsfx = MAX(mt->tsfx - 16, 64);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->tsfx = MIN(mt->tsfx + 4, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tsfx = MAX(mt->tsfx - 4, 64);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->tsfx = MIN(mt->tsfx + 1, 1024);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->tsfx = MAX(mt->tsfx - 1, 64);
                            }
                            break;
                        }
                        if (mt->usfx >= 0) {
                            SND_sfxtempo3d_perm(mt->usfx, mt->tsfx);
                        }
                        break;

                    case 6:     // Position X
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psx = MIN(mt->psx + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psx = MAX(mt->psx - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psx = MIN(mt->psx + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psx = MAX(mt->psx - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->psx = MIN(mt->psx + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psx = MAX(mt->psx - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->psx = MIN(mt->psx + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psx = MAX(mt->psx - 1, -99999);
                            }
                            break;
                        }
                        break;

                    case 7:     // Position Y
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psy = MIN(mt->psy + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psy = MAX(mt->psy - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psy = MIN(mt->psy + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psy = MAX(mt->psy - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->psy = MIN(mt->psy + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psy = MAX(mt->psy - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->psy = MIN(mt->psy + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psy = MAX(mt->psy - 1, -99999);
                            }
                            break;
                        }
                        break;

                    case 8:     // Position Z
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psz = MIN(mt->psz + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psz = MAX(mt->psz - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->psz = MIN(mt->psz + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psz = MAX(mt->psz - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->psz = MIN(mt->psz + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psz = MAX(mt->psz - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->psz = MIN(mt->psz + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->psz = MAX(mt->psz - 1, -99999);
                            }
                            break;
                        }
                        break;
                    }
                }
                break;

            case 2:     // Voices
                cur = ml->post[3];

                if (pd & SCE_PADR1) {
                    ml->post[0] = 1;
                } else if (pd & SCE_PADR2) {
                    ml->post[0] = 0;
                } else if (pd & SCE_PADLdown) {
                    ml->post[3] = (cur + 1) % 5;
                } else if (pd & SCE_PADLup) {
                    ml->post[3] = (cur + 4) % 5;
                } else if (pd & SCE_PADRright) {
                    if (mt->cvox) {
                        SND_voxplay(mt->cvox - 1);
                    } else {
                        SND_voxstop(0);
                    }
                } else {
                    switch (cur) {
                    case 0:     // Voice entry
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->cvox = (mt->cvox + 1000) % (sndctrl.voxs + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cvox = (mt->cvox + sndctrl.voxs + 1 - 1000) % (sndctrl.voxs + 1);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->cvox = (mt->cvox + 100) % (sndctrl.voxs + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cvox = (mt->cvox + sndctrl.voxs + 1 - 100) % (sndctrl.voxs + 1);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->cvox = (mt->cvox + 10) % (sndctrl.voxs + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cvox = (mt->cvox + sndctrl.voxs + 1 - 10) % (sndctrl.voxs + 1);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->cvox = (mt->cvox + 1) % (sndctrl.voxs + 1);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->cvox = (mt->cvox + sndctrl.voxs) % (sndctrl.voxs + 1);
                            }
                            break;
                        }
                        break;

                    case 1:     // LR balance
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1024, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1024, -16384);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 256, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 256, -16384);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 32, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 32, -16384);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->vpan = MIN(mt->vpan + 1, 16384);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->vpan = MAX(mt->vpan - 1, -16384);
                            }
                            break;
                        }
                        sndctrl.vpan = mt->vpan;
                        SND_bgmreverb(sndctrl.lbrev);
                        break;

                    case 2:     // Position X
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvx = MIN(mt->pvx + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvx = MAX(mt->pvx - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvx = MIN(mt->pvx + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvx = MAX(mt->pvx - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->pvx = MIN(mt->pvx + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvx = MAX(mt->pvx - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->pvx = MIN(mt->pvx + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvx = MAX(mt->pvx - 1, -99999);
                            }
                            break;
                        }
                        break;

                    case 3:     // Position Y
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvy = MIN(mt->pvy + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvy = MAX(mt->pvy - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvy = MIN(mt->pvy + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvy = MAX(mt->pvy - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->pvy = MIN(mt->pvy + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvy = MAX(mt->pvy - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->pvy = MIN(mt->pvy + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvy = MAX(mt->pvy - 1, -99999);
                            }
                            break;
                        }
                        break;

                    case 4:     // Position Z
                        switch (pn & (SCE_PADL1 | SCE_PADL2)) {
                        case SCE_PADL1 | SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvz = MIN(mt->pvz + 1000, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvz = MAX(mt->pvz - 1000, -99999);
                            }
                            break;
                        case SCE_PADL2:
                            if (pd & SCE_PADLright) {
                                mt->pvz = MIN(mt->pvz + 100, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvz = MAX(mt->pvz - 100, -99999);
                            }
                            break;
                        case SCE_PADL1:
                            if (pd & SCE_PADLright) {
                                mt->pvz = MIN(mt->pvz + 10, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvz = MAX(mt->pvz - 10, -99999);
                            }
                            break;
                        default:
                            if (pd & SCE_PADLright) {
                                mt->pvz = MIN(mt->pvz + 1, 99999);
                            }
                            if (pd & SCE_PADLleft) {
                                mt->pvz = MAX(mt->pvz - 1, -99999);
                            }
                            break;
                        }
                        break;
                    }
                }
                break;
            }
        }
    }

    if (mt->usfx >= 0) {
        mt->psfx.x = mt->psx * 0.01f;
        mt->psfx.y = mt->psy * 0.01f;
        mt->psfx.z = mt->psz * 0.01f;
        SND_updobjsfx_fake(mt->usfx, &mt->psfx);
    }
    mt->pvox.x = mt->pvx * 0.01f;
    mt->pvox.y = mt->pvy * 0.01f;
    mt->pvox.z = mt->pvz * 0.01f;
    SND_updobjvox_fake(&mt->pvox);

    return 0;
}

/*
================
STES_ctrl_enter

Does nothing and isn't used: the sound test opens in one step. Returns 0.
================
*/
int STES_ctrl_enter(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
STES_ctrl_close

Does nothing and isn't used: STES_close removes the sound test in one step. Returns 0.
================
*/
int STES_ctrl_close(void *menu, void *mlist, int tick)
{
    return 0;
}

/*
================
STES_draw

Draws the page on a dark panel, unless the menu is hidden or fully transparent. Returns 0.
================
*/
int STES_draw(void *menu, void *mlist, int tick)
{
    STES *mt = menu;
    FontContainer *fp;
    int alp;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    // guess: other menus let a colour pulse with fct in this way. Here the opacity of the menu replaces the value.
    alp = (mt->fct & 0x10) ? 16 - (mt->fct & 0xF) : mt->fct & 0xF;    // nothing reads it

    mt->wv.nf = mt->nf;
    alp = mt->nf.a;

    if (MISC_CompareFLD(&mt->nf, &mt->lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->nf, -298 * 16, -146 * 8, 596 * 16, 292 * 8);
    }

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x40000000, alp);
    GRBAT_flush();

    STES_updatetext(menu, mlist, fp, NULL);
    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
STES_dispat

Handles commands in the sound test's menu entry. Showing the menu opens it if needed.
Hiding it leaves the test sounds playing.
================
*/
void STES_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    STES *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = STES_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            STES_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            STES_kill(mt);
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
            ml->ut = STES_create(root);
        }
        break;
    }
}
