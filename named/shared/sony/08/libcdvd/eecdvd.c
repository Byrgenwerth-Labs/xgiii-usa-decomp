#include "libcdvd.h"

static sceSifClientData cdrd, cdrc, cdit, cddr;
static int scmdrdata[264] __attribute__((aligned(64)));
static int ncmdrdata[128] __attribute__((aligned(64)));
static int _i_mode __attribute__((aligned(16)));
static int _dr_mode __attribute__((aligned(16)));
static int _mmode __attribute__((aligned(16)));
static int _prio __attribute__((aligned(16)));
static int TrayReq __attribute__((aligned(16)));
static CdStreamRequest _rs_data __attribute__((aligned(16)));
static int _icmd_bind = -1, _sf_bind = -1, _rd_bind = -1, _ncmd_bind = -1;
static int _scmd_bind = -1, _scmd_dr_bind = -1, _scmd_bk_bind = -1, _it_bind = -1;
static int stm_status = 0;
static int my_thid;

#define S_REPLY(i) (*(int *)UNCACHED(&scmdrdata[i]))
#define N_REPLY(i) (*(int *)UNCACHED(&ncmdrdata[i]))
enum {
    CD_INIT_SERVICE = 0x80000592, CD_READY_SERVICE = 0x8000059a,
    CD_VERSION_SKIP = 0xff, CD_VERSION_DEBUG = 0xfe, CD_MIN_MAJOR = 2,
    CD_INIT = 0, CD_NODISC = 1, CD_EXIT = 5, CD_NOT_READY = 6, CD_READY_EX = 8, CD_RETRY_DELAY = 0x100000,
    CD_CHECK_TYPE = 1, CD_CHECK_STATUS, CD_CHECK_ERROR, CD_CHECK_RI, CD_CHECK_RM,
    CD_CHECK_CLOCK = 15, CD_CHECK_TRAY = 26, CD_CHECK_BREAK = 30,
    CD_CLOCK = 1, CD_TYPE = 3, CD_ERROR, CD_TRAY, CD_RI, CD_STATUS = 12,
    CD_BREAK = 22, CD_RM = 26, CD_MMODE = 34, CD_PRIORITY = 35,
    CD_BREAK_CALLBACK = 8, CD_CHECK_STREAM = 15, CD_STREAM = 9, CD_STREAM_READ = 2,
    CD_SECTOR_SIZE = 2048, CD_POLL = 1,
    CD_STREAM_START = 1, CD_STREAM_STOP = 3, CD_STREAM_SEEK, CD_STREAM_INIT,
    CD_STREAM_STAT, CD_STREAM_PAUSE, CD_STREAM_RESUME, CD_STREAM_SEEKF
};

/* Wait for a normal command and its callback, or report whether either is busy. */
int sceCdSync(int mode)
{
    if (!mode) {
        if (CD_debug > 0)
            printf("N cmd wait\n");
        while (c_cb_sem || sceSifCheckStatRpc(&cdrd))
            ;
    } else if (c_cb_sem || sceSifCheckStatRpc(&cdrd)) {
        return 1;
    }
    return 0;
}

/* Poll or drain the synchronous command channel. */
int sceCdSyncS(int mode)
{
    if (!mode) {
        if (CD_debug > 0)
            printf("S cmd wait\n");
        while (sceSifCheckStatRpc(&cdrc))
            ;
        return 0;
    }
    return sceSifCheckStatRpc(&cdrc);
}

/* Bind the initialization service, check the IOP versions and set up callbacks. */
int sceCdInit(int mode)
{
    static int c_cnt = 0;
    int error, delay, result, version, driver, flags;
    CdInitReply *reply;
    if (sceCdSyncS(CD_POLL))
        return 0;
    sceSifInitRpc(0);
    my_thid = GetThreadId();
    Init_seq = 1;
    _icmd_bind = -1;
    _sf_bind = -1;
    _rd_bind = -1;
    _ncmd_bind = -1;
    _scmd_bind = -1;
    _scmd_dr_bind = -1;
    _scmd_bk_bind = -1;
    c_cnt++;
    _it_bind = -1;
    for (;;) {
        error = sceSifBindRpc(&cdit, CD_INIT_SERVICE, 0);
        if (error < 0) {
            if (CD_debug > 0)
                printf("Libcdvd bind err %d CD_Init %d\n", error, c_cnt);
            for (delay = CD_RETRY_DELAY; delay--; )
                ;
            continue;
        }
        if (cdit.serve) {
            reply = (CdInitReply *)scmdrdata;
            _i_mode = mode;
            _it_bind = 0;
            sceSifWriteBackDCache(&_i_mode, sizeof(_i_mode));
            if (sceSifCallRpc(&cdit, 0, 0, &_i_mode, sizeof(_i_mode),
                              reply, sizeof(*reply), NULL, NULL) < 0) {
                Init_seq = 0;
                return 0;
            }
        } else {
            for (delay = CD_RETRY_DELAY; delay--; )
                ;
            continue;
        }
        break;
    }
    version = *(int *)UNCACHED(&reply->version);
    driver = *(int *)UNCACHED(&reply->driver);
    flags = *(int *)UNCACHED(&reply->flags);
    result = 1;
    if (flags != CD_VERSION_SKIP) {
        if (flags == CD_VERSION_DEBUG)
            CD_debug = 1;
        else if (version / 256 < CD_MIN_MAJOR || driver / 256 < CD_MIN_MAJOR)
            result = 2;
    }
    Init_seq = 0;
    switch (mode) {
    case CD_EXIT:
        if (CD_debug > 0)
            printf("Libcdvd Exit\n");
        cdvd_exit();
        ncmd_semid = -1;
        scmd_semid = -1;
        cb_semid = -1;
        break;
    case CD_INIT:
    case CD_NODISC:
    default:
        cmd_sem_init();
        PowerOffCB();
    }
    return result;
}

/* Bind the drive-ready service on first use and return its status. */
int sceCdDiskReady(int mode)
{
    int delay, result;
    if (CD_debug > 0)
        printf("DiskReady 0\n");
    cmd_sem_init();
    result = PollSema(scmd_semid);
    if (scmd_semid != result)
        return CD_NOT_READY;
    if (sceCdSyncS(CD_POLL)) {
        SignalSema(scmd_semid);
        return mode != CD_READY_EX ? CD_NOT_READY : -1;
    }
    sceSifInitRpc(0);
    if (_scmd_dr_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cddr, CD_READY_SERVICE, 0) < 0) {
                if (CD_debug > 0)
                    printf("Libcdvd bind err CdDiskReady\n");
                for (delay = CD_RETRY_DELAY; delay--; )
                    ;
                continue;
            }
            if (cddr.serve) {
                _scmd_dr_bind = 0;
                break;
            }
            for (delay = CD_RETRY_DELAY; delay--; )
                ;
        }
    }
    _dr_mode = mode;
    sceSifWriteBackDCache(&_dr_mode, sizeof(_dr_mode));
    if (sceSifCallRpc(&cddr, 0, 0, &_dr_mode, sizeof(_dr_mode), scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return mode != CD_READY_EX ? CD_NOT_READY : -1;
    }
    if (CD_debug > 0)
        printf("DiskReady ended\n");
    SignalSema(scmd_semid);
    return S_REPLY(0);
}

/* Request cancellation of the current command. */
int sceCdBreak(void)
{
    if (!scmd_prechk(CD_CHECK_BREAK))
        return 0;
    sceCdCbfunc_num = CD_BREAK_CALLBACK;
    if (sceSifCallRpc(&cdrc, CD_BREAK, 0, NULL, 0, scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        sceCdCbfunc_num = 0;
        return 0;
    }
    sceCdCbfunc_num = 0;
    SignalSema(scmd_semid);
    return S_REPLY(0);
}

/* Read the media type. */
int sceCdGetDiskType(void)
{
    if (!scmd_prechk(CD_CHECK_TYPE))
        return 0;
    if (sceSifCallRpc(&cdrc, CD_TYPE, 0, NULL, 0, scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    SignalSema(scmd_semid);
    return S_REPLY(0);
}

/* Fetch the current drive status. */
int sceCdStatus(void)
{
    int result;
    if (!scmd_prechk(CD_CHECK_STATUS))
        return -1;
    if (sceSifCallRpc(&cdrc, CD_STATUS, 0, NULL, 0, scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    if (CD_debug > 1)
        printf("status called\n");
    return result;
}

/* Fetch the last drive error. */
int sceCdGetError(void)
{
    if (!scmd_prechk(CD_CHECK_ERROR))
        return -1;
    if (sceSifCallRpc(&cdrc, CD_ERROR, 0, NULL, 0, scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    SignalSema(scmd_semid);
    return S_REPLY(0);
}

/* Copy the eight-byte identifier and status from the reply. */
int _sceCdRI(u_char *id, u_int *status)
{
    int result;
    if (!scmd_prechk(CD_CHECK_RI))
        return 0;
    if (sceSifCallRpc(&cdrc, CD_RI, 0, NULL, 0, scmdrdata, 16, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(id, UNCACHED(&scmdrdata[2]), 8);
    *status = S_REPLY(1);
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Copy the sixteen-byte model data and status from the reply. */
int _sceCdRM(u_char *model, u_int *status)
{
    int result;
    if (!scmd_prechk(CD_CHECK_RM))
        return 0;
    if (sceSifCallRpc(&cdrc, CD_RM, 0, NULL, 0, scmdrdata, 24, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(model, UNCACHED(&scmdrdata[2]), 16);
    *status = S_REPLY(1);
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Select the drive media mode. */
int sceCdMmode(int media)
{
    int result;
    if (!scmd_prechk(CD_MMODE))
        return 0;
    _mmode = media;
    sceSifWriteBackDCache(&_mmode, sizeof(_mmode));
    if (sceSifCallRpc(&cdrc, CD_MMODE, 0, &_mmode, sizeof(_mmode), scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Set the IOP command thread priority. */
int sceCdChangeThreadPriority(int priority)
{
    int result;
    if (!scmd_prechk(CD_PRIORITY))
        return -1;
    _prio = priority;
    sceSifWriteBackDCache(&_prio, sizeof(_prio));
    if (sceSifCallRpc(&cdrc, CD_PRIORITY, 0, &_prio, sizeof(_prio), scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Copy the real-time clock from the uncached reply. */
int sceCdReadClock(sceCdCLOCK *clock)
{
    int result;
    if (!scmd_prechk(CD_CHECK_CLOCK))
        return 0;
    if (CD_debug > 0)
        printf("Libcdvd call Clock read 1\n");
    if (sceSifCallRpc(&cdrc, CD_CLOCK, 0, NULL, 0, scmdrdata, 16, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(clock, UNCACHED(&scmdrdata[1]), sizeof(*clock));
    if (CD_debug > 0)
        printf("Libcdvd call Clock read 2\n");
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Issue a tray command and optionally report the tray counter. */
int sceCdTrayReq(int mode, u_int *counter)
{
    int result;
    if (!scmd_prechk(CD_CHECK_TRAY))
        return -1;
    TrayReq = mode;
    sceSifWriteBackDCache(&TrayReq, sizeof(TrayReq));
    if (sceSifCallRpc(&cdrc, CD_TRAY, 0, &TrayReq, sizeof(TrayReq), scmdrdata, 8, NULL, NULL) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    if (counter)
        *counter = S_REPLY(1);
    result = S_REPLY(0);
    SignalSema(scmd_semid);
    return result;
}

/* Configure the IOP streaming buffer. */
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr)
{
    stm_status = 0;
    return sceCdStream(bufmax, bankmax, (void *)iop_bufaddr, CD_STREAM_INIT, &dum_mode);
}

/* Begin reading at a logical block. */
int sceCdStStart(u_int lbn, sceCdRMode *mode)
{
    stm_status = 1;
    return sceCdStream(lbn, 0, NULL, CD_STREAM_START, mode);
}

/* Issue the alternate streaming seek command. */
int sceCdStSeekF(u_int lbn)
{
    return sceCdStream(lbn, 0, NULL, CD_STREAM_SEEKF, &dum_mode);
}

/* Change the streaming position. */
int sceCdStSeek(u_int lbn)
{
    return sceCdStream(lbn, 0, NULL, CD_STREAM_SEEK, &dum_mode);
}

/* Disable further reads and stop the stream. */
int sceCdStStop(void)
{
    stm_status = 0;
    return sceCdStream(0, 0, NULL, CD_STREAM_STOP, &dum_mode);
}

/* Read streaming sectors once or accumulate blocking reads until done or stalled. */
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err)
{
    u_int total, count, status, lastError;
    int reply;
    if (CD_debug > 0)
        printf("sceCdStRead call read size= %d mode= %d\n", sectors, mode);
    if (!stm_status)
        return 0;
    lastError = 0;
    total = 0;
    sceSifWriteBackDCache(buf, sectors * CD_SECTOR_SIZE);
    if (mode) {
        do {
            reply = sceCdStream(0, sectors - total, (u_char *)buf + total * CD_SECTOR_SIZE,
                                CD_STREAM_READ, &dum_mode);
            count = reply & 0xffff;
            status = (u_int)reply >> 16;
            total += count;
            if (status) {
                lastError = status;
                if (CD_debug > 0)
                    printf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                           total, count, sectors, status);
            }
        } while (total != sectors && (!status || count));
        if (CD_debug > 0)
            printf("sceCdStRead BLK Read Ended\n");
        *err = lastError;
    } else {
        reply = sceCdStream(0, sectors, buf, CD_STREAM_READ, &dum_mode);
        total = reply & 0xffff;
        status = (u_int)reply >> 16;
        *err = status;
    }
    return total;
}

/* Pause the stream and block local reads. */
int sceCdStPause(void)
{
    stm_status = 0;
    if (CD_debug > 0)
        printf("sceCdStPause call\n");
    return sceCdStream(0, 0, NULL, CD_STREAM_PAUSE, &dum_mode);
}

/* Resume local and IOP streaming. */
int sceCdStResume(void)
{
    stm_status = 1;
    if (CD_debug > 0)
        printf("sceCdStResume call\n");
    return sceCdStream(0, 0, NULL, CD_STREAM_RESUME, &dum_mode);
}

/* Query the IOP stream state. */
int sceCdStStat(void)
{
    if (CD_debug > 0)
        printf("sceCdStStat call\n");
    return sceCdStream(0, 0, NULL, CD_STREAM_STAT, &dum_mode);
}

/* Pass a stream control or read request to the normal-command service. */
int sceCdStream(u_int lbn, u_int sectors, void *buf, u_int command, sceCdRMode *mode)
{
    int result;
    if (!ncmd_prechk(CD_CHECK_STREAM))
        return 0;
    if (CD_debug > 0)
        printf("call cdreadstm call\n");
    _rs_data.lbn = lbn;
    _rs_data.sectors = sectors;
    _rs_data.buf = buf;
    _rs_data.command = command;
    if (mode) {
        _rs_data.mode.trycount = mode->trycount;
        _rs_data.mode.spindlctrl = mode->spindlctrl;
        _rs_data.mode.datapattern = mode->datapattern;
    }
    if (CD_debug > 0)
        printf("call cdreadstm cmd\n");
    sceSifWriteBackDCache(&_rs_data, sizeof(_rs_data));
    if (sceSifCallRpc(&cdrd, CD_STREAM, 0, &_rs_data, sizeof(_rs_data),
                      ncmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(ncmd_semid);
        return 0;
    }
    if (CD_debug > 0)
        printf("cdread end\n");
    result = N_REPLY(0);
    SignalSema(ncmd_semid);
    return result;
}
