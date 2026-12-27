// memcard.c -- memory card checks, save icon setup and save file operations

#include "common.h"

static int _getmday(int year, int month);
static void __jst2local(MEMCDATE *t);
static void _jst2local(sceMcTblGetDir *tbl);
static void _loadicon(cdDesc *file, void **addrp, INT32 *sizep);
static void _mc_check(void *tbl);
static void _mc_fileinfo(void *tbl);
static void _mch_format(void *tbl);
static void _mch_newdir(void *tbl);
static void _mch_unlock(void *tbl);
static void _mch_write(void *tbl);
static void _mch_lock(void *tbl);
static void _mch_read(void *tbl);
static UINT8 *_dir = "/BISLPS-25094Speicher";
static UINT8 *_sys = "/BISLPS-25094Speicher/BISLPS-25094Speicher";
static UINT8 *_isys = "/BISLPS-25094Speicher/icon.sys";
static UINT8 *_icon_s = "/BISLPS-25094Speicher/ICONDATA";
static UINT8 *_file = "/BISLPS-25094Speicher/USER_A";
static UINT8 *_rfile = "USER_A";
static UINT32 _mday[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
MEMC t_memc;
static sceMcTblGetDir _tbl;

/*
================
_getmday

Returns the number of days in the given month (1 to 12) of the given year, accounting for leap years
================
*/
static int _getmday(int year, int month)
{
    int m = _mday[month - 1];

    if (month == 2) {
        if (year % 400 == 0) {
            m++;
        } else if (year % 100 != 0 && (year & 3) == 0) {
            m++;
        }
    }
    return m;
}

/*
================
__jst2local

Converts a memory card timestamp in place from JST to the console's local time
================
*/
static void __jst2local(MEMCDATE *t)
{
    sceCdCLOCK ct;

    ct.stat = 0;
    ct.second = (t->Sec % 10) | (((t->Sec / 10) % 10) << 4);
    ct.minute = (t->Min % 10) | (((t->Min / 10) % 10) << 4);
    ct.hour = (t->Hour % 10) | (((t->Hour / 10) % 10) << 4);
    ct.pad = 0;
    ct.day = (t->Day % 10) | (((t->Day / 10) % 10) << 4);
    ct.month = (t->Month % 10) | (((t->Month / 10) % 10) << 4);
    ct.year = (t->Year % 10) | (((t->Year / 10) % 10) << 4);

    sceScfGetLocalTimefromRTC(&ct);

    t->Year = (ct.year & 0xF) + (ct.year >> 4) * 10 + 2000;
    t->Month = (ct.month & 0xF) + (ct.month >> 4) * 10;
    t->Day = (ct.day & 0xF) + (ct.day >> 4) * 10;
    t->Hour = (ct.hour & 0xF) + (ct.hour >> 4) * 10;
    t->Min = (ct.minute & 0xF) + (ct.minute >> 4) * 10;
    t->Sec = (ct.second & 0xF) + (ct.second >> 4) * 10;
}

/*
================
_jst2local

Converts both the creation and modification timestamps of a directory entry from JST to local time
================
*/
static void _jst2local(sceMcTblGetDir *tbl)
{
    __jst2local((MEMCDATE *) &tbl->_Create);
    __jst2local((MEMCDATE *) &tbl->_Modify);
}

/*
================
_loadicon

Reads a memory card icon file from the disc archive into newly allocated memory.
Writes the buffer address to addrp and its byte length to sizep.
================
*/
static void _loadicon(cdDesc *file, void **addrp, INT32 *sizep)
{
    void *buf;
    int fd;
    int len;

    fd = FS_open(file, SCE_RDONLY);
    len = FS_filelength(fd);
    buf = Z_Alloc(len);
    FS_read(fd, buf, len);
    FS_close(fd);
    *addrp = buf;
    *sizep = len;
}

/*
================
MEMC_init

Clears the memory card state, initializes the memory card library, fills in the default save icon header and loads the icon data from disc
================
*/
void MEMC_init(void)
{
    MEMC *mt = &t_memc;

    memset(mt, 0, sizeof(MEMC));
    sceMcInit();

    mt->icon.ps2d = 0x44325350;    // "PS2D", in the order of the bytes
    mt->icon.alpha = 64;

    mt->icon.bcol[0][0] = 0;
    mt->icon.bcol[1][0] = 0;
    mt->icon.bcol[0][1] = 0;
    mt->icon.bcol[1][1] = 0;
    mt->icon.bcol[0][2] = 0;
    mt->icon.bcol[1][2] = 0;
    mt->icon.bcol[2][0] = 0;
    mt->icon.bcol[3][0] = 0;
    mt->icon.bcol[2][1] = 0;
    mt->icon.bcol[3][1] = 0;
    mt->icon.bcol[2][2] = 0;
    mt->icon.bcol[3][2] = 0;
    mt->icon.bcol[0][3] = 0;

    mt->icon.lvec[0][0] = 1.0f;
    mt->icon.lvec[1][0] = 0.0f;
    mt->icon.lvec[2][0] = 0.0f;
    mt->icon.lvec[0][1] = 0.0f;
    mt->icon.lvec[1][1] = 1.0f;
    mt->icon.lvec[2][1] = 0.0f;
    mt->icon.lvec[0][2] = 0.0f;
    mt->icon.lvec[1][2] = 0.0f;
    mt->icon.lvec[2][2] = 1.0f;
    mt->icon.lvec[0][3] = 0.0f;
    mt->icon.lvec[1][3] = 0.0f;
    mt->icon.lvec[2][3] = 0.0f;

    mt->icon.lcol[0][0] = 0.8f;
    mt->icon.lcol[1][0] = 0.6f;
    mt->icon.lcol[2][0] = 0.6f;
    mt->icon.lcol[0][1] = 0.6f;
    mt->icon.lcol[1][1] = 0.8f;
    mt->icon.lcol[2][1] = 0.6f;
    mt->icon.lcol[0][2] = 0.6f;
    mt->icon.lcol[1][2] = 0.6f;
    mt->icon.lcol[2][2] = 0.8f;
    mt->icon.lcol[0][3] = 0.0f;
    mt->icon.lcol[1][3] = 0.0f;
    mt->icon.lcol[2][3] = 0.0f;

    mt->icon.amb[0] = 1.0f;
    mt->icon.amb[1] = 1.0f;
    mt->icon.amb[2] = 1.0f;
    mt->icon.amb[3] = 0.0f;

    mt->icon.crp = 24;
    memcpy(mt->icon.title, "リーヴェルファンタジア　マリエルと妖精物語\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 63);
    memcpy(mt->icon.icon_s, "ICONDATA", sizeof(mt->icon.icon_s));
    memcpy(mt->icon.icon_c, "ICONDATA", sizeof(mt->icon.icon_c));
    memcpy(mt->icon.icon_d, "ICONDATA", sizeof(mt->icon.icon_d));

    _loadicon(&iconfile, &mt->icon_s, &mt->is_s);
}

/*
================
_mc_check

Advances the asynchronous check of the selected memory card slot by polling until card information stays stable for 20 consecutive reads.
Clears the active handler when finished.
================
*/
static void _mc_check(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk) {
                mt->phase = 1;
            } else {
                st->rtc = 0;
                mt->phase = 3;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res < -10) {
                st->res = -11;
            } else {
                st->res = res;
            }
            if (st->res == st->resb && st->type == st->typeb && st->free == st->freeb && st->form == st->formb) {
                mt->phase = 255;
            } else {
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
            }
            break;
        case 3:
            if (sceMcGetInfo(mt->cur, 0, &st->type, &st->free, &st->form) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res < -10) {
                st->type = 0;
                st->free = 0;
                st->form = 0;
                st->res = -11;
            } else {
                st->res = res;
            }
            if (st->res == st->resb && st->type == st->typeb && st->free == st->freeb && st->form == st->formb) {
                st->rtc++;
            } else {
                st->resb = st->res;
                st->typeb = st->type;
                st->freeb = st->free;
                st->formb = st->form;
                st->type = 0;
                st->free = 0;
                st->form = 0;
                st->rtc = 0;
            }
            if (st->rtc >= 20) {
                st->chk = 1;
                mt->phase = 255;
            } else {
                mt->phase = 3;
            }
            break;
        default:
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_check

Starts an asynchronous check of the memory card in the given slot
================
*/
void MEMC_check(int slot)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->proc = _mc_check;
}

/*
================
_mc_fileinfo

Checks the selected memory card slot, verifies the save directory and reads directory entries and headers for all 15 save files.
Resets slot state and retries on error, and clears the active handler when finished.
================
*/
static void _mc_fileinfo(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk) {
                mt->phase = 1;
            } else {
                st->rtc = 0;
                mt->phase = 3;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res < -10) {
                st->res = -11;
            } else {
                st->res = res;
            }
            if (st->res == st->resb && st->type == st->typeb && st->free == st->freeb && st->form == st->formb) {
                mt->phase = 5;
            } else {
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
            }
            break;
        case 3:
            if (sceMcGetInfo(mt->cur, 0, &st->type, &st->free, &st->form) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res < -10) {
                st->type = 0;
                st->free = 0;
                st->form = 0;
                st->res = -11;
            } else {
                st->res = res;
            }
            if (st->res == st->resb && st->type == st->typeb && st->free == st->freeb && st->form == st->formb) {
                st->rtc++;
            } else {
                st->resb = st->res;
                st->typeb = st->type;
                st->freeb = st->free;
                st->formb = st->form;
                st->type = 0;
                st->free = 0;
                st->form = 0;
                st->rtc = 0;
            }
            if (st->rtc >= 20) {
                st->chk = 1;
                mt->phase = 5;
            } else {
                mt->phase = 3;
            }
            break;
        case 5:
            if (st->chk >= 2) {
                mt->phase = 255;
            } else if (st->res != 0 || st->type != 2) {
                mt->phase = 255;
            } else if (st->form == 0) {
                mt->phase = 255;
                st->chk = 2;
            } else {
                mt->phase = 6;
            }
            break;
        case 6:
            switch (st->fdir) {
            case 1:
                st->chk = 2;
                memset(st->fcdx, 1, sizeof(st->fcdx));
                mt->phase = 255;
                break;
            case 2:
                mt->phase = 8;
                st->fcur = 0;
                break;
            default:
                if (sceMcGetDir(mt->cur, 0, _sys, 0, 1, &_tbl) == 0) {
                    mt->phase = 7;
                }
                cont = 0;
                break;
            }
            break;
        case 7:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            switch (res) {
            case 1:
                st->fdir = 2;
                mt->phase = 8;
                st->fcur = 0;
                break;
            case 0:
            case sceMcResNoEntry:
                st->fdir = 1;
                st->chk = 2;
                memset(st->fcdx, 1, sizeof(st->fcdx));
                mt->phase = 255;
                break;
            default:
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
                break;
            }
            break;
        case 8:
            if (st->fcdx[st->fcur]) {
                if (++st->fcur == 15) {
                    st->chk = 2;
                    mt->phase = 255;
                }
            } else {
                _file[26] = '?';
                _file[27] = st->fcur + 'A';
                if (sceMcGetDir(mt->cur, 0, _file, 0, 1, &st->ftbl[st->fcur]) == 0) {
                    mt->phase = 9;
                }
                cont = 0;
            }
            break;
        case 9:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            switch (res) {
            case 1:
                _jst2local(&st->ftbl[st->fcur]);
                if (st->ftbl[st->fcur].EntryName[4] != '_') {
                    st->fcdx[st->fcur] = 2;
                    if (++st->fcur == 15) {
                        st->chk = 2;
                        mt->phase = 255;
                    } else {
                        mt->phase = 8;
                    }
                } else {
                    st->fcdx[st->fcur] = 3;
                    mt->phase = 10;
                }
                break;
            case 0:
            case sceMcResNoEntry:
                st->fcdx[st->fcur] = 1;
                if (++st->fcur == 15) {
                    st->chk = 2;
                    mt->phase = 255;
                } else {
                    mt->phase = 8;
                }
                break;
            default:
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
                break;
            }
            break;
        case 10:
            _file[26] = '_';
            _file[27] = st->fcur + 'A';
            if (sceMcOpen(mt->cur, 0, _file, SCE_RDONLY) == 0) {
                mt->phase = 11;
            }
            cont = 0;
            break;
        case 11:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->fd = res;
                mt->phase = 12;
            } else {
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
            }
            break;
        case 12:
            if (sceMcRead(st->fd, st->fhed[st->fcur], sizeof(st->fhed[0])) == 0) {
                mt->phase = 13;
            }
            cont = 0;
            break;
        case 13:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->dos = res;
                mt->phase = 14;
            } else {
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
            }
            break;
        case 14:
            if (sceMcClose(st->fd) == 0) {
                mt->phase = 15;
            }
            cont = 0;
            break;
        case 15:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->fd = -1;
            st->res = res;
            if (res == 0) {
                if (st->dos >= sizeof(st->fhed[0])) {
                    if (++st->fcur == 15) {
                        st->chk = 2;
                        mt->phase = 255;
                    } else {
                        mt->phase = 8;
                    }
                } else {
                    st->chk = 0;
                    mt->phase = 0;
                    st->fdir = 0;
                    memset(st->fcdx, 0, sizeof(st->fcdx));
                }
            } else {
                st->chk = 0;
                mt->phase = 0;
                st->fdir = 0;
                memset(st->fcdx, 0, sizeof(st->fcdx));
            }
            break;
        default:
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_fileinfo

Starts an asynchronous read of the save directory and save file headers from the memory card in the given slot
================
*/
void MEMC_fileinfo(int slot)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->proc = _mc_fileinfo;
}

/*
================
_mch_format

Advances the asynchronous formatting of the selected memory card slot if the card is not already formatted.
Resets slot state on error, marks the card formatted on completion, and clears the active handler when finished.
================
*/
static void _mch_format(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (st->form) {
                st->res = 0;
                mt->phase = 255;
            } else if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            if (sceMcFormat(mt->cur, 0) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->res = res;
            if (res == 0) {
                mt->phase = 255;
            } else {
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            st->form = 1;
            st->formb = 1;
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_format

Starts an asynchronous format of the memory card in the given slot
================
*/
void MEMC_format(int slot)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->proc = _mch_format;
}

/*
================
_mch_newdir

Advances the asynchronous creation of the save directory, its icon files and all 15 empty save files on the selected memory card slot.
Unlocks any existing save files if the directory already exists, resets slot state on error, and clears the active handler when finished.
================
*/
static void _mch_newdir(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    char *file;
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            if (sceMcMkdir(mt->cur, 0, _dir) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->res = res;
            if (res == 0) {
                mt->phase = 5;
                st->fcur = 0;
            } else if (res == sceMcResNoEntry) {
                mt->phase = 12;
                st->fcur = 0;
            } else {
                mt->phase = 254;
            }
            break;
        case 5:
            switch (st->fcur) {
            case 15:
                file = _icon_s;
                break;
            case 16:
                file = _isys;
                break;
            case 17:
                file = _sys;
                break;
            default:
                file = _file;
                _file[26] = '-';
                _file[27] = st->fcur + 'A';
                break;
            }
            if (sceMcOpen(mt->cur, 0, file, SCE_WRONLY | SCE_CREAT) == 0) {
                mt->phase = 6;
            }
            cont = 0;
            break;
        case 6:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->fd = res;
                switch (st->fcur) {
                case 15:
                    mt->phase = mt->icon_s ? 9 : 7;
                    break;
                case 16:
                    mt->phase = 10;
                    break;
                default:
                    mt->phase = 7;
                    break;
                }
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 7:
            if (sceMcClose(st->fd) == 0) {
                mt->phase = 8;
            }
            cont = 0;
            break;
        case 8:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->fd = -1;
            st->res = res;
            if (res == 0) {
                mt->phase = ++st->fcur == 18 ? 255 : 5;
            } else {
                mt->phase = 254;
            }
            break;
        case 9:
            if (sceMcWrite(st->fd, mt->icon_s, mt->is_s) == 0) {
                st->acs = mt->is_s;
                mt->phase = 11;
            }
            cont = 0;
            break;
        case 10:
            if (sceMcWrite(st->fd, &mt->icon, sizeof(ICONSYS)) == 0) {
                st->acs = sizeof(ICONSYS);
                mt->phase = 11;
            }
            cont = 0;
            break;
        case 11:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->res = res;
            if (res >= (int) st->acs) {
                mt->phase = 7;
            } else {
                mt->phase = 254;
            }
            break;
        case 12:
            _file[26] = '_';
            _file[27] = st->fcur + 'A';
            if (sceMcGetDir(mt->cur, 0, _file, 0, 1, &_tbl) == 0) {
                mt->phase = 13;
            }
            cont = 0;
            break;
        case 13:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            switch (res) {
            case 1:
                mt->phase = 14;
                break;
            case 0:
                if (++st->fcur == 15) {
                    mt->phase = 5;
                    st->fcur = 0;
                } else {
                    mt->phase = 12;
                }
                break;
            default:
                st->res = res;
                mt->phase = 254;
                break;
            }
            break;
        case 14:
            _file[26] = '_';
            _file[27] = st->fcur + 'A';
            _rfile[4] = '-';
            _rfile[5] = st->fcur + 'A';
            if (sceMcRename(mt->cur, 0, _file, _rfile) == 0) {
                mt->phase = 15;
            }
            cont = 0;
            break;
        case 15:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->res = res;
            if (res == 0) {
                if (++st->fcur == 15) {
                    mt->phase = 5;
                    st->fcur = 0;
                } else {
                    mt->phase = 12;
                }
            } else {
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            st->res = 0;
            mt->proc = NULL;
            st->fdir = 2;
            memset(st->fcdx, 2, sizeof(st->fcdx));
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_newdir

Starts asynchronous creation of the save directory, icon files and empty save files on the memory card in the given slot
================
*/
void MEMC_newdir(int slot)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->proc = _mch_newdir;
}

/*
================
_mch_unlock

Advances the asynchronous rename of the selected save file from its locked name to its unlocked name so it can be written.
Resets slot state on error, marks the file unlocked on completion, and clears the active handler when finished.
================
*/
static void _mch_unlock(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            _file[26] = '_';
            _file[27] = st->fcur + 'A';
            _rfile[4] = '-';
            _rfile[5] = st->fcur + 'A';
            if (sceMcRename(mt->cur, 0, _file, _rfile) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0 || res == sceMcResNoEntry) {
                st->res = 0;
                mt->phase = 255;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            st->fcdx[st->fcur] = 2;
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_unlock

Starts an asynchronous rename of a save file in the given slot from its locked name to its unlocked name
================
*/
void MEMC_unlock(int slot, int file)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->slot[slot].fcur = file;
    mt->proc = _mch_unlock;
}

/*
================
_mch_write

Advances the asynchronous write of the queued buffer to the selected unlocked save file and refreshes the card's free space afterward.
Resets slot state on error, and clears the active handler when finished.
================
*/
static void _mch_write(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            _file[26] = '-';
            _file[27] = st->fcur + 'A';
            if (sceMcOpen(mt->cur, 0, _file, SCE_WRONLY) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->fd = res;
                mt->phase = 5;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 5:
            if (sceMcWrite(st->fd, st->buf, st->acs) == 0) {
                mt->phase = 6;
            }
            cont = 0;
            break;
        case 6:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->dos = res;
                mt->phase = 7;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 7:
            if (sceMcClose(st->fd) == 0) {
                mt->phase = 8;
            }
            cont = 0;
            break;
        case 8:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->fd = -1;
            st->res = res;
            if (res == 0) {
                if (st->dos >= st->acs) {
                    mt->phase = 9;
                } else {
                    mt->phase = 254;
                }
            } else {
                mt->phase = 254;
            }
            break;
        case 9:
            if (sceMcGetInfo(mt->cur, 0, NULL, &st->free, NULL) == 0) {
                mt->phase = 10;
            }
            cont = 0;
            break;
        case 10:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 255;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_write

Starts an asynchronous write of size bytes from buf to the given unlocked save file in the given memory card slot
================
*/
void MEMC_write(int slot, int file, void *buf, int size)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->slot[slot].fcur = file;
    mt->slot[slot].buf = buf;
    mt->slot[slot].acs = size;
    mt->proc = _mch_write;
}

/*
================
_mch_lock

Advances the asynchronous rename of the selected save file from its unlocked name back to its locked name.
Resets slot state on error, invalidates the cached entry on completion, and clears the active handler when finished.
================
*/
static void _mch_lock(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            _file[26] = '-';
            _file[27] = st->fcur + 'A';
            _rfile[4] = '_';
            _rfile[5] = st->fcur + 'A';
            if (sceMcRename(mt->cur, 0, _file, _rfile) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0 || res == sceMcResNoEntry) {
                st->res = 0;
                mt->phase = 255;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            st->chk = 1;
            st->fcdx[st->fcur] = 0;
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_lock

Starts an asynchronous rename of a save file in the given slot from its unlocked name back to its locked name
================
*/
void MEMC_lock(int slot, int file)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->slot[slot].fcur = file;
    mt->proc = _mch_lock;
}

/*
================
_mch_read

Advances the asynchronous read of the selected locked save file into the queued buffer.
Resets slot state on error, and clears the active handler when finished.
================
*/
static void _mch_read(void *tbl)
{
    MEMC *mt = tbl;
    MEMCSLOT *st = &mt->slot[mt->cur];
    int cmd;
    int res;
    int cont = 1;
    int sync;    // our name

    do {
        switch (mt->phase) {
        case 0:
            if (st->chk >= 2) {
                mt->phase = 1;
            } else {
                st->res = -31;
                mt->phase = 254;
            }
            break;
        case 1:
            if (sceMcGetInfo(mt->cur, 0, NULL, NULL, NULL) == 0) {
                mt->phase = 2;
            }
            cont = 0;
            break;
        case 2:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res == 0) {
                mt->phase = 3;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 3:
            _file[26] = '_';
            _file[27] = st->fcur + 'A';
            if (sceMcOpen(mt->cur, 0, _file, SCE_RDONLY) == 0) {
                mt->phase = 4;
            }
            cont = 0;
            break;
        case 4:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->fd = res;
                mt->phase = 5;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 5:
            if (sceMcRead(st->fd, st->buf, st->acs) == 0) {
                mt->phase = 6;
            }
            cont = 0;
            break;
        case 6:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            if (res >= 0) {
                st->dos = res;
                mt->phase = 7;
            } else {
                st->res = res;
                mt->phase = 254;
            }
            break;
        case 7:
            if (sceMcClose(st->fd) == 0) {
                mt->phase = 8;
            }
            cont = 0;
            break;
        case 8:
            sync = sceMcSync(1, &cmd, &res);
            if (sync == sceMcExecRun) {
                cont = 0;
                break;
            }
            st->fd = -1;
            st->res = res;
            if (res == 0) {
                if (st->dos >= st->acs) {
                    mt->phase = 255;
                } else {
                    mt->phase = 254;
                }
            } else {
                mt->phase = 254;
            }
            break;
        case 254:
            st->type = 0;
            st->free = 0;
            st->form = 0;
            st->chk = 0;
            st->fdir = 0;
            memset(st->fcdx, 0, sizeof(st->fcdx));
            mt->proc = NULL;
            cont = 0;
            break;
        default:
            mt->proc = NULL;
            cont = 0;
            break;
        }
    } while (cont);
}

/*
================
MEMC_read

Starts an asynchronous read of size bytes from the given save file in the given memory card slot into buf
================
*/
void MEMC_read(int slot, int file, void *buf, int size)
{
    MEMC *mt = &t_memc;

    mt->phase = 0;
    mt->cur = slot;
    mt->slot[slot].fcur = file;
    mt->slot[slot].buf = buf;
    mt->slot[slot].acs = size;
    mt->proc = _mch_read;
}

/*
================
MEMC_ctrl

Advances the currently active memory card operation by one step if one is running
================
*/
void MEMC_ctrl(void)
{
    MEMC *mt = &t_memc;

    if (mt->proc) {
        mt->proc(mt);
    }
}

/*
================
MEMC_sync

Returns non-zero while a memory card operation is in progress, or 0 when idle
================
*/
int MEMC_sync(void)
{
    MEMC *mt = &t_memc;

    return (int) mt->proc;
}

/*
================
MEMC_gettype

Returns the detected memory card type for the given slot, or 0 if the slot has not been checked yet
================
*/
int MEMC_gettype(int slot)
{
    MEMC *mt = &t_memc;
    MEMCSLOT *st = &mt->slot[slot];

    return st->chk ? st->type : 0;
}

/*
================
MEMC_getfree

Returns the usable free space in kilobytes on the memory card in the given slot after reserving 2 KB.
Returns 0 if less than 2 KB are free or the slot has not been checked yet.
================
*/
int MEMC_getfree(int slot)
{
    MEMC *mt = &t_memc;
    MEMCSLOT *st = &mt->slot[slot];

    return st->chk ? (st->free - 2 >= 0 ? st->free - 2 : 0) : 0;
}

/*
================
MEMC_getform

Returns non-zero if the memory card in the given slot is formatted, or 0 if it is unformatted or has not been checked yet
================
*/
int MEMC_getform(int slot)
{
    MEMC *mt = &t_memc;
    MEMCSLOT *st = &mt->slot[slot];

    return st->chk ? st->form : 0;
}

/*
================
MEMC_sysfilesize

Returns the space in kilobytes required on a memory card for the save directory, system files and icons
================
*/
int MEMC_sysfilesize(void)
{
    return 12 + ((t_memc.is_s + 1023) >> 10) + ((t_memc.is_c + 1023) >> 10) + ((t_memc.is_d + 1023) >> 10);
}

/*
================
MEMC_userfilesize

Returns the space in kilobytes required on a memory card for one user save file
================
*/
int MEMC_userfilesize(void)
{
    return 3;
}

/*
================
MEMC_sysfiles

Returns 1 if the game's save directory exists on the memory card in the given slot, or 0 otherwise
================
*/
int MEMC_sysfiles(int slot)
{
    MEMC *mt = &t_memc;
    MEMCSLOT *st = &mt->slot[slot];

    return st->fdir >= 2;
}

/*
================
MEMC_userfiles

Returns the number of populated user save files found in the given memory card slot
================
*/
int MEMC_userfiles(int slot)
{
    MEMC *mt = &t_memc;
    MEMCSLOT *st = &mt->slot[slot];
    int i;
    int j;

    for (j = 0, i = 0; i < 15; i++) {
        if (st->fcdx[i] >= 3) {
            j++;
        }
    }
    return j;
}
