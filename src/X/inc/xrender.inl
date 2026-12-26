// xrender.inl -- short functions for drawing models

#ifndef XRENDER_INL
#define XRENDER_INL

/*
================
XRenderSetPolys

How many polygons the shape has that is drawn next, for the count of the picture
================
*/
static inline void XRenderSetPolys(u32 polys) // our name
{
    gXRenderPolys = polys;
}

/*
================
XGetClipPlane

A side of the view, as the direction in which the distance from it is measured. The view is even on both sides, so two of them do for all four
================
*/
static inline sVec3 *XGetClipPlane(eXClipPlane plane) // our name
{
    sXClass *pXClass = &gXClass;

    return (sVec3 *) pXClass->clippingPlanes[plane];
}

#endif
