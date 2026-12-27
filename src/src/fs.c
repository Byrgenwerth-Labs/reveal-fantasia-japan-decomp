// fs.c -- file access in the game's archive, including decompression and background reads

#include "common.h"

static int FS_get_handle(void);
static void _bgr_main(void);
static int a_handle;
static fio finfo[4];
static UINT8 _bgrstack[2048];
static UINT8 _bgrfile[256];

/*
================
FS_init

Clears the open-file table and marks the archive as closed
================
*/
void FS_init(void)
{
    memset(finfo, 0, sizeof(finfo));
    a_handle = -1;
}

/*
================
FS_shutdown

Closes the archive if it is open
================
*/
void FS_shutdown(void)
{
    if (a_handle >= 0) {
        close(a_handle);
    }
    a_handle = -1;
}

/*
================
FS_get_handle

Returns the index of a free slot in the open-file table, or -1 if all four are in use
================
*/
static int FS_get_handle(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (finfo[i].size == 0) {
            return i;
        }
    }
    return -1;
}

/*
================
FS_open

Opens an entry in the game's archive, opening the archive itself first if needed. Stops voice playback and notifies the I/O processor before
opening. Returns a handle index from 0 to 3, or -1 if no slot is free or opening fails.
================
*/
INT32 FS_open(cdDesc *file, INT32 mode)
{
    INT32 fd;
    CHAR s[256];    // unused

    fd = FS_get_handle();
    if (fd < 0) {
        return fd;
    }

    sig_reset_customtimer = 1;
    SND_resettimer();
    SND_voxstop(1);
    IOPC_sendrpc(&t_iopc, 0x1010000, 2, NULL, 0, NULL, 0);

    if (a_handle < 0) {
        do {
            a_handle = sceOpen(arch_file, mode);
        } while (a_handle < 0);
    }
    if (a_handle < 0) {
        IOPC_sendrpc(&t_iopc, 0x1020000, 2, NULL, 0, NULL, 0);
        fd = -1;
    } else {
        fio *f = &finfo[fd];

        f->handle = a_handle;
        f->offset = file->pos * 2048;
        f->size = file->size;
        f->current = 0;
        FS_seek(fd, 0, SCE_SEEK_SET);
    }
    return fd;
}

/*
================
FS_seek

Moves the read position within an open archive entry according to mode (SCE_SEEK_SET, SCE_SEEK_CUR or SCE_SEEK_END). Returns the new offset from
the start of the entry.
================
*/
UINT32 FS_seek(INT32 fd, UINT32 pos, INT32 mode)
{
    fio *f;
    int d;

    f = &finfo[fd];
    d = f->offset;
    switch (mode) {
    case SCE_SEEK_SET:
        d += pos;
        break;
    case SCE_SEEK_CUR:
        d += pos + f->current;
        break;
    case SCE_SEEK_END:
        d += pos + f->size;
        break;
    }
    do {
        // BUG: d counts from the start of the archive already, so mode has to be SCE_SEEK_SET. The game itself only calls it with that
        d = sceLseek(f->handle, d, mode) - f->offset;
    } while (d < 0);
    f->current = d;
    return d;
}

/*
================
FS_load_file

Reads a whole archive entry into a newly allocated buffer. Writes the number of bytes read to *len if len is given, and returns the buffer, or
NULL if opening or allocation fails.
================
*/
void *FS_load_file(cdDesc *file, DWORD *len)
{
    INT32 fh;

    fh = FS_open(file, SCE_RDONLY);
    if (fh >= 0) {
        void *data;
        int n;
        int size;

        size = FS_filelength(fh);
        n = 0;
        data = Z_Alloc(size);
        if (data) {
            n = FS_read(fh, data, size);
        }
        FS_close(fh);
        if (len) {
            *len = n;
        }
        return data;
    }
    return NULL;
}

/*
================
FS_load_zfile

Reads an archive entry into a newly allocated buffer, replacing it with the decompressed data if it starts with the LZ header. Writes the final
byte size to *len if len is given, and returns the buffer.
================
*/
void *FS_load_zfile(cdDesc *file, DWORD *len)
{
    DWORD size;
    BYTE *data;

    data = FS_load_file(file, &size);
    if (*(WORD *) data == 0x5A4C) {
        DWORD len = data[2];
        void *buff;

        len += data[3] << 8;
        len += data[4] << 16;
        len += data[5] << 24;
        buff = Z_Alloc(len);
        uncompress(buff, &len, &data[6], size - 6);
        Z_Free(data);
        data = buff;
        size = len;
    }
    if (len) {
        *len = size;
    }
    return data;
}

/*
================
FS_filelength

Returns the size in bytes of an open archive entry
================
*/
UINT32 FS_filelength(INT32 fd)
{
    return finfo[fd].size;
}

/*
================
FS_tell

Returns the current read position in bytes within an open archive entry
================
*/
UINT32 FS_tell(INT32 fd)
{
    return finfo[fd].current;
}

/*
================
FS_close

Closes the archive handle, frees the open-file slot and notifies the I/O processor
================
*/
void FS_close(INT32 fd)
{
    sceClose(finfo[fd].handle);
    a_handle = -1;
    finfo[fd].size = 0;
    IOPC_sendrpc(&t_iopc, 0x1020000, 3, NULL, 0, NULL, 0);
}

/*
================
FS_read

Reads size bytes from an open archive entry into data, retrying on error, and advances the read position. Returns the number of bytes read.
================
*/
UINT32 FS_read(INT32 fd, void *data, UINT32 size)
{
    fio *f;
    int n;

    f = &finfo[fd];
    do {
        n = sceRead(f->handle, data, size);
    } while (n < 0);
    f->current += n;
    return n;
}

/*
================
FS_write

Writes size bytes from data to an open archive entry and advances the position. Returns the number of bytes written.
================
*/
UINT32 FS_write(INT32 fd, void *data, UINT32 size)
{
    fio *f;
    int n;

    f = &finfo[fd];
    n = sceWrite(f->handle, data, size);
    f->current += n;
    return n;
}

static int _bgrth = -1;
static int _bgrsemrd = -1;
static int _bgrsemsd = -1;
static int _bgrsemxc = -1;
static int _bgrfd = -1;
static UINT32 _bgrofs = 0;
static UINT32 _bgrrem = 0;
static UINT32 _bgrsize = 0;
static void *_bgrbuf = NULL;
static UINT8 _bgriscmd = 0;

/*
================
_bgr_main

Worker thread for background file reads. Opens the requested disc file, records its size and loops waiting for read requests to fill _bgrbuf.
================
*/
static void _bgr_main(void)
{
    _bgrbuf = NULL;
    _bgrofs = 0;
    _bgrrem = 0;
    _bgrsize = 0;
    _bgriscmd = 0;

    while (1) {
        _bgriscmd = 1;
        _bgrfd = sceOpen((char *) _bgrfile, SCE_RDONLY);
        _bgriscmd = 0;
        if (_bgrfd >= 0) {
            _bgriscmd = 1;
            _bgrsize = sceLseek(_bgrfd, 0, SCE_SEEK_END);
            _bgriscmd = 0;
            break;
        }
    }

    while (1) {
        PollSema(_bgrsemrd);
        SignalSema(_bgrsemrd);
        PollSema(_bgrsemsd);
        WaitSema(_bgrsemsd);

        PollSema(_bgrsemrd);
        PollSema(_bgrsemxc);
        SignalSema(_bgrsemxc);

        if (_bgrbuf) {
            int i;
            int j;

            while (_bgrrem) {
                _bgriscmd = 1;
                sceLseek(_bgrfd, _bgrofs, SCE_SEEK_SET);
                j = _bgrrem;
                _bgriscmd = 1;
                i = sceRead(_bgrfd, _bgrbuf, j);
                _bgriscmd = 0;
                _bgrbuf = (UINT8 *) _bgrbuf + i;
                _bgrofs += i;
                _bgrrem -= i;
            }
            _bgrbuf = NULL;
        }
    }
}

/*
================
FS_poll_bgr

Yields to the background reader thread while it has a disc operation in flight
================
*/
void FS_poll_bgr(void)
{
    if (_bgrth < 0) {
        return;
    }
    if (_bgriscmd) {
        RotateThreadReadyQueue(1);
    }
}

/*
================
FS_state_bgr

Checks whether the background reader thread is idle. With mode 0 it waits until the thread is ready and returns 0; with a non-zero mode it polls
and returns 0 when ready or 1 while busy.
================
*/
int FS_state_bgr(int mode)
{
    if (_bgrth < 0) {
        return 0;
    }
    if (mode == 0) {
        WaitSema(_bgrsemrd);
        SignalSema(_bgrsemrd);
        return 0;
    } else {
        if (PollSema(_bgrsemrd) == _bgrsemrd) {
            SignalSema(_bgrsemrd);
            return 0;
        }
    }
    return 1;
}

/*
================
FS_seek_bgr

Sets the read offset of the background file according to mode (SCE_SEEK_SET, SCE_SEEK_CUR or SCE_SEEK_END), clamping to the file bounds; for
SCE_SEEK_END, val counts back from the end. Returns the new offset, or 0 if no background thread is running.
================
*/
int FS_seek_bgr(int val, int mode)
{
    int i;

    if (_bgrth < 0) {
        return 0;
    }
    FS_state_bgr(0);
    switch (mode) {
    case SCE_SEEK_SET:
        i = val;
        break;
    case SCE_SEEK_CUR:
        i = val + _bgrofs;
        break;
    case SCE_SEEK_END:
        i = _bgrsize - val;
        break;
    }
    _bgrofs = i = MIN(MAX(i, 0), _bgrsize);
    return i;
}

/*
================
FS_getsize_bgr

Waits until the background reader thread is idle and returns the size of the open file in bytes, or 0 if no background thread is running
================
*/
int FS_getsize_bgr(void)
{
    if (_bgrth < 0) {
        return 0;
    }
    FS_state_bgr(0);
    return _bgrsize;
}

/*
================
FS_read_bgr

Starts a background read of up to size bytes into buf, clamped to the bytes remaining in the file. Waits until the worker thread has accepted
the request before returning.
================
*/
void FS_read_bgr(void *buf, int size)
{
    int i = _bgrsize - _bgrofs;

    _bgrbuf = buf;
    _bgrrem = MIN(i, size);
    SignalSema(_bgrsemsd);
    PollSema(_bgrsemxc);
    WaitSema(_bgrsemxc);
}

/*
================
FS_open_bgr

Opens a disc file for background reading by creating the reader thread and its semaphores. Formats the path under cdrom0:\ in uppercase with
backslashes, stops voice playback and notifies the I/O processor before starting the thread.
================
*/
void FS_open_bgr(cdDesc *name)
{
    struct ThreadParam th;
    struct SemaParam sem;
    CHAR *c;

    sprintf((char *) _bgrfile, "cdrom0:\\%s;1", *name);
    for (c = (CHAR *) &_bgrfile[8]; *c; c++) {
        if (*c == '/') {
            *c = '\\';
        } else if (*c >= 'a' && *c <= 'z') {
            *c -= 'a' - 'A';
        }
    }

    sig_reset_customtimer = 1;
    SND_resettimer();
    SND_voxstop(1);
    IOPC_sendrpc(&t_iopc, 0x1010000, 2, NULL, 0, NULL, 0);

    sem.initCount = 0;
    sem.maxCount = 1;
    _bgrsemrd = CreateSema(&sem);
    _bgrsemsd = CreateSema(&sem);
    _bgrsemxc = CreateSema(&sem);

    th.entry = _bgr_main;
    th.stack = _bgrstack;
    th.stackSize = sizeof(_bgrstack);
    th.initPriority = 1;
    th.gpReg = &_gp;
    th.option = 0;
    _bgrth = CreateThread(&th);
    StartThread(_bgrth, NULL);
}

/*
================
FS_close_bgr

Stops and deletes the background reader thread and its semaphores, closes the file if open and notifies the I/O processor. Does nothing if no
background thread is running.
================
*/
void FS_close_bgr(void)
{
    if (_bgrth >= 0) {
        TerminateThread(_bgrth);
        DeleteThread(_bgrth);
        _bgrth = -1;
        DeleteSema(_bgrsemrd);
        _bgrsemrd = -1;
        DeleteSema(_bgrsemsd);
        _bgrsemsd = -1;
        DeleteSema(_bgrsemxc);
        _bgrsemxc = -1;

        if (_bgrfd >= 0) {
            sceClose(_bgrfd);
            _bgrfd = -1;
        }

        IOPC_sendrpc(&t_iopc, 0x1020000, 2, NULL, 0, NULL, 0);
    }
}
