#include "ee.h"

#define IOP_HEAP_SERVER 0x80000003
enum { IOP_HEAP_ALLOC = 1, IOP_HEAP_FREE, IOP_HEAP_LOAD };

static int _bind = -1;
static sceSifClientData cd DMA_ALIGN;
static int rdata[EE_DMA_LINE / sizeof(int)] DMA_ALIGN;
static u_int _aih_data DMA_ALIGN;
static void *_fih_data DMA_ALIGN;
static IopHeapLoad _lih_data DMA_ALIGN;

/* Bind the heap client before accepting allocation, free or load requests. */
int sceSifInitIopHeap(void)
{
    int delay;

    for (;;) {
        if (sceSifBindRpc(&cd, IOP_HEAP_SERVER, 0) < 0) {
            return -1;
        }
        if (cd.serve) {
            _bind = 0;
            break;
        }
        for (delay = SIF_BIND_DELAY; delay--;) {
            /* Wait for the heap server. */
        }
    }
    return 0;
}

/* Return an IOP allocation or a null pointer on failure. */
void *sceSifAllocIopHeap(u_int size)
{
    if (_bind < 0) {
        return 0;
    }
    _aih_data = size;
    if (sceSifCallRpc(&cd, IOP_HEAP_ALLOC, 0, &_aih_data, sizeof(_aih_data),
                      rdata, sizeof(int), 0, 0) < 0) {
        return 0;
    }
    return (void *)rdata[0];
}

/* Ask the IOP heap server to free an allocation. */
int sceSifFreeIopHeap(void *addr)
{
    if (_bind < 0) {
        return 0;
    }
    _fih_data = addr;
    if (sceSifCallRpc(&cd, IOP_HEAP_FREE, 0, &_fih_data, sizeof(_fih_data),
                      rdata, sizeof(int), 0, 0) < 0) {
        return -1;
    }
    return rdata[0];
}

/* Request that the server load a named file at an IOP address. */
int sceSifLoadIopHeap(const char *name, void *addr)
{
    int length;

    if (_bind < 0) {
        return 0;
    }
    for (length = 0; length < IOP_HEAP_PATH; length++) {
        if (!(_lih_data.name[length] = name[length])) {
            break;
        }
    }
    if (length == IOP_HEAP_PATH) {
        length--;
        _lih_data.name[length] = 0;
    }
    _lih_data.addr = addr;
    /* This build also clears the last byte for short names. */
    _lih_data.name[IOP_HEAP_PATH - 1] = 0;
    if (sceSifCallRpc(&cd, IOP_HEAP_LOAD, 0, &_lih_data, sizeof(addr) + length + 1,
                      rdata, sizeof(int), 0, 0) < 0) {
        return -1;
    }
    return rdata[0];
}
