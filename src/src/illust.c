// illust.c -- illustrations for the book menus

#include "common.h"

/*
================
ILST_create

Replaces any previous illustration menu and returns the new one under elte.
It starts with both pictures blank.
================
*/
void *ILST_create(void *elte)
{
    ILST *mt;
    MENULIST *ml0 = ((MENUROOT *) ((MENU *) elte)->root)->ml;    // our name
    MENULIST *ml = &ml0[ML_ILLUST];

    if (ml->lut) {
        ILST_kill(ml->lut);
    }
    mt = MENU_const(sizeof(ILST));
    ml->lut = mt;
    MENU_setup_sohn(mt, elte);

    mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
    mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;

    mt->side = 0;
    mt->alp[0] = mt->alp[1] = 0;
    mt->pic[0] = mt->pic[1] = 0xFF;
    mt->file[0] = mt->file[1] = 0xFF;

    mt->m.ctrl = ILST_ctrl;
    mt->m.draw = ILST_draw;
    return mt;
}

/*
================
ILST_close

Closes the illustration menu without waiting for the picture to fade
================
*/
void ILST_close(void *menu)
{
    ILST_kill(menu);
}

/*
================
ILST_kill

Clears the illustration menu's link in the root and frees both pictures with the menu
================
*/
void ILST_kill(void *menu)
{
    ((MENUROOT *) ((MENU *) menu)->root)->ml[ML_ILLUST].lut = NULL;
    MENU_close(menu);
}

/*
================
ILST_ctrl

The picture follows the position, size and colour of the book chosen by post[0].
Set post[2] to fade to the picture in post[1] or to a blank page if it is unavailable.
Returns 0 to keep the menu open.
================
*/
int ILST_ctrl(void *menu, void *mlist, int tick)
{
    ILST *mt = menu;
    MENULIST *ml0 = mlist;
    MENULIST *ml = &ml0[ML_ILLUST];
    MENU *node;
    GAMECNF *cnf = pWorld->cnf;

    switch (ml->post[0]) {
    case 1:
        node = ml0[ML_TRBOOK].ut;
        if (!node) {
            node = ml0[ML_TRBOOK].lut;
        }
        break;
    case 2:
        node = ml0[ML_BOOK].ut;
        if (!node) {
            node = ml0[ML_BOOK].lut;
        }
        break;
    default:
        node = NULL;
        break;
    }
    if (node) {
        mt->m.nf = node->nf;
    }

    if (ml->post[2]) {
        int fd;
        int n;
        UINT32 len;    // our name

        ml->post[2] = 0;
        mt->side ^= 1;

        // Either flag allows the picture to load. Only the first gives it colour.
        n = ml->post[1];
        if ((UINT32) n < 100) {
            if (GCNF_FLAG(cnf, n * 16 + 6409) ||
                    GCNF_FLAG(cnf, n * 16 + 6410)) {
                mt->file[mt->side] = n;
            } else {
                mt->file[mt->side] = 0xFF;
            }
        } else {
            mt->file[mt->side] = 0xFF;
        }

        mt->pic[mt->side] = 0xFF;
        mt->alp[mt->side] = 0;
        if (mt->file[mt->side] < 100) {
            fd = FS_open(&booktexdata[mt->file[mt->side]], SCE_RDONLY);
            len = FS_filelength(fd);
            FS_read(fd, mt->data[mt->side], len);
            FS_close(fd);

            mt->pic[mt->side] = mt->file[mt->side];
            mt->m.lf.x = mt->m.lf.y = mt->m.lf.z = mt->m.lf.w = mt->m.lf.h = 0;
            mt->m.lf.r = mt->m.lf.g = mt->m.lf.b = mt->m.lf.a = 0;
        }
    }

    mt->alp[mt->side ^ 1] = MAX(mt->alp[mt->side ^ 1] - tick * 8, 0);
    if (mt->pic[mt->side] < 100) {
        mt->alp[mt->side] = MIN(mt->alp[mt->side] + tick * 8, 128);
    } else {
        mt->alp[mt->side] = 0;
    }
    return 0;
}

/*
================
ILST_draw

Draws both pictures during a page change, each in colour or as a black silhouette.
Skips a fully transparent menu and always returns 0.
================
*/
int ILST_draw(void *menu, void *mlist, int tick)
{
    ILST *mt = menu;
    GAMECNF *cnf;
    UINT32 rgba;
    int alp;

    if (mt->m.nf.a == 0) {
        return 0;
    }
    cnf = pWorld->cnf;

    if (MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL) & 0xFF) {
        if (mt->pic[0] < 100) {
            TXS_updvtx(mt->v, &mt->m.nf, &mt->data[0][16], -232 * 16, -48 * 16);
        }
        if (mt->pic[1] < 100) {
            TXS_updvtx(&mt->v[384], &mt->m.nf, &mt->data[1][16], -232 * 16, -48 * 16);
        }
    }

    rgba = FLD_RGBA(mt->m.nf) & 0xFFFFFF;
    alp = mt->m.nf.a;

    GRBAT_reset();
    GRBAT_set_bgn();
    if (mt->pic[0] < 100) {
        GRBAT_set_txsa(mt->v, &mt->data[0][16],
                (GCNF_FLAG(cnf, mt->pic[0] * 16 + 6409) ? rgba : 0)
                | ((UINT32) mt->alp[0] << 24), alp);
    }
    if (mt->pic[1] < 100) {
        GRBAT_set_txsa(&mt->v[384], &mt->data[1][16],
                (GCNF_FLAG(cnf, mt->pic[1] * 16 + 6409) ? rgba : 0)
                | ((UINT32) mt->alp[1] << 24), alp);
    }
    GRBAT_flush();
    return 0;
}

/*
================
ILST_dispat

Handles commands for the illustration menu. Showing it opens it if needed,
and a second create request leaves the current picture alone.
================
*/
void ILST_dispat(void *menuroot, void *menulist)
{
    MENUROOT *root = menuroot;
    MENULIST *ml = menulist;
    ILST *mt = ml->ut;

    switch (ml->cmd) {
    case MLC_CREATE:
        if (!mt) {
            ml->ut = ILST_create(root);
        }
        break;
    case MLC_CLOSE:
        if (mt) {
            ILST_close(mt);
            ml->ut = NULL;
        }
        break;
    case MLC_KILL:
        if (mt) {
            ILST_kill(mt);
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
            ml->ut = ILST_create(root);
        }
        break;
    }
}
