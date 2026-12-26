// SCRIPTFN.c -- the functions that a track's scripts can call

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

/*
================
ScriptFnSfxPlay

Plays the sound effect with the number of parameter 0
================
*/
s32 ScriptFnSfxPlay(sScriptParameters *pParams)
{
    XGSfxScriptPlay(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnSfxStop

Stops the sound effect with the number of parameter 0
================
*/
s32 ScriptFnSfxStop(sScriptParameters *pParams)
{
    XGSfxScriptStop(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnSfxPlayAt

Plays sound effect parameter 0 at the point of parameters 1 to 3
================
*/
s32 ScriptFnSfxPlayAt(sScriptParameters *pParams)
{
    XGSfxScriptPlayAt(pParams->uParameters.scInt[0], pParams->uParameters.scFloat[1], pParams->uParameters.scFloat[2],
            pParams->uParameters.scFloat[3]);

    return 1;
}

/*
================
ScriptFnSfxVol

Sets the volume (parameter 1) of sound effect parameter 0
================
*/
s32 ScriptFnSfxVol(sScriptParameters *pParams)
{
    XGSfxScriptVol(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnSfxPitch

Sets the pitch (parameter 1) of sound effect parameter 0
================
*/
s32 ScriptFnSfxPitch(sScriptParameters *pParams)
{
    XGSfxScriptPitch(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnSfxMasterVol

Sets the volume of all sound effects
================
*/
s32 ScriptFnSfxMasterVol(sScriptParameters *pParams)
{
    XGSfxScriptMasterVol(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnSfxReverbVol

Sets the volume of the reverb, at most the player's volume of the sound effects
================
*/
s32 ScriptFnSfxReverbVol(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];

    if (a1 >= gXGSfxVar.userVol) {
        a1 = gXGSfxVar.userVol;
    }

    XGSfxScriptReverbVol(a1);

    return 1;
}

/*
================
ScriptFnSfxReverbParams

Sets type, depth, delay and feedback of the reverb
================
*/
s32 ScriptFnSfxReverbParams(sScriptParameters *pParams)
{
    XGSfxScriptReverbParams(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1], pParams->uParameters.scInt[2],
            pParams->uParameters.scInt[3]);

    return 1;
}

/*
================
ScriptFnSfxSetFade

Fades the sound effects to volume parameter 0 in the time of parameter 1
================
*/
s32 ScriptFnSfxSetFade(sScriptParameters *pParams)
{
    XGSfxScriptSetFade(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnMusicPlay

Plays the piece of music with the number of parameter 0
================
*/
s32 ScriptFnMusicPlay(sScriptParameters *pParams)
{
    XGMusicScriptPlay(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnMusicVol

Sets the volume of the music
================
*/
s32 ScriptFnMusicVol(sScriptParameters *pParams)
{
    XGMusicScriptVol(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnMusicMasterVol

Sets the master volume of the music
================
*/
s32 ScriptFnMusicMasterVol(sScriptParameters *pParams)
{
    XGMusicScriptMasterVol(pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnMusicFade

Fades the music to volume parameter 0 in the time of parameter 1
================
*/
s32 ScriptFnMusicFade(sScriptParameters *pParams)
{
    XGMusicScriptSetFade(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnMusicPause

Stops the music for a while
================
*/
s32 ScriptFnMusicPause(sScriptParameters *pParams)
{
    XGMusicScriptPause();

    return 1;
}

/*
================
ScriptFnMusicResume

Lets the paused music go on
================
*/
s32 ScriptFnMusicResume(sScriptParameters *pParams)
{
    XGMusicScriptResume();

    return 1;
}

/*
================
ScriptFnSysTime

Returns the time at which the script runs
================
*/
s32 ScriptFnSysTime(sScriptParameters *pParams)
{
    s32 ival;    // our name

    ival = gScriptTriggerVar.time;

    return ival;
}

/*
================
ScriptFnRandGet

Returns a random number between parameters 0 and 1
================
*/
s32 ScriptFnRandGet(sScriptParameters *pParams)
{
    s32 ival;    // our name

    ival = RandomGetRange(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return ival;
}

/*
================
ScriptFnBikeWeaponHits

Not done in this version, always 0
================
*/
s32 ScriptFnBikeWeaponHits(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeWeaponMisses

Not done in this version, always 0
================
*/
s32 ScriptFnBikeWeaponMisses(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeWeaponShots

Returns how many shots the bike has fired
================
*/
s32 ScriptFnBikeWeaponShots(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.TotalShotsFired;
}

/*
================
ScriptFnBikeWeaponSelected

Not done in this version, always 0
================
*/
s32 ScriptFnBikeWeaponSelected(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeWeaponAvailable

Not done in this version, always 0
================
*/
s32 ScriptFnBikeWeaponAvailable(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeFriendlyFire

Not done in this version, always 0
================
*/
s32 ScriptFnBikeFriendlyFire(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeFriendlyKills

Not done in this version, always 0
================
*/
s32 ScriptFnBikeFriendlyKills(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnBikeShield

Returns the bike's shield
================
*/
s32 ScriptFnBikeShield(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 ival;    // our name

    ival = pCycle->shield;

    return ival;
}

/*
================
ScriptFnBikeAmmo

Returns the bike's ammunition
================
*/
s32 ScriptFnBikeAmmo(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 ival;    // our name

    ival = pCycle->ammo;

    return ival;
}

/*
================
ScriptFnBikeBeatenLapRecord

Is to tell if the bike has ridden a lap in less than the best time of the track
================
*/
s32 ScriptFnBikeBeatenLapRecord(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 lapRecordTime = gGameDataVar.bestLapTimes[gGameVar.level];             // BUG: levels count from 1, so this is the next track's
    s32 lapsCompleted = gAIClass.raceAIBikeDetails[pCycle->cycleNum].lapNo;    // BUG: laps count from 1, too, and the next one has no time yet
    s32 lapTime = gRiderStatsVar.riderStats[pCycle->cycleNum].lapTimes[lapsCompleted];

    return lapTime < lapRecordTime;
}

/*
================
ScriptFnBikeCrashes

Returns how often the bike has hit a wall
================
*/
s32 ScriptFnBikeCrashes(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->NumWallCollisions;
}

/*
================
ScriptFnBikeRacePosition

Returns the bike's position in the race
================
*/
s32 ScriptFnBikeRacePosition(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 ival;    // our name

    ival = gAIClass.raceAIBikeDetails[pCycle->cycleNum].racePos;

    return ival;
}

/*
================
ScriptFnBikeLapTime

Is to return the time of the lap that the bike rides
================
*/
s32 ScriptFnBikeLapTime(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 lapsCompleted = gAIClass.raceAIBikeDetails[pCycle->cycleNum].lapNo;    // BUG: counts from 1, so this is the next lap, which has no time yet
    s32 ival;    // our name

    ival = gRiderStatsVar.riderStats[pCycle->cycleNum].lapTimes[lapsCompleted];

    return ival;
}

/*
================
ScriptFnBikeLap

Returns the lap in which the bike is
================
*/
s32 ScriptFnBikeLap(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 ival;    // our name

    ival = gAIClass.raceAIBikeDetails[pCycle->cycleNum].lapNo;

    return ival;
}

/*
================
ScriptFnBikeTotalTime

Returns the sum of the bike's completed laps
================
*/
s32 ScriptFnBikeTotalTime(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 lapsCompleted = gAIClass.raceAIBikeDetails[pCycle->cycleNum].lapNo;
    s32 lapTime = 0;
    s32 ival = 0;
    s32 i = 0;

    for (i = 0; i < lapsCompleted; i++) {
        lapTime += gRiderStatsVar.riderStats[pCycle->cycleNum].lapTimes[i];
    }

    ival = lapTime;

    return ival;
}

/*
================
ScriptFnBikeKills

Not done in this version, always 0
================
*/
s32 ScriptFnBikeKills(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnTrackTotalKills

Not done in this version, always 0
================
*/
s32 ScriptFnTrackTotalKills(sScriptParameters *pParams)
{
    return 0;
}

/*
================
ScriptFnTrackNumberLaps

Returns the number of laps of the race
================
*/
s32 ScriptFnTrackNumberLaps(sScriptParameters *pParams)
{
    s32 ival;    // our name

    ival = gGameVar.numLaps;

    return ival;
}

/*
================
ScriptFnCameraFollowSpline

Lets the camera ride along spline parameter 0 and look along spline parameter 1.
The script of parameter 2 runs at the end
================
*/
s32 ScriptFnCameraFollowSpline(sScriptParameters *pParams)
{
    sSpline *pPosSpline = (sSpline *) pParams->uParameters.scInt[0];
    sSpline *pLookAtSpline = (sSpline *) pParams->uParameters.scInt[1];
    sScript *pScriptCallback = (sScript *) pParams->uParameters.scInt[2];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraSetReplayModeFree(pCamera);

    if (pScriptCallback) {
        pCamera->pSplinePosScript = pScriptCallback;

        if (pLookAtSpline) {
            CameraSetLookAtFollowSpline(pCamera, pLookAtSpline, 0, pLookAtSpline->duration, gScriptTriggerVar.time, NULL);
        }
        if (pPosSpline) {
            CameraSetPosFollowSpline(pCamera, pPosSpline, 0, pPosSpline->duration, gScriptTriggerVar.time, ScriptExecute);
        }
    } else {
        if (pLookAtSpline) {
            CameraSetLookAtFollowSpline(pCamera, pLookAtSpline, 0, pLookAtSpline->duration, gScriptTriggerVar.time, NULL);
        }
        if (pPosSpline) {
            CameraSetPosFollowSpline(pCamera, pPosSpline, 0, pPosSpline->duration, gScriptTriggerVar.time, NULL);
        }
    }

    return 1;
}

/*
================
ScriptFnCameraStopFollowSpline

Takes the camera off its splines
================
*/
s32 ScriptFnCameraStopFollowSpline(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraStopPosFollowSpline(pCamera, gScriptTriggerVar.time);
    CameraStopLookAtFollowSpline(pCamera, gScriptTriggerVar.time);

    return 1;
}

/*
================
ScriptFnCameraStartShake

Shakes the camera as a hand does; parameter 0 is the kind, 0 to 2
================
*/
s32 ScriptFnCameraStartShake(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];
    s32 a1 = pParams->uParameters.scInt[0];

    if (gScriptTriggerVar.bShakey[pCamera->num] == true) {
        if (a1 < 0) {
            a1 = 0;
        }
        if (a1 > 2) {
            a1 = 2;    // BUG: gShakeyCam only has the kinds 0 and 1
        }

        pCamera->shakeyCamNum = a1;

        if (pCamera->bLookAtSplineFollow == true) {
            CameraSetShakeyFollowSpline(pCamera, gScriptTriggerVar.time);
        } else {
            CameraSetHandTracking(pCamera);
        }
    }

    return 1;
}

/*
================
ScriptFnCameraStopShake

Ends the shaking of the camera
================
*/
s32 ScriptFnCameraStopShake(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    if (pCamera->bLookAtSplineFollow == true) {
        CameraStopShakeyFollowSpline(pCamera, gScriptTriggerVar.time);
    } else {
        CameraStopHandTracking(pCamera, gScriptTriggerVar.time);
    }

    return 1;
}

/*
================
ScriptFnCameraAttachToCycle

Attaches the camera of the script to the bike with the number of parameter 0
================
*/
s32 ScriptFnCameraAttachToCycle(sScriptParameters *pParams)
{
    sCycle *pCycle;
    sCamera *pCamera = (sCamera *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 a1 = pParams->uParameters.scInt[0];

    pCycle = gCycleVar.pCycles[a1];

    if (CameraIsAttached(pCamera)) {
        CameraDetach(pCamera);
    }
    CameraAttachToCycle(pCamera, pCycle);

    return 1;
}

/*
================
ScriptFnCycleAttachToCamera

Attaches the camera with the number of parameter 0 to the bike of the script
================
*/
s32 ScriptFnCycleAttachToCamera(sScriptParameters *pParams)
{
    sCamera *pCamera;
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 a1 = pParams->uParameters.scInt[0];

    pCamera = &gCameraVar.camera[a1];

    if (CameraIsAttached(pCamera)) {
        CameraDetach(pCamera);
    }
    CameraAttachToCycle(pCamera, pCycle);

    return 1;
}

/*
================
ScriptFnCameraAttachToWeapon

Not done in this version, does nothing
================
*/
s32 ScriptFnCameraAttachToWeapon(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnCameraLookAt

Not done in this version, does nothing
================
*/
s32 ScriptFnCameraLookAt(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnCameraDetach

Takes the camera off the bike to which it is attached
================
*/
s32 ScriptFnCameraDetach(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name

    CameraDetach(pCamera);

    return 1;
}

/*
================
ScriptFnVfxSnowFlurry

Starts a flurry of snow at the point of parameter 0
================
*/
s32 ScriptFnVfxSnowFlurry(sScriptParameters *pParams)
{
    VfxTrgSnowFlurry((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxSandStorm

Starts a sand storm at the point of parameter 0
================
*/
s32 ScriptFnVfxSandStorm(sScriptParameters *pParams)
{
    VfxTrgSandStorm((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxSandStormLight

Starts a light sand storm at the point of parameter 0
================
*/
s32 ScriptFnVfxSandStormLight(sScriptParameters *pParams)
{
    VfxTrgSandStormLight((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxSandFalling

Lets sand fall from the point of parameter 0
================
*/
s32 ScriptFnVfxSandFalling(sScriptParameters *pParams)
{
    VfxTrgSandFalling((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxBlueLighting

Draws blue lightning between the points of parameters 0 and 1
================
*/
s32 ScriptFnVfxBlueLighting(sScriptParameters *pParams)
{
    VfxTrgBlueLightning((sVfx_TrigPoint *) pParams->uParameters.scInt[0], (sVfx_TrigPoint *) pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnVfxFog

Draws fog between the points of parameters 0 and 1
================
*/
s32 ScriptFnVfxFog(sScriptParameters *pParams)
{
    VfxTrgFog((sVfx_TrigPoint *) pParams->uParameters.scInt[0], (sVfx_TrigPoint *) pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnVfxRainAmount

Sets how much rain falls in front of the camera
================
*/
s32 ScriptFnVfxRainAmount(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name

    VfxTrgRainAmount(a1, pCamera);

    return 1;
}

/*
================
ScriptFnVfxSnowAmount

Sets how much snow falls in front of the camera
================
*/
s32 ScriptFnVfxSnowAmount(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name

    VfxTrgSnowAmount(a1, pCamera);

    return 1;
}

/*
================
ScriptFnVfxRedArcing

Draws red arcs between the points of parameters 0 and 1
================
*/
s32 ScriptFnVfxRedArcing(sScriptParameters *pParams)
{
    VfxTrgRedArcing((sVfx_TrigPoint *) pParams->uParameters.scInt[0], (sVfx_TrigPoint *) pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnVfxShootingStar

Lets a star shoot from the point of parameter 0 to that of parameter 1
================
*/
s32 ScriptFnVfxShootingStar(sScriptParameters *pParams)
{
    VfxTrgShootingStar((sVfx_TrigPoint *) pParams->uParameters.scInt[0], (sVfx_TrigPoint *) pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnCameraSetFree

Frees the camera from bikes and track
================
*/
s32 ScriptFnCameraSetFree(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraSetReplayModeFree(pCamera);

    return 1;
}

/*
================
ScriptFnCameraSetChase

Lets the camera chase its bike
================
*/
s32 ScriptFnCameraSetChase(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraSetReplayModeChase(pCamera);

    return 1;
}

/*
================
ScriptFnCameraSetTrack

Shows the race from the cameras at the track
================
*/
s32 ScriptFnCameraSetTrack(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraSetReplayModeTrack(pCamera);

    XGSfxTriggerReplayFudge();

    return 1;
}

/*
================
ScriptFnCameraSetBikeRelative

Fixes the camera to its bike: parameters 0 to 2 and 3 to 5 are the two points
================
*/
s32 ScriptFnCameraSetBikeRelative(sScriptParameters *pParams)
{
    sVec3 Point1;
    sVec3 Point2;
    f32 a1 = pParams->uParameters.scFloat[0];
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    f32 a5 = pParams->uParameters.scFloat[4];
    f32 a6 = pParams->uParameters.scFloat[5];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    Point1.x = a1;
    Point1.y = a2;
    Point1.z = a3;
    Point2.x = a4;
    Point2.y = a5;
    Point2.z = a6;

    CameraSetReplay(pCamera);
    CameraSetReplayModeBikeRelative(pCamera);
    CameraSetReplayModeBikeRelVecs(pCamera, &Point1, &Point2);

    return 1;
}

/*
================
ScriptFnCameraSetBikeOrbit

Lets the camera circle round its bike: parameter 0 is the speed, 1 to 3 the point
================
*/
s32 ScriptFnCameraSetBikeOrbit(sScriptParameters *pParams)
{
    sVec3 Point1;
    sVec3 Point2;
    f32 a1 = pParams->uParameters.scFloat[0];
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    Point1.x = a2;
    Point1.y = a3;
    Point1.z = a4;
    Point2.x = 0.0f;
    Point2.y = 1.0f;
    Point2.z = 0.0f;

    CameraSetReplay(pCamera);
    CameraSetReplayModeBikeRelativeOrbitY(pCamera);
    CameraSetReplayModeBikeRelVecs(pCamera, &Point1, &Point2);
    CameraSetReplayModeBikeRelativeOrbitYSpeed(pCamera, a1);

    return 1;
}

/*
================
ScriptFnCycleSet

Makes the bike with the number of parameter 0 the object of the script
================
*/
s32 ScriptFnCycleSet(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];

    gScriptTriggerVar.ScriptInstance.pObject = (struct _sObject *) gCycleVar.pCycles[a1];

    return 1;
}

/*
================
ScriptFnCameraSet

Not done in this version, does nothing
================
*/
s32 ScriptFnCameraSet(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnStartGame

Ends the flight over the track and lets the race begin
================
*/
s32 ScriptFnStartGame(sScriptParameters *pParams)
{
    GameEndStartup();

    return 1;
}

/*
================
ScriptFnMusicMix

Mixes track parameter 0 of the music to volume parameter 1
================
*/
s32 ScriptFnMusicMix(sScriptParameters *pParams)
{
    XGMusicScriptMix(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);

    return 1;
}

/*
================
ScriptFnCameraGetFOV

Returns the camera's angle of view: the four bytes of the f32, as the scripts keep a value of either kind in the same place
================
*/
s32 ScriptFnCameraGetFOV(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    return *(s32 *) &pCamera->fov;
}

/*
================
ScriptFnCameraSetFOV

Moves the angle of view from parameter 1 to parameter 2 in the time of parameter 3,
or sets it at once if the time is 1
================
*/
s32 ScriptFnCameraSetFOV(sScriptParameters *pParams)
{
    sLerp Lerp;
    s32 a1 = GetCameraNum();
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];

    if (a4 == 1.0) {
        gCameraVar.camera[a1].fov = a2;

        return 1;
    }

    Lerp.pVar = &gCameraVar.camera[a1].fov;
    Lerp.start = a2;
    Lerp.end = a3;
    Lerp.bDead = false;
    Lerp.startTime = gScriptTriggerVar.time;
    Lerp.endTime = gScriptTriggerVar.time + a4;

    CameraAddLerp(&gCameraVar.camera[a1], &Lerp);

    return 1;
}

/*
================
ScriptFnVfxGetRainAmount

Returns how much rain falls in front of the camera
================
*/
s32 ScriptFnVfxGetRainAmount(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name
    s32 ival;    // our name

    ival = VfxTrgGetRain(pCamera);

    return ival;
}

/*
================
ScriptFnVfxGetSnowAmount

Returns how much snow falls in front of the camera
================
*/
s32 ScriptFnVfxGetSnowAmount(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name
    s32 ival;    // our name

    ival = VfxTrgGetSnow(pCamera);

    return ival;
}

/*
================
ScriptFnEmpty

Does nothing
================
*/
s32 ScriptFnEmpty(sScriptParameters *pParams)
{
    return 1;
}

/*
================
TimerCallBackScriptExecute

Runs the script of a timer that has run out, with the object for which it was set, and deletes the timer
================
*/
void TimerCallBackScriptExecute(sTimerScript *pTimerScript, tTime time)
{
    sScriptInstance pScriptInstance;
    void *pTempData = gScriptTriggerVar.ScriptInstance.pObject;

    gScriptTriggerVar.time = time;
    gScriptTriggerVar.ScriptInstance.pObject = (struct _sObject *) gScriptTriggerVar.timercalls[pTimerScript->TimerNumber].pData;
    gScriptTriggerVar.CollisionObjectType = gScriptTriggerVar.timercalls[pTimerScript->TimerNumber].CollisionObjectType;

    ScriptExecute(&pScriptInstance, pTimerScript->pScript);

    gScriptTriggerVar.ScriptInstance.pObject = (struct _sObject *) pTempData;

    GmTimerDelete(pTimerScript->TimerNumber);
    pTimerScript->pScript = NULL;
}

/*
================
ScriptFnSetupTimer

Lets the script of parameter 1 run after the time of parameter 0
================
*/
s32 ScriptFnSetupTimer(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];
    s32 timer = GmTimerCreate();    // our name

    GmTimerSet(timer, a1);
    GmTimerSetMode(timer, TIMER_COUNTS_DOWN);

    gScriptTriggerVar.timercalls[timer].TimerNumber = timer;
    gScriptTriggerVar.timercalls[timer].pScript = (sScript *) pParams->uParameters.scInt[1];
    gScriptTriggerVar.timercalls[timer].pData = gScriptTriggerVar.ScriptInstance.pObject;
    gScriptTriggerVar.timercalls[timer].CollisionObjectType = gScriptTriggerVar.CollisionObjectType;
    gScriptTriggerVar.timercalls[timer].time = gScriptTriggerVar.time;

    GmTimerSetCallback(timer, TimerCallBackScriptExecute, &gScriptTriggerVar.timercalls[timer]);

    return 1;
}

/*
================
ScriptFnBikeGetWeaponHits

Returns how often the bike has hit another
================
*/
s32 ScriptFnBikeGetWeaponHits(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.TotalHits;
}

/*
================
ScriptFnBikeGetFiredUpon

Returns how often others have fired at the bike
================
*/
s32 ScriptFnBikeGetFiredUpon(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.TotalFiredUpon;
}

/*
================
ScriptFnBikeGetFriendlyFire

Returns how often the bike has hit one of its own team
================
*/
s32 ScriptFnBikeGetFriendlyFire(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.FriendlyHits;
}

/*
================
ScriptFnBikeGetTotalShotsFired

Returns how many shots the bike has fired
================
*/
s32 ScriptFnBikeGetTotalShotsFired(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.TotalShotsFired;
}

/*
================
ScriptFnBikeGetOutOfAmmo

Returns how often the bike has run out of ammunition
================
*/
s32 ScriptFnBikeGetOutOfAmmo(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    return pCycle->WeaponAI.outofammo;
}

/*
================
ScriptFnBikeGetCurrentWeapon

Returns the type of the bike's weapon
================
*/
s32 ScriptFnBikeGetCurrentWeapon(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 ival;    // our name

    ival = pCycle->WeaponAI.pCurrentWeapon->type;

    return ival;
}

/*
================
ScriptFnCameraSetPosVec

Puts the free camera at a point and lets it look at another: both stand in the object of parameter 0
================
*/
s32 ScriptFnCameraSetPosVec(sScriptParameters *pParams)
{
    f32 *a1 = (f32 *) pParams->uParameters.scInt[0];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];
    sVec3 temp = { 0.0f, 0.0f, 0.0f };

    CameraSetReplay(pCamera);
    CameraSetReplayModeFree(pCamera);

    temp.x = a1[10];
    temp.y = a1[11];
    temp.z = a1[12];
    CameraSetPosition(pCamera, &temp);

    temp.x = a1[23];
    temp.y = a1[24];
    temp.z = a1[25];
    CameraLookAt(pCamera, &temp);

    return 1;
}

/*
================
ScriptFnCameraSetLerpY

Moves the camera's distance in Y from parameter 1 to 2 and its angle from parameter 4 to 5,
in the time of parameter 3
================
*/
s32 ScriptFnCameraSetLerpY(sScriptParameters *pParams)
{
    sLerp Lerp;
    sLerp Lerp1;
    s8 cameranum = GetCameraNum();    // our name
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    f32 a5 = pParams->uParameters.scFloat[4];
    f32 a6 = pParams->uParameters.scFloat[5];

    Lerp.pVar = &gCameraVar.camera[cameranum].chaseOffsetDynamic.y;
    Lerp.start = a2;
    Lerp.end = a3;
    Lerp.bDead = false;
    Lerp.startTime = gScriptTriggerVar.time;
    Lerp.endTime = gScriptTriggerVar.time + a4;

    Lerp1.pVar = &gCameraVar.camera[cameranum].xAngleDynamic;
    Lerp1.start = a5;
    Lerp1.end = a6;
    Lerp1.bDead = false;
    Lerp1.startTime = gScriptTriggerVar.time;
    Lerp1.endTime = gScriptTriggerVar.time + a4;

    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp);
    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp1);

    return 1;
}

/*
================
ScriptFnCameraSetLerpX

Moves the camera's distance in X from parameter 1 to 2 and its angle from parameter 4 to 5,
in the time of parameter 3
================
*/
s32 ScriptFnCameraSetLerpX(sScriptParameters *pParams)
{
    sLerp Lerp;
    sLerp Lerp1;
    s8 cameranum = GetCameraNum();    // our name
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    f32 a5 = pParams->uParameters.scFloat[4];
    f32 a6 = pParams->uParameters.scFloat[5];

    Lerp.pVar = &gCameraVar.camera[cameranum].chaseOffsetDynamic.x;
    Lerp.start = a2;
    Lerp.end = a3;
    Lerp.bDead = false;
    Lerp.startTime = gScriptTriggerVar.time;
    Lerp.endTime = gScriptTriggerVar.time + a4;

    Lerp1.pVar = &gCameraVar.camera[cameranum].xAngleDynamic;
    Lerp1.start = a5;
    Lerp1.end = a6;
    Lerp1.bDead = false;
    Lerp1.startTime = gScriptTriggerVar.time;
    Lerp1.endTime = gScriptTriggerVar.time + a4;

    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp);
    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp1);

    return 1;
}

/*
================
ScriptFnCameraSetLerpZ

Moves the camera's distance in Z from parameter 1 to 2 and its angle from parameter 4 to 5,
in the time of parameter 3
================
*/
s32 ScriptFnCameraSetLerpZ(sScriptParameters *pParams)
{
    sLerp Lerp;
    sLerp Lerp1;
    s8 cameranum = GetCameraNum();    // our name
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    f32 a5 = pParams->uParameters.scFloat[4];
    f32 a6 = pParams->uParameters.scFloat[5];

    Lerp.pVar = &gCameraVar.camera[cameranum].chaseOffsetDynamic.z;
    Lerp.start = a2;
    Lerp.end = a3;
    Lerp.bDead = false;
    Lerp.startTime = gScriptTriggerVar.time;
    Lerp.endTime = gScriptTriggerVar.time + a4;

    Lerp1.pVar = &gCameraVar.camera[cameranum].xAngleDynamic;
    Lerp1.start = a5;
    Lerp1.end = a6;
    Lerp1.bDead = false;
    Lerp1.startTime = gScriptTriggerVar.time;
    Lerp1.endTime = gScriptTriggerVar.time + a4;

    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp);
    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp1);

    return 1;
}

/*
================
ScriptFnShieldRecharge

Recharges the shield of a bike on the recharge lane, a step in every 100 ms
================
*/
s32 ScriptFnShieldRecharge(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->rechargeShield = 1;

    if (!pCycle->VfxShieldCharge) {
        pCycle->VfxShieldCharge = VfxAddNew(0x341, pCycle, 0, NULL, NULL, NULL, "Increase shield");
    }

    if (!pCycle->EnteredShieldRecharge) {
        pCycle->EnteredShieldRecharge = gScriptTriggerVar.time;
    }

    if (gScriptTriggerVar.time - pCycle->EnteredShieldRecharge >= 100) {
        pCycle->shield += pCycle->itemList[PLAYERITEM_SHIELD_CHARGE].val;
        pCycle->EnteredShieldRecharge = 0;
    }

    if (pCycle->shield >= pCycle->shieldMax) {
        pCycle->shield = pCycle->shieldMax;
    } else if (pCycle->type < 4 && !gXGSfxVar.shieldHandle[pCycle->sfxScreen]) {
        gXGSfxVar.shieldHandle[pCycle->sfxScreen] = 1;
    }

    return 1;
}

/*
================
ScriptFnAmmoRecharge

Recharges the ammunition of a bike on the recharge lane, a step in every 100 ms
================
*/
s32 ScriptFnAmmoRecharge(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->rechargeAmmo = 1;

    if (!pCycle->VfxAmmoCharge) {
        pCycle->VfxAmmoCharge = VfxAddNew(0x341, pCycle, 0, NULL, NULL, NULL, "Increase ammo");
    }

    if (!pCycle->EnteredAmmoRecharge) {
        pCycle->EnteredAmmoRecharge = gScriptTriggerVar.time;
    }

    if (gScriptTriggerVar.time - pCycle->EnteredAmmoRecharge >= 100) {
        pCycle->ammo += pCycle->itemList[PLAYERITEM_AMMO_CHARGE].val;
        pCycle->EnteredAmmoRecharge = 0;
    }

    if (pCycle->ammo >= pCycle->ammoMax) {
        pCycle->ammo = pCycle->ammoMax;
    } else if (pCycle->type < 4 && !gXGSfxVar.ammoHandle[pCycle->sfxScreen]) {
        gXGSfxVar.ammoHandle[pCycle->sfxScreen] = 1;
    }

    return 1;
}

/*
================
ScriptFnBikeGetSpeed

Returns the bike's speed in miles per hour, the four bytes of the f32; for a camera, that of the bike at which it looks
================
*/
s32 ScriptFnBikeGetSpeed(sScriptParameters *pParams)
{
    sCycle *pCycle;
    sCamera *pCamera;

    if (gScriptTriggerVar.CollisionObjectType == 0) {
        pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
    } else {
        pCamera = (sCamera *) gScriptTriggerVar.ScriptInstance.pObject;
        pCycle = gCycleVar.pCycles[pCamera->num];
    }

    return *(s32 *) &pCycle->control.milesPerHour;
}

/*
================
ScriptFnCameraReverseOrbit

Turns the direction in which the camera circles round, in the time of parameter 1
================
*/
s32 ScriptFnCameraReverseOrbit(sScriptParameters *pParams)
{
    sLerp Lerp;
    s8 cameranum = GetCameraNum();    // our name
    s32 a2 = pParams->uParameters.scInt[1];

    Lerp.pVar = &gCameraVar.camera[cameranum].yRotSpeed;
    Lerp.start = gCameraVar.camera[cameranum].yRotSpeed;
    Lerp.end = -gCameraVar.camera[cameranum].yRotSpeed;
    Lerp.bDead = false;
    Lerp.startTime = gScriptTriggerVar.time;
    Lerp.endTime = gScriptTriggerVar.time + a2;

    CameraAddLerp(&gCameraVar.camera[cameranum], &Lerp);

    return 1;
}

/*
================
ScriptFnAnimPlay

Plays animation parameter 1 of the track's object parameter 0 with the speed of parameter 2;
if parameter 3 isn't 0, again and again
================
*/
s32 ScriptFnAnimPlay(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SkelAnimPlay(&pWorldVar->pAnimations[i].channel, (sSkelAnimDef *) pParams->uParameters.scInt[1],
                    pParams->uParameters.scInt[2], gScriptTriggerVar.time);

            if (pParams->uParameters.scInt[3]) {
                pWorldVar->pAnimations[i].channel.flags |= SKELANIM_FLAGS_LOOPING;
            }
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnAnimPlayNext

Not done in this version, does nothing
================
*/
s32 ScriptFnAnimPlayNext(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnAnimStop

Stops the animation of the track's object parameter 0
================
*/
s32 ScriptFnAnimStop(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SkelAnimStop(&pWorldVar->pAnimations[i].channel, gScriptTriggerVar.time);
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnAnimPause

Not done in this version, does nothing
================
*/
s32 ScriptFnAnimPause(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnAnimResume

Not done in this version, does nothing
================
*/
s32 ScriptFnAnimResume(sScriptParameters *pParams)
{
    return 1;
}

/*
================
ScriptFnAnimGetState

Returns the flags of the animation of the track's object parameter 0
================
*/
s32 ScriptFnAnimGetState(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            return pWorldVar->pAnimations[i].channel.flags;
        }
    }

    return 0;
}

/*
================
ScriptFnSplinePlay

Moves the track's object parameter 0 along spline parameter 1; parameter 2 is the start, 3 the speed
================
*/
s32 ScriptFnSplinePlay(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SplineAnimPlay(&pWorldVar->pAnimations[i].splineAnim, (sSpline *) pParams->uParameters.scInt[1],
                    pParams->uParameters.scFloat[2], pParams->uParameters.scFloat[3], gScriptTriggerVar.time);
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnSplineStop

Takes the track's object parameter 0 off its spline
================
*/
s32 ScriptFnSplineStop(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SplineAnimStop(&pWorldVar->pAnimations[i].splineAnim, gScriptTriggerVar.time);
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnSplinePause

Stops the track's object parameter 0 on its spline for a while
================
*/
s32 ScriptFnSplinePause(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SplineAnimPause(&pWorldVar->pAnimations[i].splineAnim, gScriptTriggerVar.time);
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnSplineResume

Lets the paused object parameter 0 move on along its spline
================
*/
s32 ScriptFnSplineResume(sScriptParameters *pParams)
{
    sWorldClass *pWorldVar = &gWorldVar;
    sWorld *pWorld = pWorldVar->pWorld;
    sSkeletonDef *pSkeletonDef;
    u32 i;

    for (i = 0; i < pWorld->numAnimations; i++) {
        pSkeletonDef = pWorld->ppSkeletonDefs[i];

        if (pSkeletonDef == (sSkeletonDef *) pParams->uParameters.scInt[0]) {
            SplineAnimResume(&pWorldVar->pAnimations[i].splineAnim, gScriptTriggerVar.time);
            break;
        }
    }

    return 1;
}

/*
================
ScriptFnVfxBikeHeadlights

Switches the headlights of the bike on or off
================
*/
s32 ScriptFnVfxBikeHeadlights(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];

    VfxTrgHeadlights((sCycle *) gScriptTriggerVar.ScriptInstance.pObject, a1);

    return 1;
}

/*
================
ScriptFnVfxHeatHaze

Lets the air flicker at the point of parameter 0
================
*/
s32 ScriptFnVfxHeatHaze(sScriptParameters *pParams)
{
    VfxTrgHeatHaze((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxDepthOfField

Blurs what is farther from the camera than parameter 0
================
*/
s32 ScriptFnVfxDepthOfField(sScriptParameters *pParams)
{
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];    // our name

    VfxTrgDepthOfField(pParams->uParameters.scFloat[0], pCamera);

    return 1;
}

/*
================
ScriptFnVfxTempleFireAdd

Adds a fire of the temple at the point of parameter 0
================
*/
s32 ScriptFnVfxTempleFireAdd(sScriptParameters *pParams)
{
    VfxTrgTempleFireAdd((sVfx_TrigPoint *) pParams->uParameters.scInt[0]);

    return 1;
}

/*
================
ScriptFnVfxTempleFireKillAll

Puts all fires of the temple out
================
*/
s32 ScriptFnVfxTempleFireKillAll(sScriptParameters *pParams)
{
    VfxTrgTempleFireKillAll();

    return 1;
}

/*
================
ScriptFnCameraFollowSplineTime

As ScriptFnCameraFollowSpline, but parameter 3 is the time for both splines
================
*/
s32 ScriptFnCameraFollowSplineTime(sScriptParameters *pParams)
{
    sSpline *pPosSpline = (sSpline *) pParams->uParameters.scInt[0];
    sSpline *pLookAtSpline = (sSpline *) pParams->uParameters.scInt[1];
    sScript *pScriptCallback = (sScript *) pParams->uParameters.scInt[2];
    s32 a3 = pParams->uParameters.scInt[3];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    CameraSetReplay(pCamera);
    CameraSetReplayModeFree(pCamera);

    if (pScriptCallback) {
        pCamera->pSplinePosScript = pScriptCallback;

        if (pLookAtSpline) {
            CameraSetLookAtFollowSpline(pCamera, pLookAtSpline, 0, a3, gScriptTriggerVar.time, NULL);
        }
        if (pPosSpline) {
            CameraSetPosFollowSpline(pCamera, pPosSpline, 0, a3, gScriptTriggerVar.time, ScriptExecute);
        }
    } else {
        if (pLookAtSpline) {
            CameraSetLookAtFollowSpline(pCamera, pLookAtSpline, 0, a3, gScriptTriggerVar.time, NULL);
        }
        if (pPosSpline) {
            CameraSetPosFollowSpline(pCamera, pPosSpline, 0, a3, gScriptTriggerVar.time, NULL);
        }
    }

    return 1;
}

/*
================
ScriptFnCameraStartFOVDist

Lets the camera's angle of view follow the distance of the bike: parameter 0 is the angle without distance,
parameter 1 that at the distance of now
================
*/
s32 ScriptFnCameraStartFOVDist(sScriptParameters *pParams)
{
    sVec3 delta = { 0.0f, 0.0f, 0.0f };
    f32 a1 = pParams->uParameters.scFloat[0];
    f32 a2 = pParams->uParameters.scFloat[1];
    s8 cameranum = GetCameraNum();    // our name
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    Vec3_Sub(&delta, &pCycle->pos, &gCameraVar.camera[cameranum].pos);

    gScriptTriggerVar.ScriptCameraLerps[cameranum].bike = pCycle->cycleNum;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].camera = cameranum;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].bAlive = true;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].minfov = a1;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].multipler = (a2 - a1) / Vec3_Len(&delta);

    return 1;
}

/*
================
ScriptFnCameraStopFOVDist

Ends that the camera's angle of view follows the distance of the bike
================
*/
s32 ScriptFnCameraStopFOVDist(sScriptParameters *pParams)
{
    s8 cameranum = GetCameraNum();    // our name

    gScriptTriggerVar.ScriptCameraLerps[cameranum].camera = 0;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].bAlive = false;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].minfov = 0.0f;
    gScriptTriggerVar.ScriptCameraLerps[cameranum].multipler = 0.0f;

    return 1;
}

/*
================
ScriptFnCameraAllowShake

Lets the scripts shake the camera with the number of parameter 0, or the current one if it is -1
================
*/
s32 ScriptFnCameraAllowShake(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    // BUG: forbids the shaking, as ScriptFnCameraDisAllowShake does
    if (a1 == -1) {
        gScriptTriggerVar.bShakey[pCamera->num] = false;
    } else {
        gScriptTriggerVar.bShakey[a1] = false;
    }

    return 1;
}

/*
================
ScriptFnCameraDisAllowShake

Forbids the scripts to shake the camera with the number of parameter 0, or the current one if it is -1
================
*/
s32 ScriptFnCameraDisAllowShake(sScriptParameters *pParams)
{
    s32 a1 = pParams->uParameters.scInt[0];
    sCamera *pCamera = &gCameraVar.camera[GetCameraNum()];

    if (a1 == -1) {
        gScriptTriggerVar.bShakey[pCamera->num] = false;
    } else {
        gScriptTriggerVar.bShakey[a1] = false;
    }

    return 1;
}

/*
================
ScriptFnBikeEnableBoost

Switches the turbo of the bike on
================
*/
s32 ScriptFnBikeEnableBoost(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bBoost = true;

    return 1;
}

/*
================
ScriptFnBikeDisableBoost

Switches the turbo of the bike off
================
*/
s32 ScriptFnBikeDisableBoost(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bBoost = false;

    return 1;
}

/*
================
ScriptFnBikeEnableWeapons

Switches the weapons of the bike on
================
*/
s32 ScriptFnBikeEnableWeapons(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bWeapons = true;

    return 1;
}

/*
================
ScriptFnBikeDisableWeapons

Switches the weapons of the bike off
================
*/
s32 ScriptFnBikeDisableWeapons(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bWeapons = false;

    return 1;
}

/*
================
ScriptFnBikeEnablePhysics

Switches the physics of the bike on
================
*/
s32 ScriptFnBikeEnablePhysics(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bPhysics = true;

    return 1;
}

/*
================
ScriptFnBikeDisablePhysics

Switches the physics of the bike off
================
*/
s32 ScriptFnBikeDisablePhysics(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->bPhysics = false;

    return 1;
}

/*
================
ScriptFnBikeEnableCollisionOptim

Marks the bike as one on the ground, whose collisions need less work
================
*/
s32 ScriptFnBikeEnableCollisionOptim(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->jumpState = JUMP_ALLOWED;

    return 1;
}

/*
================
ScriptFnBikeDisableCollisionOptim

Marks the bike as one in a jump, whose collisions need all the work
================
*/
s32 ScriptFnBikeDisableCollisionOptim(sScriptParameters *pParams)
{
    sCycle *pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;

    pCycle->jumpState = JUMP_EXPECT_LANDING;

    return 1;
}

/*
================
ScriptFnVfxCameraFlashesOn

Lets the spectators take pictures with flashes
================
*/
s32 ScriptFnVfxCameraFlashesOn(sScriptParameters *pParams)
{
    gVfxVar.camFlashesOn = 1;

    return 1;
}

/*
================
ScriptFnVfxCameraFlashesOff

Ends the flashes of the spectators' cameras
================
*/
s32 ScriptFnVfxCameraFlashesOff(sScriptParameters *pParams)
{
    gVfxVar.camFlashesOn = 0;

    return 1;
}

/*
================
ScriptFnSunLightOn

Switches the light of the sun on, as in a tunnel after its end
================
*/
s32 ScriptFnSunLightOn(sScriptParameters *pParams)
{
    gLightVar.pLightRes->numSunLights = gScriptTriggerVar.LvlNumSuns;

    return 1;
}

/*
================
ScriptFnSunLightOff

Switches the light of the sun off, as in a tunnel
================
*/
s32 ScriptFnSunLightOff(sScriptParameters *pParams)
{
    gLightVar.pLightRes->numSunLights = 0;

    return 1;
}

/*
================
ScriptFnCameraSetPopValue

Sets how far the camera of the script sees
================
*/
s32 ScriptFnCameraSetPopValue(sScriptParameters *pParams)
{
    sCamera *pCamera = (sCamera *) gScriptTriggerVar.ScriptInstance.pObject;
    f32 a1 = pParams->uParameters.scFloat[0];

    pCamera->popvalue = a1;

    return 1;
}

/*
================
ScriptFnCameraOcclusionValue

Hides (parameter 1 is 1) or shows (0) group parameter 0 of the track for the camera of the script
================
*/
s32 ScriptFnCameraOcclusionValue(sScriptParameters *pParams)
{
    sCamera *pCamera = (sCamera *) gScriptTriggerVar.ScriptInstance.pObject;
    s32 a1 = pParams->uParameters.scInt[0];
    s32 a2 = pParams->uParameters.scInt[1];

    if (a2 == 0) {
        pCamera->occlusionflags &= ~(1 << (a1 + 5));
    }
    if (a2 == 1) {
        pCamera->occlusionflags |= 1 << (a1 + 5);
    }

    return 1;
}

/*
================
ScriptFnCameraSetFog

Moves the camera's fog to the values of parameters 1 to 4 in the time of parameter 0, or sets it at once if that is 0
================
*/
s32 ScriptFnCameraSetFog(sScriptParameters *pParams)
{
    sLerp Lerp;
    sLerp Lerp1;
    sLerp Lerp2;
    sLerp Lerp3;
    s32 a1 = pParams->uParameters.scInt[0];
    f32 a2 = pParams->uParameters.scFloat[1];
    f32 a3 = pParams->uParameters.scFloat[2];
    f32 a4 = pParams->uParameters.scFloat[3];
    f32 a5 = pParams->uParameters.scFloat[4];
    s32 camnum = GetCameraNum();

    if (a1 == 0) {
        gCameraVar.camera[camnum].fogIntAdd = a2;
        gCameraVar.camera[camnum].fogDistance = a3;
        gCameraVar.camera[camnum].fogDistAdd = a4;
        gCameraVar.camera[camnum].fogDistScale = a5;
    } else {
        Lerp.pVar = &gCameraVar.camera[camnum].fogIntAdd;
        Lerp.start = gCameraVar.camera[camnum].fogIntAdd;
        Lerp.end = a2;
        Lerp.bDead = false;
        Lerp.startTime = gScriptTriggerVar.time;
        Lerp.endTime = gScriptTriggerVar.time + a1;

        Lerp1.pVar = &gCameraVar.camera[camnum].fogDistance;
        Lerp1.start = gCameraVar.camera[camnum].fogDistance;
        Lerp1.end = a3;
        Lerp1.bDead = false;
        Lerp1.startTime = gScriptTriggerVar.time;
        Lerp1.endTime = gScriptTriggerVar.time + a1;

        Lerp2.pVar = &gCameraVar.camera[camnum].fogDistAdd;
        Lerp2.start = gCameraVar.camera[camnum].fogDistAdd;
        Lerp2.end = a4;
        Lerp2.bDead = false;
        Lerp2.startTime = gScriptTriggerVar.time;
        Lerp2.endTime = gScriptTriggerVar.time + a1;

        Lerp3.pVar = &gCameraVar.camera[camnum].fogDistScale;
        Lerp3.start = gCameraVar.camera[camnum].fogDistScale;
        Lerp3.end = a5;
        Lerp3.bDead = false;
        Lerp3.startTime = gScriptTriggerVar.time;
        Lerp3.endTime = gScriptTriggerVar.time + a1;

        CameraAddLerp(&gCameraVar.camera[camnum], &Lerp);
        CameraAddLerp(&gCameraVar.camera[camnum], &Lerp1);
        CameraAddLerp(&gCameraVar.camera[camnum], &Lerp2);
        CameraAddLerp(&gCameraVar.camera[camnum], &Lerp3);
    }

    return 1;
}

/*
================
ScriptFnCameraSetFogOn

Switches the fog of the camera on
================
*/
s32 ScriptFnCameraSetFogOn(sScriptParameters *pParams)
{
    gCameraVar.camera[GetCameraNum()].fogOn = true;

    return 1;
}

/*
================
ScriptFnCameraSetFogOff

Switches the fog of the camera off
================
*/
s32 ScriptFnCameraSetFogOff(sScriptParameters *pParams)
{
    gCameraVar.camera[GetCameraNum()].fogOn = false;

    return 1;
}

/*
================
ScriptProcess

Recharges the bikes and moves the angles of view that follow a distance
================
*/
void ScriptProcess(tTime time)
{
    s32 i;
    f32 min_allowable = 2.0f;
    f32 new_fov;
    f32 dist;
    sScriptCameraLerp *pLerp;    // our name
    sCycleClass *pCycleVar = &gCycleVar;
    sVec3 delta = { 0.0f, 0.0f, 0.0f };

    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (!CycleIsDyingOrDead(pCycleVar->pCycles[i])) {
            CycleRechargeControl(pCycleVar->pCycles[i], time);
        }
    }

    for (i = 0; i < 2; i++) {
        pLerp = &gScriptTriggerVar.ScriptCameraLerps[i];

        if (pLerp->bAlive == true) {
            Vec3_Sub(&delta, &pCycleVar->pCycles[pLerp->bike]->pos, &gCameraVar.camera[pLerp->camera].pos);

            dist = Vec3_Len(&delta);
            new_fov = pLerp->multipler * dist + pLerp->minfov;

            if (new_fov < min_allowable) {
                new_fov = min_allowable;
            }

            gCameraVar.camera[pLerp->camera].fov = new_fov;
        }
    }
}

/*
================
GetCameraNum

Returns the number of the camera that belongs to the object of the script: of the player's bike or of the camera itself
================
*/
s8 GetCameraNum(void)
{
    sCycle *pCycle;
    sCamera *pCamera;
    s8 cameranum;

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return 0;
    }
    if (gGameVar.gameSubMode == GAME_SUBMODE_COUNTDOWN) {
        return 0;
    }
    if (gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE) {
        return 0;
    }

    if (gScriptTriggerVar.CollisionObjectType == 0) {
        pCycle = (sCycle *) gScriptTriggerVar.ScriptInstance.pObject;
        cameranum = pCycle->cameraindex;

        if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
            if (pCycle->cycleNum == 0) {
                cameranum = 0;
            }
            if (gGameVar.numPlayers == 2) {
                if (pCycle->cycleNum == 1) {
                    cameranum = 1;
                }
            }
        }
    } else {
        pCamera = (sCamera *) gScriptTriggerVar.ScriptInstance.pObject;
        cameranum = pCamera->num;
    }

    return cameranum;
}
