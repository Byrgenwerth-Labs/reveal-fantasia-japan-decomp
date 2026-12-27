// mixres.c -- the menu that shows the result of mixing materials

#include "common.h"

/*
================
_position

Fills in the default position, size and colour where the caller left them out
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
        ml->z = 1;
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
MXRS_create

Opens the mixing-result menu below elte for the material in post[0] of its entry (51 when mixing failed), replacing any previous one.
Pulls the ingredient cards together, seeds the burst particles and returns the new menu.
================
*/
void *MXRS_create(void *elte)
{
    MXRS *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;
    MENULIST *ml = &((MENUROOT *) ((MENU *) elte)->root)->ml[ML_MIXRES];
    int i;

    if (ml->lut) {
        MXRS_kill(ml->lut);
    }
    mt = MENU_const(sizeof(MXRS));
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
    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->m.ctrl = MXRS_ctrl;
    mt->m.draw = MXRS_draw;
    mt->ecnt = 0;
    mt->wcnt = 0;
    mt->cdw = 0;
    mt->flw = 0;
    mt->fla = 128;
    ml0[ML_MIXCARD].post[4] = 2;

    for (i = 0; i < 256; i++) {
        mt->pwoa[i] = 128 - (MT_rand32() & 0xF);
        mt->pwva[i] = (MT_rand32() & 0x3) + 3;
        mt->pwow[i] = (MT_rand32() & 0xFF) + 64;
        mt->pwvw[i] = (MT_rand32() & 0x7) + 1;
        mt->pwox[i] = (MT_rand32() & 0x7FF) - 1024;
        mt->pwoy[i] = (MT_rand32() & 0x3FF) - 512;
        mt->pwvx[i] = (MT_rand32() & 0xF) - 8;
        mt->pwvy[i] = (MT_rand32() & 0x7) - 4;
    }
    return mt;
}

/*
================
MXRS_close

Tells the ingredient cards to return to their row and starts fading the result menu out
================
*/
void MXRS_close(void *menu)
{
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) menu)->root)->ml;    // our name

    ml0[ML_MIXCARD].post[4] = 1;
    ((MENU *) menu)->ctrl = MXRS_ctrl_close;
}

/*
================
MXRS_kill

Ends the result menu at once
================
*/
void MXRS_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_MIXRES].lut = NULL;
    MENU_close(menu);
}

/*
================
MXRS_ctrl

Runs the three-stage reveal of the mixed material: grows the card and flash, bursts the particles with a success or failure sound, and starts an
echo glow when mixing succeeds. Returns 0.
================
*/
int MXRS_ctrl(void *menu, void *mlist, int tick)
{
    MXRS *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIXRES];
    int i;
    int j;

    for (i = 0; i < tick; i++) {
        mt->time++;
        if (mt->wcnt) {
            for (j = 0; j < 256; j++) {
                mt->pwox[j] += mt->pwvx[j];
                mt->pwoy[j] += mt->pwvy[j];
                mt->pwow[j] += mt->pwvw[j];
                mt->pwoa[j] = MAX(mt->pwoa[j] - mt->pwva[j], 0);
            }
            mt->wcnt--;
        }

        switch (mt->phase) {
        case 0:
            MENU_updfld_ml(mt, ml, 3, MLF_ALL);
            mt->cdw += 3;
            mt->flw += (4096 - mt->flw) >> 4;
            if (mt->time >= 60) {
                mt->wcnt = 45;
                mt->phase++;
                SND_sfxplay2d_inst(ml->post[0] == 51 ? 0x305 : 0x300, 0, 256, 0);    // 51: mixing failed
            }
            break;
        case 1:
            MENU_updfld_ml(mt, ml, 4, MLF_ALL);
            mt->cdw += (512 - mt->cdw) >> 3;
            mt->fla = MAX(mt->fla - 3, 0);
            if (mt->time >= 100) {
                if (ml->post[0] != 51) {
                    mt->ecnt = 64;
                }
                mt->phase++;
            }
            break;
        default:
            MENU_updfld_ml(mt, ml, 4, MLF_ALL);
            mt->cdw += (512 - mt->cdw) >> 3;
            mt->fla = MAX(mt->fla - 3, 0);
            mt->ecnt = MAX(mt->ecnt - tick * 2, 0);
            break;
        }
    }
    ml->f = 0;
    return 0;
}

/*
================
MXRS_ctrl_close

Fades the result menu out. Returns 1 once it has closed, and 0 before then.
================
*/
int MXRS_ctrl_close(void *menu, void *mlist, int tick)
{
    MXRS *mt = menu;
    MENULIST *ml = &((MENULIST *) mlist)[ML_MIXRES];
    int i;

    for (i = 0; i < tick; i++) {
        MENU_updfld_ml(mt, ml, 3, MLF_ALL & ~MLF_A);
        MENU_updfld_a(mt, 0, 3, 1);
    }

    if (mt->m.nf.a == 0) {
        MXRS_kill(menu);
        return 1;
    }
    return 0;
}

/*
================
MXRS_draw

Draws the result card, the mixed material icon, the burst particles, the flash and any echo glow using textures borrowed from the material-mixing
menu. Returns 0.
================
*/
int MXRS_draw(void *menu, void *mlist, int tick)
{
    MXRS *mt = menu;
    MENULIST *ml0 = mlist;
    MENU *node;
    int pic = ml0[ML_MIXRES].post[0];
    UINT32 rgba;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    node = ml0[ML_MATMIX0].ut;
    if (!node) {
        node = ml0[ML_MATMIX0].lut;
    }
    if (!node) {
        return 0;
    }
    if (!node->texd) {
        return 0;
    }

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        TXS_updvtx_rot(mt->v, &mt->m.nf, MENU_TEXTURE(node, 7), -656, -328, mt->cdw, mt->cdw, 0, 0, 0.0f);
        TXS_updvtx_rot(&mt->v[100], &mt->m.nf, MENU_TEXTURE(node, MXCD_pictbl[pic] + 1), -512, -256, mt->cdw, mt->cdw,
                0, 0, 0.0f);
    }
    TXS_updvtx_rot(&mt->v[228], &mt->m.nf, MENU_TEXTURE(node, 67), -512, -256, mt->flw, mt->flw, 0, 0, 0.0f);

    if (mt->wcnt) {
        int i;
        int j;

        for (i = 0, j = 280; i < 256; i++, j += 52) {
            TXS_updvtx_rot(&mt->v[j], &mt->m.nf, MENU_TEXTURE(node, 67), mt->pwox[i] - 512, mt->pwoy[i] - 256,
                    mt->pwow[i], mt->pwow[i], 0, 0, 0.0f);
        }
    }
    if (mt->ecnt) {
        int m = (64 - mt->ecnt) * 4;

        TXS_updvtx_rot(&mt->v[164], &mt->m.nf, MENU_TEXTURE(node, MXCD_pictbl[pic] + 1), -512, -256, mt->cdw + m,
                mt->cdw + m, 0, 0, 0.0f);
    }

    rgba = FLD_RGBA(mt->m.nf);
    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_txs4a(mt->v, MENU_TEXTURE(node, 7), rgba, 128);
    if (mt->ecnt) {
        GRBAT_set_txs4a(&mt->v[100], MENU_TEXTURE(node, MXCD_pictbl[pic] + 1), rgba, 128 - mt->ecnt);
        GRBAT_set_reg(SCE_GS_ALPHA_1, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
        GRBAT_set_txs4a(&mt->v[164], MENU_TEXTURE(node, MXCD_pictbl[pic] + 1), rgba & 0xFF00FFFF, mt->ecnt);
        GRBAT_set_reg(SCE_GS_ALPHA_1, SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    } else {
        GRBAT_set_txs4a(&mt->v[100], MENU_TEXTURE(node, MXCD_pictbl[pic] + 1), rgba, 128);
    }
    if (mt->wcnt) {
        int i;
        int j;

        for (i = 0, j = 280; i < 256; i++, j += 52) {
            GRBAT_set_txs4a(&mt->v[j], MENU_TEXTURE(node, 67), rgba, mt->pwoa[i]);
        }
    }
    if (mt->fla) {
        GRBAT_set_txs4a(&mt->v[228], MENU_TEXTURE(node, 67), rgba, mt->fla);
    }
    GRBAT_flush();
    return 0;
}

/*
================
MXRS_dispat

Handles commands in the result menu's entry
================
*/
void MXRS_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    MXRS *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (mt) {
            _position(ml);
        } else {
            ml->ut = MXRS_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            MXRS_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            MXRS_kill(mt);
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
            ml->ut = MXRS_create(root);
        }
        break;
    }
}
