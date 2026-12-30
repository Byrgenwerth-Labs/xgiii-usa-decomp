#include "libsdr.h"

static char __ps2_libinfo__[16] = "PsIIlibsdr  2100";

/* Command labels are our guesses from the RPC argument handling. */
enum {
    SD_DMA_CALLBACK = 0x8110, SD_IRQ_CALLBACK = 0x8120,
    SD_SEND_BLOCK = 0x8130, SD_RECV_BLOCK = 0x8140,
    SD_TRANS_HANDLER = 0x8160, SD_SPU2_HANDLER = 0x8170,
    SD_WAIT = 1, SD_ARGS = 6, SD_REPLY_SIZE = 16, SD_BIND_DELAY = 10000
};
#define SD_SERVER 0x80000701

sceSifEndFunc gEnd_func = 0;
sceSifClientData gCd = {{0}};
/* The ELF has a local stack at 0x4ae390 after transData and before
   sbuff. Its size is a guess from alignment. These calls never use it. */
static u_long128 stack[16];
static SdRemoteBuf sbuff DMA_ALIGN;

/* Wait for the IOP sound service to bind. */
int sceSdRemoteInit(void)
{
    int delay;

    sceSifInitRpc(0);
    do {
        if (sceSifBindRpc(&gCd, SD_SERVER, 0) < 0) {
            printf("error \n");
            for (;;) {
                /* Fatal bind failure. */
            }
        }
        for (delay = SD_BIND_DELAY; delay--;) {
            /* Give the IOP time to respond. */
        }
    } while (!gCd.serve);
    FlushCache(WRITEBACK_DCACHE);
    return 1;
}

/* Start a single SIF transfer and optionally wait for its completion. */
int sceSdTransToIOP(void *src, void *dest, int size, int mode)
{
    static sceSifDmaData transData;
    int id;

    transData.data = (u_int)src;
    transData.addr = (u_int)dest;
    transData.size = size;
    transData.mode = 0;
    id = sceSifSetDma(&transData, 1);
    if (mode == SD_WAIT) {
        while (sceSifDmaStat(id) >= 0) {
            /* Wait for DMA. */
        }
    }
    return id ? 0 : -1;
}

/* Install the asynchronous reply handler. */
void sceSdCallBack(sceSifEndFunc end)
{
    gEnd_func = end;
}

/* Pack the six argument words and select the RPC buffers for this command. */
int sceSdRemote(int mode, ...)
{
    va_list args;
    int command, i, result;
    int rpcMode;
    void *block;
    sceSifEndFunc end = 0;

    sbuff.result = (int)&sbuff;
    va_start(args, mode);
    command = va_arg(args, int);
    for (i = 0; i < SD_ARGS; i++) {
        sbuff.args[i] = va_arg(args, int);
    }
    va_end(args);
    rpcMode = 0;
    if (!mode) {
        rpcMode = SIF_RPC_NOWAIT;
        end = gEnd_func;
    }
    if (command == SD_DMA_CALLBACK) {
        if (!sbuff.args[0]) {
            _sce_sdr_gDMA0CB = (sceSdTransIntrHandler)sbuff.args[1];
        } else {
            _sce_sdr_gDMA1CB = (sceSdTransIntrHandler)sbuff.args[1];
        }
    } else if (command == SD_IRQ_CALLBACK) {
        _sce_sdr_gIRQCB = (sceSdSpu2IntrHandler)sbuff.args[0];
    } else if (command == SD_TRANS_HANDLER) {
        if (!sbuff.args[0]) {
            _sce_sdr_transIntr0Hdr = (sceSdTransIntrHandler)sbuff.args[1];
            _sce_sdr_transIntr0Arg = (void *)sbuff.args[2];
        } else {
            _sce_sdr_transIntr1Hdr = (sceSdTransIntrHandler)sbuff.args[1];
            _sce_sdr_transIntr1Arg = (void *)sbuff.args[2];
        }
    } else if (command == SD_SPU2_HANDLER) {
        _sce_sdr_spu2IntrHdr = (sceSdSpu2IntrHandler)sbuff.args[0];
        _sce_sdr_spu2IntrArg = (void *)sbuff.args[1];
    }

    if (command == SD_SEND_BLOCK) {
        sceSifCallRpc(&gCd, command | sbuff.args[0], rpcMode, (void *)sbuff.args[1],
                      sizeof(sbuff), 0, 0, end, (void *)sbuff.result);
        result = sbuff.result;
    } else if (command == SD_RECV_BLOCK) {
        block = (void *)sbuff.args[1];
        sceSifCallRpc(&gCd, command | sbuff.args[0], rpcMode, &sbuff,
                      sizeof(sbuff), block, sizeof(sbuff), end, block);
        /* The original returns without setting result on this path. */
    } else {
        sceSifCallRpc(&gCd, command, rpcMode, &sbuff, sizeof(sbuff),
                      &sbuff, SD_REPLY_SIZE, end, &sbuff);
        result = sbuff.result;
    }
    return result;
}
