// RDR_SHAPE.c -- the shapes of the renderer in RDR.c: builds the packets that vector unit 1 works on

#include "common.h"
#include "gfx/inc/gfx_p2.h"
#include "maths/inc/vecmat.h"

u64 gEnvMap = 0;
u32 gEnvShield = 0;
f32 gEnvRamp = 1.0f;
u32 gEnvFirstPassOnly = 0;
f32 rdr_TELightVecsG[4][3] = { { 0.0f } };
f32 rdr_TELightValsG[4][3] = { { 0.0f } };

/*
================
Rdr_ShapeInit

Makes rings of the data that vector unit 1 gets in front of a shape, copies of what the programs' files have: 20 for shapes, 2 for the track editor
and 20 for strips. Each shape that is drawn takes the next one, as the DMA reads it later
================
*/
void Rdr_ShapeInit(void)
{
    s32 lp;
    s32 shpDataSz;
    u8 *pShapeData1 = NULL;
    u8 *pShapeData2 = NULL;
    u8 *pShapeData3 = NULL;

    shpDataSz = (u32) TRdr_ShapeExec - (u32) gTRdr_ShapeData;
    MemBlockAllocLo((memHandle *) &pShapeData1, shpDataSz * 20);
    gRdr.pShapeData = pShapeData1;

    for (lp = 0; lp < 20; lp++) {
        memcpy(&pShapeData1[lp * shpDataSz], gTRdr_ShapeData, shpDataSz);
    }

    gRdr.currShapeData = 0;
    gRdr.shapeDataSz = shpDataSz;

    shpDataSz = (u32) TERdr_ShapeExec - (u32) gTERdr_ShapeData;
    MemBlockAllocLo((memHandle *) &pShapeData2, shpDataSz * 2);
    gRdr.pTrackEdData = pShapeData2;

    for (lp = 0; lp < 2; lp++) {
        memcpy(&pShapeData2[lp * shpDataSz], gTERdr_ShapeData, shpDataSz);
    }

    gRdr.currTrackEdData = 0;
    gRdr.trackEdDataSz = shpDataSz;

    shpDataSz = (u32) SRdr_ShapeExec - (u32) gSRdr_ShapeData;
    MemBlockAllocLo((memHandle *) &pShapeData3, shpDataSz * 20);
    gRdr.pStripData = pShapeData3;

    for (lp = 0; lp < 20; lp++) {
        memcpy(&pShapeData3[lp * shpDataSz], gSRdr_ShapeData, shpDataSz);
    }

    gRdr.currStripData = 0;
    gRdr.stripDataSz = shpDataSz;
}

/*
================
Rdr_ShapeTerm

Frees the rings that Rdr_ShapeInit made
================
*/
void Rdr_ShapeTerm(void)
{
    MemBlockFree((memHandle *) &gRdr.pShapeData);
    MemBlockFree((memHandle *) &gRdr.pTrackEdData);
    // BUG: gRdr.pStripData isn't freed, here or elsewhere
}

/*
================
Rdr_FixVUShape

Puts the textures of a shape into its packet: pTexFixList has the places where a texture's number stands, and the values for the GS's registers TEX0,
TEX1, MIPTBP1 and MIPTBP2 take its place. Then the packet is made one that can be called
================
*/
void Rdr_FixVUShape(sRdrVUShape *pShape)
{
    if (pShape) {
        u64 tex1Reg;
        u32 numFixups;
        u32 *pFixup;

        numFixups = pShape->numFixups;
        pFixup = pShape->pTexFixList;
        while (numFixups--) {
            u32 *pTexReg;
            sGfxTexture *pTex;
            u64 texReg;

            pTexReg = (u32 *) *pFixup;
            pTex = ResFixup((u32) pShape->pTex[*pTexReg]);

            if (pTex->fmt == SCE_GS_PSMT8 || pTex->fmt == SCE_GS_PSMT4) {
                if (pTex) {
                    texReg = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), pTex->fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht), 1, 0,
                                             pTex->clutVramAddr, 0, 0, 0, 1);
                } else {
                    texReg = 0;
                }
            } else {
                if (pTex) {
                    texReg = SCE_GS_SET_TEX0(pTex->idxList[0], MAX(pTex->wd / 64, 1), pTex->fmt, GfxP2_Log2(pTex->wd), GfxP2_Log2(pTex->ht),
                            1, 0, 0, 0, 0, 0, 0);
                } else {
                    texReg = 0;
                }
            }

            *pTexReg = texReg;
            pTexReg++;
            *pTexReg = texReg >> 32;

            pFixup++;

            // the number of the register TEX0 is there already
            pTexReg += 3;

            // the smaller sizes that the texture has, linear filters, K is -10
            tex1Reg = (pTex->flags & 0x1C) | (1 << 5) | (5 << 6) | ((u64) 0xF60 << 32);

            if (*pTexReg) {
                pTexReg += 4;
            } else {
                *pTexReg++ = tex1Reg;
                *pTexReg++ = tex1Reg >> 32;
                *pTexReg++ = SCE_GS_TEX1_1;
                *pTexReg++ = 0;
            }

            if (*pTexReg) {
                pTexReg++;
            }

            *pTexReg++ = pTex->miptbp1L;
            *pTexReg++ = pTex->miptbp1H;
            *pTexReg++ = SCE_GS_MIPTBP1_1;
            *pTexReg++ = 0;

            if (*pTexReg) {
                pTexReg++;
            }

            *pTexReg++ = pTex->miptbp2L;
            *pTexReg++ = pTex->miptbp2H;
            *pTexReg++ = SCE_GS_MIPTBP2_1;
            *pTexReg++ = 0;
        }

        Rdr_FixVUShapeDma(pShape);
    }
}

/*
================
Rdr_FixVUShapeDma

Makes a shape's chain of DMA packets one that can be called: its end tag becomes a return, and its last VIF command FLUSHA
================
*/
void Rdr_FixVUShapeDma(sRdrVUShape *pShape)
{
    sDMAtag *pDmaTag;
    sVIFcode *pVifCode;

    pDmaTag = (sDMAtag *) pShape->pTri;

    if (!pDmaTag) {
        return;
    }

    while (pDmaTag->id != 0x70) { // end
        pDmaTag = pDmaTag + pDmaTag->qwc + 1;
    }

    pDmaTag->id = 0x60; // return

    pVifCode = (sVIFcode *) &pDmaTag[pDmaTag->qwc];
    pVifCode[3].CMD = 0x13; // FLUSHA
}

/*
================
Rdr_FixVUGridDma

The same as Rdr_FixVUShapeDma for the chain of a part of a grid
================
*/
void Rdr_FixVUGridDma(sDMAtag *pDmaTag)
{
    sVIFcode *pVifCode;

    while (pDmaTag->id != 0x70) { // end
        pDmaTag = pDmaTag + pDmaTag->qwc + 1;
    }

    pDmaTag->id = 0x60; // return

    pVifCode = (sVIFcode *) &pDmaTag[pDmaTag->qwc];
    pVifCode[3].CMD = 0x13; // FLUSHA
}

static u32 rdrShapeCurrProg = 0xFFFFFFFF;

/*
================
Rdr_UploadProg

Adds a program for vector unit 1 to the list of this frame, unless it is the one that is loaded
================
*/
void Rdr_UploadProg(u32 *pProg)
{
    if ((u32) pProg != rdrShapeCurrProg) {
        Rdr_AddDmaCall(pProg);
        rdrShapeCurrProg = (u32) pProg;
    }
}

/*
================
Rdr_WhichProg

The program that vector unit 1 has when the list so far is done, as the address of its packet
================
*/
u32 Rdr_WhichProg(void)
{
    return rdrShapeCurrProg;
}

/*
================
Rdr_VUShape

Draws a shape with the plain program, which has room for one shape a frame: the data in front of it stands once in the program's file. tint isn't
used
================
*/
void Rdr_VUShape(sRdrVUShape *pShape, sRdrCamera *pCamera, u32 tint)
{
    f32 *pDstF;
    sVec3 vec;
    sMat33 mat;

    if (pShape == NULL || pShape->pTri == NULL || pCamera == NULL) {
        return;
    }

    pDstF = (f32 *) gRdr_CameraVectInShp;
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) gRdr_CameraPosInShp;
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) gRdr_DvalVect;
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    pDstF = (f32 *) gRdr_ShapeMatWithCamPos;
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &pShape->mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &pShape->mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &pShape->mat.Zx);
    Vec3_Sub(&vec, &pShape->pos, &pCamera->pos);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    Mat33_CopyTransp(&mat, &pCamera->mat);
    pDstF = (f32 *) gRdr_CameraMatTransp;
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Set(&vec, 0.0f, 0.0f, 0.0f);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) gRdr_ScreenVect;
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    FlushCache(WRITEBACK_DCACHE);

    Rdr_UploadProg(Rdr_VUShapeProg);

    Rdr_AddDmaCall(gRdr_ShapeData);

    Rdr_AddDmaCall(pShape->pTri);
}

/*
================
TRdr_VUShape

Draws a shape. tint is a colour that is mixed with it; its top byte says how much. With an environment map (gEnvMap) the shape is drawn twice, first
as it is and then with the map added to it, unless gEnvFirstPassOnly is set. A shield (gEnvShield) always gets both, and the first of them is
darkened by gEnvRamp
================
*/
void TRdr_VUShape(sRdrVUShape *pShape, sRdrCamera *pCamera, u32 tint)
{
    static int setupEnvState = 0;
    static sRdrStateBlock envRdrState;
    f32 *pDstF;
    f32 rTint;
    f32 bTint;
    f32 gTint;
    f32 interpolator;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    s32 idx;
    u8 *pShapeData;
    u8 *pShapeData2 = NULL;
    sRdr *pRdr;

    if (pShape == NULL || pCamera == NULL) {
        return;
    }

    pRdr = &gRdr;

    idx = pRdr->currShapeData;
    pRdr->currShapeData++;
    if (pRdr->currShapeData >= 20) {
        pRdr->currShapeData = 0;
    }
    pShapeData = &pRdr->pShapeData[idx * pRdr->shapeDataSz];

    if (gEnvMap) {
        idx = pRdr->currShapeData;
        pRdr->currShapeData++;
        if (pRdr->currShapeData >= 20) {
            pRdr->currShapeData = 0;
        }
        pShapeData2 = &pRdr->pShapeData[idx * pRdr->shapeDataSz];
    }

    rTint = tint & 0xFF;
    gTint = (tint >> 8) & 0xFF;
    bTint = (tint >> 16) & 0xFF;
    interpolator = (tint >> 24) / 255.0f;
    interpolator = 1.0f - interpolator;
    pDstF = (f32 *) &pShapeData[(u32) gTRdr_Tint - (u32) gTRdr_ShapeData];
    pDstF[0] = rTint * (1.0f - interpolator);
    pDstF[1] = bTint * (1.0f - interpolator);
    pDstF[2] = gTint * (1.0f - interpolator);
    pDstF[3] = interpolator;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_CameraVectInShp - (u32) gTRdr_ShapeData];
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_CameraPosInShp - (u32) gTRdr_ShapeData];
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_DvalVect - (u32) gTRdr_ShapeData];
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ShapeToWorld - (u32) gTRdr_ShapeData];
    pDstF[0] = pCamera->mat.Xx;
    pDstF[1] = pCamera->mat.Xy;
    pDstF[2] = pCamera->mat.Xz;
    pDstF[3] = 0.0f;
    pDstF[4] = pCamera->mat.Yx;
    pDstF[5] = pCamera->mat.Yy;
    pDstF[6] = pCamera->mat.Yz;
    pDstF[7] = 0.0f;
    pDstF[8] = pCamera->mat.Zx;
    pDstF[9] = pCamera->mat.Zy;
    pDstF[10] = pCamera->mat.Zz;
    pDstF[11] = 0.0f;

    Mat33_MulTranspRight(&mat, &pShape->mat, &pCamera->mat);
    Vec3_Sub(&vec2, &pShape->pos, &pCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &pCamera->mat);

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ShapeMatWithCamPos - (u32) gTRdr_ShapeData];
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ScreenVect - (u32) gTRdr_ShapeData];
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_PassInfo - (u32) gTRdr_ShapeData];
    *(u32 *) &pDstF[2] = 0;
    if (gEnvMap) {
        memcpy(pShapeData2, pShapeData, pRdr->shapeDataSz);
        *(u32 *) &pDstF[2] = 1;
        *(u64 *) &pDstF[0] = gEnvMap;
        if (gEnvShield) {
            pDstF[3] = gEnvRamp * 10.0f;
        } else {
            pDstF[3] = gEnvRamp;
        }
    }

    FlushCache(WRITEBACK_DCACHE);

    if (pShape->pTri == NULL) {
        return;
    }

    if (gEnvMap == 0) {
        Rdr_UploadProg(TRdr_VUShapeProg);

        Rdr_AddDmaCall(pShapeData);

        Rdr_AddDmaCall(pShape->pTri);
        return;
    }

    // BUG: setupEnvState is never set, so this is done for each shape
    if (!setupEnvState) {
        RdrState_SetStateBlockToDefaults(&envRdrState);
        RdrState_SetZTestEnable(&envRdrState, 1, 2);
        RdrState_SetPixelAlphaBlendControlEnable(&envRdrState, 0);
        RdrState_SetAlphaBlending(&envRdrState, 1, 2, 2, 0, 128); // what is there, and the new colour added
    }

    if (gEnvShield) {
        pDstF = (f32 *) &pShapeData2[(u32) gTRdr_Tint - (u32) gTRdr_ShapeData];
        pDstF[0] = 0.0f;
        pDstF[1] = 0.0f;
        pDstF[2] = 0.0f;
        pDstF[3] = 1.0f - gEnvRamp;
        Rdr_UploadProg(EnvRdr_VUShapeProg);
        Rdr_AddDmaCall(pShapeData2);
        Rdr_AddDmaCall(pShape->pTri);

        RdrState_ApplyStateBlock(&envRdrState);
        Rdr_AddDmaCall(pShapeData);
        Rdr_UploadProg(EnvRdr_VUShapeProg);
        Rdr_AddDmaCall(pShape->pTri);
        RdrState_ApplyDefaultStateBlock();
    } else {
        Rdr_UploadProg(EnvRdr_VUShapeProg);
        Rdr_AddDmaCall(pShapeData2);
        Rdr_AddDmaCall(pShape->pTri);

        if (!gEnvFirstPassOnly) {
            RdrState_ApplyStateBlock(&envRdrState);
            Rdr_AddDmaCall(pShapeData);
            Rdr_UploadProg(EnvRdr_VUShapeProg);
            Rdr_AddDmaCall(pShape->pTri);
            RdrState_ApplyDefaultStateBlock();
        }
    }
}

/*
================
SRdr_VUShape

Draws a shape that is made of strips. tint is a colour that is mixed with it; its top byte says how much
================
*/
void SRdr_VUShape(sRdrVUShape *pShape, sRdrCamera *pCamera, u32 tint)
{
    f32 *pDstF;
    f32 rTint;
    f32 bTint;
    f32 gTint;
    f32 interpolator;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    s32 idx;
    u8 *pStripData;
    sRdr *pRdr;

    if (pShape == NULL || pCamera == NULL) {
        return;
    }

    pRdr = &gRdr;

    idx = pRdr->currStripData;
    pRdr->currStripData++;
    if (pRdr->currStripData >= 20) {
        pRdr->currStripData = 0;
    }
    pStripData = &pRdr->pStripData[idx * pRdr->stripDataSz];

    rTint = tint & 0xFF;
    gTint = (tint >> 8) & 0xFF;
    bTint = (tint >> 16) & 0xFF;
    interpolator = (tint >> 24) / 255.0f;
    interpolator = 1.0f - interpolator;
    pDstF = (f32 *) &pStripData[(u32) gSRdr_Tint - (u32) gSRdr_ShapeData];
    pDstF[0] = rTint * (1.0f - interpolator);
    pDstF[1] = bTint * (1.0f - interpolator);
    pDstF[2] = gTint * (1.0f - interpolator);
    pDstF[3] = interpolator;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_CameraVectInShp - (u32) gSRdr_ShapeData];
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_CameraPosInShp - (u32) gSRdr_ShapeData];
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_DvalVect - (u32) gSRdr_ShapeData];
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_ShapeToWorld - (u32) gSRdr_ShapeData];
    pDstF[0] = pCamera->mat.Xx;
    pDstF[1] = pCamera->mat.Xy;
    pDstF[2] = pCamera->mat.Xz;
    pDstF[3] = 0.0f;
    pDstF[4] = pCamera->mat.Yx;
    pDstF[5] = pCamera->mat.Yy;
    pDstF[6] = pCamera->mat.Yz;
    pDstF[7] = 0.0f;
    pDstF[8] = pCamera->mat.Zx;
    pDstF[9] = pCamera->mat.Zy;
    pDstF[10] = pCamera->mat.Zz;
    pDstF[11] = 0.0f;

    Mat33_MulTranspRight(&mat, &pShape->mat, &pCamera->mat);
    Vec3_Sub(&vec2, &pShape->pos, &pCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &pCamera->mat);

    pDstF = (f32 *) &pStripData[(u32) gSRdr_ShapeMatWithCamPos - (u32) gSRdr_ShapeData];
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_ScreenVect - (u32) gSRdr_ShapeData];
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    pDstF = (f32 *) &pStripData[(u32) gSRdr_PassInfo - (u32) gSRdr_ShapeData];
    *(u32 *) &pDstF[2] = 0;

    FlushCache(WRITEBACK_DCACHE);

    if (pShape->pTri == NULL) {
        return;
    }
    Rdr_UploadProg(SRdr_VUShapeProg);

    Rdr_AddDmaCall(pStripData);

    Rdr_AddDmaCall(pShape->pTri);
}

/*
================
TRdr_VUShapeCell

Draws a part of a shape: the matrices are the shape's, the triangles are the chain at pDMAtag, a cell of a grid. An environment map is entered as in
TRdr_VUShape, but the program is the one without maps, and there is no second pass
================
*/
void TRdr_VUShapeCell(sRdrVUShape *pShape, sRdrCamera *pCamera, u32 tint, u32 *pDMAtag)
{
    f32 *pDstF;
    f32 rTint;
    f32 bTint;
    f32 gTint;
    f32 interpolator;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    s32 idx;
    u8 *pShapeData;
    u8 *pShapeData2 = NULL;
    sRdr *pRdr;

    if (pShape == NULL || pCamera == NULL) {
        return;
    }

    pRdr = &gRdr;

    idx = pRdr->currShapeData;
    pRdr->currShapeData++;
    if (pRdr->currShapeData >= 20) {
        pRdr->currShapeData = 0;
    }
    pShapeData = &pRdr->pShapeData[idx * pRdr->shapeDataSz];

    if (gEnvMap) {
        idx = pRdr->currShapeData;
        pRdr->currShapeData++;
        if (pRdr->currShapeData >= 20) {
            pRdr->currShapeData = 0;
        }
        pShapeData2 = &pRdr->pShapeData[idx * pRdr->shapeDataSz];
    }

    rTint = tint & 0xFF;
    gTint = (tint >> 8) & 0xFF;
    bTint = (tint >> 16) & 0xFF;
    interpolator = (tint >> 24) / 255.0f;
    interpolator = 1.0f - interpolator;
    pDstF = (f32 *) &pShapeData[(u32) gTRdr_Tint - (u32) gTRdr_ShapeData];
    pDstF[0] = rTint * (1.0f - interpolator);
    pDstF[1] = bTint * (1.0f - interpolator);
    pDstF[2] = gTint * (1.0f - interpolator);
    pDstF[3] = interpolator;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_CameraVectInShp - (u32) gTRdr_ShapeData];
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_CameraPosInShp - (u32) gTRdr_ShapeData];
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_DvalVect - (u32) gTRdr_ShapeData];
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ShapeToWorld - (u32) gTRdr_ShapeData];
    pDstF[0] = pCamera->mat.Xx;
    pDstF[1] = pCamera->mat.Xy;
    pDstF[2] = pCamera->mat.Xz;
    pDstF[3] = 0.0f;
    pDstF[4] = pCamera->mat.Yx;
    pDstF[5] = pCamera->mat.Yy;
    pDstF[6] = pCamera->mat.Yz;
    pDstF[7] = 0.0f;
    pDstF[8] = pCamera->mat.Zx;
    pDstF[9] = pCamera->mat.Zy;
    pDstF[10] = pCamera->mat.Zz;
    pDstF[11] = 0.0f;

    Mat33_MulTranspRight(&mat, &pShape->mat, &pCamera->mat);
    Vec3_Sub(&vec2, &pShape->pos, &pCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &pCamera->mat);

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ShapeMatWithCamPos - (u32) gTRdr_ShapeData];
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_ScreenVect - (u32) gTRdr_ShapeData];
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTRdr_PassInfo - (u32) gTRdr_ShapeData];
    *(u32 *) &pDstF[2] = 0;
    if (gEnvMap) {
        memcpy(pShapeData2, pShapeData, pRdr->shapeDataSz);
        *(u32 *) &pDstF[2] = 1;
        *(u64 *) &pDstF[0] = gEnvMap;
    }

    FlushCache(WRITEBACK_DCACHE);

    if (pShape->pTri == NULL) {
        return;
    }

    Rdr_UploadProg(TRdr_VUShapeProg);

    Rdr_AddDmaCall(pShapeData);

    Rdr_AddDmaCall(pDMAtag);
}

/*
================
TERdr_VUShape

Draws a shape of the track editor, lit by the four lights in rdr_TELightVecsG and rdr_TELightValsG. tint has the shape's colour and, in its top byte,
its brightness
================
*/
void TERdr_VUShape(sRdrVUShape *pShape, sRdrCamera *pCamera, u32 tint)
{
    f32 *pDstF;
    f32 rTint;
    f32 bTint;
    f32 gTint;
    f32 invBrightness;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    s32 idx;
    u8 *pShapeData;
    sRdr *pRdr;

    if (pShape == NULL || pCamera == NULL) {
        return;
    }

    pRdr = &gRdr;

    idx = pRdr->currTrackEdData;
    pRdr->currTrackEdData++;
    if (pRdr->currTrackEdData >= 2) {
        pRdr->currTrackEdData = 0;
    }
    pShapeData = &pRdr->pTrackEdData[idx * pRdr->trackEdDataSz];

    rTint = (tint & 0xFF) / 512.0f + 0.5f;
    gTint = ((tint >> 8) & 0xFF) / 512.0f + 0.5f;
    bTint = ((tint >> 16) & 0xFF) / 512.0f + 0.5f;
    invBrightness = ((tint >> 24) & 0xFF) / 256.0f + 0.5f;
    pDstF = (f32 *) &pShapeData[(u32) gTERdr_Tint - (u32) gTERdr_ShapeData];
    pDstF[0] = rTint * invBrightness;
    pDstF[1] = bTint * invBrightness;
    pDstF[2] = gTint * invBrightness;

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_CameraVectInShp - (u32) gTERdr_ShapeData];
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_CameraPosInShp - (u32) gTERdr_ShapeData];
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_DvalVect - (u32) gTERdr_ShapeData];
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    Mat33_MulTranspRight(&mat, &pShape->mat, &pCamera->mat);
    Vec3_Sub(&vec2, &pShape->pos, &pCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &pCamera->mat);

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_ShapeMatWithCamPos - (u32) gTERdr_ShapeData];
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_ScreenVect - (u32) gTERdr_ShapeData];
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    pDstF = (f32 *) &pShapeData[(u32) gTERdr_LightVecPosAndColor - (u32) gTERdr_ShapeData];
    pDstF[0] = rdr_TELightVecsG[0][0];
    pDstF[1] = rdr_TELightVecsG[1][0];
    pDstF[2] = rdr_TELightVecsG[2][0];
    pDstF[3] = rdr_TELightVecsG[3][0];

    pDstF[4] = rdr_TELightVecsG[0][1];
    pDstF[5] = rdr_TELightVecsG[1][1];
    pDstF[6] = rdr_TELightVecsG[2][1];
    pDstF[7] = rdr_TELightVecsG[3][1];

    pDstF[8] = rdr_TELightVecsG[0][2];
    pDstF[9] = rdr_TELightVecsG[1][2];
    pDstF[10] = rdr_TELightVecsG[2][2];
    pDstF[11] = rdr_TELightVecsG[3][2];

    pDstF[12] = rdr_TELightValsG[0][0];
    pDstF[13] = rdr_TELightValsG[0][1];
    pDstF[14] = rdr_TELightValsG[0][2];
    pDstF[15] = 0.0f;

    pDstF[16] = rdr_TELightValsG[1][0];
    pDstF[17] = rdr_TELightValsG[1][1];
    pDstF[18] = rdr_TELightValsG[1][2];
    pDstF[19] = 0.0f;

    pDstF[20] = rdr_TELightValsG[2][0];
    pDstF[21] = rdr_TELightValsG[2][1];
    pDstF[22] = rdr_TELightValsG[2][2];
    pDstF[23] = 0.0f;

    pDstF[24] = rdr_TELightValsG[3][0];
    pDstF[25] = rdr_TELightValsG[3][1];
    pDstF[26] = rdr_TELightValsG[3][2];
    pDstF[27] = 0.0f;

    FlushCache(WRITEBACK_DCACHE);

    Rdr_UploadProg(TERdr_VUShapeProg);

    Rdr_AddDmaCall(pShapeData);

    Rdr_AddDmaCall(pShape->pTri);
}

/*
================
Rdr_VUShapeSetup

The first half of Rdr_VUShape: sends the matrices of a shape, whose triangles the caller adds with Rdr_VUShapeExecute
================
*/
void Rdr_VUShapeSetup(sRdrVUShape *pShape, sRdrCamera *pCamera)
{
    f32 *pDstF;
    sVec3 vec;
    sMat33 mat;

    if (pShape == NULL || pCamera == NULL) {
        return;
    }

    pDstF = (f32 *) gRdr_CameraVectInShp;
    Vec3_Copy(&vec, (sVec3 *) &pCamera->mat.Zx);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) gRdr_CameraPosInShp;
    Vec3_Sub(&vec, &pCamera->pos, &pShape->pos);
    Vec3_MulMatTransp((sVec3 *) pDstF, &vec, &pShape->mat);
    pDstF[3] = 0.0f;

    pDstF = (f32 *) gRdr_DvalVect;
    pDstF[0] = pCamera->dValX;
    pDstF[1] = -pCamera->dValY;

    pDstF = (f32 *) gRdr_ShapeMatWithCamPos;
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &pShape->mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &pShape->mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &pShape->mat.Zx);
    Vec3_Sub(&vec, &pShape->pos, &pCamera->pos);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    Mat33_CopyTransp(&mat, &pCamera->mat);
    pDstF = (f32 *) gRdr_CameraMatTransp;
    Vec3_Copy((sVec3 *) &pDstF[0], (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pDstF[4], (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pDstF[8], (sVec3 *) &mat.Zx);
    Vec3_Set(&vec, 0.0f, 0.0f, 0.0f);
    Vec3_Copy((sVec3 *) &pDstF[12], &vec);
    pDstF[15] = 1.0f;

    pDstF = (f32 *) gRdr_ScreenVect;
    pDstF[1] = pCamera->vertDrawOffset + 2048.0f;

    FlushCache(WRITEBACK_DCACHE);

    Rdr_UploadProg(Rdr_VUShapeProg);

    Rdr_AddDmaCall(gRdr_ShapeData);
}

/*
================
Rdr_VUShapeExecute

Adds a packet to the list of this frame, behind Rdr_VUShapeSetup
================
*/
void Rdr_VUShapeExecute(u32 *pData)
{
    Rdr_AddDmaCall(pData);
}

/*
================
Rdr_FixupShapeTex

Puts pointers to the textures into the triangles of a shape, in place of their numbers. -1 is no texture
================
*/
void Rdr_FixupShapeTex(sRdrShape *pShape, sGfxTexture **ppTex)
{
    s32 lp;
    s32 texIdx;

    for (lp = 0; lp < pShape->numTri; lp++) {
        texIdx = (s32) pShape->pTri[lp].apTexture[0];
        pShape->pTri[lp].apTexture[0] = texIdx != -1 ? ppTex[texIdx] : NULL;
    }
}

/*
================
Rdr_ShapeConstruct

Finds the points and triangles of a shape that has just been loaded. They stand behind its header
================
*/
void Rdr_ShapeConstruct(sRdrShape *pShape)
{
    pShape->pVert = (sRdrVertex *) (pShape + 1);
    pShape->pTri = (sRdrTri *) &pShape->pVert[pShape->numVert];
}

/*
================
SHPConstructDaemon

What the resource manager calls when a shape has been loaded
================
*/
void *SHPConstructDaemon(void *pResource)
{
    sRdrVUShape *pShape = pResource; // our name

    Rdr_FixVUShape(pShape);

    return pShape;
}
