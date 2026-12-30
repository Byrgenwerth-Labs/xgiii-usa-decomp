#include "ee.h"

#define CACHE_LINE(p) ((void *)((u_int)(p) & ~63U))

/* Synchronize the cache range with COP0 interrupts masked. */
void SyncDCache(void *start, void *end)
{
    u_int status = interrupt_state();
    if (status)
        DI();
    _sceSDC(CACHE_LINE(start), CACHE_LINE(end));
    if (status)
        EI();
}

/* Invalidate the cache range with COP0 interrupts masked. */
void InvalidDCache(void *start, void *end)
{
    u_int status = interrupt_state();
    if (status)
        DI();
    _sceIDC(CACHE_LINE(start), CACHE_LINE(end));
    if (status)
        EI();
}
