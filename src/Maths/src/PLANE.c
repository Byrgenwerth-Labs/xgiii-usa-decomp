// PLANE.c -- planes: a normal and a distance to the origin

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

/*
================
PlaneSet

A plane from its normal and its distance to the origin
================
*/
void PlaneSet(sPlane *pPlane, sVec3 *pNormal, f32 dist)
{
    Vec3_Copy(&pPlane->n, pNormal);
    pPlane->d = dist;
}

/*
================
PlanePointSet

A plane from its normal and a point on it. d becomes minus the plane's distance to the origin, but PlaneSet takes the distance itself. Nothing calls
this
================
*/
void PlanePointSet(sPlane *pPlane, sVec3 *pNormal, sVec3 *pPoint)
{
    Vec3_Copy(&pPlane->n, pNormal);
    pPlane->d = -Vec3_Dot(pNormal, pPoint);
}

/*
================
PlaneTriSet

A plane from three points on it, with d as in PlanePointSet. Nothing calls this either
================
*/
void PlaneTriSet(sPlane *pPlane, sVec3 *pP1, sVec3 *pP2, sVec3 *pP3)
{
    sVec3 v0;
    sVec3 v1;

    Vec3_Sub(&v0, pP2, pP1);
    Vec3_Sub(&v1, pP3, pP1);
    Vec3_Cross(&pPlane->n, &v0, &v1);
    Vec3_Normalise(&pPlane->n);
    pPlane->d = -Vec3_Dot(&pPlane->n, pP1);
}
