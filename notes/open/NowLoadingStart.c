// NowLoadingStart (X/src/NOWLOADING.c, 0x00195BF0, 1360 bytes): 41 of 340 instructions differ (335 instructions: 20 missing, 15 only here, 6 other register)
//
// OPEN: all of it is in lines 294 to 311, the corners of the sprite, and in what follows from them at 357 to 383. The records are equal but for palMod, which has a register in the original ($v0) and none here.
// In the original the compiler doesn't know that palMod is 0: move v0,zero (195D5C, line 294), mtc1 v0,f0 and cvt.s.w (195D64, 195D6C) for pos[0].y and pos[1].y, sw zero for each other 0.0f. And 511.0f is in f1 for pos[2].y
// and pos[3].y, copied to f4 (195D80, line 309) for texture[2].y and texture[3].y: two values for the compiler as well. Here palMod turns into 0.0f, which is loaded once for all of them.
// So something stood in these lines that leaves no code and no block, and behind which the compiler knew nothing any more. The end of the function points there, too: move t1,s7 (19601C) stands behind the second sceGsSetDefClear, as it does here
// only with more basic blocks in the first half.
// Tried, about 110 forms: palMod set in if/else, switch, ?: and one-trip loops, on ntsc, interlace, field1, movie and values known to be 0 (28 to 102 differ); as (f32) palMod * 1.0f, through a pointer, memset and masks; palMod in the other corners;
// an empty loop behind each of the 18 statements (49 to 60); an if, and an if/else, whose values nobody reads, in front of nine statements (44 to 77). With an if/else that the compiler can't turn into a movn, the mtc1 and the cvt.s.w
// come out and the end matches, but gXClass's address is then made anew behind it, which the original doesn't do.

#include "common.h"
#include "texture/inc/texture.h"
#include "x/inc/xrenderstate.inl"

/*
================
NowLoadingStart

Shows the level's picture, one frame of a film that was packed by itself, or black if the level has none, and starts the handler that keeps it on the screen
================
*/
s32 NowLoadingStart(s32 level)
{
    sNowLoading *pNowLoading = &gNowLoading;
    s32 width;
    s32 height;
    u8 *pData = NULL;
    sFMFile *pFile = NULL;
    sTexMgr tex;
    s32 movie;
    u32 vram;
    s32 movieSize;
    sXSprite spr;
    s32 field1;
    s32 palMod;

    field1 = XGetInteger(X_INTEGER_FIELD) ^ (XGetInteger(X_INTEGER_FRAME_NUMBER) & 1);
    movie = level - 1;
    if (movie >= 0 && movie < 10) {
        FMPrepare(0x10000);
        FMOpen(&pFile, gLoadingScreens[movie], FM_PERMISSION_READ_ONLY);

        movieSize = FMLength(pFile);
        MemBlockAllocLoAlign((memHandle *) &pData, (movieSize + 15) & 0xFFFFFFF0, 16);

        FMRead(pFile, pData, (movieSize + 15) & 0xFFFFFFF0);
        FMClose(&pFile);
        FMUnPrepare();

        MpegLvlInit();

        vram = gXClass.textureStartVRAM;
        tex.upload = -16;
        tex.tex0_1 = SCE_GS_SET_TEX0(vram, 1024 / 64, SCE_GS_PSMCT16, TexLog2(1024), TexLog2(512), 1, 0, 0, 0, 0, 0, 0);

        movie = MpegAddTextureScreenLowLevel(pData, movieSize, &vram, SCE_GS_PSMCT16, 0);
        MpegMovieStatus(movie, 9);
        MpegNextFrame(movie);
        MpegMovieToVram(movie);

        MpegLvlTerm();

        MemBlockFree((memHandle *) &pData);

        palMod = 0;
        spr.r = spr.g = spr.b = spr.a = 128;
        spr.pos[0].x = 0.0f;
        spr.pos[0].y = palMod;
        spr.pos[1].x = 640.0f;
        spr.pos[1].y = palMod;
        spr.pos[2].x = 640.0f;
        spr.pos[2].y = 511.0f;
        spr.pos[3].x = 0.0f;
        spr.pos[3].y = 511.0f;
        spr.texture[0].x = 0.0f;
        spr.texture[0].y = 0.0f;
        spr.texture[1].x = 639.0f;
        spr.texture[1].y = 0.0f;
        spr.texture[2].x = 639.0f;
        spr.texture[2].y = 511.0f;
        spr.texture[3].x = 0.0f;
        spr.texture[3].y = 511.0f;

        XSetTexture((sSTX *) &tex);

        if (gXClass.ntsc) {
            XScissor(0, 0, 640, 480);
        } else {
            XScissor(0, 0, 640, 512);
        }

        XClearColor(0, 0, 0, 0);
        XClear(3);
        XDisable(X_BLEND);
        XSprite(&spr);
        XSwapBuffers();

        XClear(3);
        XSprite(&spr);
        XSwapBuffers();

        pNowLoading->loop = 0;
    } else {
        if (gXClass.ntsc) {
            XScissor(0, 0, 640, 480);
        } else {
            XScissor(0, 0, 640, 512);
        }

        XClearColor(0, 0, 0, 0);
        XClear(3);
        XDisable(X_BLEND);
        XSwapBuffers();
        XSwapBuffers();
        XSwapBuffers();
        XSwapBuffers();
    }

    width = XGetInteger(X_INTEGER_WIDTH);
    height = XGetInteger(X_INTEGER_HEIGHT);
    sceGsSetDefDBuff(&pNowLoading->doubleBufferParam, gXClass.ps2FrameFormat, XGetInteger(X_INTEGER_WIDTH), XGetInteger(X_INTEGER_HEIGHT), 2,
            SCE_GS_PSMZ32, 0);
    sceGsSetDefClear(&pNowLoading->doubleBufferParam.clear0, 1, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 128, 0);
    sceGsSetDefClear(&pNowLoading->doubleBufferParam.clear1, 1, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 128, 0);

    if (field1 == 0) {
        pNowLoading->fixed = 1;
    } else {
        pNowLoading->fixed = 0;
    }

    if (gXClass.ntsc) {
        pNowLoading->doubleBufferParam.disp[0].display.DX = gXClass.screenAdjustX * 3 + 620;
        pNowLoading->doubleBufferParam.disp[1].display.DX = gXClass.screenAdjustX * 3 + 620;
        pNowLoading->doubleBufferParam.disp[0].display.DY = gXClass.screenAdjustY + 46;
        pNowLoading->doubleBufferParam.disp[1].display.DY = gXClass.screenAdjustY + 46;
    } else {
        pNowLoading->doubleBufferParam.disp[0].display.DX = gXClass.screenAdjustX * 3 + 656;
        pNowLoading->doubleBufferParam.disp[1].display.DX = gXClass.screenAdjustX * 3 + 656;
        pNowLoading->doubleBufferParam.disp[0].display.DY = gXClass.screenAdjustY + 56;
        pNowLoading->doubleBufferParam.disp[1].display.DY = gXClass.screenAdjustY + 56;
    }

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        pNowLoading->interruptHandler = AddIntcHandler(INTC_VBLANK_S, NowLoadingHandler, 0);
        pNowLoading->disableInterrupt = EnableIntc(INTC_VBLANK_S);
    }

    TexMgrReset();

    return 1;
}
