// XMEM.c -- the memory for what is drawn: two buffers, one for the frame that is being made and one for the frame that is being sent

#include "common.h"

/*
================
XMemInit

Gets the memory for the buffers. Returns whether there was enough
================
*/
s32 XMemInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->bufferSize = 1280000;
    if (!MemBlockAllocLo((memHandle *) &pXClass->pFrameBuffer[0], 1280000)) {
        return 0;
    }

    if (!MemBlockAllocLo((memHandle *) &pXClass->pFrameBuffer[1], 1280000)) {
        return 0;
    }

    pXClass->pNextSpace = pXClass->pFrameBuffer[0];
    pXClass->pSpaceLimit = pXClass->pNextSpace + pXClass->bufferSize;
    pXClass->memCurrBuffer = 0;

    return 1;
}

/*
================
XMemTerm

Frees it
================
*/
void XMemTerm(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->bufferSize = 0;
    MemBlockFree((memHandle *) &pXClass->pFrameBuffer[0]);
    MemBlockFree((memHandle *) &pXClass->pFrameBuffer[1]);
    pXClass->pNextSpace = NULL;
    pXClass->pSpaceLimit = NULL;
    pXClass->memCurrBuffer = -1;
}

/*
================
XMemSwapBuffers

Changes to the other buffer
================
*/
void XMemSwapBuffers(void)
{
    u8 *pBuff;
    sXClass *pXClass = &gXClass;

    pXClass->memCurrBuffer ^= 1;

    pBuff = pXClass->pFrameBuffer[pXClass->memCurrBuffer];
    pXClass->pNextSpace = pBuff;
    pXClass->pSpaceLimit = pBuff + pXClass->bufferSize;
}

/*
================
XMemAlloc

Memory of this frame, in quadwords. Nobody has to free it. Returns NULL when the buffer is full
================
*/
void *XMemAlloc(s32 size)
{
    sXClass *pXClass = &gXClass;
    void *pMem;    // our name

    if (pXClass->pNextSpace + size > pXClass->pSpaceLimit) {
        return NULL;
    }

    size += 15;
    size &= ~15;

    pMem = pXClass->pNextSpace;
    pXClass->pNextSpace += size;

    return pMem;
}
