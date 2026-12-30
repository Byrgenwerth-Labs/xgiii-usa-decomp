#ifndef LIBCDVD_H
#define LIBCDVD_H
/* Public layouts from the game project (types.h, SLES_501.82). */
#include "sifrpc.h"
typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;
typedef struct {
    u_char stat;
    u_char second;
    u_char minute;
    u_char hour;
    u_char pad;
    u_char day;
    u_char month;
    u_char year;
} sceCdCLOCK;
/* Private request and reply types and field names are ours (guess). */
typedef struct {
    int result, version, driver, flags;
} CdInitReply;
typedef struct {
    u_int lbn, sectors;
    void *buf;
    u_int command;
    sceCdRMode mode;
} CdStreamRequest;

extern int CD_debug, Init_seq, c_cb_sem, sceCdCbfunc_num;
extern int scmd_semid, ncmd_semid, cb_semid;
extern sceCdRMode dum_mode;
void cmd_sem_init(void), PowerOffCB(void), cdvd_exit(void);
int scmd_prechk(int), ncmd_prechk(int);
int sceCdStream(u_int lbn, u_int sectors, void *buf, u_int command, sceCdRMode *mode);
int _sceCdRI(u_char *id, u_int *status);
int _sceCdRM(u_char *model, u_int *status);

/* Reconstructed entry points. Signatures without game declarations are guesses. */
int sceCdSync(int mode);
int sceCdSyncS(int mode);
int sceCdInit(int mode);
int sceCdDiskReady(int mode);
int sceCdBreak(void);
int sceCdGetDiskType(void);
int sceCdStatus(void);
int sceCdGetError(void);
int sceCdMmode(int media);
int sceCdChangeThreadPriority(int priority);
int sceCdReadClock(sceCdCLOCK *clock);
int sceCdTrayReq(int mode, u_int *counter);
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr);
int sceCdStStart(u_int lbn, sceCdRMode *mode);
int sceCdStSeekF(u_int lbn);
int sceCdStSeek(u_int lbn);
int sceCdStStop(void);
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err);
int sceCdStPause(void);
int sceCdStResume(void);
int sceCdStStat(void);
#endif
