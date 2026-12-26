// library.h -- what the game uses of other people's libraries, and our own macros
//
// Written by hand. Sony's functions have no recorded prototypes, and no header of theirs was at hand. Theirs are written from general knowledge of the
// libraries, with the types of types.h; most were taken over from the project of XGRA. The calls confirm how many parameters there are and which are
// floats, nothing more. Add a function here when a new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

#ifndef NULL
#define NULL 0
#endif
#define false 0                                      // bool is an int here, and no record has names for its two values
#define true 1

// Macros with names of ours, for expressions that repeat a value, which nobody types twice. They come from the project of XGRA
// (NOTES.md, "Accepted forms").
// MIN and MAX compare with < or <= where the original does: see docs/idioms.md.
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define MAXF(a, b) ({ float __result; float __a = (a); float __b = (b); asm("max.s %0, %1, %2" : "=f" (__result) : "f" (__a), "f" (__b)); __result; })
#define MINF(a, b) ({ float __result; float __a = (a); float __b = (b); asm("min.s %0, %1, %2" : "=f" (__result) : "f" (__a), "f" (__b)); __result; })
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define PI 3.1415927f
#define DEG2RAD(x) ((x) * PI / 180.0f)
#define ONE_DEGREE (PI * (1.0f / 180.0f))            // with -ffast-math the same as DEG2RAD(1.0f)
#define RADIANS_PER_DEGREE 0.017453292f              // some files multiply by this, one bit less than the two above
#define RAD2DEG(x) ((x) * 180.0f / PI)
// Something of the original's that this version leaves out. Its name and its text are lost and this name is ours, but the compiler moved no
// instruction across the place, which an empty loop explains. config/accepted.csv lists the places, and `rules` checks that the code differs without it.
#define LOST_MACRO() do { } while (0)
// The game's float.h isn't at hand. The compiler keeps the largest float among the file's short data and loads it from there
#define FLT_MAX 3.402823466e+38f
#define FLT_MIN 1.175494351e-38f
#define FLT_EPSILON 1.192092896e-07f

// C library
int printf(const char *format, ...);
int sprintf(char *str, const char *format, ...);
// stdarg.h of the compiler (va-mips.h, for the EABI)
#define va_start(ap, last) \
    ((ap) = ((va_list) __builtin_next_arg(last) \
            - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))
#define va_end(ap) ((void) 0)

int vsprintf(char *str, const char *format, va_list ap);
void *alloca(size_t size);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int memcmp(const void *a, const void *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strncat(char *dst, const char *src, size_t n);
char *strtok(char *s, const char *delim);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
char *index(const char *s, int c);
char *strstr(const char *searchee, const char *lookfor);
char *strupr(char *a);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
int strcasecmp(const char *s1, const char *s2);
size_t strlen(const char *s);
int atoi(const char *s);
int abs(int x);
void exit(int status);
int rand(void);
void srand(unsigned int seed);
void *malloc(size_t nbytes);
void free(void *aptr);
void *memalign(size_t align, size_t nbytes);
void qsort(void *a, size_t n, size_t es, int (*cmp)());
double sqrt(double x);
float acosf(float x);
float asinf(float x);
float atanf(float x);
float atan2f(float y, float x);
float ceilf(float x);
float powf(float x, float y);
float cosf(float x);
double fabs(double x);
float fabsf(float x);
float floorf(float x);
float sinf(float x);
float fmodf(float x, float y);
float sqrtf(float x);
float tanf(float x);

// newlib's ctype.h, as far as the game uses it
extern const char _ctype_[];
#define _U 1
#define _L 2
#define islower(c) ((char) ((_ctype_ + 1)[(unsigned) (c)] & _L))
#define isupper(c) ((_ctype_ + 1)[(unsigned) (c)] & _U)
#define toupper(c) ({ int __x = (c); __x + (islower(__x) ? 'A' - 'a' : 0); })
#define tolower(c) ({ int __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })

// zlib, which isn't part of this project
int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen);

// Sony: kernel, files, serial interface to the I/O processor
void FlushCache(int operation);
void scePrintf(const char *format, ...);
void LoadExecPS2(const char *filename, int num_args, char **args);
extern u32 _end;                                           // the linker puts it behind the program's last variable
int SetAlarm(unsigned short time, void (*handler)(int, unsigned short, void *), void *arg);
int iSetAlarm(unsigned short time, void (*handler)(int, unsigned short, void *), void *arg);
#define INTC_VIF1 5
#define INTC_TIM0 9
int AddIntcHandler(int cause, int (*handler)(int), int next);
int AddIntcHandler2(int cause, int (*handler)(int, void *, void *), int next, void *arg);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int thread);
int StartThread(int thread, void *arg);
int TerminateThread(int thread);
int GetThreadId(void);
extern void *_gp;    // the linker's: only its address means something, the middle of the small data. A thread starts with it in $gp
int ChangeThreadPriority(int thread, int priority);
int RotateThreadReadyQueue(int priority);
int CreateSema(struct SemaParam *param);
int DeleteSema(int sema);
int SignalSema(int sema);
int WaitSema(int sema);
void SyncDCache(void *start, void *end);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceLseek(int fd, int offset, int whence);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize,
        sceSifEndFunc end, void *end_param);
void sceSifSetRpcQueue(sceSifQueueData *queue, int thread);
void sceSifRegisterRpc(sceSifServeData *server, unsigned int id, sceSifRpcFunc func, void *buf, sceSifRpcFunc cfunc, void *cbuf, sceSifQueueData *queue);
void sceSifRpcLoop(sceSifQueueData *queue);
int sceSifCheckStatRpc(sceSifRpcData *cd);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadModule(const char *name, int args, const char *argp);

// Sony: disc
#define SCECdCD 1
#define SCECdDVD 2
#define SCECdPS2CD 0x12
#define SCECdPS2DVD 0x14
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdGetDiskType(void);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdDiskReady(int mode);
int sceCdGetError(void);
void *sceCdCallback(void (*func)(int));
int sceCdInitEeCB(int priority, void *stack, int stack_size);
int sceCdStInit(unsigned int bufmax, unsigned int bankmax, unsigned int iop_bufaddr);
int sceCdStStart(unsigned int lbn, sceCdRMode *mode);
int sceCdStRead(unsigned int sectors, unsigned int *buf, unsigned int mode, unsigned int *err);
int sceCdStStop(void);

// Sony: the EE's registers, with the names of its eeregs.h. The records have the types of eestruct.h, which goes with it
// eestruct.h of Sony's library
// the numbers of the GS's registers, which follow the value of each in a packet
#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_UV 0x03
#define SCE_GS_XYZF2 0x04
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_TEX1_1 0x14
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
#define SCE_GS_DIMX 0x44
#define SCE_GS_DTHE 0x45
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_1 0x47
#define SCE_GS_PABE_1 0x49
#define SCE_GS_FRAME_1 0x4C
#define SCE_GS_ZBUF_1 0x4E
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
#define SCE_GIF_PACKED_AD 0x0E                             // a register's value and its number
#define SCE_VIF1_SET_NOP(irq) ((u_int) (irq) << 31)
#define SCE_VIF1_SET_MSKPATH3(msk, irq) ((u_int) (msk) | ((u_int) 0x06 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_FLUSHA(irq) (((u_int) 0x13 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_DIRECT(count, irq) ((u_int) (count) | ((u_int) 0x50 << 24) | ((u_int) (irq) << 31))

#define T0_COUNT ((volatile u32 *) 0x10000000)
#define T0_MODE ((volatile u32 *) 0x10000010)
#define T0_COMP ((volatile u32 *) 0x10000020)
#define IPU_CMD ((volatile u32 *) 0x10002000)              // image processing unit
#define IPU_CTRL ((volatile u32 *) 0x10002010)
#define IPU_BP ((volatile u32 *) 0x10002020)
#define GIF_MODE ((volatile u32 *) 0x10003010)
#define VIF1_FBRST ((volatile u32 *) 0x10003C10)
#define VIF1_STAT ((volatile u32 *) 0x10003C00)
#define VIF1_FIFO ((volatile u_long128 *) 0x10005000)
#define VIF1_ERR ((volatile u32 *) 0x10003C20)
#define D0_CHCR ((volatile u32 *) 0x10008000)              // DMA channel 0, to vector unit 0
#define D0_QWC ((volatile u32 *) 0x10008020)
#define D0_TADR ((volatile u32 *) 0x10008030)
#define D1_CHCR ((volatile u32 *) 0x10009000)              // channel 1, to vector unit 1
#define D1_MADR ((volatile u32 *) 0x10009010)
#define D1_QWC ((volatile u32 *) 0x10009020)
#define D1_TADR ((volatile u32 *) 0x10009030)
#define D2_CHCR ((volatile u32 *) 0x1000A000)              // channel 2, to the graphics interface
#define D2_QWC ((volatile u32 *) 0x1000A020)
#define D2_TADR ((volatile u32 *) 0x1000A030)
#define D3_CHCR ((volatile u32 *) 0x1000B000)              // channel 3, from the image processing unit
#define D3_MADR ((volatile u32 *) 0x1000B010)
#define D3_QWC ((volatile u32 *) 0x1000B020)
#define D4_CHCR ((volatile u32 *) 0x1000B400)              // channel 4, to the image processing unit
#define D4_MADR ((volatile u32 *) 0x1000B410)
#define D4_QWC ((volatile u32 *) 0x1000B420)
#define D4_TADR ((volatile u32 *) 0x1000B430)
#define D_CTRL ((volatile u32 *) 0x1000E000)
#define D_STAT ((volatile u32 *) 0x1000E010)
#define D_ENABLER ((volatile u32 *) 0x1000F520)            // which DMA channels are held, to read
#define D_ENABLEW ((volatile u32 *) 0x1000F590)            // the same, to write
#define GS_PMODE ((volatile u_long *) 0x12000000)          // which of the GS's two pictures are shown
#define GS_BGCOLOR ((volatile u_long *) 0x120000E0)        // the colour behind them
#define GS_CSR ((volatile u_long *) 0x12001000)            // the GS's status: bit 13 says which field is shown
#define GS_BUSDIR ((volatile u_long *) 0x12001040)         // 1: the GS sends to main memory

// Sony: values that the functions below take, with the names of its headers. No header of Sony's was at hand: the names are from general knowledge
#define SCE_RDONLY 0x0001                                  // sceOpen, sceMcOpen
#define SCE_WRONLY 0x0002
#define SCE_RDWR 0x0003
#define SCE_CREAT 0x0200
#define SCE_TRUNC 0x0400
#define SCE_SEEK_SET 0                                     // sceLseek
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2
#define SCECdINIT 0                                        // sceCdInit
#define SCECdSpinNom 1                                     // sceCdRMode.spindlctrl
#define SCECdSecS2048 0                                    // sceCdRMode.datapattern: only the 2048 bytes of data of each sector
#define STMBLK 1                                           // sceCdStRead: wait for the data
#define WRITEBACK_DCACHE 0                                 // FlushCache
#define INTC_VBLANK_S 2                                    // AddIntcHandler: the start of the vertical blank
#define DMAC_GIF 2                                         // AddDmacHandler
#define DMAC_FROM_IPU 3
#define SCE_DMA_GIF 2                                      // sceDmaGetChan
#define SCE_GS_NOINTERLACE 0                               // sceGsResetGraph
#define SCE_GS_INTERLACE 1
#define SCE_GS_NTSC 2
#define SCE_GS_PAL 3
#define SCE_GS_FIELD 0
#define SCE_GS_FRAME 1
#define SCE_GS_CLEAR 1                                     // sceGsSetDefDBuff
#define SCE_GS_PSMCT32 0                                   // how the GS stores pixels
#define SCE_GS_PSMCT24 1
#define SCE_GS_PSMCT16 2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMT8 19                                    // a number for each pixel, of a colour in a table
#define SCE_GS_PSMT4 20
#define SCE_GS_PSMZ32 48                                   // and depths
#define SCE_GS_PSMZ24 49
#define SCE_GS_PSMZ16 50
#define SCE_GS_PSMZ16S 58
#define rSdInit 0x8000                                     // sceSdRemote: which function of libsd it calls
#define rSdSetParam 0x8010
#define rSdSetSwitch 0x8030
#define rSdGetSwitch 0x8040
#define rSdSetAddr 0x8050
#define rSdGetAddr 0x8060
#define rSdSetCoreAttr 0x8070
#define rSdProcBatch 0x80B0
#define rSdVoiceTrans 0x80D0
#define rSdBlockTrans 0x80E0
#define rSdVoiceTransStatus 0x80F0
#define rSdBlockTransStatus 0x8100
#define rSdSetEffectAttr 0x8130
#define rSdClearEffectWorkArea 0x8150
#define SD_TRANS_MODE_WRITE 0                              // rSdVoiceTrans and rSdBlockTrans
#define SD_TRANS_MODE_STOP 2
#define SD_TRANS_MODE_WRITE_FROM 3
#define SD_BLOCK_LOOP 0x10
#define SD_CORE_0 0                                        // which core of the sound processor; added to the registers
#define SD_CORE_1 1
#define SD_VP_VOLL 0                                       // rSdSetParam: volume left and right, and pitch of a voice
#define SD_VP_VOLR 0x100
#define SD_VP_PITCH 0x200
#define SD_VP_ADSR2 0x400                                  // how a voice falls silent when it ends
#define SD_P_MVOLL 0x980                                   // the volume of all, left and right
#define SD_P_MVOLR 0xA80
#define SD_P_EVOLL 0xB80                                   // that of the reverb
#define SD_P_EVOLR 0xC80
#define SD_P_BVOLL 0xF80                                   // and of the sound that rSdBlockTrans plays
#define SD_P_BVOLR 0x1080
#define SD_S_KON 0x1500                                    // rSdSetSwitch, a bit for each voice: start it
#define SD_S_KOFF 0x1600                                   // let it end
#define SD_S_ENDX 0x1700                                   // rSdGetSwitch: has it come to its end?
#define SD_S_VMIXEL 0x1900                                 // it goes into the reverb
#define SD_S_VMIXER 0x1B00
#define SD_A_EEA 0x1D00                                    // rSdSetAddr: the end of the reverb's memory
#define SD_VA_SSA 0x2040                                   // where a voice starts
#define SD_VA_LSAX 0x2140                                  // where its loop starts
#define SD_VA_NAX 0x2240                                   // where it is
#define SD_C_EFFECT_ENABLE 2                               // rSdSetCoreAttr
#define SD_C_SPDIF_MODE 10
#define SD_SPDIF_MEDIA_DVD 0x800
#define SD_BATCH_SETPARAM 1                                // sceSdBatch.func
#define SD_BATCH_SETSWITCH 2
#define SD_BATCH_SETADDR 3
#define SD_BATCH_EERETURN 7
#define SD_BATCH_GETADDR 0x13
#define scePadReqStateComplete 0                           // scePadGetReqState
#define scePadReqStateFaild 1                              // Sony's spelling
#define scePadStateDiscon 0                                // scePadGetState
#define scePadStateFindCTP1 2
#define scePadStateExecCmd 5
#define scePadStateStable 6
#define InfoModeCurID 1                                    // scePadInfoMode
#define InfoModeCurExID 2
#define InfoModeIdTable 4
#define sceMcIniSucceed 0                                  // sceMcInit
#define sceMcIniErrKernel (-101)
#define sceMcResSucceed 0                                  // sceMcSync's result of sceMcGetInfo
#define sceMcResChangedCard (-1)
#define sceMcResNoFormat (-2)
#define sceMcTypePS1 1                                     // sceMcGetInfo
#define sceMcTypePS2 2
#define sceMcTypePDA 3

// Interrupts off and on again. The records have the block of the first one, with its variable stat, on the line that uses it; the names are ours.
// The nop is a statement of its own: without it the compiler finds the loop too short and adds one behind the test
#define DISABLE_INTERRUPTS() \
    { \
        u_int stat; \
        do { \
            __asm__ __volatile__("di"); \
            __asm__ __volatile__("sync.p"); \
            __asm__ __volatile__("mfc0 %0, $12" : "=r"(stat)); \
            __asm__ __volatile__("nop"); \
        } while (stat & 0x10000); \
    }
#define ENABLE_INTERRUPTS() __asm__ __volatile__("ei")
// The instruction that waits until all stores are done. C can't give it; the macro's name is ours
#define SYNC() __asm__ __volatile__("sync.l")
// Sony's macro for the end of an interrupt handler (eekernel.h), and the processor's cycle counter; that macro's name is ours
#define ExitHandler() __asm__ __volatile__("sync.l; ei")
#define GET_CYCLE_COUNT(count) __asm__ __volatile__("mfc0 %0, $9" : "=r"(count))
// The state of the floating point unit: which errors have happened, among others. The names are ours
#define GET_FPU_STATE(state) __asm__ __volatile__("cfc1 %0, $31" : "=r"(state))
#define SET_FPU_STATE(state) __asm__ __volatile__("ctc1 %0, $31" : : "r"(state))

// Sony: graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSyncV(int mode);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefClear(sceGsClear *cp, short ztest, short x, short y, short w, short h, unsigned char r, unsigned char g,
        unsigned char b, unsigned char a, unsigned int z);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h);
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr);
u_long sceGsPutIMR(u_long imr);
u_long sceGsGetIMR(void);
int sceDevVif0Reset(void);
int sceDevVif1Reset(void);
int sceDevVu0Reset(void);
int sceDevVu1Reset(void);
void sceVif1PkInit(sceVif1Packet *packet, u_long128 *base);
void sceVif1PkReset(sceVif1Packet *packet);
void sceVif1PkTerminate(sceVif1Packet *packet);
void sceVif1PkAddCode(sceVif1Packet *packet, unsigned int code);
void sceVif1PkAddUpkData64(sceVif1Packet *packet, u_long data);
void sceVif1PkAddGsData(sceVif1Packet *packet, u_long data);
void sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short centerx, short centery, short halfoff);
void sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsPutDrawEnv(sceGifTag *giftag);
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sceGsDBuff *db, int id);
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
void sceGifPkAddGsData(sceGifPacket *packet, unsigned long data);
void sceGifPkAddGsAD(sceGifPacket *packet, unsigned int addr, unsigned long data);
void sceGifPkOpenGifTag(sceGifPacket *packet, u_long128 giftag);
void sceGifPkCloseGifTag(sceGifPacket *packet);
void sceGifPkCnt(sceGifPacket *packet, unsigned int opt1, unsigned int opt2, unsigned int flag);
void sceGifPkEnd(sceGifPacket *packet, unsigned int opt1, unsigned int opt2, unsigned int flag);
void sceGifPkRef(sceGifPacket *packet, void *addr, unsigned int size, unsigned int opt1, unsigned int opt2, unsigned int flag);
u_long *sceGifPkReserve(sceGifPacket *packet, unsigned int count);

// Sony: vector unit 0
void sceVu0UnitMatrix(sceVu0FMATRIX m);
void sceVu0CopyMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1);
void sceVu0MulMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FMATRIX m2);
void sceVu0InversMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1);
void sceVu0ApplyMatrix(sceVu0FVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1);
void sceVu0FTOI4Vector(sceVu0IVECTOR v0, sceVu0FVECTOR v1);
void sceVu0RotMatrixX(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rx);
void sceVu0RotMatrixY(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float ry);

// Sony: memory card
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcDelete(int port, int slot, const char *name);
int sceMcRename(int port, int slot, const char *from, const char *to);
int sceMcFormat(int port, int slot);
int sceMcUnformat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);

// Sony: films
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegDemuxPss(sceMpeg *mp, u_char *pss, int size);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *base, int bsize);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
void sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb);
void sceIpuInit(void);
int sceIpuSync(int mode, unsigned short timeout);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);

// Sony: controllers, sound
int scePadInit(int mode);
int scePadEnd(void);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadInfoAct(int port, int slot, int actno, int term);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int scePadExitPressMode(int port, int slot);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int sceSdRemote(int mode, ...);
int sceSdTransToIOP(void *from, unsigned int to, unsigned int size, int wait);
int sceSdRemoteInit(void);

// Sony: the console's settings (libscf)
int sceScfGetLanguage(void);
int sceScfGetAspect(void);
int sceScfGetSpdif(void);
int sceScfGetDateNotation(void);
int sceScfGetTimeNotation(void);
int sceScfGetSummerTime(void);
int sceScfSetT10kConfig(sceScfT10kConfig *config);

// ---------------------------------------------------------------- the vector units' programs, and the memory that is sent to them. Their code is no C and is left out

// where two of the programs can be entered to pass on registers of the GS, as addresses of vector unit 1's memory
extern u32 gRdrUpdateDirect[];
extern u32 gEnvRdrUpdateDirect[];

extern u32 gTRdr_EnvDummyGIF[];
extern u32 EnvRdr_VUShapeProg[];
extern u32 gRdr_ShapeData[];
extern u32 gRdr_GifTex[];
extern u32 gRdr_ShapeBase[];
extern u32 gRdr_TexReg[];
extern u32 gRdr_GifTexAlpha[];
extern u32 gRdr_TexRegAlpha[];
extern u32 gRdr_CameraData[];
extern u32 gRdr_CameraVectInShp[];
extern u32 gRdr_CameraPosInShp[];
extern u32 gRdr_ScreenVect[];
extern u32 gRdr_DvalVect[];
extern u32 gRdr_ShapeMatWithCamPos[];
extern u32 gRdr_CameraMatTransp[];
extern u32 gRdr_GifTVert[];
extern u32 gRdr_TVertData[];
extern u32 gRdr_EndGifTag[];
extern u32 gRdr_InputClipVerts[];
extern u32 gRdr_OutputClipVerts[];
extern u32 gRdr_RetAddr[];
extern u32 gRdr_StoreVerts[];
extern u32 Rdr_ShapeExec[];
extern u32 Rdr_VUShapeProg[];
// EnvRdr_VUShapeProg, the program for reflections, has nine tables of the same names (0x001CB820 and up). The code has the addresses of these
extern u32 gTRdr_ShapeData[];
extern u32 gTRdr_ShapeToWorld[];
extern u32 gTRdr_PassInfo[];
extern u32 gTRdr_Tint[];
extern u32 gTRdr_CameraVectInShp[];
extern u32 gTRdr_CameraPosInShp[];
extern u32 gTRdr_ScreenVect[];
extern u32 gTRdr_DvalVect[];
extern u32 gTRdr_ShapeMatWithCamPos[];
extern u32 gTRdr_DummyGIF[];
extern u32 TRdr_ShapeExec[];
extern u32 TRdr_VUShapeProg[];
extern u32 gSRdr_ShapeData[];
extern u32 gSRdr_GifTex[];
extern u32 gSRdr_ShapeBase[];
extern u32 gSRdr_TexReg[];
extern u32 gSRdr_ShapeToWorld[];
extern u32 gSRdr_PassInfo[];
extern u32 gSRdr_Tint[];
extern u32 gSRdr_CameraData[];
extern u32 gSRdr_CameraVectInShp[];
extern u32 gSRdr_CameraPosInShp[];
extern u32 gSRdr_ScreenVect[];
extern u32 gSRdr_DvalVect[];
extern u32 gSRdr_ShapeMatWithCamPos[];
extern u32 gSRdr_GifTVert[];
extern u32 gSRdr_TVertData[];
extern u32 gSRdr_EndGifTag[];
extern u32 gSRdr_InputClipVerts[];
extern u32 gSRdr_OutputClipVerts[];
extern u32 gSRdr_RetAddr[];
extern u32 gSRdr_StoreVerts[];
extern u32 gSRdr_DummyGIF[];
extern u32 SRdr_ShapeExec[];
extern u32 gSRdr_EndShapeData[];
extern u32 SRdr_VUShapeProg[];
extern u32 gTERdr_ShapeData[];
extern u32 gTERdr_GifTex[];
extern u32 gTERdr_ShapeBase[];
extern u32 gTERdr_TexReg[];
extern u32 gTERdr_Tint[];
extern u32 gTERdr_CameraData[];
extern u32 gTERdr_CameraVectInShp[];
extern u32 gTERdr_CameraPosInShp[];
extern u32 gTERdr_ScreenVect[];
extern u32 gTERdr_DvalVect[];
extern u32 gTERdr_ShapeMatWithCamPos[];
extern u32 gTERdr_LightVecPosAndColor[];
extern u32 gTERdr_GifTVert[];
extern u32 gTERdr_TVertData[];
extern u32 gTERdr_EndGifTag[];
extern u32 gTERdr_InputClipVerts[];
extern u32 gTERdr_OutputClipVerts[];
extern u32 gTERdr_RetAddr[];
extern u32 gTERdr_StoreVerts[];
extern u32 gTERdr_DummyGIF[];
extern u32 TERdr_ShapeExec[];
extern u32 gTERdr_EndShapeData[];
extern u32 TERdr_VUShapeProg[];
extern u32 gPipe_StaticData[];
extern u32 gPipe_Base[];
extern u32 gPipe_GifSpace[];
extern u32 gPipe_GifData[];
extern u32 gPipe_ShapeToWorld[];
extern u32 gPipe_PassInfo[];
extern u32 gPipe_Tint[];
extern u32 gPipe_CameraData[];
extern u32 gPipe_CameraVectInShp[];
extern u32 gPipe_CameraPosInShp[];
extern u32 gPipe_ScreenVect[];
extern u32 gPipe_DvalVect[];
extern u32 gPipe_ShapeMatWithCamPos[];
extern u32 gPipe_TVert[];
extern u32 gPipe_DummyGIF[];
extern u32 gSpriteGIF[];
extern u32 SpriteVU0[];
extern u32 SpriteRGBA[];
extern u32 SpriteXYZ0[];
extern u32 SpriteVU1[];
extern u32 SpriteXYZ1[];
extern u32 SpriteVU2[];
extern u32 SpriteXYZ2[];
extern u32 SpriteVU3[];
extern u32 SpriteXYZ3[];
extern u32 gPipe_EndShapeData[];
extern u32 gPipe_VUProg[];
extern u32 gXVU_PathCode[];
// the programs in gXVU_PathCode, as addresses in the memory of vector unit 1
extern u32 gXVUPath_Trans[];
extern u32 gXVUPath_Trans_Clip[];
extern u32 gXVUPath_Trans_Clip2[];
extern u32 gXVUPath_Trans_Clip_No_Fudge[];
extern u32 gXVUPath_Trans_Clip_Offset[];
extern u32 gXVUPath_Trans_Clip_BF[];
extern u32 gXVUPath_Trans_Clip_Light[];
extern u32 gXVUPath_Trans_Clip_EnvMap_Fast[];
extern u32 gXVUPath_Trans_Clip_EnvMap_Spherical[];

#endif
