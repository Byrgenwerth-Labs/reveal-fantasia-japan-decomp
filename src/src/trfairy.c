// trfairy.c -- the menu for choosing a fairy to create from materials

#include "common.h"

/*
================
_position

Supplies defaults for the fairy list's position, size and colour wherever the caller left them unset
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x7FF0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8008;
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
TRFY_create

Opens the fairy list as a child of elte and returns the new menu.
Reopening the list during a fade closes the old one immediately.
================
*/
void *TRFY_create(void *elte)
{
    TRFY *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_TRFAIRY];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        TRFY_kill(ml->lut);
    }
    mt = MENU_const(sizeof(TRFY));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    MENU_loadtex(mt, &menutexdata[4]);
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

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 279, 302, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sy = mt->at.sx = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 16 * 8;
    mt->wv.y1 = 292 * 8;

    mt->fct = 0;
    mt->m.ctrl = TRFY_ctrl;
    mt->m.draw = TRFY_draw;

    TRFY_updatetext(mt, ml0, pWorld->font, cnf);
    return mt;
}

/*
================
TRFY_close

Starts the closing animation and leaves the list on screen until it fades out
================
*/
void TRFY_close(void *menu)
{
    ((MENU *) menu)->ctrl = TRFY_ctrl_close;
}

/*
================
TRFY_kill

Releases the text and closes the fairy list immediately, even during a fade
================
*/
void TRFY_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_TRFAIRY];

    FNT_relcell(&((TRFY *) menu)->wv);
    ml->lut = NULL;
    MENU_close(menu);
}

/*
================
TRFY_updatetext

Lists the fairies the player has unlocked but has yet to create, even if materials are missing.
An evolution appears only if the player has its base fairy. The cursor stays on the same row if it still exists.
================
*/
void TRFY_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    TRFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRFAIRY];
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    int i;
    int j;

    // Flag i records ownership. The second bit in each group of 16 starting at 6400 unlocks the entry.
    for (j = 0, i = 0; i < 30; i++) {
        if (GCNF_FLAG(cnf, i)) {
            continue;
        }
        if (!GCNF_FLAG(cnf, 6401 + i * 16)) {
            continue;
        }
        if (artbook[i].base >= 0) {
            if (!GCNF_FLAG(cnf, artbook[i].base)) {
                continue;
            }
        }
        mt->w2d[j] = i;
        j++;
    }

    mt->maxw = j;
    ml->pos[0] = mt->maxw ? MIN(ml->pos[0], mt->maxw - 1) : 0;

    FNT_relcell(wv);
    ap->y = 16 * 8;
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
        FNT_str(fp, ap, 1, eqfairy[mt->w2d[i]].name);
        FNT_cr(fp, ap);
    }

    do {
        FNT_updatewin(fp, wv, ap, 1);
    } while (!(wv->f & 1));
}

/*
================
TRFY_enforce

Spends the materials for the chosen fairy and returns 1 on success. The player keeps the base fairy when creating an evolution.
Returns 0 without spending anything if the player cancelled or a requirement is missing.
================
*/
int TRFY_enforce(void)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &pWorld->menu->ml[ML_TRFAIRY];

    if (ml->post[1] != 1) {
        return 0;
    }
    if (!cnf->mater[ml->post[3]]) {
        return 0;
    }

    // post[4] names a second material for an ordinary fairy or the base fairy for an evolution.
    switch (ml->post[2]) {
    case 0:
        if (!cnf->mater[ml->post[4]]) {
            return 0;
        }
        cnf->mater[ml->post[4]]--;
        break;
    case 1:
        if (!GCNF_FLAG(cnf, ml->post[4])) {
            return 0;
        }
        break;
    }

    cnf->mater[ml->post[3]]--;
    GCNF_SETFLAG(cnf, ml->post[0]);
    return 1;
}

/*
================
_ctrl_comm

Scrolls the list and records the chosen fairy in post[0] for the script.
The script gets 0 in post[1] on cancel, 1 if the fairy can be created or 2 if a requirement is missing.
Confirming an empty list counts as cancelling.
================
*/
static void _ctrl_comm(TRFY *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_TRFAIRY];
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
        Pad0->trigger &= 0x0600;

        if (mt->maxw) {
            if (pd & SCE_PADLdown) {
                ml->pos[0] = (ml->pos[0] + 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }

            if (mt->maxw <= 10) {
                mt->homew = 0;
            } else {
                // Keep two rows above and below the cursor, then fit the ten visible rows within the list.
                n = mt->homew;
                n = MIN(MAX(n, ml->pos[0] - 7), ml->pos[0] - 2);
                n = MIN(MAX(n, 0), mt->maxw - 10);
                mt->homew = n;
            }
        } else {
            mt->homew = 0;
        }
        mt->wv.sy = mt->homew * (28 * 8);

        if (pd & SCE_PADRdown) {
            ml->post[1] = 0;
            ml->ctrl = 0;
            SND_sfxplay2d_inst(0x102, 0, 256, 0);
        } else if (pd & SCE_PADRright) {
            if (mt->maxw) {
                n = mt->w2d[ml->pos[0]];
                ml->post[0] = n;

                if (artbook[n].ptype) {
                    ml->post[2] = 1;
                    ml->post[3] = artbook[n].mat[0];
                    ml->post[4] = artbook[n].base;
                    ml->post[1] = cnf->mater[artbook[n].mat[0]] && GCNF_FLAG(cnf, artbook[n].base) ? 1 : 2;
                } else {
                    ml->post[2] = 0;
                    ml->post[3] = artbook[n].mat[0];
                    ml->post[4] = artbook[n].mat[1];
                    ml->post[1] = cnf->mater[artbook[n].mat[0]] && cnf->mater[artbook[n].mat[1]] ? 1 : 2;
                }

                ml->ctrl = 0;
                SND_sfxplay2d_inst(0x100, 0, 256, 0);
            } else {
                ml->post[1] = 0;
                ml->ctrl = 0;
                SND_sfxplay2d_inst(0x102, 0, 256, 0);
            }
        }
    }
}

/*
================
TRFY_ctrl

Animates the list for the elapsed ticks and reads input once if the list has control.
Always returns 0 so the list stays open after the player makes a choice.
================
*/
int TRFY_ctrl(void *menu, void *mlist, int tick)
{
    TRFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRFAIRY];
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
TRFY_ctrl_close

Shrinks the fairy list as it fades out. Returns 0 during the fade and 1 when it closes.
================
*/
int TRFY_ctrl_close(void *menu, void *mlist, int tick)
{
    TRFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRFAIRY];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 2);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        TRFY_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
TRFY_draw

Draws the fairy list with arrows pointing to names above or below the visible rows.
The selected row pulses while the player has control. Always returns 0.
================
*/
int TRFY_draw(void *menu, void *mlist, int tick)
{
    TRFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_TRFAIRY];
    MENUROOT *root;
    FontContainer *fp;
    int cury = (ml->pos[0] - mt->homew) * (28 * 8) + 14 * 8;
    int alp;
    int udf;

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
        if (mt->homew < mt->maxw - 10) {
            udf |= 2;
        }
    } else {
        udf = 0;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    // The menu position is the centre of the 279 by 302 window.
    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(menu, 1), -279 * 16 / 2, -302 * 8 / 2);
    }
    if (mt->maxw && ml->ctrl) {
        TXS_updvtx2(&mt->v[290], &mt->m.nf, 34 * 16 - 279 * 16 / 2, cury - 302 * 8 / 2, 208 * 16, 28 * 8);
    }
    if (udf & 1) {
        TXS_updvtx(&mt->v[292], &mt->m.nf, MENU_TEXTURE(root, 15), 243 * 16 - 279 * 16 / 2, -8 * 8 - 302 * 8 / 2);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[294], &mt->m.nf, MENU_TEXTURE(root, 16), 243 * 16 - 279 * 16 / 2, 292 * 8 - 302 * 8 / 2);
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);
        UINT32 rgbat = 0xFFFFFF;

        // The highlight brightens for 16 ticks and dims for the next 16.
        if (mt->fct & 0x10) {
            rgbat |= (40 + 4 * (16 - (mt->fct & 0xF))) << 24;
        } else {
            rgbat |= (40 + 4 * (mt->fct & 0xF)) << 24;
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(menu, 1), rgba);
        if (mt->maxw && ml->ctrl) {
            GRBAT_set_fa(&mt->v[290], GRB_RECT, rgbat, alp);
        }
        if (udf & 1) {
            GRBAT_set_txs(&mt->v[292], MENU_TEXTURE(root, 15), rgba);
        }
        if (udf & 2) {
            GRBAT_set_txs(&mt->v[294], MENU_TEXTURE(root, 16), rgba);
        }
        GRBAT_flush();
    }

    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
TRFY_dispat

Handles commands for the fairy list. Showing the list opens it if necessary.
A create command on an open list reapplies the defaults and keeps the current list.
================
*/
void TRFY_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    TRFY *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = TRFY_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            TRFY_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            TRFY_kill(mt);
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
            ml->ut = TRFY_create(root);
        }
        break;
    }
}
