// XSPRITE.c -- pictures on the screen

#include "common.h"

/*
================
XSprite

Draws a picture of any four corners in one colour, without the vector unit. The positions are pixels of the screen, and the depth is one of the
camera's space
================
*/
void XSprite(sXSprite *pSprite)
{
    sXClass *pXClass = &gXClass;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR vec2;
    u32 *pDma;
    u32 *pDmaStart;
    s32 texture;
    s32 alpha;
    s32 loop;

    if (pXClass->textureSet) {
        texture = 1;
    } else {
        texture = 0;
    }
    if (pXClass->renderState[X_BLEND]) {
        alpha = 1;
    } else {
        alpha = 0;
    }

    pDma = XRenderStateData();
    if (pDma) {
        XDMAAddCall(pDma);
    }

    pDma = pDmaStart = XMemAlloc(10 * 16);

    *(u64 *) pDma = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(5, 0, texture, 0, alpha, 0, 1, 0, 0), 0, 9);
    pDma += 2;

    *pDma++ = SCE_GS_RGBAQ | (SCE_GS_UV << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_UV << 12) | (SCE_GS_XYZ2 << 16)
            | (SCE_GS_UV << 20) | (SCE_GS_XYZ2 << 24) | (SCE_GS_UV << 28);
    *pDma++ = SCE_GS_XYZ2;

    *pDma++ = pSprite->r;
    *pDma++ = pSprite->g;
    *pDma++ = pSprite->b;
    *pDma++ = pSprite->a;

    for (loop = 0; loop < 4; loop++) {
        *pDma++ = (s32) (pSprite->texture[loop].x * 16.0f);
        *pDma++ = (s32) (pSprite->texture[loop].y * 16.0f);
        *pDma++ = 0;
        *pDma++ = 0;

        vec[0] = 0.0f;
        vec[1] = 0.0f;
        vec[2] = pSprite->pos[loop].z;
        vec[3] = 1.0f;
        sceVu0ApplyMatrix(vec, pXClass->projViewScreen, vec);
        vec[2] /= vec[3];
        sceVu0FTOI4Vector(vec2, vec);

        *pDma++ = (s32) ((pSprite->pos[loop].x + pXClass->offsetX - (pXClass->videoWidth >> 1)) * 16.0f);
        if (pXClass->interlace) {
            *pDma++ = (s32) ((pSprite->pos[loop].y * 0.5f + pXClass->offsetY - (pXClass->videoHeight >> 1)) * 16.0f);
        } else {
            *pDma++ = (s32) ((pSprite->pos[loop].y + pXClass->offsetY - (pXClass->videoHeight >> 1)) * 16.0f);
        }
        *pDma++ = vec2[2];
        *pDma++ = 0;
    }

    XDMAAddRefDirect(pDmaStart, 10);
}

/*
================
XSprite2

The same with a colour for each corner
================
*/
void XSprite2(sXSprite *pSprite, u32 *rgba)
{
    sXClass *pXClass = &gXClass;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR vec2;
    u32 *pDma;
    u32 *pDmaStart;
    s32 texture;
    s32 alpha;
    s32 loop;

    if (pXClass->textureSet) {
        texture = 1;
    } else {
        texture = 0;
    }
    if (pXClass->renderState[X_BLEND]) {
        alpha = 1;
    } else {
        alpha = 0;
    }

    pDma = XRenderStateData();
    if (pDma) {
        XDMAAddCall(pDma);
    }

    pDma = pDmaStart = XMemAlloc(13 * 16);

    *(u64 *) pDma = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(5, 1, texture, 0, alpha, 0, 1, 0, 0), 0, 12);
    pDma += 2;

    *pDma++ = SCE_GS_RGBAQ | (SCE_GS_UV << 4) | (SCE_GS_XYZ2 << 8) | (SCE_GS_RGBAQ << 12) | (SCE_GS_UV << 16)
            | (SCE_GS_XYZ2 << 20) | (SCE_GS_RGBAQ << 24) | (SCE_GS_UV << 28);
    *pDma++ = SCE_GS_XYZ2 | (SCE_GS_RGBAQ << 4) | (SCE_GS_UV << 8) | (SCE_GS_XYZ2 << 12);

    for (loop = 0; loop < 4; loop++) {
        *pDma++ = rgba[loop] & 0xFF;
        *pDma++ = (rgba[loop] >> 8) & 0xFF;
        *pDma++ = (rgba[loop] >> 16) & 0xFF;
        *pDma++ = (rgba[loop] >> 24) & 0xFF;

        *pDma++ = (s32) (pSprite->texture[loop].x * 16.0f);
        *pDma++ = (s32) (pSprite->texture[loop].y * 16.0f);
        *pDma++ = 0;
        *pDma++ = 0;

        vec[0] = 0.0f;
        vec[1] = 0.0f;
        vec[2] = pSprite->pos[loop].z;
        vec[3] = 1.0f;
        sceVu0ApplyMatrix(vec, pXClass->projViewScreen, vec);
        vec[2] /= vec[3];
        sceVu0FTOI4Vector(vec2, vec);

        *pDma++ = (s32) ((pSprite->pos[loop].x + pXClass->offsetX - (pXClass->videoWidth >> 1)) * 16.0f);
        if (pXClass->interlace) {
            *pDma++ = (s32) ((pSprite->pos[loop].y * 0.5f + pXClass->offsetY - (pXClass->videoHeight >> 1)) * 16.0f);
        } else {
            *pDma++ = (s32) ((pSprite->pos[loop].y + pXClass->offsetY - (pXClass->videoHeight >> 1)) * 16.0f);
        }
        *pDma++ = vec2[2];
        *pDma++ = 0;
    }

    XDMAAddRefDirect(pDmaStart, 13);
}
