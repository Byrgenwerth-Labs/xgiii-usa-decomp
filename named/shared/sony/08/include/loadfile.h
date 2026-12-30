#ifndef LOADFILE_H
#define LOADFILE_H
#include "sifrpc.h"

/* Name and union members are ours (guess). All requests use a 512-byte buffer. */
enum { LF_LOAD = 0, LF_BUFFER = 6, LF_MAX = 252, LF_BIND_ERROR = -65536,
       LF_RPC_ERROR = -65537, LF_VERSION_ERROR = -65540 };
typedef struct {
    union { void *module; int args; int result; } first;
    int bufferArgs;
    char name[LF_MAX], argp[LF_MAX];
} LoadFileRequest;

extern char __ps2_klibinfo__[];
enum { LF_SERVICE = 0x80000006, LF_VERSION = 0xff };
#endif
