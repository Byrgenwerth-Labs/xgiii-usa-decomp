// GFX_TEX.c -- which textures of the older drawing library are in the video memory

#include "common.h"

u32 nextTexAddr = 0x1E0000;
static u32 framecount = 0;
u32 tex4bitCount = 0;
u32 tex8bitCount = 0;
u32 tex16bitCount = 0;
u32 tex32bitCount = 0;
u32 tex4bitSize = 0;
u32 tex8bitSize = 0;
u32 tex16bitSize = 0;
u32 tex32bitSize = 0;
u32 tex4bitActualSize = 0;
u32 tex8bitActualSize = 0;
u32 tex16bitActualSize = 0;
u32 tex32bitActualSize = 0;
sGfxTexture *gpAnimTextures[64];
int gNumAnimTextures;

/*
================
GfxTex_Init

Starts with an empty video memory behind the pictures, and without animated textures
================
*/
void GfxTex_Init(void)
{
    nextTexAddr = 0x1E8000;
    gNumAnimTextures = 0;
    framecount = 0;
}

/*
================
GfxTex_Reset

Forgets all textures, and what was counted of them
================
*/
void GfxTex_Reset(void)
{
    nextTexAddr = 0x1E8000;
    gNumAnimTextures = 0;
    framecount = 0;

    tex4bitCount = 0;
    tex8bitCount = 0;
    tex16bitCount = 0;
    tex32bitCount = 0;

    tex4bitSize = 0;
    tex8bitSize = 0;
    tex16bitSize = 0;
    tex32bitSize = 0;

    tex4bitActualSize = 0;
    tex8bitActualSize = 0;
    tex16bitActualSize = 0;
    tex32bitActualSize = 0;
}

/*
================
GfxTex_Term

Does nothing
================
*/
void GfxTex_Term(void)
{
}

/*
================
GfxTex_Update

Once a picture: loads the frame of each animated texture that is due, in all its sizes. A frame stays for three pictures
================
*/
void GfxTex_Update(void)
{
    int i;
    int level;
    int mipLevels;
    sGfxTexture *pTexture;
    int frame;    // our name

    framecount++;

    for (i = 0; i < gNumAnimTextures; i++) {
        pTexture = gpAnimTextures[i];
        frame = (framecount / 3) % pTexture->frames;

        mipLevels = pTexture->flags & 0x1C;
        mipLevels >>= 2;

        for (level = 0; level <= mipLevels; level++) {
            GfxP2_LoadTexMip(pTexture->idxList[level] << 8, pTexture, level, frame);
        }
    }
}

/*
================
GfxTex_ManageTexture

Finds room in the video memory for all sizes of a texture and for its palette, and loads them if there is any left. The rest keeps their addresses
and counts what the textures take
================
*/
void GfxTex_ManageTexture(sGfxTexture *pTexture)
{
    s32 wd;
    s32 ht;
    u32 mipLevels;
    s32 level;
    u32 size;

    mipLevels = pTexture->flags & 0x1C;
    mipLevels >>= 2;

    level = 0;
    if (mipLevels != 0) {
        wd = pTexture->wd;
        if (pTexture->ht < wd) {
            wd = pTexture->ht;
        }

        while (wd > 4) {
            level++;
            wd >>= 1;
        }

        if (level < mipLevels) {
            mipLevels = level;
        }

        pTexture->flags &= ~0x1C;
        pTexture->flags |= mipLevels << 2;
    }

    for (level = 0; level <= mipLevels; level++) {
        wd = MAX(pTexture->wd >> level, 16);
        ht = MAX(pTexture->ht >> level, 8);

        while ((wd << 1) != ht && (wd >> 1) != ht && wd != ht) {
            if (wd < ht) {
                wd <<= 1;
            } else {
                ht <<= 1;
            }
        }

        if (wd == 16 && ht == 32) {
            wd = 32;
        } else if (wd == 32 && ht == 64 && pTexture->fmt == SCE_GS_PSMCT16) {
            if (mipLevels == 0) {
                pTexture->fmt = SCE_GS_PSMCT16S;
            } else {
                wd = 64;
                printf("Storing MIPMAP Level %d, 32x64 as 64x64\n", level);
            }
        } else if (pTexture->fmt == SCE_GS_PSMT8 || pTexture->fmt == SCE_GS_PSMT4) {
            if (wd < ht) {
                wd = ht;
            }
        }

        if (nextTexAddr <= 0x400000) {
            GfxP2_LoadTexMip(nextTexAddr, pTexture, level, 0);
        }

        pTexture->idxList[level] = nextTexAddr >> 8;

        if (pTexture->fmt == SCE_GS_PSMCT32 || pTexture->fmt == SCE_GS_PSMCT24) {
            size = ((wd * ht + 63) / 64) * 256;
            nextTexAddr += size;
            tex32bitSize += size;
            tex32bitCount++;
            size = ((pTexture->wd * pTexture->ht + 63) / 64) * 256;
            tex32bitActualSize += size;
        } else if (pTexture->fmt == SCE_GS_PSMT8) {
            size = ((wd * ht + 255) / 256) * 256;
            nextTexAddr += size;
            tex8bitSize += size;
            tex8bitCount++;
            size = ((pTexture->wd * pTexture->ht + 255) / 256) * 256;
            tex8bitActualSize += size;
        } else if (pTexture->fmt == SCE_GS_PSMT4) {
            size = ((((wd * ht) >> 1) + 255) / 256) * 256;
            nextTexAddr += size;
            tex4bitSize += size;
            tex4bitCount++;
            size = ((((pTexture->wd * pTexture->ht) >> 1) + 255) / 256) * 256;
            tex4bitActualSize += size;
        } else {
            size = ((wd * ht + 127) / 128) * 256;
            nextTexAddr += size;
            tex16bitSize += size;
            tex16bitCount++;
            size = ((pTexture->wd * pTexture->ht + 127) / 128) * 256;
            tex16bitActualSize += size;
        }
    }

    if (mipLevels != 0) {
        u64 miptbp;

        printf("MIP Levels %d\n", mipLevels);

        miptbp = (u64) pTexture->idxList[1] | ((u64) 1 << 14) | ((u64) pTexture->idxList[2] << 20)
                | ((u64) 1 << 34) | ((u64) pTexture->idxList[3] << 40) | ((u64) 1 << 54);
        pTexture->miptbp1L = miptbp & 0xFFFFFFFF;
        pTexture->miptbp1H = (miptbp >> 32) & 0xFFFFFFFF;

        if (mipLevels >= 4) {
            miptbp = (u64) pTexture->idxList[4] | ((u64) 1 << 14) | ((u64) pTexture->idxList[5] << 20)
                    | ((u64) 1 << 34) | ((u64) pTexture->idxList[6] << 40) | ((u64) 1 << 54);
            pTexture->miptbp2L = miptbp & 0xFFFFFFFF;
            pTexture->miptbp2H = (miptbp >> 32) & 0xFFFFFFFF;
        }
    }

    if (pTexture->fmt == SCE_GS_PSMT8) {
        sceGsLoadImage loadClut;

        if (nextTexAddr <= 0x400000) {
            sceGsSetDefLoadImage(&loadClut, nextTexAddr >> 8, 1, SCE_GS_PSMCT32, 0, 0, 16, 16);
            FlushCache(WRITEBACK_DCACHE);
            sceGsExecLoadImage(&loadClut, (u_long128 *) pTexture->pClut);
        }

        pTexture->clutVramAddr = nextTexAddr >> 8;
        nextTexAddr += 1024;
    } else if (pTexture->fmt == SCE_GS_PSMT4) {
        sceGsLoadImage loadClut;

        if (nextTexAddr <= 0x400000) {
            sceGsSetDefLoadImage(&loadClut, nextTexAddr >> 8, 1, SCE_GS_PSMCT32, 0, 0, 8, 2);
            FlushCache(WRITEBACK_DCACHE);
            sceGsExecLoadImage(&loadClut, (u_long128 *) pTexture->pClut);
        }

        pTexture->clutVramAddr = nextTexAddr >> 8;
        nextTexAddr += 256;
    }

    if (pTexture->frames > 1) {
        gpAnimTextures[gNumAnimTextures] = pTexture;
        gNumAnimTextures++;
    }
}

/*
================
TEXConstructDaemon

Runs when a texture has been loaded
================
*/
void *TEXConstructDaemon(void *pResource)
{
    GfxTex_ManageTexture((sGfxTexture *) pResource);

    return pResource;
}
