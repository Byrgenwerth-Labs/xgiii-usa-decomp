#include "sifrpc.h"

static sceSifCmdResetData rdata __attribute__((aligned(64)));
enum {
    SIF_SUBADDR = 0x80000000, SIF_RPCINIT = 0x80000002, SIF_RESET = 0x80000003,
    SIF_SMFLAG = 4, IOP_ALIVE = 0x10000, IOP_INIT = 0x20000, IOP_READY = 0x40000,
    SIF_RESET_DMA = 0x44
};

/* Send a reset command directly by DMA and clear the old IOP state. */
int sceSifResetIop(const char *arg, int flag)
{
    sceSifDmaData dma;
    u_int dest;
    int i;
    sceSifStopDma();
    dest = sceSifGetReg(SIF_SUBADDR);
    rdata.flag = flag;
    for (i = 0; arg[i]; i++)
        rdata.arg[i] = arg[i];
    rdata.size = i;
    rdata.chdr.daddr = 0;
    rdata.chdr.dsize = 0;
    rdata.chdr.fcode = SIF_RESET;
    rdata.chdr.psize = sizeof(rdata);
    dma.data = (u_int)&rdata;
    dma.addr = dest;
    dma.size = sizeof(rdata);
    dma.mode = SIF_RESET_DMA;
    sceSifWriteBackDCache(&rdata, sizeof(rdata));
    if (sceSifSetDma(&dma, 1)) {
        sceSifSetReg(SIF_SMFLAG, IOP_ALIVE);
        sceSifSetReg(SIF_SMFLAG, IOP_INIT);
        sceSifSetReg(SIF_RPCINIT, 0);
        sceSifSetReg(SIF_SUBADDR, 0);
        return 1;
    }
    return 0;
}

/* Acknowledge the boot-complete flag and reinitialize the terminal. */
int sceSifSyncIop(void)
{
    if (sceSifGetReg(SIF_SMFLAG) & IOP_READY) {
        sceSifSetReg(SIF_SMFLAG, IOP_READY);
        sceTtyInit();
        return 1;
    }
    return 0;
}

#define ROM_LOADER "rom0:UDNL "

/* Build the ROM loader command and reset the IOP with the named image. */
int sceSifRebootIop(const char *image)
{
    char command[sizeof(rdata.arg)], *dst;
    const char *loader = ROM_LOADER;
    const char *end = image;
    while (*end)
        end++;
    if (end - image + sizeof(ROM_LOADER) > sizeof(command)) {
        printf("too long parameter '%s'\n", image);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    dst = command;
    while (*loader)
        *dst++ = *loader++;
    while (*image)
        *dst++ = *image++;
    *dst = 0;
    return sceSifResetIop(command, 0);
}
