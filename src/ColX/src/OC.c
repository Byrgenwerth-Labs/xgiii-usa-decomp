// OC.c -- collision between things that move, with each other, with the triggers of the level and with the world

#include "common.h"
#include "colx/inc/colx.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "colx/inc/oc.h"

s32 gNumFuturePairs = 0;
bool gSoftTime = false;
s32 gNumSortedStaticExtents = 0;
bool (*OC_PostObjWorldCollisionProcess[5])() =
        { BikeWorldCollisionHandler, WeaponWorldCollisionHandler, OC_DummyWorld, OC_DummyWorld, OC_DummyWorld };
bool (*OC_PostObjObjCollisionProcess[5][5])() = {
    {
        BikeBikeCollisionHandler, BikeWeaponCollisionHandler, BikeTriggerCollisionHandler, OC_Dummy,
        BikeSlipStreamCollisionHandler
    },
    { WeaponBikeCollisionHandler, WeaponWeaponCollisionHandler, OC_Dummy, OC_Dummy, OC_Dummy },
    { TriggerBikeCollisionHandler, OC_Dummy, OC_Dummy, TriggerCameraCollisionHandler, OC_Dummy },
    { OC_Dummy, OC_Dummy, CameraTriggerCollisionHandler, OC_Dummy, OC_Dummy },
    { SlipStreamBikeCollisionHandler, OC_Dummy, OC_Dummy, OC_Dummy, OC_Dummy }
};
bool (*OC_Collide[5][5])() = {
    {
        OC_Bike_Bike_Collide, OC_Bike_Weapon_Collide, OC_Bike_Trigger_Collide, OC_Bike_Camera_Collide,
        OC_Bike_SlipStream_Collide
    },
    {
        OC_Weapon_Bike_Collide, OC_Weapon_Weapon_Collide, OC_Weapon_Trigger_Collide, OC_Weapon_Camera_Collide,
        OC_Weapon_SlipStream_Collide
    },
    {
        OC_Trigger_Bike_Collide, OC_Trigger_Weapon_Collide, OC_Trigger_Trigger_Collide, OC_Trigger_Camera_Collide,
        OC_Trigger_SlipStream_Collide
    },
    {
        OC_Camera_Bike_Collide, OC_Camera_Weapon_Collide, OC_Camera_Trigger_Collide, OC_Camera_Camera_Collide,
        OC_Camera_SlipStream_Collide
    },
    {
        OC_SlipStream_Bike_Collide, OC_SlipStream_Weapon_Collide, OC_SlipStream_Trigger_Collide,
        OC_SlipStream_Camera_Collide, OC_SlipStream_SlipStream_Collide
    }
};
bool (*OC_IsCollisionSoft[5][5])() = {
    {
        BikeBikeCollisionIsSoft, BikeWeaponCollisionIsSoft, BikeTriggerCollisionIsSoft, OC_DummyObjPair,
        BikeSlipStreamCollisionIsSoft
    },
    { WeaponBikeCollisionIsSoft, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair },
    {
        TriggerBikeCollisionIsSoft, OC_DummyObjPair, OC_DummyObjPair, TriggerCameraCollisionIsSoft,
        OC_DummyObjPair
    },
    { OC_DummyObjPair, OC_DummyObjPair, CameraTriggerCollisionIsSoft, OC_DummyObjPair, OC_DummyObjPair },
    { SlipStreamBikeCollisionIsSoft, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair }
};
bool (*OC_ObjObjCollideInterest[5][5])() = {
    {
        BikeBikeCollideInterest, BikeWeaponCollideInterest, BikeTriggerCollideInterest, OC_DummyObjPair,
        BikeSlipStreamTriggerCollideInterest
    },
    {
        WeaponBikeCollideInterest, WeaponWeaponCollideInterest, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair
    },
    {
        TriggerBikeCollideInterest, OC_DummyObjPair, OC_DummyObjPair, TriggerCameraCollideInterest,
        OC_DummyObjPair
    },
    { OC_DummyObjPair, OC_DummyObjPair, CameraTriggerCollideInterest, OC_DummyObjPair, OC_DummyObjPair },
    {
        SlipStreamBikeTriggerCollideInterest, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair, OC_DummyObjPair
    }
};
s32 gNumObjObjColReps;
sExtent *gOpenList;
sOCVar gOC;
sPairList gPairList[3];
s32 gNumExtents;
sExtent gExtent[1024];
sExtent *gOverLapList[1024];
sExtent *gOverLapList2[1024];
sExtent *gOverLapList3[1024];
sObjObjColRep gObjObjColRep[512];
sObjWorldColRep gObjWorldColRep[512];
s32 gNumObjWorldColReps;
sOC *gpActive;
sPair gFuturePairs[512];
bool gSortStaticObjects;
sExtent gSortedStaticExtents[600];
s32 gNumBikesInOpenList;
s32 gNumTriggersInOpenList;
s32 gNumCamerasInOpenList;
s32 gNumWeaponsInOpenList;

/*
================
OC_Init

Nothing to do when the game starts
================
*/
void OC_Init(void)
{
}

/*
================
OC_Term

Nothing to do when the game ends
================
*/
void OC_Term(void)
{
}

/*
================
OC_LvlInit

Forgets all objects and reports of the level before, and allocates the lists of pairs
================
*/
void OC_LvlInit(void)
{
    s32 i;

    gOC.numObjects = 0;
    gOC.pHead = NULL;

    gNumObjObjColReps = 0;
    gNumObjWorldColReps = 0;
    gNumFuturePairs = 0;
    gSoftTime = false;
    gpActive = NULL;

    for (i = 0; i < 3; i++) {
        gPairList[i].pPairs = NULL;
        gPairList[i].maxPairs = 512;
        gPairList[i].numPairs = 0;
        MemBlockAllocLo((memHandle *) &gPairList[i].pPairs, 512 * sizeof(sPair));
    }

    gSortStaticObjects = true;
}

/*
================
OC_LvlTerm

Frees the lists of pairs, and forgets all objects
================
*/
void OC_LvlTerm(void)
{
    s32 i;    // our name

    for (i = 0; i < 3; i++) {
        MemBlockFree((memHandle *) &gPairList[i].pPairs);
    }

    gOC.numObjects = 0;
    gOC.pHead = NULL;
}

/*
================
OC_AddObject

Puts an object at the head of the list of all objects
================
*/
void OC_AddObject(sOC *pObj)
{
    pObj->pPrev = gOC.pHead;
    pObj->pNext = NULL;

    if (gOC.pHead) {
        gOC.pHead->pNext = pObj;
    }
    gOC.pHead = pObj;

    gOC.numObjects++;
}

/*
================
OC_DeleteObject

Takes an object out of the list of all objects
================
*/
void OC_DeleteObject(sOC *pObj)
{
    sOC *pNext = pObj->pNext;
    sOC *pPrev = pObj->pPrev;

    pObj->pNext = pObj->pPrev = NULL;

    if (pNext) {
        pNext->pPrev = pPrev;
    } else {
        gOC.pHead = pPrev;
    }
    if (pPrev) {
        pPrev->pNext = pNext;
    }

    gOC.numObjects--;
}

/*
================
OC_InitBike

Sets what the collision needs of a bike. pSetup's matrix isn't used
================
*/
void OC_InitBike(sOC *pObj, sOC_BikeSetup *pSetup, void *pData)
{
    pObj->pPos = pSetup->pPos;
    pObj->pOldPos = pSetup->pOldPos;
    pObj->radius = pSetup->radius;
    pObj->bWorldDetect = true;
}

/*
================
OC_InitWeapon

Sets what the collision needs of a weapon
================
*/
void OC_InitWeapon(sOC *pObj, sOC_WeaponSetup *pSetup, void *pData)
{
    pObj->pPos = pSetup->pPos;
    pObj->pOldPos = pSetup->pOldPos;
    pObj->radius = pSetup->radius;
    pObj->representation = pSetup->representation;
    pObj->bWorldDetect = pSetup->bWorldDetect;
}

/*
================
OC_InitTrigger

Sets a trigger's position, box and radius after its shape. A trigger isn't tested against the world
================
*/
void OC_InitTrigger(sOC *pObj, sOC_TriggerSetup *pSetup, void *pData)
{
    pObj->pPos = pSetup->pPos;
    pObj->pOldPos = pSetup->pPos;

    switch (((sTrigger *) pData)->type) {
    case TRIGGER_BOX:
        pObj->radius = Vec3_Len(&pSetup->dimBox);

        pObj->min.x = pSetup->pPos->x - pObj->radius;
        pObj->min.y = pSetup->pPos->y - pObj->radius;
        pObj->min.z = pSetup->pPos->z - pObj->radius;

        pObj->max.x = pSetup->pPos->x + pObj->radius;
        pObj->max.y = pSetup->pPos->y + pObj->radius;
        pObj->max.z = pSetup->pPos->z + pObj->radius;
        break;
    case TRIGGER_POLYGON:
        pObj->min = pSetup->poly.min;
        pObj->max = pSetup->poly.max;

        Vec3_Sub(pObj->pPos, &pObj->max, &pObj->min);
        Vec3_Scale(pObj->pPos, 0.5f);
        pObj->radius = Vec3_Len(pObj->pPos);
        Vec3_AddEq(pObj->pPos, &pObj->min);
        break;
    case TRIGGER_SPHERE:
        pObj->radius = pSetup->radius;

        pObj->min.x = pSetup->pPos->x - pObj->radius;
        pObj->min.y = pSetup->pPos->y - pObj->radius;
        pObj->min.z = pSetup->pPos->z - pObj->radius;

        pObj->max.x = pSetup->pPos->x + pObj->radius;
        pObj->max.y = pSetup->pPos->y + pObj->radius;
        pObj->max.z = pSetup->pPos->z + pObj->radius;
        break;
    }

    pObj->bWorldDetect = false;
}

/*
================
OC_InitCamera

Sets what the collision needs of a camera
================
*/
void OC_InitCamera(sOC *pObj, sOC_CameraSetup *pSetup, void *pData)
{
    pObj->pPos = pSetup->pPos;
    pObj->pOldPos = pSetup->pOldPos;
}

/*
================
OC_InitSlipStream

Sets what the collision needs of a slipstream. Nothing in this game makes such an object
================
*/
void OC_InitSlipStream(sOC *pObj, sOC_SlipStreamSetup *pSetup, void *pData)
{
    pObj->pPos = pSetup->pPos;
    pObj->pOldPos = pSetup->pOldPos;
}

/*
================
OC_InitObj

Sets an object after its type, which the caller has entered, and adds it to the list. pSetup is the structure of this type, pData the bike, weapon,
trigger, camera or slipstream itself. An object asks for the types whose bits are in its interestMask; interestType is its own bit
================
*/
void OC_InitObj(sOC *pObj, void *pSetup, void *pData)
{
    pObj->pData = pData;

    switch (pObj->type) {
    case OC_BIKE:
        pObj->interestMask = OC_INTEREST_BIKE | OC_INTEREST_WEAPON | OC_INTEREST_TRIGGER | OC_INTEREST_SLIPSTREAM;
        pObj->interestType = OC_INTEREST_BIKE;
        OC_InitBike(pObj, pSetup, pData);
        break;
    case OC_WEAPON:
        pObj->interestMask = OC_INTEREST_BIKE | OC_INTEREST_WEAPON;
        pObj->interestType = OC_INTEREST_WEAPON;
        OC_InitWeapon(pObj, pSetup, pData);
        break;
    case OC_TRIGGER:
        pObj->interestMask = OC_INTEREST_BIKE | OC_INTEREST_CAMERA;
        pObj->interestType = OC_INTEREST_TRIGGER;
        OC_InitTrigger(pObj, pSetup, pData);
        break;
    case OC_CAMERA:
        pObj->interestMask = OC_INTEREST_TRIGGER;
        pObj->interestType = OC_INTEREST_CAMERA;
        OC_InitCamera(pObj, pSetup, pData);
        break;
    case OC_SLIPSTREAM:
        pObj->interestMask = OC_INTEREST_BIKE;
        pObj->interestType = OC_INTEREST_SLIPSTREAM;
        OC_InitSlipStream(pObj, pSetup, pData);
        break;
    }

    OC_AddObject(pObj);
}

/*
================
OC_Dummy

For two objects whose collision has no effect
================
*/
bool OC_Dummy(sObjObjColRep *pRep)
{
    return false;
}

/*
================
OC_DummyWorld

For an object whose collision with the world has no effect
================
*/
bool OC_DummyWorld(sObjWorldColRep *pRep)
{
    return false;
}

/*
================
OC_DummyObjPair

For two kinds of objects between which there is nothing to ask: the answer is always yes
================
*/
bool OC_DummyObjPair(sOC *pObjA, sOC *pObjB)
{
    return true;
}

/*
================
OC_CompareExtents

For qsort: the order of two extents. The bits of the difference have the sign that qsort wants
================
*/
int OC_CompareExtents(void *pA, void *pB)
{
    f32 diff = (*(sExtent **) pA)->val - (*(sExtent **) pB)->val;    // our name

    return *(int *) &diff;
}

/*
================
OC_Bike_Bike_Collide2

The same as OC_Bike_Bike_Collide with the spheres in their full size, and without a report. Nothing calls it
================
*/
bool OC_Bike_Bike_Collide2(sOC *pA, sOC *pB)
{
    sCycle *pCycleA;
    sCycle *pCycleB;
    bool bCollided = false;
    sControl *pControlA;
    sControl *pControlB;
    s32 a = 0;
    s32 b;
    sVec3 *pOldPosA;
    sVec3 *pNewPosA;
    f32 radiusA;
    sVec3 minA;
    sVec3 maxA;
    sP2Sphere sphA;
    sP2Sphere sphB;
    f32 t = 1.0f;
    f32 tValSmallest = 1.0f;
    s32 collidingSphere[2];
    sVec3 minB[3];
    sVec3 maxB[3];
    sVec3 *pOldPosB[3];
    sVec3 *pNewPosB[3];
    f32 radiusB[3];

    pCycleA = pA->pData;
    pCycleB = pB->pData;

    pControlA = &pCycleA->control;
    pControlB = &pCycleB->control;

    for (b = 0; b < 3; b++) {
        OC_GetControlSphereInfo(pControlB, &pOldPosB[b], &pNewPosB[b], &radiusB[b], b);
        OC_SetExtents(&minB[b], &maxB[b], pOldPosB[b], pNewPosB[b], radiusB[b]);
    }

    for (a = 0; a < 3; a++) {
        OC_GetControlSphereInfo(pControlA, &pOldPosA, &pNewPosA, &radiusA, a);
        OC_SetExtents(&minA, &maxA, pOldPosA, pNewPosA, radiusA);

        sphA.p = *pOldPosA;
        sphA.r = radiusA;
        Vec3_Sub(&sphA.v, pNewPosA, pOldPosA);

        for (b = 0; b < 3; b++) {
            if (ColX_ExtentsOverlap(&minA, &maxA, &minB[b], &maxB[b])) {
                sphB.p = *pOldPosB[b];
                sphB.r = radiusB[b];
                Vec3_Sub(&sphB.v, pNewPosB[b], pOldPosB[b]);

                if (ColX_SphereSphereCollide(&sphA, &sphB, &t)) {
                    if (t < tValSmallest) {
                        bCollided = true;
                        tValSmallest = t;
                        collidingSphere[0] = a;
                        collidingSphere[1] = b;
                    }
                }
            }
        }
    }

    return bCollided;
}

/*
================
OC_Bike_Bike_Collide

Whether two bikes collide in this frame: each of the three spheres of one hull against each of the other, all with half their radius. If the
collision isn't soft, both bikes go back to where they were at the start of the frame. BUG: the place in the report is only the vector from sphere A
to sphere B, times A's radius. The place on sphere A that is worked out from it goes into a local that nothing reads
================
*/
bool OC_Bike_Bike_Collide(sOC *pA, sOC *pB)
{
    sCycle *pCycleA;
    sCycle *pCycleB;
    bool bCollided = false;
    sControl *pControlA;
    sControl *pControlB;
    s32 a;
    s32 b;
    sVec3 pc;
    sVec3 *pOldPosA;
    sVec3 *pNewPosA;
    f32 radiusA;
    sVec3 minA;
    sVec3 maxA;
    sP2Sphere sphA;
    sP2Sphere sphB;
    f32 t = 1.0f;
    f32 tValSmallest = 1.0f;
    s32 collidingSphere[2];
    sVec3 minB[3];
    sVec3 maxB[3];
    sVec3 *pOldPosB[3];
    sVec3 *pNewPosB[3];
    f32 radiusB[3];

    pCycleA = pA->pData;
    pCycleB = pB->pData;

    pControlA = &pCycleA->control;
    pControlB = &pCycleB->control;

    for (b = 0; b < 3; b++) {
        OC_GetControlSphereInfo(pControlB, &pOldPosB[b], &pNewPosB[b], &radiusB[b], b);
        radiusB[b] *= 0.5f;
        OC_SetExtents(&minB[b], &maxB[b], pOldPosB[b], pNewPosB[b], radiusB[b]);
    }

    for (a = 0; a < 3; a++) {
        OC_GetControlSphereInfo(pControlA, &pOldPosA, &pNewPosA, &radiusA, a);
        radiusA *= 0.5f;
        OC_SetExtents(&minA, &maxA, pOldPosA, pNewPosA, radiusA);

        sphA.p = *pOldPosA;
        sphA.r = radiusA;
        Vec3_Sub(&sphA.v, pNewPosA, pOldPosA);

        for (b = 0; b < 3; b++) {
            if (ColX_ExtentsOverlap(&minA, &maxA, &minB[b], &maxB[b])) {
                sphB.p = *pOldPosB[b];
                sphB.r = radiusB[b];
                Vec3_Sub(&sphB.v, pNewPosB[b], pOldPosB[b]);

                if (ColX_SphereSphereCollide(&sphA, &sphB, &t)) {
                    if (t < tValSmallest) {
                        sVec3 pa;
                        sVec3 pb;

                        bCollided = true;
                        tValSmallest = t;
                        collidingSphere[0] = a;
                        collidingSphere[1] = b;

                        Vec3_Scale(&sphA.v, t);
                        Vec3_Scale(&sphB.v, t);
                        Vec3_Add(&pa, &sphA.p, &sphA.v);
                        Vec3_Add(&pb, &sphB.p, &sphB.v);
                        Vec3_Sub(&pc, &pb, &pa);
                        Vec3_Scale(&pc, sphA.r);
                        Vec3_AddEq(&pa, &pc);
                    }
                }
            }
        }
    }

    if (bCollided) {
        sObjObjColRep *pRep;

        OC_CollisionPairSetReportPtrs(pA, pB, &pRep);

        pRep->pObjA = pA;
        pRep->pObjB = pB;
        pRep->timeInTick = tValSmallest;

        if (!BikeBikeCollisionIsSoft(pA, pB)) {
            sCycle *pCycleA = pA->pData;
            sCycle *pCycleB = pB->pData;

            *pA->pPos = *pA->pOldPos;
            *pB->pPos = *pB->pOldPos;
            pCycleA->control.matrix = pCycleA->control.oldMatrix;
            pCycleB->control.matrix = pCycleB->control.oldMatrix;
        }

        ControlInitiateState(pControlA, pControlA->pCurrState);
        ControlInitiateState(pControlB, pControlB->pCurrState);

        pRep->poi = pc;
        return true;
    }

    return false;
}

/*
================
OC_Bike_Weapon_Collide

Whether bike pA and weapon pB collide in this frame. The bike is one sphere. A weapon that isn't one is a ray; the bike then stands still, and the
result is false, though there is a report. Two spheres are moved to where they touch, but not in the test of a pair whose collision is soft
================
*/
bool OC_Bike_Weapon_Collide(sOC *pA, sOC *pB)
{
    f32 t;

    if (pB->representation == 0) {
        sP2Ray r;
        sP2Sphere b;

        b.p = *pA->pOldPos;
        b.r = pA->radius;
        ColX_BuildRay(&r, pB->pOldPos, pB->pPos);

        if (ColX_RaySphereCollide(&r, &b, &t)) {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pRep->timeInTick = t;

            Vec3_Scale(&r.dir, t);
            Vec3_Add(&pRep->poi, &r.s, &r.dir);
        }
    } else {
        sP2Sphere a;
        sP2Sphere b;

        a.p = *pA->pOldPos;
        b.p = *pB->pOldPos;
        a.r = pA->radius;
        b.r = pB->radius;
        Vec3_Sub(&a.v, pA->pPos, pA->pOldPos);
        Vec3_Sub(&b.v, pB->pPos, pB->pOldPos);

        if (ColX_SphereSphereCollide(&a, &b, &t)) {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pRep->timeInTick = t;

            {
                sVec3 v;

                Vec3_Scale(&a.v, t);
                Vec3_Scale(&b.v, t);

                if (gSoftTime) {
                    sVec3 pa;
                    sVec3 pb;

                    Vec3_Add(&pa, &a.v, pA->pOldPos);
                    Vec3_Add(&pb, &b.v, pB->pOldPos);
                    Vec3_Sub(&v, &pa, &pb);
                    Vec3_Normalise(&v);
                    Vec3_Scale(&v, b.r);
                    Vec3_Add(&pRep->poi, &pb, &v);
                } else {
                    Vec3_Add(pA->pPos, &a.v, pA->pOldPos);
                    Vec3_Add(pB->pPos, &b.v, pB->pOldPos);
                    Vec3_Sub(&v, pA->pPos, pB->pPos);
                    Vec3_Normalise(&v);
                    Vec3_Scale(&v, b.r);
                    Vec3_Add(&pRep->poi, pB->pPos, &v);
                }
            }

            return true;
        }
    }

    return false;
}

/*
================
OC_Bike_Trigger_Collide

Whether bike pA went through trigger pB, whose shape decides which test is used. The tests were written for cameras, and need only the way of the
object that moves
================
*/
bool OC_Bike_Trigger_Collide(sOC *pA, sOC *pB)
{
    sTrigger *pTrigger = pB->pData;

    switch (pTrigger->type) {
    case TRIGGER_SPHERE:
        return OC_Trigger_Sphere_Camera_Collide(pB, pA);
    case TRIGGER_BOX:
        return OC_Trigger_Box_Camera_Collide(pB, pA);
    case TRIGGER_POLYGON:
        return OC_Trigger_Polygon_Camera_Collide(pB, pA);
    }

    return false;
}

/*
================
OC_Bike_Camera_Collide

A bike and a camera never collide
================
*/
bool OC_Bike_Camera_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Bike_SlipStream_Collide

Whether the way of slipstream pB goes through the sphere of bike pA, as it stood at the start of the frame
================
*/
bool OC_Bike_SlipStream_Collide(sOC *pA, sOC *pB)
{
    sP2Ray r;
    sP2Sphere a;
    f32 t = 1.0f;

    a.p = *pA->pOldPos;
    a.r = pA->radius;

    ColX_BuildRay(&r, pB->pOldPos, pB->pPos);

    if (ColX_RaySphereCollide(&r, &a, &t)) {
        sObjObjColRep *pRep;

        OC_CollisionPairSetReportPtrs(pA, pB, &pRep);

        pRep->pObjA = pA;
        pRep->pObjB = pB;
        pRep->timeInTick = t;

        Vec3_Scale(&r.dir, t);
        Vec3_Add(&pRep->poi, &r.s, &r.dir);
        return true;
    }

    return false;
}

/*
================
OC_Weapon_Bike_Collide

The same as OC_Bike_Weapon_Collide with the two objects exchanged
================
*/
bool OC_Weapon_Bike_Collide(sOC *pA, sOC *pB)
{
    return OC_Bike_Weapon_Collide(pB, pA);
}

/*
================
OC_Weapon_Weapon_Collide

Whether two weapons collide in this frame, both as spheres. They are moved to where they touch
================
*/
bool OC_Weapon_Weapon_Collide(sOC *pA, sOC *pB)
{
    f32 t;
    sP2Sphere a;
    sP2Sphere b;

    a.p = *pA->pOldPos;
    b.p = *pB->pOldPos;
    a.r = pA->radius;
    b.r = pB->radius;
    Vec3_Sub(&a.v, pA->pPos, pA->pOldPos);
    Vec3_Sub(&b.v, pB->pPos, pB->pOldPos);

    if (ColX_SphereSphereCollide(&a, &b, &t)) {
        sObjObjColRep *pRep;

        OC_CollisionPairSetReportPtrs(pA, pB, &pRep);

        pRep->pObjA = pA;
        pRep->pObjB = pB;
        pRep->timeInTick = t;

        {
            sVec3 v;

            Vec3_Scale(&a.v, t);
            Vec3_Scale(&b.v, t);

            Vec3_Add(pA->pPos, &a.v, pA->pOldPos);
            Vec3_Add(pB->pPos, &b.v, pB->pOldPos);

            Vec3_Sub(&v, pA->pPos, pB->pPos);
            Vec3_Normalise(&v);
            Vec3_Scale(&v, b.r);
            Vec3_Add(&pRep->poi, pB->pPos, &v);
        }

        return true;
    }

    return false;
}

/*
================
OC_Weapon_Trigger_Collide

A weapon and a trigger never collide
================
*/
bool OC_Weapon_Trigger_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Weapon_Camera_Collide

A weapon and a camera never collide
================
*/
bool OC_Weapon_Camera_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Weapon_SlipStream_Collide

A weapon and a slipstream never collide
================
*/
bool OC_Weapon_SlipStream_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Trigger_Bike_Collide

The same as OC_Bike_Trigger_Collide with the two objects exchanged
================
*/
bool OC_Trigger_Bike_Collide(sOC *pA, sOC *pB)
{
    return OC_Bike_Trigger_Collide(pB, pA);
}

/*
================
OC_Trigger_Weapon_Collide

The same as OC_Weapon_Trigger_Collide with the two objects exchanged
================
*/
bool OC_Trigger_Weapon_Collide(sOC *pA, sOC *pB)
{
    return OC_Weapon_Trigger_Collide(pB, pA);
}

/*
================
OC_Trigger_Trigger_Collide

Two triggers never collide
================
*/
bool OC_Trigger_Trigger_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Trigger_Box_Camera_Collide

What camera pB does with trigger pA, a box: in the report's eventType bit 0 says that it comes in, bit 1 that it is inside, bit 2 that it leaves.
False if it is outside all the time
================
*/
bool OC_Trigger_Box_Camera_Collide(sOC *pA, sOC *pB)
{
    sTrigger *pTrigger = pA->pData;
    sTriggerBox *pTriggerBox = pTrigger->pData;
    sVec3 *pBoxPos = pA->pPos;
    sVec3 *pOldPos = pB->pOldPos;
    sVec3 *pNewPos = pB->pPos;
    sVec3 bsOldPos;
    sVec3 bsNewPos;
    sVec3 v;
    sVec3 min;

    min.x = -pTriggerBox->dim.x;
    min.y = -pTriggerBox->dim.y;
    min.z = -pTriggerBox->dim.z;

    Vec3_Sub(&bsOldPos, pOldPos, pBoxPos);
    Vec3_MulMatTransp(&v, &bsOldPos, &pTriggerBox->mat);
    bsOldPos = v;

    Vec3_Sub(&bsNewPos, pNewPos, pBoxPos);
    Vec3_MulMatTransp(&v, &bsNewPos, &pTriggerBox->mat);
    bsNewPos = v;

    if (!ColX_PointWithinExtents(&bsOldPos, &min, &pTriggerBox->dim)) {
        if (ColX_PointWithinExtents(&bsNewPos, &min, &pTriggerBox->dim)) {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pA->pRep = pRep;
            pB->pRep = pRep;

            pRep->poi = *pB->pPos;
            pRep->timeInTick = 1.0f;
            pRep->eventType = TRIGGER_ENTER | TRIGGER_INSIDE;
            return true;
        } else {
            sP2Ray r;
            sVec3 poi;

            ColX_BuildRay(&r, &bsOldPos, &bsNewPos);

            if (ColX_RayBox(&r, &min, &pTriggerBox->dim, &poi) != -1) {
                sObjObjColRep *pRep = OC_NextObjObjReport();

                pRep->pObjA = pA;
                pRep->pObjB = pB;
                pA->pRep = pRep;
                pB->pRep = pRep;

                pRep->poi = poi;
                pRep->timeInTick = 1.0f;
                pRep->eventType = TRIGGER_ENTER | TRIGGER_INSIDE | TRIGGER_LEAVE;
                return true;
            }
        }
    } else {
        sObjObjColRep *pRep = OC_NextObjObjReport();

        pRep->pObjA = pA;
        pRep->pObjB = pB;
        pA->pRep = pRep;
        pB->pRep = pRep;

        pRep->poi = *pB->pPos;
        pRep->timeInTick = 1.0f;

        if (ColX_PointWithinExtents(&bsNewPos, &min, &pTriggerBox->dim)) {
            pRep->eventType = TRIGGER_INSIDE;
        } else {
            pRep->eventType = TRIGGER_LEAVE;
        }
        return true;
    }

    return false;
}

/*
================
OC_Trigger_Polygon_Camera_Collide

Whether object pB goes through trigger pA, a polygon. The report's eventType says that it comes in and leaves
================
*/
bool OC_Trigger_Polygon_Camera_Collide(sOC *pA, sOC *pB)
{
    sP2Ray r;
    sVec3 poi;
    sTrigger *pTrigger = pA->pData;
    sTriggerPoly *pTriggerPoly = pTrigger->pData;

    ColX_BuildRay(&r, pB->pOldPos, pB->pPos);

    if (ColX_RayPolyOld(&r, &pTriggerPoly->poly, &poi)) {
        sObjObjColRep *pRep = OC_NextObjObjReport();

        pRep->pObjA = pA;
        pRep->pObjB = pB;

        pA->pRep = pRep;
        pB->pRep = pRep;

        pRep->poi = poi;
        pRep->timeInTick = 1.0f;
        pRep->eventType = TRIGGER_ENTER | TRIGGER_LEAVE;
        return true;
    }

    return false;
}

/*
================
OC_Trigger_Sphere_Camera_Collide

The same as OC_Trigger_Box_Camera_Collide for a trigger that is a sphere
================
*/
bool OC_Trigger_Sphere_Camera_Collide(sOC *pA, sOC *pB)
{
    f32 rad = pA->radius;
    sVec3 *pTrigPos = pA->pOldPos;
    sVec3 *pOldPos = pB->pOldPos;
    sVec3 *pNewPos = pB->pPos;

    if (!ColX_PointInSphere(pOldPos, pTrigPos, rad)) {
        if (ColX_PointInSphere(pNewPos, pTrigPos, rad)) {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pA->pRep = pRep;
            pB->pRep = pRep;

            pRep->poi = *pB->pPos;
            pRep->timeInTick = 1.0f;
            pRep->eventType = TRIGGER_ENTER | TRIGGER_INSIDE;
            return true;
        } else {
            f32 t;
            sP2Ray r;
            sP2Sphere s;

            s.p = *pTrigPos;
            s.r = rad;
            ColX_BuildRay(&r, pOldPos, pNewPos);

            if (ColX_RaySphereCollide(&r, &s, &t)) {
                sObjObjColRep *pRep = OC_NextObjObjReport();

                pRep->pObjA = pA;
                pRep->pObjB = pB;
                pA->pRep = pRep;
                pB->pRep = pRep;

                pRep->poi = r.e;
                pRep->timeInTick = t;
                pRep->eventType = TRIGGER_ENTER | TRIGGER_INSIDE | TRIGGER_LEAVE;
                return true;
            }
            return false;
        }
    } else {
        if (ColX_PointInSphere(pNewPos, pTrigPos, rad)) {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pA->pRep = pRep;
            pB->pRep = pRep;

            pRep->poi = *pB->pPos;
            pRep->timeInTick = 1.0f;
            pRep->eventType = TRIGGER_INSIDE;
        } else {
            sObjObjColRep *pRep = OC_NextObjObjReport();

            pRep->pObjA = pA;
            pRep->pObjB = pB;
            pA->pRep = pRep;
            pB->pRep = pRep;

            pRep->poi = *pB->pPos;
            pRep->timeInTick = 1.0f;
            pRep->eventType = TRIGGER_LEAVE;
        }
        return true;
    }
}

/*
================
OC_Trigger_Camera_Collide

Whether camera pB went through trigger pA, whose shape decides which test is used
================
*/
bool OC_Trigger_Camera_Collide(sOC *pA, sOC *pB)
{
    sTrigger *pTrigger = pA->pData;

    switch (pTrigger->type) {
    case TRIGGER_SPHERE:
        return OC_Trigger_Sphere_Camera_Collide(pA, pB);
    case TRIGGER_BOX:
        return OC_Trigger_Box_Camera_Collide(pA, pB);
    case TRIGGER_POLYGON:
        return OC_Trigger_Polygon_Camera_Collide(pA, pB);
    }

    return false;
}

/*
================
OC_Trigger_SlipStream_Collide

A trigger and a slipstream never collide
================
*/
bool OC_Trigger_SlipStream_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Camera_Bike_Collide

The same as OC_Bike_Camera_Collide with the two objects exchanged
================
*/
bool OC_Camera_Bike_Collide(sOC *pA, sOC *pB)
{
    return OC_Bike_Camera_Collide(pB, pA);
}

/*
================
OC_Camera_Weapon_Collide

The same as OC_Weapon_Camera_Collide with the two objects exchanged
================
*/
bool OC_Camera_Weapon_Collide(sOC *pA, sOC *pB)
{
    return OC_Weapon_Camera_Collide(pB, pA);
}

/*
================
OC_Camera_Trigger_Collide

The same as OC_Trigger_Camera_Collide with the two objects exchanged
================
*/
bool OC_Camera_Trigger_Collide(sOC *pA, sOC *pB)
{
    return OC_Trigger_Camera_Collide(pB, pA);
}

/*
================
OC_Camera_Camera_Collide

Two cameras never collide
================
*/
bool OC_Camera_Camera_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_Camera_SlipStream_Collide

A camera and a slipstream never collide
================
*/
bool OC_Camera_SlipStream_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_SlipStream_Bike_Collide

The same as OC_Bike_SlipStream_Collide with the two objects exchanged
================
*/
bool OC_SlipStream_Bike_Collide(sOC *pA, sOC *pB)
{
    return OC_Bike_SlipStream_Collide(pB, pA);
}

/*
================
OC_SlipStream_Weapon_Collide

The same as OC_Weapon_SlipStream_Collide with the two objects exchanged
================
*/
bool OC_SlipStream_Weapon_Collide(sOC *pA, sOC *pB)
{
    return OC_Weapon_SlipStream_Collide(pB, pA);
}

/*
================
OC_SlipStream_Trigger_Collide

The same as OC_Trigger_SlipStream_Collide with the two objects exchanged
================
*/
bool OC_SlipStream_Trigger_Collide(sOC *pA, sOC *pB)
{
    return OC_Trigger_SlipStream_Collide(pB, pA);
}

/*
================
OC_SlipStream_Camera_Collide

The same as OC_Camera_SlipStream_Collide with the two objects exchanged
================
*/
bool OC_SlipStream_Camera_Collide(sOC *pA, sOC *pB)
{
    return OC_Camera_SlipStream_Collide(pB, pA);
}

/*
================
OC_SlipStream_SlipStream_Collide

Two slipstreams never collide
================
*/
bool OC_SlipStream_SlipStream_Collide(sOC *pA, sOC *pB)
{
    return false;
}

/*
================
OC_RecomputeExtents

Sets the boxes of all objects but the triggers of the level, which don't move. These were added first, so they are at the end of the list
================
*/
void OC_RecomputeExtents(void)
{
    sOC *pObj = gOC.pHead;
    s32 numToIterate = gOC.numObjects - gScriptTriggerVar.NumTriggers;

    while (numToIterate--) {
        OC_SetObjExtents(pObj);
        pObj = pObj->pPrev;
    }
}

/*
================
OC_InitRecomputeExtents

Sets the boxes of all objects
================
*/
void OC_InitRecomputeExtents(void)
{
    sOC *pObj = gOC.pHead;

    while (pObj) {
        OC_SetObjExtents(pObj);
        pObj = pObj->pPrev;
    }
}

/*
================
OC_AddObjectExtentsToOverlapList

Appends the two ends of an object's box along the axis dim, 0 is x, 1 is y and 2 is z, to gExtent and gOverLapList
================
*/
void OC_AddObjectExtentsToOverlapList(sOC *pObj, s32 dim)
{
    s32 n = gNumExtents;
    sExtent *pExt = &gExtent[n];

    gOverLapList[n] = pExt;
    gOverLapList[n + 1] = &pExt[1];

    pExt->pOpenNext = NULL;
    pExt->pOpenPrev = NULL;
    pExt->pObj = pObj;
    pExt->pMin = NULL;

    pExt[1].pOpenNext = NULL;
    pExt[1].pOpenPrev = NULL;
    pExt[1].pObj = pObj;
    pExt[1].pMin = pExt;

    switch (dim) {
    case 0:
        pExt->val = pObj->min.x;
        pExt[1].val = pObj->max.x;
        break;
    case 1:
        pExt->val = pObj->min.y;
        pExt[1].val = pObj->max.y;
        break;
    case 2:
        pExt->val = pObj->min.z;
        pExt[1].val = pObj->max.z;
        break;
    }

    gNumExtents += 2;
}

/*
================
OC_SortOverlapList

Sorts the ends of the boxes in gOverLapList
================
*/
void OC_SortOverlapList(void)
{
    qsort(gOverLapList, gNumExtents, sizeof(sExtent *), OC_CompareExtents);
}

/*
================
OC_SortOverlapList2

Sorts the ends of the boxes in gOverLapList2
================
*/
void OC_SortOverlapList2(void)
{
    qsort(gOverLapList2, gNumExtents, sizeof(sExtent *), OC_CompareExtents);
}

/*
================
OC_SortOverlapList3

Sorts the ends of the boxes in gOverLapList3
================
*/
void OC_SortOverlapList3(void)
{
    qsort(gOverLapList3, gNumSortedStaticExtents, sizeof(sExtent *), OC_CompareExtents);
}

/*
================
OC_SortAllStaticObjects

Makes gOverLapList3, the ends of the boxes of all triggers of the level along x, in order. As they don't move, once is enough
================
*/
void OC_SortAllStaticObjects(void)
{
    sOC *pObj = gTriggerVar.pLastTriggerOCAdded;
    sExtent *pExt = gSortedStaticExtents;
    sExtent **pExt0 = gOverLapList3;
    sExtent **pExt1 = &gOverLapList3[1];
    s32 i = 0;

    while (pObj) {
        *pExt0 = pExt;
        pExt0 += 2;
        pExt->pOpenNext = pExt->pOpenPrev = NULL;
        pExt->pObj = pObj;
        pExt->pMin = NULL;
        pExt->val = pObj->min.x;
        pExt++;

        *pExt1 = pExt;
        pExt1 += 2;
        pExt->pOpenNext = pExt->pOpenPrev = NULL;
        pExt->pObj = pObj;
        pExt->pMin = pExt - 1;
        pExt->val = pObj->max.x;
        pExt++;

        i += 2;

        pObj = pObj->pPrev;
    }

    gNumSortedStaticExtents = i;
    OC_SortOverlapList3();
}

/*
================
OC_MergeSortStaticObjectsWithDynamics

Merges the sorted ends of the boxes that don't move (gOverLapList3) and of those that do (gOverLapList2) into gOverLapList, and counts them together
================
*/
void OC_MergeSortStaticObjectsWithDynamics(void)
{
    s32 i = 0;
    s32 j = 0;
    s32 k = 0;
    s32 totalExtents = gNumSortedStaticExtents + gNumExtents;
    sExtent **ppExtDest = gOverLapList;
    sExtent **ppExtSrc = gOverLapList2;
    sExtent **ppExtStatic = gOverLapList3;
    s32 numStatic = gNumSortedStaticExtents;    // our name
    s32 numDynamic = gNumExtents;               // our name

    if (j >= numDynamic) {
        while (k < totalExtents) {
            ppExtDest[k++] = ppExtStatic[i++];
        }

        gNumExtents = totalExtents;
        return;
    }

    if (i >= numStatic) {
        while (k < totalExtents) {
            ppExtDest[k++] = ppExtSrc[j++];
        }

        gNumExtents = totalExtents;
        return;
    }

    while (k < totalExtents) {
        if (ppExtStatic[i]->val > ppExtSrc[j]->val) {
            ppExtDest[k++] = ppExtSrc[j++];
            if (j >= numDynamic) {
                while (k < totalExtents) {
                    ppExtDest[k++] = ppExtStatic[i++];
                }
                break;
            }
        } else {
            ppExtDest[k++] = ppExtStatic[i++];
            if (i >= numStatic) {
                while (k < totalExtents) {
                    ppExtDest[k++] = ppExtSrc[j++];
                }
                break;
            }
        }
    }

    gNumExtents = totalExtents;
}

/*
================
OC_DeleteObjOpenList

Takes the box whose greater end is pExt out of the list of open ones, which has the lesser ends
================
*/
void OC_DeleteObjOpenList(sExtent *pExt)
{
    sExtent *pOpenPrev;
    sExtent *pOpenNext;

    pExt = pExt->pMin;

    pOpenPrev = pExt->pOpenPrev;
    pOpenNext = pExt->pOpenNext;

    pExt->pOpenNext = pExt->pOpenPrev = NULL;

    if (pOpenPrev) {
        pOpenPrev->pOpenNext = pOpenNext;
    }
    if (pOpenNext) {
        pOpenNext->pOpenPrev = pOpenPrev;
    } else {
        gOpenList = pOpenPrev;
    }
}

/*
================
OC_AddObjOpenList

Puts the lesser end of a box at the head of the list of open ones
================
*/
void OC_AddObjOpenList(sExtent *pExt)
{
    sExtent *pOpenPrev = gOpenList;

    gOpenList = pExt;

    if (pOpenPrev) {
        pOpenPrev->pOpenNext = pExt;
    }
    pExt->pOpenPrev = pOpenPrev;
    pExt->pOpenNext = NULL;
}

/*
================
OC_IsActiveListReferencingThisObject

Goes through the list of active objects and does nothing with it. Always false. Nothing calls it
================
*/
bool OC_IsActiveListReferencingThisObject(sOC *pObj)
{
    sOC *pT = gpActive;

    while (pT) {
        pT = pT->pActivePrev;
    }

    return false;
}

/*
================
OC_AddObjectToActiveList

Puts an object at the head of the list of those that are in a pair, if it isn't in it
================
*/
void OC_AddObjectToActiveList(sOC *pObj)
{
    sOC *pPrev = gpActive;

    if (pPrev == pObj || pObj->pActiveNext || pObj->pActivePrev) {
        return;
    }

    gpActive = pObj;

    pObj->pActivePrev = pPrev;
    pObj->pActiveNext = NULL;

    if (pPrev) {
        pPrev->pActiveNext = pObj;
    }
}

/*
================
OC_DeleteObjectFromActiveList

Takes an object out of the list of those that are in a pair, if it is in it
================
*/
void OC_DeleteObjectFromActiveList(sOC *pObj)
{
    sOC *pPrev = pObj->pActivePrev;
    sOC *pNext = pObj->pActiveNext;

    if (gpActive == pObj || pNext || pPrev) {
        pObj->pActivePrev = pObj->pActiveNext = NULL;

        if (pPrev) {
            pPrev->pActiveNext = pNext;
        }

        if (pNext) {
            pNext->pActivePrev = pPrev;
        } else {
            gpActive = pPrev;
        }
    }
}

/*
================
OC_AddPair

Adds the objects of two extents as a pair to the list of dimension dim, and to the active objects
================
*/
void OC_AddPair(sExtent *pExtA, sExtent *pExtB, s32 dim)
{
    sPairList *pList = &gPairList[dim];
    sPair *pPair = &pList->pPairs[pList->numPairs++];
    sOC *pObjA = pExtA->pObj;
    sOC *pObjB = pExtB->pObj;

    pPair->pObjA = pObjA;
    pPair->pObjB = pObjB;

    pObjA->pLastPair[dim] = pPair;
    pObjB->pLastPair[dim] = pPair;

    OC_AddObjectToActiveList(pObjA);
    OC_AddObjectToActiveList(pObjB);
}

/*
================
OC_ExtentLoopOverSortedList

Makes the list of pairs of dimension dim. gOverLapList has the ends of all boxes along this axis, in order: at its lesser end a box is opened and is
paired with the open ones that are of interest to it, at its greater end it is closed
================
*/
void OC_ExtentLoopOverSortedList(s32 dim)
{
    sExtent **ppExt = gOverLapList;
    sExtent *pExt;
    s32 i = gNumExtents;
    s32 *pNumInOpenList[4] = { &gNumBikesInOpenList, &gNumWeaponsInOpenList, &gNumTriggersInOpenList, &gNumCamerasInOpenList };
    sOC *pObj;

    *pNumInOpenList[0] = 0;
    *pNumInOpenList[1] = 0;
    *pNumInOpenList[2] = 0;
    *pNumInOpenList[3] = 0;

    while (i--) {
        pExt = *ppExt;
        pObj = pExt->pObj;

        if (pExt->pMin) {
            OC_DeleteObjOpenList(pExt);
            (*pNumInOpenList[pObj->type])--;

            if (pObj->numInterests == 0) {
                OC_DeleteObjectFromActiveList(pObj);
            }
        } else {
            OC_AddObjOpenList(pExt);

            switch (pObj->type) {
            case OC_TRIGGER:
                (*pNumInOpenList[OC_TRIGGER])++;
                if (*pNumInOpenList[OC_BIKE] || *pNumInOpenList[OC_CAMERA]) {
                    OC_PairNewestWithOpenList(dim);
                }
                break;
            case OC_CAMERA:
                (*pNumInOpenList[OC_CAMERA])++;
                if (*pNumInOpenList[OC_TRIGGER]) {
                    OC_PairNewestWithOpenList(dim);
                }
                break;
            case OC_BIKE:
                (*pNumInOpenList[OC_BIKE])++;
                if (*pNumInOpenList[OC_TRIGGER] || *pNumInOpenList[OC_BIKE] || *pNumInOpenList[OC_WEAPON]) {
                    OC_PairNewestWithOpenList(dim);
                }
                break;
            case OC_WEAPON:
                (*pNumInOpenList[OC_WEAPON])++;
                if (*pNumInOpenList[OC_BIKE]) {
                    OC_PairNewestWithOpenList(dim);
                }
                break;
            }
        }
        ppExt++;
    }
}

/*
================
OC_ResetAllStaticObjects

Forgets what the last frame has entered in the triggers of the level
================
*/
void OC_ResetAllStaticObjects(void)
{
    sOC *pObj;

    pObj = gTriggerVar.pLastTriggerOCAdded;

    while (pObj) {
        pObj->pRep = NULL;
        pObj->pActiveNext = pObj->pActivePrev = NULL;
        pObj->numInterests = 0;
        pObj = pObj->pPrev;
    }
}

/*
================
OC_ResetAndAddAllDynamicObjects

Forgets what the last frame has entered in the objects that move, and puts the ends of their boxes along x into gOverLapList2
================
*/
void OC_ResetAndAddAllDynamicObjects(void)
{
    s32 numToIterate = gOC.numObjects - gScriptTriggerVar.NumTriggers;
    sExtent *pExt = gExtent;
    sExtent **pExt0 = gOverLapList2;
    sExtent **pExt1 = &gOverLapList2[1];
    sOC *pObj = gOC.pHead;

    gNumExtents = numToIterate * 2;

    while (numToIterate--) {
        pObj->pRep = NULL;
        pObj->pActiveNext = pObj->pActivePrev = NULL;
        pObj->numInterests = 0;

        *pExt0 = pExt;
        pExt0 += 2;
        pExt->pOpenNext = pExt->pOpenPrev = NULL;
        pExt->pObj = pObj;
        pExt->pMin = NULL;
        pExt->val = pObj->min.x;
        pExt++;

        *pExt1 = pExt;
        pExt1 += 2;
        pExt->pOpenNext = pExt->pOpenPrev = NULL;
        pExt->pObj = pObj;
        pExt->pMin = pExt - 1;
        pExt->val = pObj->max.x;
        pExt++;

        pObj = pObj->pPrev;
    }
}

/*
================
OC_FastMultiDimensionalSortExtents

Finds the pairs of objects whose boxes overlap: along x first, then along z only those that are in a pair, and then along y. The lists of pairs are
in gPairList
================
*/
void OC_FastMultiDimensionalSortExtents(void)
{
    sOC *pObj;

    gNumExtents = 0;
    gOpenList = NULL;
    gpActive = NULL;

    if (gSortStaticObjects) {
        gSortStaticObjects = false;
        OC_SortAllStaticObjects();
        OC_InitRecomputeExtents();
    }

    OC_ResetAllStaticObjects();
    OC_ResetAndAddAllDynamicObjects();
    OC_SortOverlapList2();
    OC_MergeSortStaticObjectsWithDynamics();
    OC_ExtentLoopOverSortedList(0);

    if (gPairList[0].numPairs) {
        gNumExtents = 0;
        gOpenList = NULL;

        pObj = gpActive;
        while (pObj) {
            pObj->numInterests = 0;
            OC_AddObjectExtentsToOverlapList(pObj, 2);
            pObj = pObj->pActivePrev;
        }

        OC_SortOverlapList();
        OC_ExtentLoopOverSortedList(2);

        if (gPairList[2].numPairs) {
            gNumExtents = 0;
            gOpenList = NULL;

            pObj = gpActive;
            while (pObj) {
                pObj->numInterests = 0;
                OC_AddObjectExtentsToOverlapList(pObj, 1);
                pObj = pObj->pActivePrev;
            }

            OC_SortOverlapList();
            OC_ExtentLoopOverSortedList(1);
        }
    }
}

/*
================
OC_IsPairInPairList

Whether a list has a pair of the same two objects
================
*/
bool OC_IsPairInPairList(sPair *pPair, sPairList *pList)
{
    sPair *pListItem = pList->pPairs;
    s32 i = pList->numPairs;

    while (i--) {
        if (OC_PairsAreEqual(pListItem++, pPair)) {
            return true;
        }
    }
    return false;
}

/*
================
OC_InterObjectDetect

Finds the objects whose boxes overlap in all three dimensions, and tests them for a collision. Those whose collision is soft wait for
OC_ProcessFuturePairs
================
*/
void OC_InterObjectDetect(tTime time)
{
    sPairList *pList = gPairList;

    LOST_MACRO();    // something stood here that left no code

    pList[0].numPairs = pList[1].numPairs = pList[2].numPairs = 0;
    gNumFuturePairs = 0;

    OC_FastMultiDimensionalSortExtents();

    {
        s32 i = pList[1].numPairs;
        sPair *pPair = pList[1].pPairs;

        while (i--) {
            sOC *pObjA = pPair->pObjA;
            sOC *pObjB = pPair->pObjB;

            if (OC_PairsAreEqual(pObjA->pLastPair[2], pPair) || OC_PairsAreEqual(pObjB->pLastPair[2], pPair)
                    || OC_IsPairInPairList(pPair, &pList[2])) {
                if (OC_PairsAreEqual(pObjA->pLastPair[0], pPair) || OC_PairsAreEqual(pObjB->pLastPair[0], pPair)
                        || OC_IsPairInPairList(pPair, &pList[0])) {
                    if (!(*OC_IsCollisionSoft[pObjA->type][pObjB->type])(pObjA, pObjB)) {
                        if ((*OC_Collide[pObjA->type][pObjB->type])(pObjA, pObjB)) {
                            pObjA->pRep->time = time;
                        }
                    } else {
                        OC_AddFuturePair(pObjA, pObjB);
                    }
                }
            }

            pPair++;
        }
    }
}

/*
================
OC_ParseObjObjCollisionReports

Gives each collision between two objects to the function for their types. time isn't used
================
*/
void OC_ParseObjObjCollisionReports(tTime time)
{
    sObjObjColRep *pRep = gObjObjColRep;
    s32 i = gNumObjObjColReps;

    while (i--) {
        (*OC_PostObjObjCollisionProcess[pRep->pObjA->type][pRep->pObjB->type])(pRep++);
    }
}

/*
================
OC_ParseObjWorldCollisionReports

Gives each collision with the world to the function for the object's type. time isn't used
================
*/
void OC_ParseObjWorldCollisionReports(tTime time)
{
    sObjWorldColRep *pRep = gObjWorldColRep;
    s32 i = gNumObjWorldColReps;

    while (i--) {
        (*OC_PostObjWorldCollisionProcess[pRep->pObj->type])(pRep++);
    }
}

/*
================
OC_CollisionPairSetReportPtrs

The report that the collision of pA and pB is to be written into. If one of them has collided already, its report is used again; a second one, and
those of collisions with the world, don't count any more
================
*/
void OC_CollisionPairSetReportPtrs(sOC *pA, sOC *pB, sObjObjColRep **ppRep)
{
    if (pA->pWorldRep) {
        OC_WorldReportSetInvalid(pA->pWorldRep);
        pA->pWorldRep = NULL;
    }
    if (pB->pWorldRep) {
        OC_WorldReportSetInvalid(pB->pWorldRep);
        pB->pWorldRep = NULL;
    }

    if (pA->pRep) {
        *ppRep = pA->pRep;

        if (pB->pRep) {
            OC_ReportSetInvalid(pB->pRep);
        }
        pB->pRep = *ppRep;
    } else if (pB->pRep) {
        *ppRep = pB->pRep;
        pA->pRep = *ppRep;
    } else {
        *ppRep = OC_NextObjObjReport();
        pA->pRep = *ppRep;
        pB->pRep = *ppRep;
    }
}

/*
================
OC_ReportSetInvalid

Marks the report of a collision between two objects as one that doesn't count
================
*/
void OC_ReportSetInvalid(sObjObjColRep *pRep)
{
    pRep->timeInTick = -1.0f;
}

/*
================
OC_WorldReportSetInvalid

Marks the report of a collision with the world as one that doesn't count
================
*/
void OC_WorldReportSetInvalid(sObjWorldColRep *pRep)
{
    pRep->timeInTick = -1.0f;
}

/*
================
OC_ReportIsValid

Whether the report of a collision between two objects counts
================
*/
bool OC_ReportIsValid(sObjObjColRep *pRep)
{
    return pRep->timeInTick >= 0.0f;
}

/*
================
OC_WorldReportIsValid

Whether the report of a collision with the world counts
================
*/
bool OC_WorldReportIsValid(sObjWorldColRep *pRep)
{
    return pRep->timeInTick >= 0.0f;
}

/*
================
OC_WorldDetect

Tests all objects but the triggers of the level against the world. time isn't used
================
*/
void OC_WorldDetect(tTime time)
{
    sOC *pObj = gOC.pHead;
    s32 numToIterate = gOC.numObjects - gScriptTriggerVar.NumTriggers;

    gNumObjWorldColReps = 0;

    while (numToIterate--) {
        pObj->pWorldRep = NULL;
        OC_WorldDetectObj(pObj);
        pObj = pObj->pPrev;
    }
}

/*
================
OC_GetControlSphereInfo

Where sphere i of a bike's hull was and is, and how large it is
================
*/
void OC_GetControlSphereInfo(sControl *pControl, sVec3 **ppOldPos, sVec3 **ppNewPos, f32 *pRadius, s32 i)
{
    *ppOldPos = &pControl->pPrevState->collisionHull[i].position;
    *ppNewPos = &pControl->pCurrState->collisionHull[i].position;
    *pRadius = pControl->pCurrState->collisionHull[i].radius;
}

/*
================
OC_WorldDetectBike

Tests the three spheres of a bike's hull against the world. On a collision the bike goes back to where it was at the start of the frame
================
*/
void OC_WorldDetectBike(sOC *pObj)
{
    sOTNodeList *pNodeList = &gNodeList;
    sPolyList *pPolyList = &gPolyList;    // our name
    sPolyList *pPolyList2 = &gPolyList2;
    sCycle *pCycle = pObj->pData;
    sControl *pControl = &pCycle->control;
    sP2Sphere sph;
    f32 t = 1.0f;
    f32 radius;
    s32 i;
    sP2Poly *pP;
    sVec3 *pOldPos;
    sVec3 *pNewPos;
    sVec3 min = { FLT_MAX, FLT_MAX, FLT_MAX };
    sVec3 max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
    f32 tValSmallest = 1.0f;
    sP2Poly *pNearestPoly = NULL;
    s32 collidingSphere = -1;

    if (pControl->material == 0 && pControl->materialRear == 0) {
        return;
    }

    ColX_BuildApproxResidentPolysFilterBike(pPolyList, pNodeList, &pObj->min, &pObj->max, gpOctTree->pNodes);

    for (i = 0; i < 3; i++) {
        OC_GetControlSphereInfo(pControl, &pOldPos, &pNewPos, &radius, i);

        ColX_GetSphereExtents(pOldPos, pNewPos, radius, &min, &max);

        ColX_BuildApproxResidentPolysFromList(pPolyList, pPolyList2, &min, &max);

        sph.p = *pOldPos;
        sph.r = radius;
        Vec3_Sub(&sph.v, pNewPos, pOldPos);

        if (ColX_SphereCollideWithPolyList(&sph, pPolyList2, &t, &pP)) {
            if (t < tValSmallest) {
                tValSmallest = t;
                pNearestPoly = pP;
                collidingSphere = i;
            }
        }
    }

    if (pNearestPoly) {
        sObjWorldColRep *pRep = OC_NextObjWorldReport();

        pObj->pWorldRep = pRep;

        OC_GetControlSphereInfo(pControl, &pOldPos, &pNewPos, &radius, collidingSphere);

        *pObj->pPos = *pObj->pOldPos;

        pRep->pObj = pObj;
        pRep->timeInTick = tValSmallest;
        pRep->poi = *pOldPos;
        pRep->pPoly = pNearestPoly;

        pControl->collidingSphere = collidingSphere;
    }
}

/*
================
OC_WorldDetectStaticBike

Finds the polygons near a bike and goes through the spheres of its hull, but tests nothing. Nothing calls it
================
*/
void OC_WorldDetectStaticBike(sOC *pObj)
{
    sOTNodeList *pNodeList = &gNodeList;    // our name
    sPolyList *pPolyList = &gPolyList;    // our name
    sCycle *pCycle = pObj->pData;
    sControl *pControl = &pCycle->control;
    sP2Sphere sph;
    f32 radius;
    s32 i;
    sVec3 *pOldPos;
    sVec3 *pNewPos;
    sVec3 min = { pObj->pOldPos->x - pObj->radius, pObj->pOldPos->y - pObj->radius, pObj->pOldPos->z - pObj->radius };
    sVec3 max = { pObj->pOldPos->x + pObj->radius, pObj->pOldPos->y + pObj->radius, pObj->pOldPos->z + pObj->radius };

    ColX_BuildApproxResidentPolysFilterBike(pPolyList, pNodeList, &min, &max, gpOctTree->pNodes);

    for (i = 0; i < 3; i++) {
        OC_GetControlSphereInfo(pControl, &pOldPos, &pNewPos, &radius, i);

        sph.p = *pOldPos;
        sph.r = radius;
    }
}

/*
================
OC_WorldDetectWeapon

Tests a weapon against the world, as a ray or as a sphere. On a collision it is moved to where it hits
================
*/
void OC_WorldDetectWeapon(sOC *pObj)
{
    sOTNodeList *pNodeList = &gNodeList;
    sPolyList *pPolyList = &gPolyList;

    if (pObj->representation == 0) {
        sP2Ray ray;
        sP2Poly *pP;

        ColX_BuildRay(&ray, pObj->pOldPos, pObj->pPos);

        pP = ColX_FoolProofRayCastHandlesOW(&ray, gpOctTree->pNodes);
        if (pP) {
            sObjWorldColRep *pRep = OC_NextObjWorldReport();

            pObj->pWorldRep = pRep;

            *pObj->pPos = ray.e;

            pRep->pObj = pObj;
            pRep->timeInTick = 0.0f;
            pRep->poi = ray.e;
            pRep->pPoly = pP;
        }
    } else {
        sP2Sphere sph;
        f32 t = 1.0f;
        sP2Poly *pP;

        ColX_BuildApproxResidentPolys(pPolyList, pNodeList, &pObj->min, &pObj->max, gpOctTree->pNodes);

        sph.r = pObj->radius;
        sph.p = *pObj->pOldPos;
        Vec3_Sub(&sph.v, pObj->pPos, pObj->pOldPos);

        if (ColX_SphereCollideWithPolyList(&sph, pPolyList, &t, &pP)) {
            sObjWorldColRep *pRep = OC_NextObjWorldReport();

            pObj->pWorldRep = pRep;

            Vec3_Scale(&sph.v, t);
            Vec3_Add(pObj->pPos, pObj->pOldPos, &sph.v);

            pRep->pObj = pObj;
            pRep->timeInTick = t;
            pRep->poi = *pObj->pPos;
            pRep->pPoly = pP;
        }
    }
}

/*
================
OC_WorldDetectObj

Tests a bike or a weapon against the world. One that was outside the world at the start of the frame goes to a function of its own
================
*/
void OC_WorldDetectObj(sOC *pObj)
{
    switch (pObj->type) {
    case OC_BIKE:
        if (!ColX_IsPositionInWorld(pObj->pOldPos)) {
            BikeOutsideWorldHandler(pObj);
        } else {
            if (pObj->bWorldDetect) {
                OC_WorldDetectBike(pObj);
            }
        }
        break;
    case OC_WEAPON:
        if (!ColX_IsPositionInWorld(pObj->pOldPos)) {
            WeaponOutsideWorldHandler(pObj);
        } else {
            if (pObj->bWorldDetect) {
                OC_WorldDetectWeapon(pObj);
            }
        }
        break;
    case OC_TRIGGER:
        break;
    }
}

/*
================
OC_NextObjObjReport

The next free report of a collision between two objects. Nothing checks whether one of the 512 is left
================
*/
sObjObjColRep *OC_NextObjObjReport(void)
{
    return &gObjObjColRep[gNumObjObjColReps++];
}

/*
================
OC_NextObjWorldReport

The next free report of a collision with the world. Nothing checks whether one of the 512 is left
================
*/
sObjWorldColRep *OC_NextObjWorldReport(void)
{
    return &gObjWorldColRep[gNumObjWorldColReps++];
}

/*
================
OC_AddFuturePair

Keeps two objects whose collision is soft, for OC_ProcessFuturePairs
================
*/
void OC_AddFuturePair(sOC *pA, sOC *pB)
{
    sPair *pPair = &gFuturePairs[gNumFuturePairs++];

    pPair->pObjA = pA;
    pPair->pObjB = pB;
}

/*
================
OC_ProcessFuturePairs

Tests the pairs of OC_AddFuturePair, with gSoftTime set, and forgets them
================
*/
void OC_ProcessFuturePairs(tTime time)
{
    s32 i = gNumFuturePairs;
    sPair *pPair = gFuturePairs;

    gSoftTime = true;

    while (i--) {
        OC_CollideFuturePair(pPair++, time);
    }

    gSoftTime = false;
    gNumFuturePairs = 0;
}
