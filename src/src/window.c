// window.c -- dialogue windows, choices and the speaker's nameplate

#include "common.h"

/*
================
WS_create

Returns a new window system with num_windows free slots, or NULL if allocation fails
================
*/
WindowSystem *WS_create(INT32 num_windows)
{
    WindowSystem *p;
    INT32 size;

    size = sizeof(WindowSystem) + num_windows * sizeof(WINDOW);
    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->num_windows = num_windows;
    }
    return p;
}

/*
================
WS_close

Frees the window system. Call WS_reset first if any open windows still hold text.
================
*/
void WS_close(WindowSystem *ws)
{
    int i;

    for (i = 0; i < ws->num_windows; i++) {
        // There is nothing to do for a window: WS_reset() releases the text.
    }
    Z_Free(ws);
}

/*
================
WS_reset

Releases the text in all open windows and makes their slots available again.
The nameplate and the count of open choice windows stay as they are.
================
*/
void WS_reset(WindowSystem *ws)
{
    WINDOW *w;
    int i;

    for (w = ws->window, i = 0; i < ws->num_windows; i++, w++) {
        if (w->flag & 1) {
            WND_release(w);
        }
    }
}

/*
================
WS_update

Advances the text in each open window. Only the window in the first slot controls the speaker's nameplate.
================
*/
void WS_update(WindowSystem *ws, int dtime)
{
    WINDOW *win = ws->window;
    MENULIST *ml = &pWorld->menu->ml[ML_NAMEPLT];
    int i;

    for (i = 0; i < ws->num_windows; i++, win++) {
        if (!(win->flag & 1)) {
            continue;
        }

        if (i == 0) {
            if (ml->ut) {
                if (!win->nwdf) {
                    ml->cmd = MLC_CLOSE;
                }
            } else if (win->nwdf) {
                ml->cmd = MLC_CREATE;
            }
        }
        FNT_updatewin(pWorld->font, &win->fontwv, &win->fontdef, dtime);
    }
}

/*
================
WS_render

Draws each open window in slot order. A window's own drawing routine runs before its text is drawn.
================
*/
void WS_render(WindowSystem *ws)
{
    WINDOW *win = ws->window;
    int i;
    int need_reset;

    for (i = 0, need_reset = 0; i < ws->num_windows; i++, win++) {
        if (!(win->flag & 1)) {
            continue;
        }
        if (win->draw) {
            win->draw(pWorld->font, &win->fontwv, &win->fontdef);
        }
        FNT_renderwin(pWorld->font, &win->fontwv, &win->fontdef);
        need_reset = 1;
    }

    if (need_reset) {
        FNT_resetreg(pWorld->font, &win->fontwv);
    }
}

/*
================
WND_open

Opens a dialogue window w characters wide and h lines high at the player's chosen text speed.
Returns the first free window, or NULL if all are in use.
================
*/
WINDOW *WND_open(WindowSystem *ws, int x, int y, int w, int h)
{
    WINDOW *win = ws->window;
    int i;

    for (i = 0; i < ws->num_windows; i++, win++) {
        if (!(win->flag & 1)) {
            win->flag = 1;
            FNT_winsetup(&win->fontdef, &win->fontwv, x, y, w, h, 20, 24, 640, 224, 0, 0);

            win->fontwv.hook = FNT_ctrlstandard;
            win->fontwv.lwait = pWorld->cnf->lwait;
            win->issel = 0;

            win->fontwv.f |= 0x08 | 0x80;
            win->fontwv.f |= 0x40;
            win->fontdef.f |= 1;
            return win;
        }
    }
    return NULL;
}

/*
================
WND_open_select_window

Opens a window for h choices with the cursor on the first row. Dialogue ignores button presses while a choice window is open.
Returns the first free window, or NULL if all are in use.
================
*/
WINDOW *WND_open_select_window(WindowSystem *ws, int x, int y, int w, int h)
{
    WINDOW *win = ws->window;
    int i;

    for (i = 0; i < ws->num_windows; i++, win++) {
        if (!(win->flag & 1)) {
            win->flag = 1;
            FNT_winsetup(&win->fontdef, &win->fontwv, x, y, w, h, 20, 24, 640, 224, 0, 0);

            win->fontwv.hook = FNT_ctrlselect;
            win->fontwv.lwait = 0;
            win->fontwv.sel = 0;
            win->fontwv.cur = 1;
            win->fontwv.smax = h;
            win->issel = 1;
            pWorld->font->issel++;

            win->fontwv.f |= 0x08 | 0x80;
            win->fontwv.f |= 0x20;    // Show the choice cursor.
            win->fontdef.f |= 1;
            return win;
        }
    }
    return NULL;
}

/*
================
WND_close

Closes the window and asks the menu to hide the nameplate if the window occupies the first slot.
Closing the last choice window lets dialogue respond to buttons again. Always returns 0.
================
*/
int WND_close(WINDOW *w)
{
    if (w == &pWorld->window->window[0]) {
        MENULIST *ml = &pWorld->menu->ml[ML_NAMEPLT];

        if (ml->ut) {
            ml->cmd = MLC_CLOSE;
        }
    }

    w->name[0] = 0;
    w->nwdf = 0;

    if (w->issel) {
        w->issel = 0;
        pWorld->font->issel--;
    }

    w->flag |= 2;
    WND_release(w);
    return 0;
}

/*
================
WND_release

Frees the window's text and makes its slot available again. Use WND_close to dismiss a choice window or a nameplate.
Always returns 0.
================
*/
int WND_release(WINDOW *w)
{
    FNT_relcell(&w->fontwv);
    w->flag = 0;

    return 0;
}

/*
================
WND_printf

Queues formatted text for the window. Pass NULL for param when the text needs no arguments.
================
*/
void WND_printf(WINDOW *win, char *text, int *param)
{
    FNT_printf(pWorld->font, &win->fontdef, 1, (UINT8 *) text, param);
}

/*
================
WND_chgbear

Overrides the script's bear setting for this window. Only the low byte of type is used.
================
*/
void WND_chgbear(WINDOW *win, int type)
{
    win->fontwv.bear = type;
}
