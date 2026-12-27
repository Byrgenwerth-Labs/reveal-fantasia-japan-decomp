// bkfairy.c -- the fairy book's index by number or name

#include "common.h"

static UINT8 *_qqqq = "？？？？";    // the name of a fairy the player hasn't identified yet

/*
================
_position

Fills in the index's default position, size and colour where the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8000;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8030;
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
_reset

Sorts the fairies by book number and by name. The cursor starts on the fairy
whose page is open, or on the first entry if no page is open.
================
*/
static void _reset(BKFY *mt, MENULIST *ml, MENULIST *ml0, GAMECNF *cnf)
{
    int i;
    int j;
    int k;
    UINT64 n1;
    UINT64 n2;

    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    for (i = 0; i < 100; i++) {
        n1 = artbook[i].bnum;
        for (j = i; j; j--) {
            n2 = mt->wkeynum[j - 1];
            if (n2 < n1) {
                break;
            }
        }
        for (k = i; k > j; k--) {
            mt->w2dnum[k] = mt->w2dnum[k - 1];
            mt->wkeynum[k] = mt->wkeynum[k - 1];
        }
        mt->w2dnum[j] = i;
        mt->wkeynum[j] = n1;

        // Pack eight bytes with the first one most significant so the names sort in byte order.
        n1 = (artbook[i].name[7] | (artbook[i].name[6] << 8)) |
                ((UINT32) (artbook[i].name[5] | (artbook[i].name[4] << 8)) << 16) |
                ((UINT64) ((artbook[i].name[3] | (artbook[i].name[2] << 8)) |
                        ((artbook[i].name[1] | (artbook[i].name[0] << 8)) << 16)) << 32);
        for (j = i; j; j--) {
            n2 = mt->wkeylet[j - 1];
            if (n2 < n1) {
                break;
            }
        }
        for (k = i; k > j; k--) {
            mt->w2dlet[k] = mt->w2dlet[k - 1];
            mt->wkeylet[k] = mt->wkeylet[k - 1];
        }
        mt->w2dlet[j] = i;
        mt->wkeylet[j] = n1;
    }

    // The guide marks number order with 0x10 and name order with 0x20.
    j = 0;
    if (ml->post[1]) {
        ml0[ML_BKMANUAL].post[0] |= 0x20;
        ml0[ML_BKMANUAL].post[0] &= ~0x10;
        for (i = 0; i < 100; i++) {
            if (mt->w2dlet[i] == ml0[ML_BOOK].post[0]) {
                j = i;
            }
        }
    } else {
        ml0[ML_BKMANUAL].post[0] |= 0x10;
        ml0[ML_BKMANUAL].post[0] &= ~0x20;
        for (i = 0; i < 100; i++) {
            if (mt->w2dnum[i] == ml0[ML_BOOK].post[0]) {
                j = i;
            }
        }
    }
    mt->curx = j / 10;
    mt->cury = j % 10;
    BKFY_updatetext(mt, ml0, pWorld->font, cnf);
}

/*
================
BKFY_create

Replaces any previous fairy index and returns the new menu under elte.
The index entry's post[1] selects book number order at 0 and name order at 1.
================
*/
void *BKFY_create(void *elte)
{
    BKFY *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_BKFAIRY];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        BKFY_kill(ml->lut);
    }
    mt = MENU_const(sizeof(BKFY));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);
    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = ml->x;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = 0;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 514, 234, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;

    mt->m.ctrl = BKFY_ctrl;
    mt->m.draw = BKFY_draw;
    mt->fct = 0;
    _reset(mt, ml, ml0, cnf);
    return mt;
}

/*
================
BKFY_close

Starts the closing animation. The menu closes when it finishes fading out.
================
*/
void BKFY_close(void *menu)
{
    ((MENU *) menu)->ctrl = BKFY_ctrl_close;
}

/*
================
BKFY_kill

Releases the text and closes the index immediately, even during a fade
================
*/
void BKFY_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_BKFAIRY];

    FNT_relcell(&((BKFY *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
BKFY_updatetext

Fills the two columns on the cursor's page. Entries with no flags stay blank.
Other entries show the book number and either the fairy's name or question marks.
================
*/
void BKFY_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    BKFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BKFAIRY];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT32 args[16];
    int i;
    int j;
    int k;

    FNT_relcell(wv);

    mt->at.r0 = 32;
    mt->at.r1 = 106;
    mt->at.g0 = 19;
    mt->at.g1 = 63;
    mt->at.b0 = 10;
    mt->at.b1 = 32;
    mt->at.w = 192;
    mt->at.h = 192;

    // The fairy flags start at bit 6400. The first of each group of 16 reveals the name.
    k = (mt->curx / 2) * 20;
    ap->y = 9 * 8;
    if (ml->post[1]) {
        for (i = 0; i < 10; i++) {
            j = mt->w2dlet[k + i];
            if (GCNF_FLAG(cnf, 6400 + j * 16)) {
                ap->x = 17 * 16;
                FNT_str(fp, ap, 1, artbook[j].name);
                ap->x = 182 * 16;
                args[0] = artbook[j].bnum + 1;
                FNT_printf(fp, ap, 1, "%3d", args);
            } else if (((UINT16 *) cnf->f)[400 + j]) {
                ap->x = 17 * 16;
                FNT_str(fp, ap, 1, _qqqq);
                ap->x = 182 * 16;
                args[0] = artbook[j].bnum + 1;
                FNT_printf(fp, ap, 1, "%3d", args);
            }

            j = mt->w2dlet[k + 10 + i];
            if (GCNF_FLAG(cnf, 6400 + j * 16)) {
                ap->x = 272 * 16;
                FNT_str(fp, ap, 1, artbook[j].name);
                ap->x = 437 * 16;
                args[0] = artbook[j].bnum + 1;
                FNT_printf(fp, ap, 1, "%3d", args);
            } else if (((UINT16 *) cnf->f)[400 + j]) {
                ap->x = 272 * 16;
                FNT_str(fp, ap, 1, _qqqq);
                ap->x = 437 * 16;
                args[0] = artbook[j].bnum + 1;
                FNT_printf(fp, ap, 1, "%3d", args);
            }
            ap->y += 22 * 8;
        }
    } else {
        for (i = 0; i < 10; i++) {
            j = mt->w2dnum[k + i];
            if (GCNF_FLAG(cnf, 6400 + j * 16)) {
                ap->x = 17 * 16;
                args[0] = artbook[j].bnum + 1;
                args[1] = (UINT32) artbook[j].name;
                FNT_printf(fp, ap, 1, "%3d %s", args);
            } else if (((UINT16 *) cnf->f)[400 + j]) {
                ap->x = 17 * 16;
                args[0] = artbook[j].bnum + 1;
                args[1] = (UINT32) _qqqq;
                FNT_printf(fp, ap, 1, "%3d %s", args);
            }

            j = mt->w2dnum[k + 10 + i];
            if (GCNF_FLAG(cnf, 6400 + j * 16)) {
                ap->x = 272 * 16;
                args[0] = artbook[j].bnum + 1;
                args[1] = (UINT32) artbook[j].name;
                FNT_printf(fp, ap, 1, "%3d %s", args);
            } else if (((UINT16 *) cnf->f)[400 + j]) {
                ap->x = 272 * 16;
                args[0] = artbook[j].bnum + 1;
                args[1] = (UINT32) _qqqq;
                FNT_printf(fp, ap, 1, "%3d %s", args);
            }
            ap->y += 22 * 8;
        }
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
_ctrl_comm

Moves the cursor and keeps it on the same fairy when the shoulder buttons
change the order. Cross returns to the book. Circle opens the selected page
unless the entry is blank.
================
*/
static void _ctrl_comm(BKFY *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_BKFAIRY];
    int i;
    int j;
    int k;
    int m;
    int n;

    if (ml->ctrl) {
        int pd = Pad0->trigger;

        if (PAD_dir_a2d(Pad0, mt->stick, cnf->press)) {
            pd &= ~(SCE_PADLup | SCE_PADLright | SCE_PADLdown | SCE_PADLleft);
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
        Pad0->trigger &= 0x600;

        // Refresh the text only when the order or the page changes.
        m = 0;
        if ((pd & (SCE_PADR1 | SCE_PADR2)) && ml->post[1] == 0) {
            ml->post[1] = 1;
            m |= 1;
            ml0[ML_BKMANUAL].post[0] |= 0x20;
            ml0[ML_BKMANUAL].post[0] &= ~0x10;
            ml0[ML_BKMANUAL].cmd = MLC_SHOW;
            n = mt->w2dnum[mt->cury + mt->curx * 10];
            for (i = j = 0; i < 100; i++) {
                if (mt->w2dlet[i] == n) {
                    j = i;
                }
            }
            mt->curx = j / 10;
            mt->cury = j % 10;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        } else if ((pd & (SCE_PADL1 | SCE_PADL2)) && ml->post[1] == 1) {
            ml->post[1] = 0;
            m |= 1;
            ml0[ML_BKMANUAL].post[0] |= 0x10;
            ml0[ML_BKMANUAL].post[0] &= ~0x20;
            ml0[ML_BKMANUAL].cmd = MLC_SHOW;
            n = mt->w2dlet[mt->cury + mt->curx * 10];
            for (i = j = 0; i < 100; i++) {
                if (mt->w2dnum[i] == n) {
                    j = i;
                }
            }
            mt->curx = j / 10;
            mt->cury = j % 10;
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        k = 0;
        if (pd & SCE_PADLdown) {
            mt->cury = (mt->cury + 1) % 10;
            k |= 1;
        } else if (pd & SCE_PADLup) {
            mt->cury = (mt->cury + 9) % 10;
            k |= 1;
        }

        n = mt->curx / 2;
        if (pd & SCE_PADLright) {
            mt->curx = (mt->curx + 1) % 10;
            k |= 1;
        } else if (pd & SCE_PADLleft) {
            mt->curx = (mt->curx + 9) % 10;
            k |= 1;
        }
        if (n != mt->curx / 2) {
            m |= 1;
        }
        if (m) {
            BKFY_updatetext(mt, ml0, pWorld->font, cnf);
        }
        if (k) {
            SND_sfxplay2d_inst(0x106, 0, 256, 0);
        }

        if (pd & SCE_PADRdown) {
            ml0[ML_BKFAIRY].cmd = MLC_HIDE;
            ml0[ML_BKMANUAL].cmd = MLC_SHOW;
            ml0[ML_BKMANUAL].post[0] = 0x01 | 0x02;
            ml0[ML_BOOK].ctrl = 1;
            ml0[ML_BKFAIRY].ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            k = ml->post[1] ? mt->w2dlet[mt->cury + mt->curx * 10] : mt->w2dnum[mt->cury + mt->curx * 10];

            if (((UINT16 *) cnf->f)[400 + k]) {
                ml0[ML_BKFAIRY].cmd = MLC_HIDE;
                ml0[ML_BKMANUAL].cmd = MLC_SHOW;
                ml0[ML_BKMANUAL].post[0] = 0x01 | 0x02;
                ml0[ML_BOOK].post[0] = k;
                ml0[ML_BOOKC].cmd = MLC_HIDE;
                ml0[ML_BOOK].cmd = MLC_SHOW;
                ml0[ML_BOOK].ctrl = 1;
                ml0[ML_BKFAIRY].ctrl = 0;
                SND_sfxplay2d_inst(0x100, 0, 256, 0);
            } else {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
            }
        }
    }
}

/*
================
BKFY_ctrl

Updates the index animation and handles input while the player controls it.
Returns 0 to keep the menu open.
================
*/
int BKFY_ctrl(void *menu, void *mlist, int tick)
{
    BKFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BKFAIRY];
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
BKFY_ctrl_close

Shrinks the fairy index as it fades out. Returns 0 while it is visible and 1 once the menu has closed.
================
*/
int BKFY_ctrl_close(void *menu, void *mlist, int tick)
{
    BKFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_BKFAIRY];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 2);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        BKFY_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
BKFY_draw

Draws the index using the book's background texture. The selected entry
pulses while the player controls the index. Returns 0 even if there is
nothing to draw.
================
*/
int BKFY_draw(void *menu, void *mlist, int tick)
{
    BKFY *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_BKFAIRY];
    MENUROOT *node;
    FontContainer *fp;
    int alp;

    if (mt->m.nf.a) {
        UINT32 rgba;
        UINT32 rgbat;

        node = ml0[ML_BOOKC].ut;
        if (!node) {
            node = ml0[ML_BOOKC].lut;
            if (!node) {
                return 0;
            }
        }
        fp = pWorld->font;
        mt->wv.nf = mt->m.nf;
        alp = mt->m.nf.a;

        if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
            TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 12), -257 * 16, -117 * 8);
        }
        if (ml->ctrl) {
            TXS_updvtx2(&mt->v[450], &mt->m.nf, (mt->curx & 1) ? 11 * 16 : -244 * 16,
                    (mt->cury * 22 + 9) * 8 - 117 * 8, 233 * 16, 22 * 8);
        }

        rgba = FLD_RGBA(mt->m.nf);
        rgbat = 0xFFFFFF;
        if (mt->fct & 0x10) {
            rgbat |= (40 + (16 - (mt->fct & 0xF)) * 4) << 24;
        } else {
            rgbat |= (40 + (mt->fct & 0xF) * 4) << 24;
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 12), rgba);
        if (ml->ctrl) {
            GRBAT_set_fa(&mt->v[450], GRB_RECT, rgbat, alp);
        }
        GRBAT_flush();

        FNT_renderwin(fp, &mt->wv, &mt->at);
    }
    return 0;
}

/*
================
BKFY_dispat

Handles commands for the fairy index. Creating or showing it again puts the cursor back on the book's current entry.
================
*/
void BKFY_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    BKFY *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
            _reset(mt, ml, root->ml, pWorld->cnf);
        } else {
            ml->ut = BKFY_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            BKFY_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            BKFY_kill(mt);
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
            ml->ut = BKFY_create(root);
        }
        break;
    }
}
