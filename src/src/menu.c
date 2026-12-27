// menu.c -- the menu tree and its command handlers

#include "common.h"


static int _last_lock;
static int _last_motion;
static int _last_ctrl;

/*
================
MENU_setup

Prepares a new menu for the tree. Its root, priority, position, size and colour stay untouched.
================
*/
void MENU_setup(void *menu)
{
    ((MENU *) menu)->elte = NULL;
    ((MENU *) menu)->sohn = NULL;
    ((MENU *) menu)->alt = NULL;
    ((MENU *) menu)->jung = NULL;
    ((MENU *) menu)->texc = NULL;
    ((MENU *) menu)->texd = NULL;
    ((MENU *) menu)->time = 0;
    ((MENU *) menu)->f = 0;
    ((MENU *) menu)->ctrl = NULL;
    ((MENU *) menu)->draw = NULL;
}

/*
================
MENU_setup_sohn

Makes menu the first child of node and gives it the same root
================
*/
void MENU_setup_sohn(void *menu, void *node)
{
    MENU *mt = menu;
    MENU *mt0 = node;

    MENU_setup(menu);
    mt->root = mt0->root;
    mt->elte = mt0;

    if (mt0->sohn) {
        ((MENU *) mt0->sohn)->jung = mt;
    }
    mt->alt = mt0->sohn;
    mt0->sohn = mt;
}

/*
================
MENU_setup_jung

Links menu immediately before node. If node is the first child, the parent still points to node.
================
*/
void MENU_setup_jung(void *menu, void *node)
{
    MENU *mt = menu;
    MENU *mt0 = node;

    MENU_setup(menu);
    mt->root = mt0->root;
    mt->elte = mt0->elte;
    mt->alt = mt0;

    mt->jung = mt0->jung;
    if (mt0->jung) {
        ((MENU *) mt0->jung)->alt = mt;
    }
    mt0->jung = mt;
}

/*
================
MENU_const

Returns zeroed storage for a menu of the requested size
================
*/
void *MENU_const(UINT32 size)
{
    MENU *mt = Z_Alloc(size);

    memset(mt, 0, size);
    return mt;
}

/*
================
MENU_create

Returns a new menu root with shared textures and handlers for menu commands.
The root handles input and its last child adjusts the screen brightness.
================
*/
MENUROOT *MENU_create(void)
{
    MENUROOT *mt;
    MENULIST *ml;
    int i;
    MENU *mt2;

    GRBAT_init();

    mt = MENU_const(sizeof(MENUROOT));
    MENU_setup(mt);
    mt->m.root = mt;
    mt->m.prio = 0x80000000;

    ml = mt->ml;
    for (i = 60; i != 0; i--, ml++) {
        ml->ut = NULL;
        ml->lut = NULL;
        ml->cmd = 0;
        ml->dh = NULL;
        ml->ctrl = 0;
        ml->f = 0;
        ml->pos[0] = ml->pos[1] = ml->pos[2] = ml->pos[3] = 0;
    }

    mt->ml[ML_HAPBAR].dh = HAPBAR_dispat;
    mt->ml[ML_R12BAR_R1].dh = R12BAR_dispat_r1;
    mt->ml[ML_R12BAR_R2].dh = R12BAR_dispat_r2;
    mt->ml[ML_SWIN_CREDIT].dh = SWIN_dispat_credit;
    mt->ml[ML_SWIN_NFAIRY].dh = SWIN_dispat_nfairy;
    mt->ml[ML_TOPMENU].dh = TOPM_dispat;
    mt->ml[ML_SELFAIRY].dh = SELFY_dispat;
    mt->ml[ML_EQFAIRY].dh = EQFY_dispat;
    mt->ml[ML_MATWIN1].dh = MATW1_dispat;
    mt->ml[ML_MATWIN2].dh = MATW2_dispat;
    mt->ml[ML_DARKNESS].dh = DARK_dispat;
    mt->ml[ML_REPAY].dh = RPY_dispat;
    mt->ml[ML_MATMIX0].dh = MMIX0_dispat;
    mt->ml[ML_MATMIX1].dh = MMIX1_dispat;
    mt->ml[ML_TRFAIRY].dh = TRFY_dispat;
    mt->ml[ML_TRMANUAL].dh = TRMAN_dispat;
    mt->ml[ML_TRBOOK].dh = TBOK_dispat;
    mt->ml[ML_SELL0].dh = SELL0_dispat;
    mt->ml[ML_SELL1].dh = SELL1_dispat;
    mt->ml[ML_SELL2].dh = SELL2_dispat;
    mt->ml[ML_SELL3].dh = SELL3_dispat;
    mt->ml[ML_MIRACLEI].dh = MRCLI_dispat;
    mt->ml[ML_BKFAIRY].dh = BKFY_dispat;
    mt->ml[ML_DBGMENU].dh = DBGM_dispat;
    mt->ml[ML_MIXRES].dh = MXRS_dispat;
    mt->ml[ML_SMOKE].dh = SMOKE_dispat;
    mt->ml[ML_BOOK].dh = BOOK_dispat;
    mt->ml[ML_CAPTION].dh = CAPT_dispat;
    mt->ml[ML_MIRACLES].dh = MRCLS_dispat;
    mt->ml[ML_NAMEENT].dh = NENT_dispat;

    mt->ml[ML_MOVIE].dh = MOV_dispat;
    mt->ml[ML_EXTMENU].dh = EXTM_dispat;
    mt->ml[ML_SPULEV].dh = SPUL_dispat;
    mt->ml[ML_SNDTEST].dh = STES_dispat;
    mt->ml[ML_FADETEST].dh = FTES_dispat;
    mt->ml[ML_EVITEM].dh = EVIT_dispat;
    mt->ml[ML_WORLDMAP].dh = WMAP_dispat;
    mt->ml[ML_WMAPMAN].dh = WMAN_dispat;
    mt->ml[ML_RETMENU].dh = RETM_dispat;
    mt->ml[ML_RANDMAT].dh = RMAT_dispat;
    mt->ml[ML_MOVTEST].dh = MTES_dispat;
    mt->ml[ML_ILLUST].dh = ILST_dispat;
    mt->ml[ML_BOOKC].dh = BOKC_dispat;
    mt->ml[ML_PICTURE].dh = PICT_dispat;
    mt->ml[ML_BKMANUAL].dh = BKMAN_dispat;
    mt->ml[ML_MIXCARD].dh = MXCD_dispat;
    mt->ml[ML_GOLDCRNS].dh = GLDC_dispat;
    mt->ml[ML_OPTIONAL].dh = OPTNL_dispat;
    mt->ml[ML_DUNMAPS].dh = DMAPS_dispat;
    mt->ml[ML_DUNMAPL].dh = DMAPL_dispat;
    mt->ml[ML_COMSWIN].dh = CMSW_dispat;
    mt->ml[ML_NAMEPLT].dh = NPLT_dispat;
    mt->ml[ML_STATWIN].dh = STAW_dispat;
    mt->ml[ML_FILER].dh = FLR_dispat;
    mt->ml[ML_PROLOGUE].dh = PRLG_dispat;
    mt->ml[ML_TITMENU].dh = TITM_dispat;
    mt->ml[ML_STFROL].dh = STFR_dispat;

    mt->ml[44].dh = NULL;
    mt->ml[45].dh = NULL;

    // Entry zero lets the root handle the buttons that open menus.
    mt->ml[0].ctrl = 1;

    MENU_loadtex(mt, menutexdata);
    mt->m.ctrl = MENU_ctrl_root;
    mt->m.draw = MENU_draw_root;

    mt2 = MENU_const(sizeof(MENU));
    MENU_setup_sohn(mt2, mt);
    mt2->draw = MENU_draw_tail;
    mt2->prio = 0x7FFFFFFF;
    return mt;
}

/*
================
MENU_close

Frees a menu, its children and their textures. The caller must clear any references to them in the menu list.
================
*/
void MENU_close(void *menu)
{
    MENU *mt = menu;
    MENU *elte = mt->elte;

    while (mt->sohn) {
        MENU *mts = mt->sohn;
        MENU *alt = mts->alt;

        MENU_close(mts);
        if (alt) {
            alt->jung = NULL;
        }
        mt->sohn = alt;
    }

    if (mt->jung) {
        ((MENU *) mt->jung)->alt = mt->alt;
    }
    if (mt->alt) {
        ((MENU *) mt->alt)->jung = mt->jung;
    }
    if (elte) {
        if (mt == elte->sohn) {
            elte->sohn = mt->alt;
        }
    }

    if (mt->texc) {
        Z_Free(mt->texc);
        mt->texc = NULL;
    }
    if (mt->texd) {
        Z_Free(mt->texd);
        mt->texd = NULL;
    }
    Z_Free(mt);
}

/*
================
MENU_clrpost

Clears the parameters and results of the menus that scripts open, in all entries but the last
================
*/
void MENU_clrpost(void *menu)
{
    MENULIST *ml = ((MENUROOT *) menu)->ml;
    int i;

    // BUG: i begins with entry 1, but ml with entry 0, so that entry 59 is never cleared.
    for (i = 1; i < 60; i++, ml++) {
        ml->post[0] = ml->post[1] = ml->post[2] = ml->post[3] = ml->post[4] = ml->post[5] = ml->post[6] = ml->post[7] = 0;
    }
}

/*
================
MENU_reset

Gives control back to the root and asks every menu to close immediately.
The root handles the requests without advancing time.
================
*/
void MENU_reset(void *menu)
{
    MENUROOT *mt = menu;
    int i;

    for (i = 1; i < 60; i++) {
        mt->ml[i].cmd = MLC_KILL;
        mt->ml[i].ctrl = 0;
    }
    mt->ml[0].ctrl = 1;
    MENU_update(menu, mt->ml, 0);
}

/*
================
MENU_loadtex

Loads the menu's textures and turns the offsets following the count into pointers.
The first texture is number 1.
================
*/
void MENU_loadtex(void *menu, cdDesc *file)
{
    void *buf;
    int fd;
    int len;
    UINT32 *p;
    int i;
    int j;

    fd = FS_open(file, SCE_RDONLY);
    len = FS_filelength(fd);
    buf = Z_Alloc(len);
    FS_read(fd, buf, len);
    FS_close(fd);
    ((MENU *) menu)->texd = buf;

    p = (UINT32 *) buf + 1;
    j = ((UINT32 *) buf)[0];
    for (i = 0; i < j; i++, p++) {
        *p = (UINT32) buf + *p;
    }
}

/*
================
MENU_loadtex1

Loads a single texture as number 1 by adding the same header that MENU_loadtex expects
================
*/
void MENU_loadtex1(void *menu, cdDesc *file)
{
    void *buf;
    int fd;
    int len;
    UINT32 *p;
    int i;
    int j;

    fd = FS_open(file, SCE_RDONLY);
    len = FS_filelength(fd);
    buf = Z_Alloc(len + 16);

    // The count and offset occupy the first two words of a 16-byte header.
    ((UINT32 *) buf)[0] = 1;
    ((UINT32 *) buf)[1] = 16;
    FS_read(fd, (UINT8 *) buf + 16, len);
    FS_close(fd);
    ((MENU *) menu)->texd = buf;

    p = (UINT32 *) buf + 1;
    j = ((UINT32 *) buf)[0];
    for (i = 0; i < j; i++, p++) {
        *p = (UINT32) buf + *p;
    }
}

/*
================
MENU_setcmd

Leaves a command for the root to handle. Each menu holds only the most recent command.
================
*/
void MENU_setcmd(void *root, int id, int cmd)
{
    ((MENUROOT *) root)->ml[id].cmd = cmd;
}

/*
================
MENU_setparam

Does nothing. Scripts pass parameters through the menu entry's post array.
================
*/
void MENU_setparam(void *root, int id, int pos, int prm)
{
}

/*
================
MENU_ban

A nonzero value blocks the buttons that open the top menu and the dungeon map
================
*/
void MENU_ban(void *root, int val)
{
    ((MENUROOT *) root)->ban = val;
}

/*
================
MENU_updfld_ml

Takes one step towards the values that f selects in the menu's own entry.
Larger values of lv slow the changes to position, size and colour. Drawing priority changes at once.
================
*/
void MENU_updfld_ml(void *menu, void *mlist, int lv, int f)
{
    MENU *mt = menu;
    MENULIST *ml = mlist;
    MISCFLD *nf = &mt->nf;
    int i;
    int j;

    // The shift rounds down. The extra unit keeps small increases from stalling.
    if (f & MLF_X) {
        i = ml->x;
        j = nf->x;
        if (i != j) {
            nf->x += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_Y) {
        i = ml->y;
        j = nf->y;
        if (i != j) {
            nf->y += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_Z) {
        nf->z = ml->z + 0xFFFF28;
        mt->prio = ml->z;
    }
    if (f & MLF_W) {
        i = ml->w;
        j = nf->w;
        if (i != j) {
            nf->w += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_H) {
        i = ml->h;
        j = nf->h;
        if (i != j) {
            nf->h += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }

    // A colour or opacity of 255 in the entry is 128 when drawn.
    if (f & MLF_R) {
        i = (ml->r << 7) / 255;
        j = nf->r;
        if (i != j) {
            nf->r += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_G) {
        i = (ml->g << 7) / 255;
        j = nf->g;
        if (i != j) {
            nf->g += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_B) {
        i = (ml->b << 7) / 255;
        j = nf->b;
        if (i != j) {
            nf->b += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
    if (f & MLF_A) {
        // Bit 0x200 lets a hidden menu fade out without losing the entry's opacity.
        if ((f & 0x200) && (mt->f & MENUF_HIDDEN)) {
            i = 0;
        } else {
            i = (ml->a << 7) / 255;
        }

        j = nf->a;
        if (i != j) {
            nf->a += ((i - j) >> lv) + (i > j ? 1 : 0);
        }
    }
}

/*
================
MENU_updfld_x

Moves the menu one step towards horizontal position n, more slowly for larger values of lv
================
*/
void MENU_updfld_x(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int j;

    j = nf->x;
    if (n != j) {
        nf->x += ((n - j) >> lv) + (n > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_y

Moves the menu one step towards vertical position n, more slowly for larger values of lv
================
*/
void MENU_updfld_y(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int j;

    j = nf->y;
    if (n != j) {
        nf->y += ((n - j) >> lv) + (n > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_z

Sets the menu's priority and depth at once. Siblings with a larger priority draw later.
================
*/
void MENU_updfld_z(void *menu, int n)
{
    ((MENU *) menu)->nf.z = n + 0xFFFF28;
    ((MENU *) menu)->prio = n;
}

/*
================
MENU_updfld_w

Adjusts the menu's width one step towards n, more slowly for larger values of lv
================
*/
void MENU_updfld_w(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int j;

    j = nf->w;
    if (n != j) {
        nf->w += ((n - j) >> lv) + (n > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_h

Adjusts the menu's height one step towards n, more slowly for larger values of lv
================
*/
void MENU_updfld_h(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int j;

    j = nf->h;
    if (n != j) {
        nf->h += ((n - j) >> lv) + (n > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_r

Adjusts the menu's red level one step towards n. A target of 255 gives a drawing value of 128.
================
*/
void MENU_updfld_r(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int i;
    int j;

    i = (n << 7) / 255;
    j = nf->r;
    if (i != j) {
        nf->r += ((i - j) >> lv) + (i > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_g

Adjusts the menu's green level one step towards n. A target of 255 gives a drawing value of 128.
================
*/
void MENU_updfld_g(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int i;
    int j;

    i = (n << 7) / 255;
    j = nf->g;
    if (i != j) {
        nf->g += ((i - j) >> lv) + (i > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_b

Adjusts the menu's blue level one step towards n. A target of 255 gives a drawing value of 128.
================
*/
void MENU_updfld_b(void *menu, int n, int lv)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int i;
    int j;

    i = (n << 7) / 255;
    j = nf->b;
    if (i != j) {
        nf->b += ((i - j) >> lv) + (i > j ? 1 : 0);
    }
}

/*
================
MENU_updfld_a

Fades the menu one step towards n, from 0 for transparent to 255 for opaque.
If f is set, a hidden menu fades out regardless of n.
================
*/
void MENU_updfld_a(void *menu, int n, int lv, int f)
{
    MISCFLD *nf = &((MENU *) menu)->nf;
    int i;
    int j;

    if (f && (((MENU *) menu)->f & MENUF_HIDDEN)) {
        i = 0;
    } else {
        i = (n << 7) / 255;
    }

    j = nf->a;
    if (i != j) {
        nf->a += ((i - j) >> lv) + (i > j ? 1 : 0);
    }
}

/*
================
MENU_update

Advances the menus by the given number of ticks and puts siblings in drawing order.
A controller that closes its menu returns a nonzero value so the update skips its children.
================
*/
void MENU_update(void *menu, void *mlist, int time)
{
    MENU *mt = menu;
    MENU *alt = mt->alt;
    int cond = 0;

    mt->time += time;

    // A controller can close its menu. Only read its sibling link again if it stayed open.
    if (mt->ctrl) {
        cond = ((int (*)(void *, void *, int)) mt->ctrl)(menu, mlist, time);
    }
    if (!cond) {
        alt = mt->alt;
    }

    if (alt) {
        MENU_update(alt, mlist, time);
    } else {
        MENU *ma;
        MENU *mb;
        MENU *mc;

        // Walk back from the last sibling. Save the previous link before moving ma into priority order.
        for (ma = mt; ma; ma = mc) {
            mc = ma->jung;
            for (mb = mt; mb != ma; mb = mb->jung) {
                if (mb->prio < ma->prio) {
                    if (ma->jung) {
                        ((MENU *) ma->jung)->alt = ma->alt;
                    }
                    if (ma->alt) {
                        ((MENU *) ma->alt)->jung = ma->jung;
                    }
                    if (mb->alt) {
                        ((MENU *) mb->alt)->jung = ma;
                    }
                    ma->jung = mb;
                    ma->alt = mb->alt;
                    mb->alt = ma;
                    break;
                }
            }
        }

        // Moving siblings can change which child the parent should draw first.
        if (mt->elte) {
            MENU *elte = mt->elte;

            ma = elte->sohn;
            while (ma->jung) {
                ma = ma->jung;
            }
            elte->sohn = ma;
        }
    }

    if (cond) {
        return;
    }
    if (mt->sohn) {
        MENU_update(mt->sohn, mlist, time);
    }
}

/*
================
MENU_render

Draws siblings in order and visits each one's children on the way back.
Each draw routine gets zero ticks. A nonzero result keeps the old sibling link and skips that menu's children.
================
*/
void MENU_render(void *menu, void *mlist, int time)
{
    MENU *mt = menu;
    MENU *alt = mt->alt;
    int cond = 0;

    if (mt->draw) {
        cond = ((int (*)(void *, void *, int)) mt->draw)(menu, mlist, 0);
    }
    if (!cond) {
        alt = mt->alt;
    }

    if (alt) {
        MENU_render(alt, mlist, time);
    }
    if (cond) {
        return;
    }
    if (mt->sohn) {
        MENU_render(mt->sohn, mlist, time);
    }
}

static int _mode = 0;

/*
================
MENU_ctrl_root

Triangle opens the top menu and Select opens the dungeon map when available.
The root handles pending commands in menu number order and clears each one even if it has no handler.
Returns 0 so the children can update.
================
*/
int MENU_ctrl_root(void *menu, void *mlist, int tick)
{
    MENUROOT *mt = menu;
    MENULIST *ml = mlist;
    GAMECNF *cnf = pWorld->cnf;
    int i;

    if (ml[0].ctrl) {
        int pd = Pad0->trigger;

        if (!mt->ban && player_menu_ready() && _new_mode == 2) {
            if (pd & SCE_PADRup) {
                Pad0->trigger &= ~SCE_PADRup;

                ml[ML_GOLDCRNS].cmd = MLC_CREATE;
                ml[ML_STATWIN].cmd = MLC_CREATE;
                ml[ML_TOPMENU].cmd = MLC_CREATE;
                ml[ML_TOPMENU].ctrl = 1;
                ml[0].ctrl = 0;
                pause_player();
                SND_sfxplay2d_inst(260, 0, 256, 0);
            } else if (pd & SCE_PADselect) {
                DMAPC *dmt = pWorld->dmapc;

                Pad0->trigger &= ~SCE_PADselect;
                if (!dmt->enbl) {
                    SND_sfxplay2d_inst(259, 0, 256, 0);
                } else if (!dmt->ld[dmt->act].img) {
                    SND_sfxplay2d_inst(259, 0, 256, 0);
                } else {
                    ml[ML_DUNMAPL].cmd = MLC_CREATE;
                    ml[ML_DUNMAPL].ctrl = 1;
                    ml[0].ctrl = 0;
                    pause_player();
                }
            }
        }
    }

    // Two of the switches for testing that startup_patch() sets: 8187 lets one button of the sticks stop the game, 8186 the other one start it anew.
    if (GCNF_FLAG(cnf, 8187) && (Pad0->trigger & 0x200)) {
        Pad0->trigger &= ~0x200;
        _mode ^= 1;

        if (_mode) {
            Object *p = npc[0];

            _last_motion = p->h.motion;
            _last_ctrl = ml[0].ctrl;

            p->h.motion = 9;
            in_menu = TRUE;
            ml[0].ctrl = 0;
        } else {
            Object *p = npc[0];

            p->h.motion = _last_motion;
            in_menu = FALSE;
            ml[0].ctrl = _last_ctrl;
        }
    } else if (GCNF_FLAG(cnf, 8186) && (Pad0->trigger & 0x400) && !_mode && ml[0].ctrl) {
        Pad0->trigger &= ~0x400;

        GCNF_reset(pWorld->cnf);
        _change_flag |= 0x1000;
        _new_mode = 0;
    }

    for (i = 0; i < 60; i++, ml++) {
        if (ml->cmd) {
            if (ml->dh) {
                ml->dh(mt, ml);
            }
            ml->cmd = 0;
        }
    }
    return 0;
}

/*
================
MENU_draw_root

Waits for the scene to finish drawing. Returns 0 so the menus can draw over it.
================
*/
int MENU_draw_root(void *menu, void *mlist, int tick)
{
    while (is_dma_busy(SCE_DMA_VIF1)) {
        continue;
    }
    while (isvu1_busy()) {
        continue;
    }
    sceGsSyncPath(0, 0);
    return 0;
}

/*
================
MENU_draw_tail

Adjusts the brightness of the whole picture, including the menus.
Positive values blend in white and negative values blend in black. Returns 0 to keep drawing.
================
*/
int MENU_draw_tail(void *menu, void *mlist, int tick)
{
    GAMECNF *cnf = pWorld->cnf;
    UINT32 z = 0xFFFFFF;    // our name
    int n = cnf->bri;

    if (n) {
        // Both packets use uncached addresses for writing. The DMA queue needs the original pointers.
        {
            struct {
                UINT64 dma, pad;
                UINT64 tag1, reg1;
                UINT64 alphad, alphaa;
                UINT64 testd, testa;
                UINT64 pabed, pabea;
                UINT64 pmdcd, pmdca;
            } *p, *p0;

            p0 = get_packet(6);
            p = UNCACHED(p0);
            p->dma = DMA_TAG_END | 5;
            p->tag1 = SCE_GIF_SET_TAG(4, 1, 0, 0, 0, 1);
            p->reg1 = SCE_GIF_PACKED_AD;
            p->alphad = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0);
            p->alphaa = SCE_GS_ALPHA_1;
            p->testd = SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 1);
            p->testa = SCE_GS_TEST_1;
            p->pabed = 0;
            p->pabea = SCE_GS_PABE_1;
            p->pmdcd = 1;
            p->pmdca = SCE_GS_PRMODECONT;
            add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, p0);
        }

        // The sign selects white or black and the magnitude sets the opacity.
        {
            struct {
                UINT64 dma, pad;
                UINT64 tag1, reg1;
                UINT64 prim;
                UINT8 r0, g0, b0, a0;
                float q0;
                UINT16 x0, y0;
                UINT32 z0;
                UINT16 x1, y1;
                UINT32 z1;
            } *p, *p0;

            p0 = get_packet(4);
            p = UNCACHED(p0);
            p->dma = DMA_TAG_END | 3;
            p->tag1 = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 4);
            p->reg1 = SCE_GS_PRIM | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_XYZ2 << 12);
            p->prim = SCE_GS_SET_PRIM(6, 0, 0, 0, 1, 0, 0, 0, 0);
            p->z0 = p->z1 = z;
            p->q0 = 1.0f;
            p->r0 = p->g0 = p->b0 = n > 0 ? 255 : 0;
            p->a0 = n < 0 ? -n : n;
            p->x0 = 0x8000 - 320 * 16;
            p->x1 = 0x8000 + 320 * 16;
            p->y0 = 0x8000 - 112 * 16;
            p->y1 = 0x8000 + 112 * 16;
            add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, p0);
        }
    }

    rs.update |= 0x02728135;
    return 0;
}
