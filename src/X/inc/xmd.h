// xmd.h -- the parts of a model file

#ifndef XMD_H
#define XMD_H

#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "xmath.inl"
#include "xrender.inl"
#include "xrenderstate.inl"

/*
================
XMDRenderStream

Draws one of a shape's two lists, the solid or the transparent one, with this matrix and position
================
*/
static inline void XMDRenderStream(sMat33 *pMat, sVec3 *pPos, u128 *pDMA, u32 polys) // our name
{
    XRenderSetPolys(polys);
    XPushMatrix();
    XTranslate(pPos->x, pPos->y, pPos->z);
    XMultMatrix33(pMat);
    XRenderObject(pDMA);
    XPopMatrix();
}

/*
================
XMDRenderStreamUnrotated

The same for a shape that stands in the world as it was made
================
*/
static inline void XMDRenderStreamUnrotated(sVec3 *pPos, u128 *pDMA, u32 polys) // our name
{
    XRenderSetPolys(polys);
    XPushMatrix();
    XTranslate(pPos->x, pPos->y, pPos->z);
    XRenderObject(pDMA);
    XPopMatrix();
}

/*
================
XMDIsOnScreen

Whether a sphere is in the view of a camera. pDist gets the distance in front of the camera, if it is
================
*/
static inline bool XMDIsOnScreen(sVec3 *pPos, f32 radius, sMat33 *pCameraMat, sVec3 *pCameraPos, f32 *pDist) // our name
{
    sVec3 worldVec;
    sVec3 cameraVec;
    f32 dist;

    Vec3_Sub(&worldVec, pPos, pCameraPos);
    Vec3_MulMatTransp(&cameraVec, &worldVec, pCameraMat);

    if (cameraVec.z < -radius) {
        return false;
    }

    if (cameraVec.x > 0.0f) {
        cameraVec.x = -cameraVec.x;
    }
    if (cameraVec.y > 0.0f) {
        cameraVec.y = -cameraVec.y;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT));
    if (dist > radius) {
        return false;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM));
    if (dist > radius) {
        return false;
    }

    *pDist = cameraVec.z;

    return true;
}

/*
================
XMDIsVisible

Whether a sphere is in the view of a camera. Clipping is turned on for a sphere that reaches over the planes for it, and off for any other. pDist gets
the distance in front of the camera
================
*/
static inline bool XMDIsVisible(sVec3 *pPos, f32 radius, sMat33 *pCameraMat, sVec3 *pCameraPos, f32 *pDist) // our name
{
    sVec3 worldVec;
    sVec3 cameraVec;
    bool bClipped = false;
    f32 dist;

    Vec3_Sub(&worldVec, pPos, pCameraPos);
    Vec3_MulMatTransp(&cameraVec, &worldVec, pCameraMat);

    if (cameraVec.z < -radius) {
        return false;
    }

    if (cameraVec.z < radius) {
        bClipped = true;
    }

    if (cameraVec.x > 0.0f) {
        cameraVec.x = -cameraVec.x;
    }
    if (cameraVec.y > 0.0f) {
        cameraVec.y = -cameraVec.y;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT));
    if (dist > radius) {
        return false;
    }
    if (dist > -radius) {
        bClipped = true;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM));
    if (dist > radius) {
        return false;
    }
    if (dist > -radius) {
        bClipped = true;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT));
    if (dist > radius) {
        return false;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM));
    if (dist > radius) {
        return false;
    }

    if (bClipped) {
        XEnable(X_CLIPPING);
    } else {
        XDisable(X_CLIPPING);
    }

    *pDist = cameraVec.z;

    return true;
}

/*
================
XMDGetVisibility

Tests a sphere against the view of a camera: 0 when it is outside, otherwise 1, and 2 in addition when it has to be clipped. pDist gets the
distance in front of the camera
================
*/
static inline u32 XMDGetVisibility(sVec3 *pPos, f32 radius, sMat33 *pCameraMat, sVec3 *pCameraPos, f32 *pDist) // our name
{
    sVec3 worldVec;
    sVec3 cameraVec;
    u32 flags = 0;
    f32 dist;

    Vec3_Sub(&worldVec, pPos, pCameraPos);
    Vec3_MulMatTransp(&cameraVec, &worldVec, pCameraMat);

    if (cameraVec.z < -radius) {
        return 0;
    }

    if (cameraVec.z < radius) {
        flags = 2;
    }

    if (cameraVec.x > 0.0f) {
        cameraVec.x = -cameraVec.x;
    }
    if (cameraVec.y > 0.0f) {
        cameraVec.y = -cameraVec.y;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT));
    if (dist > radius) {
        return 0;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT));
    if (dist > -radius) {
        flags |= 2;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM));
    if (dist > radius) {
        return 0;
    }

    dist = Vec3_Dot(&cameraVec, XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM));
    if (dist > -radius) {
        flags |= 2;
    }

    *pDist = cameraVec.z;

    return flags | 1;
}

/*
================
XMDAABBInFrustum

Whether a box is inside of four planes: wholly, partly or not at all
================
*/
static inline eIntersectEnum XMDAABBInFrustum(sVec3 *pMin, sVec3 *pMax, sPlane *pPlanes) // our name
{
    eIntersectEnum result;
    eIntersectEnum finalResult = ALL_IN;

    result = PlaneIntersectAABB(&pPlanes[0], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    } else {
        if (result == INTERSECTION) {
            finalResult = INTERSECTION;
        }
    }

    result = PlaneIntersectAABB(&pPlanes[1], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    } else {
        if (result == INTERSECTION) {
            finalResult = INTERSECTION;
        }
    }

    result = PlaneIntersectAABB(&pPlanes[2], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    } else {
        if (result == INTERSECTION) {
            finalResult = INTERSECTION;
        }
    }

    result = PlaneIntersectAABB(&pPlanes[3], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    } else {
        if (result == INTERSECTION) {
            finalResult = INTERSECTION;
        }
    }

    return finalResult;
}

/*
================
XMDSetupPlanes

Puts the planes at the edges of the picture, and those further out at which polygons have to be clipped, into the world, for XMDIsVisibleAABB
================
*/
static inline void XMDSetupPlanes(sMat33 *pCameraMat, sVec3 *pCameraPos) // our name
{
    sXMDPlanes *pPlanes = &gXMDPlanes;

    PlaneSet(&pPlanes->clipPlanes[0], XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT), 0.0f);
    pPlanes->clipPlanes[0].n.z = -pPlanes->clipPlanes[0].n.z;
    PlaneSet(&pPlanes->clipPlanes[1], XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT), 0.0f);
    pPlanes->clipPlanes[1].n.z = -pPlanes->clipPlanes[1].n.z;
    pPlanes->clipPlanes[1].n.x = -pPlanes->clipPlanes[1].n.x;
    PlaneSet(&pPlanes->clipPlanes[2], XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM), 0.0f);
    pPlanes->clipPlanes[2].n.z = -pPlanes->clipPlanes[2].n.z;
    PlaneSet(&pPlanes->clipPlanes[3], XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM), 0.0f);
    pPlanes->clipPlanes[3].n.z = -pPlanes->clipPlanes[3].n.z;
    pPlanes->clipPlanes[3].n.y = -pPlanes->clipPlanes[3].n.y;
    PlaneTransform(&pPlanes->clipPlanes[0], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[1], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[2], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[3], pCameraMat, pCameraPos);

    PlaneSet(&pPlanes->screenPlanes[0], XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT), 0.0f);
    pPlanes->screenPlanes[0].n.z = -pPlanes->screenPlanes[0].n.z;
    PlaneSet(&pPlanes->screenPlanes[1], XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT), 0.0f);
    pPlanes->screenPlanes[1].n.x = -pPlanes->screenPlanes[1].n.x;
    pPlanes->screenPlanes[1].n.z = -pPlanes->screenPlanes[1].n.z;
    PlaneSet(&pPlanes->screenPlanes[2], XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM), 0.0f);
    pPlanes->screenPlanes[2].n.z = -pPlanes->screenPlanes[2].n.z;
    PlaneSet(&pPlanes->screenPlanes[3], XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM), 0.0f);
    pPlanes->screenPlanes[3].n.y = -pPlanes->screenPlanes[3].n.y;
    pPlanes->screenPlanes[3].n.z = -pPlanes->screenPlanes[3].n.z;
    PlaneTransform(&pPlanes->screenPlanes[0], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[1], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[2], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[3], pCameraMat, pCameraPos);
}

/*
================
XMDIsVisibleAABB

Whether a box is in the view for which XMDSetupPlanes has set up the planes. Clipping is turned on for a box that reaches over the planes for it,
and off for any other
================
*/
static inline bool XMDIsVisibleAABB(sVec3 *pMin, sVec3 *pMax, sMat33 *pCameraMat, sVec3 *pCameraPos) // our name
{
    eIntersectEnum result;
    sXMDPlanes *pPlanes = &gXMDPlanes;

    result = XMDAABBInFrustum(pMin, pMax, pPlanes->screenPlanes);
    if (result == ALL_OUT) {
        return false;
    } else if (result == ALL_IN) {
        XDisable(X_CLIPPING);
        return true;
    }

    result = XMDAABBInFrustum(pMin, pMax, pPlanes->clipPlanes);
    if (result == ALL_IN) {
        XDisable(X_CLIPPING);
    } else {
        XEnable(X_CLIPPING);
    }

    return true;
}

#endif
