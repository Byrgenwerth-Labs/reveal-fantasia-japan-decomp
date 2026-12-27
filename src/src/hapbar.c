// hapbar.c -- the player's HP and AP display

#include "common.h"

/*
================
_position

Fills in the display's default position, size and colour where the caller left them unset
================
*/
static void _position(MENULIST *ml)
{
    int f = ml->f;

    if (!(f & MLF_X)) {
        ml->x = 0x75C0;
    }
    if (!(f & MLF_Y)) {
        ml->y = 0x7AA0;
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
HAPBAR_create

Replaces any previous HP and AP display, even one still sliding out.
Returns the new menu under elte, ready to slide in from the left.
================
*/
void *HAPBAR_create(void *elte)
{
    HAPBAR *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_HAPBAR];

    if (ml->lut) {
        HAPBAR_kill(ml->lut);
    }
    mt = MENU_const(sizeof(HAPBAR));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    _position(ml);

    mt->m.prio = ml->z;
    mt->m.nf.x = 0x6240;
    mt->m.nf.y = ml->y;
    mt->m.nf.z = ml->z + 0xFFFF28;
    mt->m.nf.w = ml->w;
    mt->m.nf.h = 0;
    mt->m.nf.r = mt->m.nf.g = mt->m.nf.b = 128;
    mt->m.nf.a = 0;
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = HAPBAR_ctrl;
    mt->m.draw = HAPBAR_draw;

    mt->hpp = 0;
    mt->app = 0;
    return mt;
}

/*
================
HAPBAR_close

Starts sliding the bars off the left edge of the screen. They still track HP and AP until the menu closes.
================
*/
void HAPBAR_close(void *menu)
{
    ((MENU *) menu)->ctrl = HAPBAR_ctrl_close;
}

/*
================
HAPBAR_kill

Removes the display immediately and clears lut. The caller clears ut if it still points to this display.
================
*/
void HAPBAR_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_HAPBAR].lut = NULL;
    MENU_close(menu);
}

/*
================
_ctrl_comm

Moves each bar one point per tick until it reaches the player's current HP or AP.
Every 20 ticks it selects the next active icon, or the first icon if none are active.
================
*/
static void _ctrl_comm(HAPBAR *mt, MENULIST *ml0, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    int f = 0;

    mt->ct += tick;
    mt->ict += tick;

    // Bits 2 through 5 in the game flags select icons 1 through 4. Icon 0 is the fallback.
    if (GCNF_FLAG(cnf, 866)) {
        f |= 0x02;
    }
    if (GCNF_FLAG(cnf, 867)) {
        f |= 0x04;
    }
    if (GCNF_FLAG(cnf, 868)) {
        f |= 0x08;
    }
    if (GCNF_FLAG(cnf, 869)) {
        f |= 0x10;
    }
    if (!f) {
        f = 1;
    }

    if (mt->ict >= 20) {
        mt->ict -= 20;
        do {
            mt->ir = (mt->ir + 1) % 5;
        } while (!((f >> mt->ir) & 1));
    }

    if (mt->hpp > cnf->hp) {
        mt->hpp = MAX(mt->hpp - tick, cnf->hp);
    } else {
        mt->hpp = MIN(mt->hpp + tick, cnf->hp);
    }
    if (mt->app > cnf->ap) {
        mt->app = MAX(mt->app - tick, cnf->ap);
    } else {
        mt->app = MIN(mt->app + tick, cnf->ap);
    }
}

/*
================
HAPBAR_ctrl

Moves the display towards the position, size and colour in its menu entry and updates the bars and icon.
Returns 0 to keep the menu open.
================
*/
int HAPBAR_ctrl(void *menu, void *mlist, int tick)
{
    HAPBAR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_HAPBAR];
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
HAPBAR_ctrl_close

Shrinks and fades the display as it slides left.
Returns 0 until it reaches its starting x position, then closes the menu and returns 1.
================
*/
int HAPBAR_ctrl_close(void *menu, void *mlist, int tick)
{
    HAPBAR *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_HAPBAR];
    int tx = 0x6240;
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~(MLF_X | MLF_H | MLF_A));
        MENU_updfld_x(mt, tx, 3);
        MENU_updfld_h(mt, 0, 3);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.x <= tx) {
        HAPBAR_kill(menu);
        return 1;
    }

    _ctrl_comm(menu, mlist, tick);
    return 0;
}

/*
================
HAPBAR_draw

Draws the HP and AP bars with the selected icon on the left and the current and maximum values on the right.
The numbers change immediately while the bars catch up. Returns 0 even when the display is fully transparent.
================
*/
int HAPBAR_draw(void *menu, void *mlist, int tick)
{
    HAPBAR *mt = menu;
    MENUROOT *root;
    GAMECNF *cnf;
    int hl0;
    int al0;
    int al1;
    int alp;
    int i;
    int j;
    int k;
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    root = mt->m.root;
    cnf = pWorld->cnf;
    alp = mt->m.nf.a;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx2(mt->v, &mt->m.nf, -156 * 16, -28 * 8, 312 * 16, 56 * 8);
        TXS_updvtx(&mt->v[30], &mt->m.nf, MENU_TEXTURE(root, 29), -80 * 16, -17 * 8);
        TXS_updvtx(&mt->v[36], &mt->m.nf, MENU_TEXTURE(root, 30), -80 * 16, 3 * 8);
        TXS_updvtx(&mt->v[42], &mt->m.nf, MENU_TEXTURE(root, 42), -124 * 16, -20 * 8);

        TXS_updvtx(&mt->v[58], &mt->m.nf, MENU_TEXTURE(root, 43), -121 * 16, -17 * 8);
        TXS_updvtx(&mt->v[76], &mt->m.nf, MENU_TEXTURE(root, 44), -121 * 16, -17 * 8);
        TXS_updvtx(&mt->v[94], &mt->m.nf, MENU_TEXTURE(root, 45), -121 * 16, -17 * 8);
        TXS_updvtx(&mt->v[112], &mt->m.nf, MENU_TEXTURE(root, 46), -121 * 16, -17 * 8);
        TXS_updvtx(&mt->v[130], &mt->m.nf, MENU_TEXTURE(root, 47), -121 * 16, -17 * 8);

        // Leave room for three digits on either side of each separator.
        for (i = 0, j = 75 * 16, k = 2; i < 7; i++, j += 9 * 16, k += 2) {
            TXS_updvtx(&mt->v[k], &mt->m.nf, MENU_TEXTURE(root, 31), j, -16 * 8);
            TXS_updvtx(&mt->v[k + 14], &mt->m.nf, MENU_TEXTURE(root, 31), j, 3 * 8);
        }
    }

    // Only the AP background changes length with the maximum.
    hl0 = mt->hpp * 128 * 16 / 100;
    al0 = mt->app * 128 * 16 / 100;
    al1 = cnf->map * 128 * 16 / 100 + 16;

    TXS_updvtx2(&mt->v[148], &mt->m.nf, -53 * 16, -12 * 8, hl0, 6 * 8);
    TXS_updvtx2(&mt->v[150], &mt->m.nf, -53 * 16, -12 * 8, 129 * 16, 7 * 8);
    TXS_updvtx2(&mt->v[152], &mt->m.nf, -53 * 16, 8 * 8, al0, 6 * 8);
    TXS_updvtx2(&mt->v[154], &mt->m.nf, -53 * 16, 8 * 8, al1, 7 * 8);

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();

    GRBAT_set_fa(mt->v, GRB_RECT, 0x33000000, alp);
    GRBAT_set_txs(&mt->v[30], MENU_TEXTURE(root, 29), rgba);
    GRBAT_set_txs(&mt->v[36], MENU_TEXTURE(root, 30), rgba);

    GRBAT_set_fa(&mt->v[150], GRB_RECT, 0x804D250B, alp);
    GRBAT_set_fa(&mt->v[148], GRB_RECT, 0x805DFAFF, alp);
    GRBAT_set_fa(&mt->v[154], GRB_RECT, 0x804D250B, alp);
    GRBAT_set_fa(&mt->v[152], GRB_RECT, 0x80C5D05D, alp);

    // Textures 31 through 40 are the digits. Texture 41 separates each value from its maximum.
    GRBAT_set_txs(&mt->v[8], MENU_TEXTURE(root, 41), rgba);
    GRBAT_set_txs(&mt->v[22], MENU_TEXTURE(root, 41), rgba);

    {
        int j = cnf->hp;

        if (j >= 100) {
            GRBAT_set_txs(&mt->v[2], MENU_TEXTURE(root, 31 + j / 100), rgba);
        }
        if (j >= 10) {
            GRBAT_set_txs(&mt->v[4], MENU_TEXTURE(root, 31 + j / 10 % 10), rgba);
        }
        GRBAT_set_txs(&mt->v[6], MENU_TEXTURE(root, 31 + j % 10), rgba);
    }
    {
        int j = cnf->mhp;

        if (j >= 100) {
            GRBAT_set_txs(&mt->v[10], MENU_TEXTURE(root, 31 + j / 100), rgba);
        }
        if (j >= 10) {
            GRBAT_set_txs(&mt->v[12], MENU_TEXTURE(root, 31 + j / 10 % 10), rgba);
        }
        GRBAT_set_txs(&mt->v[14], MENU_TEXTURE(root, 31 + j % 10), rgba);
    }
    {
        int j = cnf->ap;

        if (j >= 100) {
            GRBAT_set_txs(&mt->v[16], MENU_TEXTURE(root, 31 + j / 100), rgba);
        }
        if (j >= 10) {
            GRBAT_set_txs(&mt->v[18], MENU_TEXTURE(root, 31 + j / 10 % 10), rgba);
        }
        GRBAT_set_txs(&mt->v[20], MENU_TEXTURE(root, 31 + j % 10), rgba);
    }
    {
        int j = cnf->map;

        if (j >= 100) {
            GRBAT_set_txs(&mt->v[24], MENU_TEXTURE(root, 31 + j / 100), rgba);
        }
        if (j >= 10) {
            GRBAT_set_txs(&mt->v[26], MENU_TEXTURE(root, 31 + j / 10 % 10), rgba);
        }
        GRBAT_set_txs(&mt->v[28], MENU_TEXTURE(root, 31 + j % 10), rgba);
    }

    GRBAT_set_txs(&mt->v[42], MENU_TEXTURE(root, 42), rgba);
    switch (mt->ir) {
    case 1:
        GRBAT_set_txs(&mt->v[76], MENU_TEXTURE(root, 44), rgba);
        break;
    case 2:
        GRBAT_set_txs(&mt->v[94], MENU_TEXTURE(root, 45), rgba);
        break;
    case 3:
        GRBAT_set_txs(&mt->v[112], MENU_TEXTURE(root, 46), rgba);
        break;
    case 4:
        GRBAT_set_txs(&mt->v[130], MENU_TEXTURE(root, 47), rgba);
        break;
    default:
        GRBAT_set_txs(&mt->v[58], MENU_TEXTURE(root, 43), rgba);
        break;
    }
    GRBAT_flush();
    return 0;
}

/*
================
HAPBAR_dispat

Handles commands for the HP and AP display. A show command creates the display if needed.
Closing it clears ut immediately, while lut keeps track of the display until the menu ends.
================
*/
void HAPBAR_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    HAPBAR *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = HAPBAR_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            HAPBAR_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            HAPBAR_kill(mt);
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
            ml->ut = HAPBAR_create(root);
        }
        break;
    }
}
