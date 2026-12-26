// gfx_p2.h -- lists for the graphics hardware

#ifndef GFX_P2_H
#define GFX_P2_H

/*
================
GfxP2_Log2

The power of two that a size of a texture is, as the GS wants it. 0 for any other size
================
*/
static inline int GfxP2_Log2(s32 wd) // our name
{
    switch (wd) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    }

    return 0;
}

/*
================
GfxP2_LineVert

Adds an end of a line to the list, a point on the screen with its colour. All points in a row go into one GIF packet, as many as it takes
================
*/
static inline void GfxP2_LineVert(float sx, float sy, float sz, u8 r, u8 g, u8 b) // our name
{
    u64 *pDst;
    sGfxP2 *pGfxP2 = &gGfxP2;
    u64 *pGifTag;
    u64 nloop;
    u64 x;
    u64 y;
    u64 z;

    pDst = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->buffIdx];

    if (pGfxP2->gifTagIdx != -1) {
        pGifTag = (u64 *) &pGfxP2->pDmaBuff[pGfxP2->gifTagIdx];
    }

    if (pGfxP2->gifTagIdx == -1 || (*pGifTag & 0x7FFF) > 0x7FFC) {
        pGifTag = pDst;
        pGfxP2->gifTagIdx = pGfxP2->buffIdx;

        *pDst = SCE_GIF_SET_TAG(0, 0, 0, 0, 0, 2);
        pDst++;

        *pDst = SCE_GS_RGBAQ | (SCE_GS_XYZ2 << 4);
        pDst++;

        pGfxP2->buffIdx++;
    }

    *pDst = r | ((u64) g << 32);
    pDst++;
    *pDst = b;
    pDst++;

    x = (s32) (sx * 16.0f);
    y = (s32) (sy * 16.0f);
    z = (s32) ((1.0f - sz) * 16777215.0f);

    nloop = *pGifTag & 0x7FFF;
    nloop++;
    *pGifTag = (*pGifTag & 0xFFFFFFFFFFFF0000L) | nloop;

    *pDst = (x & 0xFFFF) | ((y & 0xFFFF) << 32);
    pDst++;
    *pDst = z;

    pGfxP2->buffIdx += 2;
}

#endif
