// alpha.h -- the list of transparent shapes, which are drawn last and in order of their distance

#ifndef ALPHA_H
#define ALPHA_H

#include "maths/inc/vecmat.h"

/*
================
AlphaSetList

Sets the list, one for each part of a split screen, that shapes are added to
================
*/
static inline void AlphaSetList(u32 list) // our name
{
    sAlphaClass *pAlphaVar = &gAlphaVar;

    pAlphaVar->currList = list;
}

/*
================
AlphaAddShape

Adds a shape to the list that is set. The matrix and the position are copied. A shape that finds the list full isn't drawn
================
*/
static inline void AlphaAddShape(struct _sXMD *pShape, struct _sSTX *pEnvMap, sMat33 *pMat, sVec3 *pPos, u32 flags, f32 dist) // our name
{
    sAlphaClass *pAlphaVar = &gAlphaVar;
    sAlphaList *pAlphaList;
    sAlphaShape *pAlphaShape;
    u32 numShapes;

    pAlphaList = &pAlphaVar->list[pAlphaVar->currList];
    numShapes = pAlphaList->numShapes;

    if (numShapes >= pAlphaVar->maxShapes) {
        return;
    }

    pAlphaShape = &pAlphaList->pShapeArray[numShapes];

    pAlphaShape->flags = flags;
    pAlphaShape->pShape = pShape;
    pAlphaShape->pEnvMap = pEnvMap;
    pAlphaShape->dist = dist;
    Mat33_Copy(&pAlphaShape->mat, pMat);
    Vec3_Copy(&pAlphaShape->pos, pPos);

    pAlphaList->numShapes++;
}

#endif
