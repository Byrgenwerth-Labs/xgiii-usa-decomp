// detail.h -- how much detail the world has at a distance

#ifndef DETAIL_H
#define DETAIL_H

#include "xrenderstate.inl"

/*
================
DetailGetShape

The shape for a distance from the camera, or NULL when it is too far away. What a narrow view brings nearer keeps its detail
================
*/
static inline sXMD *DetailGetShape(sDetail *pDetail, f32 distance) // our name
{
    sDetailSwitch *pSwitch;
    u32 numDetails;
    f32 scale;    // our name

    if (pDetail) {
        pSwitch = pDetail->detailSwitches;
        numDetails = pDetail->numDetailSwitches;

        scale = XGetFloat(X_FLOAT_FOV_Z_SCALE);
        scale = MINF(1.0f, scale);
        distance = fabsf(distance * scale);

        while (numDetails--) {
            if (distance < pSwitch->distance) {
                return pSwitch->pShape;
            }
            pSwitch++;
        }
    }

    return NULL;
}

#endif
