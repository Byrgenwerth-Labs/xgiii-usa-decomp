#include "ee.h"

enum { IOP_HEAP_FREE = 2 };
/* The heap binding routine in the same object lies outside this set. */
static int _bind = -1;
static sceSifClientData cd DMA_ALIGN;
static int rdata[16] DMA_ALIGN;
static void *_fih_data DMA_ALIGN;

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
