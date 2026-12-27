// dmaqueue.c -- queues DMA transfers on channels 0 to 2 (VIF0, VIF1 and GIF)

#include "common.h"

static int dmaEndHandler(int chan, dmaqueue *p, void *addr);
static void start_dma(int chan, sceDmaChan *d, struct _dma_data *p);

static struct _dma_data dma_data_buff[3][128];
static dmaqueue dma_chan_queue[3];
int dma_req_call;
int dma_req_queued;

/*
================
dmaEndHandler

DMA completion interrupt handler for a channel's queue. Starts the next queued transfer, or disables the channel interrupt when the queue is empty.
Always returns 0.
================
*/
static int dmaEndHandler(int chan, dmaqueue *p, void *addr)
{
    int i;

    i = (p->index_current + 1) & 0x7F;
    p->index_current = i;

    if (i == p->index_tail) {
        iDisableDmac(chan);
        p->enabled = 0;
    } else {
        start_dma(chan, p->chanBase, &p->data[i]);
    }

    ExitHandler();
    return 0;
}

/*
================
init_dma_queue

Clears the queues for channels 0 to 2 and binds each one to its DMA channel
================
*/
void init_dma_queue(void)
{
    int i;

    memset(dma_data_buff, 0, sizeof(dma_data_buff));
    memset(dma_chan_queue, 0, sizeof(dma_chan_queue));
    for (i = 0; i < 3; i++) {
        dma_chan_queue[i].handler = -1;
        dma_chan_queue[i].chanBase = sceDmaGetChan(i);
        dma_chan_queue[i].data = dma_data_buff[i];
    }
}

/*
================
close_dma_queue

Unregisters the completion interrupt handlers for channels 0 to 2
================
*/
void close_dma_queue(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (dma_chan_queue[i].handler != -1) {
            RemoveDmacHandler(i, dma_chan_queue[i].handler);
            dma_chan_queue[i].handler = -1;
        }
    }
}

/*
================
reset_dma_queue

Resets the queue state without unregistering handlers. Because the pointer is never advanced in the loop, only channel 0 is actually reset.
================
*/
void reset_dma_queue(void)
{
    int i;
    dmaqueue *p = dma_chan_queue;

    for (i = 0; i < 3; i++) {
        p->enabled = 0;
        p->index_current = p->index_tail = 0;
        // BUG: p is never advanced, so only channel 0 is reset
    }
}

/*
================
add_dma_queue

Appends a transfer to a channel's ring buffer, waiting if the queue is full, and starts DMA if the channel is idle. Registers the channel's
completion handler on first use. Returns the slot index assigned to the request.
================
*/
int add_dma_queue(int chan, int cw, int datalen, void *dma_tag)
{
    dmaqueue *p;
    int i;

    SYNC();
    p = &dma_chan_queue[chan];
    i = p->index_tail;

    while (((i + 1) & 0x7F) == p->index_current) {
        if (chan == SCE_DMA_VIF1) {
            DEBUG_vif_check_stall(1);
        }
    }

    DIntr();
    p->data[i].addr = dma_tag;
    p->data[i].cw = cw;
    p->data[i].qwc = datalen;
    p->index_tail = (i + 1) & 0x7F;

    if (p->handler == -1) {
        p->handler = AddDmacHandler2(chan, (int (*)(int, void *, void *)) dmaEndHandler, 0, p);
    }
    if (!p->enabled) {
        p->enabled = 1;
        start_dma(chan, p->chanBase, &p->data[p->index_current]);
    }

    EIntr();
    return i;
}

/*
================
start_dma

Clears the channel's interrupt status, ensures its interrupt mask is enabled, and kicks off one queued transfer in chain or normal mode
================
*/
static void start_dma(int chan, sceDmaChan *d, struct _dma_data *p)
{
    UINT32 stat_clear_f;

    stat_clear_f = 1 << chan;
    if (!(*D_STAT & (1 << (chan + 16)))) {
        stat_clear_f |= 1 << (chan + 16);
    }
    *D_STAT = stat_clear_f;

    if ((p->cw & (DMA_CHAIN | DMA_INTERLEAVE)) == DMA_CHAIN) {
        d->tadr = p->addr;
    } else {
        d->madr = p->addr;
    }
    d->qwc = p->qwc;
    *(u_int *) &d->chcr = p->cw | DMA_START;
}

/*
================
is_dma_busy

Returns 1 if the channel has queued transfers or an active transfer, 0 otherwise
================
*/
int is_dma_busy(int chan)
{
    dmaqueue *p;

    p = &dma_chan_queue[chan];
    return p->index_current != p->index_tail || p->enabled;
}

/*
================
stop_dma

Halts an active transfer on the channel by pausing the DMA controller and clearing its start bit
================
*/
void stop_dma(int chan)
{
    dmaqueue *p;

    p = &dma_chan_queue[chan];
    if (p->enabled) {
        *D_ENABLEW = 0x10000;
        *(u_int *) &p->chanBase->chcr &= ~DMA_START;
        *D_ENABLEW = 0;
    }
}

/*
================
pause_dma

Suspends the DMA controller if it is not already paused. The chan parameter is ignored; all DMA channels are paused.
================
*/
void pause_dma(int chan)
{
    if (!(*D_ENABLER & 0x10000)) {
        *D_ENABLEW = 0x10000;
    }
}

/*
================
cont_dma

Resumes the DMA controller if it is paused. The chan parameter is ignored; all DMA channels are resumed.
================
*/
void cont_dma(int chan)
{
    if (*D_ENABLER & 0x10000) {
        *D_ENABLEW = 0;
    }
}
