// iopctrl.c -- loads the game's I/O processor module and sends RPC calls to it

#include "common.h"

static void _wait(int n);
UINT8 _isinit = 0;
IOPC t_iopc;
UINT8 _fbuf[256];

/*
================
_wait

Waits for n passes of a busy loop
================
*/
static void _wait(int n)
{
    while (n != 0) {
        n--;
    }
}

/*
================
IOPC_rpcsync

Checks whether the last RPC call on iopc has finished; if mode is 0, waits until it has.
Returns 0 when idle or not initialised, or non-zero if a call is still running.
================
*/
int IOPC_rpcsync(void *iopc, int mode)
{
    IOPC *t = iopc;
    int ret;

    if (!_isinit) {
        return 0;
    }
    if (!t->lock) {
        return 0;
    }

    ret = sceSifCheckStatRpc(&t->cd.rpcd);
    if (mode == 0) {
        while (ret != 0) {
            ret = sceSifCheckStatRpc(&t->cd.rpcd);
        }
    }
    if (ret == 0) {
        t->lock = 0;
    }
    return ret;
}

/*
================
IOPC_create

Loads the I/O processor module, binds its RPC server and starts the sound controller.
Retries loading and binding until ready, and returns the control block, or NULL if binding fails.
================
*/
void *IOPC_create(UINT8 *module)
{
    IOPC *t = &t_iopc;

    if (_isinit) {
        return t;
    }

    while (sceSifLoadModule((char *) module, 1, disctype() == SCECdDVD ? "1" : "0") < 0) {
        _wait(100000);
    }

    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&t->cd, 0x494F5053, 0) < 0) {
            return NULL;
        }
        if (t->cd.serve) {
            break;
        }
        _wait(100000);
    }

    t->lock = 0;
    _isinit = 1;
    SND_init();
    return t;
}

/*
================
IOPC_sendrpc

Waits for any pending RPC call on iopc and sends a new one, using the control block's buffers where sbuf or rbuf is NULL.
Bit 0 of mode leaves the call asynchronous; returns 0 if not initialised, or the result of sceSifCallRpc.
================
*/
int IOPC_sendrpc(void *iopc, UINT32 cmd, UINT32 mode, void *sbuf, UINT32 ssiz, void *rbuf, UINT32 rsiz)
{
    IOPC *t = iopc;
    int ret;

    if (!_isinit) {
        return 0;
    }
    if (t->lock) {
        IOPC_rpcsync(t, 0);
    }
    t->lock = 1;

    ret = sceSifCallRpc(&t->cd, cmd, mode, sbuf ? sbuf : t->send, ssiz, rbuf ? rbuf : t->recv, rsiz, NULL, NULL);
    if (!(mode & 1)) {
        t->lock = 0;
    }
    return ret;
}

/*
================
IOPC_sendrpc_str

Copies the string str (up to 255 bytes) into _fbuf, padded to a multiple of 16 bytes, and sends it as an RPC call on iopc.
Waits for any pending call first and uses the control block's receive buffer if rbuf is NULL.
Bit 0 of mode leaves the call asynchronous; returns 0 if not initialised, or the result of sceSifCallRpc.
================
*/
int IOPC_sendrpc_str(void *iopc, UINT32 cmd, UINT32 mode, void *str, void *rbuf, UINT32 rsiz)
{
    IOPC *t = iopc;
    UINT8 *s = str;
    UINT8 *d = _fbuf;
    int i;
    int ret;

    if (!_isinit) {
        return 0;
    }
    if (t->lock) {
        IOPC_rpcsync(t, 0);
    }
    t->lock = 1;

    for (i = 0; i < 255; i++, s++, d++) {
        if (!*s) {
            break;
        }
        *d = *s;
    }
    *d = 0;
    i = (i + 16) >> 4;

    ret = sceSifCallRpc(&t->cd, cmd, mode, _fbuf, i << 4, rbuf ? rbuf : t->recv, rsiz, NULL, NULL);
    if (!(mode & 1)) {
        t->lock = 0;
    }
    return ret;
}

/*
================
IOPC_test

Does nothing
================
*/
void IOPC_test(void)
{
}
