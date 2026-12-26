// oc.h -- short functions of the collision between moving things

#ifndef OC_H
#define OC_H

/*
================
OC_PairsAreEqual

Whether two pairs have the same two objects, in either order
================
*/
static inline bool OC_PairsAreEqual(sPair *pPairA, sPair *pPairB) // our name
{
    if (pPairA->pObjA == pPairB->pObjA) {
        return pPairA->pObjB == pPairB->pObjB;
    } else if (pPairA->pObjB == pPairB->pObjA) {
        return pPairA->pObjA == pPairB->pObjB;
    }
    return false;
}

/*
================
OC_CollideFuturePair

Tests the two objects of a pair for a collision, and enters the time in the reports that they get
================
*/
static inline void OC_CollideFuturePair(sPair *pPair, tTime time) // our name
{
    sOC *pA = pPair->pObjA;
    sOC *pB = pPair->pObjB;

    if ((*OC_Collide[pA->type][pB->type])(pA, pB)) {
        if (pA->pRep) {
            pA->pRep->time = time;
        }
        if (pB->pRep) {
            pB->pRep->time = time;
        }
    }
}

/*
================
OC_SetExtents

The box around a sphere that moves from pOldPos to pNewPos
================
*/
static inline void OC_SetExtents(sVec3 *pMin, sVec3 *pMax, sVec3 *pOldPos, sVec3 *pNewPos, f32 radius) // our name
{
    pMin->x = MIN(pNewPos->x, pOldPos->x) - radius;
    pMin->y = MIN(pNewPos->y, pOldPos->y) - radius;
    pMin->z = MIN(pNewPos->z, pOldPos->z) - radius;

    pMax->x = MAX(pNewPos->x, pOldPos->x) + radius;
    pMax->y = MAX(pNewPos->y, pOldPos->y) + radius;
    pMax->z = MAX(pNewPos->z, pOldPos->z) + radius;
}

/*
================
OC_SetObjExtents

The box around an object on its way since the last frame
================
*/
static inline void OC_SetObjExtents(sOC *pObj) // our name
{
    OC_SetExtents(&pObj->min, &pObj->max, pObj->pOldPos, pObj->pPos, pObj->radius);
}

/*
================
OC_PairNewestWithOpenList

Makes a pair of the object that gOpenList got last with each other one in it, if one of the two asks for the other kind and wants to collide with it
================
*/
static inline void OC_PairNewestWithOpenList(s32 dim) // our name
{
    sExtent *pExtA = gOpenList;
    sExtent *pExt = pExtA->pOpenPrev;
    sOC *pObjA;
    sOC *pObjB;

    while (pExt) {
        pObjA = pExt->pObj;
        pObjB = pExtA->pObj;

        if ((pObjA->interestMask & pObjB->interestType) && (*OC_ObjObjCollideInterest[pObjA->type][pObjB->type])(pObjA, pObjB)) {
            OC_AddPair(pExt, pExtA, dim);

            pObjA->numInterests++;
            pObjB->numInterests++;
        }

        pExt = pExt->pOpenPrev;
    }
}

#endif
