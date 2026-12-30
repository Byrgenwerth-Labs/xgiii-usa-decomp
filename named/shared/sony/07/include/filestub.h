#ifndef FILESTUB_H
#define FILESTUB_H
#include "ee.h"

/* File server request and descriptor names are ours. */
#define FS_SERVER 0x80000001
enum {
    FS_OPEN, FS_CLOSE, FS_READ, FS_WRITE, FS_SEEK, FS_IOCTL, FS_VERSION = 255
};
enum {
    FS_MAX = 16, FS_PATH = 1024, FS_IOCTL_SIZE = 1024,
    FS_SEND_SIZE = 3136, FS_VERSION_OFFSET = 12, FS_BUSY = -16, FS_BAD_FD = -9,
    FS_NO_SLOT = -19, FS_BAD_VERSION = -65540, FS_RPC_ERROR = -65537,
    FS_USED = 0x10000000, FS_NO_CACHE = 0x20000000, FS_ASYNC = 0x8000,
    FS_OPEN_MASK = 0x0fffffff, FS_CHECK = 1, FS_VERSION_SIZE = 4
};
typedef struct {
    int fd, flags;
    int reserved[2];
} FsFile;

typedef struct {
    SifReadEdges *edges;
    int semid;
} FsReadIntr;

typedef struct {
    int flags, mode;
    char path[FS_PATH];
} FsOpen;
typedef struct {
    int fd, offset, where;
} FsSeek;
typedef struct {
    int fd;
    u_int buf;
    int size;
    u_int edges;
} FsRead;
typedef struct {
    int fd;
    const void *buf;
    int size, headSize;
    unsigned char head[EE_QWORD];
} FsWrite;
typedef struct {
    int fd, command;
    unsigned char arg[FS_IOCTL_SIZE];
} FsIoctl;

extern char __ps2_klibinfo__[];
int memcmp(const void *, const void *, size_t);

int sceFsInit(void);
int sceFsReset(void);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceLseek(int fd, int offset, int where);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceIoctl(int fd, int command, void *arg);

#endif
