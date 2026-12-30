#ifndef SIFCMD_H
#define SIFCMD_H
#include "ee.h"

enum {
    SIF_COMMANDS = 32, SIF_REGS = 32, SIF_PACKET_QWORDS = 7,
    SIF_RECV_BYTES = 128, SIF_SEND_BYTES = 64,
    DMAC_SIF0 = 5, SIF0_IRQ = 1 << DMAC_SIF0, DMA_START = 0x100,
    SIF_SMADDR = 2, SIF_SMFLAG = 4, SIF_READY = 0x20000
};

/* Our packet view. The handler reserves seven quadwords for its copy. */
typedef union {
    sceSifCmdHdr hdr;
    u_long128 words[SIF_PACKET_QWORDS];
} SifCmdPacket;

/* Our name for the dispatch table, with fields inferred from handler use. */
typedef struct {
    SifCmdPacket *packet;
    void *send;
    void *iop;
    sceSifCmdData *sys;
    int sysSize;
    sceSifCmdData *user;
    int userSize;
    u_int *reg;
} SifCmdTable;

#define SIF_SYSTEM 0x80000000
#define SIF_CHANGE_ADDR SIF_SYSTEM
#define SIF_SET_SREG    (SIF_SYSTEM | 1)
#define SIF_INIT_CMD    (SIF_SYSTEM | 2)
#define SIF_CMDADDR     SIF_SYSTEM
#define SIF_CMDTABLE    (SIF_SYSTEM | 1)
#define D_STAT (*(u_int *)0x1000e010)
#define D5_CHCR (*(u_int *)0x1000c000)

void _change_addr(void *, void *);
void _set_sreg(void *, void *);
int _sceSifCmdIntrHdlr(int channel);
int AddDmacHandler(int channel, int (*handler)(), int next);
int EnableDmac(int channel);
void sceSifSetDChain(void);
void isceSifSetDChain(void);
u_int sceSifGetReg(u_int reg);
void sceSifSetReg(u_int reg, u_int value);
u_int sceSifSendCmd(u_int command, void *packet, int size, void *from, void *to, int length);

void sceSifInitCmd(void);
void sceSifAddCmdHandler(u_int command, sceSifCmdHandler handler, void *data);
void sceSifRemoveCmdHandler(u_int command);

#endif
