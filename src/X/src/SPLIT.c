// SPLIT.c -- the split screen: a part of the picture for each player, with its own camera

#include "common.h"
#include "maths/inc/vecmat.h"
#include "x/inc/xrenderstate.inl"
#include "x/inc/xmath.inl"
#include "x/inc/alpha.h"

sSplitClass gSplitVar;

/*
================
SplitInit

No parts yet
================
*/
void SplitInit(void)
{
    sSplitClass *pSplitVar = &gSplitVar;

    pSplitVar->numScreens = 0;
    pSplitVar->currScreen = 0;
}

/*
================
SplitTerm

No parts any more
================
*/
void SplitTerm(void)
{
    sSplitClass *pSplitVar = &gSplitVar;    // our name

    pSplitVar->numScreens = 0;
}

/*
================
SplitSetupScreen

Sets where a part is and where its middle is, in pixels
================
*/
void SplitSetupScreen(u32 screenNum, s32 x, s32 y, s32 w, s32 h, s32 centreX, s32 centreY)
{
    sSplitClass *pSplitVar = &gSplitVar;
    sSplitScreen *pScreen;

    pScreen = &pSplitVar->screen[screenNum];

    pScreen->x = x;
    pScreen->y = y;
    pScreen->w = w;
    pScreen->h = h;
    pScreen->centreX = centreX;
    pScreen->centreY = centreY;
}

/*
================
SplitSetupCamera

Works out the matrices for the camera of a part. fov is in degrees, the range is the part of the depth buffer from 0 to 1.
BUG: XDepthRange gets the range of the last call, as the new one is stored behind it
================
*/
void SplitSetupCamera(u32 screenNum, sMat33 *pMatrix, sVec3 *pPos, f32 fov, f32 zrangeMin, f32 zrangeMax)
{
    sSplitClass *pSplitVar = &gSplitVar;
    sSplitScreen *pScreen;
    sMat33 mat;

    pScreen = &pSplitVar->screen[screenNum];

    Mat33_Copy(&mat, pMatrix);
    Mat33_Transpose(&mat);

    XMatrixMode(X_VIEW);
    XLoadIdentity();
    XMultMatrix33(&mat);
    XTranslate(-pPos->x, -pPos->y, -pPos->z);
    XGetMatrix44(&pScreen->viewMat);

    XProjection(fov, 4.0f / 3.0f, 0.01f, 15000.0f);
    XDepthRange(pScreen->zrangeMin, pScreen->zrangeMax);

    XProjectionGetData((f32 *) pScreen->projection);

    pScreen->zrangeMin = zrangeMin;
    pScreen->zrangeMax = zrangeMax;
}

/*
================
SplitSetScreen

Draws to a part from now on, with its camera
================
*/
void SplitSetScreen(u32 screenNum)
{
    sSplitClass *pSplitVar = &gSplitVar;
    sSplitScreen *pScreen;

    pScreen = &pSplitVar->screen[screenNum];

    XScissor(pScreen->x, pScreen->y, pScreen->w, pScreen->h);

    XMatrixMode(X_VIEW);
    XLoadMatrix44(&pScreen->viewMat);
    XMatrixMode(X_MODEL);

    XProjectionSetData((f32 *) pScreen->projection);

    XDrawOffset(pScreen->centreX, pScreen->centreY);

    pSplitVar->currScreen = screenNum;

    AlphaSetList(screenNum);
}
