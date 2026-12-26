// TEXMGR.c -- the textures of the level: loading them from their resources, and where they are in the video memory

#include "common.h"
#include "texture/inc/texture.h"

static void TexMgrAddHead(sSTX *pSTX);
static void TexMgrDelete(sSTX *pSTX);

sTexMgrClass gTexMgrVar;

/*
================
TexMgrInit

Takes memory for the headers of the textures, those that stand still and the animated ones
================
*/
void TexMgrInit(void)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;

    MemFragPoolCreate(&pTexMgrVar->pSTXPool, 20, 0, sizeof(sSTX), 0);
    MemFragPoolCreate(&pTexMgrVar->pATXPool, 10, 0, sizeof(sATX), 0);
}

/*
================
TexMgrTerm

Frees it
================
*/
void TexMgrTerm(void)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;

    MemFragPoolDelete(&pTexMgrVar->pSTXPool);
    MemFragPoolDelete(&pTexMgrVar->pATXPool);
}

/*
================
TexMgrReset

Deletes all textures of the list. Their data belongs to the resources
================
*/
void TexMgrReset(void)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;

    while (pTexMgrVar->numSTXLoaded) {
        TexMgrDelete(pTexMgrVar->pHead);
    }
}

/*
================
STXConstructDaemon

Runs when a texture has been loaded: works out where in the video memory it goes, and the values for the GS's registers TEX0 and TEX1. Returns its
header, which is in the list of textures now
================
*/
void *STXConstructDaemon(void *pResource)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;    // our name
    sTexture *pTexture = pResource;    // our name
    sSTX *pSTX;
    u32 l;
    u32 k;
    u32 autoAddress;
    u32 bitMap;
    u32 paletteMap;    // our name

    autoAddress = 0;

    pSTX = MemFragCreate(pTexMgrVar->pSTXPool);

    pSTX->header.bSquare = false;
    if (pTexture->width == pTexture->height) {
        autoAddress = 1;
        pSTX->header.bSquare = true;
    }

    if (pTexture->numMipMaps == 0) {
        pSTX->header.bSquare = true;
    }

    switch (pTexture->pixelFormat) {
    case TEXTURE_PIXEL_FORMAT_RGBA32:
        pSTX->psm = SCE_GS_PSMCT32;
        // BUG: this is the table of pointers, not the pixels
        TexFixAlpha((sTextureRGBA32 *) pTexture->pBitmap, pTexture->width * pTexture->height);
        pTexture->pPalette = NULL;
        break;
    case TEXTURE_PIXEL_FORMAT_RGB24:
        pSTX->psm = SCE_GS_PSMCT24;
        pTexture->pPalette = NULL;
        break;
    case TEXTURE_PIXEL_FORMAT_RGBA16:
    case TEXTURE_PIXEL_FORMAT_RGB15:
        pSTX->psm = SCE_GS_PSMCT16;
        pTexture->pPalette = NULL;
        break;
    case TEXTURE_PIXEL_FORMAT_PAL8:
        TexFixAlpha((sTextureRGBA32 *) pTexture->pPalette, 256);
        pSTX->psm = SCE_GS_PSMT8;
        break;
    case TEXTURE_PIXEL_FORMAT_PAL4:
        TexFixAlpha((sTextureRGBA32 *) pTexture->pPalette, 16);
        pSTX->psm = SCE_GS_PSMT4;
        break;
    }

    bitMap = nextTexAddr >> 8;
    TexUploadToVRAM(&pSTX->header, (u128 **) pTexture->pBitmap, pSTX->psm, pTexture->width, pTexture->height, pTexture->numMipMaps);
    paletteMap = nextTexAddr >> 8;
    pSTX->header.bitmapSize = paletteMap - bitMap;

    TexUploadPalette(pSTX->psm, (u128 *) pTexture->pPalette);
    pSTX->header.paletteSize = (nextTexAddr >> 8) - paletteMap;

    pSTX->header.upload = -6;
    pSTX->header.blockAddr = 0;

    l = 1;
    k = 0xF90;

    if (pSTX->psm == SCE_GS_PSMT8 || pSTX->psm == SCE_GS_PSMT4) {
        pSTX->header.tex0_1 = SCE_GS_SET_TEX0(bitMap, MAX(1, pTexture->width / 64), pSTX->psm, TexLog2(pTexture->width), TexLog2(pTexture->height),
                1, 0, paletteMap, SCE_GS_PSMCT32, 0, 0, 1);
    } else {
        pSTX->header.tex0_1 = SCE_GS_SET_TEX0(bitMap, MAX(1, pTexture->width / 64), pSTX->psm, TexLog2(pTexture->width), TexLog2(pTexture->height),
                1, 0, 0, 0, 0, 0, 0);
    }

    if (pTexture->numMipMaps) {
        pSTX->header.tex1_1 = SCE_GS_SET_TEX1(0, pTexture->numMipMaps, 1, 4, autoAddress, l, k);
    } else {
        pSTX->header.tex1_1 = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, l, k);
    }

    pSTX->pTexture = pTexture;

    TexMgrAddHead(pSTX);

    return pSTX;
}

/*
================
TexMgrAddHead

Puts a texture in front of the list
================
*/
static void TexMgrAddHead(sSTX *pSTX)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;

    pSTX->pPrev = NULL;
    pSTX->pNext = pTexMgrVar->pHead;

    if (pTexMgrVar->pHead) {
        pTexMgrVar->pHead->pPrev = pSTX;
    }

    pTexMgrVar->pHead = pSTX;

    if (!pTexMgrVar->pTail) {
        pTexMgrVar->pTail = pSTX;
    }

    pTexMgrVar->numSTXLoaded++;
}

/*
================
TexMgrDelete

Takes a texture out of the list, and frees its header
================
*/
static void TexMgrDelete(sSTX *pSTX)
{
    sTexMgrClass *pTexMgrVar = &gTexMgrVar;

    if (pSTX->pPrev) {
        pSTX->pPrev->pNext = pSTX->pNext;
    }

    if (pSTX->pNext) {
        pSTX->pNext->pPrev = pSTX->pPrev;
    }

    if (pTexMgrVar->pHead == pSTX) {
        pTexMgrVar->pHead = pSTX->pNext;
    }

    if (pTexMgrVar->pTail == pSTX) {
        pTexMgrVar->pTail = pSTX->pPrev;
    }

    MemFragDelete(pTexMgrVar->pSTXPool, pSTX);
    pTexMgrVar->numSTXLoaded--;
}

/*
================
ATXConstructDaemon

Animated textures aren't there any more
================
*/
void *ATXConstructDaemon(void *pResource)
{
    return NULL;
}

/*
================
TexUploadToVRAM

Works out how much of the video memory a texture and its smaller versions take, and counts it for each format. Nothing is loaded here. A size that
isn't square or twice as wide as high, or the other way round, is rounded up
================
*/
void TexUploadToVRAM(sTexMgr *pMgr, u128 **ppTexData, u32 format, u32 width, u32 height, s32 mipmaps)
{
    u32 size;
    u32 wd;
    u32 ht;
    s32 i;

    for (i = 0; i <= mipmaps; i++) {
        wd = width;
        ht = height;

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
        } else if ((format == SCE_GS_PSMT8 || format == SCE_GS_PSMT4) && wd < ht) {
            wd = ht;
        }

        if (format == SCE_GS_PSMCT32 || format == SCE_GS_PSMCT24) {
            size = (((wd * ht) + 63) >> 6) << 8;
            nextTexAddr += size;
            tex32bitSize += size;
            tex32bitCount++;
            size = (((width * height) + 63) >> 6) << 8;
            tex32bitActualSize += size;
        } else if (format == SCE_GS_PSMT8) {
            size = (((wd * ht) + 255) >> 8) << 8;
            nextTexAddr += size;
            tex8bitSize += size;
            tex8bitCount++;
            size = (((width * height) + 255) >> 8) << 8;
            tex8bitActualSize += size;
        } else if (format == SCE_GS_PSMT4) {
            size = ((((wd * ht) >> 1) + 255) >> 8) << 8;
            nextTexAddr += size;
            tex4bitSize += size;
            tex4bitCount++;
            size = ((((width * height) >> 1) + 255) >> 8) << 8;
            tex4bitActualSize += size;
        } else {
            size = (((wd * ht) + 127) >> 7) << 8;
            nextTexAddr += size;
            tex16bitSize += size;
            tex16bitCount++;
            size = (((width * height) + 127) >> 7) << 8;
            tex16bitActualSize += size;
        }

        width >>= 1;
        height >>= 1;

        pMgr->mipmapSize[i] = size >> 8;
        pMgr->mipmapWidth[i] = MAX(wd >> 6, 1);
    }
}

/*
================
TexUploadPalette

Counts the video memory for the palette of a texture with 8 or 4 bits. Nothing is loaded here
================
*/
void TexUploadPalette(u32 format, u128 *pClutData)
{
    if (format == SCE_GS_PSMT8) {
        nextTexAddr += 1024;
    } else if (format == SCE_GS_PSMT4) {
        nextTexAddr += 256;
    }
}

/*
================
TexFixAlpha

guess: should halve the alpha of all pixels that have more than 128, which is the most that the GS knows
================
*/
void TexFixAlpha(sTextureRGBA32 *pData, u32 size)
{
    u8 alpha;    // our name

    while (size--) {
        alpha = pData->a;
        if (alpha > 128) {
            // BUG: pData never moves on, so only the first pixel is changed, and as often as it takes
            pData->a = alpha >> 1;
        }
    }
}
