// MRCLS_draw (src/miracles.c, 1368 bytes): 3 of 342 instructions differ, the order in which the colour rgbah is put together
//
// OPEN: the original works out r >> 1 behind (g >> 1) << 8, the source here in front of it; everything else is the same. About 2,400 combinations
// of casts and some 45 other forms of the sum were tried (other brackets, other orders, |= in steps, one local for each part). It matches with two
// locals, hr = r >> 1 and hg = (g >> 1) << 8, but hg would have a register, and the debug info has no such variable. curcol and strcol are names of
// ours: with the two numbers in the call 45 instructions differ.
// Also tried: the sum built like MAKEWORD and MAKELONG with 540 sets of casts, division and multiplication in place of the shifts, and the two halves
// taken after r and g are put together (64 forms). Nearest is (r | ((g >> 1) << 9)) >> 1, 4 instructions.
/*
================
MRCLS_draw

Draws the unlocked miracle fairies and their names in depth order around the ring, dimming those that are not selected.
Returns 0.
================
*/
int MRCLS_draw(void *menu, void *mlist, int tick)
{
    MRCLS *mt = menu;
    GAMECNF *cnf;
    FontContainer *fp;
    int i;
    int j;
    int k;
    int ltop;
    int link[9];
    int alp;

    if (mt->m.nf.a == 0) {
        return 0;
    }

    cnf = pWorld->cnf;
    fp = pWorld->font;
    MISC_CompareFLD(&mt->m.nf, &mt->m.lf, NULL);

    {
        float csb[9];
        float snb[9];
        float cs;
        float sn;
        float fz;
        float fw;
        int x;
        int y;
        int w;
        int i1;
        int j1;
        int k1;
        int m1;
        int n1;

        fw = mt->m.nf.w / 256.0f;
        ltop = -1;
        for (i = 0, j = 0, k = 864; i < 9; i++, j += 96, k += 2) {
            if (!GCNF_FLAG(cnf, i + 30)) {
                continue;
            }
            f_sincos(mt->crot[i] + mt->nrot, &snb[i], &csb[i]);
            cs = csb[i];
            sn = snb[i];
            fz = cs + 1.75f;
            x = (int) (cs * fz * fw * 1536.0f) - 1920;
            y = -(int) (sn * fz * fw * 384.0f);
            w = ((cs + 1.0f) * 48.0f + 160.0f) * fw;
            TXS_updvtx_spr(&mt->v[j], &mt->m.nf, MENU_TEXTURE(menu, i + 1), x, y, w, w, 1536, 256);
            TXS_updvtx2_spr(&mt->v[k], &mt->m.nf, x, y, 2688, 256, w, w, 1344, 288);

            for (i1 = 0, j1 = cnf->mfname[i].len, k1 = (i << 4) + 882, m1 = j1 * 20, n1 = m1 * 8;
                    i1 < j1; i1++, k1 += 2, n1 -= 320) {
                TXS_updvtx2_spr(&mt->v[k1], &mt->m.nf, x, y, 320, 192, w, w, n1, 256);
            }

            if (ltop < 0) {
                ltop = i;
                link[i] = -1;
            } else {
                int k = ltop;
                int kb = -1;

                while (k >= 0 && !(csb[i] < csb[k])) {
                    kb = k;
                    k = link[k];
                }
                if (kb >= 0) {
                    link[kb] = i;
                } else {
                    ltop = i;
                }
                link[i] = k;
            }
        }
    }

    alp = mt->m.nf.a;

    {
        UINT32 rgba;
        UINT32 rgbah;
        int cur;
        int i1;
        int j1;
        int k1;
        int n1;
        UINT8 *p;
        UINT32 curcol = 0x80C8C8C8;    // our name
        UINT32 strcol = 0x80646464;    // our name

        rgba = FLD_RGBA(mt->m.nf);
        rgbah = (mt->m.nf.r >> 1) | ((mt->m.nf.g >> 1) << 8) | (((mt->m.nf.b >> 1) | (alp << 8)) << 16);
        cur = mt->p2f[mt->cur];

        GRBAT_reset();
        GRBAT_set_bgn();
        for (i = ltop; i >= 0; i = link[i]) {
            j = i * 96;
            n1 = i * 2 + 864;
            GRBAT_set_fa(&mt->v[n1], 2, 0x40000000, alp);

            for (i1 = 0, j1 = cnf->mfname[i].len, k1 = i * 16 + 882, p = cnf->mfname[i].s;
                    i1 < j1; i1++, k1 += 2, p += 2) {
                n1 = STR_sjis2ktn(p[1] | (p[0] << 8));
                GRBAT_set_font(FNT_getletpt(fp, 0, n1 >> 8, n1 & 0xFF), 0, 20, 24);
                GRBAT_set_fta(&mt->v[k1], 2, i == cur ? curcol : strcol, alp);
            }

            GRBAT_set_txs(&mt->v[j], MENU_TEXTURE(menu, i + 1), i == cur ? rgba : rgbah);
        }
        GRBAT_flush();
    }

    return 0;
}
