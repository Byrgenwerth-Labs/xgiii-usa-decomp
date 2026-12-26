// DMA.c -- lists of data for the drawing of text and other flat things

#include "common.h"
#include "x/inc/xrenderstate.inl"

static f32 *pFirstVertex = NULL;
static u32 vertexCount = 0;
static sSTX *pCurrStx = NULL;
static sDMAblock *pHouseKeeping = NULL;

/*
================
DMAOpen

Starts a list of qwc quadwords, with room for the headers in between: in memory of its own, which stays until DMAFreeBlock, or in the memory of
this frame. No vertex and no texture is set
================
*/
sDMAblock *DMAOpen(u32 qwc, u32 allocate)
{
    u32 extras;
    sDMAblock *pBlock = NULL;
    sDMAtag *pTag;

    extras = 3;

    if (qwc > 256) {
        extras = qwc / 384 * 2 + 4;
    }

    if (allocate) {
        MemBlockAllocLo((memHandle *) &pBlock, (qwc + extras) * 16 + sizeof(sDMAblock));
        pBlock->pChain = pHouseKeeping;
        pHouseKeeping = pBlock;
        pCurrStx = NULL;

        pBlock->fixups.entries = 0;
        pBlock->fixups.maxEntries = 10;
        pBlock->fixups.pFixups = NULL;
        pBlock->allocated = 1;

        MemBlockAllocLo((memHandle *) &pBlock->fixups.pFixups, 10 * sizeof(sDMAFixup));
    } else {
        pBlock = XMemAlloc((qwc + extras) * 16 + sizeof(sDMAblock));
        pBlock->pChain = NULL;
        pBlock->allocated = 0;
    }

    pTag = &pBlock->tag;

    pTag->qwc = 0;
    pTag->mark = 0;
    pTag->id = 0x60;
    pTag->next = pTag + 1;

    *(u32 *) &pTag->vif[0] = 0x01000404;
    *(u32 *) &pTag->vif[1] = 0x6C008000;

    pFirstVertex = NULL;
    vertexCount = 0;
    pCurrStx = NULL;

    pBlock->pCurrVif = &pBlock->tag.vif[1];
    pBlock->maxQwc = qwc + extras - 1;
    pBlock->chunkQwc = 0;
    pBlock->totalQwc = 0;
    pBlock->vifQwc = 0;
    pBlock->deletable = 0;

    return pBlock;
}

/*
================
DMAAdd

Room for qwc more quadwords in the list. One unpack command takes 256 of them at most: then another one is put in between, and after 384 the vector
unit is started before that
================
*/
u128 *DMAAdd(sDMAblock *pBlock, u32 qwc)
{
    u128 *pResult;
    sVIFcode *pVif;

    pResult = pBlock->tag.next;

    if (pBlock->chunkQwc <= 256) {
        if (pBlock->chunkQwc + qwc > 256) {
            pBlock->pCurrVif->num = pBlock->chunkQwc;
            *pResult = 0;

            pVif = (sVIFcode *) pResult + 3;
            *(u32 *) pVif = 0x6C000000 | (pBlock->chunkQwc | 0x8000);
            pBlock->pCurrVif = pVif;
            pResult++;
            pBlock->totalQwc++;
            pBlock->vifQwc = 0;
        }
    } else if (pBlock->chunkQwc < 384) {
        if (pBlock->chunkQwc + qwc >= 384) {
            *pResult = 0;
            pResult++;
            pBlock->totalQwc++;
            pBlock->vifQwc++;
            pBlock->pCurrVif->num = pBlock->vifQwc;

            *pResult = 0;
            pVif = (sVIFcode *) pResult + 1;
            pVif->immediate = 0;
            pVif->num = 0;
            pVif->CMD = 0x14;

            pVif = (sVIFcode *) pResult + 3;
            *(u32 *) pVif = 0x6C008000;
            pBlock->pCurrVif = pVif;
            pResult++;
            pBlock->totalQwc++;
            pBlock->vifQwc = 0;
            pBlock->chunkQwc = 0;
            DMAFontCloseString(pBlock);
        }
    }

    pBlock->chunkQwc += qwc;
    pBlock->totalQwc += qwc;
    pBlock->vifQwc += qwc;

    pBlock->tag.next = pResult + qwc;

    return pResult;
}

/*
================
DMAClose

Ends the list: the vector unit is started for what is in it, and the DMA tag gets the length
================
*/
void DMAClose(sDMAblock *pBlock)
{
    u128 *pTerminate;
    sVIFcode *pVif;

    if (pBlock->chunkQwc == 0) {
        *(u32 *) pBlock->pCurrVif = 0;
        pBlock->tag.qwc = pBlock->totalQwc;
    } else {
        pTerminate = DMAAdd(pBlock, 1);
        *pTerminate = 0;

        if (pBlock->vifQwc == 0) {
            *(u32 *) pBlock->pCurrVif = 0;

            pVif = pBlock->pCurrVif;
            pVif -= 2;
            pVif->immediate = 0;
            pVif->num = 0;
            pVif->CMD = 0x14;
        } else {
            pVif = pBlock->pCurrVif;
            pVif->num = pBlock->vifQwc;

            pTerminate++;
            pVif = (sVIFcode *) pTerminate;
            pBlock->totalQwc++;

            *(u32 *) pVif++ = 0;
            pVif->immediate = 0;
            pVif->num = 0;
            pVif->CMD = 0x14;
            pVif++;

            *(u32 *) pVif++ = 0;
            *(u32 *) pVif++ = 0;
        }

        pBlock->tag.qwc = pBlock->totalQwc;
    }
}

/*
================
DMASendBlock

Adds the list to those of this frame, after the textures that it uses have been loaded to the video memory
================
*/
void DMASendBlock(sDMAblock *pBlock)
{
    int i;
    sDMAFixup *pFixup;
    s32 uploads;

    uploads = 0;

    if (pBlock->allocated) {
        for (i = 0, pFixup = pBlock->fixups.pFixups; i < pBlock->fixups.entries; i++, pFixup++) {
            uploads += XTexEnsureResident(pFixup->pSTX, pFixup->pFixup);
        }
    }

    if (uploads > 0) {
        XTexFlush();
    }

    XDMAAddCall(&pBlock->tag);
}

/*
================
DMAFreeBlock

Gives a list up that has memory of its own. DMAHouseKeeping frees it two frames later, when it isn't being sent any more
================
*/
void DMAFreeBlock(sDMAblock **ppBlock)
{
    (*ppBlock)->deletable = 2;
    *ppBlock = NULL;
}

/*
================
DMAHouseKeeping

Frees the lists that DMAFreeBlock gave up, one frame after the last one. Runs once in each frame
================
*/
void DMAHouseKeeping(void)
{
    sDMAblock **ppBlock = &pHouseKeeping;
    sDMAblock *pBlock;

    while ((pBlock = *ppBlock)) {
        if (pBlock->deletable == 1) {
            if (pBlock->allocated) {
                MemBlockFree((memHandle *) &pBlock->fixups.pFixups);
            }

            pBlock = pBlock->pChain;
            MemBlockFree((memHandle *) ppBlock);
            *ppBlock = pBlock;
        } else {
            if (pBlock->deletable == 2) {
                pBlock->deletable = 1;
            }

            ppBlock = &(*ppBlock)->pChain;
        }
    }
}

/*
================
DMAFontSetPosition

Adds a point with a depth. Between the fields of an interlaced picture it is half as high
================
*/
void DMAFontSetPosition(sDMAblock *pBlock, f32 x, f32 y, f32 z)
{
    f32 *pData;
    sXClass *pXClass = &gXClass;

    pData = (f32 *) DMAAdd(pBlock, 1);
    *pData++ = x;

    if (pXClass->interlace) {
        *pData++ = y;
    } else {
        *pData++ = y * 2.0f;
    }

    *pData++ = 1.0f / z * 16777215.0f;
    *(u32 *) pData = XCMD_LOAD_OFFSET;
}

/*
================
DMAFontSetFiltering

Sets how textures are smoothed
================
*/
void DMAFontSetFiltering(sDMAblock *pBlock, eFilterMode mode)
{
    u32 *pData;

    DMAFontCloseString(pBlock);

    pData = (u32 *) DMAAdd(pBlock, 1);

    switch (mode) {
    case UNFILTERED:
        *pData++ = 0;
        break;
    case BILINEAR_FILTERED:
        *pData++ = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
        break;
    case TRILINEAR_MIPMAPPED:
        *pData++ = SCE_GS_SET_TEX1(0, 3, 1, 5, 0, 0, 0);
        break;
    }

    *pData++ = 0;
    *pData++ = SCE_GS_TEX1_1;
    *pData = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetColour

Sets the colour of the points that follow
================
*/
void DMAFontSetColour(sDMAblock *pBlock, f32 r, f32 g, f32 b, f32 a)
{
    f32 *pData;
    u32 data;

    DMAFontCloseString(pBlock);

    pData = (f32 *) DMAAdd(pBlock, 1);
    *pData++ = r;
    *pData++ = g;

    data = *(u32 *) &b;
    data &= 0xFFFF0000;
    *(u32 *) pData++ = data;

    data = *(u32 *) &a;
    data &= 0xFFFF0000;
    data |= XCMD_LOADLIGHTDATA;
    *(u32 *) pData = data;
}

/*
================
DMAFontSetBlendMode

Sets how what is drawn is blended with what is there, with the values of the GS's register ALPHA
================
*/
void DMAFontSetBlendMode(sDMAblock *pBlock, u8 a, u8 b, u8 c, u8 d, u8 fix)
{
    u32 *pData;

    DMAFontCloseString(pBlock);

    pData = (u32 *) DMAAdd(pBlock, 1);
    *pData++ = a | (b << 2) | (c << 4) | (d << 6);
    *pData++ = fix;
    *pData++ = SCE_GS_ALPHA_1;
    *pData = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetScreenData

Sets how the vector unit turns points into those of the screen
================
*/
void DMAFontSetScreenData(sDMAblock *pBlock, sXScreenData *pInput)
{
    sXScreenData *pData;

    DMAFontCloseString(pBlock);

    pData = (sXScreenData *) DMAAdd(pBlock, 2);
    *pData = *pInput;
}

/*
================
DMAAddFixup

Notes a place in the list that needs a texture's address in the video memory. It is filled in when the list is sent
================
*/
void DMAAddFixup(sDMAblock *pBlock, sSTX *pSTX, u32 *pFixup)
{
    sDMAFixup *pNew;

    if (pBlock->fixups.entries + 1 >= pBlock->fixups.maxEntries) {
        pBlock->fixups.maxEntries += 16;
        MemBlockGrow((memHandle) pBlock->fixups.pFixups, pBlock->fixups.maxEntries * sizeof(sDMAFixup));
    }

    pNew = &pBlock->fixups.pFixups[pBlock->fixups.entries];
    pNew->pFixup = pFixup;
    pNew->pSTX = pSTX;
    pBlock->fixups.entries++;
}

/*
================
DMAFontSetTexture

Sets the texture, if it isn't set already. A list with memory of its own gets the address when it is sent, any other now
================
*/
void DMAFontSetTexture(sDMAblock *pBlock, sSTX *pSTX)
{
    sXRegister *pData;

    if (pSTX != pCurrStx) {
        DMAFontCloseString(pBlock);

        pData = (sXRegister *) DMAAdd(pBlock, 1);

        if (pBlock->allocated) {
            DMAAddFixup(pBlock, pSTX, (u32 *) pData);
        } else {
            if (XTexEnsureResident(pSTX, NULL)) {
                XTexFlush();
            }

            pData->val.value = pSTX->header.tex0_1;
        }

        pData->reg_num = SCE_GS_TEX0_1;
        pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;

        pCurrStx = pSTX;
    }
}

/*
================
DMAFontSetTexture1

Sets how the texture is smoothed, as the texture itself says
================
*/
void DMAFontSetTexture1(sDMAblock *pBlock, sSTX *pSTX)
{
    sXRegister *pData;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);

    pData->val.value = pSTX->header.tex1_1;
    pData->reg_num = SCE_GS_TEX1_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetVertex

Adds a point with its place in the texture. Between the fields of an interlaced picture it is half as high
================
*/
void DMAFontSetVertex(sDMAblock *pBlock, f32 x, f32 y, f32 u, f32 v)
{
    f32 *pData;
    sXClass *pXClass = &gXClass;

    pData = (f32 *) DMAAdd(pBlock, 1);

    *pData++ = x;

    if (pXClass->interlace) {
        *pData++ = y;
    } else {
        *pData++ = y * 2.0f;
    }

    *pData++ = u;
    *(s32 *) pData = v;

    if (!pFirstVertex) {
        vertexCount = 0;
        pFirstVertex = pData;
    }

    vertexCount++;
}

/*
================
DMAFontSetTestMode

Sets the tests of alpha and depth, with a value for the GS's register TEST
================
*/
void DMAFontSetTestMode(sDMAblock *pBlock, u32 mode)
{
    sXRegister *pData;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);

    pData->val.hl.value_lo = mode;
    pData->val.hl.value_hi = 0;
    pData->reg_num = SCE_GS_TEST_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetClampMode

Sets what is behind the edges of a texture, with a value for the GS's register CLAMP
================
*/
void DMAFontSetClampMode(sDMAblock *pBlock, u32 mode)
{
    sXRegister *pData;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);

    pData->val.hl.value_lo = mode;
    pData->val.hl.value_hi = 0;
    pData->reg_num = SCE_GS_CLAMP_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetScissor

Sets the part of the screen that is drawn to. Its edges are moved into the screen
================
*/
void DMAFontSetScissor(sDMAblock *pBlock, s32 tlX, s32 tlY, s32 brX, s32 brY)
{
    sXRegister *pData;
    sXClass *pXClass = &gXClass;

    DMAFontCloseString(pBlock);

    if (tlX < 0) {
        tlX = 0;
    }
    if (tlY < 0) {
        tlY = 0;
    }
    if (brX > 639) {
        brX = 639;
    }
    if (brY > 255) {
        brY = 255;
    }
    if (tlX > 639) {
        tlX = 639;
    }
    if (tlY > 255) {
        tlY = 255;
    }
    if (brX < 0) {
        brX = 0;
    }
    if (brY < 0) {
        brY = 0;
    }

    if (!pXClass->interlace) {
        tlY *= 2;
        brY *= 2;
    }

    pData = (sXRegister *) DMAAdd(pBlock, 1);
    pData->val.hl.value_lo = (brX << 16) + tlX;
    pData->val.hl.value_hi = (brY << 16) + tlY;
    pData->reg_num = SCE_GS_SCISSOR_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;

    XScissor(tlX, tlY, brX - tlX - 1, brY - tlY - 1);
}

/*
================
DMAFontSetZBufMode

Sets whether the depth is written: not, when mode is the value of the GS's register ZBUF without it
================
*/
void DMAFontSetZBufMode(sDMAblock *pBlock, u64 mode)
{
    sXRegister *pData;
    sXClass *pXClass = &gXClass;
    u64 regdata;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);

    switch (pXClass->depthBufferFormat) {
    default:
    case X_32BIT:
        regdata = 0;
        break;
    case X_24BIT:
        regdata = 0x1000000;
        break;
    case X_16BIT:
        if (pXClass->frameBufferFormat == X_16BIT) {
            regdata = 0xA000000;
        } else {
            regdata = 0x2000000;
        }
        break;
    }

    regdata |= pXClass->currDepthPointer >> 5;
    if (mode == 0x1000000A0L) {
        regdata |= 0x100000000L;
    }
    pData->val.value = regdata;
    pData->reg_num = SCE_GS_ZBUF_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontSetFrame

Sets the picture that is drawn to, with a value for the GS's register FRAME, and which bits of it are left alone
================
*/
void DMAFontSetFrame(sDMAblock *pBlock, u32 mode, u32 fbmsk)
{
    sXRegister *pData;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);

    pData->val.hl.value_lo = mode;
    pData->val.hl.value_hi = fbmsk;
    pData->reg_num = SCE_GS_FRAME_1;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontTextureFlush

Has the GS read the texture again
================
*/
void DMAFontTextureFlush(sDMAblock *pBlock)
{
    sXRegister *pData;

    DMAFontCloseString(pBlock);

    pData = (sXRegister *) DMAAdd(pBlock, 1);
    pData->val.hl.value_lo = 0;
    pData->val.hl.value_hi = 0;
    pData->reg_num = SCE_GS_TEXFLUSH;
    pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;
}

/*
================
DMAFontCloseString

Ends a row of points: the first one gets their number. The next point begins a new row
================
*/
void DMAFontCloseString(sDMAblock *pBlock)
{
    f32 *pData = pFirstVertex;
    f32 newV;

    if (pData) {
        newV = *(s32 *) pData;
        *pData = newV;
        *(s16 *) pData = -vertexCount;
    }

    pFirstVertex = NULL;
}

/*
================
DMAHUDSetSprite

Adds a rectangle: two points of the screen with their places in the texture
================
*/
void DMAHUDSetSprite(sDMAblock *pBlock, sVec2 *pVerts)
{
    sVec2 *pData;
    u32 data;
    sXClass *pXClass = &gXClass;
    sVec2 verts[4];

    if (pXClass->interlace) {
        verts[0].x = pVerts[0].x;
        verts[0].y = pVerts[0].y;
        verts[1].x = pVerts[1].x;
        verts[1].y = pVerts[1].y;
        verts[2].x = pVerts[2].x;
        verts[2].y = pVerts[2].y;
        verts[3].x = pVerts[3].x;
        verts[3].y = pVerts[3].y;
    } else {
        verts[0].x = pVerts[0].x;
        verts[0].y = pVerts[0].y * 2.0f;
        verts[1].x = pVerts[1].x;
        verts[1].y = pVerts[1].y * 2.0f;
        verts[2].x = pVerts[2].x;
        verts[2].y = pVerts[2].y * 2.0f;
        verts[3].x = pVerts[3].x;
        verts[3].y = pVerts[3].y * 2.0f;
    }

    pVerts = verts;

    pData = (sVec2 *) DMAAdd(pBlock, 2);

    *pData++ = *pVerts++;

    *(u32 *) &pData->x = *(u32 *) &pVerts->x;
    data = *(u32 *) &pVerts->y;
    data &= 0xFFFF0000;
    data |= XCMD_HUD_SPRITE;
    *(u32 *) &pData->y = data;

    pData++;
    pVerts++;

    *pData++ = *pVerts++;
    *pData = *pVerts;
}

/*
================
DMAPolySend

Adds a polygon of four points, each with its place in the texture and its colour
================
*/
void DMAPolySend(sDMAblock *pBlock, sRdrPoly *pPoly)
{
    f32 *pData;
    u32 i;
    u32 kickMask;

    kickMask = 0xC000;

    pData = (f32 *) DMAAdd(pBlock, 12);

    for (i = 0; i < 4; i++) {
        *pData++ = pPoly->vertex[i][0];
        *pData++ = pPoly->vertex[i][1];
        *pData++ = pPoly->vertex[i][2];

        if (!pFirstVertex) {
            vertexCount = 0;
            pFirstVertex = pData;
        }
        *(u32 *) pData++ = kickMask;
        kickMask <<= 1;
        kickMask &= 0xFFFF;

        *pData++ = pPoly->u[i];
        *pData++ = pPoly->v[i];
        *pData++ = 1.0f;
        *pData++ = 0.0f;

        *(u32 *) pData++ = pPoly->rgba[i] & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 8) & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 16) & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 24) & 0xFF;

        vertexCount++;
    }
}

/*
================
DMAPoly3Send

The same for a polygon of three points
================
*/
void DMAPoly3Send(sDMAblock *pBlock, sRdrPoly *pPoly)
{
    f32 *pData;
    u32 i;
    u32 kickMask;

    kickMask = 0xC000;

    pData = (f32 *) DMAAdd(pBlock, 9);

    for (i = 0; i < 3; i++) {
        *pData++ = pPoly->vertex[i][0];
        *pData++ = pPoly->vertex[i][1];
        *pData++ = pPoly->vertex[i][2];

        if (!pFirstVertex) {
            vertexCount = 0;
            pFirstVertex = pData;
        }
        *(u32 *) pData++ = kickMask;
        kickMask <<= 1;
        kickMask &= 0xFFFF;

        *pData++ = pPoly->u[i];
        *pData++ = pPoly->v[i];
        *pData++ = 1.0f;
        *pData++ = 0.0f;

        *(u32 *) pData++ = pPoly->rgba[i] & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 8) & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 16) & 0xFF;
        *(u32 *) pData++ = (pPoly->rgba[i] >> 24) & 0xFF;

        vertexCount++;
    }
}
