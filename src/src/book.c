// book.c -- the fairy book, its pages and the controls for reading it

#include "common.h"

/*
================
_position

Fills in any position, size and colour values the caller left out, then clears the entry's flags
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7F00;
    }
    if (!(f & MLF_Z)) {
        ml->z = -4;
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
_reset

Prepares the picture and text for the fairy whose index is in the book's post[0].
A negative index shows the cover and prepares the first page's text.
================
*/
static void _reset(BOOK *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    ml0[ML_ILLUST].cmd = MLC_CREATE;
    ml0[ML_ILLUST].post[0] = 2;
    if (ml0[ML_BOOK].post[0] < 0) {
        mt->m.f |= MENUF_HIDDEN;
        ml0[ML_BOOKC].cmd = MLC_SHOW;
        mt->pg = &artbook[0];
        ml0[ML_ILLUST].post[1] = 255;
    } else {
        mt->m.f &= ~MENUF_HIDDEN;
        ml0[ML_BOOKC].cmd = MLC_HIDE;
        mt->pg = &artbook[ml0[ML_BOOK].post[0]];
        ml0[ML_ILLUST].post[1] = ml0[ML_BOOK].post[0];
    }
    ml0[ML_ILLUST].post[2] = 1;

    BOOK_updatetext(mt, ml0, pWorld->font, cnf);
}

/*
================
BOOK_create

Replaces any previous book and returns the new menu under elte.
The world stays out of view while the book is open.
================
*/
void *BOOK_create(void *elte)
{
    BOOK *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_BOOK];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        BOOK_kill(ml->lut);
    }
    mt = MENU_const(sizeof(BOOK));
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 612, 356, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = -1;
    mt->at.gy = 0;
    mt->wv.lwait = 0;

    mt->m.ctrl = BOOK_ctrl;
    mt->m.draw = BOOK_draw;

    _reset(mt, ml, ml0, cnf);
    pWorld->active_camera->h.flags |= 0x4000000;
    return mt;
}

/*
================
BOOK_close

Closes the book immediately, skipping the fade in BOOK_ctrl_close
================
*/
void BOOK_close(void *menu)
{
    BOOK_kill(menu);
}

/*
================
BOOK_kill

Removes the book and brings the world back into view. The illustration gets a separate command to close.
================
*/
void BOOK_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;
    MENULIST *ml = &ml0[ML_BOOK];

    FNT_relcell(&((BOOK *) menu)->wv);
    ml0[ML_ILLUST].cmd = MLC_KILL;
    pWorld->active_camera->h.flags &= ~0x4000000;

    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
BOOK_updatetext

Lays out the page number and the details the player has learned about this fairy.
Four question marks stand in for an unknown name if the player knows anything else about the fairy.
The whole page is ready to draw when this returns.
================
*/
void BOOK_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    BOOK *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    ARTBOOK *pg = mt->pg;
    int fycd = pg - artbook;
    UINT8 buf[64];

    FNT_relcell(wv);

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 28;
    mt->at.g1 = 96;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 192;
    mt->at.h = 256;

    // Leave room for one, two or three digits in the printed page number.
    if (pg->bnum < 9) {
        ap->x = 82 * 16;
    } else if (pg->bnum < 99) {
        ap->x = 75 * 16;
    } else {
        ap->x = 67 * 16;
    }
    ap->y = 29 * 16;
    FNT_str(fp, ap, 1, STR_dec2str(buf, pg->bnum + 1, 0, 0));

    // Each fairy has 16 bits starting at 6400 + 16 * fycd. Bit 0 reveals the name and AP cost,
    // bit 1 the materials, bits 2 to 4 the individual facts and bits 5 to 8 the episodes.
    if (GCNF_FLAG(cnf, 6400 + fycd * 16)) {
        mt->at.r0 = 200;
        mt->at.r1 = 40;
        mt->at.g0 = 200;
        mt->at.g1 = 40;
        mt->at.b0 = 200;
        mt->at.b1 = 40;
        mt->at.w = 256;
        ap->x = (170 - STR_length(pg->name, 1) * 5) * 16;
        ap->y = 137 * 16;
        mt->at.sy = mt->at.sx = 1;
        mt->at.f = 0x13;
        FNT_str(fp, ap, 1, pg->name);
        mt->at.sy = mt->at.sx = -1;
        mt->at.f = 0x11;
    } else if (((UINT16 *) cnf->f)[6400 / 16 + fycd] & 0xFFFE) {
        mt->at.r0 = 200;
        mt->at.r1 = 40;
        mt->at.g0 = 200;
        mt->at.g1 = 40;
        mt->at.b0 = 200;
        mt->at.b1 = 40;
        mt->at.w = 256;
        ap->x = 130 * 16;
        ap->y = 137 * 16;
        mt->at.sy = mt->at.sx = 1;
        mt->at.f = 0x13;
        FNT_str(fp, ap, 1, "？？？？");
        mt->at.sy = mt->at.sx = -1;
        mt->at.f = 0x11;
    }

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;

    switch (pg->ptype) {
    case 0:    // The two materials needed to create the fairy.
        if (GCNF_FLAG(cnf, 6400 + fycd * 16)) {
            mt->at.w = 217;
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, pg->stxt);
            mt->at.w = 256;
            ap->x = 346 * 16;
            ap->y = 33 * 16;
            FNT_str(fp, ap, 1, "消費ＡＰ＝");
            mt->at.w = 192;
            ap->x = 461 * 16;
            FNT_str(fp, ap, 1, STR_dec2str(buf, pg->ap, 2, 0));
            mt->at.w = 256;
        }
        mt->at.w = 256;
        if (GCNF_FLAG(cnf, 6401 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 53 * 16;
            FNT_str(fp, ap, 1, "誕生に必要なマテリアル");
            ap->x = 346 * 16;
            ap->y = 65 * 16;
            FNT_str(fp, ap, 1, mater[pg->mat[0]].name);
            ap->x = 346 * 16;
            ap->y = 77 * 16;
            FNT_str(fp, ap, 1, mater[pg->mat[1]].name);
        }
        if (GCNF_FLAG(cnf, 6405 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 97 * 16;
            // The second byte of ソ in Shift-JIS is a backslash, so it is doubled
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 109 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[0]);
            ap->ind = 0;
            ap->end = 612 * 16;
        }
        break;

    case 1:    // The material and fairy form needed for evolution.
        if (GCNF_FLAG(cnf, 6400 + fycd * 16)) {
            mt->at.w = 217;
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, pg->stxt);
            mt->at.w = 256;
            ap->x = 346 * 16;
            ap->y = 33 * 16;
            FNT_str(fp, ap, 1, "消費ＡＰ＝");
            mt->at.w = 192;
            ap->x = 461 * 16;
            FNT_str(fp, ap, 1, STR_dec2str(buf, pg->ap, 2, 0));
        }
        mt->at.w = 256;
        if (GCNF_FLAG(cnf, 6401 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 46 * 16;
            FNT_str(fp, ap, 1, "進化に必要なマテリアル");
            ap->x = 346 * 16;
            ap->y = 58 * 16;
            FNT_str(fp, ap, 1, mater[pg->mat[0]].name);
            ap->x = 326 * 16;
            ap->y = 72 * 16;
            FNT_str(fp, ap, 1, "進化に必要な妖精形態");
            ap->x = 346 * 16;
            ap->y = 84 * 16;
            FNT_str(fp, ap, 1, eqfairy[pg->base].name);
        }
        if (GCNF_FLAG(cnf, 6405 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 99 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 111 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[0]);
            ap->ind = 0;
            ap->end = 612 * 16;
        }
        break;

    case 2:    // What the fairy symbolises.
        mt->at.w = 256;
        if (GCNF_FLAG(cnf, 6402 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, pg->itxt[0]);
            FNT_str(fp, ap, 1, "＝");
            ap->x = 446 * 16;
            FNT_printf(fp, ap, 1, pg->xtxt[0], NULL);
        }
        if (GCNF_FLAG(cnf, 6405 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 47 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 61 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[0]);
            ap->ind = 0;
            ap->end = 612 * 16;
        }
        break;

    case 3:    // Up to three facts, such as where to find the fairy.
        mt->at.w = 256;
        if (GCNF_FLAG(cnf, 6402 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 19 * 16;
            FNT_str(fp, ap, 1, pg->itxt[0]);
            ap->x = 346 * 16;
            ap->y = 31 * 16;
            FNT_printf(fp, ap, 1, pg->xtxt[0], NULL);
        }
        if (GCNF_FLAG(cnf, 6403 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 45 * 16;
            FNT_str(fp, ap, 1, pg->itxt[1]);
            ap->x = 346 * 16;
            ap->y = 57 * 16;
            FNT_printf(fp, ap, 1, pg->xtxt[1], NULL);
        }
        if (GCNF_FLAG(cnf, 6404 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 71 * 16;
            FNT_str(fp, ap, 1, pg->itxt[2]);
            ap->x = 346 * 16;
            ap->y = 83 * 16;
            FNT_printf(fp, ap, 1, pg->xtxt[2], NULL);
        }

        // When several episodes are known, show the one with the highest number.
        if (GCNF_FLAG(cnf, 6408 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 99 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 111 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[3]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6407 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 99 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 111 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[2]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6406 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 99 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 111 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[1]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6405 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 99 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 111 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[0]);
            ap->ind = 0;
            ap->end = 612 * 16;
        }
        break;

    case 4:    // The episode gets the whole right page.
        mt->at.w = 256;
        if (GCNF_FLAG(cnf, 6408 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 35 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[3]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6407 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 35 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[2]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6406 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 35 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[1]);
            ap->ind = 0;
            ap->end = 612 * 16;
        } else if (GCNF_FLAG(cnf, 6405 + fycd * 16)) {
            ap->x = 326 * 16;
            ap->y = 21 * 16;
            FNT_str(fp, ap, 1, "エピソ\ード");
            ap->x = 346 * 16;
            ap->y = 35 * 16;
            ap->ind = 346 * 16;
            ap->end = 546 * 16;
            FNT_str(fp, ap, 1, pg->etxt[0]);
            ap->ind = 0;
            ap->end = 612 * 16;
        }
        break;
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
_ctrl_comm

The shoulder buttons turn pages and Triangle opens the fairy list.
Cross returns to the cover or closes the book from there.
Closing the book restores the top menu if post[1] is zero.
================
*/
static void _ctrl_comm(BOOK *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_BOOK];
    int i;
    int j;

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        pd |= PAD_trig_repeat(Pad0, SCE_PADL1 | SCE_PADL2 | SCE_PADR1 | SCE_PADR2);
        Pad0->trigger &= 0x600;

        if (pd & SCE_PADRdown) {
            if (ml0[ML_BOOK].post[0] >= 0) {
                ml0[ML_BOOK].post[0] = -1;
                _reset(mt, ml, ml0, cnf);
            } else {
                ml0[ML_BOOK].cmd = MLC_CLOSE;
                ml0[ML_BOOKC].cmd = MLC_CLOSE;
                ml0[ML_BKFAIRY].cmd = MLC_CLOSE;
                ml0[ML_BKMANUAL].cmd = MLC_CLOSE;
                ml0[ML_BOOK].ctrl = 0;
                SND_sfxplay2d_inst(0x102, 0, 256, 0);

                if (ml->post[1] == 0) {
                    ml0[ML_HAPBAR].cmd = MLC_SHOW;
                    ml0[ML_R12BAR_R1].cmd = MLC_SHOW;
                    ml0[ML_R12BAR_R2].cmd = MLC_SHOW;
                    ml0[ML_GOLDCRNS].cmd = MLC_SHOW;
                    ml0[ML_STATWIN].cmd = MLC_SHOW;
                    ml0[ML_TOPMENU].cmd = MLC_SHOW;
                    ml0[ML_TOPMENU].ctrl = 1;
                }
            }
        } else if (pd & SCE_PADRup) {
            ml0[ML_BKFAIRY].cmd = MLC_SHOW;
            ml0[ML_BKMANUAL].cmd = MLC_SHOW;
            ml0[ML_BKFAIRY].ctrl = 1;
            ml0[ML_BOOK].ctrl = 0;

            // The list uses the Select and Confirm prompts in place of Show List.
            ml0[ML_BKMANUAL].post[0] &= ~1;
            ml0[ML_BKMANUAL].post[0] &= ~2;
            ml0[ML_BKMANUAL].post[0] |= 8;
            SND_sfxplay2d_inst(0x104, 0, 256, 0);
        } else {
            // The fairies in artbook are out of page order. Look up the adjacent page by number.
            if (pd & (SCE_PADR1 | SCE_PADR2)) {
                if (ml0[ML_BOOK].post[0] < 0) {
                    ml0[ML_BOOK].post[0] = 0;
                    _reset(mt, ml, ml0, cnf);
                } else {
                    j = artbook[ml0[ML_BOOK].post[0]].bnum + 1;
                    if (j < 100) {
                        for (i = 0; i < 100; i++) {
                            if (j == artbook[i].bnum) {
                                ml0[ML_BOOK].post[0] = i;
                                SND_sfxplay2d_inst(0x108, 0, 256, 0);
                                _reset(mt, ml, ml0, cnf);
                                break;
                            }
                        }
                    }
                }
            } else if (pd & (SCE_PADL1 | SCE_PADL2)) {
                if (ml0[ML_BOOK].post[0] < 1) {
                    ml0[ML_BOOK].post[0] = -1;
                    _reset(mt, ml, ml0, cnf);
                } else {
                    j = artbook[ml0[ML_BOOK].post[0]].bnum - 1;
                    if (j >= 0) {
                        for (i = 0; i < 100; i++) {
                            if (j == artbook[i].bnum) {
                                ml0[ML_BOOK].post[0] = i;
                                SND_sfxplay2d_inst(0x108, 0, 256, 0);
                                _reset(mt, ml, ml0, cnf);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
BOOK_ctrl

Moves the book towards the position, size and colour in its entry once per tick.
Checks for input once per call when the book has control. Returns 0 even if the player asks to close the book.
================
*/
int BOOK_ctrl(void *menu, void *mlist, int tick)
{
    BOOK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BOOK];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
BOOK_ctrl_close

Fades the book out. Returns 0 during the fade and 1 once the menu is gone.
================
*/
int BOOK_ctrl_close(void *menu, void *mlist, int tick)
{
    BOOK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BOOK];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        BOOK_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
BOOK_draw

Draws the open book and its text using the cover menu's textures for the pages.
Always returns 0, even when the book is transparent or the textures are unavailable.
================
*/
int BOOK_draw(void *menu, void *mlist, int tick)
{
    BOOK *mt = menu;
    MENULIST *ml0 = mlist;
    ARTBOOK *pg = mt->pg;
    GAMECNF *cnf = pWorld->cnf;
    MENU *node;
    FontContainer *fp;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    node = ml0[ML_BOOKC].ut;
    if (!node) {
        node = ml0[ML_BOOKC].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }

    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 1), -306 * 16, -178 * 8);
        TXS_updvtx(&mt->v[564], &mt->m.nf, MENU_TEXTURE(node, 6), -285 * 16, -161 * 8);
        TXS_updvtx(&mt->v[762], &mt->m.nf, MENU_TEXTURE(node, 7), 236 * 16, -161 * 8);
        TXS_updvtx(&mt->v[960], &mt->m.nf, MENU_TEXTURE(node, 2), -273 * 16, -161 * 8);
        TXS_updvtx(&mt->v[1288], &mt->m.nf, MENU_TEXTURE(node, 3), -1 * 16, -161 * 8);
        TXS_updvtx(&mt->v[1656], &mt->m.nf, MENU_TEXTURE(node, 4), -80 * 16, -128 * 8);
        TXS_updvtx(&mt->v[1676], &mt->m.nf, MENU_TEXTURE(node, 8), -248 * 16, 72 * 8);
    }

    // Turning a page can change the layout even when the book stays still.
    switch (pg->ptype) {
    case 0:
        TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, -81 * 8);
        TXS_updvtx(&mt->v[1864], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, 7 * 8);
        break;
    case 1:
        TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, -90 * 8);
        TXS_updvtx(&mt->v[1864], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, 16 * 8);
        break;
    case 2:
        TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, -99 * 8);
        break;
    case 3:
        TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(node, 5), 20 * 16, 16 * 8);
        break;
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 1), rgba);
    GRBAT_set_txs(&mt->v[564], MENU_TEXTURE(node, 6), rgba);
    GRBAT_flush();

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs(&mt->v[762], MENU_TEXTURE(node, 7), rgba);
    GRBAT_set_txs(&mt->v[960], MENU_TEXTURE(node, 2), rgba);
    GRBAT_set_txs(&mt->v[1288], MENU_TEXTURE(node, 3), rgba);
    GRBAT_set_txs(&mt->v[1676], MENU_TEXTURE(node, 8), rgba);

    // The fairy's own flag is separate from the flags that reveal the page text.
    if (GCNF_FLAG(cnf, ml0[ML_BOOK].post[0])) {
        GRBAT_set_txs(&mt->v[1656], MENU_TEXTURE(node, 4), rgba);
    }

    switch (pg->ptype) {
    case 0:
    case 1:
        GRBAT_set_txs(&mt->v[1808], MENU_TEXTURE(node, 5), rgba);
        GRBAT_set_txs(&mt->v[1864], MENU_TEXTURE(node, 5), rgba);
        break;
    case 2:
    case 3:
        GRBAT_set_txs(&mt->v[1808], MENU_TEXTURE(node, 5), rgba);
        break;
    }
    GRBAT_flush();

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
BOOK_dispat

Handles commands in the fairy book's menu entry.
Creating or showing an existing book refreshes the page or cover selected by post[0].
================
*/
void BOOK_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    BOOK *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = BOOK_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            BOOK_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            BOOK_kill(mt);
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
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = BOOK_create(root);
        }
        break;
    }
}
