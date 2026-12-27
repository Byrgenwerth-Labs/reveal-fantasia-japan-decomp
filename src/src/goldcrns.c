// goldcrns.c -- the player's gold counter

#include "common.h"

/*
================
_position

Fills in the counter's default position, size and colour wherever the caller left them out
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x8BC0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x8580;
    }
    if (!(f & MLF_Z)) {
        ml->z = 5;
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
GLDC_create

Replaces any previous gold counter with one that slides in from the right.
Returns the new menu under elte.
================
*/
void *GLDC_create(void *elte)
{
    GLDC *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_GOLDCRNS];
    GAMECNF *cnf = pWorld->cnf;

    if (ml->lut) {
        GLDC_kill(ml->lut);
    }
    mt = MENU_const(sizeof(GLDC));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0xA000;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = GLDC_ctrl;
    mt->m.draw = GLDC_draw;

    GCNF_nfairyreculc(cnf);
    mt->mnyp = cnf->credit;
    mt->crnp = cnf->nfairy;
    return mt;
}

/*
================
GLDC_close

Asks the counter to close on its next update
================
*/
void GLDC_close(void *menu)
{
    ((MENU *) menu)->ctrl = GLDC_ctrl_close;
}

/*
================
GLDC_kill

Removes the gold counter immediately
================
*/
void GLDC_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_GOLDCRNS].lut = NULL;
    MENU_close(menu);
}

/*
================
_ctrl_comm

Counts gold and fairies up or down by one per tick until each count reaches the player's total.
Only the gold count appears on screen.
================
*/
static void _ctrl_comm(GLDC *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf;
    int mny;
    int crn;

    cnf = pWorld->cnf;
    GCNF_nfairyreculc(cnf);
    mny = cnf->credit;
    crn = cnf->nfairy;

    if (mt->mnyp > mny) {
        mt->mnyp = MAX(mt->mnyp - tick, mny);
    } else {
        mt->mnyp = MIN(mt->mnyp + tick, mny);
    }
    if (mt->crnp > crn) {
        mt->crnp = MAX(mt->crnp - tick, crn);
    } else {
        mt->crnp = MIN(mt->crnp + tick, crn);
    }
}

/*
================
GLDC_ctrl

Moves the counter towards the position, size and colour in its menu entry and updates the totals.
Returns 0 to keep the menu open.
================
*/
int GLDC_ctrl(void *menu, void *mlist, int tick)
{
    GLDC *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_GOLDCRNS];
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
GLDC_ctrl_close

Moves the counter back towards its starting position on the right as it shrinks and fades.
Returns 1 once it has closed the menu and 0 as long as it is open.
================
*/
int GLDC_ctrl_close(void *menu, void *mlist, int tick)
{
    GLDC *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_GOLDCRNS];
    int tx = 0xA000;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    // BUG: The counter comes from the left, so this is true at the first update already, and it vanishes at once.
    if (mt->m.nf.x <= tx) {
        GLDC_kill(menu);
        return 1;
    }

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
GLDC_draw

Draws the gold count without leading zeroes. Skips drawing when the counter is fully transparent.
Always returns 0.
================
*/
int GLDC_draw(void *menu, void *mlist, int tick)
{
    GLDC *mt = menu;
    MENUROOT *root;
    int alp;
    UINT32 rgba;
    int n;

    if (((MENU *) menu)->nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -20 * 16, -8 * 16, 152 * 16, 16 * 16);
        TXS_updvtx(&mt->v[2], &mt->m.nf, MENU_TEXTURE(root, 48), -13 * 16, -9 * 16);

        // Use the zero digit to lay out all four places.
        TXS_updvtx(&mt->v[90], &mt->m.nf, MENU_TEXTURE(root, 31), 24 * 16, -3 * 16);
        TXS_updvtx(&mt->v[92], &mt->m.nf, MENU_TEXTURE(root, 31), 33 * 16, -3 * 16);
        TXS_updvtx(&mt->v[94], &mt->m.nf, MENU_TEXTURE(root, 31), 42 * 16, -3 * 16);
        TXS_updvtx(&mt->v[96], &mt->m.nf, MENU_TEXTURE(root, 31), 51 * 16, -3 * 16);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();

    GRBAT_set_fa(mt->v, GRB_RECT, 0x33000000, alp);
    GRBAT_set_txs(&mt->v[2], MENU_TEXTURE(root, 48), rgba);

    n = mt->mnyp;
    if (n >= 1000) {
        GRBAT_set_txs(&mt->v[90], MENU_TEXTURE(root, 31 + n / 1000), rgba);
    }
    if (n >= 100) {
        GRBAT_set_txs(&mt->v[92], MENU_TEXTURE(root, 31 + n / 100 % 10), rgba);
    }
    if (n >= 10) {
        GRBAT_set_txs(&mt->v[94], MENU_TEXTURE(root, 31 + n / 10 % 10), rgba);
    }
    GRBAT_set_txs(&mt->v[96], MENU_TEXTURE(root, 31 + n % 10), rgba);

    GRBAT_flush();
    return 0;
}

/*
================
GLDC_dispat

Handles the gold counter's menu commands. Showing the counter opens it if necessary.
If the counter is already open, a create command just fills in defaults for the settings the caller left out.
================
*/
void GLDC_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    GLDC *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = GLDC_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            GLDC_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            GLDC_kill(mt);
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
            ml->ut = GLDC_create(root);
        }
        break;
    }
}
