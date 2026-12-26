// XTEX.c -- textures: their place in the video memory, and how they get there

#include "common.h"
#include "texture/inc/texture.h"

s32 globalL = 1;
s32 globalK = -128;
static const u64 gXTexFlush[4] = { 0x1000000000008001L, 14, 0, 63 };

/*
================
XTexInit

Gets the memory for the list of addresses that XTexSwapBuffers writes
================
*/
s32 XTexInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->textureStart = 0;
    pXClass->textureEnd = 0x4000;
    pXClass->textureNext = 0xF0000000;
    pXClass->uploadCount = 0;

    pXClass->pFixupList = NULL;
    MemBlockAllocLo((memHandle *) &pXClass->pFixupList, 8192 * sizeof(sXTextureFixup));

    pXClass->pCurrFixup = pXClass->pFixupList;

    return 1;
}

/*
================
XTexTerm

Frees it
================
*/
void XTexTerm(void)
{
    sXClass *pXClass = &gXClass;

    MemBlockFree((memHandle *) &pXClass->pFixupList);
}

/*
================
XTexSwapBuffers

Writes the new values of TEX0 into the DMA lists, past the cache, once the picture that used the old ones is done. With X_DYNAMIC_TEXTURES off all
textures are forgotten
================
*/
void XTexSwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    sXTextureFixup *pFixup;
    u32 *pStore;
    u32 *pVal;

    FlushCache(WRITEBACK_DCACHE);

    for (pFixup = pXClass->pFixupList; pFixup < pXClass->pCurrFixup; pFixup++) {
        pStore = (u32 *) ((u32) pFixup->pFixup | 0x20000000);
        pVal = (u32 *) ((u32) &pFixup->tex0 | 0x20000000);
        pStore[0] = pVal[0];
        pStore[1] = pVal[1];
    }

    pXClass->pCurrFixup = pXClass->pFixupList;

    if (!pXClass->renderState[X_DYNAMIC_TEXTURES]) {
        pXClass->uploadCount += 2;
        pXClass->textureNext = pXClass->textureStart;
    }
}

/*
================
XTexFlush

Makes the GS read textures anew. It has to, after one was loaded
================
*/
void XTexFlush(void)
{
    XDMAAddRefDirect((void *) gXTexFlush, 2);
}

/*
================
XTexUploadData

Writes the commands for loading qwc quadwords into the video memory. The data follows them. Returns their size in quadwords
================
*/
static s32 XTexUploadData(u64 *pDmaPtr, u32 format, u32 vramAddr, u32 width, u32 height, u32 buffWidth, u32 qwc)
{
    pDmaPtr[0] = 0x1000000000000004L;
    pDmaPtr[1] = 14;

    pDmaPtr[2] = SCE_GS_SET_BITBLTBUF(0, 0, 0, vramAddr, buffWidth, format);
    pDmaPtr[3] = SCE_GS_BITBLTBUF;

    pDmaPtr[4] = SCE_GS_SET_TRXREG(width, height);
    pDmaPtr[5] = SCE_GS_TRXREG;

    pDmaPtr[6] = 0;
    pDmaPtr[7] = SCE_GS_TRXPOS;

    pDmaPtr[8] = 0;
    pDmaPtr[9] = SCE_GS_TRXDIR;

    pDmaPtr[10] = (u64) (qwc | 0x8000) | 0x0800000000000000L;
    pDmaPtr[11] = 0;

    return 6;
}

/*
================
XTexUploadTex

Adds the loading of one size of a texture to the DMA list
================
*/
static void XTexUploadTex(u32 vram, eXFormat format, s32 width, s32 height, u8 *pImageData)
{
    u32 *pDmaStart;
    u32 dataQWC = 0;

    pDmaStart = XMemAlloc(6 * 16);

    switch (format) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMCT24:
        dataQWC = width * height * 4;
        break;
    case SCE_GS_PSMCT16:
        dataQWC = width * height * 2;
        break;
    case SCE_GS_PSMT8:
        dataQWC = width * height;
        break;
    case SCE_GS_PSMT4:
        dataQWC = width * height / 2;
        break;
    }

    dataQWC >>= 4;

    XTexUploadData((u64 *) pDmaStart, format, vram, width, height, MAX(width / 64, 1), dataQWC);
    XDMAAddRefDirect(pDmaStart, 6);
    XDMAAddRefDirect(pImageData, dataQWC);
}

/*
================
XTexUploadPal

The same for the palette of a texture with 8 or 4 bits a pixel
================
*/
static void XTexUploadPal(u32 vram, eXFormat format, u8 *pPaletteData)
{
    u32 *pDmaStart;
    u32 dataQWC = 0;

    pDmaStart = XMemAlloc(6 * 16);

    if (format == SCE_GS_PSMT8) {
        XTexUploadData((u64 *) pDmaStart, SCE_GS_PSMCT32, vram, 16, 16, 1, 64);
        dataQWC = 64;
    } else if (format == SCE_GS_PSMT4) {
        XTexUploadData((u64 *) pDmaStart, SCE_GS_PSMCT32, vram, 8, 2, 1, 4);
        dataQWC = 4;
    }

    XDMAAddRefDirect(pDmaStart, 6);
    XDMAAddRefDirect(pPaletteData, dataQWC);
}

/*
================
XTexComputeSize

How much video memory a texture takes, in bytes. It is laid out in blocks, so a narrow one takes more than it has
================
*/
u32 XTexComputeSize(u32 format, s32 wd, s32 ht)
{
    s32 size;

    while ((wd << 1) != ht && (wd >> 1) != ht && wd != ht) {
        if (wd < ht) {
            wd <<= 1;
        } else {
            ht <<= 1;
        }
    }

    if (wd == 16 && ht == 32) {
        wd = 32;
    } else if (wd == 32 && ht == 64 && format == SCE_GS_PSMCT16) {
        wd = 64;
    } else if (format == SCE_GS_PSMT8 || format == SCE_GS_PSMT4) {
        if (wd < ht) {
            wd = ht;
        }
    }

    if (format == SCE_GS_PSMCT32 || format == SCE_GS_PSMCT24) {
        size = (wd * ht + 63) / 64;
        return size << 8;
    } else if (format == SCE_GS_PSMT8) {
        size = (wd * ht + 255) / 256;
        return size << 8;
    } else if (format == SCE_GS_PSMT4) {
        size = (((wd * ht) >> 1) + 255) / 256;
        return size << 8;
    } else {
        size = (wd * ht + 127) / 128;
        return size << 8;
    }
}

/*
================
XTexUploadTexAndPal

Adds the loading of a texture in all its sizes, and of its palette if it has one
================
*/
void XTexUploadTexAndPal(u32 texVram, u32 texFormat, s32 texWidth, s32 texHeight, u8 **ppTexData, u32 palVram, u8 *pPaletteData, s32 mipmaps)
{
    s32 i;

    for (i = 0; i <= mipmaps; i++) {
        XTexUploadTex(texVram, texFormat, texWidth, texHeight, *ppTexData++);
        texVram += XTexComputeSize(texFormat, texWidth, texHeight) >> 8;

        texWidth >>= 1;
        texHeight >>= 1;
    }

    if (pPaletteData) {
        XTexUploadPal(palVram, texFormat, pPaletteData);
    }
}

/*
================
XTexEnsureResident

Adds the loading of a texture to the DMA list if it isn't in the video memory. A new round starts when the memory is full, and textures of the round
before stay as long as nothing was loaded over them. pFixupLocation is the TEX0_1 of a shape's own list: it is written at the end of the picture.
Returns whether something is loaded
================
*/
s32 XTexEnsureResident(sSTX *pTex, u32 *pFixupLocation)
{
    sXClass *pXClass = &gXClass;
    sTexture *pTexture;
    u32 vram;    // our name
    u32 clut;
    s32 uploaded;

    uploaded = 0;

    if (pTex->header.upload != pXClass->uploadCount && pTex->header.upload != -16
            && (pTex->header.upload + 1 != pXClass->uploadCount || pTex->header.blockAddr < pXClass->textureNext)) {
        pTexture = pTex->pTexture;

        if (pXClass->textureNext + pTex->header.bitmapSize + pTex->header.paletteSize > pXClass->textureEnd) {
            pXClass->uploadCount++;
            pXClass->textureNext = pXClass->textureStart;
        }

        vram = pXClass->textureNext;
        clut = vram + pTex->header.bitmapSize;
        pXClass->textureNext = clut + pTex->header.paletteSize;

        XTexUploadTexAndPal(vram, pTex->psm, pTexture->width, pTexture->height, pTexture->pBitmap, clut, pTexture->pPalette, pTexture->numMipMaps);
        uploaded = 1;

        if (pTex->psm == SCE_GS_PSMT8 || pTex->psm == SCE_GS_PSMT4) {
            pTex->header.tex0_1 = SCE_GS_SET_TEX0(vram, MAX(1, pTexture->width / 64), pTex->psm, TexLog2(pTexture->width),
                    TexLog2(pTexture->height), 1, 0, clut, SCE_GS_PSMCT32, 0, 0, 1);
        } else {
            pTex->header.tex0_1 = SCE_GS_SET_TEX0(vram, MAX(1, pTexture->width / 64), pTex->psm, TexLog2(pTexture->width),
                    TexLog2(pTexture->height), 1, 0, 0, 0, 0, 0, 0);
        }

        pTex->header.blockAddr = vram;
        pTex->header.upload = pXClass->uploadCount;

        if (pXClass->renderState[X_AUTO_STATIC_TEXTURES]) {
            if (pXClass->textureNext < 0x4000) {
                pXClass->textureStart = pXClass->textureNext;
                pTex->header.upload = -16;
            }
        }
    }

    if (pFixupLocation) {
        pXClass->pCurrFixup->pFixup = (u64 *) pFixupLocation;
        pXClass->pCurrFixup->tex0 = pTex->header.tex0_1;
        pXClass->pCurrFixup++;

        if (*(pFixupLocation - 2) == SCE_GS_TEX1_1) {
            f32 newK;
            s32 intK;

            newK = globalK / gXClass.fovZScale;
            intK = newK;

            ((sceGsTex1 *) (pFixupLocation - 4))->L = globalL;
            ((sceGsTex1 *) (pFixupLocation - 4))->K = intK;
        }

        if (pTex->pTexture->numMipMaps && pTex->pTexture->width != pTex->pTexture->height) {
            u32 tbp1;
            u32 tbp2;
            u32 tbp3;
            u32 tw1;
            u32 tw2;
            u32 tw3;

            tbp1 = pTex->header.blockAddr + pTex->header.mipmapSize[0];
            tbp2 = tbp1 + pTex->header.mipmapSize[1];
            tbp3 = tbp2 + pTex->header.mipmapSize[2];

            tw1 = pTex->header.mipmapWidth[1];
            tw2 = pTex->header.mipmapWidth[2];
            tw3 = pTex->header.mipmapWidth[3];

            pFixupLocation += 4;
            pXClass->pCurrFixup->pFixup = (u64 *) pFixupLocation;
            pXClass->pCurrFixup->tex0 = (u64) tbp1 | ((u64) tw1 << 14) | ((u64) tbp2 << 20) | ((u64) tw2 << 34) | ((u64) tbp3 << 40)
                    | ((u64) tw3 << 54);
            pXClass->pCurrFixup++;
        }
    }

    return uploaded;
}

/*
================
XTexReserveVRAM

Takes a part of the video memory away from the textures, and returns its address in words
================
*/
u32 XTexReserveVRAM(u32 size)
{
    sXClass *pXClass = &gXClass;
    u32 vramReserved;

    vramReserved = pXClass->textureStart << 8;
    pXClass->textureStart += size >> 8;

    pXClass->uploadCount += 2;
    pXClass->textureNext = pXClass->textureStart;

    return vramReserved;
}

/*
================
XTexResetVRAM

Gives all such parts back
================
*/
void XTexResetVRAM(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->textureStart = pXClass->textureStartVRAM;
    pXClass->textureNext = pXClass->textureStart;

    pXClass->uploadCount += 2;
}
