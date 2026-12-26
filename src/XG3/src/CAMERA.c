// CAMERA.c -- the players' cameras: behind the bike, in its cockpit, beside the track, those of the replay and a free one, and their fades

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/maths.h"
#include "maths/inc/qtn.h"

f32 CAMERA_DEFAULT_CHASE_POS_LERP = 0.1f;
f32 CAMERA_DEFAULT_CHASE_ANGLE_LERP = 0.1f;
f32 gCameraRotateSpeed = 5.0f;
f32 gCameraAnalogRotateSensitivity = 0.3f;
f32 gFOVDelta = 182.0f;
f32 gFOVBase = 70.0f;
f32 gFOVSpeedVar = 10.0f;
f32 gMoveDelta = 0.14f;
f32 gStrafeDelta = 0.02f;
f32 gCameraLowScale = 0.1f;
f32 gCameraMidScale = 10.0f;
f32 gCameraHighScale = 50.0f;
sVec3 gBikeRelViews[3][2] = {
    {
        { 0.0f, 0.0f, 0.0f },
        { 2.0f, 3.0f, -10.0f }
    },
    {
        { 0.0f, 0.0f, 0.0f },
        { 3.0f, 0.0f, 0.0f }
    },
    {
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 3.0f, 0.3f }
    }
};
sVec3 gBikeChaseOffset[] = {
    { 0.0f, 0.0f, 2.0f },
    { 0.0f, 0.8f, -3.2f },
    { 0.0f, 0.8f, -3.2f }
};
sCameraClass gCameraVar;

/*
================
CameraInit

Makes the first camera the current one
================
*/
void CameraInit(void)
{
    sCameraClass *pCameraVar = &gCameraVar;

    pCameraVar->pCamera = pCameraVar->camera;
}

/*
================
CameraTerm

Does nothing
================
*/
void CameraTerm(void)
{
}

/*
================
CameraLvlInit

Sets up the cameras for a level, one for each player
================
*/
void CameraLvlInit(u32 numCameras)
{
    s32 i;
    sCameraClass *pCameraVar = &gCameraVar;

    pCameraVar->numCamerasActive = numCameras;

    for (i = 0; i < numCameras; i++) {
        pCameraVar->camera[i].num = i;
        CameraInitCamera(&pCameraVar->camera[i]);
    }
}

/*
================
CameraLvlTerm

Removes the cameras' objects for collisions at the end of a level
================
*/
void CameraLvlTerm(void)
{
    s32 i;
    sCameraClass *pCameraVar = &gCameraVar;

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        sCamera *pCamera = &pCameraVar->camera[i];    // our name

        OC_DeleteObject(&pCamera->oc);
    }
}

/*
================
CameraSetLvlStartupMode

Gives a camera the mode that the player has chosen in the options
================
*/
void CameraSetLvlStartupMode(sCamera *pCamera)
{
    CameraSetMode(pCamera, gGameDataVar.defaultCameraMode, NULL, NULL);
}

/*
================
CameraInitCamera

Sets everything of a camera to its defaults: mode, place, angle of view, object for collisions, splines, shaking and fog
================
*/
void CameraInitCamera(sCamera *pCamera)
{
    sOC *pOC = &pCamera->oc;
    sOC_CameraSetup setup;

    pCamera->target.type = CAMERA_TARGET_NONE;
    pCamera->shakeyCamNum = 0;

    CameraSetLvlStartupMode(pCamera);

    pCamera->bLookBack = false;
    pCamera->fov = 60.0f;

    Mat33_SetIdentity(&pCamera->mat);
    Vec3_Set(&pCamera->pos, 248.0f, 179.0f, -1010.0f);

    pCamera->viewAngle = pCamera->fov;

    pCamera->angleShakeStrength = 0.0f;
    pCamera->positionShakeStrength = 0.0f;

    pCamera->angleShake.x = 0;
    pCamera->angleShake.y = 0;
    pCamera->angleShake.z = 0;

    Vec3_Set(&pCamera->positionShake, 0.0f, 0.0f, 0.0f);

    pCamera->bShakeyFollowSpline = false;

    pOC->type = OC_CAMERA;

    setup.pPos = &pCamera->pos;
    setup.pOldPos = &pCamera->oldPos;

    OC_InitObj(pOC, &setup, pCamera);

    pOC->radius = 1.0f;

    pCamera->numLerps = 0;
    pCamera->bHandShake = false;
    pCamera->bLookAtSplineFollow = false;
    pCamera->bPosSplineFollow = false;

    pCamera->replayMode = CAMERA_REPLAY_FREE;

    Vec3_Set(&pCamera->shakePointVel, 0.0f, 0.0f, 0.0f);

    pCamera->handShakeAngles.x = 0.0f;
    pCamera->handShakeAngles.y = 0.0f;
    pCamera->handShakeAngles.z = 0.0f;

    pCamera->bModeChange = false;

    Vec3_Set(&pCamera->chaseOffsetDynamic, 0.0f, 0.0f, 0.0f);

    pCamera->xAngleDynamic = 0.0f;
    pCamera->popvalue = 20000.0f;
    pCamera->occlusionflags = 0;

    pCamera->bStayStill = true;

    pCamera->fogOn = 0;
    pCamera->fogColour = 0x01403C40;

    pCamera->fogIntAdd = 2.0f;
    pCamera->fogDistance = 25.0f;
    pCamera->fogDistAdd = 3.0f;
    pCamera->fogDistScale = 1.0f;
}

/*
================
CameraCommonFunctionality

Works out how a camera shakes in this frame, its angles and its place, each by chance and as strongly as it was set
================
*/
void CameraCommonFunctionality(sCamera *pCamera)
{
    if (pCamera->angleShakeStrength != 0.0f) {
        pCamera->angleShake.x = RandomGetNDRange(0, pCamera->angleShakeStrength);
        pCamera->angleShake.y = RandomGetNDRange(0, pCamera->angleShakeStrength);
        pCamera->angleShake.z = RandomGetNDRange(0, pCamera->angleShakeStrength);
    }

    if (pCamera->positionShakeStrength != 0.0f) {
        pCamera->positionShake.x = (s16) RandomGetNDRange(0, pCamera->positionShakeStrength);
        pCamera->positionShake.y = (s16) RandomGetNDRange(0, pCamera->positionShakeStrength);
        pCamera->positionShake.z = (s16) RandomGetNDRange(0, pCamera->positionShakeStrength);
    }
}

/*
================
CameraSetMode

Puts a camera into a mode. Without a bike it takes the one of its player, and without pData the views of gBikeRelViews. Behind a bike it goes to its
place at once
================
*/
void CameraSetMode(sCamera *pCamera, s32 mode, sCycle *pCycle, void *pData)
{
    f32 l1;
    f32 l2;

    switch (pCamera->mode = mode) {
    case CAMERA_MODE_CHASE_COCKPIT:
        if (!pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        }
        CameraSetChaseCockpit(pCamera, pCycle);
        l1 = pCamera->chaseAngleLerp;
        l2 = pCamera->chasePositionLerp;
        pCamera->chaseAngleLerp = 1.0f;
        pCamera->chasePositionLerp = 1.0f;
        CameraModeChase(pCamera, 0);
        pCamera->chaseAngleLerp = l1;
        pCamera->chasePositionLerp = l2;
        break;

    case CAMERA_MODE_CHASE_NEAR:
        if (!pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        }
        CameraSetChaseNear(pCamera, pCycle);
        l1 = pCamera->chaseAngleLerp;
        l2 = pCamera->chasePositionLerp;
        pCamera->chaseAngleLerp = 1.0f;
        pCamera->chasePositionLerp = 1.0f;
        CameraModeChase(pCamera, 0);
        pCamera->chaseAngleLerp = l1;
        pCamera->chasePositionLerp = l2;
        break;

    case CAMERA_MODE_CHASE_FAR:
        if (!pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        }
        CameraSetChaseFar(pCamera, pCycle);
        l1 = pCamera->chaseAngleLerp;
        l2 = pCamera->chasePositionLerp;
        pCamera->chaseAngleLerp = 1.0f;
        pCamera->chasePositionLerp = 1.0f;
        CameraModeChase(pCamera, 0);
        pCamera->chaseAngleLerp = l1;
        pCamera->chasePositionLerp = l2;
        break;

    case CAMERA_MODE_FREE:
        CameraSetFree(pCamera);
        break;

    case CAMERA_MODE_TRACK:
        pCamera->bHandShake = false;
        if (pCamera->target.type == CAMERA_TARGET_NONE) {
            CameraAttachToCycle(pCamera, gCycleVar.pCycles[pCamera->num]);
        }
        CameraSetTrack(pCamera);
        break;

    case CAMERA_MODE_TRACK_SHAKEY:
        if (pCamera->target.type == CAMERA_TARGET_NONE) {
            CameraAttachToCycle(pCamera, gCycleVar.pCycles[pCamera->num]);
        }
        CameraSetTrackShakey(pCamera);
        break;

    case CAMERA_MODE_BIKE_RELATIVE_1: {
        sVec3 *pVec = pData;

        // BUG: when both are given, neither is used. The same in the next two
        if (pData && !pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        } else {
            pCycle = gCycleVar.pCycles[pCamera->num];
            pVec = gBikeRelViews[pCamera->mode - CAMERA_MODE_BIKE_RELATIVE_1];
        }

        CameraSetBikeRelative_1(pCamera, pCycle, &pVec[0], &pVec[1]);
        break;
    }

    case CAMERA_MODE_BIKE_RELATIVE_2: {
        sVec3 *pVec = pData;

        if (pData && !pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        } else {
            pCycle = gCycleVar.pCycles[pCamera->num];
            pVec = gBikeRelViews[pCamera->mode - CAMERA_MODE_BIKE_RELATIVE_1];
        }

        CameraSetBikeRelative_2(pCamera, pCycle, &pVec[0], &pVec[1]);
        break;
    }

    case CAMERA_MODE_BIKE_RELATIVE_3: {
        sVec3 *pVec = pData;

        if (pData && !pCycle) {
            pCycle = gCycleVar.pCycles[pCamera->num];
        } else {
            pCycle = gCycleVar.pCycles[pCamera->num];
            pVec = gBikeRelViews[pCamera->mode - CAMERA_MODE_BIKE_RELATIVE_1];
        }

        CameraSetBikeRelative_3(pCamera, pCycle, &pVec[0], &pVec[1]);
        break;
    }

    case CAMERA_MODE_REPLAY:
        CameraSetReplay(pCamera);
        break;

    case CAMERA_MODE_MIRROR:
        CameraSetMirror(pCamera);
        break;
    }
}

/*
================
CameraNextMode

Goes on to a player's next camera: from the cockpit to the one behind the bike and back. Not during a replay or at the start of a race
================
*/
void CameraNextMode(sCamera *pCamera)
{
    if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
        return;
    }

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return;
    }

    if (pCamera->mode == CAMERA_MODE_REPLAY) {
        return;
    }

    if (pCamera->mode++ >= CAMERA_MODE_MAX - 1) {
        pCamera->mode = CAMERA_MODE_CHASE_COCKPIT;
    }

    if (pCamera->mode > CAMERA_MODE_CHASE_NEAR) {
        pCamera->mode = CAMERA_MODE_CHASE_COCKPIT;
    }

    CameraSetMode(pCamera, pCamera->mode, NULL, NULL);
}

/*
================
CameraPrevMode

Goes back to the mode before, and from the first one to the last
================
*/
void CameraPrevMode(sCamera *pCamera)
{
    if (pCamera->mode-- == CAMERA_MODE_CHASE_COCKPIT) {
        pCamera->mode = CAMERA_MODE_MAX - 1;
    }

    CameraSetMode(pCamera, pCamera->mode, NULL, NULL);
}

/*
================
CameraSetTrack

Leaves a camera beside the track, turned to its target
================
*/
void CameraSetTrack(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_TRACK;
    pCamera->pFnCameraMode = CameraModeTrack;
}

/*
================
CameraForceLookAtWithHandShakeAngles

Turns the camera straight to its target, and starts the angles of the hand-held camera from there
================
*/
void CameraForceLookAtWithHandShakeAngles(sCamera *pCamera)
{
    sVec3 camBikeCamSpace;
    f32 angleChange;

    Vec3_Sub(&camBikeCamSpace, pCamera->target.pPos, &pCamera->pos);

    angleChange = RAD2DEG(atan2f(camBikeCamSpace.x, camBikeCamSpace.z));
    if (angleChange > 180.0f) {
        angleChange -= 360.0f;
    }
    pCamera->handShakeAngles.y = angleChange;

    {
        f32 dist;    // our name

        dist = sqrt(camBikeCamSpace.x * camBikeCamSpace.x + camBikeCamSpace.z * camBikeCamSpace.z);
        angleChange = RAD2DEG(-atan2f(camBikeCamSpace.y, fabs(dist)));
        if (angleChange > 180.0f) {
            angleChange -= 360.0f;
        }
        pCamera->handShakeAngles.x = angleChange;
    }

    Mat33_SetRotXYZ(&pCamera->mat, pCamera->handShakeAngles.x * (65536.0f / 360.0f), pCamera->handShakeAngles.y * (65536.0f / 360.0f),
            pCamera->handShakeAngles.z * (65536.0f / 360.0f));
}

/*
================
CameraSetTrackShakey

Leaves a camera beside the track, as somebody holds it in their hands, and turns it to its target
================
*/
void CameraSetTrackShakey(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_TRACK_SHAKEY;
    pCamera->pFnCameraMode = CameraSetLookAtWithShakeyHand;
    Vec3_Set(&pCamera->shakePointVel, 0.0f, 0.0f, 0.0f);
    CameraForceLookAtWithHandShakeAngles(pCamera);
}

/*
================
CameraSetFree

Makes a camera one that the first pad moves
================
*/
void CameraSetFree(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_FREE;
    pCamera->pFnCameraMode = CameraModeFree;
}

/*
================
CameraSetMirror

Makes a camera one that looks back from a bike
================
*/
void CameraSetMirror(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_MIRROR;
    pCamera->pFnCameraMode = CameraModeMirror;
}

/*
================
CameraSetChaseCockpit

Puts a camera to the neck of a bike's rider
================
*/
void CameraSetChaseCockpit(sCamera *pCamera, sCycle *pCycle)
{
    pCamera->mode = CAMERA_MODE_CHASE_COCKPIT;
    pCamera->pFnCameraMode = CameraModeChase;

    pCamera->chaseOffset = gBikeChaseOffset[CAMERA_MODE_CHASE_COCKPIT];
    CameraAttachToCycle(pCamera, pCycle);
    pCamera->chaseAngleLerp = 1.0f;
    pCamera->chasePositionLerp = 1.0f;
}

/*
================
CameraSetChaseNear

Puts a camera behind a bike
================
*/
void CameraSetChaseNear(sCamera *pCamera, sCycle *pCycle)
{
    pCamera->mode = CAMERA_MODE_CHASE_NEAR;
    pCamera->pFnCameraMode = CameraModeChase;

    pCamera->chaseOffset = gBikeChaseOffset[CAMERA_MODE_CHASE_NEAR];
    CameraAttachToCycle(pCamera, pCycle);
    pCamera->chaseAngleLerp = CAMERA_DEFAULT_CHASE_ANGLE_LERP;
    pCamera->chasePositionLerp = CAMERA_DEFAULT_CHASE_POS_LERP;
}

/*
================
CameraSetChaseFar

The same. In this version both have the same place behind the bike
================
*/
void CameraSetChaseFar(sCamera *pCamera, sCycle *pCycle)
{
    pCamera->mode = CAMERA_MODE_CHASE_FAR;
    pCamera->pFnCameraMode = CameraModeChase;

    pCamera->chaseOffset = gBikeChaseOffset[CAMERA_MODE_CHASE_FAR];
    CameraAttachToCycle(pCamera, pCycle);
    pCamera->chaseAngleLerp = CAMERA_DEFAULT_CHASE_ANGLE_LERP;
    pCamera->chasePositionLerp = CAMERA_DEFAULT_CHASE_POS_LERP;
}

/*
================
CameraSetBikeRelativeCommon

Fixes a camera to a bike. The two offsets, which may be NULL, are where it looks and where it is, seen from the bike
================
*/
void CameraSetBikeRelativeCommon(sCamera *pCamera, sCycle *pCycle, sVec3 *pLookAtOffset, sVec3 *pPositionOffset)
{
    pCamera->pFnCameraMode = CameraModeBikeRelative;

    CameraAttachToCycle(pCamera, pCycle);

    if (pPositionOffset) {
        pCamera->bike2Camera = *pPositionOffset;
    }

    if (pLookAtOffset) {
        pCamera->bike2LookAt = *pLookAtOffset;
    }
}

/*
================
CameraSetBikeRelative_1

Fixes a camera to a bike, in the first of the three views for it
================
*/
void CameraSetBikeRelative_1(sCamera *pCamera, sCycle *pCycle, sVec3 *pLookAtOffset, sVec3 *pPositionOffset)
{
    pCamera->mode = CAMERA_MODE_BIKE_RELATIVE_1;
    CameraSetBikeRelativeCommon(pCamera, pCycle, pLookAtOffset, pPositionOffset);
}

/*
================
CameraSetBikeRelative_2

The same in the second view
================
*/
void CameraSetBikeRelative_2(sCamera *pCamera, sCycle *pCycle, sVec3 *pLookAtOffset, sVec3 *pPositionOffset)
{
    pCamera->mode = CAMERA_MODE_BIKE_RELATIVE_2;
    CameraSetBikeRelativeCommon(pCamera, pCycle, pLookAtOffset, pPositionOffset);
}

/*
================
CameraSetBikeRelative_3

The same in the third view
================
*/
void CameraSetBikeRelative_3(sCamera *pCamera, sCycle *pCycle, sVec3 *pLookAtOffset, sVec3 *pPositionOffset)
{
    pCamera->mode = CAMERA_MODE_BIKE_RELATIVE_3;
    CameraSetBikeRelativeCommon(pCamera, pCycle, pLookAtOffset, pPositionOffset);
}

/*
================
CameraSetReplay

Makes a camera one of the replay, whose modes are its own
================
*/
void CameraSetReplay(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_REPLAY;
    pCamera->pFnCameraMode = CameraModeReplay;
}

/*
================
CameraAttachToCycle

Gives a camera a bike as its target
================
*/
void CameraAttachToCycle(sCamera *pCamera, sCycle *pCycle)
{
    pCamera->target.type = CAMERA_TARGET_CYCLE;
    pCamera->target.pData = pCycle;
    pCamera->target.pPos = &pCycle->control.position;
    pCamera->target.pMat = &pCycle->control.matrix;
}

/*
================
CameraAttachToWeapon

Gives a camera a weapon as its target
================
*/
void CameraAttachToWeapon(sCamera *pCamera, sWeapon *pWeapon)
{
    pCamera->target.type = CAMERA_TARGET_WEAPON;
    pCamera->target.pData = pWeapon;
    pCamera->target.pPos = &pWeapon->pos;
    pCamera->target.pMat = &pWeapon->mat;
}

/*
================
CameraDetach

Takes a camera's target away
================
*/
void CameraDetach(sCamera *pCamera)
{
    pCamera->target.type = CAMERA_TARGET_NONE;
    pCamera->target.pData = NULL;
    pCamera->target.pPos = NULL;
    pCamera->target.pMat = NULL;
}

/*
================
CameraIsAttached

Whether a camera has a target
================
*/
bool CameraIsAttached(sCamera *pCamera)
{
    return pCamera->target.type != CAMERA_TARGET_NONE;
}

sShakeyCam gShakeyCam[2] = {
    { 0.03f, 300.0f, 40, 40, 1.5f, 100.0f, 0.0f, 1.0f },
    { 0.01f, 400.0f, 40, 40, 1.5f, 100.0f, -10.0f, 20.0f }
};

/*
================
CameraSetLookAtWithShakeyHand

Turns the camera to its target like somebody who holds it in their hands and follows a fast bike: it is always a bit behind, swings past it, and
twitches now and then
================
*/
void CameraSetLookAtWithShakeyHand(sCamera *pCamera, tTime time)
{
    sVec3 camBikeVec;
    sVec3 camBikeCamSpace;
    sVec3 pos;
    sVec3 centering;
    f32 angleChange;
    f32 mul;
    f32 scale;
    f32 xAngle;
    f32 yAngle;
    f32 speed;
    sShakeyCam *pSC;

    speed = ((sCycle *) pCamera->target.pData)->control.speed;
    pSC = &gShakeyCam[pCamera->shakeyCamNum];

    centering.x = (s32) (RandomGetNDRange(0, 0xFFFF) % 500 - RandomGetNDRange(0, 0xFFFF) % 500) / pSC->bikeRandomPos;
    centering.y = (s32) (RandomGetNDRange(0, 0xFFFF) % 500 - RandomGetNDRange(0, 0xFFFF) % 500) / pSC->bikeRandomPos;
    centering.z = (s32) (RandomGetNDRange(0, 0xFFFF) % 500 - RandomGetNDRange(0, 0xFFFF) % 500) / pSC->bikeRandomPos;

    // look ahead of the bike or behind it, further away the faster it is
    Vec3_Add(&pos, pCamera->target.pPos, &centering);
    scale = pSC->matScale * speed;
    pos.x += pCamera->target.pMat->Zx * scale;
    pos.y += pCamera->target.pMat->Zy * scale;
    pos.z += pCamera->target.pMat->Zz * scale;

    Vec3_Sub(&camBikeVec, &pos, &pCamera->pos);
    Vec3_MulMatTransp(&camBikeCamSpace, &camBikeVec, &pCamera->mat);

    yAngle = RAD2DEG(atan2f(camBikeCamSpace.x, camBikeCamSpace.z));
    if (yAngle > 180.0f) {
        yAngle -= 360.0f;
    }

    if (pCamera->shakePointVel.y < 0.0f) {
        if (yAngle < 0.0f) {
            mul = 1.0f;
        } else {
            mul = pSC->decay;
        }
    } else {
        if (yAngle < 0.0f) {
            mul = pSC->decay;
        } else {
            mul = 1.0f;
        }
    }

    if (yAngle < 0.0f) {
        angleChange = -pSC->vel * mul;
    } else if (yAngle > 0.0f) {
        angleChange = pSC->vel * mul;
    } else {
        angleChange = 0.0f;
    }

    pCamera->shakePointVel.y += angleChange;
    pCamera->handShakeAngles.y += pCamera->shakePointVel.y;

    {
        f32 dist;    // our name

        dist = sqrt(camBikeCamSpace.x * camBikeCamSpace.x + camBikeCamSpace.z * camBikeCamSpace.z);
        xAngle = RAD2DEG(-atan2f(camBikeCamSpace.y, fabs(dist)));
        if (xAngle > 180.0f) {
            xAngle -= 360.0f;
        }
    }

    if (pCamera->shakePointVel.x < 0.0f) {
        if (xAngle < 0.0f) {
            mul = 1.0f;
        } else {
            mul = pSC->decay;
        }
    } else {
        if (xAngle < 0.0f) {
            mul = pSC->decay;
        } else {
            mul = 1.0f;
        }
    }

    if (xAngle < 0.0f) {
        angleChange = -pSC->vel * mul;
    } else if (xAngle > 0.0f) {
        angleChange = pSC->vel * mul;
    } else {
        angleChange = 0.0f;
    }

    pCamera->shakePointVel.x += angleChange;

    pSC->twitchWait--;

    if (RandomGetNDRange(0, 0xFFFF) % pSC->twitchfreq == 1) {
        pSC->twitchWait = pSC->twitchfreq;
        scale = pSC->twitch / MAX(speed * pSC->twitchspeedscale, 0.01f);
        scale = MAX(scale, 0.1f);
        pCamera->shakePointVel.x += (s32) (RandomGetNDRange(0, 0xFFFF) % 5 - RandomGetNDRange(0, 0xFFFF) % 5) / scale;
        pCamera->shakePointVel.y += (s32) (RandomGetNDRange(0, 0xFFFF) % 5 - RandomGetNDRange(0, 0xFFFF) % 5) / scale;
    }

    pCamera->handShakeAngles.x += pCamera->shakePointVel.x;

    Mat33_SetRotXYZ(&pCamera->mat, pCamera->handShakeAngles.x * (65536.0f / 360.0f), pCamera->handShakeAngles.y * (65536.0f / 360.0f),
            pCamera->handShakeAngles.z * (65536.0f / 360.0f));
}

/*
================
CameraProcess

Moves the players' cameras, each by the function of its mode, shakes them, and turns those behind a bike round when the player looks back
================
*/
void CameraProcess(tTime time)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 i;

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        sCamera *pCamera = &pCameraVar->camera[i];

        CameraProcessLerps(pCamera, time);

        pCamera->oldPos = pCamera->pos;

        if (pCamera->pFnCameraMode) {
            pCameraVar->pCamera = pCamera;
            pCamera->pFnCameraMode(pCamera, time);
        }

        CameraCommonFunctionality(pCamera);

        {
            sMat33 mat;

            Mat33_SetRotXYZ(&mat, pCamera->angleShake.x, pCamera->angleShake.y, pCamera->angleShake.z);
            Mat33_Mul(&pCamera->mat, &pCamera->mat, &mat);
        }

        if (pCamera->mode <= CAMERA_MODE_CHASE_FAR && pCamera->bLookBack && !((sCycle *) pCamera->target.pData)->gameFlow.bIsDead
                && !((sCycle *) pCamera->target.pData)->gameFlow.bFinishedRace && !((sCycle *) pCamera->target.pData)->gameFlow.bTimeOver) {
            static sVec3 delta = { 0.0f, 1.0f, 2.0f };

            Vec3_MulMat(&pCamera->pos, &delta, &((sCycle *) pCamera->target.pData)->renderMat);
            Vec3_AddEq(&pCamera->pos, pCamera->target.pPos);

            pCamera->mat = ((sCycle *) pCamera->target.pData)->renderMat;
            pCamera->mat.Xx = -pCamera->mat.Xx;
            pCamera->mat.Xy = -pCamera->mat.Xy;
            pCamera->mat.Xz = -pCamera->mat.Xz;

            pCamera->mat.Zx = -pCamera->mat.Zx;
            pCamera->mat.Zy = -pCamera->mat.Zy;
            pCamera->mat.Zz = -pCamera->mat.Zz;
        }
    }
}

/*
================
CameraLookAt

Turns the camera to a point, with the horizon level
================
*/
void CameraLookAt(sCamera *pCamera, sVec3 *pPos)
{
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;

    Vec3_Sub(&basisZ, pPos, &pCamera->pos);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(&pCamera->mat, &basisX, &basisY, &basisZ);
}

/*
================
CameraModeMirror

Puts a camera above its bike and turns it to look back
================
*/
void CameraModeMirror(sCamera *pCamera, tTime time)
{
    if (pCamera->target.pData) {
        sCycle *pCycle = pCamera->target.pData;    // our name
        sMat33 mat;

        pCamera->pos = pCycle->pos;

        pCamera->pos.x += pCycle->mat.Yx * 2.0f;
        pCamera->pos.y += pCycle->mat.Yy * 2.0f;
        pCamera->pos.z += pCycle->mat.Yz * 2.0f;

        Mat33_SetRotY(&mat, 0x8000);
        Mat33_Mul(&pCamera->mat, &pCycle->mat, &mat);
    }
}

/*
================
CameraModeFree

Flies about with the first pad: the left stick and the direction buttons turn, cross and triangle move forwards and back, L2 and R2 sideways, L1 and
R1 up and down. Square makes it ten times as fast, circle fifty times, and both together ten times slower. With select held, up and down change the
angle of view
================
*/
void CameraModeFree(sCamera *pCamera, tTime time)
{
    f32 rot = gCameraRotateSpeed;
    f32 strafe = gStrafeDelta;
    f32 fov = gFOVDelta;
    f32 move = gMoveDelta;
    f32 scale = 1.0f;

    if (!InputHeld(INPUT_PAD_1, INPUT_KEY_SELECT)) {
        sInputClass *pInputVar = &gInputVar;
        s8 xAxis;
        s8 yAxis;

        xAxis = pInputVar->padInput[INPUT_PAD_1].analog[0].x;
        yAxis = pInputVar->padInput[INPUT_PAD_1].analog[0].y;

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_SQUARE)) {
            if (InputHeld(INPUT_PAD_1, INPUT_KEY_CIRCLE)) {
                scale = gCameraLowScale;
            } else {
                scale = gCameraMidScale;
            }
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_CIRCLE)) {
            scale = gCameraHighScale;
        }

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_LEFT)) {
            pCamera->angles.y -= rot * scale;
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_RIGHT)) {
            pCamera->angles.y += rot * scale;
        }

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_UP)) {
            pCamera->angles.x += rot * scale;
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_DOWN)) {
            pCamera->angles.x -= rot * scale;
        }

        if (abs(xAxis) > 80) {
            pCamera->angles.y += xAxis * gCameraAnalogRotateSensitivity * 2.0f * sqrtf(scale);
        }

        if (abs(yAxis) > 80) {
            pCamera->angles.x -= yAxis * gCameraAnalogRotateSensitivity * 2.0f * sqrtf(scale);
        }

        Mat33_SetRotXYZ(&pCamera->mat, pCamera->angles.x, pCamera->angles.y, pCamera->angles.z);
    } else {
        if (InputHeld(INPUT_PAD_1, INPUT_KEY_UP)) {
            if (pCamera->viewAngle > 5461) {
                pCamera->viewAngle -= fov;
            }
        }

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_DOWN)) {
            if (pCamera->viewAngle < 32585) {
                pCamera->viewAngle += fov;
            }
        }
    }

    {
        sVec3 srcVec;
        sVec3 dstVec;

        memset(&srcVec, 0, sizeof(sVec3));

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_CROSS)) {
            srcVec.z += move;
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_TRIANGLE)) {
            srcVec.z -= move;
        }

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_L2)) {
            srcVec.x -= strafe;
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_R2)) {
            srcVec.x += strafe;
        }

        if (InputHeld(INPUT_PAD_1, INPUT_KEY_L1)) {
            srcVec.y += strafe;
        } else if (InputHeld(INPUT_PAD_1, INPUT_KEY_R1)) {
            srcVec.y -= strafe;
        }

        Vec3_Scale(&srcVec, scale);
        Vec3_MulMat(&dstVec, &srcVec, &pCamera->mat);
        Vec3_AddEq(&pCamera->pos, &dstVec);
    }
}

/*
================
CameraModeTrack

Turns a camera beside the track to its target
================
*/
void CameraModeTrack(sCamera *pCamera, tTime time)
{
    CameraLookAt(pCamera, pCamera->target.pPos);
}

/*
================
CameraModeBikeRelative

Puts a camera where the view for its mode has it, seen from its bike, and turns it to the view's point
================
*/
void CameraModeBikeRelative(sCamera *pCamera, tTime time)
{
    s32 viewNum = pCamera->mode - CAMERA_MODE_BIKE_RELATIVE_1;

    pCamera->bike2LookAt = gBikeRelViews[viewNum][0];
    pCamera->bike2Camera = gBikeRelViews[viewNum][1];

    {
        sVec3 v;
        sVec3 lookAt;

        Vec3_MulMat(&v, &pCamera->bike2Camera, pCamera->target.pMat);
        Vec3_Add(&pCamera->pos, pCamera->target.pPos, &v);

        Vec3_MulMat(&v, &pCamera->bike2LookAt, pCamera->target.pMat);
        Vec3_Add(&lookAt, &v, pCamera->target.pPos);

        CameraLookAt(pCamera, &lookAt);
    }
}

/*
================
CameraModeReplayBikeRelative

The same with the view that the replay has given to the camera
================
*/
void CameraModeReplayBikeRelative(sCamera *pCamera, tTime time)
{
    pCamera->bike2LookAt = pCamera->bikeRelVec[1];
    pCamera->bike2Camera = pCamera->bikeRelVec[0];

    {
        sVec3 v;
        sVec3 lookAt;

        Vec3_MulMat(&v, &pCamera->bike2Camera, pCamera->target.pMat);
        Vec3_Add(&pCamera->pos, pCamera->target.pPos, &v);

        Vec3_MulMat(&v, &pCamera->bike2LookAt, pCamera->target.pMat);
        Vec3_Add(&lookAt, &v, pCamera->target.pPos);

        CameraLookAt(pCamera, &lookAt);
    }
}

/*
================
CameraModeReplayBikeRelativeOrbitY

The same, but the camera goes round the bike, a bit further each time
================
*/
void CameraModeReplayBikeRelativeOrbitY(sCamera *pCamera, tTime time)
{
    sMat33 yRotMat;
    sVec3 dst;

    pCamera->bike2LookAt = pCamera->bikeRelVec[1];
    pCamera->bike2Camera = pCamera->bikeRelVec[0];

    Mat33_SetRotY(&yRotMat, pCamera->yRotAng);
    Vec3_MulMat(&dst, &pCamera->bike2Camera, &yRotMat);

    pCamera->bike2Camera = dst;

    {
        sVec3 v;
        sVec3 lookAt;

        Vec3_MulMat(&v, &pCamera->bike2Camera, pCamera->target.pMat);
        Vec3_Add(&pCamera->pos, pCamera->target.pPos, &v);

        Vec3_MulMat(&v, &pCamera->bike2LookAt, pCamera->target.pMat);
        Vec3_Add(&lookAt, &v, pCamera->target.pPos);

        CameraLookAt(pCamera, &lookAt);
    }

    pCamera->yRotAng += (s32) (pCamera->yRotSpeed * (65536.0f / 360.0f));
}

/*
================
CameraSetReplayModeFree

Has a camera of the replay stay where it is, or follow its splines
================
*/
void CameraSetReplayModeFree(sCamera *pCamera)
{
    pCamera->replayMode = CAMERA_REPLAY_FREE;
}

/*
================
CameraSetReplayModeChase

Has a camera of the replay follow its bike
================
*/
void CameraSetReplayModeChase(sCamera *pCamera)
{
    pCamera->replayMode = CAMERA_REPLAY_CHASE;
}

/*
================
CameraSetReplayModeTrack

Has a camera of the replay look at its bike from beside the track
================
*/
void CameraSetReplayModeTrack(sCamera *pCamera)
{
    pCamera->replayMode = CAMERA_REPLAY_TRACK;
}

/*
================
CameraSetReplayModeBikeRelative

Fixes a camera of the replay to its bike
================
*/
void CameraSetReplayModeBikeRelative(sCamera *pCamera)
{
    pCamera->replayMode = CAMERA_REPLAY_BIKE_RELATIVE;
}

/*
================
CameraSetReplayModeBikeRelativeOrbitY

Has a camera of the replay go round its bike
================
*/
void CameraSetReplayModeBikeRelativeOrbitY(sCamera *pCamera)
{
    pCamera->replayMode = CAMERA_REPLAY_BIKE_RELATIVE_ORBIT;
    pCamera->yRotAng = 0;
    pCamera->yRotSpeed = 1.0f;
}

/*
================
CameraSetReplayModeBikeRelativeOrbitYSpeed

Sets how fast it goes round, in degrees for each time
================
*/
void CameraSetReplayModeBikeRelativeOrbitYSpeed(sCamera *pCamera, f32 speed)
{
    pCamera->yRotSpeed = speed;
}

/*
================
CameraModeReplay

Moves a camera of the replay: by its mode there, then along its splines. When both of them have come to their end, starts their scripts
================
*/
void CameraModeReplay(sCamera *pCamera, tTime time)
{
    bool eosp = false;
    bool eosla = false;

    switch (pCamera->replayMode) {
    case CAMERA_REPLAY_FREE:
        break;

    case CAMERA_REPLAY_CHASE:
        CameraModeChase(pCamera, time);
        break;

    case CAMERA_REPLAY_TRACK:
        CameraModeTrack(pCamera, time);
        break;

    case CAMERA_REPLAY_BIKE_RELATIVE:
        CameraModeReplayBikeRelative(pCamera, time);
        break;

    case CAMERA_REPLAY_BIKE_RELATIVE_ORBIT:
        CameraModeReplayBikeRelativeOrbitY(pCamera, time);
        break;
    }

    if (pCamera->bPosSplineFollow) {
        eosp = CameraPosFollowSpline(pCamera, time);
    }

    if (pCamera->bLookAtSplineFollow) {
        eosla = CameraLookAtFollowSpline(pCamera, time);
    }

    if (eosp && eosla) {
        sScriptInstance ScriptInstance;

        if (pCamera->pFnPosSplineFinish && pCamera->pSplinePosScript) {
            SetScriptTime(time);
            pCamera->pFnPosSplineFinish(&ScriptInstance, pCamera->pSplinePosScript);
        }

        if (pCamera->pFnLookAtSplineFinish && pCamera->pSplineLookScript) {
            SetScriptTime(time);
            pCamera->pFnLookAtSplineFinish(&ScriptInstance, pCamera->pSplineLookScript);
        }
    }

    if (pCamera->bHandShake) {
        CameraSetLookAtWithShakeyHand(pCamera, time);
    }
}

/*
================
CameraModeChase

Follows a bike from behind. Place and direction only go a part of the way each time, but the camera never falls back more than one metre. In the
cockpit view it sits at the rider's neck
================
*/
void CameraModeChase(sCamera *pCamera, tTime time)
{
    sQtn qtnTemp;
    sQtn gotoQtn;
    sVec3 tempPos;
    sVec3 gotoPos;
    sVec3 toBike;
    sVec3 extraStart;
    sVec3 bikeCentre;
    sVec3 chaseOffset;

    bikeCentre = *pCamera->target.pPos;
    Vec3_Set(&extraStart, pCamera->target.pMat->Yx, pCamera->target.pMat->Yy, pCamera->target.pMat->Yz);
    Vec3_Scale(&extraStart, 0.5f);
    Vec3_AddEq(&bikeCentre, &extraStart);

    if (pCamera->mode == CAMERA_MODE_CHASE_COCKPIT) {
        chaseOffset = pCamera->chaseOffset;
    } else {
        Vec3_Add(&chaseOffset, &pCamera->chaseOffsetDynamic, &pCamera->chaseOffset);
    }

    Vec3_MulMat(&gotoPos, &chaseOffset, pCamera->target.pMat);
    Vec3_AddEq(&gotoPos, &bikeCentre);

    Vec3_Sub(&tempPos, &gotoPos, &pCamera->pos);
    Vec3_Scale(&tempPos, pCamera->chasePositionLerp);
    Vec3_AddEq(&pCamera->pos, &tempPos);

    if (pCamera->mode == CAMERA_MODE_CHASE_COCKPIT) {
        sVec3 neckPos = { 0.0f, 1.28f, -0.04f };
        sVec3 wPos;

        Vec3_MulMat(&wPos, &neckPos, pCamera->target.pMat);
        Vec3_Add(&pCamera->pos, pCamera->target.pPos, &wPos);
    }

    Vec3_Sub(&toBike, &pCamera->pos, &gotoPos);
    if (Vec3_Len(&toBike) > 1.0f) {
        Vec3_Normalise(&toBike);
        Vec3_Scale(&toBike, 1.0f); // the distance it may fall back
        Vec3_Add(&pCamera->pos, &gotoPos, &toBike);
    }

    {
        sMat33 inheritMat;
        sMat33 xRotMat;
        sMat33 dest;

        inheritMat = *pCamera->target.pMat;
        Mat33_SetRotX(&xRotMat, -pCamera->xAngleDynamic * (65536.0f / 360.0f));
        Mat33_Mul(&dest, &xRotMat, &inheritMat);
        Qtn_FromMat(&gotoQtn, &dest);
    }

    if (pCamera->mode == CAMERA_MODE_CHASE_COCKPIT) {
        sQtn q;

        Qtn_FromMat(&q, &((sCycle *) pCamera->target.pData)->renderMat);
        Qtn_Slerp(&qtnTemp, &pCamera->qtn, &q, pCamera->chaseAngleLerp * 0.25f);
    } else {
        Qtn_Slerp(&qtnTemp, &pCamera->qtn, &gotoQtn, pCamera->chaseAngleLerp);
    }

    pCamera->qtn = qtnTemp;
    Qtn_ToMat(&pCamera->mat, &pCamera->qtn);

    if (!((sCycle *) pCamera->target.pData)->gameFlow.bIsDead) {
        f32 speed;

        speed = ((sCycle *) pCamera->target.pData)->control.speed;
        pCamera->fov = gFOVBase + gFOVSpeedVar * (speed / 6.0f);
    }
}

/*
================
CameraProcessLerps

Moves the values that change over a time, and takes out those that have arrived
================
*/
void CameraProcessLerps(sCamera *pCamera, tTime time)
{
    s32 i;

    for (i = 0; i < pCamera->numLerps; i++) {
        CameraProcessLerp(&pCamera->lerp[i], time);
    }

    for (i = 0; i < pCamera->numLerps; i++) {
        if (pCamera->lerp[i].bDead) {
            s32 j;

            for (j = i + 1; j < pCamera->numLerps; j++) {
                pCamera->lerp[j - 1] = pCamera->lerp[j];
            }

            pCamera->numLerps--;
            i--;
        }
    }
}

/*
================
CameraAddLerp

Has a value change over a time. When the same value is on its way already, the new change should begin from where it is, and take the old one's
place
================
*/
void CameraAddLerp(sCamera *pCamera, sLerp *pLerp)
{
    s32 i;    // our name

    if (pCamera->numLerps < 20) {
        pCamera->lerp[pCamera->numLerps++] = *pLerp;

        for (i = 0; i < pCamera->numLerps - 1; i++) {
            if (pCamera->lerp[i].pVar == pLerp->pVar) {
                s32 j;

                pCamera->lerp[i].bDead = true;
                // BUG: the new one is lerp[numLerps - 1], so it still begins from the value that it was given
                pCamera->lerp[pCamera->numLerps].start = *pCamera->lerp[i].pVar;

                for (j = i + 1; j < pCamera->numLerps; j++) {
                    pCamera->lerp[j - 1] = pCamera->lerp[j];
                }

                pCamera->numLerps--;
            }

            // BUG: so the loop only looks at the first one
            break;
        }
    }
}

/*
================
CameraProcessLerp

Moves a value on to where it should be at this time, and marks it when it has arrived
================
*/
void CameraProcessLerp(sLerp *pLerp, tTime time)
{
    f32 t;

    t = (f32) (time - pLerp->startTime) / (f32) (pLerp->endTime - pLerp->startTime);
    t = MIN(t, 1.0f);

    if (t >= 0.0f) {
        *pLerp->pVar = t * (pLerp->end - pLerp->start) + pLerp->start;
    }

    if (t >= 1.0f) {
        pLerp->bDead = true;
    }
}

/*
================
CameraSetPosition

Puts a camera to a place
================
*/
void CameraSetPosition(sCamera *pCamera, sVec3 *pPos)
{
    pCamera->pos = *pPos;
}

/*
================
CameraSetLookAtFollowSpline

Has the point that a camera looks at move along a spline, between two times that count from currTime
================
*/
void CameraSetLookAtFollowSpline(sCamera *pCamera, sSpline *pSpline, tTime startTime, tTime endTime, tTime currTime, void (*pFn)())
{
    pCamera->bLookAtSplineFollow = true;
    pCamera->pLookAtSpline = pSpline;
    pCamera->lookAtSplineEndTime = endTime + currTime;
    pCamera->lookAtSplineStartTime = startTime + currTime;
    pCamera->pFnLookAtSplineFinish = pFn;
}

/*
================
CameraSetPosFollowSpline

Has a camera move along a spline, between two times that count from currTime
================
*/
void CameraSetPosFollowSpline(sCamera *pCamera, sSpline *pSpline, tTime startTime, tTime endTime, tTime currTime, void (*pFn)())
{
    pCamera->bPosSplineFollow = true;
    pCamera->pPosSpline = pSpline;
    pCamera->posSplineEndTime = endTime + currTime;
    pCamera->posSplineStartTime = startTime + currTime;
    pCamera->pFnPosSplineFinish = pFn;
}

/*
================
CameraPosFollowSpline

Moves a camera along its spline. Returns true at the end of it
================
*/
bool CameraPosFollowSpline(sCamera *pCamera, tTime time)
{
    sVec3 pos;
    f32 t;
    bool eos;

    t = (f32) (time - pCamera->posSplineStartTime) / (f32) (pCamera->posSplineEndTime - pCamera->posSplineStartTime);

    eos = false;

    if (t >= 0.0f) {
        if (t >= 1.0f) {
            pCamera->bPosSplineFollow = false;
            t = 1.0f;
            eos = true;
        }

        SplineInterpolate(pCamera->pPosSpline, t * (pCamera->pPosSpline->numKnots - 1), &pos);

        pCamera->pos = pos;
    }

    return eos;
}

/*
================
CameraLookAtFollowSpline

Turns a camera to the point on its spline, if asked for like somebody who holds it in their hands. Returns true at the end of it
================
*/
bool CameraLookAtFollowSpline(sCamera *pCamera, tTime time)
{
    sVec3 pos;
    f32 t;
    bool eos;

    t = (f32) (time - pCamera->lookAtSplineStartTime) / (f32) (pCamera->lookAtSplineEndTime - pCamera->lookAtSplineStartTime);

    eos = false;

    if (t >= 0.0f) {
        if (t >= 1.0f) {
            pCamera->bLookAtSplineFollow = false;
            t = 1.0f;
            eos = true;
        }

        SplineInterpolate(pCamera->pLookAtSpline, t * (pCamera->pLookAtSpline->numKnots - 1), &pos);

        if (!pCamera->bShakeyFollowSpline) {
            CameraLookAt(pCamera, &pos);
        } else {
            pCamera->target.pPos = &pCamera->shakeyFollowPos;
            pCamera->shakeyFollowPos = pos;
            CameraSetLookAtWithShakeyHand(pCamera, time);
        }
    }

    return eos;
}

/*
================
CameraStopPosFollowSpline

Stops a camera that moves along a spline
================
*/
void CameraStopPosFollowSpline(sCamera *pCamera, tTime time)
{
    pCamera->bPosSplineFollow = false;
}

/*
================
CameraStopLookAtFollowSpline

Stops the point that a camera looks at
================
*/
void CameraStopLookAtFollowSpline(sCamera *pCamera, tTime time)
{
    pCamera->bLookAtSplineFollow = false;
}

/*
================
CameraSetHandTracking

Has a camera of the replay move as if somebody held it in their hands
================
*/
void CameraSetHandTracking(sCamera *pCamera)
{
    pCamera->bHandShake = true;
}

/*
================
CameraStopHandTracking

Ends that
================
*/
void CameraStopHandTracking(sCamera *pCamera, tTime time)
{
    pCamera->bHandShake = false;
}

/*
================
CameraSetShakeyFollowSpline

Has a camera shake while it looks along a spline, as if somebody held it in their hands
================
*/
void CameraSetShakeyFollowSpline(sCamera *pCamera, tTime time)
{
    pCamera->bShakeyFollowSpline = true;
}

/*
================
CameraStopShakeyFollowSpline

Should end that
================
*/
void CameraStopShakeyFollowSpline(sCamera *pCamera, tTime time)
{
    pCamera->bShakeyFollowSpline = true;    // BUG: this turns it on
}

/*
================
CameraSetReplayModeBikeRelVecs

Gives the replay's camera on a bike its view: where it is and where it looks
================
*/
void CameraSetReplayModeBikeRelVecs(sCamera *pCamera, sVec3 *pVec1, sVec3 *pVec2)
{
    pCamera->bikeRelVec[0] = *pVec1;
    pCamera->bikeRelVec[1] = *pVec2;
}

/*
================
CameraDrawModes

Calls CameraDrawMode for each camera, which draws nothing in this version
================
*/
void CameraDrawModes(void)
{
    s32 i;
    sCameraClass *pCameraVar = &gCameraVar;

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        CameraDrawMode(&pCameraVar->camera[i], 1 + i * 20, 26);
    }
}

/*
================
CameraDrawMode

Draws nothing
================
*/
void CameraDrawMode(sCamera *pCamera, s32 x, s32 y)
{
    char buff[255];    // unused, but the debug info lists it
}
