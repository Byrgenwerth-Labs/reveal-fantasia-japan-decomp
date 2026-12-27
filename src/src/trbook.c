// trbook.c -- the book page for a fairy's birth or evolution

#include "common.h"

/*
================
_position

Fills in the book's default position, size and colour where the caller left them out.
Clears the entry's flags once it has used them.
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

Refreshes the text on the current page
================
*/
static void _reset(TBOK *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
    TBOK_updatetext(mt, ml0, pWorld->font, cnf);
}

/*
================
TBOK_create

Replaces any open book with the page selected by post[0] of ML_TRFAIRY.
Requests the matching illustration and returns the new book menu under elte.
================
*/
void *TBOK_create(void *elte)
{
    TBOK *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_TRBOOK];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        TBOK_kill(ml->lut);
    }
    mt = MENU_const(sizeof(TBOK));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[8]);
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 612, 356, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 0;
    mt->wv.lwait = 0;

    mt->m.ctrl = TBOK_ctrl;
    mt->m.draw = TBOK_draw;

    mt->pg = &artbook[ml0[ML_TRFAIRY].post[0]];
    TBOK_updatetext(mt, ml0, pWorld->font, cnf);

    ml0[ML_ILLUST].cmd = MLC_CREATE;
    ml0[ML_ILLUST].post[0] = 1;
    ml0[ML_ILLUST].post[1] = ml0[ML_TRFAIRY].post[0];
    ml0[ML_ILLUST].post[2] = 1;
    return mt;
}

/*
================
TBOK_close

Closes the book immediately, skipping the fade in TBOK_ctrl_close
================
*/
void TBOK_close(void *menu)
{
    TBOK_kill(menu);
}

/*
================
TBOK_kill

Releases the text and removes the book. Asks the illustration menu to remove the picture.
================
*/
void TBOK_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;
    MENULIST *ml = &ml0[ML_TRBOOK];

    FNT_relcell(&((TBOK *) menu)->wv);
    ml0[ML_ILLUST].cmd = MLC_KILL;
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
TBOK_updatetext

Lays out the page number and the fairy's name. Birth pages list two materials, while evolution
pages list one material and the required fairy form. Both show the AP cost and the fairy's story.
================
*/
void TBOK_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    TBOK *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    ARTBOOK *pg = mt->pg;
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

    // The printed number starts at 1 and gains a digit on pages 10 and 100.
    if (pg->bnum < 9) {
        ap->x = 82 * 16;
    } else if (pg->bnum < 99) {
        ap->x = 75 * 16;
    } else {
        ap->x = 67 * 16;
    }
    ap->y = 58 * 8;
    FNT_str(fp, ap, 1, STR_dec2str(buf, pg->bnum + 1, 0, 0));

    mt->at.r0 = 200;
    mt->at.r1 = 40;
    mt->at.g0 = 200;
    mt->at.g1 = 40;
    mt->at.b0 = 200;
    mt->at.b1 = 40;
    mt->at.w = 256;
    ap->x = (170 - STR_length(pg->name, 1) * 5) * 16;
    ap->y = 274 * 8;
    mt->at.sx = 1;
    mt->at.sy = 1;
    mt->at.f = 0x13;
    FNT_str(fp, ap, 1, pg->name);
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.f = 0x11;

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;

    switch (pg->ptype) {
    case 0:    // Birth
        mt->at.w = 217;
        ap->x = 326 * 16;
        ap->y = 42 * 8;
        FNT_str(fp, ap, 1, pg->stxt);
        mt->at.w = 256;
        ap->x = 346 * 16;
        ap->y = 66 * 8;
        FNT_str(fp, ap, 1, "消費ＡＰ＝");
        mt->at.w = 192;
        ap->x = 461 * 16;
        FNT_str(fp, ap, 1, STR_dec2str(buf, pg->ap, 2, 0));

        mt->at.w = 256;
        ap->x = 326 * 16;
        ap->y = 106 * 8;
        FNT_str(fp, ap, 1, "誕生に必要なマテリアル");
        ap->x = 346 * 16;
        ap->y = 130 * 8;
        FNT_str(fp, ap, 1, mater[pg->mat[0]].name);
        ap->x = 346 * 16;
        ap->y = 154 * 8;
        FNT_str(fp, ap, 1, mater[pg->mat[1]].name);

        ap->x = 326 * 16;
        ap->y = 194 * 8;
        // The extra backslash escapes the second byte of ソ in Shift-JIS.
        FNT_str(fp, ap, 1, "エピソ\ード");
        ap->x = 346 * 16;
        ap->y = 218 * 8;
        ap->ind = 346 * 16;
        ap->end = 546 * 16;
        FNT_str(fp, ap, 1, pg->etxt[0]);
        ap->ind = 0;
        ap->end = 612 * 16;
        break;
    case 1:    // Evolution
        mt->at.w = 217;
        ap->x = 326 * 16;
        ap->y = 42 * 8;
        FNT_str(fp, ap, 1, pg->stxt);
        mt->at.w = 256;
        ap->x = 346 * 16;
        ap->y = 66 * 8;
        FNT_str(fp, ap, 1, "消費ＡＰ＝");
        mt->at.w = 192;
        ap->x = 461 * 16;
        FNT_str(fp, ap, 1, STR_dec2str(buf, pg->ap, 2, 0));

        mt->at.w = 256;
        ap->x = 326 * 16;
        ap->y = 92 * 8;
        FNT_str(fp, ap, 1, "進化に必要なマテリアル");
        ap->x = 346 * 16;
        ap->y = 116 * 8;
        FNT_str(fp, ap, 1, mater[pg->mat[0]].name);
        ap->x = 326 * 16;
        ap->y = 144 * 8;
        FNT_str(fp, ap, 1, "進化に必要な妖精形態");
        ap->x = 346 * 16;
        ap->y = 168 * 8;
        FNT_str(fp, ap, 1, eqfairy[pg->base].name);

        ap->x = 326 * 16;
        ap->y = 198 * 8;
        FNT_str(fp, ap, 1, "エピソ\ード");
        ap->x = 346 * 16;
        ap->y = 222 * 8;
        ap->ind = 346 * 16;
        ap->end = 546 * 16;
        FNT_str(fp, ap, 1, pg->etxt[0]);
        ap->ind = 0;
        ap->end = 612 * 16;
        break;
    }

    // Make the whole page ready to draw at once.
    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
TBOK_ctrl

Moves the book towards the position, size and colour in its menu entry.
Returns 0 to keep the book open.
================
*/
int TBOK_ctrl(void *menu, void *mlist, int tick)
{
    TBOK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRBOOK];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL);
    }
    ml->f = 0;
    return 0;
}

/*
================
TBOK_ctrl_close

Fades the book out. Returns 0 while the book is visible and 1 once it has closed.
================
*/
int TBOK_ctrl_close(void *menu, void *mlist, int tick)
{
    TBOK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRBOOK];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        TBOK_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
TBOK_draw

Draws the book and its text unless the book is fully transparent.
The illustration has its own menu. Always returns 0.
================
*/
int TBOK_draw(void *menu, void *mlist, int tick)
{
    TBOK *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRBOOK];    // guess: nothing reads it
    ARTBOOK *pg = mt->pg;
    FontContainer *fp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    fp = pWorld->font;
    mt->wv.nf = mt->m.nf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        // Texture positions are relative to the centre of the 612 by 356 spread.
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -306 * 16, -178 * 8);
        TXS_updvtx(&mt->v[564], &mt->m.nf, MENU_TEXTURE(menu, 6), -285 * 16, -161 * 8);
        TXS_updvtx(&mt->v[762], &mt->m.nf, MENU_TEXTURE(menu, 7), 236 * 16, -161 * 8);
        TXS_updvtx(&mt->v[960], &mt->m.nf, MENU_TEXTURE(menu, 2), -273 * 16, -161 * 8);
        TXS_updvtx(&mt->v[1288], &mt->m.nf, MENU_TEXTURE(menu, 3), -16, -161 * 8);
        TXS_updvtx(&mt->v[1676], &mt->m.nf, MENU_TEXTURE(menu, 8), -248 * 16, 72 * 8);

        switch (pg->ptype) {
        case 0:    // Birth
            TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(menu, 5), 20 * 16, -81 * 8);
            TXS_updvtx(&mt->v[1864], &mt->m.nf, MENU_TEXTURE(menu, 5), 20 * 16, 7 * 8);
            break;
        case 1:    // Evolution
            TXS_updvtx(&mt->v[1808], &mt->m.nf, MENU_TEXTURE(menu, 5), 20 * 16, -90 * 8);
            TXS_updvtx(&mt->v[1864], &mt->m.nf, MENU_TEXTURE(menu, 5), 20 * 16, 16 * 8);
            break;
        }
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
        GRBAT_set_txs(&mt->v[564], MENU_TEXTURE(menu, 6), rgba);
        GRBAT_flush();

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(&mt->v[762], MENU_TEXTURE(menu, 7), rgba);
        GRBAT_set_txs(&mt->v[960], MENU_TEXTURE(menu, 2), rgba);
        GRBAT_set_txs(&mt->v[1288], MENU_TEXTURE(menu, 3), rgba);
        GRBAT_set_txs(&mt->v[1676], MENU_TEXTURE(menu, 8), rgba);

        switch (pg->ptype) {
        case 0:
        case 1:
            GRBAT_set_txs(&mt->v[1808], MENU_TEXTURE(menu, 5), rgba);
            GRBAT_set_txs(&mt->v[1864], MENU_TEXTURE(menu, 5), rgba);
            break;
        }
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
TBOK_dispat

Handles commands in the book's menu entry. Creating or showing a book that is already open
refreshes the text on the same page.
================
*/
void TBOK_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    TBOK *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = TBOK_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            TBOK_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            TBOK_kill(mt);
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
            ml->ut = TBOK_create(root);
        }
        break;
    }
}
