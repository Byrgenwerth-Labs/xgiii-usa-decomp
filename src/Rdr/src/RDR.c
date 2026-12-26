// RDR.c -- a renderer beside X, which nothing in this game calls: its camera, the frame, the list of DMA packets, and lines

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"
#include "gfx/inc/gfx_p2.h"

sRdr gRdr;
sRdrCamera gRdrCamera;

/*
================
Rdr_Init

Sets up the camera, with an angle of view of 60 degrees, and the list of DMA tags, one half of it for each of two frames
================
*/
void Rdr_Init(void)
{
    sRdr *pRdr = &gRdr;

    Rdr_SetupCamera(&gRdrCamera, 0x2AAA);
    gRdr.pCamera = &gRdrCamera;
    pRdr->frameNumber = 0;

    pRdr->pDmaTag = NULL;
    MemBlockAllocLo((memHandle *) &pRdr->pDmaTag, 3000 * sizeof(sDmaTag));
    memset(pRdr->pDmaTag, 0, 3000 * sizeof(sDmaTag));
    pRdr->currDmaTag = 0;

    RdrState_Init();
}

/*
================
Rdr_Term

Frees the list of DMA tags
================
*/
void Rdr_Term(void)
{
    MemBlockFree((memHandle *) &gRdr.pDmaTag);
}

/*
================
Rdr_Vif1Send

Starts to send a chain of DMA packets to vector unit 1
================
*/
void Rdr_Vif1Send(u32 *pData)
{
    *VIF1_ERR = 2; // a wrong DMA tag doesn't stop the VIF

    *D1_QWC = 0;
    *D1_TADR = (u32) pData & 0x0FFFFFFF;
    *D_STAT = 2; // clears the flag that channel 1 has ended
    FlushCache(WRITEBACK_DCACHE);
    *D1_CHCR = 0x145; // start, from memory, a chain, its tags are sent as well
}

/*
================
Rdr_AddDmaCall

Adds a packet to the list of this frame: a call tag, so that the chain goes on behind it when the packet ends with a return
================
*/
void Rdr_AddDmaCall(void *pPacket)
{
    sRdr *pRdr = &gRdr;
    sDmaTag *pDmaTag = &pRdr->pDmaTag[pRdr->currDmaTag];

    pRdr->currDmaTag++;

    pDmaTag->id = 0x50; // call
    pDmaTag->mark = 0;
    pDmaTag->next = pPacket;
    pDmaTag->qwc = 0;
}

/*
================
Rdr_StartFrame

Begins a frame: takes the other half of the DMA tags, and turns the sides of the view into the world, for tests against it
================
*/
void Rdr_StartFrame(void)
{
    sRdr *pRdr = &gRdr;
    sRdrCamera *pCamera = pRdr->pCamera;

    if (pRdr->frameNumber & 1) {
        pRdr->currDmaTag = 1500;
    } else {
        pRdr->currDmaTag = 0;
    }

    Vec3_MulMat(&pCamera->rotRight, &pCamera->normRight, &pCamera->mat);
    Vec3_MulMat(&pCamera->rotLeft, &pCamera->normLeft, &pCamera->mat);
    Vec3_MulMat(&pCamera->rotBottom, &pCamera->normBottom, &pCamera->mat);
    Vec3_MulMat(&pCamera->rotTop, &pCamera->normTop, &pCamera->mat);

    pCamera->invMat = pCamera->mat;
    Mat33_Transpose(&pCamera->invMat);

    GfxP2_BeginScene();
}

/*
================
Rdr_EndFrame

Ends a frame: shows the picture, closes the list of DMA tags and sends it
================
*/
void Rdr_EndFrame(void)
{
    sRdr *pRdr = &gRdr;
    sDmaTag *pDmaTag;

    GfxP2_EndScene();
    GfxP2_SwapBuffers();

    pDmaTag = &pRdr->pDmaTag[pRdr->currDmaTag];
    pRdr->currDmaTag++;

    pDmaTag->id = 0x70; // end
    pDmaTag->mark = 0;
    pDmaTag->next = NULL;
    pDmaTag->qwc = 0;

    GfxTex_Update();
    sceGsSyncPath(0, 0);

    if (pRdr->frameNumber & 1) {
        Rdr_Vif1Send((u32 *) &pRdr->pDmaTag[1500]);
    } else {
        Rdr_Vif1Send((u32 *) pRdr->pDmaTag);
    }

    pRdr->frameNumber++;
}

/*
================
Rdr_UseCamera

Takes another camera for what is drawn from now on
================
*/
void Rdr_UseCamera(sRdrCamera *pCamera)
{
    sRdr *pRdr = &gRdr; // our name

    pRdr->pCamera = pCamera;
}

/*
================
Rdr_SetupCamera

Sets a camera to its start: angle of view, distances, the sides of its view, and no turn at the origin. The width is taken as 640
================
*/
void Rdr_SetupCamera(sRdrCamera *pCamera, tAngle viewAngle)
{
    sVec3 vec;
    sMat33 mat;
    f32 clipAngle;

    pCamera->viewAngle = viewAngle;
    pCamera->normDVal = 1.0f / Math_Tan(viewAngle >> 1);
    pCamera->dVal = pCamera->normDVal * 640.0f * 0.5f;
    pCamera->dValX = pCamera->dVal;
    pCamera->dValY = pCamera->normDVal * (640.0f * 0.47f) * 0.5f;

    pCamera->minZ = 0.01f;
    pCamera->maxZ = 1e+37f;

    Vec3_Set(&vec, 1.0f, 0.0f, 0.0f);
    Mat33_SetRotY(&mat, viewAngle >> 1);
    Vec3_MulMat(&pCamera->normRight, &vec, &mat);
    Vec3_Set(&vec, -1.0f, 0.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->normLeft, &vec, &mat);

    Vec3_Set(&vec, 0.0f, -1.0f, 0.0f);
    Mat33_SetRotX(&mat, viewAngle >> 1);
    Vec3_MulMat(&pCamera->normBottom, &vec, &mat);
    Vec3_Set(&vec, 0.0f, 1.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->normTop, &vec, &mat);

    clipAngle = viewAngle;
    clipAngle = clipAngle * 0.5f;

    Mat33_SetRotY(&mat, clipAngle);
    Vec3_Set(&vec, 1.0f, 0.0f, 0.0f);
    Vec3_MulMat(&pCamera->clipRight, &vec, &mat);
    Vec3_Set(&vec, -1.0f, 0.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->clipLeft, &vec, &mat);

    Mat33_SetRotX(&mat, clipAngle);
    Vec3_Set(&vec, 0.0f, -1.0f, 0.0f);
    Vec3_MulMat(&pCamera->clipBottom, &vec, &mat);
    Vec3_Set(&vec, 0.0f, 1.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->clipTop, &vec, &mat);

    Mat33_SetIdentity(&pCamera->mat);
    Qtn_FromMat(&pCamera->qtn, &pCamera->mat);
    Vec3_Set(&pCamera->pos, 0.0f, 0.0f, 0.0f);
}

/*
================
Rdr_SetFOV

Changes the angle of view of a camera, and with it the distance of the picture and the sides of the view
================
*/
void Rdr_SetFOV(sRdrCamera *pCamera, tAngle viewAngle)
{
    sVec3 vec;
    sMat33 mat;

    pCamera->viewAngle = viewAngle;
    pCamera->normDVal = 1.0f / Math_Tan(viewAngle >> 1);
    pCamera->dVal = pCamera->normDVal * gGfxP2.wd * 0.5f;
    pCamera->dValX = pCamera->dVal;
    pCamera->dValY = pCamera->normDVal * (gGfxP2.wd * 0.47f) * 0.5f;

    pCamera->minZ = 0.01f;
    pCamera->maxZ = 1e+37f;

    Vec3_Set(&vec, 1.0f, 0.0f, 0.0f);
    Mat33_SetRotY(&mat, viewAngle >> 1);
    Vec3_MulMat(&pCamera->normRight, &vec, &mat);
    Vec3_Set(&vec, -1.0f, 0.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->normLeft, &vec, &mat);

    Vec3_Set(&vec, 0.0f, -1.0f, 0.0f);
    Mat33_SetRotX(&mat, viewAngle >> 1);
    Vec3_MulMat(&pCamera->normBottom, &vec, &mat);
    Vec3_Set(&vec, 0.0f, 1.0f, 0.0f);
    Vec3_MulMatTransp(&pCamera->normTop, &vec, &mat);
}

/*
================
Rdr_DrawPoint

Does nothing in this version
================
*/
void Rdr_DrawPoint(sVec3 *p1, u32 colour)
{
}

/*
================
Rdr_DrawLine

Draws a line between two points of the world. It is cut off in front of the camera; a line that leaves the range of the GS's coordinates at either
end isn't drawn at all
================
*/
void Rdr_DrawLine(sVec3 *p1, sVec3 *p2, u32 colour)
{
    sRdrCamera *pCamera = gRdr.pCamera;
    float ooz;
    float sx;
    float sy;
    float sz;
    float sx2;
    float sy2;
    float sz2;
    sVec3 vec;
    sVec3 pos1;
    sVec3 pos2;
    float ratio;
    u8 r;
    u8 g;
    u8 b;

    Vec3_Copy(&vec, p1);
    Vec3_SubEq(&vec, &pCamera->pos);
    Vec3_MulMatTransp(&pos1, &vec, &pCamera->mat);

    Vec3_Copy(&vec, p2);
    Vec3_SubEq(&vec, &pCamera->pos);
    Vec3_MulMatTransp(&pos2, &vec, &pCamera->mat);

    if (pos1.z < pCamera->minZ && pos2.z < pCamera->minZ) {
        return;
    }

    if (pos1.z < pCamera->minZ) {
        ratio = (pos2.z - pCamera->minZ) / (pos2.z - pos1.z);
        pos1.x = pos2.x + ratio * (pos1.x - pos2.x);
        pos1.y = pos2.y + ratio * (pos1.y - pos2.y);
        pos1.z = pCamera->minZ;
    } else if (pos2.z < pCamera->minZ) {
        ratio = (pos1.z - pCamera->minZ) / (pos1.z - pos2.z);
        pos2.x = pos1.x + ratio * (pos2.x - pos1.x);
        pos2.y = pos1.y + ratio * (pos2.y - pos1.y);
        pos2.z = pCamera->minZ;
    }

    ooz = 1.0f / pos1.z;
    sz = 1.0f - ooz;
    sx = pos1.x * ooz * pCamera->dValX + 2048.0f;
    sy = 2048.0f - pos1.y * ooz * pCamera->dValY;

    ooz = 1.0f / pos2.z;
    sz2 = 1.0f - ooz;
    sx2 = pos2.x * ooz * pCamera->dValX + 2048.0f;
    sy2 = 2048.0f - pos2.y * ooz * pCamera->dValY;

    if (sx > 4095.0f || sx < 0.0f || sy > 4095.0f || sy < 0.0f || sx2 > 4095.0f || sx2 < 0.0f || sy2 > 4095.0f || sy2 < 0.0f) {
        return;
    }

    r = colour >> 16;
    g = colour >> 8;
    b = colour;

    GfxP2_LineVert(sx, sy, sz, r, g, b);
    GfxP2_LineVert(sx2, sy2, sz2, r, g, b);
}

/*
================
Rdr_DrawTri

Does nothing in this version
================
*/
void Rdr_DrawTri(sRdrTri *pTri)
{
}

/*
================
Rdr_DrawQuad

Does nothing in this version
================
*/
void Rdr_DrawQuad(sRdrTri *pTri)
{
}
