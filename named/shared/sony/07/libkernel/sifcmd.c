#include "sifcmd.h"

static int _cmd_init_check = 0;
static u_char _pckt_buffer[SIF_RECV_BYTES] DMA_ALIGN;
static u_char _send_buffer[SIF_SEND_BYTES] DMA_ALIGN;
static sceSifCmdCSData _csdata;
static int sif0_handleid;
static SifCmdTable _data_table;
static sceSifCmdData _sys_buffer[SIF_COMMANDS];
static u_int soft_reg[SIF_REGS];

/* Install SIF0 command dispatch and exchange receive addresses with the IOP.
   Assembly disables interrupts and checks the EIE bit of COP0 Status. */
void sceSifInitCmd(void)
{
    int i;

    DI();
    if (!_cmd_init_check) {
        _cmd_init_check = 1;
        _data_table.packet = UNCACHED(_pckt_buffer);
        _data_table.send = UNCACHED(_send_buffer);
        _data_table.iop = 0;
        _data_table.sys = _sys_buffer;
        _data_table.sysSize = SIF_COMMANDS;
        _data_table.user = 0;
        _data_table.userSize = 0;
        _data_table.reg = soft_reg;
        for (i = 0; i < SIF_COMMANDS; i++) {
            _sys_buffer[i].func = 0;
            _sys_buffer[i].data = 0;
        }
        for (i = SIF_REGS - 1; i >= 0; i--) {
            soft_reg[i] = 0;
        }
        _sys_buffer[0].func = _change_addr;
        _sys_buffer[0].data = &_data_table;
        _sys_buffer[1].func = _set_sreg;
        _sys_buffer[1].data = &_data_table;
        EI();
        FlushCache(WRITEBACK_DCACHE);
        if (D_STAT & SIF0_IRQ) {
            D_STAT = SIF0_IRQ;
        }
        if (!(D5_CHCR & DMA_START)) {
            sceSifSetDChain();
        }
        sif0_handleid = AddDmacHandler(DMAC_SIF0, _sceSifCmdIntrHdlr, 0);
        EnableDmac(DMAC_SIF0);
        _data_table.iop = (void *)sceSifGetReg(SIF_CMDADDR);
        if (_data_table.iop) {
            _csdata.newaddr = _pckt_buffer;
            sceSifSendCmd(SIF_CHANGE_ADDR, &_csdata, sizeof(_csdata), 0, 0, 0);
        } else {
            while (!(sceSifGetReg(SIF_SMFLAG) & SIF_READY)) {
                /* Wait for the IOP receive buffer. */
            }
            _data_table.iop = (void *)sceSifGetReg(SIF_SMADDR);
            sceSifSetReg(SIF_CMDADDR, (u_int)_data_table.iop);
            sceSifSetReg(SIF_CMDTABLE, (u_int)&_data_table);
            _csdata.newaddr = _pckt_buffer;
            _csdata.chdr.opt = 0;
            sceSifSendCmd(SIF_INIT_CMD, &_csdata, sizeof(_csdata), 0, 0, 0);
        }
    } else {
        EI();
    }
}

/* Install a handler in the system or user command table. */
void sceSifAddCmdHandler(u_int command, sceSifCmdHandler handler, void *data)
{
    u_int index = command & ~SIF_SYSTEM;
    sceSifCmdData *entry;

    entry = (command & SIF_SYSTEM ? _data_table.sys : _data_table.user) + index;
    entry->func = handler;
    entry->data = data;
}

/* Disable dispatch for one command. */
void sceSifRemoveCmdHandler(u_int command)
{
    u_int index = command & ~SIF_SYSTEM;
    sceSifCmdData *entry;

    entry = (command & SIF_SYSTEM ? _data_table.sys : _data_table.user) + index;
    entry->func = 0;
}

/* Acknowledge the packet, restart DMA and call its handler on a local copy.
   Assembly enables interrupts and synchronizes on interrupt exit. */
int _sceSifCmdIntrHdlr(int channel)
{
    SifCmdPacket packet, *incoming;
    sceSifCmdData *entry;
    SifCmdTable *commands = &_data_table;
    int size, index, i;

    EI();
    incoming = commands->packet;
    size = incoming->hdr.psize;
    if (!size) {
        return 0;
    }
    incoming->hdr.psize = 0;
    size = (size + EE_QWORD - 1) / EE_QWORD;
    for (i = 0; i < size; i++) {
        packet.words[i] = incoming->words[i];
    }
    isceSifSetDChain();
    if (packet.hdr.fcode & SIF_SYSTEM) {
        index = packet.hdr.fcode & ~SIF_SYSTEM;
        if (index < commands->sysSize) {
            entry = &commands->sys[index];
            if (entry->func) {
                entry->func(&packet, entry->data);
            }
        }
    } else {
        index = packet.hdr.fcode;
        if (index < commands->userSize) {
            entry = &commands->user[index];
            if (entry->func) {
                entry->func(&packet, entry->data);
            }
        }
    }
    __asm__("sync.l\nei");
    return 0;
}

/* Assembly cache maintenance. Write back partial batches first, then eight
   64-byte lines at a time with a sync.l between hit writebacks. The original
   has a return inside the assembly followed by the C epilogue. */
void sceSifWriteBackDCache(const void *addr, int size)
{
    __asm__(
        ".set noreorder\n"
        "    lui $25, 0xffff\n"
        "    ori $25, $25, 0xffc0\n"
        "    blez %1, 4f\n"
        "    addu $10, %0, %1\n"
        "    and $8, %0, $25\n"
        "    addiu $10, $10, -1\n"
        "    and $9, $10, $25\n"
        "    subu $10, $9, $8\n"
        "    srl $11, $10, 6\n"
        "    addiu $11, $11, 1\n"
        "    andi $9, $11, 7\n"
        "    beqz $9, 2f\n"
        "    srl $10, $11, 3\n"
        "1:\n"
        "    sync.l\n"
        "    cache 0x18, 0($8)\n"
        "    sync.l\n"
        "    addiu $9, $9, -1\n"
        "    nop\n"
        "    bgtz $9, 1b\n"
        "    addiu $8, $8, 64\n"
        "2:\n"
        "    beqz $10, 4f\n"
        "3:\n"
        "    addiu $10, $10, -1\n"
        "    sync.l\n"
        "    cache 0x18, 0($8)\n"
        "    sync.l\n"
        "    cache 0x18, 64($8)\n"
        "    sync.l\n"
        "    cache 0x18, 128($8)\n"
        "    sync.l\n"
        "    cache 0x18, 192($8)\n"
        "    sync.l\n"
        "    cache 0x18, 256($8)\n"
        "    sync.l\n"
        "    cache 0x18, 320($8)\n"
        "    sync.l\n"
        "    cache 0x18, 384($8)\n"
        "    sync.l\n"
        "    cache 0x18, 448($8)\n"
        "    sync.l\n"
        "    bgtz $10, 3b\n"
        "    addiu $8, $8, 512\n"
        "4:\n"
        "    jr $31\n"
        "    nop\n"
        "    .set reorder\n"
        : : "r"(addr), "r"(size) : "$8", "$9", "$10", "$11", "$25", "memory");
}
