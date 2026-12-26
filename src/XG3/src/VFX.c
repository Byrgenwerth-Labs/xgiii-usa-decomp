// VFX.c -- the effects: particles, lightning, lights, rain and snow, lens flares, what bursts, locks and fades on the screen

#include "common.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/vecmat.h"
#include "x/inc/xmath.inl"
#include "x/inc/xrenderstate.inl"
#include "x/inc/xmd.h"
#include "texture/inc/texture.h"
#include "xg3/inc/vfx.h"

char teamIonTrails[6][32] = {
    "Ion drive palus",
            "Ion drive terra",
            "Ion drive phase",
            "Ion drive vixen",
            "Ion drive talon",
            "Ion drive starcom"
        };
u32 tweakVfxTrans[10] = {
    0x8A8A8A, 0x959595, 0x8C8C8C, 0x8A8A8A, 0x9A9A9A, 0x8B8B8B, 0x8A8A8A, 0x9F9F9F, 0x939393, 0x8A8A8A
    };
u32 testFade = 5;
sVfxClass gVfxVar;
u32 zStore[64][64];

/*
================
VfxCalcTextureReserveSpace

How much of the graphics memory the films need that run on textures: a buffer of 128 by 128, the six films of the effects and the six of the track.
The size counts in units of 128 pixels
================
*/
s32 VfxCalcTextureReserveSpace(void)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, s;
    sVfxMPEG *first;

    first = &pG->pVfxRes->fogMovie;
    s = 128 * 128;
    pG->levelStart = 0;

    for (i = 0; i < 6; i++) {
        s += ((u16 *) first->movieData)[4] * ((u16 *) first->movieData)[5];
        first++;
    }

    for (i = 0; i < 6; i++) {
        if (gLevelVar.pLevelRes->pLevelMpegs[i].movieData) {
            s += ((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[4] * ((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[5];
        }
    }

    return (s >> 7) + 1;
}

f32 FXtweak[4] = { 1600.0f, 40.0f, 100.0f };

/*
================
VfxInit

Builds the table of sines and the grid for VfxScreenFX, says where in the scratchpad memory the strips are built, loads XG3.VFX, reserves the
graphics memory for the films of the effects, and starts the random generator
================
*/
void VfxInit(void)
{
    sVfxClass *pG = &gVfxVar;
    s32 i;
    f32 f;

    gCountDownTicker = 0.0f;
    pG->pSTARTVertexList = (f32 *) 0x70000100;
    pG->pSTARTUVList = (f32 *) 0x70002100;
    pG->pSTARTColourList = (u32 *) 0x70003100;
    pG->pSTARTEdgeList = (u8 *) 0x70003900;
    pG->changeScale = 1.0f;

    for (i = 0; i < 4096; i++) {
        f = (i - 2048) / 2048.0f;
        f = sinf(f * PI);
        pG->sineTable[i] = f;
    }

    {
        s32 u, v;
        f32 x, y;

        for (u = 0; u < 12; u++) {
            for (v = 0; v < 12; v++) {
                x = u - 6.0f;
                y = v - 6.0f;
                pG->wobbleGrid[u][v] = sqrtf(x * x + y * y) * FXtweak[0];
            }
        }
    }

    pG->vfxFrameCounter = 0.0f;
    pG->numLights = 0;
    pG->numLightNext = 0;
    pG->scrWidth = 640;
    pG->vfxFrameRate = 60;
    pG->scrHeight = 512;
    pG->vfxOneOverFrameRate = 1.0f / 60.0f;
    pG->gTempleFires = 0;

    gVfxVar.pVfxRes = NULL;
    FMPrepare(0x100000);
    ResLoad("XG3.VFX", (void **) &gVfxVar.pVfxRes);
    FMUnPrepare();

    i = VfxCalcTextureReserveSpace();
    XTexResetVRAM();
    pG->vramStart = XTexReserveVRAM(i * 256);
    VfxVu0_random_init(33164876.0f);
}

/*
================
VfxTerm

Frees the list of effects and their resources
================
*/
void VfxTerm(void)
{
    sVfxClass *pG = &gVfxVar;

    pG->hasInit = 0;

    if (pG->pVfxList) {
        MemBlockFree((memHandle *) &pG->pVfxList);
    }

    if (pG->pVfxRes) {
        MemBlockFree((memHandle *) &pG->pVfxRes);
    }
}

/*
================
VfxLvlInit

Sets the effects up for a level: the textures in the video memory that films and shadows are drawn into, the films themselves, the lights of the
level, the weather, and the effects that stay with each bike
================
*/
void VfxLvlInit(void)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, n;
    sVfx_LightDef *pLightRes;
    sVfx_LightDef lightDef;
    u32 vramBW;
    sVec3 vec;
    sCycle *pCycle;

    pG->hasInit = 1;
    pG->levelStart = 1;
    MpegLvlInit();
    gCountDownTicker = 0.0f;

    if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN) {
        pG->sunOn = 0;
        pG->camFlashesOn = 0;
        pG->vfxHeader = NULL;
        pG->vfxFooter = NULL;
    }

    pG->screen.header.upload = -16;
    pG->screenPrev.header.upload = -16;
    pG->shadowTex.header.upload = -16;
    pG->shadowTex.header.tex0_1 = SCE_GS_SET_TEX0(pG->vramStart >> 8, 2, SCE_GS_PSMCT16, TexLog2(128), TexLog2(128), 1, 0, 0, 0, 0, 0, 0);

    // the films stand behind the shadow in the video memory, each where vramBW says after the one before
    vramBW = (pG->vramStart >> 8) + 128;

    // fog
    pG->mpegTexMgr[0].upload = -16;
    pG->mpegTexMgr[0].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->fogMovie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->fogMovie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->fogMovie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->fogMovie.movieData, pG->pVfxRes->fogMovie.movieSize, &vramBW, 2, 2);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // fire
    pG->mpegTexMgr[1].upload = -16;
    pG->mpegTexMgr[1].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->fireMovie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->fireMovie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->fireMovie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->fireMovie.movieData, pG->pVfxRes->fireMovie.movieSize, &vramBW, 2, 0);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // smoke
    pG->mpegTexMgr[2].upload = -16;
    pG->mpegTexMgr[2].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->smokeMovie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->smokeMovie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->smokeMovie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->smokeMovie.movieData, pG->pVfxRes->smokeMovie.movieSize, &vramBW, 2, 0);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // yellow
    pG->mpegTexMgr[3].upload = -16;
    pG->mpegTexMgr[3].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->yellaMovie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->yellaMovie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->yellaMovie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->yellaMovie.movieData, pG->pVfxRes->yellaMovie.movieSize, &vramBW, 2, 0);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // a fire of 128 pixels
    pG->mpegTexMgr[4].upload = -16;
    pG->mpegTexMgr[4].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->fire128Movie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->fire128Movie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->fire128Movie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->fire128Movie.movieData, pG->pVfxRes->fire128Movie.movieSize, &vramBW, 2, 0);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // the leech weapon's
    pG->mpegTexMgr[5].upload = -16;
    pG->mpegTexMgr[5].tex0_1 = SCE_GS_SET_TEX0(vramBW, ((u16 *) pG->pVfxRes->leechMovie.movieData)[4] >> 6, SCE_GS_PSMCT16,
            TexLog2(((u16 *) pG->pVfxRes->leechMovie.movieData)[4]), TexLog2(((u16 *) pG->pVfxRes->leechMovie.movieData)[5]),
            1, 0, 0, 0, 0, 0, 0);
    n = MpegAddTextureMovieLowLevel(pG->pVfxRes->leechMovie.movieData, pG->pVfxRes->leechMovie.movieSize, &vramBW, 2, 0);
    MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);

    // the films of the level's own textures
    for (i = 0; i < 6; i++) {
        if (gLevelVar.pLevelRes->pLevelMpegs[i].movieData) {
            if (((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[5] == 192) {
                gLevelVar.pLevelRes->pLevelMpegs[i].mpegTex->header.upload = -16;
                gLevelVar.pLevelRes->pLevelMpegs[i].mpegTex->header.tex0_1
                        = SCE_GS_SET_TEX0(vramBW + 64, 2, SCE_GS_PSMCT16, TexLog2(128), TexLog2(128), 1, 0, 0, 0, 0, 0, 0);
            } else {
                gLevelVar.pLevelRes->pLevelMpegs[i].mpegTex->header.upload = -16;
                gLevelVar.pLevelRes->pLevelMpegs[i].mpegTex->header.tex0_1
                        = SCE_GS_SET_TEX0(vramBW, ((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[4] >> 6, SCE_GS_PSMCT16,
                            TexLog2(((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[4]),
                            TexLog2(((u16 *) gLevelVar.pLevelRes->pLevelMpegs[i].movieData)[5]), 1, 0, 0, 0, 0, 0, 0);
            }

            n = MpegAddTextureMovieLowLevel(gLevelVar.pLevelRes->pLevelMpegs[i].movieData, gLevelVar.pLevelRes->pLevelMpegs[i].movieSize, &vramBW, 2,
                    gLevelVar.pLevelRes->pLevelMpegs[i].frameRate);
            MpegMovieStatus(n, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);
        }
    }

    pG->sun3Dpos.x = 746.0f;
    pG->sun3Dpos.y = 1021.0f;
    pG->sun3Dpos.z = 1345.0f;
    pG->numLights = 0;
    pG->numLightNext = 0;
    pG->paused = 0;
    pG->fadeOn = 0;
    pG->fadeType = 8;
    pG->scrFXOn[0] = pG->scrFXOn[1] = 0;
    pG->scrFXType[0] = pG->scrFXType[1] = 0;
    VfxFadeSetOff(testFade);

    TaskSet(&pG->lockOnTask, VfxLockonUpdates, NULL, 0);
    TaskCachedInsert(&pG->lockOnTask);

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        pG->screenColourWeight = tweakVfxTrans[gGameVar.level - 1];
    } else {
        pG->screenColourWeight = 0x868686;
    }

    for (i = 0; i < 12; i++) {
        pG->boomCycle[i].count = 0;

        for (n = 0; n < 12; n++) {
            pG->boomCycle[i].pNode[n] = NULL;
        }
    }

    n = gLevelVar.pLevelRes->pWorld->numVFX;

    if (n) {
        pLightRes = (sVfx_LightDef *) gLevelVar.pLevelRes->pWorld->ppVFX;

        for (i = 0; i < n; i++) {
            lightDef.pos.x = pLightRes->pos.x;
            lightDef.pos.y = pLightRes->pos.y;
            lightDef.pos.z = pLightRes->pos.z;
            lightDef.r = pLightRes->r;
            lightDef.g = pLightRes->g;
            lightDef.b = pLightRes->b;
            lightDef.type = pLightRes->type;
            lightDef.size = pLightRes->size;
            VfxAddLight(&lightDef);
            pLightRes++;
        }
    }

    // what the vector unit takes for each effect
    pG->vu0HalfScreenX = 320.5f;
    pG->vu0HalfScreenY = (pG->scrHeight >> 1) - 1.0f;
    pG->vu0DistortConstants.x = 1.0f / 512.0f;
    pG->vu0DistortConstants.y = -1.0f / 256.0f;
    pG->vu0DistortConstants.z = 1.0f / 1024.0f;
    pG->vu0DistortConstants.w = 1.0f / 512.0f;
    pG->vu0RandOffsets.z = pG->vu0RandOffsets.w = 0.004f;
    pG->vu0RandOffsets.x = pG->vu0RandOffsets.y = 0.006f;

    if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN) {
        if (gGameVar.level == 7) {
            VfxSnowInit();
        } else if (gGameVar.level == 4) {
            VfxRainInit();
        } else if (gGameVar.level == 8) {
            VfxRainInit();
            pG->rain[0].raining = 0;
            pG->rain[1].raining = 0;

            pG->fogColour = 0x1403640;
            pG->fogOn = 0;
            pG->fogNumLayers = 24;
            pG->fogIntAdd = 2.0f;
            pG->fogDistance = 25.0f;
            pG->fogDistAdd = 3.0f;
            pG->fogDistScale = 1.0f;
        }
    }

    {
        s32 i;
        s32 h = 0;

        // the bikes have their lights on where it is dark
        if (gGameVar.level == 8 || gGameVar.level == 5 || gGameVar.level == 2) {
            h = 1;
        }

        if (gGameVar.level == 1) {
            vec.x = -763.8f;
            vec.y = -15.0f;
            vec.z = -1156.5f;
            VfxAddNew(0x100, NULL, 0, NULL, &vec, NULL, "Waterfall");
            vec.x = -744.8f;
            vec.y = -339.0f;
            vec.z = -1240.5f;
            VfxAddNew(0x100, NULL, 0, NULL, &vec, NULL, "Waterfall splash");
        }

        for (i = 0; i < 12; i++) {
            pCycle = gCycleVar.pCycles[i];

            if (pCycle) {
                pCycle->headlightOn = h;
                pCycle->VfxIonL1 = VfxAddNew(0x143, pCycle, 0, NULL, NULL, NULL, teamIonTrails[pCycle->team]);
                pCycle->VfxIonL2 = VfxAddNew(0x1303, pCycle, 0, NULL, NULL, NULL, "Ion drive sparkle");
                pCycle->VfxIonL3 = VfxAddNew(0x1303, pCycle, 0, NULL, NULL, NULL, "Ion drive bits");
                pCycle->VfxIonR1 = VfxAddNew(0x144, pCycle, 0, NULL, NULL, NULL, teamIonTrails[pCycle->team]);
                pCycle->VfxIonR2 = VfxAddNew(0x1304, pCycle, 0, NULL, NULL, NULL, "Ion drive sparkle");
                pCycle->VfxIonR3 = VfxAddNew(0x1304, pCycle, 0, NULL, NULL, NULL, "Ion drive bits");
                VfxAddNew(0x43, pCycle, 0, NULL, NULL, NULL, "Engine heat haze");
                VfxAddNew(0x44, pCycle, 0, NULL, NULL, NULL, "Engine heat haze");

                if (gGameVar.level == 7) {
                    pCycle->pVfxWeather = VfxAddNew(0x341, pCycle, 0, NULL, NULL, NULL, "Bike snow");
                } else if (gGameVar.level == 4 || gGameVar.level == 8) {
                    pCycle->pVfxWeather = VfxAddNew(0x341, pCycle, 0, NULL, NULL, NULL, "Bike rain");
                }
            }
        }
    }
}

/*
================
VfxLvlTerm

Ends the effects of a race: stops their films and deletes all effects. When this happens while the race is counted down, and the player doesn't quit,
the temple's fires stay
================
*/
void VfxLvlTerm(void)
{
    sVfxClass *pG = &gVfxVar;
    sMpegClass *pMG = &gMpegVar;
    sVfx_Object *pVfx, *pVfxNew;
    s32 i;

    MpegLvlTerm();
    pG->levelStart = 0;

    for (i = 0; i < 16; i++) {
        if (pMG->movies[i].dataFile) {
            MpegFreeMovie(i);
        }
    }

    pVfx = pG->vfxHeader;

    if (pVfx) {
        do {
            pVfxNew = pVfx->Next;

            if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN || gMainVar.status == MAIN_STATUS_QUIT || (strcmp(pVfx->name, "Temple fire") != 0
                    && strcmp(pVfx->name, "Temple fire smoke") != 0 && strcmp(pVfx->name, "Temple fire haze") != 0)) {
                VfxDelete(pVfx);
            }
        } while ((pVfx = pVfxNew) != NULL);
    }

    if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN) {
        for (i = 0; i < 16; i++) {
            pG->pTempleFires[0][i] = NULL;
            pG->pTempleFires[1][i] = NULL;
            pG->pTempleFires[2][i] = NULL;
        }

        pG->gTempleFires = 0;
    }

    TaskDelete(&pG->lockOnTask);
}

/*
================
VfxSetup

Does nothing
================
*/
void VfxSetup(void)
{
}

/*
================
VFDConstructDaemon

Is called when a file with the definitions of the effects has been loaded: takes a copy of its list, which ends with an entry without a name. The
resource itself isn't kept
================
*/
void *VFDConstructDaemon(void *pResource)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_ObjectDef *pVfxList;
    s32 length = 0;

    printf("VFDConstructDaemon run...\n");
    pVfxList = pResource;

    while (pVfxList->name[0] != 0) {
        length += sizeof(sVfx_ObjectDef);
        pVfxList++;
    }

    length += 4;
    MemBlockAllocLoAlign((memHandle *) &pG->pVfxList, length, 2048);
    memcpy(pG->pVfxList, pResource, length);

    return NULL;
}

/*
================
VfxSaveEdit

Does nothing
================
*/
void VfxSaveEdit(void)
{
}

/*
================
VfxSetupCameraMatrix

Prepares what the vector unit needs of the camera of this frame: its place, its matrix in both directions, and the distances that turn a direction
into a place on the screen. The matrix is sent to the drawing library, too
================
*/
void VfxSetupCameraMatrix(void)
{
    sVfxClass *pG = &gVfxVar;
    sCamera *pCamera = gCameraVar.pCamera;
    sXClass *pXClass = &gXClass;
    f32 fov; // our name

    pG->vu0CameraInvMat.Xx = pCamera->mat.Xx;
    pG->vu0CameraInvMat.Xy = pCamera->mat.Yx;
    pG->vu0CameraInvMat.Xz = pCamera->mat.Zx;
    pG->vu0CameraInvMat.Xw = 0.0f;
    pG->vu0CameraInvMat.Yx = pCamera->mat.Xy;
    pG->vu0CameraInvMat.Yy = pCamera->mat.Yy;
    pG->vu0CameraInvMat.Yz = pCamera->mat.Zy;
    pG->vu0CameraInvMat.Yw = 0.0f;
    pG->vu0CameraInvMat.Zx = pCamera->mat.Xz;
    pG->vu0CameraInvMat.Zy = pCamera->mat.Yz;
    pG->vu0CameraInvMat.Zz = pCamera->mat.Zz;
    pG->vu0CameraInvMat.Zw = 0.0f;

    pG->vu0CameraMat.Xx = pCamera->mat.Xx;
    pG->vu0CameraMat.Xy = pCamera->mat.Xy;
    pG->vu0CameraMat.Xz = pCamera->mat.Xz;
    pG->vu0CameraMat.Xw = 0.0f;
    pG->vu0CameraMat.Yx = pCamera->mat.Yx;
    pG->vu0CameraMat.Yy = pCamera->mat.Yy;
    pG->vu0CameraMat.Yz = pCamera->mat.Yz;
    pG->vu0CameraMat.Yw = 0.0f;
    pG->vu0CameraMat.Zx = pCamera->mat.Zx;
    pG->vu0CameraMat.Zy = pCamera->mat.Zy;
    pG->vu0CameraMat.Zz = pCamera->mat.Zz;
    pG->vu0CameraMat.Zw = 0.0f;

    pG->v3CameraMat = pCamera->mat;
    Mat33_CopyTransp(&pG->v3CameraInvMat, &pCamera->mat);
    pG->vu0CameraPos.x = pCamera->pos.x;
    pG->vu0CameraPos.y = pCamera->pos.y;
    pG->vu0CameraPos.z = pCamera->pos.z;

    fov = XGetFloat(X_FLOAT_FOV);
    pG->vu0CameraDValX = pXClass->videoWidth * 0.5f / tanf(fov * 0.5f * RADIANS_PER_DEGREE);
    pG->vu0CameraDValY = pG->vu0CameraDValX * ((f32) pG->scrHeight / (f32) pXClass->videoWidth * pXClass->aspect);

    XStartControlDMA();
    XSupplyMatrixEtc(NULL, &pCamera->mat, &pCamera->pos);
    XSendControlDMA();
    XEndControlDMA();
}

/*
================
VfxDelete

Takes an effect out of the list and frees it with its particles
================
*/
void VfxDelete(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;

    if (pVfx->Prev) {
        pVfx->Prev->Next = pVfx->Next;
    }

    if (pVfx->Next) {
        pVfx->Next->Prev = pVfx->Prev;
    }

    if (pVfx == pG->vfxHeader) {
        pG->vfxHeader = pVfx->Next;

        if (pG->vfxHeader) {
            pG->vfxHeader->Prev = NULL;
        }
    }

    if (pVfx == pG->vfxFooter) {
        pG->vfxFooter = pVfx->Prev;

        if (pG->vfxFooter) {
            pG->vfxFooter->Next = NULL;
        }
    }

    MemBlockFree((memHandle *) &pVfx->pParticles);
    MemBlockFree((memHandle *) &pVfx);
}

/*
================
VfxKill

Lets an effect end: it makes no new particles, and VfxUpdate deletes it when the last one has gone. One that hangs on a weapon is to be taken off it
================
*/
void VfxKill(sVfx_Object *pVfx)
{
    pVfx->lifeSpan = 0.0f;

    // BUG: the type also has the bits from 0x40 up, with which nearly all effects of weapons are started: they keep hanging on a weapon that is gone
    if (pVfx->attachTypeStart == 10 || pVfx->attachTypeEnd == 10) {
        pVfx->pAttachmentStart = NULL;
        pVfx->pAttachmentEnd = NULL;
    }
}

/*
================
VfxUpdate

Runs once a frame, before anything is drawn. Every effect follows the things it hangs on, or its own velocity, then its handler moves the particles,
and as long as it lives its creator makes new ones. An effect whose time is over is deleted when its last particle has gone
================
*/
void VfxUpdate(tTime time)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx, *pVfxcopy;
    f32 f;
    sP2Ray ray;
    sVec3 vec;
    sP2Poly *pPoly;

    pG->curTime = time;
    VfxSetupCameraMatrix();

    if (!(gGameVar.gameTimer.flags & TIMER_PAUSED)) {
        pG->paused = 0;
    } else {
        pG->paused = 1;
    }

    VfxDoKillCycle();
    VfxAlterBikeWeather();
    VfxIonTrials();

    for (pVfx = pG->vfxHeader; pVfx; pVfx = pVfx->Next) {
        if (pVfx->pAttachmentStart || pVfx->pAttachmentEnd) {
            VfxAttachTo(pVfx);
        }

        if (pVfx->attachTypeStart & 0x80) {
            f = pVfx->lifeSpan;

            if (f < 0.0f) {
                f = 0.0f;
            }

            f = 1.0f - f / pVfx->lifeSpanInit;
            pVfx->pos.x = pVfx->posStart.x + (pVfx->posEnd.x - pVfx->posStart.x) * f;
            pVfx->pos.y = pVfx->posStart.y + (pVfx->posEnd.y - pVfx->posStart.y) * f;
            pVfx->pos.z = pVfx->posStart.z + (pVfx->posEnd.z - pVfx->posStart.z) * f;
        } else if (pVfx->attachTypeStart & 0x800) {
            vec = pVfx->pos;
            Vec3_Add(&pVfx->pos, &pVfx->pos, &pVfx->posEnd);
            ray.s = vec;
            ray.e = pVfx->pos;
            pVfx->posEnd.y -= 0.025f;
            pPoly = ColX_FoolProofRayCastHandlesOW(&ray, gpOctTree->pNodes);

            if (pPoly) {
                Vec3_Scale(&pVfx->posEnd, 0.5f);
                ColX_ReflectRayPoly(&pVfx->posEnd, &pPoly->n);
            }
        } else {
            pVfx->pos = pVfx->posStart;
        }

        if (pVfx->counter && !pG->paused) {
            if (pVfx->Handler) {
                pVfx->Handler(pVfx);
            }
        }

        if (pVfx->lifeSpan > 0.0f) {
            pVfx->lifeSpan -= pG->vfxOneOverFrameRate;

            if (pVfx->Creator) {
                pVfx->Creator(pVfx);
            }
        }
    }

    pVfx = pG->vfxHeader;

    while (pVfx) {
        if (pVfx->lifeSpan <= 0.0f && pVfx->counter == 0) {
            if (pVfx->Prev) {
                pVfx->Prev->Next = pVfx->Next;
            }

            if (pVfx->Next) {
                pVfx->Next->Prev = pVfx->Prev;
            }

            if (pVfx == pG->vfxHeader) {
                pG->vfxHeader = pVfx->Next;

                if (pG->vfxHeader) {
                    pG->vfxHeader->Prev = NULL;
                }
            }

            if (pVfx == pG->vfxFooter) {
                pG->vfxFooter = pVfx->Prev;

                if (pG->vfxFooter) {
                    pG->vfxFooter->Next = NULL;
                }
            }

            pVfxcopy = pVfx->Next;
            MemBlockFree((memHandle *) &pVfx->pParticles);
            MemBlockFree((memHandle *) &pVfx);
            pVfx = pVfxcopy;
        } else {
            pVfx = pVfx->Next;
        }
    }
}

/*
================
VfxAttachTo

Moves the start and the end of an effect with the things they hang on
================
*/
void VfxAttachTo(sVfx_Object *pVfx)
{
    if (pVfx->pAttachmentStart) {
        VfxAttachThisPos(pVfx, pVfx->attachTypeStart, pVfx->pAttachmentStart, &pVfx->posStart, &pVfx->emitRotate);
    }

    if (pVfx->pAttachmentEnd) {
        VfxAttachThisPos(pVfx, pVfx->attachTypeEnd, pVfx->pAttachmentEnd, &pVfx->posEnd, &pVfx->emitRotate);
    }
}

s32 gTurAngle = -4200;

/*
================
VfxAttachThisPos

Finds the place, and the direction if bit 0x40 or 0x1000 wants it, of what an effect hangs on. The low six bits of attachType say what pAttachment is
and where on it: most are a node of a bike's skeleton, by its tag
================
*/
void VfxAttachThisPos(sVfx_Object *pVfx, s32 attachType, void *pAttachment, sVec3 *pPos, sMat33 *pMat)
{
    sVfxClass *pG = &gVfxVar;
    sVec3 off;
    u32 time;
    sMat33 mat;

    time = pG->curTime;

    switch (attachType & 63) {
    case 1:
        // the middle of a bike
        *pPos = VfxGetBikeCentre(pAttachment);

        if (attachType & 0x1040) {
            *pMat = ((sCycle *) pAttachment)->mat;
        }

        break;
    case 2:
        // where the rail gun shoots
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 5);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 3:
        // the engine on the left, and the rear blaster beside it
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 4);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 4:
        // the same on the right
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 3);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 6:
        // the wheel that leaves skid marks
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 26);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 5:
        // the other wheel
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 23);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 12:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 22);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 13:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 25);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 15:
        // the Vulcan cannon's first barrel
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 7);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 16:
        // its second one
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 6);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 18:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 14);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 19:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 13);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 20:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 18);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 21:
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 17);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 10:
        // a weapon, turned to where it flies
        *pPos = ((sWeapon *) pAttachment)->pos;

        if (attachType & 0x1040) {
            sVec3 zNorm;
            sMat44 mat4;

            zNorm.x = ((sWeapon *) pAttachment)->vel.x;
            zNorm.y = ((sWeapon *) pAttachment)->vel.y;
            zNorm.z = ((sWeapon *) pAttachment)->vel.z;
            VfxVu0MatFaceVector(&mat4, (sVec4 *) &zNorm);
            pMat->Xx = mat4.Xx;
            pMat->Xy = mat4.Xy;
            pMat->Xz = mat4.Xz;
            pMat->Yx = mat4.Yx;
            pMat->Yy = mat4.Yy;
            pMat->Yz = mat4.Yz;
            pMat->Zx = mat4.Zx;
            pMat->Zy = mat4.Zy;
            pMat->Zz = mat4.Zz;
        }

        break;
    case 7:
        // a little above a bike
        *pPos = ((sCycle *) pAttachment)->pos;
        off.x = 0.0f;
        off.y = 280.0f * 0.0009428f;
        off.z = 0.0f;

        if (attachType & 0x1040) {
            *pMat = ((sCycle *) pAttachment)->mat;
            Vec3_MulMat(&off, &off, &((sCycle *) pAttachment)->mat);
        }

        Vec3_Add(pPos, pPos, &off);
        break;
    case 8:
        // a random place around a bike's middle, which stays the same with dontMove
        *pPos = VfxGetBikeCentre(pAttachment);

        if (attachType & 0x40) {
            *pMat = ((sCycle *) pAttachment)->mat;
        }

        if (!pVfx->dontMove) {
            pVfx->storeRandPos.x = (-900.0f + (VfxVu0_random() - 1.0f) * 1800.0f) * 0.0009428f;
            pVfx->storeRandPos.y = (-900.0f + (VfxVu0_random() - 1.0f) * 1800.0f) * 0.0009428f;
            pVfx->storeRandPos.z = (-900.0f + (VfxVu0_random() - 1.0f) * 1800.0f) * 0.0009428f;

            if (attachType & 0x1040) {
                Vec3_MulMat(&off, &pVfx->storeRandPos, &((sCycle *) pAttachment)->mat);
            } else {
                off = pVfx->storeRandPos;
            }

            pVfx->dontMove = 1;
        } else {
            off = pVfx->storeRandPos;

            if (attachType & 0x1040) {
                Vec3_MulMat(&off, &off, &((sCycle *) pAttachment)->mat);
            }
        }

        Vec3_Add(pPos, pPos, &off);
        break;
    case 9:
        // the rear turret, turned by gTurAngle
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 45);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            Mat33_SetRotX(&mat, gTurAngle);
            Mat33_Mul(pMat, &mat, &pVfx->pNode->mat);
        }

        break;
    case 11:
        // in front of the camera
        pPos->x = pG->vu0CameraPos.x;
        pPos->y = pG->vu0CameraPos.y;
        pPos->z = pG->vu0CameraPos.z;
        pMat->Xx = pG->vu0CameraMat.Xx;
        pMat->Xy = pG->vu0CameraMat.Xy;
        pMat->Xz = pG->vu0CameraMat.Xz;
        pMat->Yx = pG->vu0CameraMat.Yx;
        pMat->Yy = pG->vu0CameraMat.Yy;
        pMat->Yz = pG->vu0CameraMat.Yz;
        pMat->Zx = pG->vu0CameraMat.Zx;
        pMat->Zy = pG->vu0CameraMat.Zy;
        pMat->Zz = pG->vu0CameraMat.Zz;
        off.x = 0.0f;
        off.y = 0.0f;
        off.z = 0.1f;
        Vec3_MulMat(&off, &off, pMat);
        Vec3_Add(pPos, pPos, &off);
        break;
    case 14:
        // a random place on a bike
        *pPos = VfxGetBikeCentre(pAttachment);

        if (!pVfx->dontMove) {
            pVfx->storeRandPos.x = -0.1f + (VfxVu0_random() - 1.0f) * 0.2f;
            pVfx->storeRandPos.y = 0.05f + (VfxVu0_random() - 1.0f) * 0.3f;
            pVfx->storeRandPos.z = -0.3f + (VfxVu0_random() - 1.0f) * 0.6f;
            off = pVfx->storeRandPos;

            if (attachType & 0x40) {
                Vec3_MulMat(&off, &off, &((sCycle *) pAttachment)->mat);
            }

            pVfx->dontMove = 1;
        } else {
            off = pVfx->storeRandPos;

            if (attachType & 0x1040) {
                Vec3_MulMat(&off, &off, &((sCycle *) pAttachment)->mat);
            }
        }

        Vec3_Add(pPos, pPos, &off);
        break;
    case 17:
        // a point of the level's script
        *pPos = ((sVfx_TrigPoint *) pAttachment)->pos;
        *pMat = ((sVfx_TrigPoint *) pAttachment)->mat;
        break;
    case 22:
        // the first tube of the flash mortar
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 55);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    case 23:
        // its second one
        if (!pVfx->pNode) {
            pVfx->pNode = SkeletonFindNodeByTag(((sCycle *) pAttachment)->pSkeleton, 56);
        }

        SkeletonUpdateNode(((sCycle *) pAttachment)->pSkeleton, pVfx->pNode, time);
        *pPos = pVfx->pNode->pos;

        if (attachType & 0x1040) {
            *pMat = pVfx->pNode->mat;
        }

        break;
    }
}

/*
================
VfxCreator_Lightning

Adds the points of a lightning. The first and the last one stay on the line between the ends; those between them get a random distance from it, in
vel
================
*/
void VfxCreator_Lightning(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, n, i;
    f32 f;

    pPart = pVfx->pParticles;

    if (pVfx->numCreateInit) {
        n = pVfx->numCreateInit;
        pVfx->numCreateInit = 0;
    } else {
        n = pVfx->numCreateRate;
    }

    for (s = 0; s < n; s++) {
        if (pVfx->counter >= pVfx->numPart) {
            return;
        }

        i = pVfx->footer;

        if (s != 0 && s != n - 1) {
            pPart[i].vel.x = pVfx->partPosInit.x + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.x;
            pPart[i].vel.y = pVfx->partPosInit.y + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.y;
            pPart[i].vel.z = pVfx->partPosInit.z + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.z;
            pPart[i].angle = 1;
        } else {
            pPart[i].vel.x = 0.0f;
            pPart[i].vel.y = 0.0f;
            pPart[i].vel.z = 0.0f;
            pPart[i].angle = 0;
        }

        pPart[i].scaleX = pVfx->partScaleInitX + (VfxVu0_random() - 1.0f) * pVfx->partScaleRand;
        *(u32 *) &pPart[i].r = *(u32 *) pVfx->rgbRamps[4];
        pPart[i].flags = pVfx->flags;
        pPart[i].partLife = 100.0f;
        f = pVfx->partLifeInit + (VfxVu0_random() - 1.0f) * pVfx->partLifeRand;
        f = 100.0f / (f * pG->vfxFrameRate);
        pPart[i].partLifeDelta = f;

        pVfx->footer = (pVfx->footer + 1) % (pVfx->numPart + 1);
        pVfx->counter++;
    }
}

/*
================
VfxCreator_Fog

Adds fog along the line from posStart to posEnd, which drifts away from it to one side or the other
================
*/
void VfxCreator_Fog(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, n, i;
    f32 f;
    sVec3 deltaPos, pos, right;

    pPart = pVfx->pParticles;

    if (pVfx->numCreateInit) {
        n = pVfx->numCreateInit;
        pVfx->numCreateInit = 0;
    } else {
        n = pVfx->numCreateRate;
    }

    deltaPos.x = (pVfx->posEnd.x - pVfx->posStart.x) / n;
    deltaPos.y = (pVfx->posEnd.y - pVfx->posStart.y) / n;
    deltaPos.z = (pVfx->posEnd.z - pVfx->posStart.z) / n;

    right.x = -deltaPos.z;
    right.y = 0.0f;
    right.z = deltaPos.x;
    Vec3_Normalise(&right);

    pos = pVfx->pos;

    for (s = 0; s < n; s++) {
        if (pVfx->counter >= pVfx->numPart) {
            return;
        }

        i = pVfx->footer;
        pPart[i].pos.x = pos.x + pVfx->partPosInit.x + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.x;
        pPart[i].pos.y = pos.y + pVfx->partPosInit.y + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.y;
        pPart[i].pos.z = pos.z + pVfx->partPosInit.z + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.z;

        if ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 1) {
            pPart[i].vel.x = right.x * (pVfx->partVelInit.x + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.x);
            pPart[i].vel.y = right.y * (pVfx->partVelInit.y + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.y);
            pPart[i].vel.z = right.z * (pVfx->partVelInit.z + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.z);
        } else {
            pPart[i].vel.x = -right.x * (pVfx->partVelInit.x + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.x);
            pPart[i].vel.y = -right.y * (pVfx->partVelInit.y + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.y);
            pPart[i].vel.z = -right.z * (pVfx->partVelInit.z + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.z);
        }

        pPart[i].pos.x -= pPart[i].vel.x * 0.5f;
        pPart[i].pos.y -= pPart[i].vel.y * 0.5f;
        pPart[i].pos.z -= pPart[i].vel.z * 0.5f;

        pPart[i].scaleX = pVfx->partScaleInitX + (VfxVu0_random() - 1.0f) * pVfx->partScaleRand;
        *(u32 *) &pPart[i].r = *(u32 *) pVfx->rgbRamps[4];
        pPart[i].partLife = 100.0f;
        f = pVfx->partLifeInit + (VfxVu0_random() - 1.0f) * pVfx->partLifeRand;
        f = 100.0f / (f * pG->vfxFrameRate);
        pPart[i].partLifeDelta = f;

        pos.x += deltaPos.x;
        pos.y += deltaPos.y;
        pos.z += deltaPos.z;
        pVfx->footer = (pVfx->footer + 1) % (pVfx->numPart + 1);
        pVfx->counter++;
    }
}

/*
================
VfxCreator_Particle

Adds particles as long as the effect lives. Their place, velocity, angle, size and life are random within the limits of the definition
================
*/
void VfxCreator_Particle(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, n, i;
    f32 f;

    pPart = pVfx->pParticles;

    if (pVfx->numCreateInit) {
        n = pVfx->numCreateInit;
        pVfx->numCreateInit = 0;
    } else {
        n = pVfx->numCreateRate;
    }

    if (pVfx->lifeSpan <= 0.0f) {
        n = 0;
    }

    for (s = 0; s < n; s++) {
        if (pVfx->counter >= pVfx->numPart) {
            return;
        }

        i = pVfx->footer;
        pPart[i].pos.x = pVfx->partPosInit.x + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.x;
        pPart[i].pos.y = pVfx->partPosInit.y + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.y;
        pPart[i].pos.z = pVfx->partPosInit.z + (VfxVu0_random() - 1.0f) * pVfx->partPosRand.z;

        if (pVfx->attachTypeStart & 0x40) {
            Vec3_MulMat(&pPart[i].pos, &pPart[i].pos, &pVfx->emitRotate);
        }

        if (!(pVfx->attachTypeStart & 0x200)) {
            Vec3_Add(&pPart[i].pos, &pPart[i].pos, &pVfx->pos);
        }

        pPart[i].vel.x = pVfx->partVelInit.x + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.x;
        pPart[i].vel.y = pVfx->partVelInit.y + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.y;
        pPart[i].vel.z = pVfx->partVelInit.z + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.z;

        if (pVfx->attachTypeStart & 0x40) {
            Vec3_MulMat(&pPart[i].vel, &pPart[i].vel, &pVfx->emitRotate);
        }

        pPart[i].angle = (pVfx->partAngleInit + (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % pVfx->partAngleRand) & 0xFFF;
        pPart[i].angleDelta = (pVfx->partAngleDeltaInit + (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % pVfx->partAngleDeltaRand) & 0xFFF;
        f = (VfxVu0_random() - 1.0f) * pVfx->partScaleRand;
        pPart[i].scaleX = pVfx->partScaleInitX + f;
        pPart[i].scaleY = pVfx->partScaleInitY + f;
        *(u32 *) &pPart[i].r = *(u32 *) pVfx->rgbRamps[4];
        pPart[i].flags = pVfx->flags;
        pPart[i].partLife = 100.0f;
        f = pVfx->partLifeInit + (VfxVu0_random() - 1.0f) * pVfx->partLifeRand;
        f = 100.0f / (f * pG->vfxFrameRate);
        pPart[i].partLifeDelta = f;
        pPart[i].latch = 0.0f;

        pVfx->footer = (pVfx->footer + 1) % (pVfx->numPart + 1);
        pVfx->counter++;
    }
}

/*
================
VfxCreator_PartDome

The same with particles that begin on a dome around the effect and fly outwards. For each axis partPosInit and partVelInit count on the negative
side, partPosRand and partVelRand on the positive one
================
*/
void VfxCreator_PartDome(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, n, i;
    f32 f;
    sVec3 dome;

    pPart = pVfx->pParticles;

    if (pVfx->numCreateInit) {
        n = pVfx->numCreateInit;
        pVfx->numCreateInit = 0;
    } else {
        n = pVfx->numCreateRate;
    }

    if (pVfx->lifeSpan <= 0.0f) {
        n = 0;
    }

    for (s = 0; s < n; s++) {
        if (pVfx->counter >= pVfx->numPart) {
            return;
        }

        i = pVfx->footer;
        dome.x = -1000.0f + (VfxVu0_random() - 1.0f) * 2000.0f;
        dome.y = -1000.0f + (VfxVu0_random() - 1.0f) * 2000.0f;
        dome.z = -1000.0f + (VfxVu0_random() - 1.0f) * 2000.0f;
        Vec3_Normalise(&dome);

        pPart[i].vel = dome;

        if (dome.x < 0.0f) {
            dome.x *= -pVfx->partPosInit.x;
            pPart[i].vel.x *= -pVfx->partVelInit.x;
        } else {
            dome.x *= pVfx->partPosRand.x;
            pPart[i].vel.x *= pVfx->partVelRand.x;
        }

        if (dome.y < 0.0f) {
            dome.y *= -pVfx->partPosInit.y;
            pPart[i].vel.y *= -pVfx->partVelInit.y;
        } else {
            dome.y *= pVfx->partPosRand.y;
            pPart[i].vel.y *= pVfx->partVelRand.y;
        }

        if (dome.z < 0.0f) {
            dome.z *= -pVfx->partPosInit.z;
            pPart[i].vel.z *= -pVfx->partVelInit.z;
        } else {
            dome.z *= pVfx->partPosRand.z;
            pPart[i].vel.z *= pVfx->partVelRand.z;
        }

        pPart[i].pos = dome;

        if (pVfx->attachTypeStart & 0x40) {
            Vec3_MulMat(&pPart[i].pos, &pPart[i].pos, &pVfx->emitRotate);
            Vec3_MulMat(&pPart[i].vel, &pPart[i].vel, &pVfx->emitRotate);
        }

        if (!(pVfx->attachTypeStart & 0x200)) {
            Vec3_Add(&pPart[i].pos, &pPart[i].pos, &pVfx->pos);
        }

        pPart[i].angle = (pVfx->partAngleInit + (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % pVfx->partAngleRand) & 0xFFF;
        pPart[i].angleDelta = (pVfx->partAngleDeltaInit + (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % pVfx->partAngleDeltaRand) & 0xFFF;
        f = (VfxVu0_random() - 1.0f) * pVfx->partScaleRand;
        pPart[i].scaleX = pVfx->partScaleInitX + f;
        pPart[i].scaleY = pVfx->partScaleInitY + f;
        *(u32 *) &pPart[i].r = *(u32 *) pVfx->rgbRamps[4];
        pPart[i].partLife = 100.0f;
        f = pVfx->partLifeInit + (VfxVu0_random() - 1.0f) * pVfx->partLifeRand;
        f = 100.0f / (f * pG->vfxFrameRate);
        pPart[i].partLifeDelta = f;

        pVfx->footer = (pVfx->footer + 1) % (pVfx->numPart + 1);
        pVfx->counter++;
    }
}

/*
================
VfxCreator_GunFlare

The same with particles that begin at one point and fly apart like a fan: each one's velocity is turned further around the z axis by
partAngleDeltaInit
================
*/
void VfxCreator_GunFlare(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, n;
    f32 f;
    sVec3 v;

    if (pVfx->numCreateInit) {
        n = pVfx->numCreateInit;
        pVfx->numCreateInit = 0;
    } else {
        n = pVfx->numCreateRate;
    }

    if (pVfx->lifeSpan <= 0.0f) {
        n = 0;
    }

    v = pVfx->partVelInit;
    Vec3_RotZ(&v, (pVfx->partAngleInit + (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % pVfx->partAngleRand) << 4);

    for (s = 0; s < n; s++) {
        if (pVfx->counter >= pVfx->numPart) {
            return;
        }

        pPart = &pVfx->pParticles[pVfx->footer];
        pPart->pos.x = 0.0f;
        pPart->pos.y = 0.0f;
        pPart->pos.z = 0.0f;
        pPart->vel.x = v.x + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.x;
        pPart->vel.y = v.y + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.y;
        pPart->vel.z = v.z + (VfxVu0_random() - 1.0f) * pVfx->partVelRand.z;

        if (pVfx->attachTypeStart & 0x40) {
            Vec3_MulMat(&pPart->pos, &pPart->pos, &pVfx->emitRotate);
            Vec3_MulMat(&pPart->vel, &pPart->vel, &pVfx->emitRotate);
        }

        if (!(pVfx->attachTypeStart & 0x200)) {
            Vec3_Add(&pPart->pos, &pPart->pos, &pVfx->pos);
        }

        Vec3_RotZ(&v, pVfx->partAngleDeltaInit << 4);
        f = (VfxVu0_random() - 1.0f) * pVfx->partScaleRand;
        pPart->scaleX = pVfx->partScaleInitX + f;
        pPart->scaleY = pVfx->partScaleInitY + f;
        *(u32 *) &pPart->r = *(u32 *) pVfx->rgbRamps[4];
        pPart->flags = pVfx->flags;
        pPart->partLife = 100.0f;
        f = pVfx->partLifeInit + (VfxVu0_random() - 1.0f) * pVfx->partLifeRand;
        f = 100.0f / (f * pG->vfxFrameRate);
        pPart->partLifeDelta = f;

        pVfx->footer = (pVfx->footer + 1) % (pVfx->numPart + 1);
        pVfx->counter++;
    }
}

/*
================
VfxHandler_Passive

For particles that stay where they are: finds how far the effect reaches, gives them their colour by their age, blended from two neighbours in
rgbRamps, and takes away those whose time is over
================
*/
void VfxHandler_Passive(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 i, s, off;
    f32 radius;
    sVec3 v;
    u8 *pMult256;

    pMult256 = pG->pVfxRes->pMult256;
    i = pVfx->header;
    pPart = pVfx->pParticles;
    pVfx->radius = 400.0f;
    pVfx->pos = pVfx->posStart;

    while (i != pVfx->footer) {
        if (!(pVfx->attachTypeStart & 0x200)) {
            v.x = fabsf(pPart[i].pos.x - pVfx->pos.x);
            v.y = fabsf(pPart[i].pos.y - pVfx->pos.y);
            v.z = fabsf(pPart[i].pos.z - pVfx->pos.z);
        } else {
            v.x = fabsf(pPart[i].pos.x);
            v.y = fabsf(pPart[i].pos.y);
            v.z = fabsf(pPart[i].pos.z);
        }

        radius = v.x < v.y ? v.y + v.x * 0.5f : v.x + v.y * 0.5f;
        radius = radius < v.z ? v.z + radius * 0.5f : radius + v.z * 0.5f;

        if (radius > pVfx->radius) {
            pVfx->radius = radius;
        }

        s = pPart[i].partLife * 10.23f;
        off = s & 0xFF;
        s >>= 8;

        pPart[i].r = (pMult256 + (pVfx->rgbRamps[s][0] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][0] << 8))[off];
        pPart[i].g = (pMult256 + (pVfx->rgbRamps[s][1] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][1] << 8))[off];
        pPart[i].b = (pMult256 + (pVfx->rgbRamps[s][2] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][2] << 8))[off];

        pPart[i].partLife -= pPart[i].partLifeDelta;

        if (pPart[i].partLife < 0.0f) {
            if (i != pVfx->header) {
                pPart[i] = pPart[pVfx->header];
            }

            pVfx->header = (pVfx->header + 1) % (pVfx->numPart + 1);
            pVfx->counter--;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }
}

/*
================
VfxHandler_Particle

Moves the particles of an effect: turns each one, gives it the colour for its age, and takes out those whose time is up. The effect's radius becomes
the distance of the particle that is furthest away, and the size of the largest one
================
*/
void VfxHandler_Particle(sVfx_Object *pVfx)
{
    sVfx_Particle *pPart;
    s32 i, s, off;
    float radius;
    sVec3 temPos;
    u32 col1, col2;
    f32 largest = 0.0f;

    pVfx->radius = 0.0f;
    i = pVfx->header;
    pPart = pVfx->pParticles;    // nothing reads it

    if (pVfx->attachTypeStart & 0x200) {
        temPos.x = 0.0f;
        temPos.y = 0.0f;
        temPos.z = 0.0f;
    } else {
        temPos = pVfx->pos;
    }

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];
        VfxVu0ParticleMove(pPart, pVfx, &temPos);
        radius = pPart->tempRadius;

        if (radius > pVfx->radius) {
            pVfx->radius = radius;
        }

        if (pPart->scaleX > largest) {
            largest = pPart->scaleX;
        }

        if (pPart->scaleY > largest) {
            largest = pPart->scaleY;
        }

        pPart->angle = (pPart->angle + pPart->angleDelta) & 0xFFF;

        s = pPart->partLife * 10.23f;
        off = s & 0xFF;
        s >>= 8;

        col1 = *(u32 *) pVfx->rgbRamps[s];
        col2 = *(u32 *) pVfx->rgbRamps[s + 1];
        pPart->r = ((col1 & 0xFF) * (255 - off) + (col2 & 0xFF) * off) >> 8;
        pPart->g = (((col1 >> 8) & 0xFF) * (255 - off) + ((col2 >> 8) & 0xFF) * off) >> 8;
        pPart->b = (((col1 >> 16) & 0xFF) * (255 - off) + ((col2 >> 16) & 0xFF) * off) >> 8;
        pPart->a = (((col1 >> 24) & 0xFF) * (255 - off) + ((col2 >> 24) & 0xFF) * off) >> 8;

        pPart->partLife -= pPart->partLifeDelta;

        if (pPart->partLife < 0.0f) {
            if (i != pVfx->header) {
                *pPart = pVfx->pParticles[pVfx->header];
            }

            pVfx->header = (pVfx->header + 1) % (pVfx->numPart + 1);
            pVfx->counter--;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    pVfx->radius += largest;
}

/*
================
VfxHandler_IonStream

Gives the points of an ion trail their colours by their age, blended from two neighbours in rgbRamps, and takes away the oldest point when its time is
over. radius becomes the length of the trail, 3 at most, and in the first seconds of a race less. The points don't move
================
*/
void VfxHandler_IonStream(sVfx_Object *pVfx)
{
    sVfx_Particle *pPart;
    s32 i, s, off;
    u32 col1, col2;

    i = pVfx->header;
    pPart = pVfx->pParticles;
    pPart += i;
    pVfx->radius = VfxVu0dist(&pPart->pos, &pVfx->posStart);

    if (pVfx->radius > 3.0f) {
        pVfx->radius = 3.0f;
    }

    if (gGameVar.gameMode != GAME_MODE_REPLAY_ACTIVE) {
        if (gGameVar.gameTimer.time < 4000) {
            pVfx->radius = 0.5f;
        } else if (gGameVar.gameTimer.time < 7000) {
            pVfx->radius = 1.0f;
        }
    }

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];
        s = pPart->partLife * 10.23f;
        off = s & 0xFF;
        s >>= 8;
        col1 = *(u32 *) pVfx->rgbRamps[s];
        col2 = *(u32 *) pVfx->rgbRamps[s + 1];
        pPart->r = ((col1 & 0xFF) * (255 - off) + (col2 & 0xFF) * off) >> 8;
        pPart->g = ((col1 >> 8 & 0xFF) * (255 - off) + (col2 >> 8 & 0xFF) * off) >> 8;
        pPart->b = ((col1 >> 16 & 0xFF) * (255 - off) + (col2 >> 16 & 0xFF) * off) >> 8;
        pPart->a = ((col1 >> 24) * (255 - off) + (col2 >> 24) * off) >> 8;
        pPart->partLife -= pPart->partLifeDelta;

        if (pPart->partLife < 0.0f) {
            if (i != pVfx->header) {
                *pPart = pVfx->pParticles[pVfx->header];
            }

            pVfx->header++;

            if (pVfx->header == pVfx->numPart + 1) {
                pVfx->header = 0;
            }

            pVfx->counter--;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }
}

/*
================
VfxHandler_Lightning

Lays the points of a lightning on the line from its start to its end, each moved aside by its vel, colours them by their age, and takes away the
oldest when its time is over
================
*/
void VfxHandler_Lightning(sVfx_Object *pVfx)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Particle *pPart;
    s32 s, off, i;
    sVec3 deltaPos, pos;
    u8 *pMult256 = pG->pVfxRes->pMult256;

    pPart = pVfx->pParticles;
    i = pVfx->header;
    pVfx->radius = VfxVu0dist(&pVfx->posEnd, &pVfx->posStart);

    if (pVfx->counter > 1) {
        if (pVfx->attachTypeStart & 0x80) {
            deltaPos.x = (pVfx->pos.x - pVfx->posStart.x) / (pVfx->counter - 1);
            deltaPos.y = (pVfx->pos.y - pVfx->posStart.y) / (pVfx->counter - 1);
            deltaPos.z = (pVfx->pos.z - pVfx->posStart.z) / (pVfx->counter - 1);
            pos = pVfx->posStart;
        } else {
            deltaPos.x = (pVfx->posEnd.x - pVfx->posStart.x) / (pVfx->counter - 1);
            deltaPos.y = (pVfx->posEnd.y - pVfx->posStart.y) / (pVfx->counter - 1);
            deltaPos.z = (pVfx->posEnd.z - pVfx->posStart.z) / (pVfx->counter - 1);
            pos = pVfx->posStart;
        }

        while (i != pVfx->footer) {
            s = pPart[i].partLife * 10.23f;
            off = s & 0xFF;
            s >>= 8;
            pPart[i].pos.x = pos.x + pPart[i].vel.x;
            pPart[i].pos.y = pos.y + pPart[i].vel.y;
            pPart[i].pos.z = pos.z + pPart[i].vel.z;
            pPart[i].scaleX += pVfx->partScaleDelta;

            if (pPart[i].angle) {
                pPart[i].vel.x = pPart[i].vel.x * pVfx->partVelDamp + pVfx->partVelDelta.x;
                pPart[i].vel.y = pPart[i].vel.y * pVfx->partVelDamp + pVfx->partVelDelta.y;
                pPart[i].vel.z = pPart[i].vel.z * pVfx->partVelDamp + pVfx->partVelDelta.z;
                pPart[i].r = (pMult256 + (pVfx->rgbRamps[s][0] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][0] << 8))[off];
                pPart[i].g = (pMult256 + (pVfx->rgbRamps[s][1] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][1] << 8))[off];
                pPart[i].b = (pMult256 + (pVfx->rgbRamps[s][2] << 8))[255 - off] + (pMult256 + (pVfx->rgbRamps[s + 1][2] << 8))[off];
            } else {
                pPart[i].r = 0;
                pPart[i].g = 0;
                pPart[i].b = 0;
            }

            pPart[i].partLife -= pPart[i].partLifeDelta;

            if (pPart[i].partLife < 0.0f) {
                if (i != pVfx->header) {
                    pPart[i] = pPart[pVfx->header];
                }

                pVfx->header = (pVfx->header + 1) % (pVfx->numPart + 1);
                pVfx->counter--;
            }

            pos.x += deltaPos.x;
            pos.y += deltaPos.y;
            pos.z += deltaPos.z;
            i++;

            if (i == pVfx->numPart + 1) {
                i = 0;
            }
        }
    }
}

/*
================
VfxSortFunc

Compares two entries of the list to draw for qsort: the greater distance comes first
================
*/
int VfxSortFunc(void *arg1, void *arg2)
{
    sVfx_Sort *pSort1 = arg1, *pSort2 = arg2; // our names

    if (pSort2->zed < pSort1->zed) {
        return -1;
    }

    return 1;
}

f32 scrTweak[7] = { 0.0f, 0.0f, 1024.0f, 256.0f, 0.0f, 200.0f, 1.0f };

f32 tweakVfxCull = 0.015f;

/*
================
VfxRender

Draws the effects of one player's part of the screen: the effects of the list from far to near, the weather, the lights, and what lies over the whole
picture. Effects that are behind the camera or too small to be seen are left out. screen is the number of the player
================
*/
void VfxRender(u32 screen)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    s32 count, i, test;
    sVfx_Sort *list = NULL, *sofar;
    sVec3 vec, camZed;
    f32 cullDist;
    sCamera *pCamera;

    pCamera = gCameraVar.pCamera;
    XDisable(X_CLIPPING_FUDGE);
    XDisable(X_DITHER);
    XDMAAddFlush();
    XRenderStateEnvMappingFinish();
    gXClass.primOverride = 0;
    XEnable(X_CLIPPING);
    XDisable(X_LIGHTING);
    XDepthMask(0);
    XAlphaFunc(X_COMP_ALWAYS, 0);
    gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
    gXClass.clampMode = X_CLAMP_CLAMP;
    pG->playerScreen = screen;

    if (pG->paused) {
        VfxVu0_random_init(9325.1377f);
    } else {
        pG->vfxFrameCounter += pG->vfxFrameRate * 0.02f;
    }

    VfxSetupCameraMatrix();
    VfxIonZShift();

    // the picture that is being drawn, and the one before it, as textures: they change places with each frame
    if (!(XGetInteger(X_INTEGER_FRAME_NUMBER) & 1)) {
        pG->screenPrev.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER0), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT32, 0, 0, 1);
        pG->screen.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER1), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
    } else {
        pG->screenPrev.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER1), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
        pG->screen.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER0), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
    }

    camZed.x = pCamera->mat.Zx;
    camZed.y = pCamera->mat.Zy;
    camZed.z = pCamera->mat.Zz;
    count = 0;

    for (pVfx = pG->vfxHeader; pVfx; pVfx = pVfx->Next) {
        if (pVfx->counter) {
            count++;
        }
    }

    if (count) {
        if (MemBlockAllocLo((memHandle *) &list, count * sizeof(sVfx_Sort))) {
            sofar = list;
            count = 0;

            for (pVfx = pG->vfxHeader; pVfx; pVfx = pVfx->Next) {
                if (pVfx->counter && pVfx->Renderer) {
                    Vec3_Sub(&vec, &pVfx->pos, &pCamera->pos);
                    sofar->zed = Vec3_Dot(&vec, &camZed) + pVfx->zOffset + 0.00001f;
                    cullDist = XGetFloat(X_FLOAT_FOV_Z_SCALE) * sofar->zed;

                    if (cullDist < 0.0f) {
                        cullDist = 1.0f;
                    }

                    cullDist = pVfx->radius * pVfx->cullFactor / cullDist;

                    if (sofar->zed > -pVfx->radius && cullDist > tweakVfxCull) {
                        sofar->pVfx = pVfx;
                        sofar++;
                        count++;
                    }
                }
            }

            qsort(list, count, sizeof(sVfx_Sort), VfxSortFunc);
            test = 0;

            for (i = 0, sofar = list; i < count; i++, sofar++) {
                XDepthOffset(-sofar->pVfx->zOffset * 1700000.0f * XGetFloat(X_FLOAT_FOV_Z_SCALE));

                // these are too near for the camera inside the cockpit
                if (gCameraVar.pCamera->mode == CAMERA_MODE_CHASE_COCKPIT && (strcmp("Leech grab", sofar->pVfx->name) == 0
                        || strcmp("Leech pull in", sofar->pVfx->name) == 0 || strcmp("Rail gun flash", sofar->pVfx->name) == 0
                        || strcmp("Rail gun rings", sofar->pVfx->name) == 0)) {
                    test = 1;
                    XDisable(X_DEPTH_TEST);
                }

                sofar->pVfx->Renderer(sofar);

                if (sofar->pVfx->Special) {
                    sofar->pVfx->Special(sofar);
                }

                if (test) {
                    XEnable(X_DEPTH_TEST);
                    test = 0;
                }
            }

            MemBlockFree((memHandle *) &list);
        }
    }

    if (gGameVar.level == 7) {
        VfxSnowRender(screen);
    } else if (gGameVar.level == 4 || gGameVar.level == 8) {
        VfxRainRender(screen);
    }

    VfxCullLightList(screen);
    VfxRenderLightList(screen);
    VfxHeadLights();
    VfxBrakeLights();

    if (gGameVar.level != 7) {
        if ((gGameVar.level == 4 || gGameVar.level == 8) && !XGetInteger(X_INTEGER_HIGHRES)) {
            VfxCameraRainRender(screen);
        }
    }

    VfxLockonRender(screen);

    if (pG->sunOn) {
        VfxLensFlare(pG->sun3Dpos, screen);
    }

    VfxSplatToVu1();
    XDepthOffset(0.0f);
    VfxTrg321GO();
    VfxScreenFX(screen);
    VfxFadeScreen();
    VfxRenderer_State(VFX_STATE_DEPTH_TEST_ON);
    XDepthMask(1);
    XVertexPointer(NULL, 0);
    XColorPointer(NULL, 0);
    XTexCoordPointer(NULL, 0);
    XEdgeFlagPointer(NULL, 0);
    gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
    gXClass.clampMode = X_CLAMP_REPEAT;
    XEnable(X_DITHER);
    XEnable(X_CLIPPING_FUDGE);
}

/*
================
VfxRenderer_State

Sets how the pictures of the effects are blended (1 to 32), and switches the test of the depth off (64) or on (128)
================
*/
void VfxRenderer_State(s32 state)
{
    switch (state & 0xFF) {
    case VFX_STATE_ADDITIVE:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_ADDITIVE);
        break;
    case VFX_STATE_SUBTRACTIVE:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_SUBTRACTIVE);
        break;
    case VFX_STATE_MODULATE:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_MODULATE);
        break;
    case VFX_STATE_HALF:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_HALF);
        break;
    case VFX_STATE_SMALL:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_SMALL);
        break;
    case VFX_STATE_ALPHACHANNEL:
        XEnable(X_BLEND);
        XBlendFunc(X_BLEND_ALPHACHANNEL);
        break;
    case VFX_STATE_DEPTH_TEST_OFF:
        XDisable(X_DEPTH_TEST);
        break;
    case VFX_STATE_DEPTH_TEST_ON:
        XEnable(X_DEPTH_TEST);
        break;
    }
}

/*
================
VfxRenderer_Billboard

Draws the particles of an effect as squares that face the camera. Of an effect that is far away only every second particle is drawn. The bits of
attachTypeStart say in which way the places of the particles are turned first: 0x400 with the camera, 0x1000 with the effect, 0x200 relative to the
effect
================
*/
void VfxRenderer_Billboard(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n;
    f32 f;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory

    pVfx = sofar->pVfx;
    i = pVfx->header;
    VfxRenderer_State(pVfx->flags);

    if (pVfx->texture < 26) {
        XSetTexture(&pG->pVfxRes->vfxTex[pVfx->texture]->header);
    } else {
        XSetTexture(&pG->mpegTexMgr[pVfx->texture - 26]);
    }

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    n = 0;

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];

        if (sofar->zed < 20000.0f || (sofar->zed > 20000.0f && i & 1)) {
            pSpr->pos = pPart->pos;

            if (pVfx->attachTypeStart & 0x400) {
                Vec3_MulMat(&pSpr->pos, &pSpr->pos, &pG->v3CameraMat);
            }

            if (pVfx->attachTypeStart & 0x1000) {
                Vec3_MulMat(&pSpr->pos, &pSpr->pos, &pVfx->emitRotate);
            }

            if (pVfx->attachTypeStart & 0x200) {
                Vec3_Add(&pSpr->pos, &pSpr->pos, &pVfx->pos);
            }

            f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
            pSpr->type = 1;
            pSpr->scaleX = pPart->scaleX + f;
            pSpr->scaleY = pPart->scaleY + f;
            pSpr->sinAngle = VfxSin(pPart->angle);
            pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(pPart->angle);
            pSpr->sinAngle2neg = -pSpr->sinAngle;
            VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = *(u32 *) &pPart->r;
            pG->pUVList[0] = 0.0f;
            pG->pUVList[1] = 0.0f;
            pG->pUVList[2] = 1.0f;
            pG->pUVList[3] = 0.0f;
            pG->pUVList[4] = 0.0f;
            pG->pUVList[5] = 1.0f;
            pG->pUVList[6] = 1.0f;
            pG->pUVList[7] = 1.0f;
            *(u32 *) pG->pEdgeList = 1;
            pG->pVertexList += 16;
            pG->pColourList += 4;
            pG->pUVList += 8;
            pG->pEdgeList += 4;
            n++;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    XVertexPointer(pG->pSTARTVertexList, 16);
    XColorPointer((u8 *) pG->pSTARTColourList, 4);
    XTexCoordPointer(pG->pSTARTUVList, 8);
    XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
    XDrawArrays(X_TRIANGLE_STRIP, 0, n * 4);
}

/*
================
VfxRenderer_VelocityBill

The same with squares that face the direction in which each particle flies, not the camera
================
*/
void VfxRenderer_VelocityBill(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n;
    f32 f;
    sVfx_VelocityBill *pVBill = (sVfx_VelocityBill *) 0x70000000;
    sMat44 matVel;

    pVfx = sofar->pVfx;
    i = pVfx->header;
    VfxRenderer_State(pVfx->flags);

    if (pVfx->texture < 26) {
        XSetTexture(&pG->pVfxRes->vfxTex[pVfx->texture]->header);
    } else {
        XSetTexture(&pG->mpegTexMgr[pVfx->texture - 26]);
    }

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    n = 0;

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];

        if (sofar->zed < 20000.0f || (sofar->zed > 20000.0f && i & 1)) {
            pVBill->pos = pPart->pos;
            pVBill->vel = pPart->vel;

            if (pVfx->attachTypeStart & 0x400) {
                Vec3_MulMat(&pVBill->pos, &pVBill->pos, &pG->v3CameraMat);
            }

            if (pVfx->attachTypeStart & 0x1000) {
                Vec3_MulMat(&pVBill->pos, &pVBill->pos, &pVfx->emitRotate);
                Vec3_MulMat(&pVBill->vel, &pVBill->vel, &pVfx->emitRotate);
            }

            if (pVfx->attachTypeStart & 0x200) {
                Vec3_Add(&pVBill->pos, &pVBill->pos, &pVfx->pos);
            }

            f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
            pVBill->type = 6;
            pVBill->scaleX = pPart->scaleX + f;
            pVBill->scaleY = pPart->scaleY + f;
            pVBill->sinAngle = VfxSin(pPart->angle);
            pVBill->cosAngle2 = pVBill->cosAngle = VfxCos(pPart->angle);
            pVBill->sinAngle2neg = -pVBill->sinAngle;
            VfxVu0MatFaceVector(&matVel, (sVec4 *) &pVBill->vel);
            VfxVu0RenderBill((sVfx_CommonSprite *) pVBill, (sVec4 *) pG->pVertexList, &matVel);
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = *(u32 *) &pPart->r;
            pG->pUVList[0] = 0.0f;
            pG->pUVList[1] = 0.0f;
            pG->pUVList[2] = 1.0f;
            pG->pUVList[3] = 0.0f;
            pG->pUVList[4] = 0.0f;
            pG->pUVList[5] = 1.0f;
            pG->pUVList[6] = 1.0f;
            pG->pUVList[7] = 1.0f;
            *(u32 *) pG->pEdgeList = 1;
            pG->pVertexList += 16;
            pG->pColourList += 4;
            pG->pUVList += 8;
            pG->pEdgeList += 4;
            n++;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    XVertexPointer(pG->pSTARTVertexList, 16);
    XColorPointer((u8 *) pG->pSTARTColourList, 4);
    XTexCoordPointer(pG->pSTARTUVList, 8);
    XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
    XDrawArrays(X_TRIANGLE_STRIP, 0, n * 4);
}

f32 test[2] = { 0.0f };

/*
================
VfxRenderer_Distort

Draws particles that distort what is behind them: squares that show the picture of the screen from a place near their own
================
*/
void VfxRenderer_Distort(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n;
    f32 f;
    sVec4 distPos;
    f32 u1, v1, u2, v2, offX;
    sVfx_Distort *pDist = (sVfx_Distort *) 0x70000000; // our name, in the scratchpad memory

    pVfx = sofar->pVfx;
    pPart = pVfx->pParticles;
    i = pVfx->header;
    offX = gSplitVar.screen[pG->playerScreen].centreX / 1024.0f;

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        XEnable(X_DITHER);
    }

    VfxRenderer_State(VFX_STATE_HALF);
    XSetTexture(&pG->screen.header);
    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    n = 0;

    while (i != pVfx->footer) {
        if (sofar->zed < 20000.0f || (sofar->zed > 20000.0f && i & 1)) {
            pDist->pos = pPart[i].pos;

            if (pVfx->attachTypeStart & 0x1000) {
                Vec3_MulMat(&pDist->pos, &pDist->pos, &pVfx->emitRotate);
            }

            if (pVfx->attachTypeStart & 0x200) {
                Vec3_Add(&pDist->pos, &pDist->pos, &pVfx->pos);
            }

            f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
            pDist->scaleX = pPart[i].scaleX + f;
            pDist->scaleY = pPart[i].scaleY + f;
            VfxVu0DistortBill(pDist, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, &distPos);
            u1 = distPos.z;
            v1 = distPos.w;
            u2 = u1 + distPos.x;
            v2 = v1 + distPos.y;
            pG->pUVList[0] = u1 + offX;
            pG->pUVList[1] = v2;
            pG->pUVList[2] = u2 + offX;
            pG->pUVList[3] = v2;
            pG->pUVList[4] = u1 + offX;
            pG->pUVList[5] = v1;
            pG->pUVList[6] = u2 + offX;
            pG->pUVList[7] = v1;
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = pG->screenColourWeight;
            *(u32 *) pG->pEdgeList = 1;
            pG->pVertexList += 16;
            pG->pColourList += 4;
            pG->pUVList += 8;
            pG->pEdgeList += 4;
            n++;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    XVertexPointer(pG->pSTARTVertexList, 16);
    XColorPointer((u8 *) pG->pSTARTColourList, 4);
    XTexCoordPointer(pG->pSTARTUVList, 8);
    XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
    XDrawArrays(X_TRIANGLE_STRIP, 0, n * 4);

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        XDisable(X_DITHER);
    }
}

/*
================
VfxRenderer_SidewaysSmudge

The same as VfxRenderer_Distort for a shimmer: the picture behind moves from side to side, like above a hot road
================
*/
void VfxRenderer_SidewaysSmudge(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n, numVerts = 0;
    f32 f;
    sVec4 distPos;
    f32 u1, v1, u2, v2, offX;
    sVfx_Distort *pDist = (sVfx_Distort *) 0x70000000; // our name, in the scratchpad memory

    pVfx = sofar->pVfx;
    pPart = pVfx->pParticles;
    i = pVfx->header;
    VfxRenderer_State(VFX_STATE_HALF);
    XSetTexture(&pG->screen.header);
    offX = gSplitVar.screen[pG->playerScreen].centreX / 1024.0f;
    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;

    while (i != pVfx->footer) {
        if (sofar->zed < 20000.0f || (sofar->zed > 20000.0f && i & 1)) {
            pDist->pos = pPart[i].pos;

            if (pVfx->attachTypeStart & 0x200) {
                Vec3_Add(&pDist->pos, &pDist->pos, &pVfx->pos);
            }

            f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
            pDist->scaleX = pPart[i].scaleX + f;
            pDist->scaleY = pPart[i].scaleY + f;
            VfxVu0ScreenBill(pDist, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, &distPos);
            u1 = distPos.z;
            v1 = distPos.w;
            u2 = u1 + distPos.x;
            v2 = v1 + distPos.y;
            n = (s32) (v2 * 4095.0f) + gGameVar.gameTimer.time * 8;
            f = VfxSin(n) * 0.005f + offX;
            pG->pUVList[0] = u1 + f;
            pG->pUVList[1] = v2;
            pG->pUVList[2] = u2 + f;
            pG->pUVList[3] = v2;
            n = (s32) (v1 * 4095.0f) + gGameVar.gameTimer.time * 8;
            f = VfxSin(n) * 0.005f + offX;
            pG->pUVList[4] = u1 + f;
            pG->pUVList[5] = v1;
            pG->pUVList[6] = u2 + f;
            pG->pUVList[7] = v1;
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = pG->screenColourWeight;
            *(u32 *) pG->pEdgeList = 1;
            pG->pVertexList += 16;
            pG->pColourList += 4;
            pG->pUVList += 8;
            pG->pEdgeList += 4;
            numVerts += 4;
        }

        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    if (numVerts) {
        XVertexPointer(pG->pSTARTVertexList, 16);
        XColorPointer((u8 *) pG->pSTARTColourList, 4);
        XTexCoordPointer(pG->pSTARTUVList, 8);
        XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
        XDrawArrays(X_TRIANGLE_STRIP, 0, numVerts);
    }
}

/*
================
VfxRenderer_Lightning

Draws the particles of an effect as one strip that faces the camera, from each to the next. The texture is mirrored from piece to piece
================
*/
void VfxRenderer_Lightning(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n = 0, numVerts;
    f32 f;
    u32 rgba, rgbaOld = 0;
    sVec4 v[4];
    sVfx_FacingPoints *pStrip = (sVfx_FacingPoints *) 0x70000000; // our name, in the scratchpad memory

    pVfx = sofar->pVfx;
    i = pVfx->header;
    VfxRenderer_State(pVfx->flags);

    if (pVfx->texture < 26) {
        XSetTexture(&pG->pVfxRes->vfxTex[pVfx->texture]->header);
    } else {
        XSetTexture(&pG->mpegTexMgr[pVfx->texture - 26]);
    }

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    numVerts = 0;

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];

        if (i != pVfx->footer) { // the loop has asked this already
            pStrip->pos = pPart->pos;

            if (n) {
                v[1] = *(sVec4 *) &pPart->pos;
                f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
                pStrip->scale = pPart->scaleX + f;

                if ((i + 1) % (pVfx->numPart + 1) != pVfx->footer) {
                    VfxVu0StripCalc(pStrip, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, v);
                    rgba = *(u32 *) &pPart->r;

                    if (n & 1) {
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 0.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 0.0f;
                    } else {
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 1.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 1.0f;
                    }

                    if (n == 1) {
                        pG->pColourList[0] = pG->pColourList[1] = rgbaOld;
                        pG->pEdgeList[0] = 1;
                        pG->pEdgeList[1] = 0;
                    } else {
                        pG->pColourList[0] = pG->pColourList[1] = rgba;
                        pG->pEdgeList[0] = 0;
                        pG->pEdgeList[1] = 0;
                    }

                    pG->pVertexList += 8;
                    pG->pColourList += 2;
                    pG->pUVList += 4;
                    pG->pEdgeList += 2;
                    numVerts += 2;
                } else {
                    VfxVu0StripCalc2(pStrip, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, v);
                    rgba = *(u32 *) &pPart->r;
                    pG->pColourList[0] = pG->pColourList[1] = rgbaOld;
                    pG->pColourList[2] = pG->pColourList[3] = rgba;

                    if (n & 1) {
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 0.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 0.0f;
                        pG->pUVList[4] = 0.0f;
                        pG->pUVList[5] = 1.0f;
                        pG->pUVList[6] = 1.0f;
                        pG->pUVList[7] = 1.0f;
                    } else {
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 1.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 1.0f;
                        pG->pUVList[4] = 0.0f;
                        pG->pUVList[5] = 0.0f;
                        pG->pUVList[6] = 1.0f;
                        pG->pUVList[7] = 0.0f;
                    }

                    pG->pEdgeList[0] = 0;
                    pG->pEdgeList[1] = 0;
                    pG->pEdgeList[2] = 0;
                    pG->pEdgeList[3] = 0;
                    pG->pVertexList += 16;
                    pG->pColourList += 4;
                    pG->pUVList += 8;
                    pG->pEdgeList += 4;
                    numVerts += 4;
                }
            }
        }

        n++;
        v[0] = *(sVec4 *) &pPart->pos;
        rgbaOld = *(u32 *) &pPart->r;
        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    if (numVerts) {
        XVertexPointer(pG->pSTARTVertexList, 16);
        XColorPointer((u8 *) pG->pSTARTColourList, 4);
        XTexCoordPointer(pG->pSTARTUVList, 8);
        XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
        XDrawArrays(X_TRIANGLE_STRIP, 0, numVerts);
    }
}

/*
================
VfxRenderer_LightningTile

The same with the texture laid once along the whole strip
================
*/
void VfxRenderer_LightningTile(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_Particle *pPart;
    s32 i, n = 0, numVerts;
    f32 f, tile = 0.0f, nTile;
    u32 rgba, rgbaOld = 0;
    sVec4 v[4];
    sVfx_FacingPoints *pStrip = (sVfx_FacingPoints *) 0x70000000; // our name, in the scratchpad memory

    pVfx = sofar->pVfx;
    i = pVfx->header;
    VfxRenderer_State(pVfx->flags);

    if (pVfx->texture < 26) {
        XSetTexture(&pG->pVfxRes->vfxTex[pVfx->texture]->header);
    } else {
        XSetTexture(&pG->mpegTexMgr[pVfx->texture - 26]);
    }

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    numVerts = 0;
    nTile = 1.0f / pVfx->numPart;

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];

        if (i != pVfx->footer) { // the loop has asked this already
            pStrip->pos = pPart->pos;

            if (n) {
                v[1] = *(sVec4 *) &pPart->pos;
                f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
                pStrip->scale = pPart->scaleX + f;

                if ((i + 1) % (pVfx->numPart + 1) != pVfx->footer) {
                    VfxVu0StripCalc(pStrip, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, v);
                    rgba = *(u32 *) &pPart->r;
                    pG->pColourList[0] = pG->pColourList[1] = rgba;
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = tile;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = tile;

                    if (n == 1) {
                        pG->pColourList[0] = pG->pColourList[1] = rgbaOld;
                        pG->pEdgeList[0] = 1;
                        pG->pEdgeList[1] = 0;
                    } else {
                        pG->pColourList[0] = pG->pColourList[1] = rgba;
                        pG->pEdgeList[0] = 0;
                        pG->pEdgeList[1] = 0;
                    }

                    pG->pVertexList += 8;
                    pG->pColourList += 2;
                    pG->pUVList += 4;
                    pG->pEdgeList += 2;
                    numVerts += 2;
                } else {
                    VfxVu0StripCalc2(pStrip, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, v);
                    rgba = *(u32 *) &pPart->r;
                    pG->pColourList[0] = pG->pColourList[1] = rgbaOld;
                    pG->pColourList[2] = pG->pColourList[3] = rgba;
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = tile;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = tile;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = tile + nTile;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = tile + nTile;
                    pG->pEdgeList[0] = pG->pEdgeList[1] = pG->pEdgeList[2] = pG->pEdgeList[3] = 0;
                    pG->pVertexList += 16;
                    pG->pColourList += 4;
                    pG->pUVList += 8;
                    pG->pEdgeList += 4;
                    numVerts += 4;
                }
            }
        }

        n++;
        v[0] = *(sVec4 *) &pPart->pos;
        rgbaOld = *(u32 *) &pPart->r;
        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }

        tile += nTile;
    }

    if (numVerts) {
        XVertexPointer(pG->pSTARTVertexList, 16);
        XColorPointer((u8 *) pG->pSTARTColourList, 4);
        XTexCoordPointer(pG->pSTARTUVList, 8);
        XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
        XDrawArrays(X_TRIANGLE_STRIP, 0, numVerts);
    }
}

/*
================
VfxRenderer_Blur

Draws the particles of an effect as streaks along their velocity
================
*/
void VfxRenderer_Blur(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx;
    sVfx_BlurParticle *pBlur = (sVfx_BlurParticle *) 0x70000000;
    sVfx_Particle *pPart;
    s32 i, n;
    f32 f;

    pVfx = sofar->pVfx;
    i = pVfx->header;
    VfxRenderer_State(pVfx->flags);

    if (pVfx->texture < 26) {
        XSetTexture(&pG->pVfxRes->vfxTex[pVfx->texture]->header);
    } else {
        XSetTexture(&pG->mpegTexMgr[pVfx->texture - 26]);
    }

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    n = 0;

    while (i != pVfx->footer) {
        pPart = &pVfx->pParticles[i];
        pBlur->pos = pPart->pos;

        if (pVfx->attachTypeStart & 0x400) {
            Vec3_MulMat(&pBlur->pos, &pBlur->pos, &pG->v3CameraMat);
        }

        if (pVfx->attachTypeStart & 0x1000) {
            Vec3_MulMat(&pBlur->pos, &pBlur->pos, &pVfx->emitRotate);
        }

        if (pVfx->attachTypeStart & 0x200) {
            Vec3_Add(&pBlur->pos, &pBlur->pos, &pVfx->pos);
        }

        pBlur->vel = pPart->vel;

        if (pVfx->attachTypeStart & 0x1000) {
            Vec3_MulMat(&pBlur->vel, &pBlur->vel, &pVfx->emitRotate);
        }

        f = (VfxVu0_random() - 1.0f) * pVfx->partScaleFlicker;
        pBlur->scale = pPart->scaleX + f;
        VfxVu0Blur(pBlur, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos);
        pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                = pPart->r + (pPart->g << 8) + (pPart->b << 16) + (pPart->a << 24);
        pG->pUVList[0] = 0.0f;
        pG->pUVList[1] = 0.0f;
        pG->pUVList[2] = 1.0f;
        pG->pUVList[3] = 0.0f;
        pG->pUVList[4] = 0.0f;
        pG->pUVList[5] = 1.0f;
        pG->pUVList[6] = 1.0f;
        pG->pUVList[7] = 1.0f;
        *(u32 *) pG->pEdgeList = 1;
        pG->pVertexList += 16;
        pG->pColourList += 4;
        pG->pUVList += 8;
        pG->pEdgeList += 4;
        n++;
        i++;

        if (i == pVfx->numPart + 1) {
            i = 0;
        }
    }

    if (n) {
        XVertexPointer(pG->pSTARTVertexList, 16);
        XColorPointer((u8 *) pG->pSTARTColourList, 4);
        XTexCoordPointer(pG->pSTARTUVList, 8);
        XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
        XDrawArrays(X_TRIANGLE_STRIP, 0, n * 4);
    }
}

sVfx_LensType gLensType[12] = {
    { 0.5f, 10, 20, 0.0f, 0.0f, 0.4f },
            { 0.2f, 9, 44, 0.0f, 0.0f, 0.5f },
            { 0.1f, 10, 35, 0.0f, 0.0f, 0.8f },
            { 0.2f, 10, 22, 0.8f, 0.0f, 0.0f },
            { 0.25f, 10, 8, 0.0f, 1.5f, 0.0f },
            { 0.25f, 10, 5, 0.6f, 1.4f, 0.0f },
            { 0.3f, 9, 50, 0.5f, 0.3f, 0.0f },
            { 0.15f, 9, 100, 0.5f, 0.1f, 0.0f },
            { 0.15f, 10, 30, 0.5f, 0.1f, 0.5f },
            { 0.15f, 10, 8, 0.8f, 0.8f, 0.8f },
            { 0.12f, 9, 30, 0.0f, 0.0f, 0.8f },
            { 0.4f, 9, 200, 0.3f, 0.3f, 0.0f }
};

/*
================
VfxLensFlare

Draws the sun of the level for a player: its glare, twelve reflections on the line through the middle of the screen, and a flash of the whole screen
when the camera looks straight at it. Nothing of this when it is behind something: VfxGetSunObscure reads the depth of the picture at the place that
is noted here
================
*/
void VfxLensFlare(sVec3 pos, s32 pl)
{
    sVfxClass *pG = &gVfxVar;
    sCamera *pCamera = gCameraVar.pCamera;
    f32 x, y, r, x2, y2, f, z, offX;
    s32 b;
    s32 i; // our name
    sVec3 pos2;

    pos2 = pCamera->pos;
    offX = -(f32) gSplitVar.screen[pl].centreX;
    z = VfxVu0dist(&pos, &pos2);
    Vec3_Sub(&pos, &pos, &pCamera->pos);
    Vec3_MulMat(&pos, &pos, &pG->v3CameraInvMat);

    if (pos.z > 1.0f) {
        x = pos.x * pG->vu0CameraDValX / pos.z;
        y = -(pos.y * pG->vu0CameraDValY / pos.z);
        x2 = fabs(x);
        y2 = fabs(y);
        r = x2 < y2 ? y2 + x2 * 0.5f : x2 + y2 * 0.5f;
        f = r * r;
        f = 50.0f - f * 0.0005f;
        pG->sunPos[pl].x = x2 = x + (pG->scrWidth >> 1);
        y2 = y + (pG->scrHeight >> 1);

        if (XGetInteger(X_INTEGER_HIGHRES)) {
            pG->sunPos[pl].y = y2;
        } else {
            pG->sunPos[pl].y = y2 * 0.5f;
        }

        pG->sunPos[pl].x -= offX;

        if (z < pG->sunZed[pl] && f > -100.0f) {
            VfxScreenSprite(pG->pVfxRes->vfxTex[11], x2 - 150.0f, y2 - 150.0f, 300.0f, 300.0f, 1.0f, VFX_STATE_ADDITIVE, 0x707070);

            if (f > 0.0f) {
                if (f > 60.0f) {
                    f = 60.0f;
                }

                for (i = 0; i < 12; i++) {
                    x2 -= x * gLensType[i].step;
                    y2 -= y * gLensType[i].step;
                    b = (s32) (f * gLensType[i].red);
                    b += (s32) (f * gLensType[i].green) << 8;
                    b += (s32) (f * gLensType[i].blue) << 16;
                    VfxScreenSprite(pG->pVfxRes->vfxTex[gLensType[i].tex], x2 - (gLensType[i].scale >> 1),
                            y2 - (gLensType[i].scale >> 1), gLensType[i].scale, gLensType[i].scale, 1.0f, VFX_STATE_ADDITIVE, b);
                }
            }

            f = 90.0f - r * r * 0.003f;

            if (f > 0.0f) {
                b = (s32) f;
                VfxScreenSprite(pG->pVfxRes->vfxTex[6], 0.0f, 0.0f, pG->scrWidth, pG->scrHeight, 1.0f, VFX_STATE_ADDITIVE, b + (b << 8) + (b << 16));
            }

            pG->sunObscured[pl] = 0;
        } else {
            // BUG: always the first player's, not pl's
            pG->sunObscured[0] = 1;
        }
    } else {
        pG->sunPos[pl].x = 650.0f;
        pG->sunPos[pl].y = 650.0f;
    }
}

/*
================
VfxDistortion

Adds a square of w by h to the buffer of the effects, which shows the picture of the screen from places beside its own. Nothing calls it
================
*/
void VfxDistortion(sVec3 distPos, s32 w, s32 h)
{
    sVfxClass *pG = &gVfxVar;
    sRdrCamera *pCamera = gRdr.pCamera;
    f32 x, y, u1, v1, u2, v2, f;
    u8 *pBuff;
    sVec4 pos[4];

    Vec3_Sub(&distPos, &distPos, &pCamera->pos);
    Vec3_MulMat(&distPos, &distPos, &pCamera->invMat);

    if (distPos.z > 1.0f) {
        x = distPos.x * pCamera->dValX / distPos.z;
        y = distPos.y * pCamera->dValY / distPos.z;
        f = pCamera->dValX / pCamera->dValY;
        u1 = (x + (pG->scrWidth >> 1)) / 1024.0f;
        v1 = 1.0f - (y + (pG->scrHeight >> 1)) / 256.0f;
        u2 = u1 + w / 1024.0f;
        v2 = v1 - h / 256.0f;

        pBuff = pG->pBuffCurr;
        pos[0].x = x * 0.01f;
        pos[0].y = y * f * 0.01f;
        pos[1].x = (x + w) * 0.01f;
        pos[1].y = y * f * 0.01f;
        pos[2].x = x * 0.01f;
        pos[2].y = (y + h) * f * 0.01f;
        pos[3].x = (x + w) * 0.01f;
        pos[3].y = (y + h) * f * 0.01f;
        f = pCamera->dValX * 0.01f;
        pos[0].z = pos[1].z = pos[2].z = pos[3].z = f;

        if (pG->pTextureCurr != &pG->screen) {
            ((sVfx_TextureChange *) pBuff)->pTexture = pG->pTextureCurr = &pG->screen;
            ((sVfx_TextureChange *) pBuff)->flags = 8;
            ((sVfx_TextureChange *) pBuff)->type = 0;
            pBuff += sizeof(sVfx_TextureChange);
        }

        VfxVu0FullAppMatAdd4(pos, &pG->vu0CameraMat, &pG->vu0CameraPos);

        ((sVfx_Poly4 *) pBuff)->pos1 = *(sVec3 *) &pos[0];
        ((sVfx_Poly4 *) pBuff)->pos2 = *(sVec3 *) &pos[1];
        ((sVfx_Poly4 *) pBuff)->pos3 = *(sVec3 *) &pos[2];
        ((sVfx_Poly4 *) pBuff)->pos4 = *(sVec3 *) &pos[3];
        ((sVfx_Poly4 *) pBuff)->type = 4;
        ((sVfx_Poly4 *) pBuff)->r1 = 160;
        ((sVfx_Poly4 *) pBuff)->g1 = 160;
        ((sVfx_Poly4 *) pBuff)->b1 = 160;
        ((sVfx_Poly4 *) pBuff)->r2 = 160;
        ((sVfx_Poly4 *) pBuff)->g2 = 160;
        ((sVfx_Poly4 *) pBuff)->b2 = 160;
        ((sVfx_Poly4 *) pBuff)->r3 = 160;
        ((sVfx_Poly4 *) pBuff)->g3 = 160;
        ((sVfx_Poly4 *) pBuff)->b3 = 160;
        ((sVfx_Poly4 *) pBuff)->r4 = 160;
        ((sVfx_Poly4 *) pBuff)->g4 = 160;
        ((sVfx_Poly4 *) pBuff)->b4 = 160;
        // BUG: the vertical coordinates go to u, over the horizontal ones, and v is never set
        ((sVfx_Poly4 *) pBuff)->u[0] = u1 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[0] = v1 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[1] = u2 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[1] = v1 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[2] = u1 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[2] = v2 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[3] = u2 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->u[3] = v2 - 0.002 + (VfxVu0_random() - 1.0f) * 0.004f;
        ((sVfx_Poly4 *) pBuff)->zOffset = 0.0f;
        pG->pBuffCurr = pBuff + sizeof(sVfx_Poly4);
    }
}

/*
================
VfxScreenSprite

Draws a texture on the screen, w wide and h high at x and y, in one of the ways of VfxRenderer_State
================
*/
void VfxScreenSprite(sSTX *tex, f32 x, f32 y, f32 w, f32 h, f32 z, s32 style, u32 rgb)
{
    sXSprite *pSpr = (sXSprite *) 0x70000000;
    u32 u, v;

    u = 1 << ((tex->header.tex0_1 >> 26) & 0xF);
    v = 1 << ((tex->header.tex0_1 >> 30) & 0xF);
    *(u32 *) &pSpr->r = rgb;

    pSpr->pos[0].x = x;
    pSpr->pos[0].y = y;
    pSpr->pos[0].z = z;
    pSpr->texture[0].x = 0.0f;
    pSpr->texture[0].y = 0.0f;

    pSpr->pos[1].x = x + w;
    pSpr->pos[1].y = y;
    pSpr->pos[1].z = z;
    pSpr->texture[1].x = u;
    pSpr->texture[1].y = 0.0f;

    pSpr->pos[2].x = x + w;
    pSpr->pos[2].y = y + h;
    pSpr->pos[2].z = z;
    pSpr->texture[2].x = u;
    pSpr->texture[2].y = v;

    pSpr->pos[3].x = x;
    pSpr->pos[3].y = y + h;
    pSpr->pos[3].z = z;
    pSpr->texture[3].x = 0.0f;
    pSpr->texture[3].y = v;

    XDisable(X_LIGHTING);
    XSetTexture(&tex->header);
    VfxRenderer_State(style);
    XSprite(pSpr);
    XSetTexture(NULL);
}

/*
================
VfxSplatToVu1

Does nothing
================
*/
void VfxSplatToVu1(void)
{
}

/*
================
VfxAddNewScaled

Starts an effect like VfxAddNew, with all its sizes multiplied by scale
================
*/
sVfx_Object *VfxAddNewScaled(u16 attachTypeStart, void *pAttachmentStart, u16 attachTypeEnd, void *pAttachmentEnd, sVec3 *start, sVec3 *end, s8 *name,
    f32 scale)
    {
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx; // our name

    pG->changeScale = scale;
    pVfx = VfxAddNew(attachTypeStart, pAttachmentStart, attachTypeEnd, pAttachmentEnd, start, end, name);
    pG->changeScale = 1.0f;

    return pVfx;
}

/*
================
VfxAddNew

Starts an effect: looks its definition up by its name, takes memory for it and its particles, and fills it from the definition, whose sizes are in
its own units. Returns NULL without memory or definition. The two ends hang on pAttachmentStart and pAttachmentEnd, or stay at start and end. The
lower six bits of the types say what these are, see VfxAttachThisPos. The others: 0x40 the effect turns with it, 0x80 it moves from its start to its
end while it lives, 0x100 it lives until it is taken away, 0x200 the particles move with it, 0x400 they turn with the camera and 0x1000 with what it
hangs on when they are drawn, 0x800 it flies by itself with posEnd as its velocity
================
*/
sVfx_Object *VfxAddNew(u16 attachTypeStart, void *pAttachmentStart, u16 attachTypeEnd, void *pAttachmentEnd, sVec3 *start, sVec3 *end, s8 *name)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Object *pVfx = NULL;
    sVfx_Particle *pPart = NULL;
    sVfx_ObjectDef *pVfxDef = pG->pVfxList;
    f32 sc;

    while (pVfxDef->name[0]) {
        if (!strcmp(pVfxDef->name, (char *) name)) {
            break;
        }

        pVfxDef++;
    }

    if (!pVfxDef->name[0]) {
        printf("Can't find %s", name);
        return NULL;
    }

    // a hit on a shield goes from green to red as the shield of the bike wanes
    if (!strcmp("Shield hit", (char *) name)) {
        s32 r;
        s32 g;

        if (((sCycle *) pAttachmentStart)->shield == 0.0f) {
            g = 0;
        } else {
            g = ((sCycle *) pAttachmentStart)->shield * 255.0f / ((sCycle *) pAttachmentStart)->shieldMax;
        }

        if (g < 0) {
            g = 0;
        } else if (g > 255) {
            g = 255;
        }

        r = 255 - g;
        pVfxDef->rgbRamps[4] = r + (g << 8);
        r = r * 3 / 5;
        g = g * 3 / 5;
        pVfxDef->rgbRamps[3] = r + (g << 8);
        r = r * 3 / 5;
        g = g * 3 / 5;
        pVfxDef->rgbRamps[2] = r + (g << 8);
        r = r * 3 / 5;
        g = g * 3 / 5;
        pVfxDef->rgbRamps[1] = r + (g << 8);
        pVfxDef->rgbRamps[0] = 0;
    }

    if (MemBlockAllocLo((void **) &pVfx, sizeof(sVfx_Object))) {
        if (!MemBlockAllocLo((void **) &pPart, (pVfxDef->numPart + 1) * sizeof(sVfx_Particle))) {
            MemBlockFree((void **) &pVfx);
            pVfx = NULL;
            return NULL;
        }
    } else {
        return NULL;
    }

    sc = pVfxDef->overAllScale * 0.0009428f;
    sc *= pG->changeScale;
    sprintf(pVfx->name, pVfxDef->name);
    pVfx->numPart = pVfxDef->numPart;
    pVfx->numCreateInit = pVfxDef->numCreateInit;
    pVfx->numCreateRate = pVfxDef->numCreateRate;
    pVfx->texture = pVfxDef->texture;
    pVfx->zOffset = pVfxDef->zOffset * 0.01f;
    pVfx->flags = pVfxDef->flags & 0x1FF;
    pVfx->posEnd = pVfxDef->posEnd;
    pVfx->attachTypeStart = attachTypeStart;
    pVfx->attachTypeEnd = attachTypeEnd;
    pVfx->pAttachmentStart = pAttachmentStart;
    pVfx->pAttachmentEnd = pAttachmentEnd;
    pVfx->partLifeInit = pVfxDef->partLifeInit;
    pVfx->partLifeRand = pVfxDef->partLifeRand;
    pVfx->partPosInit.x = pVfxDef->partPosInit.x * sc;
    pVfx->partPosInit.y = pVfxDef->partPosInit.y * sc;
    pVfx->partPosInit.z = pVfxDef->partPosInit.z * sc;
    pVfx->partPosRand.x = pVfxDef->partPosRand.x * sc + 1e-39f;
    pVfx->partPosRand.y = pVfxDef->partPosRand.y * sc + 1e-39f;
    pVfx->partPosRand.z = pVfxDef->partPosRand.z * sc + 1e-39f;
    pVfx->partPosPull = pVfxDef->partPosPull;
    pVfx->partVelDamp = pVfxDef->partVelDamp;
    pVfx->partVelInit.x = pVfxDef->partVelInit.x * sc;
    pVfx->partVelInit.y = pVfxDef->partVelInit.y * sc;
    pVfx->partVelInit.z = pVfxDef->partVelInit.z * sc;
    pVfx->partVelRand.x = pVfxDef->partVelRand.x * sc + 1e-39f;
    pVfx->partVelRand.y = pVfxDef->partVelRand.y * sc + 1e-39f;
    pVfx->partVelRand.z = pVfxDef->partVelRand.z * sc + 1e-39f;
    pVfx->partVelDelta.x = pVfxDef->partVelDelta.x * sc;
    pVfx->partVelDelta.y = pVfxDef->partVelDelta.y * sc;
    pVfx->partVelDelta.z = pVfxDef->partVelDelta.z * sc;
    pVfx->partAngleInit = (s32) (pVfxDef->partAngleInit * 11.375f) & 0xFFF;
    pVfx->partAngleRand = (s32) (pVfxDef->partAngleRand * 11.375f) & 0xFFF;

    if (!pVfx->partAngleRand) {
        pVfx->partAngleRand = 1;
    }

    pVfx->partAngleDeltaInit = (s32) (pVfxDef->partAngleDeltaInit * 11.375f) & 0xFFF;
    pVfx->partAngleDeltaRand = (s32) (pVfxDef->partAngleDeltaRand * 11.375f) & 0xFFF;

    if (!pVfx->partAngleDeltaRand) {
        pVfx->partAngleDeltaRand = 1;
    }

    pVfx->partScaleInitX = pVfxDef->partScaleInitX * sc;
    pVfx->partScaleInitY = pVfxDef->partScaleInitY * sc;
    pVfx->partScaleRand = pVfxDef->partScaleRand * sc + 1e-39f;
    pVfx->partScaleDelta = pVfxDef->partScaleDelta * sc;
    pVfx->partScaleFlicker = pVfxDef->partScaleFlicker * sc;
    *(u32 *) pVfx->rgbRamps[0] = pVfxDef->rgbRamps[0];
    *(u32 *) pVfx->rgbRamps[1] = pVfxDef->rgbRamps[1];
    *(u32 *) pVfx->rgbRamps[2] = pVfxDef->rgbRamps[2];
    *(u32 *) pVfx->rgbRamps[3] = pVfxDef->rgbRamps[3];
    *(u32 *) pVfx->rgbRamps[4] = pVfxDef->rgbRamps[4];
    pVfx->dontMove = 0;
    pVfx->pNode = NULL;
    pVfx->cullFactor = pVfxDef->cullFactor;

    switch (pVfxDef->Creator) {
    case 0:
        pVfx->Creator = VfxCreator_Lightning;
        break;
    case 1:
        pVfx->Creator = VfxCreator_Particle;
        break;
    case 2:
        pVfx->Creator = VfxCreator_Fog;
        break;
    case 3:
        pVfx->Creator = VfxCreator_PartDome;
        break;
    case 5:
        pVfx->Creator = VfxCreator_GunFlare;
        break;
    default:
        pVfx->Creator = NULL;
        break;
    }

    switch (pVfxDef->Handler) {
    case 0:
        pVfx->Handler = VfxHandler_Lightning;
        break;
    case 1:
        pVfx->Handler = VfxHandler_Particle;
        break;
    case 2:
        pVfx->Handler = VfxHandler_Passive;
        break;
    case 3:
        pVfx->Handler = VfxHandler_IonStream;
        break;
    default:
        pVfx->Handler = NULL;
        break;
    }

    switch (pVfxDef->Renderer) {
    case 0:
        pVfx->Renderer = VfxRenderer_Billboard;
        break;
    case 1:
        pVfx->Renderer = VfxRenderer_Lightning;
        break;
    case 2:
        pVfx->Renderer = VfxRenderer_Blur;
        break;
    case 3:
        pVfx->Renderer = VfxRenderer_Distort;
        break;
    case 4:
        pVfx->Renderer = VfxRenderer_VelocityBill;
        break;
    case 5:
        pVfx->Renderer = VfxRenderer_SidewaysSmudge;
        break;
    case 6:
        pVfx->Renderer = VfxRenderer_LightningTile;
        break;
    }

    switch (pVfxDef->Special) {
    case 1:
        pVfx->Special = VfxSpecial_LeechCone;
        break;
    case 2:
        pVfx->Special = VfxSpecial_LeechSuck;
        break;
    default:
        pVfx->Special = NULL;
        break;
    }

    pVfx->radius = 0.0f;
    pVfx->pParticles = pPart;
    Mat33_SetIdentity(&pVfx->emitRotate);

    if (start) {
        pVfx->posStart = *start;
    }

    if (end) {
        pVfx->posEnd = *end;
    }

    pVfx->pos = pVfx->posStart;

    if (pVfx->numCreateInit > pVfx->numPart) {
        pVfx->numCreateInit = pVfx->numPart;
    }

    if (attachTypeStart & 0x100) {
        // lives until it is taken away
        pVfx->lifeSpanInit = pVfx->lifeSpan = 5000000.0f;
    } else {
        pVfx->lifeSpanInit = pVfx->lifeSpan = pVfxDef->lifeSpanInit;
    }

    pVfx->footer = pVfx->counter = pVfx->header = 0;

    // to the end of the list
    pVfx->Next = NULL;
    pVfx->Prev = pG->vfxFooter;

    if (pG->vfxFooter) {
        pG->vfxFooter->Next = pVfx;
    }

    if (!pG->vfxHeader) {
        pG->vfxHeader = pVfx;
    }

    pG->vfxFooter = pVfx;

    return pVfx;
}

/*
================
StoreTextureVIF1

Copies a rectangle of the GS's memory to main memory, through VIF1: like Sony's sceGsExecStoreImage, but for a picture that is 640 pixels wide.
start_addr counts in blocks of 64 words, x and y are the corner in the picture. Waits until everything has arrived
================
*/
void StoreTextureVIF1(u_long128 *base_addr, short start_addr, short pixel_mode, short x, short y, short width, short height)
{
    static u_int enable_path3[4] = { SCE_VIF1_SET_MSKPATH3(0, 0), SCE_VIF1_SET_NOP(0), SCE_VIF1_SET_NOP(0), SCE_VIF1_SET_NOP(0) };
    int texture_qwc;
    sceVif1Packet vif1_pkt;
    u_long128 settup_base[10];
    u_long prev_imr;

    if (pixel_mode == SCE_GS_PSMCT32 || pixel_mode == SCE_GS_PSMZ32) {
        texture_qwc = width * height * 32 >> 7;
    } else if (pixel_mode == SCE_GS_PSMCT24 || pixel_mode == SCE_GS_PSMZ24) {
        texture_qwc = width * height * 24 >> 7;
    } else if (pixel_mode == SCE_GS_PSMCT16) {
        texture_qwc = width * height * 16 >> 7;
    } else if (pixel_mode == SCE_GS_PSMT8) {
        texture_qwc = width * height * 8 >> 7;
    } else {
        texture_qwc = width * height * 4 >> 7;
    }

    sceVif1PkInit(&vif1_pkt, settup_base);
    sceVif1PkReset(&vif1_pkt);

    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_NOP(0));
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_MSKPATH3(0x8000, 0));    // closes the third way to the GS
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_FLUSHA(0));
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_DIRECT(6, 0));           // six quadwords for the GS

    sceVif1PkAddGsData(&vif1_pkt, SCE_GIF_SET_TAG(5, 1, 0, 0, 0, 1));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GIF_PACKED_AD);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_BITBLTBUF(start_addr, 640 / 64, pixel_mode, 0, 1, SCE_GS_PSMZ32));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_BITBLTBUF);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXPOS(x, y, 0, 0, 0));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXPOS);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXREG(width, height));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXREG);
    sceVif1PkAddGsData(&vif1_pkt, 0);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_FINISH);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXDIR(1));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXDIR);
    sceVif1PkTerminate(&vif1_pkt);

    prev_imr = sceGsPutIMR(sceGsGetIMR() | 0x200);    // no interrupt for the FINISH
    *GS_CSR = 2;    // FINISH: 1 clears it
    FlushCache(WRITEBACK_DCACHE);
    *D1_QWC = 7;
    *D1_MADR = (u_int) vif1_pkt.pBase & 0xFFFFFFF;
    *D1_CHCR = 0x101;

    while (*D1_CHCR & 0x100);
    while (!(*GS_CSR & 2));

    // now the other way: VIF1 takes the picture from the GS
    *VIF1_STAT = 0x800000;    // FDR
    *GS_BUSDIR = 1;
    FlushCache(WRITEBACK_DCACHE);
    *D1_QWC = texture_qwc;
    *D1_MADR = (u_int) base_addr & 0xFFFFFFF;
    *D1_CHCR = 0x100;

    while (*D1_CHCR & 0x100);
    *VIF1_STAT = 0;
    *GS_BUSDIR = 0;
    sceGsPutIMR(prev_imr);
    *GS_CSR = 2;

    // opens the third way again
    *VIF1_FIFO = *(u_long128 *) enable_path3;
}

/*
================
VfxGetSunObscure

Reads how far away the picture is where VfxLensFlare has put the sun of a player, for its next frame. When the sun has left the screen and was
hidden, it stays so
================
*/
void VfxGetSunObscure(s32 pl)
{
    sVfxClass *pG = &gVfxVar;
    f32 x, y, x2, y2;

    x = gSplitVar.screen[pl].x;
    y = gSplitVar.screen[pl].y;
    x2 = x + gSplitVar.screen[pl].w;
    y2 = y + gSplitVar.screen[pl].h * 2.0f;

    if (pG->sunPos[pl].x < x2 && pG->sunPos[pl].x > x && pG->sunPos[pl].y < y2 && pG->sunPos[pl].y > y) {
        StoreTextureVIF1((u_long128 *) zStore, 0x1400, SCE_GS_PSMZ32, pG->sunPos[pl].x, pG->sunPos[pl].y, 16, 16);
        pG->sunZed[pl] = 2147483648.0f / zStore[0][0];
    } else if (pG->sunObscured[pl]) {
        pG->sunZed[pl] = 0.01f;
    }
}

float zzz[10] = { 7.5f, 1.0f, 0.001f, 0.005f, 0.0f, 6.0f, 0.0001f, 0.2f, 0.3f, 0.066f };

/*
================
VfxHeadLights

Draws the light of each bike's headlight for one player: two spots at the lamp, as bright as the lamp points at the camera, and near the camera a beam
of sprites along the direction of the bike
================
*/
void VfxHeadLights(void)
{
    sVfxClass *pG = &gVfxVar; // our name
    f32 f, sc, s, c2;
    sVec3 v, v2;
    sMat33 mat;
    s32 i, c, n, l, dist;
    sCycle *pCycle;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory

    VfxRenderer_State(VFX_STATE_ADDITIVE);

    for (i = 0; i < 12; i++) {
        pCycle = gCycleVar.pCycles[i];

        if (pCycle) {
            // not the player's own bike when the camera is in its cockpit, unless it looks back
            if (!(i == pG->playerScreen && gCameraVar.pCamera->mode == CAMERA_MODE_CHASE_COCKPIT && !gCameraVar.camera[pCycle->cameraindex].bLookBack)
                    && !CycleIsDyingOrDead(pCycle)) {
                if (gCycleVar.pCycles[i] && gCycleVar.pCycles[i]->headlightOn) {
                    XDepthOffset(9000000.0f);
                    SkeletonUpdateNode(pCycle->pSkeleton, pCycle->pHeadlightNode, pG->curTime);
                    mat = gCycleVar.pCycles[i]->renderMat;
                    v = pCycle->pHeadlightNode->pos;
                    f = 1.0f - Vec3_Dot((sVec3 *) &mat.Zx, (sVec3 *) &pG->vu0CameraMat.Zx);
                    s = (f - 1.0f) * 2.0f;

                    if (s < 0.0f) {
                        s = 0.0f;
                    }

                    c = s * 40.0f;
                    XSetTexture(&pG->pVfxRes->vfxTex[17]->header);
                    VfxStripBegin();
                    pSpr->pos = *(sVec3 *) &mat.Xx;
                    Vec3_Scale(&pSpr->pos, -zzz[9]);
                    Vec3_Add(&pSpr->pos, &v, &pSpr->pos);
                    pSpr->scaleX = zzz[7] + f * zzz[8];
                    pSpr->scaleY = zzz[7] + f * zzz[8];
                    pSpr->sinAngle = VfxSin(0);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = c + (c << 8) + (c << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);

                    pSpr->pos = *(sVec3 *) &mat.Xx;
                    Vec3_Scale(&pSpr->pos, zzz[9]);
                    Vec3_Add(&pSpr->pos, &v, &pSpr->pos);
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = c + (c << 8) + (c << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);
                    VfxStripEnd(8);

                    dist = (s32) VfxVu0dist(&v, (sVec3 *) &pG->vu0CameraPos) * XGetFloat(X_FLOAT_FOV_Z_SCALE) - 8.0f;

                    if (dist < 32) {
                        dist = MAX(dist, 0);
                        dist = 32 - dist;

                        if (pCycle->type == CYCLE_TYPE_AI || !gCameraVar.camera[pCycle->cameraindex].bLookBack) {
                            XSetTexture(&pG->pVfxRes->vfxTex[0]->header);
                            VfxStripBegin();
                            c2 = zzz[0] + f * zzz[1];
                            sc = zzz[2];
                            s = zzz[3];
                            mat.Yx *= zzz[4];
                            mat.Yy *= zzz[4];
                            mat.Yz *= zzz[4];
                            n = 0;

                            for (l = 0; l < dist; l++) {
                                c = c2 - l * 0.25f;
                                v2.x = mat.Zx * sc - mat.Yx * sc;
                                v2.y = mat.Zy * sc - mat.Yy * sc;
                                v2.z = mat.Zz * sc - mat.Yz * sc;

                                if (c > 2) {
                                    pSpr->pos = v;
                                    pSpr->scaleX = sc * zzz[5];
                                    pSpr->scaleY = sc * zzz[5];
                                    pSpr->sinAngle = VfxSin(c << 4);
                                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(c << 4);
                                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                                            = c + (c << 8) + (c << 16);
                                    pG->pUVList[0] = 0.0f;
                                    pG->pUVList[1] = 0.0f;
                                    pG->pUVList[2] = 1.0f;
                                    pG->pUVList[3] = 0.0f;
                                    pG->pUVList[4] = 0.0f;
                                    pG->pUVList[5] = 1.0f;
                                    pG->pUVList[6] = 1.0f;
                                    pG->pUVList[7] = 1.0f;
                                    *(u32 *) pG->pEdgeList = 1;
                                    VfxStripNext(4);
                                    n += 4;
                                }

                                Vec3_Add(&v, &v, &v2);
                                sc += s;
                                s += zzz[6];
                            }

                            VfxStripEnd(n);
                        }
                    }
                }
            }
        }
    }
}

/*
================
VfxBrakeLights

Draws the light at the back of each bike for one player: a dim one while the headlight is on, and one on each side that glows while the air brake of
that side is open. They are as bright as the back of the bike points at the camera
================
*/
void VfxBrakeLights(void)
{
    sVfxClass *pG = &gVfxVar;
    sVec3 v;
    sMat33 mat;
    s32 i, c, n;
    sCycle *pCycle;
    f32 f;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory

    for (i = 0; i < 12; i++) {
        pCycle = gCycleVar.pCycles[i];

        if (pCycle) {
            if ((pCycle->type == CYCLE_TYPE_AI || !gCameraVar.camera[pCycle->cameraindex].bLookBack)
                    && !(i == pG->playerScreen && gCameraVar.pCamera->mode == CAMERA_MODE_CHASE_COCKPIT) && !CycleIsDyingOrDead(pCycle)) {
                if (gCycleVar.pCycles[i]) {
                    VfxRenderer_State(VFX_STATE_ADDITIVE);
                    SkeletonUpdateNode(pCycle->pSkeleton, pCycle->pBrakeNode, pG->curTime);
                    mat = gCycleVar.pCycles[i]->renderMat;
                    v = pCycle->pBrakeNode->pos;
                    f = Vec3_Dot((sVec3 *) &mat.Zx, (sVec3 *) &pG->vu0CameraMat.Zx);

                    if (f < 0.0f) {
                        f = 0.0f;
                    }

                    c = f * 90.0f;
                    n = 0;
                    XSetTexture(&pG->pVfxRes->vfxTex[0]->header);

                    if (gCycleVar.pCycles[i]->headlightOn) {
                        XDepthOffset(5000000.0f);
                        VfxStripBegin();
                        pSpr->pos = v;
                        pSpr->scaleX = pSpr->scaleY = 0.17f;
                        pSpr->sinAngle = VfxSin(0);
                        pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                        pSpr->sinAngle2neg = -pSpr->sinAngle;
                        VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                        pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                                = c >> 1;
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 0.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 0.0f;
                        pG->pUVList[4] = 0.0f;
                        pG->pUVList[5] = 1.0f;
                        pG->pUVList[6] = 1.0f;
                        pG->pUVList[7] = 1.0f;
                        *(u32 *) pG->pEdgeList = 1;
                        VfxStripNext(4);
                        n += 4;
                    }

                    VfxStripEnd(n);
                    XSetTexture(&pG->pVfxRes->vfxTex[16]->header);
                    VfxStripBegin();
                    n = 0;
                    c -= 20;

                    if (c > 0) {
                        if (pCycle->airBrakeR.nextState == SKELANIM_STATE_OPEN) {
                            pCycle->brakeLightR += 2;

                            if (pCycle->brakeLightR > 16) {
                                pCycle->brakeLightR = 16;
                            }
                        } else {
                            pCycle->brakeLightR--;

                            if (pCycle->brakeLightR < 0) {
                                pCycle->brakeLightR = 0;
                            }
                        }

                        XDepthOffset(1000000.0f);

                        if (pCycle->brakeLightR) {
                            pSpr->pos = *(sVec3 *) &mat.Xx;
                            Vec3_Scale(&pSpr->pos, 0.05f);
                            Vec3_Add(&pSpr->pos, &v, &pSpr->pos);
                            pSpr->scaleX = pSpr->scaleY = 0.15f;
                            pSpr->sinAngle = VfxSin(pCycle->brakeLightR << 6);
                            pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(pCycle->brakeLightR << 6);
                            pSpr->sinAngle2neg = -pSpr->sinAngle;
                            VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                                    = (c * pCycle->brakeLightR) >> 4;
                            pG->pUVList[0] = 0.0f;
                            pG->pUVList[1] = 0.0f;
                            pG->pUVList[2] = 1.0f;
                            pG->pUVList[3] = 0.0f;
                            pG->pUVList[4] = 0.0f;
                            pG->pUVList[5] = 1.0f;
                            pG->pUVList[6] = 1.0f;
                            pG->pUVList[7] = 1.0f;
                            *(u32 *) pG->pEdgeList = 1;
                            VfxStripNext(4);
                            n += 4;
                        }

                        if (pCycle->airBrakeL.nextState == SKELANIM_STATE_OPEN) {
                            pCycle->brakeLightL += 2;

                            if (pCycle->brakeLightL > 16) {
                                pCycle->brakeLightL = 16;
                            }
                        } else {
                            pCycle->brakeLightL--;

                            if (pCycle->brakeLightL < 0) {
                                pCycle->brakeLightL = 0;
                            }
                        }

                        if (pCycle->brakeLightL) {
                            pSpr->pos = *(sVec3 *) &mat.Xx;
                            Vec3_Scale(&pSpr->pos, -0.05f);
                            Vec3_Add(&pSpr->pos, &v, &pSpr->pos);
                            pSpr->scaleX = pSpr->scaleY = 0.15f;
                            pSpr->sinAngle = VfxSin(-pCycle->brakeLightL << 6);
                            pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(-pCycle->brakeLightL << 6);
                            pSpr->sinAngle2neg = -pSpr->sinAngle;
                            VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                                    = (c * pCycle->brakeLightL) >> 4;
                            pG->pUVList[0] = 0.0f;
                            pG->pUVList[1] = 0.0f;
                            pG->pUVList[2] = 1.0f;
                            pG->pUVList[3] = 0.0f;
                            pG->pUVList[4] = 0.0f;
                            pG->pUVList[5] = 1.0f;
                            pG->pUVList[6] = 1.0f;
                            pG->pUVList[7] = 1.0f;
                            *(u32 *) pG->pEdgeList = 1;
                            VfxStripNext(4);
                            n += 4;
                        }
                    }

                    VfxStripEnd(n);
                }
            }
        }
    }
}

/*
================
VfxAddLight

Adds one of the lights of the track. Type 22 is the sun, and those of type 17 pulse, each from another moment on
================
*/
void VfxAddLight(sVfx_LightDef *pLight)
{
    sVfxClass *pG = &gVfxVar;

    if (pLight->type == 22) {
        pG->sun3Dpos = pLight->pos;
        pG->sunOn = 1;
    }

    // BUG: there is room for 1000 lights
    if (pG->numLights < 2000) {
        // BUG: an sVfx_LightDef is eight bytes shorter. What comes too much is set below
        memcpy(&pG->lights[pG->numLights], pLight, sizeof(sVfx_Light));

        if (pG->lights[pG->numLights].type == 17) {
            pG->lights[pG->numLights].pulse = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0xFF;
        } else {
            pG->lights[pG->numLights].pulse = 0;
        }

        pG->lights[pG->numLights].camView[0] = 0;
        pG->lights[pG->numLights].camView[1] = 0;
        pG->lights[pG->numLights].camView[2] = 0;
        pG->lights[pG->numLights].camView[3] = 0;
        pG->numLights++;
    }
}

/*
================
VfxCullLightList

Finds out which lights of the track a player can see, up to fifty in a frame, and goes on where the last frame has stopped. A light that comes into
view, less than 1500 away, starts with 225, and one that isn't there gets 0
================
*/
void VfxCullLightList(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, n, l;
    sVec3 pos;
    f32 dist; // our name

    n = pG->numLights;
    i = pG->numLightNext;

    if (n) {
        if (n > 50) {
            n = 50;
        }

        for (l = 0; l < n; l++) {
            pos = pG->lights[i].pos;

            if (XMDGetVisibility(&pG->lights[i].pos, 10.0f, &pG->v3CameraMat, (sVec3 *) &pG->vu0CameraPos, &dist)
                    && VfxVu0dist(&pos, (sVec3 *) &pG->vu0CameraPos) < 1500.0f) {
                if (pG->lights[i].camView[player] == 0) {
                    pG->lights[i].camView[player] = 225;
                }
            } else {
                pG->lights[i].camView[player] = 0;
            }

            i++;

            if (i == pG->numLights) {
                i = 0;
            }
        }

        pG->numLightNext = i;
    }
}

f32 light = 0.5f;

/*
================
VfxRenderLightList

Draws the glow of each light of the level that VfxCullLightList has found for the player: by the light's type steady, as large as its distance asks,
pulsing, flickering, one after another as a running light, blinking, as a camera's flash or as an explosion. A light that has just come into view or
stands far away is dimmer
================
*/
void VfxRenderLightList(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, t, n, num;
    f32 scale, dist;
    s32 r, g, b, dontRender;
    sVec3 v;
    sVfx_Light *pLight;
    sTexMgr *curTex;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory

    t = pG->lightTicker;
    num = 0;
    curTex = NULL;
    VfxStripBegin();
    VfxRenderer_State(1);

    for (i = 0; i < pG->numLights; i++) {
        if (pG->lights[i].camView[player]) {
            pLight = &pG->lights[i];
            scale = pLight->size;
            r = pLight->r;
            g = pLight->g;
            b = pLight->b;
            dontRender = 0;
            v = pLight->pos;
            dist = VfxVu0dist(&v, (sVec3 *) &pG->vu0CameraPos);
            XDepthOffset(scale * 400000.0f);

            switch (pLight->type) {
            case 0:
                break;
            case 1:
            case 18:
            case 19:
                // as large on the screen from everywhere
                scale *= dist * 0.009f;
                break;
            case 2:
                n = VfxSin(t << 6) * 32.0f;
                r += n;
                g += n;
                b += n;
                break;
            case 3:
                if (!pG->paused) {
                    if (!((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 127)) {
                        pLight->pulse = 256;
                    }

                    n = pLight->pulse;

                    if (n) {
                        r += n - 256;
                        g += n - 256;
                        b += n - 256;
                        pLight->pulse = n - 32;
                    } else {
                        dontRender = 1;
                    }
                }

                break;
            case 4:
                n = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 31) - 16;
                r += n;
                g += n;
                b += n;
                break;
            case 6:
                if (!((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 15)) {
                    dontRender = 1;
                }

                break;
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
                // one of eight after another
                if (((pG->lightTicker >> 3) & 7) != pLight->type - 7) {
                    dontRender = 1;
                }

                break;
            case 15:
                n = (pG->lightTicker << 1) & 127;

                if (n > 100) {
                    n = 100 - (n - 100) * 4;
                }

                r = (r * n) >> 7;
                g = (g * n) >> 7;
                b = (b * n) >> 7;
                break;
            case 16:
            case 17:
                if ((pG->lightTicker & 63) > 20) {
                    dontRender = 1;
                }

                break;
            }

            if (r < 0) {
                r = 0;
            } else if (r > 255) {
                r = 255;
            }

            if (g < 0) {
                g = 0;
            } else if (g > 255) {
                g = 255;
            }

            if (b < 0) {
                b = 0;
            } else if (b > 255) {
                b = 255;
            }

            // fades in after it has come into view
            if (pLight->camView[player] > 1) {
                pLight->camView[player] -= 32;
            }

            if (!dontRender && (r || g || b)) {
                n = ((s32) dist >> 1) - 500;
                n = MAX(n, 0);
                n += pLight->camView[player];
                r -= n;
                g -= n;
                b -= n;

                if (r < 0) {
                    r = 0;
                } else if (r > 255) {
                    r = 255;
                }

                if (g < 0) {
                    g = 0;
                } else if (g > 255) {
                    g = 255;
                }

                if (b < 0) {
                    b = 0;
                } else if (b > 255) {
                    b = 255;
                }

                switch (pLight->type) {
                case 0:
                case 1:
                case 2:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 17:
                    if ((sTexMgr *) pG->pVfxRes->vfxTex[22] != curTex || num > 400) {
                        VfxStripEnd(num);
                        num = 0;
                        VfxStripBegin();
                        XSetTexture((sTexMgr *) pG->pVfxRes->vfxTex[22]);
                        curTex = (sTexMgr *) pG->pVfxRes->vfxTex[22];
                    }

                    pSpr->pos = pLight->pos;
                    pSpr->scaleX = pSpr->scaleY = scale;
                    pSpr->sinAngle = VfxSin(0);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    num += 4;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = r + (g << 8) + (b << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);

                    // and a small white one in its middle
                    r = (r + g + b) >> 3;
                    pSpr->pos = pLight->pos;
                    pSpr->scaleX = pSpr->scaleY = scale * light;
                    pSpr->sinAngle = VfxSin(0);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    num += 4;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = r + (r << 8) + (r << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);
                    break;
                case 3:
                    if (pG->camFlashesOn) {
                        if ((sTexMgr *) pG->pVfxRes->vfxTex[20] != curTex || num > 400) {
                            VfxStripEnd(num);
                            num = 0;
                            VfxStripBegin();
                            XSetTexture((sTexMgr *) pG->pVfxRes->vfxTex[20]);
                            curTex = (sTexMgr *) pG->pVfxRes->vfxTex[20];
                        }

                        pSpr->pos = pLight->pos;
                        pSpr->scaleX = pSpr->scaleY = scale * 0.4f + pLight->pulse * 0.05f;
                        pSpr->sinAngle = VfxSin(0);
                        pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                        pSpr->sinAngle2neg = -pSpr->sinAngle;
                        num += 4;
                        VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                        pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                                = r + (g << 8) + (b << 16);
                        pG->pUVList[0] = 0.0f;
                        pG->pUVList[1] = 0.0f;
                        pG->pUVList[2] = 1.0f;
                        pG->pUVList[3] = 0.0f;
                        pG->pUVList[4] = 0.0f;
                        pG->pUVList[5] = 1.0f;
                        pG->pUVList[6] = 1.0f;
                        pG->pUVList[7] = 1.0f;
                        *(u32 *) pG->pEdgeList = 1;
                        VfxStripNext(4);
                    }

                    break;
                case 18:
                case 20:
                    if ((sTexMgr *) pG->pVfxRes->vfxTex[7] != curTex || num > 400) {
                        VfxStripEnd(num);
                        num = 0;
                        VfxStripBegin();
                        XSetTexture((sTexMgr *) pG->pVfxRes->vfxTex[7]);
                        curTex = (sTexMgr *) pG->pVfxRes->vfxTex[7];
                    }

                    n = (s32) ((VfxVu0_random() - 1.0f) * 32767.0f);    // nothing reads it
                    pSpr->pos = pLight->pos;
                    pSpr->scaleX = pSpr->scaleY = scale + (pLight->pulse >> 4);
                    pSpr->sinAngle = VfxSin(0);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    num += 4;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = r + (g << 8) + (b << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);
                    break;
                case 19:
                case 21:
                    if ((sTexMgr *) pG->pVfxRes->vfxTex[8] != curTex || num > 400) {
                        VfxStripEnd(num);
                        num = 0;
                        VfxStripBegin();
                        XSetTexture((sTexMgr *) pG->pVfxRes->vfxTex[8]);
                        curTex = (sTexMgr *) pG->pVfxRes->vfxTex[8];
                    }

                    n = (s32) ((VfxVu0_random() - 1.0f) * 32767.0f);    // nothing reads it
                    pSpr->pos = pLight->pos;
                    pSpr->scaleX = pSpr->scaleY = scale + (pLight->pulse >> 4);
                    pSpr->sinAngle = VfxSin(0);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(0);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    num += 4;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3]
                            = r + (g << 8) + (b << 16);
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);
                    break;
                }
            }
        }
    }

    VfxStripEnd(num);

    if (!pG->paused) {
        pG->lightTicker++;
    }
}

/*
================
VfxRainInit

Sets up the rain for both players: no drops yet, spray all around, and the sizes and speeds. On level 8 it doesn't rain at first
================
*/
void VfxRainInit(void)
{
    sVfxClass *pG = &gVfxVar; // our name
    sVfx_Rain *pR;
    s32 i, r;

    for (r = 0; r < 2; r++) {
        pR = &pG->rain[r];

        for (i = 0; i < 80; i++) {
            pR->rainPart[i].life = 0;
        }

        pR->oldCamPos[0] = pR->oldCamPos[1] = pG->vu0CameraPos;

        for (i = 0; i < 32; i++) {
            pR->camRainPart[i].life = 0;
        }

        if (gGameVar.level == 8) {
            pR->raining = 0;
        } else {
            pR->raining = 64;
        }

        pR->camVelocity = 0.0f;
        pR->params.zRand = 16.0f;
        pR->params.speedScaler = 10.0f;
        pR->params.mistCube = 18.0f;
        pR->params.mistCube2 = 9.0f;
        pR->params.zOffset = 4.0f;
        pR->params.rainSpeed = 0.4f;
        pR->params.rainLife = 8;
        pR->params.rainLength = 2;
        pR->params.rainAlpha = 80;
        pR->params.scale = 0.01f;
        pR->params.scaleOffset = 0.85f;
        pR->params.camBlobSize = 10.0f;
        pR->params.camBlobSizeRand = 50.0f;
        pR->params.camAlpha = 50.0f;
        pR->params.camAlphaRand = 50.0f;
        pR->params.camLife = 10.0f;
        pR->params.camLifeRand = 85.0f;
        pR->params.camShade = 70.0f;
        pR->params.camShadeRand = 65.0f;

        for (i = 0; i < 64; i++) {
            pR->mistPart[i].pos.x = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].pos.y = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].pos.z = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0xFFF;
            pR->mistPart[i].turn = (((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0x7F) - 64;
            pR->mistPart[i].scale = (VfxVu0_random() - 1.0f) * 1.5f + 1.5f;
        }
    }
}

/*
================
VfxRainRender

Draws the rain around a player's camera: up to 80 drops as streaks along their way relative to the camera, and a cloud of 64 pictures of spray
around it as squares that distort what is behind them. If the picture is interlaced the cloud is drawn as faint light, too, and only then it moves
================
*/
void VfxRainRender(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Rain *pR = &pG->rain[player];
    s32 i, n, c;
    f32 f, offX;
    sVec3 v, v2, v3, v4;
    sVec4 distPos;
    f32 tu1, tv1, tu2, tv2;
    sVfx_BlurParticle *pBlur = (sVfx_BlurParticle *) 0x70000000; // our name, in the scratchpad memory
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory
    sVfx_Distort *pDist = (sVfx_Distort *) 0x70000000; // our name, in the scratchpad memory

    Vec3_Sub(&v3, (sVec3 *) &pG->vu0CameraPos, (sVec3 *) &pR->oldCamPos[player]);
    v.x = v.y = v.z = 0.0f;
    pR->camVelocity = VfxVu0dist(&v3, &v);
    v4.x = v3.x * pR->params.speedScaler;
    v4.y = v3.y * pR->params.speedScaler;
    v4.z = v3.z * pR->params.speedScaler;

    if (pR->raining) {
        n = pR->raining >> 2;

        for (i = 0; i < 80; i++) {
            if (!pR->rainPart[i].life) {
                n--;

                if (!n) {
                    break;
                }

                pR->rainPart[i].shade = (((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 63) + 40;
                v.z = (VfxVu0_random() - 1.0f) * pR->params.zRand + pR->params.zOffset;
                v.x = (-320.0f + (VfxVu0_random() - 1.0f) * 640.0f) * v.z / pG->vu0CameraDValX;
                v.y = v.z * 200.0f / pG->vu0CameraDValY;
                f = v.y / pR->params.rainSpeed * 2.0f;
                pR->rainPart[i].life = f;
                pR->rainPart[i].scale = pR->params.scaleOffset;
                pR->rainPart[i].pos = v;
            }
        }

        if (!pG->paused) {
            pR->oldCamPos[player] = pG->vu0CameraPos;
        }

        XSetTexture(&pG->pVfxRes->vfxTex[18]->header);
        VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
        n = 0;
        VfxStripBegin();

        for (i = 0; i < 80; i++) {
            if (pR->rainPart[i].life) {
                v2.x = (VfxVu0_random() - 1.0f) * -0.2f;
                v2.y = -pR->params.rainSpeed;
                v2.z = (VfxVu0_random() - 1.0f) * -0.2f;

                if (!pG->paused) {
                    pR->rainPart[i].life--;
                    pR->rainPart[i].pos.x += v2.x;
                    pR->rainPart[i].pos.y += v2.y;
                    pR->rainPart[i].pos.z += v2.z;
                }

                Vec3_MulMat(&v, &pR->rainPart[i].pos, &pG->v3CameraMat);
                Vec3_Add(&pBlur->pos, &v, (sVec3 *) &pG->vu0CameraPos);
                v.x = v4.x - v2.x * 8.0f;
                v.y = v4.y - v2.y * 8.0f;
                v.z = v4.z - v2.z * 8.0f;
                pBlur->vel = v;
                pBlur->scale = pR->rainPart[i].scale;
                n += 4;
                VfxVu0Blur(pBlur, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos);
                c = pR->raining + 16;

                if (c > 50) {
                    c = 50;
                }

                c = pR->rainPart[i].shade + (pR->rainPart[i].shade << 8) + (pR->rainPart[i].shade << 16) + (c << 24);
                pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = c;
                pG->pUVList[0] = 0.0f;
                pG->pUVList[1] = 0.0f;
                pG->pUVList[2] = 1.0f;
                pG->pUVList[3] = 0.0f;
                pG->pUVList[4] = 0.0f;
                pG->pUVList[5] = 1.0f;
                pG->pUVList[6] = 1.0f;
                pG->pUVList[7] = 1.0f;
                *(u32 *) pG->pEdgeList = 1;
                pG->pVertexList += 16;
                pG->pColourList += 4;
                pG->pUVList += 8;
                pG->pEdgeList += 4;
            }
        }

        VfxStripEnd(n);
        XSetTexture(&pG->pVfxRes->vfxTex[4]->header);
        VfxRenderer_State(VFX_STATE_ADDITIVE);
        VfxRenderer_State(VFX_STATE_DEPTH_TEST_OFF);
        v3.x *= 0.2f;
        v3.y *= 0.2f;
        v3.z *= 0.2f;

        if (!XGetInteger(X_INTEGER_HIGHRES)) {
            n = 0;
            VfxStripBegin();

            for (i = 0; i < 64; i++) {
                if (!pG->paused) {
                    pR->mistPart[i].pos.x += (VfxVu0_random() - 1.0f) * 0.3f;
                    pR->mistPart[i].pos.y -= 0.3f;
                    pR->mistPart[i].pos.z += (VfxVu0_random() - 1.0f) * 0.3f;
                    pR->mistPart[i].angle = (pR->mistPart[i].angle + pR->mistPart[i].turn) & 0xFFF;
                    Vec3_Sub(&pR->mistPart[i].pos, &pR->mistPart[i].pos, &v3);
                }

                if (pR->mistPart[i].pos.x < -pR->params.mistCube2) {
                    pR->mistPart[i].pos.x += pR->params.mistCube;
                }

                if (pR->mistPart[i].pos.x > pR->params.mistCube2) {
                    pR->mistPart[i].pos.x -= pR->params.mistCube;
                }

                if (pR->mistPart[i].pos.y < -pR->params.mistCube2) {
                    pR->mistPart[i].pos.y += pR->params.mistCube;
                }

                if (pR->mistPart[i].pos.y > pR->params.mistCube2) {
                    pR->mistPart[i].pos.y -= pR->params.mistCube;
                }

                if (pR->mistPart[i].pos.z < -pR->params.mistCube2) {
                    pR->mistPart[i].pos.z += pR->params.mistCube;
                }

                if (pR->mistPart[i].pos.z > pR->params.mistCube2) {
                    pR->mistPart[i].pos.z -= pR->params.mistCube;
                }

                if (Vec3_Dot(&pR->mistPart[i].pos, (sVec3 *) &pG->vu0CameraMat.Zx) > 0.5f) {
                    Vec3_Add(&pSpr->pos, &pR->mistPart[i].pos, (sVec3 *) &pG->vu0CameraPos);
                    pSpr->scaleX = pSpr->scaleY = pR->mistPart[i].scale;
                    pSpr->sinAngle = VfxSin(pR->mistPart[i].angle);
                    pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(pR->mistPart[i].angle);
                    pSpr->sinAngle2neg = -pSpr->sinAngle;
                    VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                    c = pR->raining >> 2;

                    if (c > 8) {
                        c = 8;
                    }

                    c = c + (c << 8) + (c << 16);
                    pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = c;
                    pG->pUVList[0] = 0.0f;
                    pG->pUVList[1] = 0.0f;
                    pG->pUVList[2] = 1.0f;
                    pG->pUVList[3] = 0.0f;
                    pG->pUVList[4] = 0.0f;
                    pG->pUVList[5] = 1.0f;
                    pG->pUVList[6] = 1.0f;
                    pG->pUVList[7] = 1.0f;
                    *(u32 *) pG->pEdgeList = 1;
                    VfxStripNext(4);
                    n += 4;
                }
            }

            VfxStripEnd(n);
        }

        VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
        XSetTexture(&pG->screen.header);
        offX = gSplitVar.screen[pG->playerScreen].centreX / 1024.0f;
        VfxStripBegin();
        n = 0;
        c = pR->raining * 2;

        if (c > 48) {
            c = 48;
        }

        c <<= 24;

        for (i = 0; i < 64; i++) {
            if (Vec3_Dot(&pR->mistPart[i].pos, (sVec3 *) &pG->vu0CameraMat.Zx) > 0.2f) {
                Vec3_Add(&pDist->pos, &pR->mistPart[i].pos, (sVec3 *) &pG->vu0CameraPos);
                pDist->scaleX = pDist->scaleY = 1.0f;
                n += 4;
                VfxVu0DistortBill(pDist, (sVec4 *) pG->pVertexList, &pG->vu0CameraPos, &distPos);
                tu1 = distPos.z;
                tv1 = distPos.w;
                tu2 = tu1 + distPos.x;
                tv2 = tv1 + distPos.y;
                pG->pUVList[0] = tu1 + offX;
                pG->pUVList[1] = tv2;
                pG->pUVList[2] = tu2 + offX;
                pG->pUVList[3] = tv2;
                pG->pUVList[4] = tu1 + offX;
                pG->pUVList[5] = tv1;
                pG->pUVList[6] = tu2 + offX;
                pG->pUVList[7] = tv1;
                pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = pG->screenColourWeight + c;
                *(u32 *) pG->pEdgeList = 1;
                VfxStripNext(4);
            }
        }

        VfxStripEnd(n);
    }

    VfxRenderer_State(VFX_STATE_DEPTH_TEST_ON);
}

f32 tweakRain[2] = { 0.5f, 0.5f };

/*
================
VfxCameraRainRender

Draws the drops on the glass of a player's camera, 24 at most. Now and then they slip down and, the faster the camera moves, away from the middle of
the screen. Each shows the picture behind it upside down, and if the picture is interlaced also a texture of a drop
================
*/
void VfxCameraRainRender(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Rain *pR = &pG->rain[player];
    s32 i, n, num;
    f32 x, y, w, h, x2, y2, w2, h2;
    sVec3 v;
    f32 f, offX, texCoordMul;
    u32 rgba[4];
    sXSprite *pSpr = (sXSprite *) 0x70000000; // our name, in the scratchpad memory

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        tweakRain[0] = 0.2f;
        tweakRain[1] = 0.2f;
    } else {
        tweakRain[0] = 0.5f;
        tweakRain[1] = 0.5f;
    }

    offX = -(f32) gSplitVar.screen[player].centreX;
    texCoordMul = 0.5f;

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        texCoordMul = 1.0f;
    }

    v.x = v.z = 0.0f;
    v.y = 5.0f;
    Vec3_MulMat(&v, &v, &pG->v3CameraMat);

    f = pR->camVelocity * 0.175 + 1.0;

    if (f > 2.0f) {
        f = 2.0f;
    }

    for (i = 0; i < 24; i++) {
        num = pG->rain[player].raining;

        if (num > 24) {
            num = 24;
        }

        if (i < num) {
            if (pR->camRainPart[i].life == 0 || pR->camRainPart[i].pos.x < -0.0f || pR->camRainPart[i].pos.x > 640.0f
                    || pR->camRainPart[i].pos.y < -0.0f || pR->camRainPart[i].pos.y > 512.0f) {
                pR->camRainPart[i].life = pR->params.camLife + (VfxVu0_random() - 1.0f) * pR->params.camLifeRand;
                pR->camRainPart[i].pos.x = (VfxVu0_random() - 1.0f) * 640.0f;
                pR->camRainPart[i].pos.y = (VfxVu0_random() - 1.0f) * 512.0f;
                pR->camRainPart[i].alpha = (s16) (pR->params.camAlpha + (VfxVu0_random() - 1.0f) * pR->params.camAlphaRand);
                pR->camRainPart[i].scale = pR->params.camBlobSize + (VfxVu0_random() - 1.0f) * pR->params.camBlobSizeRand;
                pR->camRainPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 3;
                pR->camRainPart[i].shade = pR->params.camShade + (VfxVu0_random() - 1.0f) * pR->params.camShadeRand;
            }
        }

        if (pR->camRainPart[i].life) {
            if (!pG->paused) {
                pR->camRainPart[i].life--;

                if (!((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 7)) {
                    pR->camRainPart[i].pos.x += (VfxVu0_random() - 1.0f) * 32.0f - 16.0f;
                    pR->camRainPart[i].pos.y += (VfxVu0_random() - 1.0f) * 32.0f - 16.0f;
                    pR->camRainPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 3;
                }

                if (!((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 3)) {
                    pR->camRainPart[i].pos.x = (pR->camRainPart[i].pos.x - 320.0f) * f + 320.0f;
                    pR->camRainPart[i].pos.y = (pR->camRainPart[i].pos.y - 256.0f) * f + 256.0f;
                    pR->camRainPart[i].pos.x += v.x;
                    pR->camRainPart[i].pos.y += v.y;
                    pR->camRainPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 3;
                }
            }

            n = pR->camRainPart[i].shade;
            x = pR->camRainPart[i].pos.x;
            y = pR->camRainPart[i].pos.y;
            w = h = pR->camRainPart[i].scale;

            switch (pR->camRainPart[i].angle) {
            case 0:
                h = -h;
                break;
            case 1:
                break;
            case 2:
                x += w;
                w = -w;
                h = -h;
                break;
            case 3:
                x += w;
                y += h;
                w = -w;
                break;
            }

            x2 = x + w * 0.5f;
            y2 = y + h * 0.5f;
            w2 = w * tweakRain[0];
            h2 = h * tweakRain[1];

            if (y2 - h2 > 0.0f && y2 + h2 < 511.0f && y2 + h2 > 0.0f && y2 - h2 < 511.0f) {
                rgba[0] = rgba[1] = rgba[3] = 0x848484;
                rgba[2] = 0xA0848484;

                pSpr->pos[0].x = x2 + offX;
                pSpr->pos[0].y = y2 + h2;
                pSpr->pos[0].z = 1.0f;
                pSpr->texture[0].x = x2;
                pSpr->texture[0].y = (y2 - h2) * texCoordMul;

                pSpr->pos[1].x = x2 + offX + w2;
                pSpr->pos[1].y = y2;
                pSpr->pos[1].z = 1.0f;
                pSpr->texture[1].x = x2 + w2;
                pSpr->texture[1].y = y2 * texCoordMul;

                pSpr->pos[2].x = x2 + offX;
                pSpr->pos[2].y = y2;
                pSpr->pos[2].z = 1.0f;
                pSpr->texture[2].x = x2;
                pSpr->texture[2].y = y2 * texCoordMul;

                pSpr->pos[3].x = x2 + offX - w2;
                pSpr->pos[3].y = y2;
                pSpr->pos[3].z = 1.0f;
                pSpr->texture[3].x = x2 - w2;
                pSpr->texture[3].y = y2 * texCoordMul;

                VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
                XSetTexture(&pG->screen.header);
                XSprite2(pSpr, rgba);

                rgba[0] = 0xA0848484;
                rgba[1] = rgba[2] = rgba[3] = 0x848484;

                pSpr->pos[0].x = x2 + offX;
                pSpr->pos[0].y = y2;
                pSpr->pos[0].z = 1.0f;
                pSpr->texture[0].x = x2;
                pSpr->texture[0].y = y2 * texCoordMul;

                pSpr->pos[1].x = x2 + offX + w2;
                pSpr->pos[1].y = y2;
                pSpr->pos[1].z = 1.0f;
                pSpr->texture[1].x = x2 + w2;
                pSpr->texture[1].y = y2 * texCoordMul;

                pSpr->pos[2].x = x2 + offX;
                pSpr->pos[2].y = y2 - h2;
                pSpr->pos[2].z = 1.0f;
                pSpr->texture[2].x = x2;
                pSpr->texture[2].y = (y2 + h2) * texCoordMul;

                pSpr->pos[3].x = x2 + offX - w2;
                pSpr->pos[3].y = y2;
                pSpr->pos[3].z = 1.0f;
                pSpr->texture[3].x = x2 - w2;
                pSpr->texture[3].y = y2 * texCoordMul;

                XSprite2(pSpr, rgba);
            }

            if (!XGetInteger(X_INTEGER_HIGHRES)) {
                VfxScreenSprite(pG->pVfxRes->vfxTex[19], x, y, w, h, 1.0f, VFX_STATE_ALPHACHANNEL,
                        (pR->camRainPart[i].alpha << 24) | n | (n << 8) | (n << 16));
            }
        }
    }
}

sVfxFadeTweak tweak = { 0.9f, 12.0f, -0.15f, 1.0f };

/*
================
VfxFadeScreen

Covers the whole screen with black for the fade that VfxFadeSetOff has started: with type 5 the picture comes out of the black, with type 6 it goes
into it. After a fade with bit 0x100 the screen stays black
================
*/
void VfxFadeScreen(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 z = 0.01f;
    sXSprite *pSpr = (sXSprite *) 0x70000000; // our name, in the scratchpad memory

    XScissor(0, 0, 640, 512);
    XDrawOffset(0, 0);
    VfxRenderer_State(VFX_STATE_DEPTH_TEST_OFF);

    if (pG->fadeOn) {
        XEnable(X_DITHER);

        switch (pG->fadeType & 0xFF) {
        case 1:
        case 2:
        case 3:
        case 4:
            break;
        case 5:
            pSpr->pos[0].x = 0.0f;
            pSpr->pos[0].y = 0.0f;
            pSpr->pos[0].z = z;
            pSpr->texture[0].x = 0.0f;
            pSpr->texture[0].y = 0.0f;

            pSpr->pos[1].x = 640.0f;
            pSpr->pos[1].y = 0.0f;
            pSpr->pos[1].z = z;
            pSpr->texture[1].x = 1.0f;
            pSpr->texture[1].y = 0.0f;

            pSpr->pos[2].x = 640.0f;
            pSpr->pos[2].y = 512.0f;
            pSpr->pos[2].z = z;
            pSpr->texture[2].x = 1.0f;
            pSpr->texture[2].y = 1.0f;

            pSpr->pos[3].x = 0.0f;
            pSpr->pos[3].y = 512.0f;
            pSpr->pos[3].z = z;
            pSpr->texture[3].x = 0.0f;
            pSpr->texture[3].y = 1.0f;

            *(u32 *) &pSpr->r = (u32) (pG->fadeOn * 2.0f) << 24;
            VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
            XSetTexture(&pG->pVfxRes->vfxTex[6]->header);
            XSprite(pSpr);
            break;
        case 6:
            pSpr->pos[0].x = 0.0f;
            pSpr->pos[0].y = 0.0f;
            pSpr->pos[0].z = z;
            pSpr->texture[0].x = 0.0f;
            pSpr->texture[0].y = 0.0f;

            pSpr->pos[1].x = 640.0f;
            pSpr->pos[1].y = 0.0f;
            pSpr->pos[1].z = z;
            pSpr->texture[1].x = 1.0f;
            pSpr->texture[1].y = 0.0f;

            pSpr->pos[2].x = 640.0f;
            pSpr->pos[2].y = 512.0f;
            pSpr->pos[2].z = z;
            pSpr->texture[2].x = 1.0f;
            pSpr->texture[2].y = 1.0f;

            pSpr->pos[3].x = 0.0f;
            pSpr->pos[3].y = 512.0f;
            pSpr->pos[3].z = z;
            pSpr->texture[3].x = 0.0f;
            pSpr->texture[3].y = 1.0f;

            *(u32 *) &pSpr->r = (u32) (128.0f - pG->fadeOn * 2.0f) << 24;
            VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
            XSetTexture(&pG->pVfxRes->vfxTex[6]->header);
            XSprite(pSpr);
            break;
        case 7:
        case 8:
        case 9:
            break;
        }

        pG->fadeOn--;
    } else if (pG->fadeType & 0x100) {
        pSpr->pos[0].x = 0.0f;
        pSpr->pos[0].y = 0.0f;
        pSpr->pos[0].z = z;
        pSpr->texture[0].x = 0.0f;
        pSpr->texture[0].y = 0.0f;

        pSpr->pos[1].x = 640.0f;
        pSpr->pos[1].y = 0.0f;
        pSpr->pos[1].z = z;
        pSpr->texture[1].x = 1.0f;
        pSpr->texture[1].y = 0.0f;

        pSpr->pos[2].x = 640.0f;
        pSpr->pos[2].y = 512.0f;
        pSpr->pos[2].z = z;
        pSpr->texture[2].x = 1.0f;
        pSpr->texture[2].y = 1.0f;

        pSpr->pos[3].x = 0.0f;
        pSpr->pos[3].y = 512.0f;
        pSpr->pos[3].z = z;
        pSpr->texture[3].x = 0.0f;
        pSpr->texture[3].y = 1.0f;

        *(u32 *) &pSpr->r = 0x80000000;
        VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
        XSetTexture(&pG->pVfxRes->vfxTex[6]->header);
        XSprite(pSpr);
    }

    XDisable(X_DITHER);
    SplitSetScreen(pG->playerScreen);
    VfxRenderer_State(VFX_STATE_DEPTH_TEST_ON);
}

/*
================
VfxFadeSetOff

Starts a fade of the whole screen: fadeOn is the number of frames it takes, and the types 6, 8 and 9 have a flag more
================
*/
void VfxFadeSetOff(s32 type)
{
    sVfxClass *pG = &gVfxVar;

    pG->fadeType = type;

    switch (type) {
    case 1:
        pG->fadeOn = 72;
        break;
    case 2:
        pG->fadeOn = 24;
        break;
    case 3:
        pG->fadeOn = 24;
        break;
    case 4:
        pG->fadeOn = 33;
        break;
    case 5:
        pG->fadeOn = 64;
        break;
    case 6:
        pG->fadeType |= 0x100;
        pG->fadeOn = 64;
        break;
    case 7:
        pG->fadeOn = 64;
        break;
    case 8:
        pG->fadeType |= 0x100;
        pG->fadeOn = 99;
        break;
    case 9:
        pG->fadeType |= 0x100;
        pG->fadeOn = 90;
        break;
    }
}

/*
================
VfxKillCycle

Lets a bike burst: VfxDoKillCycle does it over the next 290 frames. The wreck flies up a little at random, and forward, the bike of a player always
by the same amount and one of the computer's with its own speed
================
*/
void VfxKillCycle(sCycle *pCycle)
{
    sVfxClass *pG = &gVfxVar;
    s32 i;
    sVec3 velInit;

    pG->boomCycle[pCycle->cycleNum].count = 290;
    i = pCycle->cycleNum;
    pG->boomVel[i].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
    pG->boomVel[i].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.03f;
    pG->boomVel[i].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;

    if (pCycle->type != CYCLE_TYPE_AI) {
        velInit.x = pCycle->control.matrix.Zx * 0.2f;
        velInit.y = pCycle->control.matrix.Zy * 0.2f;
        velInit.z = pCycle->control.matrix.Zz * 0.2f;
    } else {
        velInit.x = pCycle->control.direction.x * pCycle->control.speed * (100.0f / pG->vfxFrameRate);
        velInit.y = pCycle->control.direction.y * pCycle->control.speed * (100.0f / pG->vfxFrameRate);
        velInit.z = pCycle->control.direction.z * pCycle->control.speed * (100.0f / pG->vfxFrameRate);
    }

    Vec3_Add(&pG->boomVel[i], &pG->boomVel[i], &velInit);
}

/*
================
VfxDoKillCycle

Lets the destroyed bikes burst, once a frame. count runs down from the 290 that VfxKillCycle has set: at 290 all effects of the bike go, it explodes,
and ten parts of its skeleton fly off, two more at 288. From then on the wreck and the parts turn, fall and bounce off the track, and below 220 one
part after another burns away
================
*/
void VfxDoKillCycle(void)
{
    sVfxClass *pG = &gVfxVar; // our name
    sSkeletonNode *pNode;
    s32 i, n, k;
    sCycleBits *pBoom;
    sP2Ray ray;
    sVec3 vec;
    sP2Poly *pPoly;
    sCycle *pCycle;
    sVec3 velInit;

    for (i = 0; i < 12; i++) {
        pBoom = &pG->boomCycle[i];

        if (pBoom->count) {
            pCycle = gCycleVar.pCycles[i];
            velInit = pG->boomVel[i];

            if (pBoom->count == 290) {
                if (pCycle->VfxIonL1) {
                    VfxDelete(pCycle->VfxIonL1);
                    pCycle->VfxIonL1 = NULL;
                }

                if (pCycle->VfxIonL2) {
                    VfxDelete(pCycle->VfxIonL2);
                    pCycle->VfxIonL2 = NULL;
                }

                if (pCycle->VfxIonR1) {
                    VfxDelete(pCycle->VfxIonR1);
                    pCycle->VfxIonR1 = NULL;
                }

                if (pCycle->VfxIonR2) {
                    VfxDelete(pCycle->VfxIonR2);
                    pCycle->VfxIonR2 = NULL;
                }

                if (pCycle->pVfxWeather) {
                    VfxDelete(pCycle->pVfxWeather);
                    pCycle->pVfxWeather = NULL;
                }

                if (pCycle->pVfxTurboL) {
                    VfxDelete(pCycle->pVfxTurboL);
                    pCycle->pVfxTurboL = NULL;
                }

                if (pCycle->pVfxTurboR) {
                    VfxDelete(pCycle->pVfxTurboR);
                    pCycle->pVfxTurboR = NULL;
                }

                if (pCycle->VfxShieldCharge) {
                    VfxDelete(pCycle->VfxShieldCharge);
                    pCycle->VfxShieldCharge = NULL;
                }

                if (pCycle->VfxAmmoCharge) {
                    VfxDelete(pCycle->VfxAmmoCharge);
                    pCycle->VfxAmmoCharge = NULL;
                }

                if (pCycle->VfxIonL3) {
                    VfxDelete(pCycle->VfxIonL3);
                    pCycle->VfxIonL3 = NULL;
                }

                if (pCycle->VfxIonR3) {
                    VfxDelete(pCycle->VfxIonR3);
                    pCycle->VfxIonR3 = NULL;
                }

                VfxAddNew(0x241, gCycleVar.pCycles[i], 0, NULL, NULL, NULL, "Bike explosion");
                VfxAddNew(0x241, gCycleVar.pCycles[i], 0, NULL, NULL, NULL, "Explosion bits");
                VfxAddNew(0x41, gCycleVar.pCycles[i], 0, NULL, NULL, NULL, "Bike explosion smoke");
                VfxAddNew(0x41, gCycleVar.pCycles[i], 0, NULL, NULL, NULL, "Explosion shockwave");
                VfxAddNew(0x41, gCycleVar.pCycles[i], 0, NULL, NULL, NULL, "Bike explosion flash");

                // only the parts that fly off are drawn now
                gCycleVar.pCycles[i]->pSkeleton->flags |= SKELETON_FLAGS_NO_UPDATE;
                pNode = pCycle->pSkeleton->pSkelNodes;

                for (k = 0; k < gCycleVar.pCycles[i]->pSkeleton->numNodes; k++) {
                    pNode->flags |= SKELETON_FLAGS_NO_RENDER;
                    pNode++;
                }

                pBoom->pNode[0] = SkeletonFindNodeByTag(pCycle->pSkeleton, 22);
                pBoom->pNode[0]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->vel[0].x = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->vel[0].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[0].z = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->rotAmount[0][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[0][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[0][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[0], &pBoom->vel[0], &velInit);

                pBoom->pNode[1] = SkeletonFindNodeByTag(pCycle->pSkeleton, 25);
                pBoom->pNode[1]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->vel[1].x = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->vel[1].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[1].z = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->rotAmount[1][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[1][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[1][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[1], &pBoom->vel[1], &velInit);

                pBoom->pNode[4] = SkeletonFindNodeByTag(pCycle->pSkeleton, 49);
                pBoom->vel[4].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[4].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[4].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[4]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[4][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[4][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[4][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[4], &pBoom->vel[4], &velInit);

                pBoom->pNode[5] = SkeletonFindNodeByTag(pCycle->pSkeleton, 50);
                pBoom->vel[5].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[5].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[5].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[5]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[5][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[5][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[5][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[5], &pBoom->vel[5], &velInit);

                pBoom->pNode[6] = SkeletonFindNodeByTag(pCycle->pSkeleton, 47);
                pBoom->vel[6].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[6].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[6].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[6]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[6][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[6][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[6][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[6], &pBoom->vel[6], &velInit);

                pBoom->pNode[7] = SkeletonFindNodeByTag(pCycle->pSkeleton, 9);
                pBoom->vel[7].x = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->vel[7].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[7].z = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->pNode[7]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[7][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[7][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[7][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[7], &pBoom->vel[7], &velInit);

                pBoom->pNode[8] = SkeletonFindNodeByTag(pCycle->pSkeleton, 15);
                pBoom->vel[8].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[8].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[8].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[8]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[8][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[8][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[8][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[8], &pBoom->vel[8], &velInit);

                pBoom->pNode[9] = SkeletonFindNodeByTag(pCycle->pSkeleton, 16);
                pBoom->vel[9].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[9].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[9].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[9]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[9][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[9][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[9][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[9], &pBoom->vel[9], &velInit);

                pBoom->pNode[10] = SkeletonFindNodeByTag(pCycle->pSkeleton, 12);
                pBoom->vel[10].x = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->vel[10].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[10].z = (VfxVu0_random() - 1.0f) * 0.05f - 0.025f;
                pBoom->pNode[10]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[10][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[10][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[10][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[10], &pBoom->vel[10], &velInit);

                pBoom->pNode[11] = SkeletonFindNodeByTag(pCycle->pSkeleton, 11);
                pBoom->vel[11].x = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->vel[11].y = (VfxVu0_random() - 1.0f) * 0.1f + 0.05f;
                pBoom->vel[11].z = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pBoom->pNode[11]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->rotAmount[11][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[11][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[11][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[11], &pBoom->vel[11], &velInit);
            } else if (pBoom->count == 288) {
                pBoom->pNode[2] = SkeletonFindNodeByTag(pCycle->pSkeleton, 42);
                pBoom->pNode[2]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->vel[2].x = (VfxVu0_random() - 1.0f) * 0.1f - 0.05f;
                pBoom->vel[2].y = 0.15f;
                pBoom->vel[2].z = (VfxVu0_random() - 1.0f) * 0.1f - 0.05f;
                pBoom->rotAmount[2][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[2][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[2][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[2], &pBoom->vel[2], &velInit);

                pBoom->pNode[3] = SkeletonFindNodeByTag(gCycleVar.pCycles[i]->pSkeleton, 24);
                pBoom->pNode[3]->flags &= ~SKELETON_FLAGS_NO_RENDER;
                pBoom->vel[3].x = (VfxVu0_random() - 1.0f) * 0.1f - 0.05f;
                pBoom->vel[3].y = 0.15f;
                pBoom->vel[3].z = (VfxVu0_random() - 1.0f) * 0.1f - 0.05f;
                pBoom->rotAmount[3][0] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[3][1] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                pBoom->rotAmount[3][2] = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 0xFFF) - 2048;
                Vec3_Add(&pBoom->vel[3], &pBoom->vel[3], &velInit);
            } else if (pBoom->count != 320 && pBoom->count != 250 && pBoom->count != 287) {
                if (pBoom->count < 220 && !((s32) ((VfxVu0_random() - 1.0f) * 32767.0f) & 15)) {
                    n = (s32) ((VfxVu0_random() - 1.0f) * 32767.0f) % 12;

                    if (pBoom->pNode[n]) {
                        pBoom->pNode[n]->flags |= SKELETON_FLAGS_NO_RENDER;
                        vec = pBoom->pNode[n]->pos;
                        VfxAddNew(0, NULL, 0, NULL, &vec, NULL, "Bike fragment fire");
                        VfxAddNew(0, NULL, 0, NULL, &vec, NULL, "Bike fragment blinder");
                    }
                }

                if (!pG->paused) {
                    vec = pCycle->pos;
                    Vec3_Add(&pCycle->pos, &pCycle->pos, &pG->boomVel[i]);
                    ray.s = vec;
                    ray.e = pCycle->pos;
                    pPoly = ColX_FoolProofRayCastHandlesOW(&ray, gpOctTree->pNodes);

                    if (pPoly && pPoly->mat != 4) {
                        pCycle->pos = ray.e;
                        ColX_ReflectRayPoly(&pG->boomVel[i], &pPoly->n);
                    }

                    pNode = SkeletonFindNodeByTag(gCycleVar.pCycles[i]->pSkeleton, 2);
                    Mat33_SetRotYXZ(&pNode->mat, pG->boomRot[0], pG->boomRot[1], pG->boomRot[2]);
                    pG->boomRot[0] += 300;
                    pG->boomRot[1] += 123;
                    pG->boomRot[2] -= 100;

                    for (n = 0; n < 12; n++) {
                        if (pBoom->pNode[n]) {
                            pBoom->rot[n][0] += pBoom->rotAmount[n][0];
                            pBoom->rot[n][1] += pBoom->rotAmount[n][1];
                            pBoom->rot[n][2] += pBoom->rotAmount[n][2];
                            Mat33_SetRotYXZ(&pBoom->pNode[n]->mat, pBoom->rot[n][0], pBoom->rot[n][1], pBoom->rot[n][2]);
                            vec = pBoom->pNode[n]->pos;
                            Vec3_Add(&pBoom->pNode[n]->pos, &pBoom->pNode[n]->pos, &pBoom->vel[n]);
                            pBoom->vel[n].y -= 0.005f;
                            ray.s = vec;
                            ray.e = pBoom->pNode[n]->pos;
                            pPoly = ColX_FoolProofRayCastHandlesOW(&ray, gpOctTree->pNodes);

                            if (pPoly && pPoly->mat != 4) {
                                pBoom->pNode[n]->pos = ray.e;
                                Vec3_Scale(&pBoom->vel[n], 0.8f);
                                ColX_ReflectRayPoly(&pBoom->vel[n], &pPoly->n);
                            }
                        }
                    }
                }
            }

            pG->boomCycle[i].count--;
        }
    }
}

/*
================
VfxSnowInit

Sets up the snow for both players: no flakes yet, their sizes and speeds, and spray, which nothing draws
================
*/
void VfxSnowInit(void)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Snow *pR;
    s32 i, r;

    for (r = 0; r < 2; r++) {
        pR = &pG->snow[r];

        for (i = 0; i < 100; i++) {
            pR->snowPart[i].life = 0;
        }

        pR->oldCamPos[0] = pR->oldCamPos[1] = pG->vu0CameraPos;
        pR->snowing = 56;
        pR->snowCount = 0;
        pR->camVelocity = 0.0f;
        pR->params.zRand = 22.0f;
        pR->params.speedScaler = 0.5f;
        pR->params.mistCube = 18.0f;
        pR->params.mistCube2 = 9.0f;
        pR->params.zOffset = 8.5f;
        pR->params.snowSpeed = 0.05f;
        pR->params.snowLife = 8;
        pR->params.snowAlpha = 24;
        pR->params.scaleOffset = 1.0f;
        pR->params.fid1 = 400.0f;
        pR->params.fid2 = 0.5f;
        pR->params.fid3 = 148.0f;

        for (i = 0; i < 100; i++) {
            pR->mistPart[i].pos.x = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].pos.y = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].pos.z = (VfxVu0_random() - 1.0f) * pR->params.mistCube - pR->params.mistCube2;
            pR->mistPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0xFFF;
            pR->mistPart[i].turn = (((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0x3F) - 32;
            pR->mistPart[i].scale = (VfxVu0_random() - 1.0f) + 0.7f;
        }
    }
}

/*
================
VfxSnowRender

Draws the snow that falls around a player's camera. Now and then up to four new flakes take the place of ones that have left the view or lived long
enough; all move on, against the way of the camera, and are drawn as squares
================
*/
void VfxSnowRender(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Snow *pR = &pG->snow[player];
    s32 i, n, c;
    f32 f, fid;
    sVec3 v, v2, v3;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory

    Vec3_Sub(&v3, (sVec3 *) &pG->vu0CameraPos, (sVec3 *) &pR->oldCamPos[player]);
    v.x = v.y = v.z = 0.0f;
    pR->camVelocity = VfxVu0dist(&v3, &v);
    v3.x *= pR->params.speedScaler;
    v3.y *= pR->params.speedScaler;
    v3.z *= pR->params.speedScaler;

    if (pR->snowing) {
        pR->snowCount += pR->snowing;

        if (pR->snowCount >= 64) {
            pR->snowCount = 0;
            n = 4;
        } else {
            n = 0;
        }

        for (i = 0; i < 100; i++) {
            if (pR->snowPart[i].pos.z < 4.0f || pR->snowPart[i].pos.z > 24.0f
                    || fabsf(pR->snowPart[i].pos.x * pG->vu0CameraDValX / pR->snowPart[i].pos.z) > 320.0f
                    || fabsf(pR->snowPart[i].pos.y * pG->vu0CameraDValY / pR->snowPart[i].pos.z) > 148.0f || !pR->snowPart[i].life) {
                if (n == 0) {
                    break;
                }

                n--;

                pR->snowPart[i].shade = pR->params.snowAlpha;
                v.z = (VfxVu0_random() - 1.0f) * pR->params.zRand + pR->params.zOffset;
                v.x = (-320.0f + (VfxVu0_random() - 1.0f) * 640.0f) * v.z / pG->vu0CameraDValX;
                fid = pR->camVelocity * pR->params.speedScaler;

                if (fid > pR->params.fid2) {
                    fid = pR->params.fid2;
                }

                fid *= pR->params.fid1 * (VfxVu0_random() - 1.0f);
                v.y = (pR->params.fid3 - fid) * v.z / pG->vu0CameraDValY;
                v.z += pR->camVelocity * pR->params.speedScaler;
                pR->snowPart[i].speed.x = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                pR->snowPart[i].speed.y = -((VfxVu0_random() - 1.0f) * 0.03f + pR->params.snowSpeed);
                pR->snowPart[i].speed.z = (VfxVu0_random() - 1.0f) * 0.08f - 0.04f;
                f = v.y / pR->snowPart[i].speed.y * 2.0f;
                pR->snowPart[i].life = f;
                pR->snowPart[i].scale = pR->params.scaleOffset;
                pR->snowPart[i].angle = ((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 0xFFF;
                pR->snowPart[i].turn = (((s32) ((VfxVu0_random() - 1.0f) * 32767.0f)) & 16) - 8;
                pR->snowPart[i].pos = v;
            }
        }

        pR->oldCamPos[player] = pG->vu0CameraPos;
        XSetTexture(&pG->pVfxRes->vfxTex[3]->header);
        VfxRenderer_State(VFX_STATE_ADDITIVE);
        VfxRenderer_State(VFX_STATE_DEPTH_TEST_OFF);
        n = 0;
        VfxStripBegin();

        for (i = 0; i < 100; i++) {
            if (pR->snowPart[i].life) {
                v2.x = pR->snowPart[i].speed.x + (VfxVu0_random() - 1.0f) * 0.04f - 0.02f;
                v2.y = pR->snowPart[i].speed.y + (VfxVu0_random() - 1.0f) * 0.04f - 0.02f;
                v2.z = pR->snowPart[i].speed.z + (VfxVu0_random() - 1.0f) * 0.04f - 0.02f;
                Vec3_Sub(&v2, &v2, &v3);
                Vec3_MulMat(&v2, &v2, &pG->v3CameraInvMat);

                if (!pG->paused) {
                    pR->snowPart[i].life--;
                    Vec3_Add(&pR->snowPart[i].pos, &pR->snowPart[i].pos, &v2);
                    pR->snowPart[i].angle = (pR->snowPart[i].angle + pR->snowPart[i].turn) & 0xFFF;
                }

                Vec3_MulMat(&v, &pR->snowPart[i].pos, &pG->v3CameraMat);
                Vec3_Add(&pSpr->pos, &v, (sVec3 *) &pG->vu0CameraPos);
                pSpr->type = 1;
                pSpr->scaleX = pSpr->scaleY = pR->snowPart[i].scale;
                pSpr->r = pSpr->g = pSpr->b = pR->snowPart[i].shade;
                pSpr->a = 0;
                pSpr->sinAngle = VfxSin(pR->snowPart[i].angle);
                pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(pR->snowPart[i].angle);
                pSpr->sinAngle2neg = -pSpr->sinAngle;
                n += 4;
                VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
                c = pR->snowPart[i].shade;
                c = c + (c << 8) + (c << 16);
                pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = c;
                pG->pUVList[0] = 0.0f;
                pG->pUVList[1] = 0.0f;
                pG->pUVList[2] = 1.0f;
                pG->pUVList[3] = 0.0f;
                pG->pUVList[4] = 0.0f;
                pG->pUVList[5] = 1.0f;
                pG->pUVList[6] = 1.0f;
                pG->pUVList[7] = 1.0f;
                *(u32 *) pG->pEdgeList = 1;
                VfxStripNext(4);
            }
        }

        VfxStripEnd(n);
    }
}

/*
================
VfxAlterBikeWeather

Turns the rain (levels 4 and 8) and snow (level 7) around each bike against its speed, and makes it as bright as the weather of the player's camera is
strong. That around the bikes of the computer keeps its brightness
================
*/
void VfxAlterBikeWeather(void)
{
    sVfxClass *pG = &gVfxVar;
    sCycle *pCycle;
    s32 i, r;

    for (i = 0; i < 12; i++) {
        pCycle = gCycleVar.pCycles[i];

        if (pCycle && pCycle->pVfxWeather) {
            if (gGameVar.level == 7) {
                pCycle->pVfxWeather->partVelRand.z = -(pCycle->control.milesPerHour * 0.2f) / 350.0f;

                if (pCycle->type != CYCLE_TYPE_AI) {
                    r = pG->snow[i].snowing >> 2;

                    if (r > 8) {
                        r = 8;
                    }

                    *(u32 *) pCycle->pVfxWeather->rgbRamps[3] = r + (r << 8) + (r << 16);
                    *(u32 *) pCycle->pVfxWeather->rgbRamps[2] = r + (r << 8) + (r << 16);
                    *(u32 *) pCycle->pVfxWeather->rgbRamps[1] = r + (r << 8) + (r << 16);
                }
            } else if (gGameVar.level == 4 || gGameVar.level == 8) {
                pCycle->pVfxWeather->partVelRand.z = -(pCycle->control.milesPerHour * 0.3f) / 350.0f;
                pCycle->pVfxWeather->partVelInit.z = -(pCycle->control.milesPerHour * 0.3f) / 350.0f;

                if (pCycle->type != CYCLE_TYPE_AI) {
                    r = pG->rain[i].raining >> 2;

                    if (r > 10) {
                        r = 10;
                    }

                    *(u32 *) pCycle->pVfxWeather->rgbRamps[3] = r + (r << 8) + (r << 16);
                    *(u32 *) pCycle->pVfxWeather->rgbRamps[2] = r + (r << 8) + (r << 16);
                    *(u32 *) pCycle->pVfxWeather->rgbRamps[1] = r + (r << 8) + (r << 16);
                }
            }
        }
    }
}

/*
================
VfxGetBikeCentre

The middle of a bike, which is a little above and behind its place
================
*/
sVec3 VfxGetBikeCentre(sCycle *pCycle)
{
    sVec3 pos;

    pos.x = 0.0f;
    pos.y = 0.5f;
    pos.z = -0.05f;
    Vec3_MulMat(&pos, &pos, &pCycle->mat);
    Vec3_Add(&pos, &pos, &pCycle->pos);

    return pos;
}

/*
================
VfxLockonInit

Lets the frame that shows a player's target begin to close around another bike
================
*/
void VfxLockonInit(s32 player, s32 target)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Lockon *pL = &pG->lockon[player];

    pL->pPlayer = gCycleVar.pCycles[player];
    pL->pTarget = gCycleVar.pCycles[target];
    pL->timeToLock = 1.0f;
    pL->clamped = 1;
}

/*
================
VfxLockonTerm

Takes the frame away
================
*/
void VfxLockonTerm(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Lockon *pL = &pG->lockon[player];

    pL->clamped = 0;
    pL->timeToLock = 0.0f;
}

/*
================
VfxLockonUpdates

A task that runs every 25 milliseconds: counts down the time until a player's frame has closed. After that timeToLock counts the time that it stays
closed
================
*/
void VfxLockonUpdates(void *pData, tTime time)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Lockon *pL;
    s32 i;

    for (i = 0; i < gGameVar.numPlayers; i++) {
        pL = &pG->lockon[i];

        if (pL->clamped == 1) {
            if (pL->timeToLock > 0.0f) {
                pL->timeToLock -= pG->vfxOneOverFrameRate;
            } else {
                pL->timeToLock = 0.5f;
                pL->clamped = 2;
            }
        } else {
            pL->timeToLock += pG->vfxOneOverFrameRate;
        }
    }

    pG->lockOnTask.time = time + 25;
    TaskCachedInsert(&pG->lockOnTask);
}

/*
================
VfxLockonRender

Draws the frame that shows a player's target: while it closes (clamped 1) four corners with trails run from near the camera to the target, closing (2)
the corners blink around it with four lights that circle it, and at the end (3) a glow fades
================
*/
void VfxLockonRender(s32 player)
{
    sVfxClass *pG = &gVfxVar;
    sVfx_Lockon *pL;
    s32 c, n;
    sVec3 pos, cam;
    f32 x, y, f, dx, dy;

    pL = &pG->lockon[player];

    if (pL->clamped == 1) {
        cam = *(sVec3 *) &pG->vu0CameraPos;
        cam.x += pG->vu0CameraMat.Zx * 0.9f;
        cam.y += pG->vu0CameraMat.Zy * 0.9f;
        cam.z += pG->vu0CameraMat.Zz * 0.9f;
        pos = VfxGetBikeCentre(pL->pTarget);
        x = 1.0f - pL->timeToLock;
        Vec3_Sub(&pos, &pos, &cam);
        Vec3_Scale(&pos, x);
        Vec3_Add(&pos, &pos, &cam);
        Vec3_Sub(&pos, &pos, (sVec3 *) &pG->vu0CameraPos);
        Vec3_MulMat(&pos, &pos, &pG->v3CameraInvMat);
        x = pos.x * pG->vu0CameraDValX / pos.z + (pG->scrWidth >> 1);
        y = (pG->scrHeight >> 1) - pos.y * pG->vu0CameraDValY / pos.z;

        for (f = 1.0f; f < 7.0f; f += 1.0f) {
            c = (10.0f - f) * 2.4f;
            dy = f * 47.5f * pL->timeToLock;
            VfxScreenSprite(pG->pVfxRes->vfxTex[24], x - 50.0f - dy, y, dy + 50.0f, -50.0f - dy, 1.0f, VFX_STATE_ADDITIVE, c);
            VfxScreenSprite(pG->pVfxRes->vfxTex[24], x + 50.0f + dy, y, -50.0f - dy, -50.0f - dy, 1.0f, VFX_STATE_ADDITIVE, c);
            VfxScreenSprite(pG->pVfxRes->vfxTex[24], x - 50.0f - dy, y, dy + 50.0f, dy + 50.0f, 1.0f, VFX_STATE_ADDITIVE, c);
            VfxScreenSprite(pG->pVfxRes->vfxTex[24], x + 50.0f + dy, y, -50.0f - dy, dy + 50.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        }
    } else if (pL->clamped == 2) {
        pos = VfxGetBikeCentre(pL->pTarget);
        Vec3_Sub(&pos, &pos, (sVec3 *) &pG->vu0CameraPos);
        Vec3_MulMat(&pos, &pos, &pG->v3CameraInvMat);
        x = pos.x * pG->vu0CameraDValX / pos.z + (pG->scrWidth >> 1);
        y = (pG->scrHeight >> 1) - pos.y * pG->vu0CameraDValY / pos.z;
        c = ((s32) (pL->timeToLock * 80.0f) & 63) + 32;
        VfxScreenSprite(pG->pVfxRes->vfxTex[24], x - 50.0f, y, 50.0f, -50.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        VfxScreenSprite(pG->pVfxRes->vfxTex[24], x + 50.0f, y, -50.0f, -50.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        VfxScreenSprite(pG->pVfxRes->vfxTex[24], x - 50.0f, y, 50.0f, 50.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        VfxScreenSprite(pG->pVfxRes->vfxTex[24], x + 50.0f, y, -50.0f, 50.0f, 1.0f, VFX_STATE_ADDITIVE, c);

        n = pL->timeToLock * 4095.0f;
        dx = VfxSin(n) * 45.0f;
        dy = VfxCos(n) * 45.0f;
        VfxScreenSprite(pG->pVfxRes->vfxTex[22], x + dx - 20.0f, y + dy - 20.0f, 40.0f, 40.0f, 1.0f, VFX_STATE_ADDITIVE, c);

        n += 1024;
        dx = VfxSin(n) * 45.0f;
        dy = VfxCos(n) * 45.0f;
        VfxScreenSprite(pG->pVfxRes->vfxTex[22], x + dx - 20.0f, y + dy - 20.0f, 40.0f, 40.0f, 1.0f, VFX_STATE_ADDITIVE, c);

        n += 1024;
        dx = VfxSin(n) * 45.0f;
        dy = VfxCos(n) * 45.0f;
        VfxScreenSprite(pG->pVfxRes->vfxTex[22], x + dx - 20.0f, y + dy - 20.0f, 40.0f, 40.0f, 1.0f, VFX_STATE_ADDITIVE, c);

        n += 1024;
        dx = VfxSin(n) * 45.0f;
        dy = VfxCos(n) * 45.0f;
        VfxScreenSprite(pG->pVfxRes->vfxTex[22], x + dx - 20.0f, y + dy - 20.0f, 40.0f, 40.0f, 1.0f, VFX_STATE_ADDITIVE, c);

        c = 200 - (s32) (pL->timeToLock * 200.0f);

        if (c > 0) {
            VfxScreenSprite(pG->pVfxRes->vfxTex[22], x - 100.0f, y - 100.0f, 200.0f, 200.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        }

        if (n & 32) {
            VfxScreenSprite(pG->pVfxRes->vfxTex[0], x - 8.0f, y - 8.0f, 16.0f, 16.0f, 1.0f, VFX_STATE_ADDITIVE, 80);
        }
    } else if (pL->clamped == 3) {
        pos = VfxGetBikeCentre(pL->pTarget);
        Vec3_Sub(&pos, &pos, (sVec3 *) &pG->vu0CameraPos);
        Vec3_MulMat(&pos, &pos, &pG->v3CameraInvMat);
        x = pos.x * pG->vu0CameraDValX / pos.z + (pG->scrWidth >> 1);
        y = (pG->scrHeight >> 1) - pos.y * pG->vu0CameraDValY / pos.z;
        c = 200 - (s32) (pL->timeToLock * 450.0f);

        if (c > 0) {
            VfxScreenSprite(pG->pVfxRes->vfxTex[22], x - 100.0f, y - 100.0f, 200.0f, 200.0f, 1.0f, VFX_STATE_ADDITIVE, c);
        }
    }
}

/*
================
VfxScreenFXInit

Starts an effect that covers a player's part of the screen, for so many seconds
================
*/
void VfxScreenFXInit(s32 type, s32 player, f32 time)
{
    sVfxClass *pG = &gVfxVar;

    pG->scrFXType[player] = type;
    pG->scrFXOnInit[player] = pG->scrFXOn[player] = time * pG->vfxFrameRate;
}

f32 screenTex[2] = { 40.0f, 105.0f };

/*
================
VfxScreenFX

Draws what covers a player's part of the screen, from the picture before this one: ripples (scrFXType 1), or a pulse in size that gets weaker (2).
Without either of them that picture lies over the new one, the stronger the faster the bike is, if the picture is interlaced. On level 8 layers of
fog follow
================
*/
void VfxScreenFX(s32 player)
{
    sVfxClass *pG = &gVfxVar; // our name
    sXSprite *pSpr = (sXSprite *) 0x70000000; // our name, in the scratchpad memory
    f32 o, x, y, z = 1.0f, f, val;
    s32 u, v, i;
    u32 c;
    f32 tx, ty, nu, offX, texCoordMul;

    offX = -(f32) gSplitVar.screen[player].centreX;
    texCoordMul = 0.5f;

    if (XGetInteger(X_INTEGER_HIGHRES)) {
        texCoordMul = 1.0f;
    }

    XEnable(X_DITHER);
    XDepthMask(0);

    if (pG->scrFXOn[player]) {
        val = (f32) pG->scrFXOn[player] / (f32) pG->scrFXOnInit[player];

        switch (pG->scrFXType[player]) {
        case 2:
            c = (s32) (val * 20.0f) + 128;
            f = val * 6.0f;

            if (f > 6.0f) {
                f = 6.0f;
            }

            o = VfxSin(pG->scrFXOn[player] << 7) * f + f;
            x = gSplitVar.screen[player].x;
            y = gSplitVar.screen[player].y;
            tx = gSplitVar.screen[player].w;
            ty = gSplitVar.screen[player].h * 2.0f;

            pSpr->pos[0].x = x + offX - o;
            pSpr->pos[0].y = y - o;
            pSpr->pos[0].z = z;
            pSpr->texture[0].x = x;
            pSpr->texture[0].y = y * texCoordMul;

            pSpr->pos[1].x = x + tx + offX + o;
            pSpr->pos[1].y = y - o;
            pSpr->pos[1].z = z;
            pSpr->texture[1].x = x + tx;
            pSpr->texture[1].y = y * texCoordMul;

            pSpr->pos[2].x = x + tx + offX + o;
            pSpr->pos[2].y = y + ty + o;
            pSpr->pos[2].z = z;
            pSpr->texture[2].x = x + tx;
            pSpr->texture[2].y = y + ty * texCoordMul;

            pSpr->pos[3].x = x + offX - o;
            pSpr->pos[3].y = y + ty + o;
            pSpr->pos[3].z = z;
            pSpr->texture[3].x = x;
            pSpr->texture[3].y = y + ty * texCoordMul;

            *(u32 *) &pSpr->r = c + (c << 8) + (c << 16) + ((u32) (val * 80.0f) << 24);
            VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
            XSetTexture(&pG->screenPrev.header);
            XSprite(pSpr);
            break;
        case 1:
            XDisable(X_LIGHTING);
            XSetTexture(&pG->screenPrev.header);
            c = (s32) (screenTex[0] * val) + 128;
            VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
            *(u32 *) &pSpr->r = c + (c << 8) + (c << 16) + ((u32) (val * screenTex[1]) << 24);
            tx = gSplitVar.screen[player].w / 12.0f;
            ty = (gSplitVar.screen[player].h * 2) / 12.0f;
            f = pG->scrFXOn[player] * FXtweak[2] * val;
            x = gSplitVar.screen[player].x;

            for (u = 0; u < 12; u++, x += tx) {
                y = gSplitVar.screen[player].y;

                for (v = 0; v < 12; v++) {
                    pSpr->pos[0].x = x + offX;
                    pSpr->pos[0].y = y;
                    pSpr->pos[0].z = z;

                    if (u == 0 || v == 0) {
                        nu = 0.0f;
                    } else {
                        nu = pG->wobbleGrid[u][v] + f;
                        nu = VfxSin((s32) nu) * val * FXtweak[1];
                    }

                    pSpr->texture[0].x = x + nu;
                    pSpr->texture[0].y = (y + nu) * texCoordMul;

                    pSpr->pos[1].x = x + tx + offX;
                    pSpr->pos[1].y = y;
                    pSpr->pos[1].z = z;

                    if (u == 11 || v == 0) {
                        nu = 0.0f;
                    } else {
                        nu = pG->wobbleGrid[u + 1][v] + f;
                        nu = VfxSin((s32) nu) * val * FXtweak[1];
                    }

                    pSpr->texture[1].x = nu + x + tx;
                    pSpr->texture[1].y = (nu + y) * texCoordMul;

                    pSpr->pos[2].x = x + tx + offX;
                    pSpr->pos[2].y = y + ty;
                    pSpr->pos[2].z = z;

                    // BUG: nothing asks for v == 11, so the lower edge moves here: by a value of the next column, at u == 10 by what follows the grid
                    if (u == 11) {
                        nu = 0.0f;
                    } else {
                        nu = pG->wobbleGrid[u + 1][v + 1] + f;
                        nu = VfxSin((s32) nu) * val * FXtweak[1];
                    }

                    pSpr->texture[2].x = nu + x + tx;
                    pSpr->texture[2].y = (nu + y) * texCoordMul + ty * texCoordMul;

                    pSpr->pos[3].x = x + offX;
                    pSpr->pos[3].y = y + ty;
                    pSpr->pos[3].z = z;

                    if (u == 0 || v == 11) {
                        nu = 0.0f;
                    } else {
                        nu = pG->wobbleGrid[u][v + 1] + f;
                        nu = VfxSin((s32) nu) * val * FXtweak[1];
                    }

                    pSpr->texture[3].x = nu + x;
                    pSpr->texture[3].y = (nu + y) * texCoordMul + ty * texCoordMul;
                    XSprite(pSpr);
                    y += ty;
                }
            }

            break;
        }

        if (!pG->paused) {
            pG->scrFXOn[player]--;
        }

        XDisable(X_DITHER);
    } else if (!XGetInteger(X_INTEGER_HIGHRES)) {
        c = 0x808080;
        x = gSplitVar.screen[player].x;
        y = gSplitVar.screen[player].y;
        tx = gSplitVar.screen[player].w;
        ty = gSplitVar.screen[player].h * 2.0f;

        pSpr->pos[0].x = x + offX;
        pSpr->pos[0].y = y;
        pSpr->pos[0].z = z;
        pSpr->texture[0].x = x;
        pSpr->texture[0].y = y * texCoordMul;

        pSpr->pos[1].x = x + tx + offX;
        pSpr->pos[1].y = y;
        pSpr->pos[1].z = z;
        pSpr->texture[1].x = x + tx;
        pSpr->texture[1].y = y * texCoordMul;

        pSpr->pos[2].x = x + tx + offX;
        pSpr->pos[2].y = y + ty;
        pSpr->pos[2].z = z;
        pSpr->texture[2].x = x + tx;
        pSpr->texture[2].y = y + ty * texCoordMul;

        pSpr->pos[3].x = x + offX;
        pSpr->pos[3].y = y + ty;
        pSpr->pos[3].z = z;
        pSpr->texture[3].x = x;
        pSpr->texture[3].y = y + ty * texCoordMul;

        val = gCycleVar.pCycles[player]->control.milesPerHour * 0.22f;

        if (val > 50.0f) {
            val = 50.0f;
        }

        *(u32 *) &pSpr->r = ((u32) val << 24) + c;
        VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
        XSetTexture(&pG->screenPrev.header);
        XSprite(pSpr);
    }

    if (gGameVar.level == 8 && pG->fogOn) {
        f32 alpha;

        z = pG->fogDistance;
        f = pG->fogDistAdd;
        x = gSplitVar.screen[player].x;
        y = gSplitVar.screen[player].y;
        tx = gSplitVar.screen[player].w;
        ty = gSplitVar.screen[player].h * 2.0f;

        pSpr->texture[0].x = 0.0f;
        pSpr->texture[0].y = 0.0f;
        pSpr->texture[1].x = 1.0f;
        pSpr->texture[1].y = 0.0f;
        pSpr->texture[2].x = 0.0f;
        pSpr->texture[2].y = 1.0f;
        pSpr->texture[3].x = 1.0f;
        pSpr->texture[3].y = 1.0f;

        alpha = 0.0f;
        XSetTexture(&pG->pVfxRes->vfxTex[6]->header);
        VfxRenderer_State(VFX_STATE_ALPHACHANNEL);

        if (XGetInteger(X_INTEGER_HIGHRES)) {
            for (i = 0; i < pG->fogNumLayers; i++) {
                *(u32 *) &pSpr->r = pG->fogColour + ((s32) alpha << 24);
                pSpr->pos[0].x = x + offX;
                pSpr->pos[0].y = y;
                pSpr->pos[0].z = z;
                pSpr->pos[1].x = x + tx + offX;
                pSpr->pos[1].y = y;
                pSpr->pos[1].z = z;
                pSpr->pos[2].x = x + tx + offX;
                pSpr->pos[2].y = y + ty;
                pSpr->pos[2].z = z;
                pSpr->pos[3].x = x + offX;
                pSpr->pos[3].y = y + ty;
                pSpr->pos[3].z = z;
                XSprite(pSpr);
                z += f;
                f += pG->fogDistScale;
                alpha += pG->fogIntAdd;
            }
        } else {
            o = x + offX;
            tx += o;

            for (; o < tx; o += 32.0f) {
                z = pG->fogDistance;
                f = pG->fogDistAdd;
                alpha = 0.0f;

                for (i = 0; i < pG->fogNumLayers; i++) {
                    *(u32 *) &pSpr->r = pG->fogColour + ((s32) alpha << 24);
                    pSpr->pos[0].x = o;
                    pSpr->pos[0].y = y;
                    pSpr->pos[0].z = z;
                    pSpr->pos[1].x = o + 32.0f;
                    pSpr->pos[1].y = y;
                    pSpr->pos[1].z = z;
                    pSpr->pos[2].x = o + 32.0f;
                    pSpr->pos[2].y = y + ty;
                    pSpr->pos[2].z = z;
                    pSpr->pos[3].x = o;
                    pSpr->pos[3].y = y + ty;
                    pSpr->pos[3].z = z;
                    XSprite(pSpr);
                    z += f;
                    f += pG->fogDistScale;
                    alpha += pG->fogIntAdd;
                }
            }
        }
    }
}

/*
================
VfxStripBegin

Goes back to the start of the lists in which strips are built
================
*/
void VfxStripBegin(void)
{
    sVfxClass *pG = &gVfxVar;

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
}

/*
================
VfxStripEnd

Draws the strips that the lists have
================
*/
void VfxStripEnd(u32 polys)
{
    sVfxClass *pG = &gVfxVar;

    if (polys) {
        XVertexPointer(pG->pSTARTVertexList, 16);
        XColorPointer((u8 *) pG->pSTARTColourList, 4);
        XTexCoordPointer(pG->pSTARTUVList, 8);
        XEdgeFlagPointer(pG->pSTARTEdgeList, 1);
        XDrawArrays(X_TRIANGLE_STRIP, 0, polys);
    }
}

/*
================
VfxStripNext

Goes n points further in the lists
================
*/
void VfxStripNext(u32 n)
{
    sVfxClass *pG = &gVfxVar;

    pG->pVertexList += n * 4;
    pG->pColourList += n;
    pG->pUVList += n * 2;
    pG->pEdgeList += n;
}

u32 antiTweak = 0x40808080;

sVec2 antiScreenPos[4] = {
    { 0.0f, 0.2f },
            { 640.0f, 0.2f },
            { 640.0f, 512.2f },
            { 0.0f, 512.2f }
};

/*
================
VfxAntiAliasFrontEnd

Smooths the edges in the menus: draws the picture before this one over it once more, half transparent and shifted by antiScreenPos
================
*/
void VfxAntiAliasFrontEnd(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 z = 0.1f;
    sXSprite *pSpr = (sXSprite *) 0x70000000; // our name, in the scratchpad memory

    pG->screen.header.upload = -16;
    pG->screenPrev.header.upload = -16;

    // the two pictures change places with each frame, as in VfxRender
    if (!(XGetInteger(X_INTEGER_FRAME_NUMBER) & 1)) {
        pG->screenPrev.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER0), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT32, 0, 0, 1);
        pG->screen.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER1), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
    } else {
        pG->screenPrev.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER1), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
        pG->screen.header.tex0_1
                = SCE_GS_SET_TEX0(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER0), 10, XGetInteger(X_INTEGER_PS2_FRAMEFORMAT),
                    TexLog2(1024), TexLog2(XGetInteger(X_INTEGER_HEIGHT)), 0, 0, 0, SCE_GS_PSMCT24, 0, 0, 1);
    }

    pSpr->pos[0].x = antiScreenPos[0].x;
    pSpr->pos[0].y = antiScreenPos[0].y;
    pSpr->pos[0].z = z;
    pSpr->texture[0].x = 0.0f;
    pSpr->texture[0].y = 0.0f;

    pSpr->pos[1].x = antiScreenPos[1].x;
    pSpr->pos[1].y = antiScreenPos[1].y;
    pSpr->pos[1].z = z;
    pSpr->texture[1].x = 640.0f;
    pSpr->texture[1].y = 0.0f;

    pSpr->pos[2].x = antiScreenPos[2].x;
    pSpr->pos[2].y = antiScreenPos[2].y;
    pSpr->pos[2].z = z;
    pSpr->texture[2].x = 640.0f;
    pSpr->texture[2].y = XGetInteger(X_INTEGER_HEIGHT);

    pSpr->pos[3].x = antiScreenPos[3].x;
    pSpr->pos[3].y = antiScreenPos[3].y;
    pSpr->pos[3].z = z;
    pSpr->texture[3].x = 0.0f;
    pSpr->texture[3].y = XGetInteger(X_INTEGER_HEIGHT);
    *(u32 *) &pSpr->r = antiTweak;

    VfxRenderer_State(VFX_STATE_ALPHACHANNEL);
    XSetTexture(&pG->screenPrev.header);
    XSprite(pSpr);
}

/*
================
VfxSpecial_LeechCone

Draws the beam of a leech that looks for a bike: up to forty green pictures from its start to its end, each turned further than the one before, and
larger and larger
================
*/
void VfxSpecial_LeechCone(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, n, turn;
    f32 f, sc;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory
    sVec3 v;
    sVfx_Object *pVfx;

    turn = -(s32) pG->vfxFrameCounter * 128;
    pVfx = sofar->pVfx;
    pSpr->pos = pVfx->posStart;
    XSetTexture(&pG->pVfxRes->vfxTex[9]->header);
    VfxStripBegin();
    f = VfxVu0dist(&pSpr->pos, &pVfx->posEnd) * 0.4f;
    Vec3_Sub(&v, &pVfx->posEnd, &pSpr->pos);
    Vec3_Scale(&v, 1.0f / f);
    pSpr->pos = pVfx->posStart;
    n = (s32) f;

    if (n > 40) {
        n = 40;
    }

    sc = 0.5f;

    for (i = 0; i < n; i++, turn += 128) {
        pSpr->type = 1;
        pSpr->scaleX = sc;
        pSpr->scaleY = sc * 0.5f;
        pSpr->sinAngle = VfxSin(turn);
        pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(turn);
        pSpr->sinAngle2neg = -pSpr->sinAngle;
        VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
        pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = 0x1000;
        pG->pUVList[0] = 0.0f;
        pG->pUVList[1] = 0.0f;
        pG->pUVList[2] = 1.0f;
        pG->pUVList[3] = 0.0f;
        pG->pUVList[4] = 0.0f;
        pG->pUVList[5] = 1.0f;
        pG->pUVList[6] = 1.0f;
        pG->pUVList[7] = 1.0f;
        *(u32 *) pG->pEdgeList = 1;
        VfxStripNext(4);
        Vec3_Add(&pSpr->pos, &pSpr->pos, &v);

        if (sc < 2.0f) {
            sc += 0.08f;
        }
    }

    VfxStripEnd(n * 4);
}

/*
================
VfxSpecial_LeechSuck

Draws the beam of a leech that holds a bike: the same pictures from its end to its start, whose size and colour go up and down as they turn
================
*/
void VfxSpecial_LeechSuck(sVfx_Sort *sofar)
{
    sVfxClass *pG = &gVfxVar;
    s32 i, n, turn, col;
    f32 f, sc;
    sVfx_CommonSprite *pSpr = (sVfx_CommonSprite *) 0x70000000; // our name, in the scratchpad memory
    sVec3 v;
    sVfx_Object *pVfx;

    turn = -(s32) pG->vfxFrameCounter * 128;
    pVfx = sofar->pVfx;
    pSpr->pos = pVfx->posEnd;
    XSetTexture(&pG->pVfxRes->vfxTex[9]->header);
    VfxStripBegin();
    f = VfxVu0dist(&pSpr->pos, &pVfx->posStart) * 0.4f;
    Vec3_Sub(&v, &pVfx->posStart, &pSpr->pos);
    Vec3_Scale(&v, 1.0f / f);
    pSpr->pos = pVfx->posEnd;
    n = (s32) f;

    if (n > 40) {
        n = 40;
    }

    sc = 0.3f;

    for (i = 0; i < n; i++, turn -= 128) {
        col = (turn >> 5) & 0x1F;
        pSpr->type = 1;
        pSpr->scaleX = sc + VfxSin(turn) * 0.3f;
        pSpr->scaleY = pSpr->scaleX;
        pSpr->sinAngle = VfxSin(turn);
        pSpr->cosAngle2 = pSpr->cosAngle = VfxCos(turn);
        pSpr->sinAngle2neg = -pSpr->sinAngle;
        VfxVu0RenderBill(pSpr, (sVec4 *) pG->pVertexList, &pG->vu0CameraMat);
        pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = pG->pColourList[3] = col + 0x1000;
        pG->pUVList[0] = 0.0f;
        pG->pUVList[1] = 0.0f;
        pG->pUVList[2] = 1.0f;
        pG->pUVList[3] = 0.0f;
        pG->pUVList[4] = 0.0f;
        pG->pUVList[5] = 1.0f;
        pG->pUVList[6] = 1.0f;
        pG->pUVList[7] = 1.0f;
        *(u32 *) pG->pEdgeList = 1;
        VfxStripNext(4);
        Vec3_Add(&pSpr->pos, &pSpr->pos, &v);

        if (sc < 1.5f) {
            sc += 0.05f;
        }
    }

    VfxStripEnd(n * 4);
}

f32 ionTest[2] = { 0.1f, 0.02f };

/*
================
VfxIonTrials

Moves the effects at the wheels and engines of each bike: smoke when it comes down on the track, sparks that fly the faster the more thrust and
boost the engines have, and two flames as long as the player holds the turbo
================
*/
void VfxIonTrials(void)
{
    f32 f, v;
    s32 i;
    sCycle *pCycle;
    sControl *pControl;

    for (i = 0; i < 12; i++) {
        pCycle = gCycleVar.pCycles[i];

        if (pCycle) {
            if (!pCycle->control.timeInAir) {
                if (pCycle->hitGround) {
                    VfxAddNew(0x1205, pCycle, 0, NULL, NULL, NULL, "Wheel hit ground smoke");
                    VfxAddNew(0x1206, pCycle, 0, NULL, NULL, NULL, "Wheel hit ground smoke");
                    pCycle->hitGround = 0;
                }
            } else {
                pCycle->hitGround = 1;
            }

            if (pCycle->VfxIonL2 && pCycle->VfxIonR2) {
                pControl = &pCycle->control;
                f = -(pControl->thrust * 100.0f + pControl->boost * (28.0f / gControlClass.boostPower));
                f = f * 0.0025f - 0.05f;
                pCycle->VfxIonL2->partVelInit.z = f;
                pCycle->VfxIonR2->partVelInit.z = f;

                v = f * ionTest[0];
                pCycle->VfxIonL3->partVelInit.z = v;
                pCycle->VfxIonR3->partVelInit.z = v;
                v = f * ionTest[1];
                pCycle->VfxIonL3->partVelRand.z = v;
                pCycle->VfxIonR3->partVelRand.z = v;

                if ((pControl->pCurrInput->response & PLAYER_INPUT_TURBO) && pControl->boost > 0.0f) {
                    if (!pCycle->pVfxTurboL && !pCycle->pVfxTurboR) {
                        pCycle->pVfxTurboL = VfxAddNew(0x1303, pCycle, 0, NULL, NULL, NULL, "Ion drive boost");
                        pCycle->pVfxTurboR = VfxAddNew(0x1304, pCycle, 0, NULL, NULL, NULL, "Ion drive boost");
                    }
                } else {
                    if (pCycle->pVfxTurboL) {
                        VfxKill(pCycle->pVfxTurboL);
                        pCycle->pVfxTurboL = NULL;
                    }

                    if (pCycle->pVfxTurboR) {
                        VfxKill(pCycle->pVfxTurboR);
                        pCycle->pVfxTurboR = NULL;
                    }
                }
            }
        }
    }
}

/*
================
VfxIonZShift

Sets how far the sparks of each bike's engines are moved in depth when they are drawn: one way when the bike points where the camera looks, the other
way when it comes towards it
================
*/
void VfxIonZShift(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 f;
    s32 i;
    sCycle *pCycle;

    for (i = 0; i < 12; i++) {
        pCycle = gCycleVar.pCycles[i];

        if (pCycle) {
            f = Vec3_Dot((sVec3 *) &pCycle->mat.Zx, (sVec3 *) &pG->v3CameraMat.Zx);

            if (f < 0.0f) {
                f = 0.25f;
            } else {
                f = -0.25f;
            }

            f *= XGetFloat(X_FLOAT_FOV_Z_SCALE);

            if (pCycle->VfxIonL2) {
                pCycle->VfxIonL2->zOffset = f;
            }

            if (pCycle->VfxIonR2) {
                pCycle->VfxIonR2->zOffset = f;
            }

            if (pCycle->VfxIonL3) {
                pCycle->VfxIonL3->zOffset = f;
            }

            if (pCycle->VfxIonR3) {
                pCycle->VfxIonR3->zOffset = f;
            }
        }
    }
}

/*
================
VfxVideoAdjust

Puts the picture where the player has moved it in the options. Its middle depends on the television standard
================
*/
void VfxVideoAdjust(sceGsDBuff *db, s32 mode)
{
    s32 dx, dy;

    dx = gGameDataVar.screenOffsetX;
    dy = gGameDataVar.screenOffsetY;

    if (mode == SCE_GS_NTSC) {
        db->disp[0].display.DX = dx * 3 + 620;
        db->disp[1].display.DX = dx * 3 + 620;
        db->disp[0].display.DY = dy + 46;
        db->disp[1].display.DY = dy + 46;
    } else {
        db->disp[0].display.DX = dx * 3 + 656;
        db->disp[1].display.DX = dx * 3 + 656;
        db->disp[0].display.DY = dy + 56;
        db->disp[1].display.DY = dy + 56;
    }
}
