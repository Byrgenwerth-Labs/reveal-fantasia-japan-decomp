// console.c -- the on-screen text console and its scrollback

#include "common.h"

/*
================
CON_create

Returns a new console attached to the parent menu elte. It starts hidden and shows eight of its 512 lines when opened.
================
*/
void *CON_create(void *elte)
{
    CONSOLE *mt;
    int i;

    mt = MENU_const(sizeof(CONSOLE));
    MENU_setup_sohn(mt, elte);

    FNT_winsetup2(&mt->at, &mt->wv, 0, 0, 608 * 16, 80 * 16, 20, 24, 640, 224, 0, 0);
    mt->at.w = 205;
    mt->at.h = 214;
    mt->at.f = 0;
    mt->wv.lwait = 0;

    mt->nf.x = 0x8000;
    mt->nf.y = 0x8000;
    mt->nf.w = 256;
    mt->nf.h = 256;
    mt->nf.z = 0xFFFF2E;
    mt->lf.x = mt->lf.y = mt->lf.z = 999999;
    mt->lf.w = mt->lf.h = 256;
    mt->nf.r = mt->nf.g = mt->nf.b = mt->nf.a = 128;
    mt->lf.r = mt->lf.g = mt->lf.b = mt->lf.a = 0;

    mt->mode = 0;
    mt->dlin = 8;
    mt->uside = -100 * 16;
    mt->dside = 100 * 16;
    mt->cmod = 0;
    mt->tlin = 0;
    mt->curx = 0;
    mt->cury = 0;
    mt->f = 0;
    for (i = 0; i < 512; i++) {
        mt->d[i][0] = 0;
    }

    mt->m.ctrl = CON_ctrl;
    mt->m.draw = CON_draw;
    return mt;
}

/*
================
CON_close

Releases the text cells and closes the console menu
================
*/
void CON_close(void *menu)
{
    FNT_relcell(&((CONSOLE *) menu)->wv);
    MENU_close(menu);
}

/*
================
CON_ctrl

Scrolls through earlier output with the right stick. Scrolling down to the last line resumes automatic scrolling. Returns zero.
================
*/
int CON_ctrl(void *menu, void *mlist, int tick)
{
    CONSOLE *mt = menu;

    if (mt->mode) {
        int n = Pad0->r3v;

        if (n > 40) {
            n -= 40;
            mt->cmod += n * 16;
            while (mt->cmod >= 256) {
                // Stop when the last line is visible, even if the window isn't full.
                mt->tlin = MIN(mt->tlin + 1, MAX(mt->cury - mt->dlin + 1, 0));
                mt->cmod -= 256;
            }
            if (mt->tlin + mt->dlin <= mt->cury) {
                mt->f |= 1;
            } else {
                mt->f &= ~1;
            }
        } else if (n < -40) {
            n += 40;
            mt->cmod += n * 16;
            while (mt->cmod <= -256) {
                if (mt->tlin) {
                    mt->tlin--;
                }
                mt->cmod += 256;
            }
            mt->f |= 1;
        }
    }
    return 0;
}

/*
================
CON_draw

Draws the console at the top of the screen in mode 1 and at the bottom in mode 2. Other modes hide it. Returns zero.
================
*/
int CON_draw(void *menu, void *mlist, int tick)
{
    CONSOLE *mt = menu;
    int i;
    int alp;

    alp = mt->nf.a;
    MISC_CompareFLD(&mt->nf, &mt->lf, NULL);
    switch (mt->mode) {
    case 1:
        TXS_updvtx2(mt->v, &mt->nf, -304 * 16, mt->uside, 608 * 16, mt->dlin * 160);
        break;
    case 2:
        TXS_updvtx2(mt->v, &mt->nf, -304 * 16, mt->dside - mt->dlin * 160, 608 * 16, mt->dlin * 160);
        break;
    default:
        return 0;
    }
    mt->wv.nf = mt->nf;

    GRBAT_reset();
    GRBAT_set_bgn();
    GRBAT_set_fa(mt->v, GRB_RECT, 0x50000000, alp);
    GRBAT_flush();

    mt->at.y = 0;
    for (i = 0; i < mt->dlin; i++) {
        FNT_str(pWorld->font, &mt->at, 0, mt->d[mt->tlin + i]);
        mt->at.x = 0;
        mt->at.y += 160;
    }
    return 0;
}

/*
================
CON_cls

Clears all saved lines and moves the cursor to the first line. Does nothing while output is disabled.
================
*/
void CON_cls(void *menu)
{
    CONSOLE *mt = menu;
    int i;

    if (mt->f & 2) {
        return;
    }
    mt->tlin = 0;
    mt->curx = 0;
    mt->cury = 0;
    for (i = 0; i < 512; i++) {
        mt->d[i][0] = 0;
    }
}

/*
================
CON_cr

Starts a new line and drops the oldest line if all 512 are in use. The view follows new lines unless the reader has scrolled back.
================
*/
void CON_cr(void *menu)
{
    CONSOLE *mt = menu;

    if (mt->f & 2) {
        return;
    }
    mt->curx = 0;
    mt->cury++;
    while (mt->cury >= 512) {
        // The last line keeps its old text until the next character overwrites it.
        mt->d[511][76] = 0;
        mt->d[511][77] = 0;
        memcpy(mt->d[0], mt->d[1], sizeof(mt->d) - sizeof(mt->d[0]));
        if ((mt->f & 1) && mt->tlin) {
            mt->tlin--;
        }
        mt->cury--;
    }
    if (mt->f & 1) {
        return;
    }
    mt->tlin = MAX(mt->cury - mt->dlin + 1, 0);
}

/*
================
CON_ch

Appends the low byte of c, wrapping after 76 bytes. With bit 0 of opt set, converts c to Shift-JIS and writes both bytes.
================
*/
void CON_ch(void *menu, int opt, int c)
{
    CONSOLE *mt = menu;

    if (mt->f & 2) {
        return;
    }
    if (opt & 1) {
        opt &= ~1;
        c = STR_ktn2sjis(STR_ank2ktn(c, 0));
        CON_ch(menu, opt, c >> 8);
        CON_ch(menu, opt, c);
        return;
    }
    if (mt->curx >= 76) {
        CON_cr(menu);
    }
    mt->d[mt->cury][mt->curx] = c;
    mt->d[mt->cury][mt->curx + 1] = 0;
    mt->curx++;
}

/*
================
CON_str

Appends a string without interpreting format codes. With bit 0 of opt set, converts single-byte characters to Shift-JIS
and copies existing pairs unchanged.
================
*/
void CON_str(void *menu, int opt, UINT8 *s)
{
    UINT8 *c;

    if (((CONSOLE *) menu)->f & 2) {
        return;
    }
    if (opt & 1) {
        int d1;
        int d2;

        opt &= ~1;
        for (c = s; *c; c++) {
            d1 = c[0];
            d2 = c[1];
            switch (*c >> 4) {
            case 0x8:
            case 0x9:
            case 0xE:
            case 0xF:
                if (d2) {
                    CON_ch(menu, opt, d1);
                    CON_ch(menu, opt, d2);
                    c++;
                }
                break;
            default:
                if (d2) {
                    d1 = STR_ank2ktn(d1, d2);
                    if (d1 < 0) {
                        // The kana and its voicing mark form one character.
                        d1 = -d1;
                        c++;
                    }
                    d1 = STR_ktn2sjis(d1);
                } else {
                    d1 = STR_ktn2sjis(STR_ank2ktn(d1, 0));
                }
                CON_ch(menu, opt, d1 >> 8);
                CON_ch(menu, opt, d1);
                break;
            }
        }
    } else {
        for (c = s; *c; c++) {
            CON_ch(menu, opt, *c);
        }
    }
}

/*
================
CON_printf

Appends formatted text to the console. Each value takes one 32-bit word in args, including a float for %f.
Use %% and $$ to print the two signs literally.
================
*/
void CON_printf(void *menu, int opt, UINT8 *s, void *args)
{
    CONSOLE *mt = menu;
    int ch;
    int cl;
    UINT32 *argp = args;

    if (mt->f & 2) {
        return;
    }

    while (1) {
        ch = *s++;
        if (!ch) {
            return;
        }
        if (ch < 0x20) {
            switch (ch) {
            case '\n':
                if (mt->curx) {
                    CON_cr(menu);
                }
                break;
            case '\f':
                CON_cls(menu);
                break;
            case '\r':
                CON_cr(menu);
                break;
            case '\t':
            case 0x0F:
                break;
            case '\v':
            case 0x0E:
                s += 2;
                break;
            }
            continue;
        } else if (ch == '$') {
            ch = *s++;
            if (ch == '$') {
                CON_ch(menu, opt, '$');
                continue;
            }
        } else if (ch == '%') {
            UINT8 buf[64];
            int mf = 0;
            int t1 = -1;
            int t2 = -1;

            while (1) {
                ch = *s;
                if (ch == '-') {
                    s++;
                } else if (ch == '+') {
                    mf |= 1;
                    s++;
                } else if (ch == '#') {
                    // BUG: The loop reads the same '#' forever.
                    mf |= 0x10;
                } else {
                    break;
                }
            }
            if (*s == '0') {
                mf |= 2;
                s++;
            }

            while (1) {
                ch = *s;
                if (ch >= '0' && ch <= '9') {
                    if (t1 < 0) {
                        t1 = 0;
                    }
                    t1 = t1 * 10 + ch - '0';
                    s++;
                } else {
                    break;
                }
            }
            if (*s == '.') {
                s++;
                while (1) {
                    ch = *s;
                    if (ch >= '0' && ch <= '9') {
                        if (t2 < 0) {
                            t2 = 0;
                        }
                        t2 = t2 * 10 + ch - '0';
                        s++;
                    } else {
                        break;
                    }
                }
            }

            ch = *s++;
            switch (ch) {
            case '%':
                CON_ch(menu, opt, '%');
                continue;
            case 'd':
            case 'i':
                if (t1 == -1) {
                    t1 = 0;
                }
                CON_str(menu, opt, STR_dec2str(buf, *argp, t1, mf));
                argp++;
                continue;
            case 'u':
                if (t1 == -1) {
                    t1 = 0;
                }
                CON_str(menu, opt, STR_udec2str(buf, *argp, t1, mf));
                argp++;
                continue;
            case 'f':
                if (t1 == -1) {
                    t1 = 0;
                }
                if (t2 == -1) {
                    t2 = 6;
                }
                CON_str(menu, opt, STR_float2str(buf, *(float *) argp, (t1 & 0xFFFF) | (t2 << 16), mf));
                argp++;
                continue;
            case 'o':
                if (t1 == -1) {
                    t1 = 0;
                }
                CON_str(menu, opt, STR_oct2str(buf, *argp, t1, mf));
                argp++;
                continue;
            case 'X':
                mf |= 8;
                // fall through
            case 'x':
                if (t1 == -1) {
                    t1 = 0;
                }
                CON_str(menu, opt, STR_uhex2str(buf, *argp, t1, mf));
                argp++;
                continue;
            case 'c':
                CON_ch(menu, opt, *(UINT8 *) argp);
                for (t1 -= 2; t1 > 0; t1--) {
                    CON_ch(menu, opt, ' ');
                }
                argp++;
                continue;
            case 'C': {
                int n = *(UINT16 *) argp;

                if (n >> 8) {
                    CON_ch(menu, opt & ~1, n >> 8);
                    CON_ch(menu, opt & ~1, n);
                } else {
                    CON_ch(menu, opt, n);
                }
                for (t1 -= 2; t1 > 0; t1--) {
                    CON_ch(menu, opt, ' ');
                }
                argp++;
                continue;
            }
            case 's': {
                UINT8 *c;

                CON_str(menu, opt, (UINT8 *) *argp);
                for (c = (UINT8 *) *argp; *c; c++) {
                    t1--;
                }
                for (; t1 > 0; t1--) {
                    CON_ch(menu, opt, ' ');
                }
                argp++;
                continue;
            }
            case 'p':
                if (t1 == -1) {
                    t1 = 0;
                }
                CON_str(menu, opt, STR_uhex2str(buf, *argp, t1, mf | 0x10 | 2));
                argp++;
                continue;
            }
        } else {
            switch (ch >> 4) {
            case 0x8:
            case 0x9:
            case 0xE:
            case 0xF:
                cl = *s;
                if (!cl) {
                    return;
                }
                CON_ch(menu, opt, STR_sjis2ktn((ch << 8) | cl));
                s++;
                continue;
            }
        }
        CON_ch(menu, opt, ch);
    }
}
