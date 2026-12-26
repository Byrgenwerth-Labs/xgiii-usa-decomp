// XMD.c -- shapes: what happens when one has been loaded, and their textures

#include "common.h"

sXMDPlanes gXMDPlanes;

/*
================
XMDFixTextures

Writes the registers TEX1_1 and TEX0_1 of the textures into the shape's DMA lists, at all places in its table. A list without room for TEX1_1 has 0
behind the first word
================
*/
static inline void XMDFixTextures(sXMD *pShape)    // our name
{
    sXMDFixup *pFixup;
    sTexMgr *pTexture;
    bool bMipmapped;
    u32 *pTexReg;
    u32 numFixups;

    numFixups = pShape->numFixups;
    pFixup = pShape->pTexFixList;

    while (numFixups--) {
        pTexture = ResFixup((u32) pFixup->pSTX);

        pTexReg = pFixup->pFixup;
        bMipmapped = pTexReg[1] != 0;

        if (bMipmapped) {
            pTexReg[0] = pTexture->tex1_1;
            pTexReg[1] = pTexture->tex1_1 >> 32;
            pTexReg[2] = SCE_GS_TEX1_1;
            pTexReg[3] = 0;
            pTexReg += 4;

            pFixup->pFixup = pTexReg;
        }

        pTexReg[0] = pTexture->tex0_1;
        pTexReg[1] = pTexture->tex0_1 >> 32;
        pTexReg[2] = SCE_GS_TEX0_1;
        pTexReg[3] = 0;
        pTexReg += 4;

        if (bMipmapped && !pTexture->bSquare) {
            pTexReg[0] = 0;
            pTexReg[1] = 0;
            pTexReg[2] = SCE_GS_MIPTBP1_1;
            pTexReg[3] = 0;
        }

        pFixup++;
    }
}

/*
================
XMDConstructDaemon

Runs when a shape has been loaded
================
*/
void *XMDConstructDaemon(void *pResource)
{
    sXMD *pShape = pResource;

    XMDFixTextures(pShape);

    return pShape;
}

/*
================
XMDUploadTextures

Loads the shape's textures into the video memory if they aren't there
================
*/
void XMDUploadTextures(sXMD *pShape)
{
    sXMDFixup *pDynFixList;
    int i;
    s32 uploads;

    pDynFixList = pShape->pTexFixList;
    uploads = 0;
    for (i = 0; i < pShape->numFixups; i++) {
        uploads += XTexEnsureResident(pDynFixList->pSTX, pDynFixList->pFixup);
        pDynFixList++;
    }

    if (uploads) {
        XTexFlush();
    }
}
