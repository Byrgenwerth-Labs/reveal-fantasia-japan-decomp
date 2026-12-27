// pad.c -- reads the controllers and drives their vibration motors

#include "common.h"

static int PAD_button_read(int port, PADdata *p);

static ulong128 pad_dma_buf[2][16];
static PADdata PadData[2];
static ubyte num_channel_opened;

/*
================
PAD_init

Starts Sony's pad library, opens as many controller ports as channels says and clears the stored state of the controllers
================
*/
void PAD_init(int channels)
{
    int i;

    scePadInit(0);
    for (i = 0; i < channels; i++) {
        scePadPortOpen(i, 0, pad_dma_buf[i]);
    }

    num_channel_opened = channels;

    memset(PadData, 0, sizeof(PadData));
}

/*
================
PAD_close

Closes every opened controller port and shuts down Sony's pad library
================
*/
void PAD_close(void)
{
    int i;

    for (i = 0; i < num_channel_opened; i++) {
        scePadPortClose(i, 0);
    }
    scePadEnd();
}

static unsigned char align[] = { 0, 1, 255, 255, 255, 255 };

/*
================
PAD_read

Steps the controller on port through detection and setup, then reads its buttons and sticks.
Returns the port's PADdata; while the controller is disconnected or still being set up, buttons,
triggers and sticks are zeroed.
================
*/
PADdata *PAD_read(int port)
{
    int id;
    int exid;
    int state;
    PADdata *p;

    p = &PadData[port];

    state = scePadGetState(port, 0);
    if (state == scePadStateDiscon) {
        p->phase = 0;
    }

    switch (p->phase) {
    case 0:
        if (state != scePadStateStable && state != scePadStateFindCTP1) {
            break;
        }

        id = scePadInfoMode(port, 0, InfoModeCurID, 0);
        if (id == 0) {
            break;
        }

        exid = scePadInfoMode(port, 0, InfoModeCurExID, 0);
        if (exid > 0) {
            id = exid;
        }

        switch (id) {
        case 4:
            p->phase = 40;
            break;
        case 7:
            p->phase = 70;
            break;
        case 2:
        case 3:
        case 5:
        case 6:
        case 0x100:
        case 0x300:    // guess: only that a number above 0x100 stood here is proven. This one is Sony's for the JogCon
        default:
            p->phase = 99;
            break;
        }
        break;
    case 40:
        if (scePadInfoMode(port, 0, InfoModeCurExID, 0) == 0) {
            p->phase = 99;
        } else {
            p->phase++;
        }
        break;
    case 41:
        if (scePadSetMainMode(port, 0, 1, 3) == 1) {
            p->phase++;
        }
        break;
    case 42:
        switch (scePadGetReqState(port, 0)) {
        case scePadReqStateFaild:
            p->phase--;
            break;
        case scePadReqStateComplete:
            p->phase = 0;
            break;
        }
        break;
    case 70:
        if (scePadInfoPressMode(port, 0) == 1) {
            p->phase++;
        } else {
            p->phase = 73;
        }
        break;
    case 71:
        if (scePadEnterPressMode(port, 0) == 1) {
            p->phase++;
        } else {
            p->phase = 99;
        }
        break;
    case 72:
        switch (scePadGetReqState(port, 0)) {
        case scePadReqStateFaild:
            p->phase--;
            break;
        case scePadReqStateComplete:
            p->phase = 99;
            break;
        }
        break;
    case 73:
        if (scePadInfoAct(port, 0, -1, 0) == 0) {
            p->phase = 99;
        } else if (scePadSetActAlign(port, 0, align)) {
            p->phase++;
        }
        break;
    case 74:
        if (scePadGetState(port, 0) != scePadStateExecCmd) {
            p->phase = 99;
        }
        break;
    default:
        if (state == scePadStateStable || state == scePadStateFindCTP1) {
            int term_id = PAD_button_read(port, p);

            if (term_id) {
                if (p->id != 0 && term_id != p->id) {
                    p->phase = 0;
                    p->id = 0;
                } else {
                    p->id = term_id;
                }
                return p;
            }
        }
        break;
    }

    p->button = p->trigger = 0;
    *(DWORD *) &p->r3h = 0;
    return p;
}

/*
================
PAD_button_read

Reads the raw packet from port into p, updating buttons, triggers, sticks, pressure values,
hold counters and controller type. Returns the controller's terminal ID byte, or 0 if the read fails.
================
*/
static int PAD_button_read(int port, PADdata *p)
{
    BYTE rdata[32];
    WORD pdata = 0;
    WORD rpad;
    int term_id;

    if (scePadRead(port, 0, rdata) == 0) {
        return 0;
    }

    rpad = p->button;
    if (rdata[0] == 0) {
        pdata = ~((rdata[2] << 8) | rdata[3]);
        p->button = pdata;

        p->r3h = rdata[4] + 128;
        p->r3v = rdata[5] + 128;
        p->l3h = rdata[6] + 128;
        p->l3v = rdata[7] + 128;

        if (p->id == 0x79) {
            *(DWORD *) &p->button_pressure[0] = *(DWORD *) &rdata[8];
            *(DWORD *) &p->button_pressure[4] = *(DWORD *) &rdata[12];
            *(DWORD *) &p->button_pressure[8] = *(DWORD *) &rdata[16];
        } else {
            *(DWORD *) &p->button_pressure[0] = 0;
            *(DWORD *) &p->button_pressure[4] = 0;
            *(DWORD *) &p->button_pressure[8] = 0;
        }
    }

    p->trigger = pdata & ~rpad;
    term_id = rdata[1];

    {
        int i, j, time = 1;

        for (i = 0, j = 1; i < 16; i++, j <<= 1) {
            if (j & pdata) {
                p->hold[i] += time;
            } else {
                p->hold[i] = 0;
            }
        }
    }

    if ((term_id >> 4) == 7) {
        p->status = 2;
        return term_id;
    }
    p->status = 1;
    return term_id;
}

/*
================
PAD_send_motor

Sends the speeds a0 and a1 to the two vibration motors on port
================
*/
void PAD_send_motor(int port, int a0, int a1)
{
    BYTE data[8];

    data[0] = a0;
    data[1] = a1;
    scePadSetActDirect(port, 0, data);
}
