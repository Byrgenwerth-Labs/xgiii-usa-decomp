// ALPHA.c -- the list of transparent shapes, which are drawn last and in the order of their distance

#include "common.h"
#include "x/inc/xrenderstate.inl"
#include "x/inc/xmd.h"
#include "x/inc/xmath.inl"
#include "x/inc/xrender.inl"
#include "x/inc/xlibvu0.inl"

sAlphaClass gAlphaVar;

/*
================
AlphaInit

Takes memory for the lists, one for each part of a split screen, and for sorting. Returns whether there was enough
================
*/
bool AlphaInit(u32 maxShapes)
{
    sAlphaClass *pAlphaVar = &gAlphaVar;
    sAlphaList *pAlphaList;
    u32 i;

    pAlphaList = pAlphaVar->list;

    for (i = 0; i < 2; i++, pAlphaList++) {
        if (MemBlockAllocLo((memHandle *) &pAlphaList->pShapeArray, maxShapes * sizeof(sAlphaShape))) {
            pAlphaList->numShapes = 0;
        } else {
            return false;
        }
    }

    pAlphaVar->maxShapes = maxShapes;

    if (!MemBlockAllocLo((memHandle *) &pAlphaVar->ppQSortArray, maxShapes * sizeof(sAlphaShape *))) {
        return false;
    }

    return true;
}

/*
================
AlphaTerm

Frees the lists
================
*/
void AlphaTerm(void)
{
    sAlphaClass *pAlphaVar = &gAlphaVar;
    sAlphaList *pAlphaList;
    u32 i;

    pAlphaList = pAlphaVar->list;

    for (i = 0; i < 2; i++, pAlphaList++) {
        MemBlockFree((memHandle *) &pAlphaList->pShapeArray);
    }

    MemBlockFree((memHandle *) &pAlphaVar->ppQSortArray);
}

/*
================
AlphaShapeCompare

For qsort: the shape that is farther away comes first
================
*/
static s32 AlphaShapeCompare(void *p1, void *p2)
{
    sAlphaShape *pAlphaShape1 = *(sAlphaShape **) p1;
    sAlphaShape *pAlphaShape2 = *(sAlphaShape **) p2;
    f32 diff;

    diff = pAlphaShape2->dist - pAlphaShape1->dist;

    if (diff < 0.0f) {
        return -1;
    } else if (diff > 0.0f) {
        return 1;
    }

    return 0;
}

/*
================
AlphaRender

Draws the shapes of the list that is set, those far away first, and empties it
================
*/
void AlphaRender(void)
{
    sAlphaClass *pAlphaVar = &gAlphaVar;
    sAlphaList *pAlphaList;
    sAlphaShape *pAlphaShape;
    sAlphaShape **ppQSortArray;
    sXMD *pShape;
    u32 i;
    u32 numShapes;

    pAlphaList = &pAlphaVar->list[pAlphaVar->currList];
    numShapes = pAlphaList->numShapes;

    if (numShapes == 0) {
        return;
    }

    XDepthMask(0);
    XBlendFunc(X_BLEND_ALPHACHANNEL);

    ppQSortArray = pAlphaVar->ppQSortArray;
    pAlphaShape = pAlphaList->pShapeArray;

    pAlphaList->numShapes = 0;

    for (i = 0; i < numShapes; i++, pAlphaShape++) {
        ppQSortArray[i] = pAlphaShape;
    }

    if (numShapes > 1) {
        qsort(ppQSortArray, numShapes, sizeof(sAlphaShape *), AlphaShapeCompare);
    }

    while (numShapes--) {
        pAlphaShape = *ppQSortArray;

        pShape = pAlphaShape->pShape;

        if (pAlphaShape->flags & 2) {
            XEnable(X_CLIPPING);
        } else {
            XDisable(X_CLIPPING);
        }

        if (pAlphaShape->pEnvMap) {
            XTexGen(X_FAST_MAP);
            XEnable(X_TEXTURE_GEN);
            XSetTexture(&pAlphaShape->pEnvMap->header);
        } else {
            XMDUploadTextures(pShape);
        }

        if (pShape->flags & 0x14) {
            XEnable(X_LIGHTING);

            if (pAlphaShape->flags & 4) {
                XEnable(X_IGNORE_NORMALS);
            }
        } else {
            XDisable(X_LIGHTING);
        }

        XMDRenderStream(&pAlphaShape->mat, &pAlphaShape->pos, pShape->pDMAStreamAlpha, pShape->numAlphaPolygons);

        if (pShape->flags & 8) {
            XSetTexture(NULL);
            XDisable(X_TEXTURE_GEN);
        }

        if (pAlphaShape->flags & 4) {
            XDisable(X_IGNORE_NORMALS);
        }

        ppQSortArray++;
    }

    XDepthMask(1);
}
