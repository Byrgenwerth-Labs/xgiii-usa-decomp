// XDMA.c -- the DMA list of a frame, which sends all that is drawn to the vector unit, and the swap of the two lists

#include "common.h"

static void XDMASendData(void);

u32 gXDMATotal;

/*
================
XDMAInit

Gets the memory for the two lists. Returns whether there was enough
================
*/
s32 XDMAInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->pDMATags[0] = NULL;
    pXClass->pDMATags[1] = NULL;
    MemBlockAllocLo((memHandle *) &pXClass->pDMATags[0], 0x20000);
    MemBlockAllocLo((memHandle *) &pXClass->pDMATags[1], 0x20000);
    // BUG: nothing tests pDMATags[0]
    if (!pXClass->pDMATags[1]) {
        return 0;
    }
    memset(pXClass->pDMATags[0], 0, 0x20000);
    memset(pXClass->pDMATags[1], 0, 0x20000);

    pXClass->pDMAPrepTag = pXClass->pDMATags[0];
    pXClass->pDMASendTag = pXClass->pDMATags[1];
    pXClass->pDMACurrTag = pXClass->pDMAPrepTag;

    pXClass->currProg = 0;

    return 1;
}

/*
================
XDMATerm

Frees it
================
*/
void XDMATerm(void)
{
    sXClass *pXClass = &gXClass;

    MemBlockFree((memHandle *) &pXClass->pDMATags[0]);
    MemBlockFree((memHandle *) &pXClass->pDMATags[1]);
}

/*
================
XDMASendData

Starts to send the finished list
================
*/
static void XDMASendData(void)
{
    sXClass *pXClass = &gXClass;

    *D1_QWC = 0;
    *D1_TADR = (u32) pXClass->pDMASendTag & 0xFFFFFFF;
    *D_STAT = 2;
    FlushCache(WRITEBACK_DCACHE);
    *D1_CHCR = 0x145;
}

/*
================
XDMAAddCall

Adds a call of another list, such as a program of the vector unit
================
*/
void XDMAAddCall(void *pPacket)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x50;    // call
    pTag->mark = 0;
    pTag->pNext = pPacket;
    pTag->qwc = 0;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0;

    pXClass->pDMACurrTag++;
}

/*
================
XDMAAddRef

Adds data
================
*/
void XDMAAddRef(void *pPacket, u32 qwc)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x30;    // ref
    pTag->mark = 0;
    pTag->pNext = pPacket;
    pTag->qwc = qwc;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0;

    pXClass->pDMACurrTag++;
}

/*
================
XDMAAddRefUnpack

Adds data for the vector unit's memory at vuaddr, in vectors of four numbers with 16 bits
================
*/
void XDMAAddRefUnpack(void *pData, u32 qwc, u32 vuaddr)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x30;    // ref
    pTag->mark = 0;
    pTag->pNext = pData;
    pTag->qwc = qwc;
    pTag->vif[0] = 0x1000404;
    pTag->vif[1] = vuaddr | (qwc << 16) | 0x6D000000;

    pXClass->pDMACurrTag++;
}

/*
================
XDMAAddRefDirect

Adds data that goes straight to the GS
================
*/
void XDMAAddRefDirect(void *pData, u32 qwc)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x30;    // ref
    pTag->mark = 0;
    pTag->pNext = pData;
    pTag->qwc = qwc;
    pTag->vif[0] = 0;
    pTag->vif[1] = qwc | 0x50000000;

    pXClass->pDMACurrTag++;
}

/*
================
XDMAAddFlush

Waits until the vector unit and the GS are ready
================
*/
void XDMAAddFlush(void)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x10;    // cnt
    pTag->mark = 0;
    pTag->pNext = NULL;
    pTag->qwc = 0;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0x11000000;

    pXClass->pDMACurrTag++;
}

/*
================
XDMALoadProg

Adds a program for the vector unit if it isn't the current one
================
*/
void XDMALoadProg(u32 *pProg)
{
    sXClass *pXClass = &gXClass;

    if ((u32) pProg != pXClass->currProg) {
        XDMAAddCall(pProg);
        pXClass->currProg = (u32) pProg;
    }
}

/*
================
XDMAIsLoaded

Whether a program of the vector unit is the current one
================
*/
s32 XDMAIsLoaded(u32 *pProg)
{
    sXClass *pXClass = &gXClass;

    return (u32) pProg == pXClass->currProg;
}

/*
================
XDMASwapBuffers

Ends the list of this frame, sends it, and takes the other one for the next frame
================
*/
void XDMASwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;

    pTag = pXClass->pDMACurrTag;

    pTag->id = 0x70;    // end
    pTag->mark = 0;
    pTag->pNext = NULL;
    pTag->qwc = 0;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0;

    pXClass->pDMACurrTag = pXClass->pDMASendTag;
    pXClass->pDMASendTag = pXClass->pDMAPrepTag;
    pXClass->pDMAPrepTag = pXClass->pDMACurrTag;

    XDMASendData();
}
