// XVIDEO.c -- the video mode, and the change to the next picture

#include "common.h"
#include "x/inc/xrenderstate.inl"

/*
================
XVideoInit

Sets the defaults
================
*/
void XVideoInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->screenAdjustX = 0;
    pXClass->screenAdjustY = 0;

    pXClass->ntsc = 0;
    pXClass->interlace = 0;
}

/*
================
XVideoMode

Sets the video mode, and places the buffers in the video memory: two pictures that take turns, behind them the depth, and behind it the textures
================
*/
void XVideoMode(eXVideoMode mode, eXFormat colour, eXFormat depth, s32 width, s32 height)
{
    sXClass *pXClass = &gXClass;
    s16 interlace;
    s16 vidmode;
    s16 colourFormat;
    s16 depthFormat;
    u32 colourBufferSize;
    u32 depthBufferSize;

    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceDmaReset(1);

    interlace = SCE_GS_INTERLACE;
    if (mode == X_PAL_NON_INTERLACED || mode == X_NTSC_NON_INTERLACED) {
        interlace = SCE_GS_NOINTERLACE;
    }
    vidmode = SCE_GS_PAL;
    if (mode == X_NTSC_NON_INTERLACED || mode == X_NTSC_INTERLACED) {
        vidmode = SCE_GS_NTSC;
    }

    sceGsResetPath();

    XGifClearVram();

    sceGsSyncV(0);
    if (interlace == SCE_GS_INTERLACE) {
        sceGsResetGraph(0, SCE_GS_INTERLACE, vidmode, SCE_GS_FRAME);
    } else {
        sceGsResetGraph(0, SCE_GS_INTERLACE, vidmode, SCE_GS_FIELD);
    }

    switch (colour) {
    case X_32BIT:
        colourFormat = SCE_GS_PSMCT32;
        colourBufferSize = 4;
        break;
    case X_16BIT:
        colourFormat = SCE_GS_PSMCT16S;
        colourBufferSize = 2;
        break;
    default:
        colourFormat = SCE_GS_PSMCT32;
        colourBufferSize = 0;
    }
    switch (depth) {
    case X_32BIT:
        depthFormat = SCE_GS_PSMZ32;
        depthBufferSize = 4;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFFFFFF;
        break;
    case X_24BIT:
        depthFormat = SCE_GS_PSMZ24;
        depthBufferSize = 4;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFFFF;
        break;
    case X_16BIT:
        if (colour == X_16BIT) {
            depthFormat = SCE_GS_PSMZ16S;
        } else {
            depthFormat = SCE_GS_PSMZ16;
        }
        depthBufferSize = 2;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFF;
        break;
    default:
        depthFormat = 0;
        depthBufferSize = 0;
    }

    sceGsSetDefDBuff(&pXClass->doubleBufferParam, colourFormat, width, height, 2, depthFormat, SCE_GS_CLEAR);

    if (interlace != SCE_GS_INTERLACE) {
        pXClass->doubleBufferParam.disp[0].dispfb.FBP = 0;
        pXClass->doubleBufferParam.draw0.frame1.FBP = 80;
        pXClass->doubleBufferParam.draw0.zbuf1.ZBP = 160;
        pXClass->doubleBufferParam.disp[1].dispfb.FBP = 80;
        pXClass->doubleBufferParam.draw1.frame1.FBP = 0;
        pXClass->doubleBufferParam.draw1.zbuf1.ZBP = 160;
    }

    pXClass->videoWidth = width;
    pXClass->videoHeight = height;
    pXClass->videoMode = mode;
    pXClass->frameBufferFormat = colour;
    pXClass->depthBufferFormat = depth;

    sceGsSetDefClear(&pXClass->doubleBufferParam.clear0, 3, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 128, 0);
    sceGsSetDefClear(&pXClass->doubleBufferParam.clear1, 3, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 128, 0);

    if (vidmode == SCE_GS_NTSC) {
        pXClass->doubleBufferParam.disp[0].display.DX = pXClass->screenAdjustX * 3 + 620;
        pXClass->doubleBufferParam.disp[1].display.DX = pXClass->screenAdjustX * 3 + 620;
        pXClass->doubleBufferParam.disp[0].display.DY = pXClass->screenAdjustY + 46;
        pXClass->doubleBufferParam.disp[1].display.DY = pXClass->screenAdjustY + 46;
    } else {
        pXClass->doubleBufferParam.disp[0].display.DX = pXClass->screenAdjustX * 3 + 656;
        pXClass->doubleBufferParam.disp[1].display.DX = pXClass->screenAdjustX * 3 + 656;
        pXClass->doubleBufferParam.disp[0].display.DY = pXClass->screenAdjustY + 56;
        pXClass->doubleBufferParam.disp[1].display.DY = pXClass->screenAdjustY + 56;
    }

    pXClass->field = 0;
    pXClass->clearR = 0;
    pXClass->clearG = 0;
    pXClass->clearB = 0;
    pXClass->clearA = 0;
    pXClass->clearDepth = 0;

    colourBufferSize *= width * height;
    depthBufferSize *= width * height;
    pXClass->textureStart = (colourBufferSize * 2 + depthBufferSize) >> 8;
    pXClass->textureStartVRAM = pXClass->textureStart;

    pXClass->depthPointer = colourBufferSize >> 7;
    pXClass->currDepthPointer = pXClass->depthPointer;

    pXClass->ntsc = vidmode == SCE_GS_NTSC;
    pXClass->interlace = interlace;
    pXClass->ps2FrameFormat = colourFormat;
    pXClass->ps2DepthFormat = depthFormat;
}

/*
================
XVideoSwapBuffers

Waits for the drawing and for the screen, and changes to the other picture
================
*/
void XVideoSwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    s32 field;
    sceGsDrawEnv1 *pDraw;

    XTimeBarEnd(0);
    sceGsSyncPath(0, 0);

    field = sceGsSyncV(0);
    XTimeBarStart(0);

    pDraw = &pXClass->doubleBufferParam.draw0;
    if (pXClass->frameNumber & 1) {
        pDraw = &pXClass->doubleBufferParam.draw1;
    }
    pXClass->field = field;
    if (pXClass->interlace) {
        sceGsSetHalfOffset(pDraw, 2048, 2048, field ^ 1);
    }

    sceGsSwapDBuff(&pXClass->doubleBufferParam, pXClass->frameNumber & 1);

    pXClass->frameNumber++;
}

/*
================
XClearColor

Sets the colour for XClear
================
*/
void XClearColor(u8 r, u8 g, u8 b, u8 a)
{
    sXClass *pXClass = &gXClass;

    pXClass->clearR = r;
    pXClass->clearG = g;
    pXClass->clearB = b;
    pXClass->clearA = a;
}

/*
================
XClearDepth

Sets the depth for XClear
================
*/
void XClearDepth(u32 depth)
{
    sXClass *pXClass = &gXClass;

    pXClass->clearDepth = depth;
}

/*
================
XClear

Forgets some settings of the hardware, and clears nothing: each picture is cleared when it starts
================
*/
void XClear(u32 mask)
{
    sXClass *pXClass = &gXClass;

    pXClass->dirtyRenderStates |= XDIRTY_TEST | XDIRTY_ZBUF;
}

/*
================
XVideoAdjust

Moves the picture on the screen
================
*/
void XVideoAdjust(s32 dx, s32 dy)
{
    sXClass *pXClass = &gXClass;

    pXClass->screenAdjustX = dx;
    pXClass->screenAdjustY = dy;

    if (pXClass->ntsc) {
        pXClass->doubleBufferParam.disp[0].display.DX = dx * 3 + 620;
        pXClass->doubleBufferParam.disp[1].display.DX = dx * 3 + 620;
        pXClass->doubleBufferParam.disp[0].display.DY = dy + 46;
        pXClass->doubleBufferParam.disp[1].display.DY = dy + 46;
    } else {
        pXClass->doubleBufferParam.disp[0].display.DX = dx * 3 + 656;
        pXClass->doubleBufferParam.disp[1].display.DX = dx * 3 + 656;
        pXClass->doubleBufferParam.disp[0].display.DY = dy + 56;
        pXClass->doubleBufferParam.disp[1].display.DY = dy + 56;
    }
}

/*
================
XGifClearVram

Fills the video memory with black
================
*/
void XGifClearVram(void)
{
    sceGifPacket gif_pkt;
    sceDmaChan *dmaGIF;
    u32 r;
    u32 g;
    u32 b;
    u32 a;

    dmaGIF = NULL;

    r = g = b = a = 0;

    dmaGIF = sceDmaGetChan(SCE_DMA_GIF);

    sceGifPkInit(&gif_pkt, (u_long128 *) 0x70000000);
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, 0x100000000000800AL);
    sceGifPkAddGsData(&gif_pkt, 14);

    sceGifPkAddGsData(&gif_pkt, 1);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRMODECONT);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_DTHE);

    sceGifPkAddGsData(&gif_pkt, 0x100000);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, 0x03FF000003FF0000L);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkAddGsData(&gif_pkt, 0x30000);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, 6);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkAddGsData(&gif_pkt, 0x3FF03FF0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkTerminate(&gif_pkt);

    sceGsSyncPath(0, 0);

    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt.pBase | 0x80000000), sceGifPkSize(&gif_pkt));
    sceGsSyncPath(0, 0);
}
