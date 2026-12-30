#ifndef LIBSDR_H
#define LIBSDR_H
#include "ee.h"

/* Callback addresses passed in the sound RPC argument words. */
extern u_int _sce_sdr_gDMA0CB, _sce_sdr_gDMA1CB, _sce_sdr_gIRQCB;
extern u_int _sce_sdr_transIntr0Hdr, _sce_sdr_transIntr1Hdr, _sce_sdr_spu2IntrHdr;
extern u_int _sce_sdr_transIntr0Arg, _sce_sdr_transIntr1Arg, _sce_sdr_spu2IntrArg;

int sceSdRemoteInit(void);
int sceSdTransToIOP(void *src, void *dest, int size, int mode);
void sceSdCallBack(sceSifEndFunc end);
int sceSdRemote(int mode, ...);

#endif
