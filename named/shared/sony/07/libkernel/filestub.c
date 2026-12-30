#include "filestub.h"

static int _fs_init = 0;
static int _fs_semid = -1;
static char *_fswildcard = "....";
/* Guess from the spacing to the receive buffer, including alignment. */
static char _send_data[FS_SEND_SIZE] DMA_ALIGN;
static int _rcv_data[16] DMA_ALIGN;
static SifReadEdges _intr_data DMA_ALIGN;
static FsFile _iob[FS_MAX];
static sceSifClientData _cd;
static char _fsversion[FS_VERSION_SIZE];
static FsReadIntr _riu;

/* Reserve a free slot. Assembly in DI and EI protects the flag change. */
static FsFile *new_iob(void)
{
    FsFile *file;

    DI();
    for (file = _iob; file < &_iob[FS_MAX]; file++) {
        if (!file->flags) {
            file->flags = FS_USED;
            EI();
            return file;
        }
    }
    EI();
    return 0;
}

/* Translate a local descriptor into its file slot. */
static FsFile *get_iob(int fd)
{
    if (fd < 0 || fd >= FS_MAX) {
        return 0;
    }
    return &_iob[fd];
}

/* Semaphore setup is empty in this build. */
static void _sceFsSemInit(void)
{
}

/* Semaphore teardown is empty in this build. */
static void _sceFsSemExit(void)
{
}

/* This build always permits the request. The ELF still has the call
   and the busy check at the file entry points. */
static int _sceFsDbChk(int command, int flags)
{
    return 0;
}

/* No semaphore is signalled on synchronous completion in this build. */
static void _sceFsSigSema(void)
{
}

/* Empty RPC completion hook in this build. */
static void _sceFsIntrSigSema(void *arg)
{
}

/* Bind to the file service, clear the table and request its version. */
int sceFsInit(void)
{
    int delay;
    FsFile *file;

    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&_cd, FS_SERVER, 0) < 0) {
            return -1;
        }
        if (_cd.serve) {
            break;
        }
        for (delay = SIF_BIND_DELAY; delay--;) {
            /* Wait for the file server. */
        }
    }
    for (file = _iob; file < &_iob[FS_MAX]; file++) {
        file->flags = 0;
    }
    sceSifWriteBackDCache(&_intr_data, EE_DMA_LINE);
    if (sceSifCallRpc(&_cd, FS_VERSION, 0, 0, 0, _rcv_data,
                      FS_VERSION_SIZE, 0, 0) < 0) {
        return FS_RPC_ERROR;
    }
    memcpy(_fsversion, UNCACHED(_rcv_data), FS_VERSION_SIZE);
    _fs_init = 1;
    return 0;
}

/* Reject versions other than the kernel release and the wildcard. */
static int _fs_version(void)
{
    return memcmp(_fsversion, &__ps2_klibinfo__[FS_VERSION_OFFSET], FS_VERSION_SIZE) &&
           memcmp(_fsversion, _fswildcard, FS_VERSION_SIZE);
}

/* Discard the cached version on reset (between _fs_version and sceOpen). */
int sceFsReset(void)
{
    _fs_init = 0;
    memset(_fsversion, 0, sizeof(_fsversion));
    return 0;
}

/* Open an IOP file and return its local slot number. */
int sceOpen(const char *name, int flags, ...)
{
    FsOpen *request = (FsOpen *)_send_data;
    FsFile *file;
    int result, length, mode;
    va_list args;

    if (!_fs_init) {
        sceFsInit();
    }
    if (_fs_version()) {
        return FS_BAD_VERSION;
    }
    if (_sceFsDbChk(FS_OPEN, 0)) {
        return FS_BUSY;
    }
    file = new_iob();
    if (!file) {
        _sceFsSigSema();
        return FS_NO_SLOT;
    }
    va_start(args, flags);
    mode = va_arg(args, int);
    va_end(args);
    for (length = 0; length < FS_PATH; length++) {
        if (!(request->path[length] = name[length])) {
            break;
        }
    }
    if (length == FS_PATH) {
        length--;
        request->path[length] = 0;
    }
    request->mode = mode;
    request->flags = flags & FS_OPEN_MASK;
    if (sceSifCallRpc(&_cd, FS_OPEN, 0, _send_data, 2 * sizeof(int) + length + 1,
                      _rcv_data, sizeof(int), 0, 0) < 0) {
        _sceFsSigSema();
        return -1;
    }
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    if (result < 0) {
        file->flags = 0;
        return result;
    }
    file->fd = result;
    file->flags |= flags;
    return file - _iob;
}

/* Close the remote descriptor and release the local slot. */
int sceClose(int fd)
{
    int *request = (int *)_send_data;
    FsFile *file = get_iob(fd);
    int result;

    if (!_fs_init) {
        return -1;
    }
    if (_sceFsDbChk(FS_CLOSE, 0)) {
        return FS_BUSY;
    }
    if (!file || !file->flags) {
        _sceFsSigSema();
        return FS_BAD_FD;
    }
    *request = file->fd;
    if (sceSifCallRpc(&_cd, FS_CLOSE, 0, request, sizeof(*request),
                      _rcv_data, sizeof(int), 0, 0) < 0) {
        _sceFsSigSema();
        return -1;
    }
    file->flags = 0;
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    return result;
}

/* Seek in a file, optionally returning before RPC completion. */
int sceLseek(int fd, int offset, int where)
{
    FsSeek *request = (FsSeek *)_send_data;
    int mode = 0;
    int semid = -1;
    FsFile *file = get_iob(fd);
    int result;

    if (!_fs_init) {
        return -1;
    }
    /* As in read and write below, this build passes flags to the check
       before it tests for a null file slot. */
    if (_sceFsDbChk(FS_SEEK, file->flags)) {
        return FS_BUSY;
    }
    if (!file || !file->flags) {
        _sceFsSigSema();
        return FS_BAD_FD;
    }
    request->fd = file->fd;
    request->offset = offset;
    request->where = where;
    if (file->flags & FS_ASYNC) {
        mode = SIF_RPC_NOWAIT;
        semid = _fs_semid;
    }
    if (sceSifCallRpc(&_cd, FS_SEEK, mode, request, sizeof(*request),
                      _rcv_data, sizeof(int), _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (file->flags & FS_ASYNC) {
        return 0;
    }
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    return result;
}

/* Copy the first and last partial cache lines from the uncached reply. */
static void fs_read_intr(void *arg)
{
    FsReadIntr *intr = arg;
    SifReadEdges *edges = UNCACHED(intr->edges);
    unsigned char *dst;
    int i;

    if (edges->firstSize > 0) {
        dst = edges->firstDst;
        for (i = 0; i < edges->firstSize; i++) {
            dst[i] = edges->first[i];
        }
    }
    if (edges->lastSize > 0) {
        dst = edges->lastDst;
        for (i = 0; i < edges->lastSize; i++) {
            dst[i] = edges->last[i];
        }
    }
}

/* Read by DMA and repair unaligned ends on completion. */
int sceRead(int fd, void *buf, int size)
{
    FsRead *request = (FsRead *)_send_data;
    int mode = 0;
    FsFile *file = get_iob(fd);
    int result;

    if (!_fs_init) {
        return -1;
    }
    if (_sceFsDbChk(FS_READ, file->flags)) {
        return FS_BUSY;
    }
    if (!file || !file->flags) {
        _sceFsSigSema();
        return FS_BAD_FD;
    }
    _riu.edges = &_intr_data;
    _riu.semid = -1;
    request->fd = file->fd;
    request->buf = (u_int)buf;
    request->size = size;
    request->edges = (u_int)&_intr_data;
    if (file->flags & FS_ASYNC) {
        mode = SIF_RPC_NOWAIT;
        _riu.semid = _fs_semid;
    }
    if (!(file->flags & FS_NO_CACHE)) {
        sceSifWriteBackDCache(buf, size);
    }
    sceSifWriteBackDCache(&_intr_data, sizeof(_intr_data));
    sceSifWriteBackDCache(request, sizeof(*request));
    if (sceSifCallRpc(&_cd, FS_READ, mode, request, sizeof(*request),
                      _rcv_data, sizeof(int), fs_read_intr, &_riu) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (file->flags & FS_ASYNC) {
        return 0;
    }
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    return result;
}

/* Include the bytes before the first DMA quadword in the write packet. */
int sceWrite(int fd, const void *buf, int size)
{
    FsWrite *request = (FsWrite *)_send_data;
    int mode = 0;
    int semid = -1;
    FsFile *file = get_iob(fd);
    int result;
    int head, i;

    if (!_fs_init) {
        return -1;
    }
    if (_sceFsDbChk(FS_WRITE, file->flags)) {
        return FS_BUSY;
    }
    if (!file || !file->flags) {
        _sceFsSigSema();
        return FS_BAD_FD;
    }
    request->fd = file->fd;
    request->size = size;
    request->buf = buf;
    if (!((u_int)buf & (EE_QWORD - 1))) {
        head = 0;
    } else {
        head = (((u_int)buf >> EE_QWORD_SHIFT) << EE_QWORD_SHIFT)
               + EE_QWORD - (u_int)buf;
    }
    if (head > size) {
        head = size;
    }
    if (file->flags & FS_ASYNC) {
        mode = SIF_RPC_NOWAIT;
        semid = _fs_semid;
    }
    if (!(file->flags & FS_NO_CACHE)) {
        sceSifWriteBackDCache(buf, size);
    }
    buf = UNCACHED(buf);
    request->headSize = head;
    for (i = 0; i < head; i++) {
        request->head[i] = ((const u_char *)buf)[i];
    }
    if (sceSifCallRpc(&_cd, FS_WRITE, mode, _send_data, sizeof(*request),
                      _rcv_data, sizeof(int), _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (file->flags & FS_ASYNC) {
        return 0;
    }
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    return result;
}

/* Poll the RPC client locally or forward a device control request. */
int sceIoctl(int fd, int command, void *arg)
{
    FsIoctl *request = (FsIoctl *)_send_data;
    int mode = 0;
    int semid = -1;
    FsFile *file = get_iob(fd);
    int result;

    if (!_fs_init) {
        sceFsInit();
    }
    if (command != FS_CHECK && _sceFsDbChk(FS_IOCTL, file->flags)) {
        return FS_BUSY;
    }
    if (!file || !file->flags) {
        if (command != FS_CHECK) {
            _sceFsSigSema();
        }
        return FS_BAD_FD;
    }
    if (command == FS_CHECK) {
        if (!sceSifCheckStatRpc(&_cd)) {
            *(int *)arg = 0;
        } else {
            *(int *)arg = 1;
        }
        return 0;
    }
    request->fd = file->fd;
    request->command = command;
    memcpy(request->arg, arg, sizeof(request->arg));
    if (file->flags & FS_ASYNC) {
        mode = SIF_RPC_NOWAIT;
        semid = _fs_semid;
    }
    if (sceSifCallRpc(&_cd, FS_IOCTL, mode, _send_data, sizeof(*request),
                      _rcv_data, sizeof(int), _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (file->flags & FS_ASYNC) {
        return 0;
    }
    result = *(int *)UNCACHED(_rcv_data);
    _sceFsSigSema();
    return result;
}
