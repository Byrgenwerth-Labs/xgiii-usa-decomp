// colx.h -- short functions of the world's collision

#ifndef COLX_H
#define COLX_H

#include "maths/inc/vecmat.h"

/*
================
ColX_PolyIsQuad

Whether a polygon has four corners. A triangle repeats its first one
================
*/
static inline bool ColX_PolyIsQuad(sP2Poly *pP)
{
    return pP->vId[3] != pP->vId[0];
}

/*
================
ColX_IsPositionInWorld

Whether a position is in the box of the whole octree
================
*/
static inline bool ColX_IsPositionInWorld(sVec3 *pPos)
{
    sOTNode *pNode = gpOctTree->pNodes;

    return pPos->x >= pNode->min.x && pPos->x <= pNode->max.x && pPos->y >= pNode->min.y && pPos->y <= pNode->max.y
            && pPos->z >= pNode->min.z && pPos->z <= pNode->max.z;
}

/*
================
ColX_ExtentsOverlap

Whether two boxes overlap
================
*/
static inline bool ColX_ExtentsOverlap(sVec3 *pMinA, sVec3 *pMaxA, sVec3 *pMinB, sVec3 *pMaxB)
{
    return pMaxA->x >= pMinB->x && pMaxA->y >= pMinB->y && pMaxA->z >= pMinB->z && pMinA->x <= pMaxB->x
            && pMinA->y <= pMaxB->y && pMinA->z <= pMaxB->z;
}

/*
================
ColX_FindLeaf

The node without children, below pNode, that the position is in. Where the octree has none, gDummyNode is made for that place
================
*/
static inline sOTNode *ColX_FindLeaf(sVec3 *pPos, sOTNode *pNode)
{
    sVec3 vec;
    s32 code;
    sOTNode *pNextNode;

    do {
        if (pNode->ppNode) {
            Vec3_Sub(&vec, pPos, &pNode->centre);

            code = (vec.z < 0.0f ? 1 : 0) | (vec.y < 0.0f ? 2 : 0) | (vec.x < 0.0f ? 4 : 0);
            pNextNode = pNode->ppNode[code];

            if (pNextNode) {
                pNode = pNextNode;
            } else {
                ColX_BuildDummyNode(&gDummyNode, pNode, code);
                return &gDummyNode;
            }
        } else {
            return pNode;
        }
    } while (1);
}

/*
================
ColX_RayPolyEndShorten

Whether the ray hits the front of the polygon. If so, it ends there from now on
================
*/
static inline bool ColX_RayPolyEndShorten(sP2Ray *pRay, sP2Poly *pPoly)
{
    f32 s = Vec3_Dot(&pRay->dir, &pPoly->n);

    if (s >= 0.0f) {
        return false;
    } else {
        sVec3 *pV = &gpOctTree->pVerts[pPoly->vId[0]];
        f32 t = (pV->x - pRay->s.x) * pPoly->n.x + (pV->y - pRay->s.y) * pPoly->n.y + (pV->z - pRay->s.z) * pPoly->n.z;

        if (t > 0.0f || t <= s) {
            return false;
        } else {
            sVec3 poi;

            t /= s;

            poi.x = pRay->dir.x * t + pRay->s.x;
            poi.y = pRay->dir.y * t + pRay->s.y;
            poi.z = pRay->dir.z * t + pRay->s.z;

            if (ColX_PointInPoly(&poi, pPoly)) {
                pRay->e = poi;
                return true;
            }
            return false;
        }
    }
}

/*
================
ColX_BuildResidentNodesDefinatelyInside

Adds all nodes without children, below pNode, that touch the box from pMin to pMax. pNode itself is known to touch it
================
*/
static inline void ColX_BuildResidentNodesDefinatelyInside(sOTNode *pNode, sVec3 *pMin, sVec3 *pMax, sOTNodeList *pList)
{
    s32 code;
    s32 numCodes;
    s32 codes[8];

    if (!pNode->ppNode) {
        ColX_AddToResidentNodes(pNode, pList);
    } else {
        if (pNode->centre.x >= pMax->x) {
            code = 2;
            numCodes = 4;
        } else if (pNode->centre.x <= pMin->x) {
            code = 1;
            numCodes = 4;
        } else {
            code = 0;
            numCodes = 8;
        }
        if (pNode->centre.y >= pMax->y) {
            code |= 8;
            numCodes >>= 1;
        } else if (pNode->centre.y <= pMin->y) {
            code |= 4;
            numCodes >>= 1;
        }
        if (pNode->centre.z >= pMax->z) {
            code |= 0x20;
            numCodes >>= 1;
        } else if (pNode->centre.z <= pMin->z) {
            code |= 0x10;
            numCodes >>= 1;
        }
        ColX_EquateOutCodeToNodeCode(code, codes);
        {
            sOTNode *pN;

            do {
                pN = pNode->ppNode[codes[--numCodes]];
                if (pN) {
                    ColX_BuildResidentNodesDefinatelyInside(pN, pMin, pMax, pList);
                }
            } while (numCodes);
        }
    }
}

/*
================
ColX_RayCollideWithNodePolys

The first polygon of the node that the ray hits, or NULL. The ray ends there from now on
================
*/
static inline sP2Poly *ColX_RayCollideWithNodePolys(sP2Ray *pRay, sOTNode *pNode, s32 *pId, sP2Poly *pPolyPool)
{
    s32 iv1x;
    s32 iv1y;
    s32 iv1z;
    s32 iv2x;
    s32 iv2z;
    f32 v1x;
    f32 v1y;
    f32 v1z;
    f32 v2x;
    f32 v2z;
    sVec3 rayMin;
    sVec3 rayMax;
    s32 i;
    sP2Poly *pPoly;

    rayMin = pRay->min;
    rayMax = pRay->max;
    i = pNode->data.numIds;
    pId = &pId[pNode->data.offset];

    while (i--) {
        pPoly = &pPolyPool[*pId++];

        v1x = pPoly->min.x - rayMax.x;
        v1y = pPoly->min.y - rayMax.y;
        v1z = pPoly->min.z - rayMax.z;
        v2x = rayMin.x - pPoly->max.x;
        v2z = rayMin.z - pPoly->max.z;

        if (rayMin.y > pPoly->max.y) {
            break;
        }

        iv1x = *(s32 *) &v1x;
        iv1y = *(s32 *) &v1y;
        iv1z = *(s32 *) &v1z;
        iv2x = *(s32 *) &v2x;
        iv2z = *(s32 *) &v2z;

        if (iv1x & 0x80000000 & iv1y & iv1z & iv2x & iv2z) {
            if (ColX_RayPolyEndShorten(pRay, pPoly)) {
                return pPoly;
            }
        }
    }

    return NULL;
}

/*
================
ColX_RayCollideWithNodePolysNoRespawn

The same without the polygons of kind 4, which destroy a bike that touches them
================
*/
static inline sP2Poly *ColX_RayCollideWithNodePolysNoRespawn(sP2Ray *pRay, sOTNode *pNode, s32 *pId, sP2Poly *pPolyPool) // our name
{
    s32 iv1x;
    s32 iv1y;
    s32 iv1z;
    s32 iv2x;
    s32 iv2z;
    f32 v1x;
    f32 v1y;
    f32 v1z;
    f32 v2x;
    f32 v2z;
    sVec3 rayMin;
    sVec3 rayMax;
    s32 i;
    sP2Poly *pPoly;

    rayMin = pRay->min;
    rayMax = pRay->max;
    i = pNode->data.numIds;
    pId = &pId[pNode->data.offset];

    while (i--) {
        pPoly = &pPolyPool[*pId++];

        v1x = pPoly->min.x - rayMax.x;
        v1y = pPoly->min.y - rayMax.y;
        v1z = pPoly->min.z - rayMax.z;
        v2x = rayMin.x - pPoly->max.x;
        v2z = rayMin.z - pPoly->max.z;

        if (rayMin.y > pPoly->max.y) {
            break;
        }

        iv1x = *(s32 *) &v1x;
        iv1y = *(s32 *) &v1y;
        iv1z = *(s32 *) &v1z;
        iv2x = *(s32 *) &v2x;
        iv2z = *(s32 *) &v2z;

        if (iv1x & 0x80000000 & iv1y & iv1z & iv2x & iv2z) {
            if (pPoly->mat != 4) {
                if (ColX_RayPolyEndShorten(pRay, pPoly)) {
                    return pPoly;
                }
            }
        }
    }

    return NULL;
}

#endif
