// GFX_P2.c -- the older drawing library: a list of data for the GS, two pictures that take turns, and textures

#include "common.h"
#include "gfx/inc/gfx_p2.h"

static void GfxP2_RenderDmaSendActual(void);

sGfxTexture *gLastTex = NULL;
u8 gR = 0;
u8 gB = 0;
u8 gG = 0;
u32 zWriteEnabled = 0;
sceGsDBuff gGfxP2_DBuff;
sGfxP2 gGfxP2;
u32 timeStart;
u32 timeDMA1;
u32 timeDMA2;
u32 timeVIF1;
u32 timeVU1;
u32 timeGIF;
u32 swapTime0;
u32 swapTime1;
u32 swapTime2;
u128 *gpGfx_DmaBuff0;
u128 *gpGfx_DmaBuff1;

/*
================
GfxP2_Init

Resets the graphics hardware, sets up two pictures of this size that take turns, and takes memory for the two lists and for textures
================
*/
void GfxP2_Init(s32 wd, s32 ht)
{
    sGfxP2 *pGfxP2 = &gGfxP2;

    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);

    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);

    sceGsSetDefDBuff(&gGfxP2_DBuff, SCE_GS_PSMCT32, wd, ht, 3, SCE_GS_PSMZ32, SCE_GS_CLEAR);

    pGfxP2->ht = ht;
    pGfxP2->wd = wd;

    sceGsSetDefClear(&gGfxP2_DBuff.clear0, 3, 2048 - wd / 2, 2048 - ht / 2, wd, ht, gR, gG, gB, 255, 1);
    sceGsSetDefClear(&gGfxP2_DBuff.clear1, 3, 2048 - wd / 2, 2048 - ht / 2, wd, ht, gR, gG, gB, 255, 1);

    MemBlockAllocLo((memHandle *) &gpGfx_DmaBuff0, 0x10000);
    MemBlockAllocLo((memHandle *) &gpGfx_DmaBuff1, 0x10000);

    pGfxP2->pDmaBuff = gpGfx_DmaBuff0;
    pGfxP2->buffIdx = 0;
    pGfxP2->gifTagIdx = 0;

    MemBlockAllocLo((memHandle *) &pGfxP2->pTexBuff, 0x40000);

    pGfxP2->pDmaGif = sceDmaGetChan(SCE_DMA_GIF);

    pGfxP2->currTexAddr = pGfxP2->ht * pGfxP2->wd * 12;
}

/*
================
GfxP2_Term

Frees that memory
================
*/
void GfxP2_Term(void)
{
    sGfxP2 *pGfxP2 = &gGfxP2;

    // BUG: the three come from MemBlockAllocLo, not from malloc
    free(gpGfx_DmaBuff0);
    free(gpGfx_DmaBuff1);
    free(pGfxP2->pTexBuff);
}

/*
================
GfxP2_BeginScene

Starts a picture
================
*/
void GfxP2_BeginScene(void)
{
    zWriteEnabled = 0;
}

/*
================
GfxP2_EndScene

Marks the last packet of the list as the end
================
*/
void GfxP2_EndScene(void)
{
    sGfxP2 *pGfxP2 = &gGfxP2;
    u64 *pGifTag;

    if (pGfxP2->gifTagIdx != -1) {
        pGifTag = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->gifTagIdx];
    } else {
        pGifTag = (u64 *) pGfxP2->pDmaBuff;
    }

    *pGifTag |= 0x8000;

    gLastTex = NULL;
}

/*
================
GfxP2_SwapBuffers

Sends the list, waits for the next field and shows the picture that was drawn. In every other field the picture is moved by half a line
================
*/
void GfxP2_SwapBuffers(void)
{
    s32 i;
    sRdr *pRdr = &gRdr;

    swapTime0 = *T0_COUNT;

    sceGsSyncPath(0, 0);

    GfxP2_RenderDmaSendActual();
    sceGsSyncPath(0, 0);

    i = sceGsSyncV(0) ^ 1;
    gGfxP2.halfOffset = i;

    if (pRdr->frameNumber & 1) {
        sceGsSetHalfOffset(&gGfxP2_DBuff.draw1, 2048, 2048, i);
    } else {
        sceGsSetHalfOffset(&gGfxP2_DBuff.draw0, 2048, 2048, i);
    }

    swapTime1 = *T0_COUNT;

    sceGsSwapDBuff(&gGfxP2_DBuff, pRdr->frameNumber);

    swapTime2 = *T0_COUNT;

    swapTime2 -= swapTime1;
    swapTime1 -= swapTime0;
}

/*
================
GfxP2_RenderDmaSend

Does nothing any more
================
*/
void GfxP2_RenderDmaSend(void)
{
}

/*
================
GfxP2_RenderDmaSendActual

Sends the list, if there is more in it than the settings at its start, and goes on with the other one
================
*/
static void GfxP2_RenderDmaSendActual(void)
{
    sGfxP2 *pGfxP2 = &gGfxP2;

    GfxP2_EndScene();

    if (pGfxP2->pDmaBuff != gpGfx_DmaBuff0) {
        pGfxP2->pDmaBuff = gpGfx_DmaBuff0;
        if (pGfxP2->buffIdx > 5) {
            FlushCache(WRITEBACK_DCACHE);
            sceDmaSendN(pGfxP2->pDmaGif, gpGfx_DmaBuff1, pGfxP2->buffIdx);
        }
    } else {
        pGfxP2->pDmaBuff = gpGfx_DmaBuff1;
        if (pGfxP2->buffIdx > 5) {
            FlushCache(WRITEBACK_DCACHE);
            sceDmaSendN(pGfxP2->pDmaGif, gpGfx_DmaBuff0, pGfxP2->buffIdx);
        }
    }

    pGfxP2->buffIdx = 0;
    pGfxP2->gifTagIdx = -1;
}

/*
================
GfxP2_LoadTexMip

Loads one size of a texture, of one of its frames, to this address of the video memory, and waits until it is there
================
*/
void GfxP2_LoadTexMip(u32 texAddr, sGfxTexture *pGfxTex, s32 level, s32 frame)
{
    sceGsLoadImage loadImage;

    sceGsSetDefLoadImage(&loadImage, texAddr >> 8, MAX((pGfxTex->wd >> level) / 64, 1), pGfxTex->fmt, 0, 0,
            pGfxTex->wd >> level, pGfxTex->ht >> level);

    FlushCache(WRITEBACK_DCACHE);

    {
        u8 **ppTex = &pGfxTex->pBitmapList;

        ppTex += frame * 7 + level;

        sceGsExecLoadImage(&loadImage, (u_long128 *) *ppTex);
    }

    sceGsSyncPath(0, 0);
}

/*
================
GfxP2_LoadTex

Loads the first frame of a texture in its full size
================
*/
void GfxP2_LoadTex(u32 texAddr, sGfxTexture *pGfxTex)
{
    GfxP2_LoadTexMip(texAddr, pGfxTex, 0, 0);
}

/*
================
GfxP2_DefRenderState

Sets the defaults: the part of the picture that is drawn to, the smoothing of textures, and the tests
================
*/
void GfxP2_DefRenderState(void)
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

    *pDst = SCE_GIF_SET_TAG(3, 0, 0, 0, 0, 1);
    pDst++;

    *pDst = 0xEE;
    pDst++;

    *pDst = 3 | (637 << 16) | ((u64) 3 << 32) | ((u64) 253 << 48);
    pDst++;
    *pDst = SCE_GS_SCISSOR_1;
    pDst++;

    *pDst = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    pDst++;
    *pDst = SCE_GS_TEX1_1;
    pDst++;

    *pDst = 0x703F6;
    pDst++;
    *pDst = SCE_GS_TEST_1;

    pGfxP2->buffIdx += 4;
    pGfxP2->gifTagIdx = -1;
}

/*
================
GfxP2_Scissor

Sets the part of the picture that is drawn to, and with it the default smoothing of textures and test of the depth
================
*/
void GfxP2_Scissor(int x1, int y1, int x2, int y2)
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

    *pDst = SCE_GIF_SET_TAG(3, 0, 0, 0, 0, 1);
    pDst++;

    *pDst = 0xEE;
    pDst++;

    *pDst = x1 | (x2 << 16) | ((u64) y1 << 32) | ((u64) y2 << 48);
    pDst++;
    *pDst = SCE_GS_SCISSOR_1;
    pDst++;

    *pDst = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    pDst++;
    *pDst = SCE_GS_TEX1_1;
    pDst++;

    *pDst = 0x70000;
    pDst++;
    *pDst = SCE_GS_TEST_1;

    pGfxP2->buffIdx += 4;
    pGfxP2->gifTagIdx = -1;
}

/*
================
GfxP2_Tex

Sets the texture, for triangles that are blended by its alpha
================
*/
void GfxP2_Tex(sGfxTexture *pTex)
{
    int tcc;
    int fmt;
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    if (pTex != gLastTex) {
        gLastTex = pTex;

        tcc = 1;
        fmt = pTex->fmt;

        pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 2);
        pDst++;
        *pDst = 0xE0;
        pDst++;

        *pDst = SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0);
        pDst++;
        *pDst = 0;
        pDst++;

        *pDst = 0;
        pDst++;
        *pDst = SCE_GS_PABE_1;
        pDst++;

        pGfxP2->buffIdx += 3;

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 2);
        pDst++;
        *pDst = 0x6E;
        pDst++;

        *pDst = 9;
        pDst++;
        *pDst = SCE_GS_ALPHA_1;
        pDst++;

        if (pTex->fmt == SCE_GS_PSMT8 || pTex->fmt == SCE_GS_PSMT4) {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), tcc, 0,
                    pTex->clutVramAddr, SCE_GS_PSMCT32, 0, 0, 1);
        } else {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), tcc, 0, 0, 0, 0, 0, 0);
        }
        pDst++;
        *pDst = 0;

        pGfxP2->buffIdx += 3;
        pGfxP2->gifTagIdx = -1;
    }
}

/*
================
GfxP2_TexExt

The same with a choice: bit 0 of attrib is for smooth shading and bit 1 for blending, and the bits 0 to 2 of alphaType say how it is blended: added,
subtracted or mixed
================
*/
void GfxP2_TexExt(sGfxTexture *pTex, s32 attrib, s32 alphaType)
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;
    int alpha;

    if (pTex != gLastTex) {
        gLastTex = pTex;

        if (attrib & 2) {
            alpha = 1;
        } else {
            alpha = 0;
        }

        pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 2);
        pDst++;
        *pDst = 0xE0;
        pDst++;

        *pDst = SCE_GS_SET_PRIM(3, attrib & 1, 1, 0, alpha, 0, 0, 0, 0);
        pDst++;
        *pDst = 0;
        pDst++;

        *pDst = 0;
        pDst++;
        *pDst = SCE_GS_PABE_1;
        pDst++;

        pGfxP2->buffIdx += 3;

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 3);
        pDst++;
        *pDst = 0xE6E;
        pDst++;

        if (alpha) {
            if (alphaType & 1) {
                *pDst = 0x7F00000029L;
            } else if (alphaType & 2) {
                *pDst = 0x7F000000A1L;
            } else if (alphaType & 4) {
                *pDst = 0x3F00000021L;
            } else {
                *pDst = 0x3F00000021L;
            }
        } else {
            *pDst = 0x3F00000029L;
        }
        pDst++;
        *pDst = SCE_GS_ALPHA_1;
        pDst++;

        if (pTex->fmt == SCE_GS_PSMT8 || pTex->fmt == SCE_GS_PSMT4) {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), pTex->fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), 1, 0,
                    pTex->clutVramAddr, SCE_GS_PSMCT32, 0, 0, 1);
        } else {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), pTex->fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht),
                    1, 0, 0, 0, 0, 0, 0);
        }
        pDst++;
        *pDst = 0;
        pDst++;

        *pDst = 0x703F6;
        pDst++;
        *pDst = SCE_GS_TEST_1;

        pGfxP2->buffIdx += 4;
        pGfxP2->gifTagIdx = -1;
    }
}

/*
================
GfxP2_TexFX

The same for effects. The bits of attrib: 1 adds, 2 subtracts, 4 repeats the texture behind its edges, and 5 draws with another test of alpha
================
*/
void GfxP2_TexFX(sGfxTexture *pTex, u32 attrib)
{
    int fmt;
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    if (pTex != gLastTex) {
        gLastTex = pTex;

        pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 4);
        pDst++;
        *pDst = 0xEEE0;
        pDst++;

        *pDst = SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0);

        fmt = pTex->fmt;

        pDst++;
        *pDst = 0;
        pDst++;

        *pDst = 0;
        pDst++;
        *pDst = SCE_GS_PABE_1;
        pDst++;

        if (attrib & 0x10) {
            *pDst = 0;
        } else {
            *pDst = 5;
        }
        pDst++;
        *pDst = SCE_GS_CLAMP_1;
        pDst++;

        if (attrib & 0x20) {
            *pDst = 0x73017;
        } else {
            *pDst = 0x703F7;
        }
        pDst++;
        *pDst = SCE_GS_TEST_1;
        pDst++;

        pGfxP2->buffIdx += 5;

        *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 2);
        pDst++;
        *pDst = 0x6E;
        pDst++;

        if (attrib & 2) {
            *pDst = 0x8000000029L;
        } else if (attrib & 4) {
            *pDst = 0x80000000A1L;
        } else if (attrib & 0x20) {
            *pDst = 1;
        } else {
            *pDst = 9;
        }
        pDst++;
        *pDst = SCE_GS_ALPHA_1;
        pDst++;

        if (pTex->fmt == SCE_GS_PSMT8 || pTex->fmt == SCE_GS_PSMT4) {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), 1, 0,
                    pTex->clutVramAddr, SCE_GS_PSMCT32, 0, 0, 1);
        } else {
            *pDst = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), 1, 0, 0, 0, 0, 0, 0);
        }
        pDst++;
        *pDst = 0;

        pGfxP2->buffIdx += 3;
        pGfxP2->gifTagIdx = -1;
    }
}

/*
================
GfxP2_ZWriteEnable

From here on the depth is written
================
*/
void GfxP2_ZWriteEnable(void)
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

    *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 1);
    pDst++;
    *pDst = 0xE;
    pDst++;

    *pDst = 0x010000A0;
    pDst++;
    *pDst = SCE_GS_ZBUF_1;

    pGfxP2->buffIdx += 2;
    pGfxP2->gifTagIdx = -1;
    zWriteEnabled = 1;
}

/*
================
GfxP2_ZWriteDisable

From here on the depth isn't written
================
*/
void GfxP2_ZWriteDisable(void)
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;

    pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

    *pDst = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 1);
    pDst++;
    *pDst = 0xE;
    pDst++;

    *pDst = 0x1010000A0UL;
    pDst++;
    *pDst = SCE_GS_ZBUF_1;

    pGfxP2->buffIdx += 2;
    pGfxP2->gifTagIdx = -1;
    zWriteEnabled = 0;
}
