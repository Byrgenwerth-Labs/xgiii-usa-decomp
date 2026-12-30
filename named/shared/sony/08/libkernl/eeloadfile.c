#include "loadfile.h"

static LoadFileRequest _senddata __attribute__((aligned(64)));
static sceSifClientData cd;
static char _lfversion[4];
static char *_lfwildcard = "....";

static int _bind_check = -1;
enum { LF_RETRY_DELAY = 0x100000, LF_VERSION_OFFSET = 12 };

/* Bind loadfile once and retain its four-byte version response. */
static int _lf_bind(void)
{
    int delay;
    if (_bind_check < 0) {
        for (;;) {
            if (sceSifBindRpc(&cd, LF_SERVICE, 0) < 0)
                return -1;
            if (cd.serve) {
                _bind_check = 0;
                if (sceSifCallRpc(&cd, LF_VERSION, 0, NULL, 0, &_senddata,
                                  sizeof(_lfversion), NULL, NULL) < 0)
                    return LF_RPC_ERROR;
                memcpy(_lfversion, &_senddata, sizeof(_lfversion));
                return 0;
            }
            for (delay = LF_RETRY_DELAY; delay--; )
                ;
        }
    }
    return 0;
}

/* Report an incompatible loadfile version, allowing the wildcard. */
static int _lf_version(void)
{
    int mismatch = 0;
    if (memcmp(_lfversion, __ps2_klibinfo__ + LF_VERSION_OFFSET, sizeof(_lfversion)) &&
        memcmp(_lfversion, _lfwildcard, sizeof(_lfversion)))
        mismatch = 1;
    return mismatch;
}

/* Clear the cached binding and version when the IOP is reset. */
int sceSifLoadFileReset(void)
{
    _bind_check = -1;
    memset(_lfversion, 0, sizeof(_lfversion));
    return 0;
}

/* Load an IOP module already resident in memory. */
int sceSifLoadModuleBuffer(void *module, int args, const char *argp)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_VERSION_ERROR;
    _senddata.first.module = module;
    if (argp) {
        if (args > LF_MAX) {
            memcpy(_senddata.argp, argp, LF_MAX);
            _senddata.bufferArgs = LF_MAX;
        } else {
            memcpy(_senddata.argp, argp, args);
            _senddata.bufferArgs = args;
        }
    } else
        _senddata.bufferArgs = 0;
    if (sceSifCallRpc(&cd, LF_BUFFER, 0, &_senddata, sizeof(_senddata),
                      &_senddata, sizeof(int), NULL, NULL) < 0)
        return LF_RPC_ERROR;
    return _senddata.first.result;
}

/* Build a bounded filename and argument request for the loadfile server. */
static int _sceSifLoadModule(const char *name, int args, const char *argp, int command)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_VERSION_ERROR;
    strncpy(_senddata.name, name, LF_MAX);
    _senddata.name[LF_MAX - 1] = 0;
    if (argp) {
        if (args > LF_MAX) {
            memcpy(_senddata.argp, argp, LF_MAX);
            _senddata.first.args = LF_MAX;
        } else {
            memcpy(_senddata.argp, argp, args);
            _senddata.first.args = args;
        }
    } else {
        _senddata.argp[0] = 0;
        _senddata.first.args = 0;
    }
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata),
                      &_senddata, sizeof(int), NULL, NULL) < 0)
        return LF_RPC_ERROR;
    return _senddata.first.result;
}

/* Select the ordinary module-load operation. */
int sceSifLoadModule(const char *name, int args, const char *argp)
{
    return _sceSifLoadModule(name, args, argp, LF_LOAD);
}
