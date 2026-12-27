// tcache.c -- manages video memory for textures and display buffers

#include "common.h"

static TC_LEAF *tc_free_leaf(TCACHE *tp, TC_LEAF *lp);
static void tc_link_leaf(TC_LEAF **p, TC_LEAF *lp);
static void tc_retrieve_block(TCACHE *tp, TC_LEAF *lp, int loc, int size);
static TC_LEAF *tc_alloc_leaf(TCACHE *tp, TextureInfo *tex, int size, int mode, int type);

TC_LEAF *last_prev;
TC_LEAF *last_next;

/*
================
get_leaf

Returns the next record with a zero count, or NULL if there is none.
The caller sets ct to a nonzero value to claim the record.
================
*/
TC_LEAF *get_leaf(TCACHE *p)
{
    int i = p->leaf_next;

    while (p->leaf[i].ct) {
        i = (i + 1) & 0x3FF;
        if (i == p->leaf_next) {
            return NULL;
        }
    }
    p->leaf_next = (i + 1) & 0x3FF;
    return &p->leaf[i];
}

/*
================
TCACHE_create

Returns a new cache, or NULL if allocation fails. All of video memory starts out as one free range of 256-byte blocks.
================
*/
TCACHE *TCACHE_create(void)
{
    TCACHE *p;

    p = Z_Alloc(sizeof(TCACHE));
    if (p) {
        TC_LEAF *q;

        memset(p, 0, sizeof(TCACHE));

        q = get_leaf(p);
        q->ct = 1;
        q->prev = q->next = NULL;
        q->loc = 0;
        q->size = 16384;
        p->freed = q;
    }
    return p;
}

/*
================
TCACHE_history_reset

Saves the texture request count at the start of each frame. The cache uses the older count to find textures
unused since the previous frame began.
================
*/
void TCACHE_history_reset(TCACHE *tc)
{
    tc->hist_prev2 = tc->hist_prev;
    tc->hist_prev = tc->history;
}

/*
================
tc_free_leaf

Releases a range of video memory and clears the texture's link to it.
Returns the record for the whole free range after joining it to its neighbours.
================
*/
static TC_LEAF *tc_free_leaf(TCACHE *tp, TC_LEAF *lp)
{
    TC_LEAF *q;

    last_next = lp->next;
    if (last_next) {
        last_next->prev = lp->prev;
    }
    last_prev = lp->prev;
    if (last_prev) {
        last_prev->next = lp->next;
    } else {
        tp->used = lp->next;
    }

    if (lp->tex) {
        lp->tex->tcache = NULL;
    }
    lp->prev = lp->next = NULL;

    if (!(q = tp->freed)) {
        tp->freed = lp;
        lp->ct = 0;    // BUG: get_leaf can reuse the record at the head of the free list.
        return lp;
    }

    do {
        if (q->loc + q->size == lp->loc) {
            TC_LEAF *t;

            q->size += lp->size;
            lp->ct = 0;

            while ((t = q->next)) {
                if (q->loc + q->size != t->loc) {
                    break;
                }
                q->size += t->size;
                t->ct = 0;
                if ((q->next = t->next)) {
                    q->next->prev = q;
                }
            }
            return q;
        }

        if (lp->loc + lp->size == q->loc) {
            TC_LEAF *t;

            lp->prev = q->prev;
            if (lp->prev) {
                lp->prev->next = lp;
            } else {
                tp->freed = lp;
            }

            lp->next = q->next;
            if (lp->next) {
                lp->next->prev = lp;
            }

            lp->size += q->size;
            q->ct = 0;

            while ((t = lp->prev)) {
                if (t->loc + t->size != lp->loc) {
                    break;
                }
                t->size += lp->size;
                lp->ct = 0;
                if ((t->next = lp->next)) {
                    t->next->prev = t;
                }
                lp = t;
            }
            return lp;
        }

        if (lp->loc < q->loc) {
            lp->prev = q->prev;
            if (lp->prev) {
                lp->prev->next = lp;
            } else {
                tp->freed = lp;
            }

            lp->next = q;
            q->prev = lp;
            return lp;
        }
        if (!q->next) {
            lp->prev = q;
            q->next = lp;
            lp->next = NULL;
            return lp;
        }
        q = q->next;
    } while (q);

    return NULL;
}

/*
================
TCACHE_init

Releases dynamic textures and clears the history. Static allocations such as the display and depth buffers survive the reset.
================
*/
void TCACHE_init(TCACHE *tp)
{
    TC_LEAF *lp;
    TC_LEAF *t;

    for (lp = tp->used; lp; lp = t) {
        t = lp->next;
        if (lp->ct == -1) {
            continue;
        }
        tc_free_leaf(tp, lp);
    }
    tp->history = tp->hist_prev = tp->hist_prev2 = 0;
}

/*
================
tc_link_leaf

Inserts a new allocation into the used list, lowest block number first
================
*/
static void tc_link_leaf(TC_LEAF **p, TC_LEAF *lp)
{
    if (!*p) {
        *p = lp;
        lp->prev = NULL;
        lp->next = NULL;
        return;
    }

    while (1) {
        TC_LEAF *q = *p;

        if (lp->loc < q->loc) {
            if ((lp->prev = q->prev)) {
                lp->prev->next = lp;
            } else {
                *p = lp;
            }

            lp->next = q;
            q->prev = lp;
            return;
        }
        if (!q->next) {
            lp->next = NULL;
            q->next = lp;
            lp->prev = q;
            return;
        }
        p = &q->next;
    }
}

/*
================
tc_retrieve_block

Takes size blocks starting at loc out of the free list. The caller keeps lp for that range.
The cache needs a spare record for each piece left over.
================
*/
static void tc_retrieve_block(TCACHE *tp, TC_LEAF *lp, int loc, int size)
{
    TC_LEAF *pp;

    if (lp->loc != loc) {
        pp = get_leaf(tp);
        if (!(pp->prev = lp->prev)) {
            tp->freed = pp;
        } else {
            pp->prev->next = pp;
        }

        lp->prev = pp;
        pp->next = lp;

        // BUG: The leading piece keeps the spare record's old location.
        pp->size = loc - lp->loc;
        lp->loc = loc;
        lp->size -= pp->size;
        pp->ct = 1;
    }

    if (lp->size > size) {
        pp = get_leaf(tp);
        if (!(pp->prev = lp->prev)) {
            tp->freed = pp;
        } else {
            pp->prev->next = pp;
        }

        if ((pp->next = lp->next)) {
            pp->next->prev = pp;
        }

        pp->size = lp->size - size;
        lp->size = size;
        pp->loc = lp->loc + size;
        pp->ct = 1;
    } else {
        if ((pp = lp->prev)) {
            if ((pp->next = lp->next)) {
                pp->next->prev = pp;
            }
        } else {
            tp->freed = lp->next;
            if (lp->next) {
                lp->next->prev = NULL;
            }
        }
    }
}

/*
================
tc_alloc_leaf

Reserves video memory, evicting textures if necessary, and returns the record or NULL on failure.
A nonzero mode aligns the start to a multiple of 32 blocks. A zero type protects the allocation from eviction and resets.
================
*/
static TC_LEAF *tc_alloc_leaf(TCACHE *tp, TextureInfo *tex, int size, int mode, int type)
{
    TC_LEAF *lp;
    TC_LEAF *pp;
    UINT64 ct;
    BOOL try_free = FALSE;

    ct = type ? tp->history : -1;

retry:
    for (lp = tp->freed; lp; lp = lp->next) {
        if (lp->size >= size) {
            if (mode) {
                int aligned_loc = (lp->loc + 31) & ~31;

                if (lp->loc + lp->size < aligned_loc + size) {
                    continue;
                }
                tc_retrieve_block(tp, lp, aligned_loc, size);
            } else {
                tc_retrieve_block(tp, lp, lp->loc, size);
            }
            tc_link_leaf(&tp->used, lp);

            lp->tex = tex;
            lp->ct = ct;
            return lp;
        }
    }

    if (try_free) {
        return NULL;
    } else {
        INT64 lru = 0x7FFFFFFFFFFFFFFFL;

        // Prefer to replace just one texture, the least recently used one that fits.
        pp = NULL;
        for (lp = tp->used; lp; lp = lp->next) {
            if (lp->ct < 0) {
                continue;
            }
            if (lp->size >= size) {
                if (mode) {
                    int aligned_loc = (lp->loc + 31) & ~31;

                    if (lp->loc + lp->size < aligned_loc + size) {
                        continue;
                    }
                }
                if (lp->ct < lru) {
                    pp = lp;
                    lru = lp->ct;
                }
            }
        }

        if (!(lp = pp)) {
            if (!try_free) {
                // Try once more after freeing textures unused since the previous frame began.
                // BUG: Freeing lp changes the next link that the loop follows.
                for (lp = tp->used; lp; lp = lp->next) {
                    if (lp->ct < 0) {
                        continue;
                    }
                    if (lp->ct <= tp->hist_prev2) {
                        tc_free_leaf(tp, lp);
                    }
                }
                try_free = TRUE;
                goto retry;
            }
        }

        lp = tc_free_leaf(tp, lp);

        if (mode) {
            tc_retrieve_block(tp, lp, (lp->loc + 31) & ~31, size);
        } else {
            tc_retrieve_block(tp, lp, lp->loc, size);
        }
        tc_link_leaf(&tp->used, lp);

        lp->tex = tex;
        lp->ct = ct;
        return lp;
    }
}

/*
================
TCACHE_free

Releases the texture's video memory and clears its cache entry if it has one
================
*/
void TCACHE_free(TCACHE *tc, TextureInfo *tp)
{
    if (tp->tcache) {
        tc_free_leaf(tc, tp->tcache);
    }
}

/*
================
TCACHE_alloc_static

Reserves video memory across resets and returns the first block number, or 0xFFFFFFFF on failure.
Pass NULL for a display or depth buffer. If given a texture, this drops its old cache entry without linking the new one.
================
*/
DWORD TCACHE_alloc_static(TCACHE *tp, int mode, int blocksize, TextureInfo *tex)
{
    TC_LEAF *lp;

    if (tex && tex->tcache) {
        TCACHE_free(tp, tex);
    }

    lp = tc_alloc_leaf(tp, tex, blocksize, mode, 0);
    if (lp) {
        return lp->loc;
    }
    return -1;
}

/*
================
TCACHE_alloc_dynamic

Returns the texture's first block number, or 0xFFFFFFFF if there is no room.
A cache hit counts as a fresh use. A miss queues an upload if the allocation succeeds.
================
*/
DWORD TCACHE_alloc_dynamic(TCACHE *tp, int mode, TextureInfo *tex)
{
    TC_LEAF *p;

    tp->history++;

    if ((p = tex->tcache)) {
        p->ct = tp->history;
        return p->loc;
    }

    p = tc_alloc_leaf(tp, tex, tex->blksize, mode, 1);
    if (p) {
        tex->tcache = p;
        load_texture(tex, p->loc);
        return p->loc;
    }
    return -1;
}

/*
================
load_texture

Queues a texture upload starting at block loc in video memory. For an 8-bit indexed texture the palette occupies
the first four blocks. The caller must keep the source data available until the transfer finishes.
================
*/
void load_texture(TextureInfo *tp, int loc)
{
    UINT32 *tags;
    ULONG64 *p;
    DWORD dbw;
    void *data;

    // Write through the uncached address and give DMA the original packet address.
    tags = get_packet(8);
    p = UNCACHED(tags);
    data = tp->data;

    if (tp->fmt == SCE_GS_PSMT8) {
        *p = DMA_TAG_CNT | 6;
        p += 2;

        *p++ = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);                        *p++ = SCE_GIF_PACKED_AD;
        *p++ = SCE_GS_SET_BITBLTBUF(0, 0, 0, loc, 1, SCE_GS_PSMCT32);    *p++ = SCE_GS_BITBLTBUF;
        *p++ = SCE_GS_SET_TRXREG(16, 16);                                *p++ = SCE_GS_TRXREG;
        *p++ = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);                         *p++ = SCE_GS_TRXPOS;
        *p++ = SCE_GS_SET_TRXDIR(0);                                     *p++ = SCE_GS_TRXDIR;
        *p++ = SCE_GIF_SET_TAG(64, 1, 0, 0, 2, 0);                       *p++ = 0;

        *p = 64 | ((ULONG64) (UINT32) data << 32);
        add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, tags);

        data = (DWORD *) data + 256;
        loc += 4;

        tags = get_packet(8);
        p = UNCACHED(tags);
    }

    // The graphics chip measures the destination width in groups of 64 pixels.
    dbw = (tp->w32 + 63) >> 6;

    *p = DMA_TAG_CNT | 6;
    p += 2;

    *p++ = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);                        *p++ = SCE_GIF_PACKED_AD;
    *p++ = SCE_GS_SET_BITBLTBUF(0, 0, 0, loc, dbw, SCE_GS_PSMCT32);  *p++ = SCE_GS_BITBLTBUF;
    *p++ = SCE_GS_SET_TRXREG(tp->w32, tp->h32);                      *p++ = SCE_GS_TRXREG;
    *p++ = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);                         *p++ = SCE_GS_TRXPOS;
    *p++ = SCE_GS_SET_TRXDIR(0);                                     *p++ = SCE_GS_TRXDIR;
    *p++ = SCE_GIF_SET_TAG(tp->imagesize >> 4, 1, 0, 0, 2, 0);       *p++ = 0;

    // The last DMA tag gives the image length in quadwords and points at the pixels.
    *p = (tp->imagesize >> 4) | ((ULONG64) (UINT32) data << 32);

    add_dma_queue(SCE_DMA_GIF, DMA_FROM_MEMORY | DMA_CHAIN, 0, tags);
}
