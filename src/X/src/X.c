// X.c -- the start and the end of the drawing library, its variables, and the commands for the program of the vector unit

#include "common.h"
#include "maths/inc/vecmat.h"

sXClass gXClass = {
    { NULL }, NULL, NULL, 0, 0, NULL, NULL, 0xFFFFFFFF, 0xFFFFFFFF,
    {
        { { { 0 } } }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        {
            { 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, 0,
            { 0, 0 }, 0, { 0, 0 }, 0, { 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0.0f }, 0,
            { 0, 0, 0 }, 0, { 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        {
            { 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, 0,
            { 0, 0 }, 0, { 0, 0 }, 0, { 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0.0f }, 0,
            { 0, 0, 0 }, 0, { 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        }
    },
    0, 0, 0, { NULL }, NULL, NULL, NULL, X_PAL_NON_INTERLACED, 0, 0, X_32BIT, X_32BIT, { 0 }, 0, 0, 0, 0,
    {
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0
    },
    0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, 0, { 0 }, X_COMP_NEVER, 0, 0, X_CULL_FRONT, X_COMP_NEVER, 0, 0, 0, 0, 0,
    X_FILTER_NEAREST, X_FILTER_NEAREST, X_CLAMP_CLAMP, 0, 0, X_FAST_MAP, 0, { { { 0.0f } } }, 0, 0, 0.0f, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, { { 0.0f } }, { { 0.0f } }, { { 0.0f } }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, { { 0.0f } },
    0.0f, 0.0f, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, 0, 0, 0, 0
};
sXPipeLine gStripPipe =
        { 6, 0, 28, 0, 1298, 0, { 1248, 1368, 1640, 1664, 1704, 152 }, { { 0, 0, 0, XCMD_TERMINATE }, { { 0 } } } };
sXPipeLine gStripPipeVFX =
        { 5, 0, 92, 0, 1298, 0, { 1312, 1528, 1664, 1704, 152 }, { { 0, 0, 0, XCMD_TERMINATE }, { { 0 } } } };
sXPipeLine gFontPipe = { 3, 0, 350, 0, 1299, 0, { 1864, 1912, 152 }, { { 0, 0, 0, XCMD_TERMINATE }, { { 0 } } } };
sXPipeLine gSpritePipe = { 2, 0, 92, 0, 1298, 0, { 2032, 152 }, { { 0, 0, 0, XCMD_TERMINATE }, { { 0 } } } };
sXScreenData gScreenData = { 554.297f, -260.52f, 1048575.94f, 6, 2048.0f, 2048.0f, 0.0f, 1024.0f };

/*
================
XInit

Starts the library
================
*/
bool XInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->frameNumber = 0;

    XVideoInit();

    XMemInit();

    XDMAInit();

    XRenderStateInit();

    XArrayInit();

    XMathInit();

    XCameraInit();

    XTexInit();

    TexMgrInit();

    return true;
}

/*
================
XTerm

Ends the library
================
*/
void XTerm(void)
{
    TexMgrTerm();

    XTexTerm();

    XMemTerm();

    XDMATerm();
}

/*
================
XSwapBuffers

Ends the picture, sends it and starts the next one
================
*/
void XSwapBuffers(void)
{
    sXClass *pXClass = &gXClass;

    XVideoSwapBuffers();
    XTexSwapBuffers();
    XDMASwapBuffers();
    XMemSwapBuffers();

    pXClass->currProg = 0;

    pXClass->dirtyRenderStates = XDIRTY_ALL;

    XEndFrame();
    XResetPipeline();
}

/*
================
XEndFrame

Forgets what the vector unit was told in the last picture
================
*/
void XEndFrame(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->pCurrentPipe = NULL;
    pXClass->currPrimitive = 0xFFFFFFFF;
    pXClass->currGifTag = 0xFFFFFFFF;

    pXClass->polysDrawn = 0;
    pXClass->shapesDrawn = 0;

    DMAHouseKeeping();
}

/*
================
XStartControlDMA

Starts a piece of the DMA list for commands. Everything that needs room in it follows directly, as it has to stay in one piece
================
*/
void XStartControlDMA(void)
{
    sDMAtag *pTag;
    sXClass *pXClass = &gXClass;

    pTag = XMemAlloc(sizeof(sDMAtag));
    pTag->qwc = 0;
    pTag->mark = 0;
    pTag->id = 0x60;    // ret
    pTag->next = NULL;

    pXClass->pControlDMA = pTag;
}

/*
================
XAddToControlDMA

Room for qwc more quadwords in that piece
================
*/
char *XAddToControlDMA(u32 qwc)
{
    sDMAtag *pTag;
    sXClass *pXClass = &gXClass;

    pTag = pXClass->pControlDMA;

    pTag->qwc += qwc;

    return XMemAlloc(qwc * 16);
}

/*
================
XEndControlDMA

Ends it: the last command, and the start of the vector unit
================
*/
void XEndControlDMA(void)
{
    sDMAtag *pTag;
    sVIFcode *pVif;
    sXClass *pXClass = &gXClass;

    pTag = pXClass->pControlDMA;
    pVif = (sVIFcode *) XAddToControlDMA(2);

    *(u32 *) pVif++ = 0;
    *(u32 *) pVif++ = 0;
    *(u32 *) pVif++ = 0;
    *(u32 *) pVif++ = XCMD_TERMINATE;

    *(u32 *) pVif++ = 0;

    pVif->immediate = 0;
    pVif->num = 0;
    pVif->CMD = 0x14;    // mscal: start the program
    pVif++;

    *(u32 *) pVif++ = 0;
    *(u32 *) pVif++ = 0;

    *(u32 *) &pTag->vif[0] = 0x1000404;
    *(u32 *) &pTag->vif[1] = ((pTag->qwc - 1) << 16) | 0x6C008000;

    pXClass->pControlDMA = NULL;
}

/*
================
XSendControlDMA

Adds the piece to the list of the frame
================
*/
void XSendControlDMA(void)
{
    sXClass *pXClass = &gXClass;

    XDMAAddCall(pXClass->pControlDMA);
}

/*
================
XCreatePipelineDMA

Makes the command that tells the vector unit the parts of a pipeline, for XSpecifyPipeline
================
*/
void XCreatePipelineDMA(sXPipeLine *pPipeDef)
{
    sXPipeHeader *pHeader;
    sXPipeRow *pRow;
    sXPipeRow *pEntry;
    u32 count;
    f32 startup;

    count = (pPipeDef->numEntries + 5) >> 2;

    pHeader = &pPipeDef->dataDMA.header;

    startup = pPipeDef->startup;

    pHeader->command = *(u32 *) &startup | XCMD_NEWPIPELINE;
    pHeader->count = count - 1;
    pHeader->pipeEntry0 = pPipeDef->entries[0] >> 3;
    pHeader->pipeEntry1 = pPipeDef->entries[1] >> 3;

    pRow = pPipeDef->dataDMA.rows;
    pEntry = (sXPipeRow *) &pPipeDef->entries[2];
    // BUG: neither pointer moves on, so only six entries are right
    while (--count) {
        pRow->pipeEntry0 = pEntry->pipeEntry0 >> 3;
        pRow->pipeEntry1 = pEntry->pipeEntry1 >> 3;
        pRow->pipeEntry2 = pEntry->pipeEntry2 >> 3;
        pRow->pipeEntry3 = pEntry->pipeEntry3 >> 3;
    }
    pPipeDef->isDMAready = 1;
}

/*
================
XSpecifyPipeline

Changes to another pipeline, with its primitive and its GIF tag
================
*/
void XSpecifyPipeline(sXPipeLine *pPipeDef)
{
    sXClass *pXClass = &gXClass;
    sXPipeHeader *pHeader;
    u128 *pData;
    u32 count;

    if (pXClass->pCurrentPipe != pPipeDef) {
        pXClass->pCurrentPipe = pPipeDef;
        if (!pPipeDef->isDMAready) {
            XCreatePipelineDMA(pPipeDef);
        }
        XSendPrimitive(pPipeDef->primitive);
        XSendGifTag(pPipeDef->gifTag);
        count = pPipeDef->dataDMA.header.count;
        pHeader = (sXPipeHeader *) XAddToControlDMA(count + 1);
        pData = (u128 *) &pPipeDef->dataDMA;
        *((u128 *) pHeader)++ = *pData++;

        while (count--) {
            *((u128 *) pHeader)++ = *pData++;
        }
    }
}

/*
================
XSupplyMatrixEtc

Tells the vector unit how a shape stands to the camera, and where the camera is and looks as the shape sees it. Without a shape it is only the
camera's own matrix
================
*/
void XSupplyMatrixEtc(sXMD *pShape, sMat33 *pCameraMat, sVec3 *pCameraPos)
{
    sXMatrixData *pData;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    sVec3 nulVec = { 0 };

    pData = (sXMatrixData *) XAddToControlDMA(6);

    if (pShape) {
        Mat33_MulTranspRight(&mat, &pShape->mat, pCameraMat);
        Vec3_Sub(&vec2, &pShape->pos, pCameraPos);
        Vec3_MulMatTransp(&vec, &vec2, pCameraMat);
    } else {
        Mat33_Copy(&mat, pCameraMat);
        Mat33_Transpose(&mat);
        Vec3_Sub(&vec2, &nulVec, pCameraPos);
        Vec3_MulMatTransp(&vec, &vec2, pCameraMat);
    }

    Vec3_Copy((sVec3 *) &pData->matrix.Xx, (sVec3 *) &mat.Xx);
    Vec3_Copy((sVec3 *) &pData->matrix.Yx, (sVec3 *) &mat.Yx);
    Vec3_Copy((sVec3 *) &pData->matrix.Zx, (sVec3 *) &mat.Zx);
    Vec3_Copy((sVec3 *) &pData->matrix.Wx, &vec);

    *(u32 *) &pData->matrix.Xw = XCMD_LOADSHAPEDATA;
    pData->matrix.Yw = 0.0f;
    pData->matrix.Zw = 0.0f;
    pData->matrix.Ww = 0.0f;

    if (!pShape) {
        *(u128 *) &pData->camVecShp = 0;
        *(u128 *) &pData->camPosShp = 0;
    } else {
        Vec3_Copy(&vec, (sVec3 *) &pCameraMat->Zx);
        Vec3_MulMatTransp((sVec3 *) &pData->camVecShp, &vec, &pShape->mat);
        pData->camVecShp.w = 0.0f;

        Vec3_Sub(&vec, pCameraPos, &pShape->pos);
        Vec3_MulMatTransp((sVec3 *) &pData->camPosShp, &vec, &pShape->mat);
        pData->camPosShp.w = 0.0f;
    }
}

/*
================
XSetTintValue

Sets the colour that all others are multiplied with. The vector unit takes 256 minus its alpha
================
*/
void XSetTintValue(u32 tint)
{
    f32 r;
    f32 g;
    f32 b;
    f32 a;    // our name
    sVec4 *pData;
    u32 temp;
    u8 red;    // our name
    u8 green;    // our name
    u8 blue;    // our name
    u8 alpha;    // our name

    pData = (sVec4 *) XAddToControlDMA(1);

    red = tint;
    green = tint >> 8;
    blue = tint >> 16;
    alpha = tint >> 24;

    r = red;
    g = green;
    b = blue;
    a = alpha;

    a = 256.0f - a;

    pData->x = r;
    pData->y = b;
    pData->z = g;

    temp = *(u32 *) &a;
    temp |= XCMD_LOADLIGHTDATA;
    *(u32 *) &pData->w = temp;
}

/*
================
XSendPrimitive

Sets what the points make, with a value for the GS's register PRIM
================
*/
void XSendPrimitive(u32 primitive)
{
    sXClass *pXClass = &gXClass;
    sXRegister *pData;

    if (primitive != pXClass->currPrimitive) {
        pData = (sXRegister *) XAddToControlDMA(1);
        pData->val.hl.value_lo = primitive;
        pData->val.hl.value_hi = 0;
        pData->reg_num = SCE_GS_PRIM;

        pData->count = 0x3F800000 | XCMD_GENERAL_REGISTERS;

        pXClass->currPrimitive = primitive;
    }
}

/*
================
XSendGifTag

Sets which values each point has
================
*/
void XSendGifTag(u32 gifTag)
{
    sXClass *pXClass = &gXClass;
    sXRegister *pData;

    if (gifTag != pXClass->currGifTag) {
        pData = (sXRegister *) XAddToControlDMA(1);
        pData->val.value = 0;
        pData->reg_num = gifTag;
        pData->count = XCMD_NEW_GIFTAG;

        pXClass->currGifTag = gifTag;
    }
}

/*
================
XSendScreenData

Tells the vector unit how points become those of the screen
================
*/
void XSendScreenData(sXScreenData *pInput)
{
    sXScreenData *pData;

    pData = (sXScreenData *) XAddToControlDMA(2);
    *pData = *pInput;
}

/*
================
XResetPipeline

Loads the program of the vector unit if it has another one, and tells it to start anew
================
*/
void XResetPipeline(void)
{
    sXClass *pXClass = &gXClass;
    u32 *pIData;

    if (!XDMAIsLoaded(gPipe_VUProg)) {
        XDMALoadProg(gPipe_VUProg);
        XDMAAddCall(gPipe_StaticData);
    }

    pXClass->pCurrentPipe = NULL;
    pXClass->currPrimitive = 0xFFFFFFFF;
    pXClass->currGifTag = 0xFFFFFFFF;

    XStartControlDMA();

    pIData = (u32 *) XAddToControlDMA(1);

    *pIData++ = 0;
    *pIData++ = 0;
    *pIData++ = 0;
    *pIData++ = XCMD_RESET;

    XSendScreenData(&gScreenData);

    XDMAAddCall(pXClass->pControlDMA);
    XEndControlDMA();

    pXClass->dirtyRenderStates = XDIRTY_ALL;
}

/*
================
XChangeToPipeLine

Changes to a pipeline, and to the program of the vector unit that knows pipelines
================
*/
void XChangeToPipeLine(sXPipeLine *pPipeline)
{
    sXClass *pXClass = &gXClass;

    if (!XDMAIsLoaded(gPipe_VUProg)) {
        XRenderStateSetupForPipeline();
        XDMALoadProg(gPipe_VUProg);
        XDMAAddCall(gPipe_StaticData);
        XResetPipeline();
    }

    XStartControlDMA();
    XSpecifyPipeline(pPipeline);
    XDMAAddCall(pXClass->pControlDMA);
    XEndControlDMA();
}
