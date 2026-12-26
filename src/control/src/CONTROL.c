// CONTROL.c -- the physics of the bikes: what the player steers, speed, position on the track and the way the bike leans

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "control/inc/control.h"
#include "xg3/inc/cycle.h"

sVec3 gWorldGravity = { 0.0f, -0.0009999999f, 0.0f };
sPolynomial gDragPoly = { 1, { } };
sPolynomial gThrustPoly = { 1, { } };
sControlDef gBasicBikeDef = {
    {
        { { 0.0f, 0.4f, 1.0f }, 0.4f }, { { 0.0f, 0.4f, -1.0f }, 0.4f },
        {
            { { 0.0f, 0.4f, 1.0f }, 0.39f },
            { { 0.0f, 0.4f, -1.0f }, 0.39f },
            { { 0.0f, 0.8f, 0.0f }, 0.6f }
        }
    }
};
u32 gEnableCollisionReport = 0;
u32 gReportLimit = 256;
sControlType gBikeModels[] = {
    { 240.0f, 1.78f, 0.96f, 0.009f, { 0.034f, 0.025f }, 1.43f, 0.3f, 0.66f, 0.07f, 0.99f, 0.5f, 0.0004f },
    { 249.0f, 1.7f, 0.96f, 0.009f, { 0.034f, 0.025f }, 1.42f, 0.3f, 0.66f, 0.07f, 0.99f, 0.5f, 0.0004f },
    { 257.0f, 1.6f, 0.96f, 0.009f, { 0.034f, 0.025f }, 1.41f, 0.3f, 0.66f, 0.07f, 0.99f, 0.5f, 0.0004f },
    { 264.0f, 1.51f, 0.96f, 0.009f, { 0.034f, 0.025f }, 1.41f, 0.3f, 0.66f, 0.07f, 0.99f, 0.5f, 0.0004f },
    { 280.0f, 1.42f, 0.96f, 0.009f, { 0.034f, 0.025f }, 1.3f, 0.3f, 0.66f, 0.07f, 0.99f, 0.5f, 0.0004f },
    { 288.0f, 1.32f, 0.96f, 0.009f, { 0.035f, 0.025f }, 1.3f, 0.3f, 0.66f, 0.07f, 0.98f, 0.5f, 0.0004f },
    { 295.0f, 1.24f, 0.96f, 0.009f, { 0.035f, 0.025f }, 1.3f, 0.3f, 0.66f, 0.07f, 0.98f, 0.5f, 0.0004f },
    { 300.0f, 1.2f, 0.96f, 0.009f, { 0.035f, 0.025f }, 1.28f, 0.3f, 0.65f, 0.07f, 0.97f, 0.5f, 0.0004f },
    { 318.0f, 1.16f, 0.96f, 0.0091f, { 0.034f, 0.025f }, 1.27f, 0.3f, 0.64f, 0.07f, 0.97f, 0.5f, 0.0004f },
    { 335.0f, 1.02f, 0.96f, 0.0091f, { 0.034f, 0.025f }, 1.27f, 0.3f, 0.64f, 0.07f, 0.96f, 0.5f, 0.0004f },
    { 352.0f, 0.955f, 0.96f, 0.0091f, { 0.0336f, 0.025f }, 1.25f, 0.3f, 0.63f, 0.07f, 0.96f, 0.5f, 0.0004f },
    { 369.0f, 0.81f, 0.96f, 0.0092f, { 0.0339f, 0.025f }, 1.24f, 0.3f, 0.63f, 0.07f, 0.95f, 0.5f, 0.0004f },
    { 400.0f, 0.71f, 0.978f, 0.0094f, { 0.0339f, 0.026f }, 1.21f, 0.3f, 0.63f, 0.07f, 0.94f, 0.5f, 0.0004f },
    { 411.0f, 0.666f, 0.98f, 0.0094f, { 0.0336f, 0.027f }, 1.2f, 0.3f, 0.62f, 0.07f, 0.94f, 0.5f, 0.0004f },
    { 424.0f, 0.47f, 1.0f, 0.0095f, { 0.0333f, 0.027f }, 1.19f, 0.3f, 0.62f, 0.07f, 0.94f, 0.5f, 0.0004f },
    { 437.0f, 0.4f, 1.2f, 0.0095f, { 0.0333f, 0.027f }, 1.19f, 0.3f, 0.61f, 0.07f, 0.94f, 0.5f, 0.0004f },
    { 460.0f, 0.35f, 1.21f, 0.0099f, { 0.0335f, 0.027f }, 1.125f, 0.3f, 0.59f, 0.07f, 0.9f, 0.5f, 0.0004f },
    { 471.0f, 0.33f, 1.21f, 0.01f, { 0.0335f, 0.027f }, 1.125f, 0.3f, 0.59f, 0.07f, 0.89f, 0.5f, 0.0004f },
    { 488.0f, 0.31f, 1.21f, 0.011f, { 0.0335f, 0.027f }, 1.127f, 0.3f, 0.59f, 0.07f, 0.89f, 0.5f, 0.0004f },
    { 1352.0f, 0.1f, 15.0f, 0.01f, { 0.0335f, 0.027f }, 1.127f, 0.3f, 0.59f, 0.07f, 0.88f, 0.5f, 0.0004f }
};
f32 allExponents[19] = {
    1e-09f, 1e-08f, 1e-07f, 1e-06f, 1e-05f, 0.0001f, 0.001f, 0.01f, 0.1f, 1.0f, 10.0f, 100.0f, 1000.0f, 10000.0f,
    100000.0f, 1000000.0f, 10000000.0f, 100000000.0f, 1000000000.0f
};
u32 positiveIntegers[10] = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000 };
static u32 singleInit = 0;
sGraphHeader *gpDragGraph;
sGraphHeader *gpThrustGraph;

sControlClass gControlClass;

/*
================
ControlInit

Sets up the bikes' physics, without a bike yet. The limit of the speed, gravity and what belongs to jumps are only set the first time
================
*/
void ControlInit(void)
{
    sControlClass *pClass = &gControlClass;

    printf("Control init\n");

    pClass->pHead = NULL;
    pClass->disablePhysics = 0;
    pClass->suspensionDamp = 0.8f;
    pClass->suspensionSpring = 0.001f;
    pClass->suspensionLimit = 0.001f;

    if (!singleInit) {
        pClass->speedLimit = 12.0f;
        pClass->trackGravityScale = 10.0f;
        pClass->snapToGroundHeight = 3.5f;
        pClass->jumpDetectTime = 20;
    }

    pClass->collisionBestCase = 0.98f;
    pClass->collisionWorstCase = 0.85f;
    pClass->shieldLossBestCase = 0.0f;
    pClass->shieldLossWorstCase = 15.0f;
    pClass->shieldBoostCost = 0.8f;
    pClass->speedoScale = 1.68f;
    pClass->boostPower = 1.5f;
    pClass->physicsEditorEnabled = 0;
    pClass->physicsEditorDebounce = 0;
    pClass->physicsEditorSubSection = -1;
    pClass->physicsEditorHeld = 0;

    singleInit = 1;
}

/*
================
ControlTerm

Ends the physics of all bikes, and sets the values for wheelies back
================
*/
void ControlTerm(void)
{
    sControlClass *pClass = &gControlClass;

    pClass->pHead = NULL;
    pClass->disablePhysics = 1;

    pClass->wheelyAcceleration = 0.0f;
    pClass->wheelyAttack = 0.02f;
    pClass->wheelyDecay = 0.1f;
    pClass->wheelyScale = 0.5f;
}

/*
================
ControlProcess

Moves the bikes on by one frame: first their inputs, then their speeds, then their directions. Does nothing while the physics are turned off
================
*/
void ControlProcess(u32 time)
{
    sControlClass *pClass = &gControlClass;
    sControl *pControl = pClass->pHead;

    if (pClass->disablePhysics) {
        return;
    }

    while (pControl != NULL) {
        if (!pClass->disableInputs) {
            UpdateInputs(pControl, time);
        }

        if (!pClass->disableMovements) {
            UpdateVelocity(pControl);
        }

        if (!pClass->disableRotations) {
            UpdateMatrix(pControl);
        }

        pControl = pControl->pNext;
    }
}

/*
================
ControlEngage

Puts a bike into the list of those that the physics move
================
*/
void ControlEngage(sControl *pControl)
{
    sControlClass *pClass = &gControlClass;    // our name

    pControl->pNext = pClass->pHead;
    pClass->pHead = pControl;
}

/*
================
ControlDisengage

Takes a bike out of the list of those that the physics move
================
*/
void ControlDisengage(sControl *pControl)
{
    sControl **pPointer = &gControlClass.pHead;

    while (*pPointer != NULL) {
        if (*pPointer == pControl) {
            *pPointer = (*pPointer)->pNext;
            pControl->pNext = NULL;
            return;
        }

        pPointer = &(*pPointer)->pNext;
    }
}

/*
================
ControlCheckEmbedded

Looks to both sides of the front wheel whether it sticks in a wall. If it does, pVel gets the movement that brings it out, and pProblemPoly the
polygon of the wall
================
*/
void ControlCheckEmbedded(sVec3 *pVel, sControl *pControl)
{
    sP2Ray r;
    sP2Poly *pPoly;
    f32 dotp;
    sVec3 myVec;

    r.s = pControl->pCurrState->frontWheel.position;
    r.e = r.s;
    r.e.x += pControl->matrix.Xx;
    r.e.y += pControl->matrix.Xy;
    r.e.z += pControl->matrix.Xz;
    Vec3_Copy(&r.dir, (sVec3 *) &pControl->matrix.Xx);

    pPoly = ColX_FoolProofRayCastHandlesOW(&r, gpOctTree->pNodes);

    if (pPoly) {
        if (pPoly->mat == 2) {
            Vec3_Sub(&myVec, &r.e, &r.s);
            dotp = Vec3_Len(&myVec);
            if (dotp < pControl->pCurrState->frontWheel.radius) {
                Vec3_ScaleAdd(pVel, (sVec3 *) &pControl->matrix.Xx, dotp - pControl->pCurrState->frontWheel.radius);
                pControl->pProblemPoly = pPoly;
            }
        }
    } else {
        r.s = pControl->pCurrState->frontWheel.position;
        r.e = r.s;
        r.e.x -= pControl->matrix.Xx;
        r.e.y -= pControl->matrix.Xy;
        r.e.z -= pControl->matrix.Xz;
        Vec3_Copy(&r.dir, (sVec3 *) &pControl->matrix.Xx);

        pPoly = ColX_FoolProofRayCastHandlesOW(&r, gpOctTree->pNodes);

        if (pPoly) {
            if (pPoly->mat == 2) {
                Vec3_Sub(&myVec, &r.e, &r.s);
                dotp = Vec3_Len(&myVec);
                if (dotp < pControl->pCurrState->frontWheel.radius) {
                    Vec3_ScaleAdd(pVel, (sVec3 *) &pControl->matrix.Xx, pControl->pCurrState->frontWheel.radius - dotp);
                    pControl->pProblemPoly = pPoly;
                }
            }
        }
    }
}

/*
================
ControlKeepWheelAboveGround

Keeps a wheel above the track: looks down from it for the ground and notes its polygon, its material and its distance, and how long the bike has
been in the air. A bike that lands on a wall after more than ten frames in the air is destroyed
================
*/
void ControlKeepWheelAboveGround(sControlSphere *pWheel, sControl *pControl)
{
    sP2Ray r;
    sVec3 impact;
    sP2Poly *pPoly;
    sP2Poly *pLastPoly;
    f32 dotp;
    u32 isFront;
    u32 material;

    material = 99;
    if (pWheel == &pControl->pCurrState->frontWheel) {
        isFront = 1;
        pLastPoly = pControl->pFrontPoly;
    } else {
        isFront = 0;
        pLastPoly = pControl->pBackPoly;
    }

    r.s = pWheel->position;
    r.e = r.s;
    if (pControl->timeInAir < gControlClass.jumpDetectTime * 2) {
        r.e.x += -pControl->matrix.Yx * gControlClass.snapToGroundHeight;
        r.e.y += -pControl->matrix.Yy * gControlClass.snapToGroundHeight;
        r.e.z += -pControl->matrix.Yz * gControlClass.snapToGroundHeight;
    } else {
        r.e.x += -pControl->matrix.Yx * (pWheel->radius * 1.5f);
        r.e.y += -pControl->matrix.Yy * (pWheel->radius * 1.5f);
        r.e.z += -pControl->matrix.Yz * (pWheel->radius * 1.5f);
    }

    r.s.x += pControl->matrix.Yx * 1.5f;
    r.s.y += pControl->matrix.Yy * 1.5f;
    r.s.z += pControl->matrix.Yz * 1.5f;
    Vec3_Sub(&r.dir, &r.e, &r.s);

    pPoly = ColX_FoolProofRayCastHandlesOWNoRespawn(&r, gpOctTree->pNodes);

    if (pPoly) {
        material = pPoly->mat;
        if (material == 2 && pControl->timeInAir > 10) {
            pControl->pCycle->gameFlow.bInvincible = false;
            CycleKill(pControl->pCycle);
        }

        if (!isFront && pControl->timeInAir > 0) {
            pControl->speed = MAXF(pControl->speed, 0.1f);
        }

        pControl->timeInAir = 0;
        if (pControl->pCycle->jumpState != JUMP_ALLOWED) {
            pControl->pCycle->jumpState = JUMP_NOT_ALLOWED;
        }
    } else {
        pControl->timeInAir++;
    }

    if (pPoly && material < 2) {
        Vec3_Sub(&impact, &r.e, &pWheel->position);
        dotp = Vec3_Dot(&impact, &pPoly->n);

        pWheel->position.x += (pWheel->radius + dotp) * pPoly->n.x;
        pWheel->position.y += (pWheel->radius + dotp) * pPoly->n.y;
        pWheel->position.z += (pWheel->radius + dotp) * pPoly->n.z;

        if (isFront) {
            pControl->frontTrackOffset = dotp;
        } else {
            pControl->backTrackOffset = dotp;
        }
    } else {
        if (pLastPoly) {
            dotp = ColX_PointDistanceToPlane(&pWheel->position, pLastPoly);
            if (dotp - pWheel->radius > 0.0f) {
                pWheel->position.x -= (dotp - pWheel->radius) * pLastPoly->n.x;
                pWheel->position.y -= (dotp - pWheel->radius) * pLastPoly->n.y;
                pWheel->position.z -= (dotp - pWheel->radius) * pLastPoly->n.z;
            }

            if (isFront) {
                pControl->pFrontPoly = NULL;
            } else {
                pControl->pBackPoly = NULL;
            }
        }

        if (isFront) {
            pControl->frontTrackOffset = 1.0f;
        } else {
            pControl->backTrackOffset = 1.0f;
        }
    }

    if (isFront) {
        pControl->material = material;
        if (material < 2) {
            pControl->pFrontPoly = pPoly;
        }
    } else {
        pControl->materialRear = material;
        if (material < 2) {
            pControl->pBackPoly = pPoly;
        }
    }
}

/*
================
ControlWheelGroundPenetration

How far a wheel is above the ground or in it, along the normal of the polygon there, or 0 when there is none
================
*/
f32 ControlWheelGroundPenetration(sControlSphere *pWheel, sControl *pControl)
{
    sP2Ray r;
    sVec3 impact;
    sP2Poly *pPoly;
    f32 dotp = 0.0f;

    r.s = pWheel->position;
    r.e = r.s;
    r.e.x += -pControl->matrix.Yx * 1.5f;
    r.e.y += -pControl->matrix.Yy * 1.5f;
    r.e.z += -pControl->matrix.Yz * 1.5f;
    r.s.x += pControl->matrix.Yx * 1.5f;
    r.s.y += pControl->matrix.Yy * 1.5f;
    r.s.z += pControl->matrix.Yz * 1.5f;
    Vec3_Sub(&r.dir, &r.e, &r.s);

    pPoly = ColX_FoolProofRayCastHandlesOWNoRespawn(&r, gpOctTree->pNodes);

    if (pPoly) {
        Vec3_Sub(&impact, &pWheel->position, &r.e);
        dotp = Vec3_Dot(&impact, &pPoly->n);
    }

    return dotp;
}

/*
================
ControlTransformSphere

Puts a wheel or a sphere for collisions, whose place is given within the bike, into the world
================
*/
static inline void ControlTransformSphere(sControlSphere *pDest, sControlSphere *pSrc, sControl *pControl) // our name
{
    Vec3_MulMat(&pDest->position, &pSrc->position, &pControl->matrix);
    Vec3_AddEq(&pDest->position, &pControl->position);
}

/*
================
ControlPlaceAtSphere

Puts the bike where one of its wheels or spheres is at pDest, which stands at pSrc within the bike
================
*/
static inline void ControlPlaceAtSphere(sControlSphere *pDest, sControlSphere *pSrc, sControl *pControl) // our name
{
    sVec3 temp;

    Vec3_MulMat(&temp, &pSrc->position, &pControl->matrix);
    Vec3_Sub(&pControl->position, &pDest->position, &temp);
}

/*
================
ControlResetRadii

Gives the wheels and the spheres for collisions their sizes, in both states
================
*/
void ControlResetRadii(sControl *pControl)
{
    sControlState *pDefState;
    sControlState *pState;
    s32 i;
    s32 j;

    for (j = 0; j < 2; j++) {
        pState = &pControl->state[j];
        pDefState = &pControl->pDef->offsetData;

        pState->frontWheel.radius = pDefState->frontWheel.radius;
        pState->backWheel.radius = pDefState->backWheel.radius;
        for (i = 0; i < sizeof(pState->collisionHull) / sizeof(pState->collisionHull[0]); i++) {
            pState->collisionHull[i].radius = pControl->pDef->offsetData.collisionHull[i].radius;
        }
    }
}

/*
================
ControlInitiateState

Puts the wheels and the spheres for collisions into the world, for the place where the bike is now
================
*/
void ControlInitiateState(sControl *pControl, sControlState *pState)
{
    u32 i;
    sControlState *pDefState;

    pDefState = &pControl->pDef->offsetData;

    ControlTransformSphere(&pState->frontWheel, &pDefState->frontWheel, pControl);
    ControlTransformSphere(&pState->backWheel, &pDefState->backWheel, pControl);
    for (i = 0; i < 3; i++) {
        ControlTransformSphere(&pState->collisionHull[i], &pDefState->collisionHull[i], pControl);
    }
}

/*
================
ControlUpdateState

The same for the spheres alone
================
*/
void ControlUpdateState(sControl *pControl, sControlState *pState)
{
    sControlState *pDefState = &pControl->pDef->offsetData;

    ControlTransformSphere(&pState->collisionHull[0], &pDefState->collisionHull[0], pControl);
    ControlTransformSphere(&pState->collisionHull[1], &pDefState->collisionHull[1], pControl);
    ControlTransformSphere(&pState->collisionHull[2], &pDefState->collisionHull[2], pControl);
}

/*
================
ControlComputeValues

Gives a bike one of gBikeModels, and works out its engine's power, its air drag and its grip from that
================
*/
void ControlComputeValues(sControl *pControl, u32 modelNum)
{
    sControlType *pModel = &gBikeModels[modelNum];
    f32 maxSpeed;

    maxSpeed = pModel->maxSpeed / 225.0f;

    pControl->enginePower = 1.0f / (pModel->timeTo60 * 375.0f);
    pControl->airResistance = pControl->enginePower / (maxSpeed * maxSpeed);

    pControl->gripStrength = pModel->gripStrength;
    pControl->pModel = pModel;
}

/*
================
ControlInitialise

Sets up the physics of a bike at a place: its matrix, both states, the defaults and the cycle that it belongs to
================
*/
void ControlInitialise(sControl *pControl, sVec3 *pVec, sMat33 *pMat, struct _sCycle *pCycle)
{
    pControl->position = *pVec;
    pControl->oldPosition = pControl->position;
    pControl->matrix = *pMat;
    pControl->oldMatrix = *pMat;

    pControl->pCurrState = &pControl->state[0];
    pControl->pPrevState = &pControl->state[1];

    pControl->direction.x = pMat->Zx;
    pControl->direction.y = pMat->Zy;
    pControl->direction.z = pMat->Zz;
    pControl->speed = 0.0f;

    pControl->currentLeanAngle = 0.0f;
    pControl->currentLeanChange = 0.0f;

    pControl->trackNormal.x = 0.0f;
    pControl->trackNormal.y = 1.0f;
    pControl->trackNormal.z = 0.0f;

    pControl->steering = 0.0f;
    pControl->steerChange = 0.0f;
    pControl->thrust = 0.0f;
    pControl->brakes = 0.0f;
    pControl->airResScale = 1.0f;
    pControl->tailGate = 1.0f;
    pControl->miniBoost = 0.0f;

    pControl->pDef = &gBasicBikeDef;

    pControl->enableGravity = 1;

    pControl->pFrontPoly = NULL;
    pControl->pBackPoly = NULL;
    pControl->pProblemPoly = NULL;

    ControlInitiateState(pControl, &pControl->state[0]);
    ControlInitiateState(pControl, &pControl->state[1]);
    ControlResetRadii(pControl);

    pControl->controlType = 0;

    pControl->pCycle = pCycle;

    pControl->directForce.x = 0.0f;
    pControl->directForce.y = 0.0f;
    pControl->directForce.z = 0.0f;

    pControl->directDampedForce.x = 0.0f;
    pControl->directDampedForce.y = 0.0f;
    pControl->directDampedForce.z = 0.0f;

    pControl->directDampRate = 0.8f;
    pControl->boostOverride = 0;

    pControl->postCollisionDamper = 1.0f;
    pControl->postCollisionSide = 0;
    pControl->enableSoftCollision = 0;
    pControl->bikeCollisionLastFrame = 0;
    pControl->pOtherControl = NULL;

    pControl->startGridBoost = 8;

    pControl->wheelyTime = 50;
    pControl->wheelyAngle = 0.0f;
    pControl->wheelyOldSpeed = 0.0f;
}

/*
================
ControlCompleteFrame

Finishes the frame for all bikes in the list
================
*/
void ControlCompleteFrame(void)
{
    sControlClass *pClass = &gControlClass;    // our name
    sControl *pControl = pClass->pHead;

    while (pControl != NULL) {
        ConfirmFrameComplete(pControl);
        pControl = pControl->pNext;
    }
}

/*
================
ConfirmFrameComplete

Finishes the frame for a bike: turns it round if it goes against the direction of the track, takes over the new state, leans the model into the bend,
and destroys a bike that has been in the air for too long
================
*/
void ConfirmFrameComplete(sControl *pControl)
{
    sControlState *pTemp;
    sCycle *pCycle;
    sMat33 matrix;
    sMat33 tiltMatrix;

    {
        sVec3 node2node;
        sAINode *pNode;

        pNode = gAIClass.raceAIBikeDetails[pControl->pCycle->cycleNum].pLastNode;

        if (pNode && pNode->pForwardLinks[0]) {
            Vec3_Sub(&node2node, &pNode->pForwardLinks[0]->pos, &pNode->pos);

            if (Vec3_Dot(&node2node, (sVec3 *) &pControl->matrix.Zx) < 0.0f) {
                Vec3_Norm(&node2node);
                Vec3_Copy((sVec3 *) &pControl->matrix.Zx, &node2node);
                Vec3_Cross((sVec3 *) &pControl->matrix.Xx, &node2node, (sVec3 *) &pControl->matrix.Yx);
            }
        }
    }

    ControlUpdateState(pControl, pControl->pCurrState);

    pTemp = pControl->pCurrState;
    pControl->pCurrState = pControl->pPrevState;
    pControl->pPrevState = pTemp;

    pControl->oldPosition = pControl->position;
    pControl->oldMatrix = pControl->matrix;

    pCycle = pControl->pCycle;
    pCycle->pos = pControl->position;
    pCycle->mat = pControl->matrix;

    // the lean that the speed and the bend call for, which the bike reaches bit by bit
    {
        f32 tan;
        f32 desiredLean;
        f32 leanChange;

        tan = 0.0f;
        if (pControl->steering != 0.0f) {
            tan = pControl->speed * pControl->steering / (-(gControlClass.trackGravityScale * gWorldGravity.y) * 100.0f);
        }

        desiredLean = pControl->pModel->leanScale * atanf(-tan);
        leanChange = desiredLean - pControl->currentLeanAngle;

        if (leanChange < 0.0f) {
            if (leanChange * pControl->pModel->leanRate < pControl->currentLeanChange) {
                pControl->currentLeanChange = leanChange * pControl->pModel->leanRate;
            }
        } else {
            if (leanChange * pControl->pModel->leanRate > pControl->currentLeanChange) {
                pControl->currentLeanChange = leanChange * pControl->pModel->leanRate;
            }
        }

        if (leanChange < 0.0f) {
            if (pControl->currentLeanChange < leanChange) {
                pControl->currentLeanChange = leanChange;
            }
        } else {
            if (pControl->currentLeanChange > leanChange) {
                pControl->currentLeanChange = leanChange;
            }
        }

        pControl->currentLeanAngle += pControl->currentLeanChange;
    }

    Mat33_SetRotZFloat(&matrix, pControl->currentLeanAngle);
    Mat33_SetRotXFloat(&tiltMatrix, pControl->renderTilt * -0.04f);
    Mat33_Mul(&matrix, &matrix, &tiltMatrix);
    Mat33_Mul(&pCycle->renderMat, &matrix, &pControl->matrix);

    // the wheels stay on the ground when the bike tilts
    tiltMatrix.Yz = -tiltMatrix.Yz;
    tiltMatrix.Zy = -tiltMatrix.Zy;
    Mat33_Copy(&pControl->pCycle->fSuspension, &tiltMatrix);
    Mat33_Copy(&pControl->pCycle->rSuspension, &tiltMatrix);

    {
        sSkeletonNode *pSkelNodes = pCycle->pSkeleton->pSkelNodes;

        Vec3_Copy(&pSkelNodes->pos, &pCycle->pos);
        Mat33_Copy(&pSkelNodes->mat, &pCycle->renderMat);
        pSkelNodes->lastUpdated = gDoubleFrameRateTask.time;
    }

    ControlUpdateState(pControl, pControl->pCurrState);

    if (pControl->bikeCollisionLastFrame) {
        pControl->bikeCollisionLastFrame--;
    } else {
        pControl->enableSoftCollision = false;
    }

    if (pControl->timeInAir > 20) {
        if (pCycle->jumpState == JUMP_NOT_ALLOWED || pControl->timeInAir > 600) {
            pCycle->gameFlow.bInvincible = false;
            CycleKill(pCycle);
        }
    }
}

/*
================
ControlDampedInput

Moves a value on from current towards input, with no more speed and acceleration than pFilter allows. pLastChange gets the step. Returns the new
value, between -1 and 1
================
*/
f32 ControlDampedInput(f32 input, f32 current, f32 *pLastChange, sLowPassFilter *pFilter)
{
    f32 steps;
    u32 isteps;
    f32 delta;
    f32 absChange;
    f32 change;
    f32 minMove;
    f32 sign;
    u32 triSteps;
    f32 speedLimit;
    f32 accelLimit;

    speedLimit = pFilter->primary;
    accelLimit = pFilter->secondary;

    change = *pLastChange;
    absChange = fabsf(change);
    delta = input - current;
    steps = absChange / accelLimit;
    sign = (change < 0.0f) ? -1.0f : 1.0f;
    isteps = (u32) steps;
    triSteps = (isteps * isteps + isteps) / 2;

    minMove = (f32) isteps * change;
    minMove += (sign * accelLimit) * (steps - (f32) triSteps);

    if (change > 0.0f && delta < minMove) {
        change = MAXF(0.0f, change - accelLimit);
    }

    if (change < 0.0f && delta > minMove) {
        change = MINF(0.0f, change + accelLimit);
    }

    if (delta > 0.0f && delta > minMove) {
        change += accelLimit;
        if (change > delta) {
            change = delta;
        }
    }

    if (delta < 0.0f && delta < minMove) {
        change -= accelLimit;
        if (change < delta) {
            change = delta;
        }
    }

    if (delta == 0.0f) {
        change = 0.0f;
    }

    change = MAXF(-speedLimit, MINF(change, speedLimit));

    current += change;
    current = MAXF(-1.0f, MINF(1.0f, current));

    *pLastChange = change;

    return current;
}

/*
================
UpdateInputs

Works out from the player's buttons and sticks how the bike is steered, driven and braked in this frame: turbo, thrust, steering, tilt and air brakes.
The direction buttons turn the steering slowly, the stick sets it directly
================
*/
void UpdateInputs(sControl *pControl, u32 time)
{
    sPlayerInput *pInput = pControl->pCurrInput;
    sControlClass *pClass = &gControlClass;
    u32 response = pInput->response;
    u32 digital = pControl->controlType;
    f32 thrust = pControl->thrust;
    f32 steering = pControl->steering;
    f32 targetSteer;
    f32 airbrakeStrength;
    f32 extraSteer = 0.0f;
    f32 brakes = 0.0f;
    f32 tilt;
    f32 targetTilt;
    u32 responseChanges;

    // the front wheel leaves the ground after a while of strong acceleration
    if (pControl->speed - pControl->wheelyOldSpeed > pClass->wheelyAcceleration) {
        pControl->wheelyTime--;
        if (pControl->wheelyTime < 0) {
            f32 angle;

            angle = pControl->wheelyAngle;
            angle += pClass->wheelyAttack;
            pControl->wheelyAngle = MINF(1.0f, angle);
        }
    } else {
        pControl->wheelyTime = 50;
        if (pControl->wheelyAngle > 0.0f) {
            pControl->wheelyAngle -= pClass->wheelyDecay;
        } else {
            pControl->wheelyAngle = 0.0f;
        }
    }

    pControl->wheelyOldSpeed = pControl->speed;

    // the turbo costs shield, except for a computer rider that has to use it
    {
        f32 shield;

        shield = pControl->pCycle->shield;

        if ((response & PLAYER_INPUT_TURBO) && shield > 300.0f && (pControl->pCycle->bBoost || pControl->boostOverride)) {
            pControl->boost = gControlClass.boostPower;

            if (pControl->pCycle->type != CYCLE_TYPE_AI || !pControl->boostOverride) {
                pControl->pCycle->shield = shield - gControlClass.shieldBoostCost;
            }
        } else if (pControl->boost > 0.0f) {
            pControl->boost -= 0.045f;
            if (pControl->boost < 0.0f) {
                pControl->boost = 0.0f;
            }
        }
    }

    if (pControl->boostExtra > 0.0f) {
        if (pControl->sustain) {
            pControl->sustain--;
        } else {
            pControl->boostExtra -= 0.02f;
            if (pControl->boostExtra < 0.0f) {
                pControl->boostExtra = 0.0f;
            }
        }
    }

    if (pControl->boost > 0.0f) {
        thrust = 1.0f;
    } else {
        if (response & PLAYER_INPUT_THRUST) {
            if (digital & 1) {
                thrust += 10.0f / 255.0f;
            } else {
                thrust += 10.0f / 255.0f;
                pControl->controlType = digital | 1;
            }
        } else {
            // back to the stick as soon as it moves
            if (digital & 1) {
                u8 change = abs(pInput->thrust - pControl->pPrevInput->thrust);    // our name

                if (change > 10 || pInput->thrust < -40) {
                    pControl->controlType = digital & ~1;
                }
            }

            if (!(digital & 1)) {
                thrust = -(f32) pInput->thrust * (1.0f / 128.0f);
            } else {
                thrust -= 10.0f / 255.0f;
            }
        }

        if (thrust > 1.0f) {
            thrust = 1.0f;
        } else if (thrust < 0.0f) {
            thrust = 0.0f;
        }
    }

    if (response & (PLAYER_INPUT_LEFT | PLAYER_INPUT_RIGHT)) {
        if (!(digital & 2)) {
            pControl->controlType |= 2;
        }

        if (response & PLAYER_INPUT_LEFT) {
            if (steering > 0.0f) {
                targetSteer = 0.0f;
            } else {
                targetSteer = -1.0f;
            }
        } else {
            if (steering < 0.0f) {
                targetSteer = 0.0f;
            } else {
                targetSteer = 1.0f;
            }
        }
    } else {
        if (digital & 2) {
            u8 change = abs(pInput->steerX - pControl->pPrevInput->steerX);    // our name

            if (change > 10) {
                pControl->controlType &= ~2;
            }
        }

        if (!(digital & 2)) {
            targetSteer = (pInput->steerX + 0.5f) * (1.0f / 127.5f);

            if (pControl->pCycle->type != CYCLE_TYPE_AI) {
                targetSteer = targetSteer * targetSteer * targetSteer * 2.5f
                        - targetSteer * targetSteer * targetSteer * targetSteer * targetSteer * 1.5f;
            }
        } else {
            if (steering > 10.0f / 255.0f) {
                targetSteer = steering - 10.0f / 255.0f;
            } else if (steering < -10.0f / 255.0f) {
                targetSteer = steering + 10.0f / 255.0f;
            } else {
                targetSteer = 0.0f;
            }
        }
    }

    if (targetSteer > 1.0f) {
        targetSteer = 1.0f;
    } else if (targetSteer < -1.0f) {
        targetSteer = -1.0f;
    }

    steering = ControlDampedInput(targetSteer, steering, &pControl->steerChange, &pControl->pModel->steerDamp);

    if (response & (PLAYER_INPUT_UP | PLAYER_INPUT_DOWN)) {
        if (response & PLAYER_INPUT_UP) {
            targetTilt = -1.0f;
        } else {
            targetTilt = 1.0f;
        }
    } else {
        targetTilt = pInput->steerY * (1.0f / 128.0f);
    }

    tilt = ControlDampedInput(targetTilt, pControl->renderTilt, &pControl->tiltChange, &pControl->pModel->steerDamp);
    pControl->renderTilt = tilt;
    tilt = pControl->renderTilt * pControl->matrix.Zy;
    tilt = MAXF(0.0f, tilt);
    pControl->miniBoost = tilt * 0.4f;

    if (response & (PLAYER_INPUT_AIRBRAKE_LEFT | PLAYER_INPUT_AIRBRAKE_RIGHT)) {
        s32 brakeVibro = 0;

        airbrakeStrength = pControl->speed * pControl->speed;

        if (airbrakeStrength > 0.0f) {
            extraSteer = airbrakeStrength * pControl->pModel->airBrakeSteerEffect;
            if (extraSteer > pControl->pModel->airBrakeSteerLimit) {
                extraSteer = pControl->pModel->airBrakeSteerLimit;
            }

            if (response & PLAYER_INPUT_AIRBRAKE_LEFT) {
                extraSteer = -extraSteer;
                brakes = airbrakeStrength * pControl->pModel->airBrakeBrakeEffect;
                brakeVibro++;
            }

            if (response & PLAYER_INPUT_AIRBRAKE_RIGHT) {
                if (extraSteer < 0.0f) {
                    extraSteer = 0.0f;
                }
                brakes += airbrakeStrength * pControl->pModel->airBrakeBrakeEffect;
                brakeVibro++;
            }

            if (brakeVibro && pControl->pCycle->type != CYCLE_TYPE_AI) {
                CycleApplyVibration(pControl->pCycle, brakeVibro, 0);
            }
        }
    }

    // the faster, the less can it be steered. It gives way slowly when the limit comes down
    {
        f32 steerLimit;

        steerLimit = pControl->gripStrength / pControl->speed;

        if (steering > steerLimit) {
            if (pControl->steering < steerLimit) {
                steering = steerLimit;
            } else {
                steering = MINF(steering, pControl->steering + 0.01f);
            }
        } else if (steering < -steerLimit) {
            if (pControl->steering > -steerLimit) {
                steering = -steerLimit;
            } else {
                steering = MAXF(steering, pControl->steering - 0.01f);
            }
        }
    }

    // after a hit the bike doesn't steer into the wall for a while
    {
        f32 damp = pControl->postCollisionDamper;
        s32 side = pControl->postCollisionSide;

        if (((side & 1) && steering < 0.0f) || ((side & 2) && steering > 0.0f)) {
            steering *= damp;
        }
        thrust *= damp;
        pControl->boost *= damp;

        if (damp < 1.0f) {
            damp += 0.05f;
            damp = MINF(damp, 1.0f);
            pControl->postCollisionDamper = damp;
        }
    }

    pControl->thrust = thrust;
    pControl->steering = steering;
    pControl->brakes = brakes;
    pControl->extraSteer = extraSteer;

    responseChanges = pControl->pPrevInput->response;
    responseChanges ^= response;

    if (responseChanges & PLAYER_INPUT_AIRBRAKE_LEFT) {
        if (response & PLAYER_INPUT_AIRBRAKE_LEFT) {
            CycleAirBrakeLSetState(pControl->pCycle, SKELANIM_STATE_OPEN, time);
        } else {
            CycleAirBrakeLSetState(pControl->pCycle, SKELANIM_STATE_CLOSED, time);
        }
    }

    if (!(responseChanges & PLAYER_INPUT_AIRBRAKE_RIGHT)) {
        return;
    }

    if (response & PLAYER_INPUT_AIRBRAKE_RIGHT) {
        CycleAirBrakeRSetState(pControl->pCycle, SKELANIM_STATE_OPEN, time);
    } else {
        CycleAirBrakeRSetState(pControl->pCycle, SKELANIM_STATE_CLOSED, time);
    }
}

/*
================
UpdateVelocity

Moves a bike on by one frame: engine and air drag, gravity towards the track, grip against sliding sideways, pushes from outside and the ground under
each wheel. Then looks for the track below the new position
================
*/
void UpdateVelocity(sControl *pControl)
{
    sVec3 acceleration;
    sVec3 velocity;
    sVec3 forwards;
    sVec3 upwards;
    sVec3 right;
    sVec3 gravity;
    sVec3 dragVec;
    f32 speed;
    f32 power;
    f32 drag;
    f32 sideSlipSteerEffect;
    f32 sideSlipAirBrakeEffect;
    f32 frameSpeedLimit;

    frameSpeedLimit = 0.5f;

    sideSlipSteerEffect = pControl->pModel->sideSlipSteerEffect;
    sideSlipAirBrakeEffect = pControl->pModel->sideSlipAirBrakeEffect;

    acceleration = *(sVec3 *) &pControl->matrix.Zx;
    speed = pControl->speed;
    power = (pControl->thrust + pControl->boost + pControl->boostExtra + pControl->miniBoost) * pControl->enginePower;

    drag = speed * speed * pControl->airResistance * pControl->airResScale * pControl->tailGate;
    drag += pControl->brakes;

    Vec3_Scale(&acceleration, power);
    Vec3_ScaleCopy(&dragVec, &pControl->direction, drag);

    velocity = pControl->direction;
    Vec3_Scale(&velocity, speed);
    Vec3_AddEq(&velocity, &acceleration);
    Vec3_SubEq(&velocity, &dragVec);

    // the front wheel gets the speed without gravity
    pControl->frontVelocity = velocity;

    Vec3_AddEq(&velocity, &gWorldGravity);
    frameSpeedLimit = MAXF(frameSpeedLimit, Vec3_Len(&velocity));

    Vec3_ScaleCopy(&gravity, &pControl->trackNormal, gControlClass.trackGravityScale * gWorldGravity.y);
    Vec3_AddEq(&velocity, &gravity);

    // the tyres hold the bike in its lane up to their grip, above that it slides
    {
        f32 dotp;
        f32 turnforce;

        turnforce = pControl->speed * fabsf(pControl->steering * sideSlipSteerEffect + pControl->extraSteer * sideSlipAirBrakeEffect);

        if (pControl->collidedLastFrame) {
            pControl->collidedLastFrame--;
            turnforce = 0.0f;
        }

        turnforce -= pControl->gripStrength;
        if (turnforce <= 0.0f) {
            turnforce = 0.0f;
            pControl->pCycle->skidding = 0;
        } else {
            turnforce *= 0.4f;
            if (!(pControl->pCycle->skidding & 31)) {
                pControl->pCycle->skidding++;
                CycleApplyVibration(pControl->pCycle, 0, 3);
                VfxAddNew(0x1206, pControl->pCycle, 0, NULL, NULL, NULL, "Wheel skid");
            }
        }

        if (pControl->steering < 0.0f) {
            turnforce = -turnforce;
        }

        dotp = Vec3_Dot((sVec3 *) &pControl->matrix.Xx, &velocity);
        dotp += turnforce;
        Vec3_ScaleAdd(&velocity, (sVec3 *) &pControl->matrix.Xx, -dotp);
    }

    Vec3_AddEq(&velocity, &pControl->directForce);
    pControl->directForce.x = 0.0f;
    pControl->directForce.y = 0.0f;
    pControl->directForce.z = 0.0f;

    Vec3_AddEq(&velocity, &pControl->directDampedForce);
    Vec3_Scale(&pControl->directDampedForce, pControl->directDampRate);

    if (pControl->material || pControl->materialRear) {
        ControlCheckEmbedded(&velocity, pControl);
    }

    // no driving backwards
    {
        f32 dotp;

        dotp = Vec3_Dot((sVec3 *) &pControl->matrix.Zx, &velocity);
        if (dotp < 0.0f) {
            Vec3_Scale(&velocity, -0.0001f);
        }
    }

    {
        f32 len;

        len = Vec3_Len(&velocity);
        if (len < 0.056f) {
            len = 0.056f / len;
            Vec3_Scale(&velocity, len);
        }
    }

    if (pControl->enableGravity) {
        pControl->frontVelocity = velocity;
    }

    if (pControl->pFrontPoly) {
        f32 dotp;

        dotp = Vec3_Dot(&pControl->pFrontPoly->n, &velocity);
        if (dotp < 0.0f) {
            Vec3_ScaleAdd(&pControl->frontVelocity, &pControl->pFrontPoly->n, -dotp);
        }
    }

    speed = Vec3_Len(&pControl->frontVelocity);
    if (speed > frameSpeedLimit) {
        Vec3_Scale(&pControl->frontVelocity, frameSpeedLimit / speed);
    }

    pControl->backVelocity = velocity;

    if (pControl->pBackPoly) {
        f32 dotp;

        dotp = Vec3_Dot(&pControl->pBackPoly->n, &velocity);
        if (dotp < 0.0f) {
            Vec3_ScaleAdd(&pControl->backVelocity, &pControl->pBackPoly->n, -dotp);
        }
    }

    // BUG: limits the front wheel a second time and never the back wheel
    speed = Vec3_Len(&pControl->frontVelocity);
    if (speed > frameSpeedLimit) {
        Vec3_Scale(&pControl->frontVelocity, frameSpeedLimit / speed);
    }

    Vec3_Add(&pControl->pCurrState->frontWheel.position, &pControl->pPrevState->frontWheel.position, &pControl->frontVelocity);
    Vec3_Add(&pControl->pCurrState->backWheel.position, &pControl->pPrevState->backWheel.position, &pControl->backVelocity);

    // the bike points from the back wheel to the front wheel
    Vec3_Sub(&forwards, &pControl->pCurrState->frontWheel.position, &pControl->pCurrState->backWheel.position);
    Vec3_Normalise(&forwards);
    Vec3_Cross(&right, &forwards, (sVec3 *) &pControl->matrix.Yx);
    Vec3_Cross(&upwards, &right, &forwards);

    *(sVec3 *) &pControl->matrix.Zx = forwards;
    *(sVec3 *) &pControl->matrix.Yx = upwards;
    *(sVec3 *) &pControl->matrix.Xx = right;

    ControlPlaceAtSphere(&pControl->pCurrState->frontWheel, &pControl->pDef->offsetData.frontWheel, pControl);

    Vec3_Sub(&velocity, &pControl->position, &pControl->oldPosition);
    {
        f32 dotp;

        dotp = Vec3_Dot((sVec3 *) &pControl->matrix.Zx, &velocity);
        if (dotp < 0.0f) {
            Vec3_Scale(&velocity, Vec3_Len(&velocity) * -0.0001f);
            Vec3_Add(&pControl->position, &pControl->oldPosition, &velocity);
        }
    }

    speed = Vec3_Norm(&velocity);
    if (speed > frameSpeedLimit) {
        speed = frameSpeedLimit;
    }

    pControl->frameSpeedLimit = frameSpeedLimit;
    pControl->speed = speed;
    if (speed > 0.000001f) {
        Vec3_Copy(&pControl->direction, &velocity);
    }

    // the track below the bike
    {
        sP2Ray r;
        sP2Poly *pPoly;

        r.s = pControl->position;
        r.e = r.s;
        r.e.x += -pControl->matrix.Yx * 5.0f;
        r.e.y += -pControl->matrix.Yy * 5.0f;
        r.e.z += -pControl->matrix.Yz * 5.0f;

        r.s.x += pControl->matrix.Yx * 1.5f;
        r.s.y += pControl->matrix.Yy * 1.5f;
        r.s.z += pControl->matrix.Yz * 1.5f;

        Vec3_Sub(&r.dir, &r.e, &r.s);
        pPoly = ColX_FoolProofRayCastHandlesOWNoRespawn(&r, gpOctTree->pNodes);

        if (pPoly) {
            if (pPoly->mat < 2) {
                pControl->trackNormal = pPoly->n;
            }
        }
    }

    pControl->milesPerHour = pControl->speed * 225.0f;
}

/*
================
UpdateMatrix

Turns a bike for this frame: steers it, rolls its wheels, puts them on the ground and points the bike from one wheel to the other. The pad of a player
shakes while a wheel is on ground of the material 1
================
*/
void UpdateMatrix(sControl *pControl)
{
    sMat33 matrix;
    sControlState *pState;
    sControlState *pOldState;
    sControlState *pDefState;
    sVec3 forwards;
    sVec3 upwards;
    sVec3 right;
    f32 steerFactor;
    f32 rolled;
    f32 speed;
    f32 lenMoved;
    sVec3 moved;

    pState = pControl->pCurrState;
    pOldState = pControl->pPrevState;
    pDefState = &pControl->pDef->offsetData;

    steerFactor = 1.0f;
    rolled = 0.0f;

    // a slow bike steers less
    speed = pControl->speed;
    if (fabsf(speed) < 1.0f) {
        steerFactor = fabsf(speed);
    }

    Mat33_SetRotYFloat(&matrix, steerFactor * ((pControl->steering + pControl->extraSteer) * pControl->pModel->bikeSteeringEffect));
    Mat33_Mul(&pControl->matrix, &matrix, &pControl->oldMatrix);

    Mat33_Rot(&matrix, (sVec3 *) &pControl->matrix.Yx, steerFactor * (pControl->steering * pControl->pModel->bikeSteeringEffect));
    Vec3_MulMat(&pControl->direction, &pControl->direction, &matrix);

    rolled += speed;
    while (rolled > PI) {
        rolled -= PI;
    }

    Mat33_SetRotXFloat(&matrix, rolled * pControl->pCycle->fWheelInvRadius);
    Mat33_Mul(&pControl->pCycle->fWheel, &pControl->pCycle->fWheel, &matrix);

    if (pControl->pCycle->fWheelInvRadius != pControl->pCycle->rWheelInvRadius) {
        Mat33_SetRotXFloat(&matrix, rolled * pControl->pCycle->rWheelInvRadius);
    }
    Mat33_Mul(&pControl->pCycle->rWheel, &pControl->pCycle->rWheel, &matrix);

    ControlTransformSphere(&pState->frontWheel, &pDefState->frontWheel, pControl);
    ControlTransformSphere(&pState->backWheel, &pDefState->backWheel, pControl);
    ControlKeepWheelAboveGround(&pState->frontWheel, pControl);
    ControlKeepWheelAboveGround(&pState->backWheel, pControl);

    Vec3_Sub(&moved, &pState->frontWheel.position, &pOldState->frontWheel.position);
    lenMoved = Vec3_Len(&moved);
    if (lenMoved > pControl->frameSpeedLimit) {
        Vec3_Scale(&moved, pControl->frameSpeedLimit / lenMoved);
        Vec3_Add(&pState->frontWheel.position, &moved, &pOldState->frontWheel.position);
    }

    // ground of the material 1 shakes the pad once for each whole unit of way
    if (pControl->pCycle->type != CYCLE_TYPE_AI) {
        u32 i;
        s32 wheels;
        s32 metres;

        i = pControl->pCycle->type != CYCLE_TYPE_PLAYER1;

        rolled = pControl->rollingDistance + pControl->speed;
        metres = rolled;
        rolled -= metres;
        pControl->rollingDistance = rolled;

        wheels = 0;
        if (pControl->material == 1) {
            wheels++;
        }
        if (pControl->materialRear == 1) {
            wheels++;
        }

        if (metres > 0 && wheels) {
            PlayerSetVibrate(metres + 2, 0, i);
        } else {
            PlayerSetVibrate(0, 0, i);
        }
    }

    Vec3_Sub(&forwards, &pState->frontWheel.position, &pState->backWheel.position);

    if (pControl->pProblemPoly) {
        f32 dotp;    // our name

        dotp = Vec3_Dot(&forwards, &pControl->pProblemPoly->n);
        if (dotp < 0.0f) {
            Vec3_ScaleAdd(&forwards, &pControl->pProblemPoly->n, -dotp);
        }
        pControl->pProblemPoly = NULL;
    }

    Vec3_Normalise(&forwards);

    // halfway between the track's normal and the way up of the last frame
    Vec3_ScaleCopy(&upwards, &pControl->trackNormal, 0.5f);
    Vec3_AddEq(&upwards, (sVec3 *) &pControl->matrix.Yx);
    Vec3_Normalise(&upwards);

    Vec3_Cross(&right, &forwards, &upwards);
    Vec3_Cross(&upwards, &right, &forwards);

    *(sVec3 *) &pControl->matrix.Zx = forwards;
    *(sVec3 *) &pControl->matrix.Yx = upwards;
    *(sVec3 *) &pControl->matrix.Xx = right;

    ControlPlaceAtSphere(&pState->frontWheel, &pDefState->frontWheel, pControl);

    Vec3_Sub(&moved, &pControl->position, &pControl->oldPosition);
    lenMoved = Vec3_Len(&moved);
    if (lenMoved > pControl->frameSpeedLimit) {
        Vec3_Scale(&moved, pControl->frameSpeedLimit / lenMoved);
        Vec3_Add(&pControl->position, &moved, &pControl->oldPosition);
    }

    ControlInitiateState(pControl, pControl->pCurrState);
}

/*
================
GraphFill

Fills a graph with the values of a polynomial, so that they can be looked up afterwards
================
*/
void GraphFill(sGraphHeader *pGraph, sPolynomial *pFormula)
{
    f32 x;
    f32 step;
    s32 i;

    step = 1.0f / pGraph->scale;

    for (i = 0, x = 0.0f; i <= pGraph->lastElement; i++, x += step) {
        pGraph->graphArray[i] = PolynomialEvaluate(pFormula, x);
    }
}
