#ifndef LIBSDR_H
#define LIBSDR_H
#include "ee.h"

/* Sound handler types from the game's types.h. */
typedef int (*sceSdTransIntrHandler)();
typedef int (*sceSdSpu2IntrHandler)();

/* Our name for the 64-byte buffer. The IOP replaces the first word
   (reply address on entry) with the command result. */
typedef struct {
    int result;
    int args[15];
} SdRemoteBuf;

extern sceSdTransIntrHandler _sce_sdr_gDMA0CB, _sce_sdr_gDMA1CB;
extern sceSdSpu2IntrHandler _sce_sdr_gIRQCB;
extern sceSdTransIntrHandler _sce_sdr_transIntr0Hdr, _sce_sdr_transIntr1Hdr;
extern sceSdSpu2IntrHandler _sce_sdr_spu2IntrHdr;
extern void *_sce_sdr_transIntr0Arg, *_sce_sdr_transIntr1Arg, *_sce_sdr_spu2IntrArg;

int sceSdRemoteInit(void);
int sceSdTransToIOP(void *src, void *dest, int size, int mode);
void sceSdCallBack(sceSifEndFunc end);
int sceSdRemote(int mode, ...);

#endif
