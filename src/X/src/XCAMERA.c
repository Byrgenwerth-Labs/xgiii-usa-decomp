// XCAMERA.c -- the projection

#include "common.h"

/*
================
XCameraInit

Sets the camera's defaults
================
*/
void XCameraInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->znear = 1.0f;
    pXClass->zfar = 100.0f;
    pXClass->fov = 60.0f;
    pXClass->aspect = 4.0f / 3.0f;
    pXClass->xClipVolume = 3750.0f;
    pXClass->yClipVolume = 3750.0f;
    pXClass->fovZScale = 1.0f;
}

/*
================
XReCalcProjMatrices

Makes the matrices from the space of the camera to the screen, and the planes at its left and its bottom, for the picture and for the larger space
in which nothing needs clipping. The other sides mirror them. Because of the mistake below both pairs are the same
================
*/
void XReCalcProjMatrices(void)
{
    sXClass *pXClass = &gXClass;
    f32 ay;
    f32 gsx;
    f32 gsy;
    f32 scrz;
    f32 zmin;
    f32 zmax;
    f32 angle;
    sceVu0FMATRIX mat;
    sceVu0FMATRIX ident;

    ay = (f32) pXClass->videoHeight / pXClass->videoWidth * pXClass->aspect;
    zmin = pXClass->minZValue;
    zmax = pXClass->maxZValue;
    scrz = pXClass->videoWidth * 0.5f / tanf(pXClass->fov * 0.5f * RADIANS_PER_DEGREE);
    gsx = pXClass->znear * (pXClass->xClipVolume * 0.5f) / scrz;
    gsy = pXClass->znear * (pXClass->yClipVolume * 0.5f) / scrz;

    sceVu0UnitMatrix(pXClass->projViewClip);
    pXClass->projViewClip[0][0] = 2.0f * pXClass->znear / (2.0f * gsx);
    pXClass->projViewClip[1][1] = 2.0f * pXClass->znear / (2.0f * gsy);
    pXClass->projViewClip[2][2] = (pXClass->zfar + pXClass->znear) / (pXClass->zfar - pXClass->znear);
    pXClass->projViewClip[3][2] = pXClass->zfar * pXClass->znear * -2.0f / (pXClass->zfar - pXClass->znear);
    pXClass->projViewClip[2][3] = 1.0f;
    pXClass->projViewClip[3][3] = 0.0f;

    sceVu0UnitMatrix(pXClass->projClipScreen);
    pXClass->projClipScreen[0][0] = scrz * gsx / pXClass->znear;
    pXClass->projClipScreen[1][1] = scrz * ay * gsy / pXClass->znear;
    pXClass->projClipScreen[2][2] = (-zmax + zmin) * 0.5f;
    pXClass->projClipScreen[3][2] = (zmax + zmin) * 0.5f;
    pXClass->projClipScreen[3][0] = pXClass->offsetX;
    pXClass->projClipScreen[3][1] = pXClass->offsetY;
    pXClass->projClipScreen[3][3] = 1.0f;

    sceVu0MulMatrix(pXClass->projViewScreen, pXClass->projClipScreen, pXClass->projViewClip);

    sceVu0UnitMatrix(ident);

    angle = pXClass->fov * 0.5f * RADIANS_PER_DEGREE;
    sceVu0RotMatrixY(mat, ident, -angle);
    pXClass->clippingPlanes[0][0] = -1.0f;
    pXClass->clippingPlanes[0][1] = 0.0f;
    pXClass->clippingPlanes[0][2] = 0.0f;
    pXClass->clippingPlanes[0][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[0], mat, pXClass->clippingPlanes[0]);

    sceVu0RotMatrixX(mat, ident, angle);
    pXClass->clippingPlanes[1][0] = 0.0f;
    pXClass->clippingPlanes[1][1] = -1.0f;
    pXClass->clippingPlanes[1][2] = 0.0f;
    pXClass->clippingPlanes[1][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[1], mat, pXClass->clippingPlanes[1]);

    // BUG: the second line writes over the angle of the larger space
    angle = atanf(pXClass->xClipVolume / scrz);
    angle = pXClass->fov * 0.5f * RADIANS_PER_DEGREE;
    sceVu0RotMatrixY(mat, ident, -angle);
    pXClass->clippingPlanes[2][0] = -1.0f;
    pXClass->clippingPlanes[2][1] = 0.0f;
    pXClass->clippingPlanes[2][2] = 0.0f;
    pXClass->clippingPlanes[2][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[2], mat, pXClass->clippingPlanes[2]);

    sceVu0RotMatrixX(mat, ident, angle);
    pXClass->clippingPlanes[3][0] = 0.0f;
    pXClass->clippingPlanes[3][1] = -1.0f;
    pXClass->clippingPlanes[3][2] = 0.0f;
    pXClass->clippingPlanes[3][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[3], mat, pXClass->clippingPlanes[3]);

    pXClass->fovZScale = 1.0f / (scrz / 554.2562f);    // 320 / tan(30 degrees): scrz at 60 degrees and 640 pixels
}

/*
================
XProjection

Sets the camera's angle in degrees, the ratio of width to height, and the nearest and furthest distance that is drawn
================
*/
void XProjection(f32 fov, f32 aspect, f32 znear, f32 zfar)
{
    sXClass *pXClass = &gXClass;

    pXClass->fov = fov;
    pXClass->aspect = aspect;
    pXClass->znear = znear;
    pXClass->zfar = zfar;

    XReCalcProjMatrices();
}

/*
================
XProjectionSetData

Sets all that XProjectionGetData has kept
================
*/
void XProjectionSetData(f32 *pData)
{
    sXClass *pXClass = &gXClass;

    memcpy(&pXClass->projViewClip, pData, 3 * sizeof(sceVu0FMATRIX));
    pData += 48;

    pXClass->znear = *pData++;
    pXClass->zfar = *pData++;
    pXClass->offsetX = *pData++;
    pXClass->offsetY = *pData++;
    pXClass->aspect = *pData++;
    pXClass->fovZScale = *pData++;
    pXClass->fov = *pData;
}

/*
================
XProjectionGetData

Keeps the projection: three matrices, and the seven values they were made from
================
*/
void XProjectionGetData(f32 *pData)
{
    sXClass *pXClass = &gXClass;

    memcpy(pData, &pXClass->projViewClip, 3 * sizeof(sceVu0FMATRIX));
    pData += 48;

    *pData++ = pXClass->znear;
    *pData++ = pXClass->zfar;
    *pData++ = pXClass->offsetX;
    *pData++ = pXClass->offsetY;
    *pData++ = pXClass->aspect;
    *pData++ = pXClass->fovZScale;
    *pData = pXClass->fov;
}
