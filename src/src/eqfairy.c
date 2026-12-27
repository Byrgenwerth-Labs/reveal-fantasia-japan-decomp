// eqfairy.c -- the menu for assigning fairies to R1 and R2

#include "common.h"

/*
================
_position

Supplies defaults for any part of the fairy list's position, size or colour the caller left unset
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8010;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8158;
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
EQFY_create

Opens the fairy list for R1 or R2 and returns the new menu under elte.
The cursor starts on the selected button's fairy if it is listed, or on the first row otherwise.
================
*/
void *EQFY_create(void *elte)
{
    EQFY *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &ml0[ML_EQFAIRY];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        EQFY_kill(ml->lut);
    }
    mt = MENU_const(sizeof(EQFY));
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
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 564, 302, 20, 24, 640, 224, 0, 0);
    mt->at.ref = 1;
    mt->at.w = 256;
    mt->at.h = 256;
    mt->at.f = 0x11;
    mt->at.sx = -1;
    mt->at.sy = -1;
    mt->at.gy = 4;
    mt->wv.lwait = 0;
    mt->wv.y0 = 20 * 16;
    mt->wv.y1 = 146 * 16;

    mt->fct = 0;
    mt->m.ctrl = EQFY_ctrl;
    mt->m.draw = EQFY_draw;

    EQFY_updatetext(mt, ml0, pWorld->font, cnf);
    {
        int i;
        int j = mt->maxw;
        int k = 0;
        int l;
        int e1;
        int e2;
        int r1 = -1;
        int r2 = -1;

        // A button stores the fairy number plus one so that zero means empty.
        l = cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]] - 1;
        e1 = cnf->eqfairy[0] - 1;
        e2 = cnf->eqfairy[1] - 1;
        for (i = 0; i < j; i++) {
            if (mt->w2d[i] == l) {
                k = i;
            }
            if (mt->w2d[i] == e1) {
                r1 = i;
            }
            if (mt->w2d[i] == e2) {
                r2 = i;
            }
        }

        ml->pos[0] = k;
        ml->pos[1] = mt->w2d[k];
        mt->homew = MAX(i - 3, 0);    // BUG: i is the number of fairies here, not the place of the chosen one (k)
        mt->eqp[0] = r1;
        mt->eqp[1] = r2;
    }
    return mt;
}

/*
================
EQFY_close

Starts the closing animation. The menu frees the list when the fade ends.
================
*/
void EQFY_close(void *menu)
{
    ((MENU *) menu)->ctrl = EQFY_ctrl_close;
}

/*
================
EQFY_kill

Frees the fairy list and its text immediately, even during the closing animation
================
*/
void EQFY_kill(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;

    FNT_relcell(&((EQFY *) menu)->wv);
    ml0[ML_EQFAIRY].lut = NULL;
    MENU_close(menu);
}

/*
================
EQFY_updatetext

Lists each fairy's name, AP cost and ability, leaving out any base form the player has replaced.
The fairy on the other button and fairies without a skill appear in a lighter colour.
================
*/
void EQFY_updatetext(void *menu, void *mlist, void *fonc, void *gcnf)
{
    EQFY *mt = menu;
    FontContainer *fp = fonc;
    FONTATTR *ap = &mt->at;
    FONTWV *wv = &mt->wv;
    GAMECNF *cnf = gcnf;
    UINT8 buf[64];
    int i;
    int j;
    int l2;

    l2 = cnf->eqfairy[((MENULIST *) mlist)[ML_SELFAIRY].pos[0] ^ 1] - 1;

    // The first 30 flags record which fairies the player has found.
    memset(buf, 0, 30);
    for (i = 0; i < 30; i++) {
        if (GCNF_FLAG(cnf, i)) {
            buf[i] = 1;
            if (artbook[i].base >= 0) {
                buf[artbook[i].base] = 0;
            }
        }
    }

    // Keep the fairy number for each row so the cursor can skip the gaps.
    for (i = j = 0; i < 30; i++) {
        if (buf[i]) {
            mt->w2d[j] = i;
            j++;
        }
        mt->maxw = j;
    }

    FNT_relcell(wv);
    ap->y = 22 * 16;
    for (i = 0; i < j; i++) {
        if (mt->w2d[i] == l2) {
            mt->at.r0 = 0x88;
            mt->at.r1 = 0xAD;
            mt->at.g0 = 0x77;
            mt->at.g1 = 0x8D;
            mt->at.b0 = 0x5A;
            mt->at.b1 = 0x65;
        } else if (!skill[mt->w2d[i]].script) {
            mt->at.r0 = 0x88;
            mt->at.r1 = 0xAD;
            mt->at.g0 = 0x77;
            mt->at.g1 = 0x8D;
            mt->at.b0 = 0x5A;
            mt->at.b1 = 0x65;
        } else {
            mt->at.r0 = 0x20;
            mt->at.r1 = 0x6A;
            mt->at.g0 = 0x13;
            mt->at.g1 = 0x3F;
            mt->at.b0 = 0x0A;
            mt->at.b1 = 0x20;
        }

        ap->x = 16 * 16;
        FNT_str(fp, ap, 1, eqfairy[mt->w2d[i]].name);
        ap->x = 212 * 16;
        mt->at.w = 192;
        FNT_str(fp, ap, 1, STR_dec2str(buf, eqfairy[mt->w2d[i]].ap, 2, 0));
        ap->x = 266 * 16;
        mt->at.w = 256;
        FNT_str(fp, ap, 1, eqfairy[mt->w2d[i]].text);
        FNT_cr(fp, ap);
    }

    mt->wv.f |= 4;
    FNT_updatewin(fp, wv, ap, 0);
}

/*
================
_ctrl_comm

Moves the cursor through the fairy list. Circle assigns the highlighted fairy or removes it if it is already on this button.
Cross cancels the choice, and trying to assign an unavailable fairy leaves the list open.
================
*/
static void _ctrl_comm(EQFY *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    MENULIST *ml = &ml0[ML_EQFAIRY];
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
        Pad0->trigger &= 0x600;

        if (mt->maxw) {
            if (pd & SCE_PADLdown) {
                ml->pos[0] = (ml->pos[0] + 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            } else if (pd & SCE_PADLup) {
                ml->pos[0] = (ml->pos[0] + mt->maxw - 1) % mt->maxw;
                SND_sfxplay2d_inst(0x106, 0, 256, 0);
            }

            if (mt->maxw <= 9) {
                mt->homew = 0;
            } else {
                // Keep the cursor in rows 3 to 7 until the nine visible rows reach either end.
                n = mt->homew;
                n = MIN(MAX(n, ml->pos[0] - 6), ml->pos[0] - 2);
                mt->homew = MIN(MAX(n, 0), mt->maxw - 9);
            }
        } else {
            mt->homew = 0;
        }
        mt->wv.sy = mt->homew * 14 * 16;

        if (pd & (SCE_PADRdown | SCE_PADRright)) {
            int cond = 0;

            if (pd & SCE_PADRdown) {
                SND_sfxplay2d_inst(0x102, 0, 256, 0);
            } else if (!mt->maxw) {
                SND_sfxplay2d_inst(0x102, 0, 256, 0);
            } else if (cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]] == mt->w2d[ml->pos[0]] + 1) {
                int of = cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]];    // our name

                cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]] = 0;
                if (of) {
                    SKILL_remove(of - 1);
                }

                // Either bar can be absent
                if (ml0[ML_R12BAR_R1].ut) {
                    R12BAR_updatetext_r1(ml0[ML_R12BAR_R1].ut, ml0, pWorld->font, cnf);
                }
                if (ml0[ML_R12BAR_R2].ut) {
                    R12BAR_updatetext_r2(ml0[ML_R12BAR_R2].ut, ml0, pWorld->font, cnf);
                }
                SND_sfxplay2d_inst(0x101, 0, 256, 0);
            } else if (cnf->eqfairy[ml0[ML_SELFAIRY].pos[0] ^ 1] == mt->w2d[ml->pos[0]] + 1) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                cond = 1;
            } else if (!skill[mt->w2d[ml->pos[0]]].script) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                cond = 1;
            } else {
                int of = cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]];

                cnf->eqfairy[ml0[ML_SELFAIRY].pos[0]] = mt->w2d[ml->pos[0]] + 1;

                if (ml0[ML_R12BAR_R1].ut) {
                    R12BAR_updatetext_r1(ml0[ML_R12BAR_R1].ut, ml0, pWorld->font, cnf);
                }
                if (ml0[ML_R12BAR_R2].ut) {
                    R12BAR_updatetext_r2(ml0[ML_R12BAR_R2].ut, ml0, pWorld->font, cnf);
                }
                SND_sfxplay2d_inst(0x101, 0, 256, 0);

                if (of) {
                    SKILL_remove(of - 1);
                }
                SKILL_load(mt->w2d[ml->pos[0]]);
            }

            if (!cond) {
                ml->cmd = MLC_CLOSE;
                ml0[ML_TOPMENU].x = 0x7B00;
                ml0[ML_TOPMENU].y = 0x7E68;
                ml0[ML_R12BAR_R1].x = 0x8100;
                ml0[ML_R12BAR_R1].y = 0x7F80;
                ml0[ML_R12BAR_R2].x = 0x8100;
                ml0[ML_R12BAR_R2].y = 0x8060;
                ml0[ML_SELFAIRY].ctrl = 1;
                ml0[ML_EQFAIRY].ctrl = 0;
            }
        }
    }
}

/*
================
EQFY_ctrl

Animates the fairy list and handles input when the list has control.
Returns 0 even when the player has asked to close the list.
================
*/
int EQFY_ctrl(void *menu, void *mlist, int tick)
{
    EQFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_EQFAIRY];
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
EQFY_ctrl_close

Shrinks the fairy list as it fades out. Returns 0 during the fade and 1 when the menu closes.
================
*/
int EQFY_ctrl_close(void *menu, void *mlist, int tick)
{
    EQFY *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_EQFAIRY];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_W | MLF_H | MLF_A));
        MENU_updfld_w(mt, 0, 2);
        MENU_updfld_h(mt, 0, 2);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        EQFY_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
EQFY_draw

Draws the fairy list with a pulsing highlight on the selected row and labels for R1 and R2.
Returns 0 even when the list is hidden or the button menu is gone.
================
*/
int EQFY_draw(void *menu, void *mlist, int tick)
{
    EQFY *mt = menu;
    MENULIST *ml0 = mlist;
    MENUROOT *root;
    MENU *node;
    FontContainer *fp;
    int cury;
    int alp;
    int udf;
    int r1p;
    int r2p;

    cury = (ml0[ML_EQFAIRY].pos[0] - mt->homew) * 28 * 8 + 42 * 8;

    if (mt->m.f & MENUF_HIDDEN) {
        return 0;
    }
    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;

    // The button menu owns the textures for the list frame and both labels.
    node = ml0[ML_SELFAIRY].ut;
    if (!node) {
        node = ml0[ML_SELFAIRY].lut;
    }
    if (!node) {
        return 0;
    }
    fp = pWorld->font;

    r1p = mt->eqp[0] - mt->homew;
    r2p = mt->eqp[1] - mt->homew;
    if (mt->maxw) {
        // The low two bits select the scroll arrows and the next two select the visible button labels.
        udf = (mt->homew > 0 ? 1 : 0) | (mt->homew < mt->maxw - 9 ? 2 : 0)
                | (r1p >= 0 && r1p < 9 ? 4 : 0) | (r2p >= 0 && r2p < 9 ? 8 : 0);
    } else {
        udf = 0;
    }

    mt->wv.nf = mt->m.nf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx(mt->v, &mt->m.nf, MENU_TEXTURE(node, 1), -282 * 16, -151 * 8);
    }
    if (mt->maxw) {
        TXS_updvtx2(&mt->v[500], &mt->m.nf, -270 * 16, cury - 151 * 8, 538 * 16, 28 * 8);
    }
    if (udf & 1) {
        TXS_updvtx(&mt->v[502], &mt->m.nf, MENU_TEXTURE(root, 15), 251 * 16, -159 * 8);
    }
    if (udf & 2) {
        TXS_updvtx(&mt->v[504], &mt->m.nf, MENU_TEXTURE(root, 16), 251 * 16, 141 * 8);
    }
    if (udf & 4) {
        TXS_updvtx(&mt->v[506], &mt->m.nf, MENU_TEXTURE(node, 2), -298 * 16, (r1p * 28 + 48) * 8 - 151 * 8);
    }
    if (udf & 8) {
        TXS_updvtx(&mt->v[510], &mt->m.nf, MENU_TEXTURE(node, 3), -298 * 16, (r2p * 28 + 48) * 8 - 151 * 8);
    }

    {
        UINT32 rgba = FLD_RGBA(mt->m.nf);
        UINT32 rgbat = 0xFFFFFF;

        if (mt->fct & 0x10) {
            rgbat |= ((16 - (mt->fct & 0xF)) * 4 + 40) << 24;
        } else {
            rgbat |= ((mt->fct & 0xF) * 4 + 40) << 24;
        }

        GRBAT_reset();
        GRBAT_set_bgn();
        GRBAT_set_txs(mt->v, MENU_TEXTURE(node, 1), rgba);
        if (mt->maxw) {
            GRBAT_set_fa(&mt->v[500], GRB_RECT, rgbat, alp);
        }
        if (udf & 1) {
            GRBAT_set_txs(&mt->v[502], MENU_TEXTURE(root, 15), rgba);
        }
        if (udf & 2) {
            GRBAT_set_txs(&mt->v[504], MENU_TEXTURE(root, 16), rgba);
        }
        if (udf & 4) {
            GRBAT_set_txs(&mt->v[506], MENU_TEXTURE(node, 2), rgba);
        }
        if (udf & 8) {
            GRBAT_set_txs(&mt->v[510], MENU_TEXTURE(node, 3), rgba);
        }
        GRBAT_flush();
    }
    FNT_renderwin(fp, &mt->wv, &mt->at);
    return 0;
}

/*
================
EQFY_dispat

Handles commands for the fairy list. Opening it again keeps the current selection, and showing it creates the list if needed.
================
*/
void EQFY_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    EQFY *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = EQFY_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            EQFY_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            EQFY_kill(mt);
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
            ml->ut = EQFY_create(root);
        }
        break;
    }
}
