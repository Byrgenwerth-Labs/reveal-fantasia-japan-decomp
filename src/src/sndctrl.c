// sndctrl.c -- sound banks, music, voices and sound effects

#include "common.h"

SNDCTRL sndctrl;

/*
================
_bind

Tells the IOP where to find a sound bank and releases other banks that use the same memory.
The caller must ignore the return value.
================
*/
static int _bind(SNDCTRL *t, IOPC *iop, SRPPACK *bt)
{
    SNDBNK *sbt;
    int i, j;
    UINT32 srpbp = bt->srpbs, srpep = srpbp + bt->srpsz;
    UINT32 svhbp = bt->svhbs, svhep = svhbp + bt->svhsz;
    UINT32 svbbp = bt->svbbs, svbep = svbbp + bt->svbsz;

    for (i = 0, sbt = t->bnk; i < 4; i++, sbt++) {
        if (i == bt->srpbn) {
            if (srpbp != sbt->srpbp || svhbp != sbt->svhbp || svbbp != sbt->svbbp) {
                IOPC_rpcsync(iop, 0);
                ((UINT32 *) iop->send)[0] = svhbp;
                ((UINT32 *) iop->send)[1] = srpbp;
                ((UINT32 *) iop->send)[2] = svbbp;
                IOPC_sendrpc(iop, i | 0x02090000, 1, NULL, 16, NULL, 0);
            }
            continue;
        }

        // A new range that ends exactly where the old one starts also counts as a conflict.
        j = 0;
        if (srpbp >= sbt->srpbp || srpep >= sbt->srpbp) {
            if (srpbp < sbt->srpep || srpep < sbt->srpep) {
                j = 1;
            }
        }
        if (svhbp >= sbt->svhbp || svhep >= sbt->svhbp) {
            if (svhbp < sbt->svhep || svhep < sbt->svhep) {
                j = 1;
            }
        }
        if (svbbp >= sbt->svbbp || svbep >= sbt->svbbp) {
            if (svbbp < sbt->svbep || svbep < sbt->svbep) {
                j = 1;
            }
        }

        if (j) {
            IOPC_rpcsync(iop, 0);
            ((UINT32 *) iop->send)[0] = -1;
            ((UINT32 *) iop->send)[1] = -1;
            ((UINT32 *) iop->send)[2] = -1;
            IOPC_sendrpc(iop, i | 0x02090000, 1, NULL, 16, NULL, 0);
            sbt->srpbp = sbt->srpep = -1;
            sbt->svhbp = sbt->svhep = -1;
            sbt->svbbp = sbt->svbep = -1;
        }
    }

    sbt = &t->bnk[bt->srpbn];
    sbt->srpbp = srpbp;
    sbt->srpep = srpep;
    sbt->svhbp = svhbp;
    sbt->svhep = svhep;
    sbt->svbbp = svbbp;
    sbt->svbep = svbep;
}

/*
================
_bind2

Queues the new sound bank and the release of any conflicting banks for the next sound update.
The caller must ignore the return value.
================
*/
static int _bind2(SNDCTRL *t, SRPPACK *bt)
{
    SNDBNK *sbt;
    ISNDALL *at = &t->at;
    int i, j;
    UINT32 srpbp = bt->srpbs, srpep = srpbp + bt->srpsz;
    UINT32 svhbp = bt->svhbs, svhep = svhbp + bt->svhsz;
    UINT32 svbbp = bt->svbbs, svbep = svbbp + bt->svbsz;

    for (i = 0, sbt = t->bnk; i < 4; i++, sbt++) {
        if (i == bt->srpbn) {
            if (srpbp != sbt->srpbp || svhbp != sbt->svhbp || svbbp != sbt->svbbp) {
                at->bt[i].f |= 1;
                at->bt[i].bindsrp = srpbp;
                at->bt[i].bindsvh = svhbp;
                at->bt[i].bindsvb = svbbp;
            }
            continue;
        }

        j = 0;
        if (srpbp >= sbt->srpbp || srpep >= sbt->srpbp) {
            if (srpbp < sbt->srpep || srpep < sbt->srpep) {
                j = 1;
            }
        }
        if (svhbp >= sbt->svhbp || svhep >= sbt->svhbp) {
            if (svhbp < sbt->svhep || svhep < sbt->svhep) {
                j = 1;
            }
        }
        if (svbbp >= sbt->svbbp || svbep >= sbt->svbbp) {
            if (svbbp < sbt->svbep || svbep < sbt->svbep) {
                j = 1;
            }
        }

        if (j) {
            at->bt[i].f |= 1;
            at->bt[i].bindsrp = -1;
            at->bt[i].bindsvh = -1;
            at->bt[i].bindsvb = -1;
            sbt->srpbp = sbt->srpep = -1;
            sbt->svhbp = sbt->svhep = -1;
            sbt->svbbp = sbt->svbep = -1;
        }
    }

    sbt = &t->bnk[bt->srpbn];
    sbt->srpbp = srpbp;
    sbt->srpep = srpep;
    sbt->svhbp = svhbp;
    sbt->svhep = svhep;
    sbt->svbbp = svbbp;
    sbt->svbep = svbep;
}

/*
================
SND_animset_mdl

Selects the first sound cue for each animation listed for this model. Other animations keep their previous sounds.
================
*/
void SND_animset_mdl(int npc, int mdl)
{
    SNDCTRL *t = &sndctrl;
    UINT16 *p = t->msep[npc][0];

    switch (mdl) {
    case 0:
        p[1] = 60;
        p[3] = 1;
        p[4] = 14;
        p[5] = 17;
        p[6] = 6;
        p[7] = 4;
        p[8] = 8;
        p[9] = 11;
        p[31] = 69;
        p[32] = 72;
        p[33] = 75;
        p[34] = 79;
        p[37] = 83;
        p[38] = 86;
        p[53] = 34;
        p[54] = 89;
        p[55] = 22;
        p[56] = 20;
        p[57] = 96;
        p[59] = 49;
        p[60] = 98;
        p[61] = 42;
        p[62] = 52;
        p[63] = 45;
        p[64] = 66;
        p[65] = 54;
        p[66] = 56;
        p[67] = 58;
        p[70] = 101;
        p[71] = 104;
        p[72] = 107;
        p[85] = 38;
        p[86] = 110;
        p[87] = 28;
        p[88] = 30;
        p[89] = 32;
        p[91] = 146;
        p[95] = 114;
        p[96] = 119;
        p[97] = 124;
        p[99] = 130;
        p[103] = 132;
        p[108] = 144;
        p[110] = 136;
        p[119] = 154;
        p[120] = 151;
        break;
    case 45:
        p[3] = 1;
        p[4] = 14;
        p[5] = 17;
        p[6] = 1;
        p[7] = 1;
        p[8] = 1;
        p[9] = 1;
        break;
    case 1:
        p[3] = 157;
        break;
    case 2:
        p[3] = 181;
        break;
    case 3:
        p[3] = 214;
        break;
    case 4:
        p[3] = 205;
        break;
    case 6:
        p[3] = 223;
        break;
    case 7:
        p[3] = 220;
        break;
    case 8:
        p[3] = 184;
        break;
    case 9:
        p[3] = 178;
        break;
    case 10:
    case 20:
        p[3] = 166;
        break;
    case 11:
        p[3] = 217;
        break;
    case 12:
    case 13:
    case 44:
        p[3] = 226;
        break;
    case 14:
        p[3] = 172;
        break;
    case 15:
    case 58:
        p[3] = 163;
        break;
    case 16:
        p[3] = 229;
        break;
    case 17:
    case 47:
        p[3] = 235;
        break;
    case 18:
    case 19:
    case 40:
    case 56:
        p[3] = 175;
        break;
    case 21:
    case 22:
    case 39:
        p[3] = 196;
        break;
    case 23:
    case 27:
        p[3] = 199;
        break;
    case 24:
        p[3] = 190;
        break;
    case 25:
        p[3] = 187;
        break;
    case 28:
        p[3] = 208;
        break;
    case 31:
        p[3] = 238;
        break;
    case 32:
        p[3] = 193;
        break;
    case 33:
        p[3] = 211;
        break;
    case 37:
        p[3] = 160;
        break;
    case 41:
    case 42:
    case 46:
    case 53:
        p[3] = 232;
        break;
    case 48:
    case 49:
        p[3] = 241;
        break;
    case 29:
    case 34:
    case 43:
    case 57:
    case 60:
    case 61:
    case 62:
        p[3] = 202;
        break;
    }
}

/*
================
SND_animset_saf

Selects the first sound cue for each extra animation listed for this SAF file
================
*/
void SND_animset_saf(int npc, int saf)
{
    SNDCTRL *t = &sndctrl;
    UINT16 *p = t->msep[npc][1];

    switch (saf) {
    case 217:
        p[14] = 244;
        break;
    case 120:
        p[0] = 255;
        p[2] = 258;
        p[5] = 261;
        break;
    case 123:
        p[0] = 246;
        p[1] = 249;
        p[2] = 252;
        break;
    }
}

/*
================
SND_animreset

Clears the animation sounds for all characters and restores the defaults for footsteps, climbing and pushing
================
*/
void SND_animreset(void)
{
    SNDCTRL *t = &sndctrl;

    memset(t->msep, 0, sizeof(t->msep));
    t->footid = 275;
    t->climbid = 550;
    t->pushid = -1;
}

/*
================
SND_animset

Sets the first sound cue for a character animation. Bit 15 of anim selects the SAF animations.
Use zero for msep to silence the animation.
================
*/
void SND_animset(int npc, int anim, int msep)
{
    SNDCTRL *t = &sndctrl;

    t->msep[npc][(anim & 0x8000) ? 1 : 0][anim % 128] = msep;
}

/*
================
SND_animfoot

Selects the first of four footstep sounds. A negative id disables the default footsteps.
================
*/
void SND_animfoot(int id)
{
    SNDCTRL *t = &sndctrl;

    t->footid = id;
}

/*
================
SND_animclimb

Selects the climbing sound, or disables it if id is negative
================
*/
void SND_animclimb(int id)
{
    SNDCTRL *t = &sndctrl;

    t->climbid = id;
}

/*
================
SND_animpush

Selects the sound for the next push. The animation clears it after one attempt.
================
*/
void SND_animpush(int id)
{
    SNDCTRL *t = &sndctrl;

    t->pushid = id;
}

/*
================
SND_init

Reads the sound, movie and voice indexes from disc, prepares the pool of 128 sound groups and loads sound pack 43
================
*/
void SND_init(void)
{
    SNDCTRL *t = &sndctrl;
    IOPC *iop = &t_iopc;

    memset(t, 0, sizeof(*t));
    sceIpuInit();

    {
        ISNDA1GRP *gt = t->at.gt;
        int i;

        for (i = 0; i < 127; i++, gt++) {
            gt->link = gt + 1;
        }
        t->gfreeb = t->at.gt;
        t->gfreee = &t->at.gt[127];

        t->ginstb = t->ginste = NULL;
        t->gpermb = t->gperme = NULL;
    }

    IOPC_sendrpc_str(iop, 0x02080000, 1, "cdrom0:\\SOUND.PAC;1", NULL, 0);
    IOPC_sendrpc_str(iop, 0x02780000, 1, "cdrom0:\\SOUND.VOX;1", NULL, 0);
    IOPC_sendrpc_str(iop, 0x01100000, 1, "cdrom0:\\MOVIE.PAC;1", NULL, 0);

    {
        void *buf;
        int len;
        int fd;

        fd = FS_open(&soundindexfile, SCE_RDONLY);
        len = FS_filelength(fd);
        buf = Z_Alloc(len);
        FS_read(fd, buf, len);
        FS_close(fd);
        t->srpt = buf;

        fd = FS_open(&movieindexfile, SCE_RDONLY);
        len = FS_filelength(fd);
        buf = Z_Alloc(len);
        FS_read(fd, buf, len);
        FS_close(fd);
        movpackt = buf;
        movpackmax = len / sizeof(MOVPACK);

        fd = FS_open(&voiceindexfile, SCE_RDONLY);
        len = FS_filelength(fd);
        buf = Z_Alloc(len);
        FS_read(fd, buf, len);
        FS_close(fd);
        t->voxt = buf;
        t->voxs = len / sizeof(SNDVOX);
    }

    t->vbgm = 0x4000;
    t->vsfx = 0x4000;
    t->vvox = 0x4000;
    t->rev0 = 4500;
    t->rev1 = 3500;
    t->bnowu = -1;
    t->blastu = -1;
    t->fspd = 320;

    t->fvol = 0;
    t->fbgn = 0;
    t->fend = 0x4000;
    t->ftim = 100;
    t->fct = 0;

    IOPC_rpcsync(iop, 0);
    ((UINT32 *) iop->send)[0] = t->srpt[0].svhbs;
    ((UINT32 *) iop->send)[1] = t->srpt[0].srpbs;
    ((UINT32 *) iop->send)[2] = t->srpt[0].svbbs;
    IOPC_sendrpc(iop, 0x02090000, 1, NULL, 16, NULL, 0);

    SND_loadsrp(1, 43);
}

/*
================
SND_voxplay

Queues a voice at the center of the stereo field, replacing any previous voice. The caller must supply a valid voice index.
================
*/
void SND_voxplay(int id)
{
    SNDCTRL *t = &sndctrl;
    ISNDALL *at = &t->at;
    SNDVOX *vt = &t->voxt[id];

    if (t->vobj3d) {
        OBJ_remove_object(pWorld->object, t->vobj3d);
    }
    t->voxpos = 0;
    t->voxpan = 0;

    at->wplaymode = vt->mode;
    at->wplayfreq = vt->freq;
    at->wplaybase = vt->base;
    at->wplaysize = vt->size;
    at->wplayloop = -1;
    at->f |= 8;
    at->f &= ~4;
}

/*
================
SND_voxplay_3d

Queues a voice that follows an object in the scene. Supply a valid voice index.
In mode 1, obj selects the character and vert selects a reference point on that character.
================
*/
void SND_voxplay_3d(int mode, int obj, int vert, int id)
{
    SNDCTRL *t = &sndctrl;
    ISNDALL *at = &t->at;
    SNDVOX *vt = &t->voxt[id];

    if (t->vobj3d) {
        OBJ_remove_object(pWorld->object, t->vobj3d);
    }
    t->voxpos = 0;
    t->voxpan = 0;

    at->wplaymode = vt->mode;
    at->wplayfreq = vt->freq;
    at->wplaybase = vt->base;
    at->wplaysize = vt->size;
    at->wplayloop = -1;
    at->f |= 8;
    at->f &= ~4;

    if (mode == 1) {
        t->voxrp = vert;
    } else {
        t->voxrp = -1;
    }
    SND_addobjvox(t, SND_seekobj(mode, obj, vert));
}

/*
================
SND_voxstop

Detaches the voice from its object. Mode zero queues the stop for the next sound update. Other modes send it immediately.
================
*/
void SND_voxstop(int mode)
{
    SNDCTRL *t = &sndctrl;

    if (t->vobj3d) {
        OBJ_remove_object(pWorld->object, t->vobj3d);
    }

    if (mode) {
        IOPC_sendrpc(&t_iopc, 0x027D0000, 2, NULL, 0, NULL, 0);
    } else {
        t->at.f |= 4;
        t->at.f &= ~8;
    }
}

/*
================
SND_loadsrq

Does nothing
================
*/
void SND_loadsrq(int bank, int srp)
{
    return;
}

/*
================
SND_loadsrp

Asks the IOP to load a sound pack into the given bank. Only pack numbers 0 through 64 are accepted.
================
*/
void SND_loadsrp(int bank, int srp)
{
    static ISNDEZS zt;
    SNDCTRL *t = &sndctrl;
    SRPPACK *p = &t->srpt[srp];

    if ((UINT32) srp < 65) {
        _bind(t, &t_iopc, p);

        zt.f = 7;
        zt.svbt = 0;
        zt.svbo = p->svbbp * 2048;
        zt.svbs = p->svbsz;
        zt.svht = 0;
        zt.svho = p->svhbp * 2048;
        zt.svhs = p->svhsz;
        zt.srpt = 0;
        zt.srpo = p->srpbp * 2048;
        zt.srps = p->srpsz;
        IOPC_sendrpc(&t_iopc, (bank & 0xFFFF) | 0x022A0000, 0, &zt, sizeof(zt), NULL, 16);
    }
}

/*
================
SND_addload

Queues a sound pack for one of the 128 sound groups. The caller must supply a valid pack number.
================
*/
void SND_addload(int grp, int mode, int srp)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    SRPPACK *p = &t->srpt[srp];

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }

    _bind2(t, p);

    gt = &t->at.gt[grp];
    gt->ezsvbt = 0;
    gt->ezsvbo = p->svbbp * 2048;
    gt->ezsvbs = p->svbsz;
    gt->ezsvht = 0;
    gt->ezsvho = p->svhbp * 2048;
    gt->ezsvhs = p->svhsz;
    gt->ezsrpt = 0;
    gt->ezsrpo = p->srpbp * 2048;
    gt->ezsrps = p->srpsz;
    gt->ezisload = mode ? 11 : 7;
}

/*
================
_geta1instgrp

Reserves a group for a one-shot sound effect and returns it, or NULL if all groups are in use
================
*/
static void *_geta1instgrp(SNDCTRL *t)
{
    ISNDA1GRP *gt = t->gfreeb;

    if (gt) {
        t->gfreeb = gt->link;
        if (!gt->link) {
            t->gfreee = NULL;
        }
        gt->link = t->ginstb;
        if (!t->ginstb) {
            t->ginste = gt;
        }
        t->ginstb = gt;
    }

    return gt;
}

/*
================
_geta1permgrp

Reserves a group for a persistent sound effect and returns it, or NULL if all groups are in use
================
*/
static void *_geta1permgrp(SNDCTRL *t)
{
    ISNDA1GRP *gt = t->gfreeb;

    if (gt) {
        t->gfreeb = gt->link;
        if (!gt->link) {
            t->gfreee = NULL;
        }
        gt->link = t->gpermb;
        if (!t->gpermb) {
            t->gperme = gt;
        }
        t->gpermb = gt;
    }

    return gt;
}

/*
================
SND_gfree

Returns the number of groups available for new sound effects
================
*/
int SND_gfree(void)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    int j;

    for (j = 0, gt = t->gfreeb; gt; gt = gt->link) {
        j++;
    }
    return j;
}

/*
================
SND_ginst

Returns the number of one-shot effects waiting for the next sound update
================
*/
int SND_ginst(void)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    int j;

    for (j = 0, gt = t->ginstb; gt; gt = gt->link) {
        j++;
    }
    return j;
}

/*
================
SND_gperm

Returns the number of persistent effects, including those with a stop queued
================
*/
int SND_gperm(void)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    int j;

    for (j = 0, gt = t->gpermb; gt; gt = gt->link) {
        j++;
    }
    return j;
}

/*
================
SND_sfxplay2d_inst

Queues a one-shot sound effect at the given stereo pan, volume and pitch if a group is free.
The low byte of id selects the sound and the next byte selects the bank.
================
*/
void SND_sfxplay2d_inst(int id, int pan, int vol, int pit)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1instgrp(t);
    int gid = gt - t->at.gt;

    if (gt) {
        t->uvol[gid] = vol;
        gt->ezgvmul = 0;
        gt->ezgf = 1;
        gt->ezgvol = (t->vsfx * vol) >> 8;
        gt->ezgpos = 0;
        gt->ezgpan = pan;
        gt->ezlim = 0xFFFF;
        gt->ezid = id & 0xFF;
        gt->ezsvol = 0x4000;
        gt->ezspit = 0;
        gt->ezmute = 0;
        gt->eztempo = 256;
        gt->ezbank = id >> 8;
        gt->ezisload = 0;
        gt->ezksft = pit;
        gt->obj3d = NULL;
        gt->lim = 0;

        // Each group has one bit in permf for persistence and one in relf for releasing its tracking object.
        *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
        *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

        gt->ezmode = 1;
        gt->f |= 1;
    }
}

/*
================
SND_sfxplay2d_inst2

Queues a one-shot stereo effect with the caller's tempo and mute settings. Does nothing if all groups are in use.
================
*/
void SND_sfxplay2d_inst2(int id, int pan, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1instgrp(t);
    int gid = gt - t->at.gt;

    if (gt) {
        t->uvol[gid] = vol;
        gt->ezgvmul = 0;
        gt->ezgf = 1;
        gt->ezgvol = (t->vsfx * vol) >> 8;
        gt->ezgpos = 0;
        gt->ezgpan = pan;
        gt->ezlim = 0xFFFF;
        gt->ezid = id & 0xFF;
        gt->ezsvol = 0x4000;
        gt->ezspit = 0;
        gt->ezmute = mute;
        gt->eztempo = tempo;
        gt->ezbank = id >> 8;
        gt->ezisload = 0;
        gt->ezksft = pit;
        gt->obj3d = NULL;
        gt->lim = 0;
        *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
        *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

        gt->ezmode = 1;
        gt->f |= 1;
    }
}

/*
================
SND_sfxplay2d_perm

Queues a stereo effect that the caller can adjust or stop by group number.
Returns the group number, or -1 if all groups are in use.
================
*/
int SND_sfxplay2d_perm(int id, int pan, int vol, int pit)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1permgrp(t);
    int gid = gt - t->at.gt;

    if (!gt) {
        return -1;
    }

    t->uvol[gid] = vol;
    gt->ezgvmul = 0;
    gt->ezgf = 1;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpos = 0;
    gt->ezgpan = pan;
    gt->ezlim = 0;
    gt->ezid = id & 0xFF;
    gt->ezsvol = 0x4000;
    gt->ezspit = 0;
    gt->ezmute = 0;
    gt->eztempo = 256;
    gt->ezbank = id >> 8;
    gt->ezisload = 0;
    gt->ezksft = pit;
    gt->obj3d = NULL;
    gt->lim = 0;
    *(t->permf + (gid >> 3)) |= 1 << (gid & 7);
    *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

    gt->ezmode = 3;
    gt->f |= 1;

    return gid;
}

/*
================
SND_sfxplay2d_perm2

Queues a persistent stereo effect with the caller's tempo and mute settings.
Returns the group number for later changes, or -1 if all groups are in use.
================
*/
int SND_sfxplay2d_perm2(int id, int pan, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1permgrp(t);
    int gid = gt - t->at.gt;

    if (!gt) {
        return -1;
    }

    t->uvol[gid] = vol;
    gt->ezgvmul = 0;
    gt->ezgf = 1;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpos = 0;
    gt->ezgpan = pan;
    gt->ezlim = 0;
    gt->ezid = id & 0xFF;
    gt->ezsvol = 0x4000;
    gt->ezspit = 0;
    gt->ezmute = mute;
    gt->eztempo = tempo;
    gt->ezbank = id >> 8;
    gt->ezisload = 0;
    gt->ezksft = pit;
    gt->obj3d = NULL;
    gt->lim = 0;
    *(t->permf + (gid >> 3)) |= 1 << (gid & 7);
    *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

    gt->ezmode = 3;
    gt->f |= 1;

    return gid;
}

/*
================
SND_sfxhack2d_perm

Changes a persistent effect's pan, volume and pitch. Restores the default tempo and clears the mute setting.
================
*/
void SND_sfxhack2d_perm(int grp, int pan, int vol, int pit)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    t->uvol[grp] = vol;
    gt->ezgvmul = 0;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpan = pan;
    gt->ezmute = 0;
    gt->eztempo = 256;
    gt->ezksft = pit;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxhack2d_perm2

Changes a persistent effect's pan, volume, pitch, tempo and mute setting together.
Keeps any command already queued for the group.
================
*/
void SND_sfxhack2d_perm2(int grp, int pan, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    t->uvol[grp] = vol;
    gt->ezgvmul = 0;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpan = pan;
    gt->ezmute = mute;
    gt->eztempo = tempo;
    gt->ezksft = pit;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxpan2d_perm

Moves a persistent sound effect left or right in the stereo field
================
*/
void SND_sfxpan2d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezgpan = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxvolume2d_perm

Sets a persistent effect's volume relative to the overall sound effects volume. A value of 256 gives the full level.
================
*/
void SND_sfxvolume2d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    t->uvol[grp] = val;
    gt->ezgvmul = 0;
    gt->ezgvol = (t->vsfx * val) >> 8;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxpitch2d_perm

Sets the pitch shift for a persistent stereo effect
================
*/
void SND_sfxpitch2d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezksft = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxtempo2d_perm

Changes the tempo of a persistent stereo effect. The default tempo is 256.
================
*/
void SND_sfxtempo2d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->eztempo = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxmute2d_perm

Changes the mute setting of a persistent stereo effect. Zero clears it.
================
*/
void SND_sfxmute2d_perm(int grp, UINT32 val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezmute = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 5;
        gt->f |= 1;
    }
}

/*
================
SND_sfxstop2d_perm

Queues a stop for a persistent stereo effect, replacing any command already queued for its group
================
*/
void SND_sfxstop2d_perm(int grp)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezmode = 7;
    gt->f |= 1;
}

/*
================
SND_sfxplay3d_inst

If a group is free, queues a one-shot effect that follows an object.
In mode 1, vert selects the reference point on the object.
================
*/
void SND_sfxplay3d_inst(int mode, int obj, int vert, int id)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1instgrp(t);
    int gid = gt - t->at.gt;

    if (gt) {
        t->uvol[gid] = 256;
        gt->ezgvmul = 0;
        gt->ezgf = 7;
        gt->ezgvol = t->vsfx;
        gt->ezgpos = 0x7FFF;
        gt->ezgpan = 0;
        gt->ezlim = 0xFFFF;
        gt->ezid = id & 0xFF;
        gt->ezsvol = 0x4000;
        gt->ezspit = 0;
        gt->ezmute = 0;
        gt->eztempo = 256;
        gt->ezbank = id >> 8;
        gt->ezisload = 0;
        gt->ezksft = 0;
        gt->lim = 0;
        *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
        *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

        if (mode == 1) {
            gt->refp = vert;
        } else {
            gt->refp = -1;
        }
        gt->x = gt->y = gt->z = 0.0f;
        SND_addobjsfx(t, gt, SND_seekobj(mode, obj, vert));

        gt->ezmode = 2;
        gt->f |= 1;
    }
}

/*
================
SND_sfxplay3d_inst2

Queues a one-shot effect that follows an object, with the caller's volume, pitch, tempo and mute settings.
Does nothing if all groups are in use.
================
*/
void SND_sfxplay3d_inst2(int mode, int obj, int vert, int id, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1instgrp(t);
    int gid = gt - t->at.gt;

    if (gt) {
        t->uvol[gid] = vol;
        gt->ezgvmul = 0;
        gt->ezgf = 7;
        gt->ezgvol = (t->vsfx * vol) >> 8;
        gt->ezgpos = 0x7FFF;
        gt->ezgpan = 0;
        gt->ezlim = 0xFFFF;
        gt->ezid = id & 0xFF;
        gt->ezsvol = 0x4000;
        gt->ezspit = 0;
        gt->ezmute = mute;
        gt->eztempo = tempo;
        gt->ezbank = id >> 8;
        gt->ezisload = 0;
        gt->ezksft = pit;
        gt->lim = 0;
        *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
        *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

        if (mode == 1) {
            gt->refp = vert;
        } else {
            gt->refp = -1;
        }
        gt->x = gt->y = gt->z = 0.0f;
        SND_addobjsfx(t, gt, SND_seekobj(mode, obj, vert));

        gt->ezmode = 2;
        gt->f |= 1;
    }
}

/*
================
SND_sfxplay3d_inst2p

Queues a one-shot effect at a fixed point in the scene if a group is free
================
*/
void SND_sfxplay3d_inst2p(float x, float y, float z, int id, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1instgrp(t);
    int gid = gt - t->at.gt;

    if (gt) {
        t->uvol[gid] = vol;
        gt->ezgvmul = 0;
        gt->ezgf = 7;
        gt->ezgvol = (t->vsfx * vol) >> 8;
        gt->ezgpos = 0x7FFF;
        gt->ezgpan = 0;
        gt->ezlim = 0xFFFF;
        gt->ezid = id & 0xFF;
        gt->ezsvol = 0x4000;
        gt->ezspit = 0;
        gt->ezmute = mute;
        gt->eztempo = tempo;
        gt->ezbank = id >> 8;
        gt->ezisload = 0;
        gt->ezksft = pit;
        gt->lim = 0;
        *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
        *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

        gt->refp = -2;
        gt->x = x;
        gt->y = y;
        gt->z = z;
        SND_addobjsfx(t, gt, SND_seekobj(4, 0, 0));

        gt->ezmode = 2;
        gt->f |= 1;
    }
}

/*
================
SND_sfxplay3d_perm

Queues a persistent effect that follows an object.
Returns the group number, or -1 if all groups are in use.
================
*/
int SND_sfxplay3d_perm(int mode, int obj, int vert, int id)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1permgrp(t);
    int gid = gt - t->at.gt;

    if (!gt) {
        return -1;
    }

    t->uvol[gid] = 256;
    gt->ezgvmul = 0;
    gt->ezgf = 0x407;
    gt->ezgvol = t->vsfx;
    gt->ezgpos = 0x7FFF;
    gt->ezgpan = 0;
    gt->ezlim = 0;
    gt->ezid = id & 0xFF;
    gt->ezsvol = 0x4000;
    gt->ezspit = 0;
    gt->ezmute = 0;
    gt->eztempo = 256;
    gt->ezbank = id >> 8;
    gt->ezisload = 0;
    gt->ezksft = 0;
    gt->lim = 0;
    *(t->permf + (gid >> 3)) |= 1 << (gid & 7);
    *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

    if (mode == 1) {
        gt->refp = vert;
    } else {
        gt->refp = -1;
    }
    gt->x = gt->y = gt->z = 0.0f;
    SND_addobjsfx(t, gt, SND_seekobj(mode, obj, vert));

    gt->ezmode = 4;
    gt->f |= 1;

    return gid;
}

/*
================
SND_sfxplay3d_perm2

Queues a persistent effect that follows an object, with the caller's volume, pitch, tempo and mute settings.
Returns the group number, or -1 if all groups are in use.
================
*/
int SND_sfxplay3d_perm2(int mode, int obj, int vert, int id, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1permgrp(t);
    int gid = gt - t->at.gt;

    if (!gt) {
        return -1;
    }

    t->uvol[gid] = vol;
    gt->ezgvmul = 0;
    gt->ezgf = 0x407;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpos = 0x7FFF;
    gt->ezgpan = 0;
    gt->ezlim = 0;
    gt->ezid = id & 0xFF;
    gt->ezsvol = 0x4000;
    gt->ezspit = 0;
    gt->ezmute = mute;
    gt->eztempo = tempo;
    gt->ezbank = id >> 8;
    gt->ezisload = 0;
    gt->ezksft = pit;
    gt->lim = 0;
    *(t->permf + (gid >> 3)) |= 1 << (gid & 7);
    *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

    if (mode == 1) {
        gt->refp = vert;
    } else {
        gt->refp = -1;
    }
    gt->x = gt->y = gt->z = 0.0f;
    SND_addobjsfx(t, gt, SND_seekobj(mode, obj, vert));

    gt->ezmode = 4;
    gt->f |= 1;

    return gid;
}

/*
================
SND_sfxplay3d_perm2p

Queues a persistent effect at a fixed point in the scene.
Returns the group number, or -1 if all groups are in use.
================
*/
int SND_sfxplay3d_perm2p(float x, float y, float z, int id, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = _geta1permgrp(t);
    int gid = gt - t->at.gt;

    if (!gt) {
        return -1;
    }

    t->uvol[gid] = vol;
    gt->ezgvmul = 0;
    gt->ezgf = 0x407;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpos = 0x7FFF;
    gt->ezgpan = 0;
    gt->ezlim = 0;
    gt->ezid = id & 0xFF;
    gt->ezsvol = 0x4000;
    gt->ezspit = 0;
    gt->ezmute = mute;
    gt->eztempo = tempo;
    gt->ezbank = id >> 8;
    gt->ezisload = 0;
    gt->ezksft = pit;
    gt->lim = 0;
    *(t->permf + (gid >> 3)) |= 1 << (gid & 7);
    *(t->relf + (gid >> 3)) &= ~(1 << (gid & 7));

    gt->refp = -2;
    gt->x = x;
    gt->y = y;
    gt->z = z;
    SND_addobjsfx(t, gt, SND_seekobj(4, 0, 0));

    gt->ezmode = 4;
    gt->f |= 1;

    return gid;
}

/*
================
SND_sfxhack3d_perm2

Changes a persistent 3D effect's volume, pitch, tempo and mute setting.
Centers the sound until the next position update and keeps any command already queued for the group.
================
*/
void SND_sfxhack3d_perm2(int grp, int vol, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    t->uvol[grp] = vol;
    gt->ezgvmul = 0;
    gt->ezgvol = (t->vsfx * vol) >> 8;
    gt->ezgpan = 0;
    gt->ezmute = mute;
    gt->eztempo = tempo;
    gt->ezksft = pit;

    if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }
}

/*
================
SND_sfxvolume3d_perm

Sets a persistent 3D effect's volume relative to the overall sound effects volume. A value of 256 gives the full level.
================
*/
void SND_sfxvolume3d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    t->uvol[grp] = val;
    gt->ezgvmul = 0;
    gt->ezgvol = (t->vsfx * val) >> 8;

    if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }
}

/*
================
SND_sfxpitch3d_perm

Sets the pitch shift for a persistent 3D effect
================
*/
void SND_sfxpitch3d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezksft = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }
}

/*
================
SND_sfxtempo3d_perm

Changes the tempo of a persistent 3D effect. The default tempo is 256.
================
*/
void SND_sfxtempo3d_perm(int grp, int val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->eztempo = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }
}

/*
================
SND_sfxmute3d_perm

Changes the mute setting of a persistent 3D effect. Zero clears it.
================
*/
void SND_sfxmute3d_perm(int grp, UINT32 val)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    gt->ezmute = val;

    if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }
}

/*
================
SND_sfxstop3d_perm

Removes the object that tracks a persistent 3D effect's position and replaces any queued command with a stop
================
*/
void SND_sfxstop3d_perm(int grp)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    if (gt->obj3d) {
        OBJ_remove_object(pWorld->object, gt->obj3d);
        gt->obj3d = NULL;
    }

    gt->ezmode = 8;
    gt->f |= 1;
}

/*
================
SND_sfxdeadline_perm

Sets a time limit when a persistent effect starts. There are 60 ticks per second and zero means no limit.
An existing limit stays in effect.
================
*/
void SND_sfxdeadline_perm(int grp, int lim)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];

    if (!gt->lim) {
        if (gt->ezmode == 3 || gt->ezmode == 4) {
            gt->lim = lim;
        }
    }
}

/*
================
SND_sfxplay_anim

Plays the sounds due so far in a character's animation. Set nextsfx to zero to start at the first cue.
Skips cues without retrying them if all sound groups are in use.
================
*/
void SND_sfxplay_anim(Actor *at)
{
    SNDCTRL *t = &sndctrl;
    MOTIONSE *st;
    int n, ch, aid;

    n = -1;
    {
        int i;

        for (i = 0; i < 32; i++) {
            if (!npc[i]) {
                continue;
            }
            if (at == npc[i]->pUser) {
                n = i;
                break;
            }
        }
    }
    if (n == -1) {
        return;
    }

    ch = (at->curChan >> 15) & 1;
    aid = at->curChan % 128;

    if (!t->msep[n][ch][aid]) {
        return;
    }
    if (!at->nextsfx) {
        at->nextsfx = t->msep[n][ch][aid];
    }
    st = &motionse[at->nextsfx];

    while (st->time >= 0 && at->curTime >= st->time) {
        int g = -1;

        if (st->id > 0) {
            g = SND_sfxplay3d_perm2(1, n, st->ref, st->id, st->vol, st->pit, st->tempo, st->mute);
        } else if (st->id == -1) {
            int id;

            if (at->flags & 0x80) {
                id = 279 + MT_rand() % 4;
                g = SND_sfxplay3d_perm2(1, n, st->ref, id, st->vol, st->pit, st->tempo, st->mute);
            } else if (GCNF_FLAG(pWorld->cnf, 855)) {
                id = MT_rand() % 4;
                g = SND_sfxplay3d_perm2(1, n, st->ref, 572 + id, st->vol, st->pit, st->tempo, st->mute);
            } else if (GCNF_FLAG(pWorld->cnf, 860)) {
                id = MT_rand() % 4;
                g = SND_sfxplay3d_perm2(1, n, st->ref, 568 + id, st->vol, st->pit, st->tempo, st->mute);
            } else if (t->footid >= 0) {
                id = t->footid + MT_rand() % 4;
                g = SND_sfxplay3d_perm2(1, n, st->ref, id, st->vol, st->pit, st->tempo, st->mute);
            }
        } else if (st->id == -2) {
            int id = t->climbid;

            if (id >= 0) {
                g = SND_sfxplay3d_perm2(1, n, st->ref, id, st->vol, st->pit, st->tempo, st->mute);
            }
        } else if (st->id == -3) {
            int id = t->pushid;

            if (id >= 0) {
                g = SND_sfxplay3d_perm2(1, n, st->ref, id, st->vol, st->pit, st->tempo, st->mute);
                t->pushid = -1;
            }
        }

        if (g >= 0) {
            SND_sfxdeadline_perm(g, st->lim);
        }

        at->nextsfx++;
        st++;
    }
}

/*
================
SND_bgment

Queues background music at the requested volume and reverb, with normal pitch and tempo and no muting.
The caller supplies a track number from the music list, or zero for silence.
================
*/
void SND_bgment(int id, int mode, int vol, int rev)
{
    SNDCTRL *t = &sndctrl;

    t->at.bgmpf = 0;
    if (mode & 4) {
        t->at.bgmpf = 1;
    }
    if (mode & 8) {
        t->at.bgmpf |= 2;
    }
    t->at.bbank = 0;
    t->at.bnextid = t->nextbgm = id;
    t->at.bfade = 320;
    if (id > 0) {
        SRPPACK *srpp = &t->srpt[id - 1];

        t->at.bsvbt = 0;
        t->at.bsvbo = srpp->svbbp * 2048;
        t->at.bsvbs = srpp->svbsz;
        t->at.bsvht = 0;
        t->at.bsvho = srpp->svhbp * 2048;
        t->at.bsvhs = srpp->svhsz;
        t->at.bsrpt = 0;
        t->at.bsrpo = srpp->srpbp * 2048;
        t->at.bsrps = srpp->srpsz;
    }
    t->at.f |= 0x10;

    t->rev0 = bgmlist[id].rev;
    SND_bgmvolume(vol);
    SND_bgmreverb(rev);
    SND_bgmpitch(0);
    SND_bgmtempo(256);
    SND_bgmmute(0);
}

/*
================
SND_bgment2

Queues background music with the caller's volume, reverb, pitch, tempo and mute settings.
Use an index from 1 to 43 in the music list, or zero for silence.
================
*/
void SND_bgment2(int id, int mode, int vol, int rev, int pit, UINT32 tempo, UINT32 mute)
{
    SNDCTRL *t = &sndctrl;

    t->at.bgmpf = 0;
    if (mode & 4) {
        t->at.bgmpf = 1;
    }
    if (mode & 8) {
        t->at.bgmpf |= 2;
    }
    t->at.bbank = 0;
    t->at.bnextid = t->nextbgm = id;
    t->at.bfade = 320;
    if (id > 0) {
        SRPPACK *srpp = &t->srpt[id - 1];

        t->at.bsvbt = 0;
        t->at.bsvbo = srpp->svbbp * 2048;
        t->at.bsvbs = srpp->svbsz;
        t->at.bsvht = 0;
        t->at.bsvho = srpp->svhbp * 2048;
        t->at.bsvhs = srpp->svhsz;
        t->at.bsrpt = 0;
        t->at.bsrpo = srpp->srpbp * 2048;
        t->at.bsrps = srpp->srpsz;
    }
    t->at.f |= 0x10;

    t->rev0 = bgmlist[id].rev;
    SND_bgmvolume(vol);
    SND_bgmreverb(rev);
    SND_bgmpitch(pit);
    SND_bgmtempo(tempo);
    SND_bgmmute(mute);
}

/*
================
SND_bgmloadsync

Always returns zero without waiting for the music to load
================
*/
int SND_bgmloadsync(void)
{
    return 0;
}

/*
================
SND_bgmvolume

Sets the volume of the background track. A value of 256 gives full volume.
================
*/
void SND_bgmvolume(int val)
{
    SNDCTRL *t = &sndctrl;

    t->lbvol = val;
    t->at.bnvol = val * 64;
    t->at.f |= 0x20;
}

/*
================
SND_bgmreverb

Adjusts the track's reverb for the current stereo balance. A value of 256 uses the track's full reverb setting.
================
*/
void SND_bgmreverb(int val)
{
    SNDCTRL *t = &sndctrl;
    int pan = t->vpan;
    int lv = pan > 0 ? 0x7FFF - ((pan * 0x7FFF) >> 14) : 0x7FFF;
    int rv = pan < 0 ? 0x7FFF + ((pan * 0x7FFF) >> 14) : 0x7FFF;

    t->lbrev = val;
    val = (val * t->rev0) >> 8;
    t->at.brevl = (val * lv) >> 14;
    t->at.brevr = (val * rv) >> 14;
    t->at.f |= 0x40;
}

/*
================
SND_bgmpitch

Shifts the pitch of the background music. Zero restores the original pitch.
================
*/
void SND_bgmpitch(int val)
{
    SNDCTRL *t = &sndctrl;

    t->at.bnpit = val;
    t->at.f |= 0x80;
}

/*
================
SND_bgmtempo

Changes the tempo of the background music. A value of 256 restores the original tempo.
================
*/
void SND_bgmtempo(int val)
{
    SNDCTRL *t = &sndctrl;

    t->at.bntempo = val;
    t->at.f |= 0x100;
}

/*
================
SND_bgmmute

Changes the mute setting for the background music. Zero clears it.
================
*/
void SND_bgmmute(UINT32 val)
{
    SNDCTRL *t = &sndctrl;

    t->at.bmute = val;
    t->at.f |= 0x200;
}

/*
================
SND_sfxset

Does nothing
================
*/
void SND_sfxset(int grp)
{
    return;
}

/*
================
SND_sfxreset

Clears animation cues, restores the movement sounds and sends stop commands for persistent effects
================
*/
void SND_sfxreset(void)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt = t->at.gt;
    int i;

    SND_animreset();

    for (i = 0; i < 128; i++, gt++) {
        switch (gt->ezmode) {
        case 3:
        case 5:
            SND_sfxstop2d_perm(i);
            break;
        case 4:
        case 6:
            SND_sfxstop3d_perm(i);
            break;
        }
    }

    SND_ctrl(0.0f);
}

/*
================
SND_seekobj

Returns the object a 3D sound follows, or NULL if there is none.
Mode 0 selects cell obj or its child number vert when 0 <= vert < num_cells.
Mode 1 takes a character index, mode 2 takes an object pointer and mode 4 uses the first character.
================
*/
void *SND_seekobj(int mode, int obj, int vert)
{
    switch (mode) {
    case 0:
        if (vert >= 0 && vert < num_cells) {
            Object *op, *op0 = cell[obj];
            int i;

            for (i = 0, op = (Object *) op0->h.child; i < vert && op; i++) {
                op = (Object *) op->h.sibling;
            }
            return op;
        }
        return cell[obj];
    case 1:
        return npc[obj];
    case 2:
        return (void *) obj;
    case 3:
        return NULL;
    case 4:
        return npc[0];
    default:
        return NULL;
    }
}

/*
================
SND_addobjsfx

Attaches the group's sound effect to a scene object.
The group has no tracking object if node is NULL or the object pool is full.
================
*/
void SND_addobjsfx(void *tbl, void *grp, void *node)
{
    ISNDA1GRP *gt = grp;
    Object *obj;    // our name

    if (!node) {
        gt->obj3d = NULL;
        return;
    }
    gt->obj3d = obj = OBJ_add_object(pWorld->object);
    if (obj) {
        obj->h.type = OBJT_SFX;
        obj->pUser = gt;
        obj->h.flags |= 0x40000000;
        OBJ_attach_to_parent(node, obj);
    }
}

/*
================
SND_addobjvox

Attaches the current voice to a scene object.
The voice has no tracking object if node is NULL or the object pool is full.
================
*/
void SND_addobjvox(void *tbl, void *node)
{
    SNDCTRL *t = tbl;
    Object *obj;    // our name

    if (!node) {
        t->vobj3d = NULL;
        return;
    }
    t->vobj3d = obj = OBJ_add_object(pWorld->object);
    if (obj) {
        obj->h.type = OBJT_VOX;
        obj->pUser = t;
        obj->h.flags |= 0x40000000;
        OBJ_attach_to_parent(node, obj);
    }
}

/*
================
SND_updobjsfx

Updates a sound effect's distance and stereo pan as the camera or sound source moves.
The sound comes from a reference point, the center of the object or a fixed position. Always returns zero.
================
*/
int SND_updobjsfx(void *world, void *object)
{
    SNDCTRL *t = &sndctrl;
    Object *node, *obj = object;
    Camera *cam;
    ISNDA1GRP *gt;
    int gid;

    if (!obj) {
        return 0;
    }
    node = (Object *) obj->h.parent;
    if (!node) {
        return 0;
    }
    cam = ((WORLD *) world)->active_camera;
    if (!cam) {
        return 0;
    }
    gt = obj->pUser;
    if (!gt) {
        return 0;
    }
    gid = gt - t->at.gt;

    {
        float x, y, z, w;
        float ax, ay, az;
        int l;

        if (gt->refp >= 0) {
            vec4d tmp;

            if (!FIG_get_refpoint(node, gt->refp, &tmp)) {
                tmp.x = node->location.x;
                tmp.y = node->location.y;
                tmp.z = node->location.z;
            }
            x = tmp.x;
            y = tmp.y;
            z = tmp.z;
        } else if (gt->refp == -1) {
            x = node->location.x + (node->min.x + node->max.x) * 0.5f;
            y = node->location.y + (node->min.y + node->max.y) * 0.5f;
            z = node->location.z + (node->min.z + node->max.z) * 0.5f;
        } else {
            x = gt->x;
            y = gt->y;
            z = gt->z;
        }

        x -= cam->location.x;
        y -= cam->location.y;
        z -= cam->location.z;
        w = FSQRT(x * x + y * y + z * z);
        l = (int) (w * 100.0f);
        l = MAX(l, 0);
        gt->ezgpos = MIN(l, 0x4000);

        w = 1.0f / w;
        ax = -cam->axis[0].x;
        ay = -cam->axis[0].y;
        az = -cam->axis[0].z;
        x *= w;
        y *= w;
        z *= w;
        w = -(x * ax + y * ay + z * az);
        gt->ezgpan = (int) (w * 10000.0f);
    }

    if (gt->ezmode == 2) {
        *(t->relf + (gid >> 3)) |= 1 << (gid & 7);
    } else if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }

    return 0;
}

/*
================
SND_updobjsfx_fake

Sets a 3D effect's distance and stereo pan from a position relative to the listener.
Returns zero for groups 0 through 127. For any other group the caller must ignore the result.
================
*/
int SND_updobjsfx_fake(int grp, vec4d *v)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    int gid;

    if (grp < 0) {
        return;
    }
    if (grp >= 128) {
        return;
    }
    gt = &t->at.gt[grp];
    gid = gt - t->at.gt;

    {
        float x, y, z, w;
        int l;

        x = v->x;
        y = v->y;
        z = v->z;
        w = FSQRT(x * x + y * y + z * z);
        l = (int) (w * 100.0f);
        l = MAX(l, 0);
        gt->ezgpos = MIN(l, 0x4000);

        w = w == 0.0f ? 0.0f : x / w;
        gt->ezgpan = (int) (w * 12000.0f);
    }

    if (gt->ezmode == 2) {
        *(t->relf + (gid >> 3)) |= 1 << (gid & 7);
    } else if (!(gt->f & 1)) {
        gt->ezmode = 6;
        gt->f |= 1;
    }

    return 0;
}

/*
================
SND_updobjvox

Updates the voice's distance and stereo pan as the camera or speaker moves.
If the requested reference point is missing, the voice comes from the object's origin. Always returns zero.
================
*/
int SND_updobjvox(void *world, void *object)
{
    SNDCTRL *t = &sndctrl;
    Object *node, *obj = object;
    Camera *cam;

    if (!obj) {
        return 0;
    }
    node = (Object *) obj->h.parent;
    if (!node) {
        return 0;
    }
    cam = ((WORLD *) world)->active_camera;
    if (!cam) {
        return 0;
    }

    {
        float x, y, z, w;
        float ax, ay, az;
        int l;

        if (t->voxrp >= 0) {
            vec4d tmp;

            if (!FIG_get_refpoint(node, t->voxrp, &tmp)) {
                tmp.x = node->location.x;
                tmp.y = node->location.y;
                tmp.z = node->location.z;
            }
            x = tmp.x;
            y = tmp.y;
            z = tmp.z;
        } else {
            x = node->location.x + (node->min.x + node->max.x) * 0.5f;
            y = node->location.y + (node->min.y + node->max.y) * 0.5f;
            z = node->location.z + (node->min.z + node->max.z) * 0.5f;
        }

        x -= cam->location.x;
        y -= cam->location.y;
        z -= cam->location.z;
        w = FSQRT(x * x + y * y + z * z);
        l = (int) (w * 100.0f);
        l = MAX(l, 0);
        t->voxpos = MIN(l, 0x3FFF);

        w = 1.0f / w;
        ax = -cam->axis[0].x;
        ay = -cam->axis[0].y;
        az = -cam->axis[0].z;
        x *= w;
        y *= w;
        z *= w;
        w = -(x * ax + y * ay + z * az);
        t->voxpan = (int) (w * 10000.0f);
    }

    return 0;
}

/*
================
SND_updobjvox_fake

Sets the voice's distance and stereo pan from a position relative to the listener.
The voice is centered at zero distance, and from 40 units on the distance has its largest value. Always returns zero.
================
*/
int SND_updobjvox_fake(vec4d *v)
{
    SNDCTRL *t = &sndctrl;

    {
        float x, y, z, w;
        int l;

        x = v->x;
        y = v->y;
        z = v->z;
        w = FSQRT(x * x + y * y + z * z);
        l = (int) (w * (0x3FFF / 40.0f));
        t->voxpos = MIN(MAX(l, 0), 0x3FFF);

        w = w == 0.0f ? 0.0f : x / w;
        l = (int) (w * 12000.0f);
        t->voxpan = MIN(MAX(l, -0x4000), 0x4000);
    }

    return 0;
}

/*
================
SND_sfxfade

Fades persistent effects to vol, where 0x4000 is full volume, within time ticks of 1/60 second.
With a time of zero the level counts at once, but a fade that is under way goes on from its own values.
================
*/
void SND_sfxfade(int vol, int time)
{
    SNDCTRL *t = &sndctrl;

    if (!time) {
        t->fvol = vol;
        SND_updsfxvol();
    } else {
        t->fbgn = t->fvol;
        t->fend = vol;
        t->fct = 0;
        t->ftim = time;
    }
}

/*
================
SND_updsfxvol

Applies the sound effects volume and the current fade to all persistent effects, keeping their relative levels
================
*/
void SND_updsfxvol(void)
{
    SNDCTRL *t = &sndctrl;
    int vol = (t->vsfx * t->fvol) >> 14;

    if (t->gpermb) {
        ISNDA1GRP *gt, *gn;
        int gid;    // our name

        for (gt = t->gpermb; gt; gt = gn) {
            gid = gt - t->at.gt;
            gn = gt->link;
            gt->ezgvol = (vol * t->uvol[gid]) >> 8;
        }
    }
}

/*
================
SND_relobjsfx

Detaches a sound effect from its tracking object. Only persistent effects get a stop command.
================
*/
void SND_relobjsfx(void *object)
{
    SNDCTRL *t = &sndctrl;
    ISNDA1GRP *gt;
    int gid;

    if (!object) {
        return;
    }
    gt = ((Object *) object)->pUser;
    ((Object *) object)->pUser = NULL;

    if (gt) {
        gid = gt - t->at.gt;
        if ((*(t->permf + (gid >> 3)) >> (gid & 7)) & 1) {
            *(t->permf + (gid >> 3)) &= ~(1 << (gid & 7));
            gt->ezmode = 8;
            gt->f |= 1;
        }
        gt->obj3d = NULL;
    }
}

/*
================
SND_relobjvox

Detaches the current voice and queues a stop, regardless of which object the caller passes
================
*/
void SND_relobjvox(void *object)
{
    SNDCTRL *t = &sndctrl;

    t->vobj3d = NULL;
    t->at.f |= 4;
    t->at.f &= ~8;
}

/*
================
_volupd

Sets the left and right levels for the next sound update.
The voice also fades with distance and follows its source across the stereo field.
================
*/
static void _volupd(SNDCTRL *t, ISNDALL *at)
{
    int pan = t->vpan;
    int voxpan = t->voxpan;
    int lv0 = pan > 0 ? 0x7FFF - ((pan * 0x7FFF) >> 14) : 0x7FFF;
    int rv0 = pan < 0 ? 0x7FFF + ((pan * 0x7FFF) >> 14) : 0x7FFF;
    int vbgm = t->vbgm;
    int vlv, vrv;

    vlv = vrv = 0x3FFF - t->voxpos;
    if (voxpan > 0) {
        vlv -= (vlv * voxpan) >> 14;
    } else if (voxpan < 0) {
        vrv -= (vrv * -voxpan) >> 14;
    }

    at->volpf = 0x3FCF;
    at->vol[0] = (lv0 * vbgm) >> 15;
    at->vol[1] = (rv0 * vbgm) >> 15;
    at->vol[2] = lv0 >> 1;
    at->vol[3] = rv0 >> 1;

    at->vol[6] = (t->rev1 * lv0) >> 14;
    at->vol[7] = (t->rev1 * rv0) >> 14;
    at->vol[8] = 0;
    at->vol[9] = 0;
    at->vol[10] = (((t->vvox * lv0) >> 14) * vlv) >> 14;
    at->vol[11] = (((t->vvox * rv0) >> 14) * vrv) >> 14;
    at->vol[12] = 0x7FFF;
    at->vol[13] = 0x7FFF;

    at->f |= 2;
}

/*
================
SND_movplay

Queues a movie for playback. The caller supplies a valid movie index and the low byte of f holds the playback options.
================
*/
void SND_movplay(int id, int f)
{
    SNDCTRL *t = &sndctrl;

    t->at.movcc = 1;
    t->at.movploc = movpackt[id].ofs;
    t->at.movpopt = f;
}

/*
================
SND_movstop

Queues a stop for the current movie
================
*/
void SND_movstop(void)
{
    SNDCTRL *t = &sndctrl;

    t->at.movcc = 2;
}

/*
================
SND_movpause

Queues a pause for the current movie
================
*/
void SND_movpause(void)
{
    SNDCTRL *t = &sndctrl;

    t->at.movcc = 3;
}

/*
================
SND_movrst

guess: Movie command 4 resumes playback after a pause. The next sound update sends the command.
================
*/
void SND_movrst(void)
{
    SNDCTRL *t = &sndctrl;

    t->at.movcc = 4;
}

/*
================
SND_movgetfrm2

Requests a movie frame in buf and its status in stad. Keep both buffers available until the transfer finishes.
================
*/
void SND_movgetfrm2(void *stad, void *buf)
{
    SNDCTRL *t = &sndctrl;

    t->at.movpf |= 1;
    t->at.movgadr = (UINT32) buf;
    t->at.movsadr = (UINT32) stad;
}

/*
================
SND_mono

Selects stereo (0) or mono (1) for the next sound update
================
*/
void SND_mono(int mode)
{
    SNDCTRL *t = &sndctrl;

    t->at.mono = mode;
    t->at.f |= 0x400;
}

/*
================
SND_resettimer

Makes the next call to SND_gettimer return one tick
================
*/
void SND_resettimer(void)
{
    SNDCTRL *t = &sndctrl;

    t->istr = 1;
}

/*
================
SND_gettimer

Returns the number of sound timer ticks since the last call, or one on the first call after a reset
================
*/
UINT32 SND_gettimer(void)
{
    SNDCTRL *t = &sndctrl;
    UINT32 m, n;

    m = t->st.timer;
    n = !t->istr ? m - t->ltim : 1;
    t->ltim = m;
    t->istr = 0;

    return n;
}

/*
================
SND_ctrl

Reads the sound status and sends queued sound and movie commands to the IOP.
Pass elapsed time in seconds. Effects that reach their time limit stop on the next update.
================
*/
void SND_ctrl(float ftick)
{
    SNDCTRL *t = &sndctrl;
    ISNDALL *at = &t->at;
    int gid;
    int tick;
    int i;

    ftick += t->tmod;
    tick = (int) (ftick * 60.0f);
    t->tmod = ftick - tick * (1.0f / 60.0f);

    IOPC_sendrpc(&t_iopc, 0x027F0000, 2, NULL, 0, &t->st, sizeof(t->st));

    _volupd(t, at);
    if (t->ftim) {
        int ct = t->fct + tick;

        ct = MIN(ct, t->ftim);
        t->fct = ct;
        if (ct == t->ftim) {
            t->fvol = t->fend;
            t->ftim = 0;
        } else {
            t->fvol = t->fbgn + ct * (t->fend - t->fbgn) / t->ftim;
        }
        SND_updsfxvol();
    }

    // The IOP can still be reading this copy while we prepare the next update.
    at->tick = tick;
    at->f |= 1;
    t->atsend = t->at;
    t->st.fin = 0;
    IOPC_sendrpc(&t_iopc, 0x027E0000, 1, &t->atsend, sizeof(t->atsend), NULL, 0);

    t->at.f = 0;
    for (i = 0; i < 4; i++) {
        t->at.bt[i].f = 0;
    }
    for (i = 0; i < 128; i++) {
        t->at.gt[i].f = 0;
        if ((*(t->relf + (i >> 3)) >> (i & 7)) & 1) {
            *(t->relf + (i >> 3)) &= ~(1 << (i & 7));
            if (t->at.gt[i].obj3d) {
                OBJ_remove_object(pWorld->object, t->at.gt[i].obj3d);
                t->at.gt[i].obj3d = NULL;
            }
        }
    }
    t->at.movpf = 0;
    t->at.movcc = 0;

    // One-shot effects no longer need their groups once the commands are sent.
    if (t->ginstb) {
        if (t->gfreee) {
            ((ISNDA1GRP *) t->gfreee)->link = t->ginstb;
        } else {
            t->gfreeb = t->ginstb;
        }
        t->gfreee = t->ginste;
        t->ginstb = t->ginste = NULL;
    }

    if (t->gpermb) {
        ISNDA1GRP *gt, *gn, *gb = NULL;

        // gb stays on the last group we kept, even when several in a row stop.
        for (gt = t->gpermb; gt; gt = gn) {
            gid = gt - t->at.gt;
            gn = gt->link;
            if (gt->ezmode == 7 || gt->ezmode == 8) {
                if (gb) {
                    gb->link = gn;
                } else {
                    t->gpermb = gn;
                }
                if (!gn) {
                    t->gperme = gb;
                }

                if (t->gfreee) {
                    ((ISNDA1GRP *) t->gfreee)->link = gt;
                } else {
                    t->gfreeb = gt;
                }
                t->gfreee = gt;
                gt->link = NULL;
                gt->refp = -1;
                continue;
            }

            // A stop queued here goes out on the next update.
            if (gt->ezmode >= 3 && gt->ezmode <= 6) {
                if (gt->lim) {
                    if (gt->lim <= tick) {
                        gt->lim = 0;
                        if (gt->ezmode == 3) {
                            SND_sfxstop2d_perm(gid);
                        } else {
                            SND_sfxstop3d_perm(gid);
                        }
                    } else {
                        gt->lim -= tick;
                    }
                }
            }
            gb = gt;
        }
    }
}
