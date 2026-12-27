// library.h -- what the game uses of other people's libraries and of its own assembler files, and our own macros
//
// Written by hand. Sony's functions have no recorded prototypes, and no header of theirs was at hand. Theirs are written from general knowledge of the
// libraries, with the types of types.h. The calls confirm how many parameters there are and which are floats, nothing more. Add a function here when a
// new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

#ifndef NULL
#define NULL 0
#endif
#define FALSE 0                                      // for BOOL, which is an int
#define TRUE 1

// C library (newlib)
int printf(const char *format, ...);
int sprintf(char *str, const char *format, ...);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int strcmp(const char *a, const char *b);
int rand(void);
void *malloc(size_t nbytes);
void free(void *aptr);
void exit(int status);
int close(int fd);

// zlib
int uncompress(BYTE *dest, DWORD *destLen, BYTE *source, DWORD sourceLen);

// Symbols of the linker: their addresses are what counts
extern char _end[];                                        // the end of the program and its variables
extern char _stack_size[];                                 // the size of the stack
extern void *_gp;

// The game's own, from its assembler files (trig.s, vec2d.s, vec3d.s, vec4d.s and matrix.s), which have no debug info of their functions. The prototypes are
// derived from the calls and the instructions; the names of the parameters are ours. A result comes first, and the functions that have one return its address
void f_sincos(float angle, float *s, float *c);
float f_sin(float angle);
float f_cos(float angle);
float f_tan(float angle);
float f_atan(float x);
float f_atan2(float y, float x);
float f_acos(float x);
float v3d_dist(vec4d *a, vec4d *b);
float v3d_dist_squared(vec4d *a, vec4d *b);
float v3d_mag(vec4d *v);
float v3d_normalize(vec4d *v);                             // they return the length that the vector had
float v3d_normalize2(vec4d *d, vec4d *s);
float v3d_normalized_dir(vec4d *d, vec4d *a, vec4d *b);
float v3d_normal(vec4d *d, vec4d *a, vec4d *b, vec4d *c);
vec4d *v3d_lerp(vec4d *d, vec4d *a, vec4d *b, float t);
vec4d *v3d_rotate(vec4d *d, vec4d *s, matrix *m);
vec4d *v3d_transform(vec4d *d, vec4d *s, matrix *m);
float v2d_dist(vec2d *a, vec2d *b);
float v2d_normalize(vec2d *v);
float v2d_normalized_dir(vec2d *d, vec2d *a, vec2d *b);
vec4d *v4d_scale_add2(vec4d *d, vec4d *a, float t);
vec4d *v4d_lerp(vec4d *d, vec4d *a, vec4d *b, float t);
matrix *m4_set_identity(matrix *m);
matrix *m4_multiply(matrix *d, matrix *a, matrix *b);
vec4d *m4_rotate_vector(matrix *m, vec4d *d, vec4d *s, int count);
vec4d *m4_rotate_vector_normalize(matrix *m, vec4d *d, vec4d *s, int count);
vec4d *m4_transform_vector(matrix *m, vec4d *d, vec4d *s, int count);

// ... its font of 5 x 7 dots for messages (ramfont.s): a byte for each dot, the characters from '!' to 'Z'
extern BYTE ramfont[];

// ... and its programs for vector unit 1: a chain of DMA tags that loads them, and the places where they start. The names are recorded, what each does is seen from
// the functions that start it
extern UINT32 VU1mpgtop[];
extern UINT32 VU1draw_init[];
extern UINT32 VU1draw_strip[];
extern UINT32 VU1draw_strip2[];
extern UINT32 VU1draw_quadrangle[];
extern UINT32 VU1draw_point_sprites[];
extern UINT32 VU1draw_point_sprites_UV[];

// Sony: kernel, files, serial interface to the I/O processor
#define INTC_GS 0                                          // AddIntcHandler, EnableIntc
#define INTC_VBLANK_S 2
#define INTC_VBLANK_E 3
int AddIntcHandler(int cause, int (*handler)(int), int next);
int AddDmacHandler2(int channel, int (*handler)(int, void *, void *), int next, void *arg);
int RemoveDmacHandler(int channel, int id);
int EnableIntc(int cause);
int iDisableDmac(int channel);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int RotateThreadReadyQueue(int priority);
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int PollSema(int id);
int DIntr(void);
int EIntr(void);
void FlushCache(int operation);
void scePrintf(const char *format, ...);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceLseek(int fd, int offset, int whence);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize,
        sceSifEndFunc end, void *end_param);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
int sceSifLoadFileReset(void);
int sceSifLoadModule(const char *name, int args, const char *argp);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceSifCheckStatRpc(sceSifRpcData *data);

// Sony: disc
#define SCECdCD 1
#define SCECdDVD 2
#define SCECdINIT 0                                        // sceCdInit
#define SCECdStatRead 0x06                                 // sceCdStatus
#define SCECdSpinNom 1                                     // sceCdRMode.spindlctrl
#define SCECdSecS2048 0                                    // sceCdRMode.datapattern
int sceCdInit(int mode);
int sceCdMmode(int media);

// Sony: the numbers of the GS's registers, which follow the value of each in a packet, and the packets themselves (eestruct.h)
#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_ST 0x02
#define SCE_GS_UV 0x03
#define SCE_GS_XYZF2 0x04
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_TEX0_2 0x07
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_CLAMP_2 0x09
#define SCE_GS_FOG 0x0A
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_TEX1_2 0x15
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_PRMODECONT 0x1A
#define SCE_GS_PRMODE 0x1B
#define SCE_GS_MIPTBP1_1 0x34
#define SCE_GS_MIPTBP2_1 0x36
#define SCE_GS_TEXA 0x3B
#define SCE_GS_FOGCOL 0x3D
#define SCE_GS_TEXFLUSH 0x3F
#define SCE_GS_SCISSOR_1 0x40
#define SCE_GS_ALPHA_1 0x42
#define SCE_GS_ALPHA_2 0x43
#define SCE_GS_DIMX 0x44
#define SCE_GS_DTHE 0x45
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_1 0x47
#define SCE_GS_TEST_2 0x48
#define SCE_GS_PABE_1 0x49
#define SCE_GS_FBA_1 0x4A
#define SCE_GS_FBA_2 0x4B
#define SCE_GS_FRAME_1 0x4C
#define SCE_GS_FRAME_2 0x4D
#define SCE_GS_ZBUF_1 0x4E
#define SCE_GS_ZBUF_2 0x4F
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53
#define SCE_GS_FINISH 0x61

#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u_long) (prim) | ((u_long) (iip) << 3) | ((u_long) (tme) << 4) | ((u_long) (fge) << 5) | ((u_long) (abe) << 6) \
            | ((u_long) (aa1) << 7) | ((u_long) (fst) << 8) | ((u_long) (ctxt) << 9) | ((u_long) (fix) << 10))

#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u_long) (tbp) | ((u_long) (tbw) << 14) | ((u_long) (psm) << 20) | ((u_long) (tw) << 26) | ((u_long) (th) << 30) \
            | ((u_long) (tcc) << 34) | ((u_long) (tfx) << 35) | ((u_long) (cbp) << 37) | ((u_long) (cpsm) << 51) \
            | ((u_long) (csm) << 55) | ((u_long) (csa) << 56) | ((u_long) (cld) << 61))

#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((u_long) (nloop) | ((u_long) (eop) << 15) | ((u_long) (pre) << 46) | ((u_long) (prim) << 47) | ((u_long) (flg) << 58) \
            | ((u_long) (nreg) << 60))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u_long) (r) | ((u_long) (g) << 8) | ((u_long) (b) << 16) | ((u_long) (a) << 24) | ((u_long) (q) << 32))
#define SCE_GS_SET_UV(u, v) ((u_long) (u) | ((u_long) (v) << 16))
#define SCE_GS_SET_XYZ(x, y, z) ((u_long) (x) | ((u_long) (y) << 16) | ((u_long) (z) << 32))
#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k) \
    ((u_long) (lcm) | ((u_long) (mxl) << 2) | ((u_long) (mmag) << 5) | ((u_long) (mmin) << 6) | ((u_long) (mtba) << 9) \
            | ((u_long) (l) << 19) | ((u_long) (k) << 32))
#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm) \
    ((u_long) (sbp) | ((u_long) (sbw) << 16) | ((u_long) (spsm) << 24) | ((u_long) (dbp) << 32) | ((u_long) (dbw) << 48) \
            | ((u_long) (dpsm) << 56))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir) \
    ((u_long) (ssax) | ((u_long) (ssay) << 16) | ((u_long) (dsax) << 32) | ((u_long) (dsay) << 48) | ((u_long) (dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) ((u_long) (rrw) | ((u_long) (rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((u_long) (xdr))
#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((u_long) (ofx) | ((u_long) (ofy) << 32))
#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst) \
    ((u_long) (ate) | ((u_long) (atst) << 1) | ((u_long) (aref) << 4) | ((u_long) (afail) << 12) | ((u_long) (date) << 14) \
            | ((u_long) (datm) << 15) | ((u_long) (zte) << 16) | ((u_long) (ztst) << 17))
#define SCE_GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv) \
    ((u_long) (wms) | ((u_long) (wmt) << 2) | ((u_long) (minu) << 4) | ((u_long) (maxu) << 14) | ((u_long) (minv) << 24) \
            | ((u_long) (maxv) << 34))
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((u_long) (zbp) | ((u_long) (psm) << 24) | ((u_long) (zmsk) << 32))
#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((u_long) (ta0) | ((u_long) (aem) << 15) | ((u_long) (ta1) << 32))
#define SCE_GS_SET_FOGCOL(r, g, b) ((u_long) (r) | ((u_long) (g) << 8) | ((u_long) (b) << 16))
#define SCE_GS_SET_ALPHA(a, b, c, d, fix) \
    ((u_long) (a) | ((u_long) (b) << 2) | ((u_long) (c) << 4) | ((u_long) (d) << 6) | ((u_long) (fix) << 32))
#define SCE_GIF_PACKED_AD 0x0E                             // a register's value and its number
#define SCE_GIF_PACKED_NOP 0x0F                            // nothing
// ... and the codes for the VIF, which stand in front of what goes to vector unit 1
#define SCE_VIF1_SET_OFFSET(offset, irq) ((u_int) (offset) | ((u_int) 0x02 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_BASE(base, irq) ((u_int) (base) | ((u_int) 0x03 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_ITOP(itops, irq) ((u_int) (itops) | ((u_int) 0x04 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_FLUSH(irq) (((u_int) 0x11 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_MSCAL(vuaddr, irq) ((u_int) (vuaddr) | ((u_int) 0x14 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_MSCALF(vuaddr, irq) ((u_int) (vuaddr) | ((u_int) 0x15 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_DIRECT(size, irq) ((u_int) (size) | ((u_int) 0x50 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_UNPACK(vuaddr, num, cmd, irq) \
    ((u_int) (vuaddr) | ((u_int) (num) << 16) | ((u_int) (0x60 | (cmd)) << 24) | ((u_int) (irq) << 31))
#define UNPACK_V4_32 0xC                                   // our names, from here on. Four words for each quadword
#define UNPACK_V4_16 0xD                                   // four halfwords
#define UNPACK_TOPS 0x8000                                 // the address counts from the start of the buffer that is free
#define DMA_TAG_CNT 0x10000000                             // the data follow the tag, then the next tag
#define DMA_TAG_NEXT 0x20000000                            // the data follow the tag, which has the address of the next one
#define DMA_TAG_REF 0x30000000                             // the tag has the address of the data, the next tag follows it
#define DMA_TAG_END 0x70000000                             // ... and nothing comes after them

// Waits until everything written has arrived. The name is ours
#define SYNC() __asm__ __volatile__("sync.l")
// Which of the vector units are running: bit 0 for unit 0, bit 8 for unit 1. The name is ours; the records of PS2GS_SyncPath have its __d
#define VU_STAT() ({ int __d; __asm__ __volatile__("cfc2 %0, $vi29" : "=r"(__d)); __d; })
// Sony's macro for the end of an interrupt handler (eekernel.h)
#define ExitHandler() __asm__ __volatile__("sync.l; ei")

// Sony: the EE's registers, with the names of its eeregs.h, which has them all as volatile. Only those that the game uses
#define IPU_CMD ((volatile u_int *) 0x10002000)            // a command for the picture decoder, or what it found
#define IPU_CTRL ((volatile u_int *) 0x10002010)
#define GIF_MODE ((volatile u_int *) 0x10003010)
#define GIF_STAT ((volatile u_int *) 0x10003020)
#define VIF0_STAT ((volatile u_int *) 0x10003800)
#define VIF1_STAT ((volatile u_int *) 0x10003C00)
#define D1_CHCR ((volatile u_int *) 0x10009000)            // DMA channel 1, to vector unit 1
#define D1_MADR ((volatile u_int *) 0x10009010)
#define D1_QWC ((volatile u_int *) 0x10009020)
#define D1_TADR ((volatile u_int *) 0x10009030)
#define D2_CHCR ((volatile u_int *) 0x1000A000)            // channel 2, to the graphics interface
#define D2_MADR ((volatile u_int *) 0x1000A010)
#define D2_QWC ((volatile u_int *) 0x1000A020)
#define D2_TADR ((volatile u_int *) 0x1000A030)
#define D3_CHCR ((volatile u_int *) 0x1000B000)            // channel 3, from the picture decoder
#define D3_MADR ((volatile u_int *) 0x1000B010)
#define D3_QWC ((volatile u_int *) 0x1000B020)
#define D4_CHCR ((volatile u_int *) 0x1000B400)            // channel 4, to the picture decoder
#define D4_MADR ((volatile u_int *) 0x1000B410)
#define D4_QWC ((volatile u_int *) 0x1000B420)
#define D_STAT ((volatile u_int *) 0x1000E010)             // a bit for each channel: writing a 1 clears its "finished"
#define D_ENABLER ((volatile u_int *) 0x1000F520)          // whether the DMA controller is stopped, to read
#define D_ENABLEW ((volatile u_int *) 0x1000F590)          // ... and to write
#define GS_PMODE ((volatile u_long *) 0x12000000)
#define GS_SMODE2 ((volatile u_long *) 0x12000020)
#define GS_DISPFB1 ((volatile u_long *) 0x12000070)
#define GS_DISPLAY1 ((volatile u_long *) 0x12000080)
#define GS_DISPFB2 ((volatile u_long *) 0x12000090)
#define GS_DISPLAY2 ((volatile u_long *) 0x120000A0)
#define GS_EXTDATA ((volatile u_long *) 0x120000C0)
#define GS_BGCOLOR ((volatile u_long *) 0x120000E0)
#define GS_CSR ((volatile u_long *) 0x12001000)
#define SCRATCHPAD 0x70000000                              // 16 KB of fast memory
// The same place in memory past the data cache: what the program writes there, the DMA controller finds. The name is ours
#define UNCACHED(p) ((void *) (((UINT32) (p) & 0x0FFFFFFF) | 0x20000000))
// What the game writes into them. The names are ours
#define DMA_SPR 0x80000000                                 // MADR, TADR: an address in the scratchpad
#define DMA_FROM_MEMORY 0x001                              // CHCR
#define DMA_CHAIN 0x004
#define DMA_INTERLEAVE 0x008
#define DMA_TAGS 0x040                                     // sends the upper half of each DMA tag, too
#define DMA_START 0x100

// Sony: values that the functions take, with the names of its headers, from general knowledge
#define SCE_RDONLY 0x0001                                  // sceOpen, sceMcOpen
#define SCE_WRONLY 0x0002
#define SCE_RDWR 0x0003
#define SCE_CREAT 0x0200
#define SCE_SEEK_SET 0                                     // sceLseek
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2
#define WRITEBACK_DCACHE 0                                 // FlushCache
#define SCE_DMA_VIF0 0                                     // sceDmaGetChan
#define SCE_DMA_VIF1 1
#define SCE_DMA_GIF 2
#define SCE_DMA_fromSPR 8
#define SCE_DMA_toSPR 9
#define SCE_GS_NOINTERLACE 0                               // sceGsResetGraph
#define SCE_GS_INTERLACE 1
#define SCE_GS_NTSC 2
#define SCE_GS_PAL 3
#define SCE_GS_ZGEQUAL 2                                   // sceGsSetDefDBuff: ztest
#define SCE_GS_ZGREATER 3
#define SCE_GS_NOCLEAR 0                                   // ... and clear
#define SCE_GS_CLEAR 1
#define SCE_GS_FIELD 0
#define SCE_GS_FRAME 1
#define SCE_GS_PSMCT32 0                                   // how the GS stores pixels
#define SCE_GS_PSMCT24 1
#define SCE_GS_PSMCT16 2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMT8 19                                    // a number for each pixel, of a colour in a table
#define SCE_GS_PSMT4 20
#define SCE_GS_PSMT8H 27
#define SCE_GS_PSMT4HL 36
#define SCE_GS_PSMT4HH 44
#define SCE_GS_PSMZ32 48                                   // and depths
#define SCE_GS_PSMZ24 49
#define SCE_GS_PSMZ16 50
#define SCE_GS_PSMZ16S 58
#define sceMcExecIdle (-1)                                 // what sceMcSync returns: nothing was asked for
#define sceMcExecRun 0
#define sceMcExecFinish 1
#define sceMcFuncNoOpen 2                                  // what it gives as the command
#define sceMcFuncNoClose 3
#define sceMcFuncNoRead 5
#define sceMcFuncNoWrite 6
#define sceMcFuncNoMkdir 11
#define sceMcResNoFormat (-2)                              // sceMcSync's result: the card isn't formatted
#define sceMcResNoEntry (-4)                               // there is no such file
#define SCE_PADL2 0x0001                                   // the buttons of the controller, as in SYSTEM_DATA.PadTrig
#define SCE_PADR2 0x0002
#define SCE_PADL1 0x0004
#define SCE_PADR1 0x0008
#define SCE_PADRup 0x0010                                  // the triangle
#define SCE_PADRright 0x0020                               // the circle
#define SCE_PADRdown 0x0040                                // the cross
#define SCE_PADRleft 0x0080                                // the square
#define SCE_PADselect 0x0100
#define SCE_PADstart 0x0800
#define SCE_PADLup 0x1000
#define SCE_PADLright 0x2000
#define SCE_PADLdown 0x4000
#define SCE_PADLleft 0x8000
#define scePadStateDiscon 0                                // scePadGetState
#define scePadStateFindCTP1 2
#define scePadStateExecCmd 5
#define scePadStateStable 6
#define scePadReqStateComplete 0                           // scePadGetReqState
#define scePadReqStateFaild 1                              // Sony's spelling
#define InfoModeCurID 1                                    // scePadInfoMode
#define InfoModeCurExID 2
#define InfoModeIdTable 4

// Sony: graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
sceGsGParam *sceGsGetGParam(void);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSyncV(int mode);
int VSync(void);
int VSync2(void);                                          // the same, and it returns what CSR had then
int *sceGsSyncVCallback(int (*func)(int));
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
int sceDmaPutEnv(sceDmaEnv *env);
sceDmaEnv *sceDmaGetEnv(sceDmaEnv *env);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDevVif0Reset(void);
void sceDevVu0Reset(void);
int sceDevVif1GetFifo(u_long128 *addr, int n);
void sceVif1PkInit(sceVif1Packet *packet, u_long128 *base);
void sceVif1PkReset(sceVif1Packet *packet);
u_int *sceVif1PkTerminate(sceVif1Packet *packet);
void sceVif1PkCnt(sceVif1Packet *packet, u_int opt);
void sceVif1PkEnd(sceVif1Packet *packet, u_int opt);
void sceVif1PkOpenDirectCode(sceVif1Packet *packet, int stall);
void sceVif1PkCloseDirectCode(sceVif1Packet *packet);
void sceVif1PkOpenGifTag(sceVif1Packet *packet, u_long128 tag);
void sceVif1PkCloseGifTag(sceVif1Packet *packet);
void sceVif1PkAddGsData(sceVif1Packet *packet, u_long data);

// Sony: the picture decoder
void sceIpuInit(void);
void sceIpuStopDMA(sceIpuDmaEnv *env);
int sceIpuSync(int mode, unsigned short timeout);

// Sony: memory card, controllers, clock
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcRename(int port, int slot, const char *name, const char *to);
int scePadEnd(void);
int scePadInfoAct(int port, int slot, int actno, int term);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
void sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc);

#endif
