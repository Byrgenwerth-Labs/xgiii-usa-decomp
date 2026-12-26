// TRIGGER.c -- triggers of the track: boxes, spheres and polygons that run scripts and sounds when bikes or cameras touch them

#include "common.h"

sTriggerClass gTriggerVar;
sScriptTriggerClass gScriptTriggerVar;

/*
================
TriggerCreateAll

Creates the collision objects of all triggers of the level: first those of the replay, then the sounds, then the rest. The number of each kind is
kept
================
*/
void TriggerCreateAll(tTime time)
{
    sTriggerClass *pTrig = &gTriggerVar;

    MemBlockAllocLo((memHandle *) &pTrig->pTriggers, pTrig->pDef->numTriggers * sizeof(sTrigger));

    Trigger_CalcAllocateScriptMemory();

    gScriptTriggerVar.NumReplayTriggers = Trigger_LoadTriggers(REPLAY_TRIGGER);
    gScriptTriggerVar.NumSoundTriggers = Trigger_LoadTriggers(SOUND_TRIGGER);
    gScriptTriggerVar.NumInGameTriggers = Trigger_LoadTriggers(INGAME_TRIGGER);

    gScriptTriggerVar.NumTriggers = gScriptTriggerVar.NumInGameTriggers + gScriptTriggerVar.NumSoundTriggers + gScriptTriggerVar.NumReplayTriggers;
}

/*
================
Trigger_CalcAllocateScriptMemory

Adds up the memory for the variables of all triggers' scripts, allocates it as one block, fills it with 0xFF, and gives each trigger its part.
Between the first and the last loops pObjectVars holds only the offset within the block
================
*/
void Trigger_CalcAllocateScriptMemory(void)
{
    sTriggerClass *pTrig = &gTriggerVar;
    sTriggerBox *pTriggerBox;
    sTriggerSphere *pTriggerSphere;
    sTriggerPoly *pTriggerPoly;
    u32 ScriptMemReq = 0;
    sTriggerData *pTriggerData;
    s32 i;

    pTriggerBox = pTrig->pDef->pTriggerBoxes;
    pTriggerSphere = pTrig->pDef->pTriggerSpheres;
    pTriggerPoly = pTrig->pDef->pTriggerPolys;

    for (i = 0; i < pTrig->pDef->numTriggerBoxes; i++) {
        pTriggerData = pTriggerBox[i].pData;
        pTriggerData->pObjectVars = (u8 *) ScriptMemReq;
        ScriptMemReq += pTriggerData->VarReqSpace + (4 - pTriggerData->VarReqSpace % 4);
    }
    for (i = 0; i < pTrig->pDef->numTriggerSpheres; i++) {
        pTriggerData = pTriggerSphere[i].pData;
        pTriggerData->pObjectVars = (u8 *) ScriptMemReq;
        ScriptMemReq += pTriggerData->VarReqSpace + (4 - pTriggerData->VarReqSpace % 4);
    }
    for (i = 0; i < pTrig->pDef->numTriggerPolys; i++) {
        pTriggerData = pTriggerPoly[i].pData;
        pTriggerData->pObjectVars = (u8 *) ScriptMemReq;
        ScriptMemReq += pTriggerData->VarReqSpace + (4 - pTriggerData->VarReqSpace % 4);
    }

    MemBlockAllocLo((memHandle *) &gScriptTriggerVar.pScriptObjectVars, ScriptMemReq);
    memset(gScriptTriggerVar.pScriptObjectVars, 0xFF, ScriptMemReq);

    for (i = 0; i < pTrig->pDef->numTriggerBoxes; i++) {
        pTriggerData = pTriggerBox[i].pData;
        pTriggerData->pObjectVars += (u32) gScriptTriggerVar.pScriptObjectVars;
    }
    for (i = 0; i < pTrig->pDef->numTriggerSpheres; i++) {
        pTriggerData = pTriggerSphere[i].pData;
        pTriggerData->pObjectVars += (u32) gScriptTriggerVar.pScriptObjectVars;
    }
    for (i = 0; i < pTrig->pDef->numTriggerPolys; i++) {
        pTriggerData = pTriggerPoly[i].pData;
        pTriggerData->pObjectVars += (u32) gScriptTriggerVar.pScriptObjectVars;
    }
}

/*
================
Trigger_LoadTriggers

Creates the triggers of one kind behind those that are there, and returns how many it found. The last one of the replay is remembered in
pLastReplayTriggerOCAdded
================
*/
s32 Trigger_LoadTriggers(eTriggerLoadType TriggerWanted)
{
    sTriggerClass *pTrig = &gTriggerVar;
    sTrigger *pTrigger;
    sOC *pOC;
    sTriggerBox *pTriggerBox;
    sTriggerSphere *pTriggerSphere;
    sTriggerPoly *pTriggerPoly;
    s32 NumTrigs = 0;
    s32 i = 0;

    pTrigger = pTrig->pTriggers;
    pOC = &pTrig->pOC[gScriptTriggerVar.NumTriggers];
    pTriggerBox = pTrig->pDef->pTriggerBoxes;
    pTriggerSphere = pTrig->pDef->pTriggerSpheres;
    pTriggerPoly = pTrig->pDef->pTriggerPolys;

    for (i = 0; i < pTrig->pDef->numTriggerBoxes; i++) {
        if (Trigger_LoadTypeCheck(pTriggerBox[i].pData) == TriggerWanted) {
            Trigger_Load_Box(pOC, pTrigger, &pTriggerBox[i]);
            if (TriggerWanted == REPLAY_TRIGGER) {
                gTriggerVar.pLastReplayTriggerOCAdded = pOC;
            }
            NumTrigs++;
            pOC++;
        }
        pTrigger++;
    }

    for (i = 0; i < pTrig->pDef->numTriggerSpheres; i++) {
        if (Trigger_LoadTypeCheck(pTriggerSphere[i].pData) == TriggerWanted) {
            Trigger_Load_Sphere(pOC, pTrigger, &pTriggerSphere[i]);
            if (TriggerWanted == REPLAY_TRIGGER) {
                gTriggerVar.pLastReplayTriggerOCAdded = pOC;
            }
            NumTrigs++;
            pOC++;
        }
        pTrigger++;
    }

    for (i = 0; i < pTrig->pDef->numTriggerPolys; i++) {
        if (Trigger_LoadTypeCheck(pTriggerPoly[i].pData) == TriggerWanted) {
            Trigger_Load_Poly(pOC, pTrigger, &pTriggerPoly[i]);
            if (TriggerWanted == REPLAY_TRIGGER) {
                gTriggerVar.pLastReplayTriggerOCAdded = pOC;
            }
            NumTrigs++;
            pOC++;
        }
        pTrigger++;
    }
    return NumTrigs;
}

/*
================
Trigger_Load_Poly

Sets up a polygon trigger and its collision object. A polygon that is flat along an axis gets a box 0.03 thicker there
================
*/
void Trigger_Load_Poly(sOC *pOC, sTrigger *pTrigger, sTriggerPoly *pTriggerPoly)
{
    sOC_TriggerSetup setup;

    pTrigger->type = TRIGGER_POLYGON;
    pTrigger->pOC = pOC;
    pTrigger->pData = pTriggerPoly;

    pOC->type = OC_TRIGGER;
    setup.type = OC_TRIGGER;
    setup.pPos = &pTriggerPoly->pos;
    setup.poly = pTriggerPoly->poly;

    if (setup.poly.min.x == setup.poly.max.x) {
        setup.poly.min.x -= 0.03f;
    }
    if (setup.poly.min.y == setup.poly.max.y) {
        setup.poly.min.y -= 0.03f;
    }
    if (setup.poly.min.z == setup.poly.max.z) {
        setup.poly.min.z -= 0.03f;
    }

    gScriptTriggerVar.NumTriggerPolys++;
    gScriptTriggerVar.NumTriggers++;

    OC_InitObj(pTrigger->pOC, &setup, pTrigger);
    gTriggerVar.pLastTriggerOCAdded = pTrigger->pOC;
}

/*
================
Trigger_Load_Box

Sets up a box trigger, its collision object and its sound
================
*/
void Trigger_Load_Box(sOC *pOC, sTrigger *pTrigger, sTriggerBox *pTriggerBox)
{
    sOC_TriggerSetup setup;

    pTrigger->type = TRIGGER_BOX;
    pTrigger->pOC = pOC;
    pTrigger->pData = pTriggerBox;

    pOC->type = OC_TRIGGER;
    setup.type = OC_TRIGGER;
    setup.pPos = &pTriggerBox->pos;
    setup.mat = pTriggerBox->mat;
    setup.dimBox = pTriggerBox->dim;

    gScriptTriggerVar.NumTriggerBoxes++;
    gScriptTriggerVar.NumTriggers++;

    OC_InitObj(pTrigger->pOC, &setup, pTrigger);
    gTriggerVar.pLastTriggerOCAdded = pTrigger->pOC;

    XGSfxTriggerPrepare(pTrigger, TRIGGER_BOX);
}

/*
================
Trigger_Load_Sphere

Sets up a sphere trigger, its collision object and its sound
================
*/
void Trigger_Load_Sphere(sOC *pOC, sTrigger *pTrigger, sTriggerSphere *pTriggerSphere)
{
    sOC_TriggerSetup setup;

    pTrigger->type = TRIGGER_SPHERE;
    pTrigger->pOC = pOC;
    pTrigger->pData = pTriggerSphere;

    pOC->type = OC_TRIGGER;
    setup.type = OC_TRIGGER;
    setup.pPos = &pTriggerSphere->pos;
    setup.radius = pTriggerSphere->radius;

    gScriptTriggerVar.NumTriggerSpheres++;
    gScriptTriggerVar.NumTriggers++;

    OC_InitObj(pTrigger->pOC, &setup, pTrigger);
    gTriggerVar.pLastTriggerOCAdded = pTrigger->pOC;

    XGSfxTriggerPrepare(pTrigger, TRIGGER_SPHERE);
}

/*
================
Trigger_LoadTypeCheck

Returns which kind a trigger belongs to: one with a sound, one whose scripts are all for the replay, one for the game, or one with neither
a sound nor a script, which isn't loaded
================
*/
eTriggerLoadType Trigger_LoadTypeCheck(sTriggerData *pTriggerData)
{
    s32 i;
    u8 tag = 0;
    sTriggerScript *pTriggerScript;
    u64 TriggerMask;    // our name

    if (pTriggerData->pSfxData == NULL && pTriggerData->ScriptCount == 0) {
        return DONT_LOAD;
    }
    if (pTriggerData->pSfxData != NULL) {
        return SOUND_TRIGGER;
    }

    for (i = 0; i < pTriggerData->ScriptCount; i++) {
        pTriggerScript = &pTriggerData->pTriggerScript[i];
        TriggerMask = pTriggerScript->MaskA | (u64) pTriggerScript->MaskB << 32;
        if (TriggerMask & 0x2000) {
            tag++;
        }
    }
    if (tag == pTriggerData->ScriptCount) {
        return REPLAY_TRIGGER;
    }
    return INGAME_TRIGGER;
}

/*
================
TriggerCameraCollisionHandler

A camera touches a trigger: plays the trigger's sound, if it has one, and runs its scripts. pObjA is the trigger, pObjB the camera
================
*/
bool TriggerCameraCollisionHandler(sObjObjColRep *pRep)
{
    sTrigger *pTrigger;
    void *pObjectData;
    sTriggerData *pTriggerData;

    pTrigger = pRep->pObjA->pData;
    pObjectData = pRep->pObjB->pData;
    gScriptTriggerVar.time = pRep->time;
    pTriggerData = TriggerGetTriggerScript(pTrigger);
    if (pTriggerData->pSfxData != NULL) {
        XGSfxTriggerPlay((sSfxTrigger *) pTriggerData->pSfxData, pRep, pObjectData);
    }
    TriggerExecuteScript(pTriggerData, pObjectData, pRep->eventType, 1);
    return true;
}

/*
================
BikeTriggerCollisionHandler

A bike touches a trigger: runs the trigger's scripts. pObjA is the bike, pObjB the trigger
================
*/
bool BikeTriggerCollisionHandler(sObjObjColRep *pRep)
{
    sTrigger *pTrigger;
    void *pObjectData;
    sTriggerData *pTriggerData;    // our name

    pTrigger = pRep->pObjB->pData;
    pObjectData = pRep->pObjA->pData;
    gScriptTriggerVar.time = pRep->time;
    pTriggerData = TriggerGetTriggerScript(pTrigger);
    TriggerExecuteScript(pTriggerData, pObjectData, pRep->eventType, 0);
    return true;
}

/*
================
BikeTriggerCollisionIsSoft

Nothing bounces off a trigger
================
*/
bool BikeTriggerCollisionIsSoft(sOC *pA, sOC *pB)
{
    return true;
}

/*
================
TriggerCameraCollisionIsSoft

Nothing bounces off a trigger
================
*/
bool TriggerCameraCollisionIsSoft(sOC *pA, sOC *pB)
{
    return true;
}

/*
================
BikeTriggerCollideInterest

Returns whether the collision of bike pA with trigger pB matters
================
*/
bool BikeTriggerCollideInterest(sOC *pA, sOC *pB)
{
    void *pCycle = pA->pData;

    return CheckTriggerScriptInterest(pB->pData, pCycle, 0);
}

/*
================
TriggerCameraCollideInterest

Returns whether the collision of trigger pA with camera pB matters
================
*/
bool TriggerCameraCollideInterest(sOC *pA, sOC *pB)
{
    void *pCamera = pB->pData;    // our name

    return CheckTriggerScriptInterest(pA->pData, pCamera, 1);
}

/*
================
CameraTriggerCollisionHandler

The same as TriggerCameraCollisionHandler for a report in the other order: exchanges its two objects
================
*/
bool CameraTriggerCollisionHandler(sObjObjColRep *pRep)
{
    sOC *pTemp;

    pTemp = pRep->pObjA;
    pRep->pObjA = pRep->pObjB;
    pRep->pObjB = pTemp;
    return TriggerCameraCollisionHandler(pRep);
}

/*
================
TriggerBikeCollisionHandler

The same as BikeTriggerCollisionHandler for a report in the other order: exchanges its two objects
================
*/
bool TriggerBikeCollisionHandler(sObjObjColRep *pRep)
{
    sOC *pTemp;

    pTemp = pRep->pObjA;
    pRep->pObjA = pRep->pObjB;
    pRep->pObjB = pTemp;
    return BikeTriggerCollisionHandler(pRep);
}

/*
================
TriggerBikeCollisionIsSoft

BikeTriggerCollisionIsSoft with the objects in the other order
================
*/
bool TriggerBikeCollisionIsSoft(sOC *pA, sOC *pB)
{
    return BikeTriggerCollisionIsSoft(pB, pA);
}

/*
================
CameraTriggerCollisionIsSoft

TriggerCameraCollisionIsSoft with the objects in the other order
================
*/
bool CameraTriggerCollisionIsSoft(sOC *pA, sOC *pB)
{
    return TriggerCameraCollisionIsSoft(pB, pA);
}

/*
================
TriggerBikeCollideInterest

BikeTriggerCollideInterest with the objects in the other order
================
*/
bool TriggerBikeCollideInterest(sOC *pA, sOC *pB)
{
    return BikeTriggerCollideInterest(pB, pA);
}

/*
================
CameraTriggerCollideInterest

TriggerCameraCollideInterest with the objects in the other order
================
*/
bool CameraTriggerCollideInterest(sOC *pA, sOC *pB)
{
    return TriggerCameraCollideInterest(pB, pA);
}

/*
================
TriggerInit

Does nothing in this version
================
*/
void TriggerInit(void)
{
}

/*
================
TriggerTerm

Does nothing in this version
================
*/
void TriggerTerm(void)
{
}

/*
================
TriggerLvlInit

Resets everything about triggers for a new level, creates the pool for the parameters of running scripts, and creates the level's triggers
================
*/
void TriggerLvlInit(tTime time)
{
    sTriggerClass *pTrig = &gTriggerVar;
    sScriptClass *pScriptVars = &gScriptVar;
    s32 i;

    gScriptTriggerVar.CollisionObjectType = 0;
    gScriptTriggerVar.GameEventMask = 0;
    gScriptTriggerVar.pScriptObjectVars = NULL;
    gScriptTriggerVar.ScriptInstance.numObjectVars = 0;
    gScriptTriggerVar.ScriptInstance.pObject = NULL;
    gScriptTriggerVar.ScriptInstance.pObjectVars = NULL;
    gScriptTriggerVar.ScriptInstance.execution.bComplete = false;
    gScriptTriggerVar.ScriptInstance.execution.pScript = NULL;
    gScriptTriggerVar.ScriptInstance.execution.pStack = NULL;
    gScriptTriggerVar.time = time;
    gScriptTriggerVar.NumTriggers = 0;
    gScriptTriggerVar.NumTriggerPolys = 0;
    gScriptTriggerVar.NumTriggerBoxes = 0;
    gScriptTriggerVar.NumTriggerSpheres = 0;

    gScriptTriggerVar.NumInGameTriggers = 0;
    gScriptTriggerVar.NumReplayTriggers = 0;
    gScriptTriggerVar.NumSoundTriggers = 0;

    for (i = 0; i < 20; i++) {
        gScriptTriggerVar.timercalls[i].pData = NULL;
        gScriptTriggerVar.timercalls[i].pScript = NULL;
        gScriptTriggerVar.timercalls[i].time = 0;
        gScriptTriggerVar.timercalls[i].TimerNumber = 0;
    }

    for (i = 0; i < 2; i++) {
        gScriptTriggerVar.ScriptCameraLerps[i].bAlive = false;
        gScriptTriggerVar.ScriptCameraLerps[i].bike = -1;
        gScriptTriggerVar.ScriptCameraLerps[i].camera = -1;
        gScriptTriggerVar.ScriptCameraLerps[i].minfov = 0.0f;
        gScriptTriggerVar.ScriptCameraLerps[i].multipler = 0.0f;
        gScriptTriggerVar.bShakey[i] = true;
    }

    MemFragPoolCreate(&pScriptVars->pPool, 10, 50, 52, 0);

    if (pTrig->pDef != NULL) {
        MemBlockAllocLo((memHandle *) &pTrig->pOC, pTrig->pDef->numTriggers * sizeof(sOC));
        TriggerCreateAll(time);
    }

    gScriptTriggerVar.LvlNumSuns = gLightVar.pLightRes->numSunLights;
}

/*
================
TriggerLvlTerm

Runs the triggers' scripts for the end of the level, removes the triggers and their collision objects, and stops the timers that scripts have
started. Scripts can change the number of suns: the level's resource gets the number back that it began with
================
*/
void TriggerLvlTerm(tTime time)
{
    s32 i = 0;
    sTriggerClass *pTrig = &gTriggerVar;
    sScriptClass *pScriptVars = &gScriptVar;
    sTriggerBox *pTriggerBox = pTrig->pDef->pTriggerBoxes;
    sTriggerSphere *pTriggerSphere = pTrig->pDef->pTriggerSpheres;
    sTriggerPoly *pTriggerPoly = pTrig->pDef->pTriggerPolys;

    gScriptTriggerVar.time = time;

    if (pTrig->pDef != NULL) {
        for (i = 0; i < pTrig->pDef->numTriggerBoxes; i++) {
            TriggerTermScript(pTriggerBox[i].pData);
        }
        for (i = 0; i < pTrig->pDef->numTriggerSpheres; i++) {
            TriggerTermScript(pTriggerSphere[i].pData);
        }
        for (i = 0; i < pTrig->pDef->numTriggerPolys; i++) {
            TriggerTermScript(pTriggerPoly[i].pData);
        }

        for (i = 0; i < gScriptTriggerVar.NumTriggers; i++) {
            OC_DeleteObject(&pTrig->pOC[i]);
        }

        MemBlockFree((memHandle *) &pTrig->pOC);
        MemBlockFree((memHandle *) &pTrig->pTriggers);
        MemBlockFree((memHandle *) &gScriptTriggerVar.pScriptObjectVars);
    }

    for (i = 0; i < 20; i++) {
        if (gScriptTriggerVar.timercalls[i].pScript != NULL) {
            GmTimerDelete(gScriptTriggerVar.timercalls[i].TimerNumber);
        }
    }

    if (pScriptVars->pPool != NULL) {
        MemFragPoolDelete(&pScriptVars->pPool);
    }
    GmTimerTerm();

    gLightVar.pLightRes->numSunLights = gScriptTriggerVar.LvlNumSuns;
}

/*
================
XTGConstructDaemon

Takes the triggers of a level's resource when it is loaded
================
*/
void XTGConstructDaemon(void *pData)
{
    gTriggerVar.pDef = pData;
}

/*
================
Trigger_Execute_InnitScripts

Starts the timers for scripts and runs the first script of every trigger
================
*/
void Trigger_Execute_InnitScripts(tTime time)
{
    s32 i;
    sTriggerClass *pTrig = &gTriggerVar;
    sTriggerBox *pTriggerBox = pTrig->pDef->pTriggerBoxes;
    sTriggerSphere *pTriggerSphere = pTrig->pDef->pTriggerSpheres;
    sTriggerPoly *pTriggerPoly = pTrig->pDef->pTriggerPolys;

    GmTimerInit();
    gScriptTriggerVar.time = time;

    for (i = 0; i < pTrig->pDef->numTriggerBoxes; i++) {
        TriggerInitScript(pTriggerBox[i].pData);
    }
    for (i = 0; i < pTrig->pDef->numTriggerSpheres; i++) {
        TriggerInitScript(pTriggerSphere[i].pData);
    }
    for (i = 0; i < pTrig->pDef->numTriggerPolys; i++) {
        TriggerInitScript(pTriggerPoly[i].pData);
    }
}

/*
================
TriggerInitScript

Runs a trigger's scripts for the start of the level (Event 0), but not during the countdown or a replay. BUG: Trigger_CalcAllocateScriptMemory has
already turned the offset of the trigger's variables into their address; here the start of the memory is added once more, so the scripts use other
memory
================
*/
void TriggerInitScript(sTriggerData *pTriggerData)
{
    sTriggerScript *pTriggerScript;
    sScriptExecution execution;
    u16 counter = 0;

    pTriggerData->pObjectVars += (u32) gScriptTriggerVar.pScriptObjectVars;

    if (gGameVar.gameSubMode == GAME_SUBMODE_COUNTDOWN || gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
        return;
    }

    for (counter = 0; counter < pTriggerData->ScriptCount; counter++) {
        pTriggerScript = &pTriggerData->pTriggerScript[counter];
        if (pTriggerScript->Event == 0) {
            gScriptTriggerVar.ScriptInstance.numObjectVars = pTriggerData->VarReqSpace;
            gScriptTriggerVar.ScriptInstance.pObjectVars = pTriggerData->pObjectVars;
            gScriptTriggerVar.ScriptInstance.execution = execution;
            ScriptExecute(&gScriptTriggerVar.ScriptInstance, pTriggerScript->pScript);
        }
    }
}

/*
================
TriggerTermScript

Stops a trigger's sound and runs its scripts for the end of the level (Event 4). Nothing happens during the countdown
================
*/
void TriggerTermScript(sTriggerData *pTriggerData)
{
    sTriggerScript *pTriggerScript;
    sScriptExecution execution;
    u16 counter = 0;

    if (gGameVar.gameSubMode == GAME_SUBMODE_COUNTDOWN) {
        return;
    }

    if (pTriggerData->pSfxData != NULL) {
        XGSfxTriggerStop((sSfxTrigger *) pTriggerData->pSfxData);
    }

    for (counter = 0; counter < pTriggerData->ScriptCount; counter++) {
        pTriggerScript = &pTriggerData->pTriggerScript[counter];
        if (pTriggerScript->Event == 4) {
            gScriptTriggerVar.ScriptInstance.numObjectVars = pTriggerData->VarReqSpace;
            gScriptTriggerVar.ScriptInstance.pObjectVars = pTriggerData->pObjectVars;
            gScriptTriggerVar.ScriptInstance.execution = execution;
            ScriptExecute(&gScriptTriggerVar.ScriptInstance, pTriggerScript->pScript);
        }
    }
}

/*
================
CheckTriggerScriptInterest

Returns whether a trigger has anything to do for this object: a sound, or a script whose masks fit the state of the game and the object.
objecttype is 0 for a bike and 1 for a camera; a sound counts at once only for a camera. The bits that change during a tick are left to
FinalCheckTriggerScriptInterest
================
*/
bool CheckTriggerScriptInterest(sTrigger *pTrigger, void *pObject, u8 objecttype)
{
    u64 EventMask;
    u32 racepos;
    sTriggerData *pTriggerData;
    sTriggerScript *pTriggerScript;
    s32 counter;
    u64 TriggerMask;    // our name
    u8 bInterest;    // our name

    pTriggerData = TriggerGetTriggerScript(pTrigger);
    pTriggerScript = pTriggerData->pTriggerScript; // nothing reads it

    if (objecttype == 0) {
        if (pTriggerData->pSfxData != NULL && pTriggerData->ScriptCount == 0) {
            return false;
        }
        EventMask = gScriptTriggerVar.GameEventMask;

        EventMask |= ((sCycle *) pObject)->InterestMask;
        racepos = gAIClass.raceAIBikeDetails[((sCycle *) pObject)->cycleNum].racePos;
        EventMask |= (u64) 1 << (racepos + 15);
        if (gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE && ((sCycle *) pObject)->cycleNum == 0) {
            EventMask = (u64) -1 >> 1;
        } else {
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER1) {
                EventMask |= (u64) 1 << 44;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER2) {
                EventMask |= (u64) 1 << 45;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER3) {
                EventMask |= (u64) 1 << 46;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER4) {
                EventMask |= (u64) 1 << 47;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_AI) {
                EventMask |= (u64) 1 << (((sCycle *) pObject)->rider + 48);
            }
        }
        if (((sCycle *) pObject)->cycleNum == 0) {
            EventMask = (u64) -1 >> 1;
        }
        if (gGameVar.numPlayers == 2) {
            if (((sCycle *) pObject)->cycleNum == 1) {
                EventMask = (u64) -1 >> 1;
            }
        }
        EventMask &= 0x8FFFF07F0FFFE3FF;
    } else {
        if (pTriggerData->pSfxData != NULL) {
            return true;
        }
        EventMask = gScriptTriggerVar.GameEventMask;
        if (((sCamera *) pObject)->num == 0) {
            EventMask |= (u64) 1 << 40;
        }
        if (((sCamera *) pObject)->num == 1) {
            EventMask |= (u64) 1 << 41;
        }
        EventMask &= 0x80000F7F0000E000;
    }

    for (counter = 0; counter < pTriggerData->ScriptCount; counter++) {
        pTriggerScript = &pTriggerData->pTriggerScript[counter];
        TriggerMask = pTriggerScript->MaskA | (u64) pTriggerScript->MaskB << 32;
        bInterest = CheckScriptInterest(TriggerMask, EventMask);
        if (bInterest == true) {
            return true;
        }
    }
    return false;
}

/*
================
CheckScriptInterest

Compares the mask of a script with that of the events. A script needs all its bits of the lowest 16. Of each of the three other groups (bits 16 to
31, 32 to 39, and the rest) it needs one, unless the script or the events have none in that group
================
*/
u8 CheckScriptInterest(u64 TriggerMask, u64 EventMask)
{
    if ((TriggerMask & 0xFFFF) == 0 || (EventMask & 0xFFFF & TriggerMask) == (TriggerMask & 0xFFFF)) {
        if ((TriggerMask & 0xFFFF0000 & EventMask) != 0 || (TriggerMask & 0xFFFF0000) == 0 || (EventMask & 0xFFFF0000) == 0) {
            if ((TriggerMask & 0xFF00000000 & EventMask) != 0 || (TriggerMask & 0xFF00000000) == 0 || (EventMask & 0xFF00000000) == 0) {
                if ((TriggerMask & 0xFFFFFF0000000000 & EventMask) != 0 || (TriggerMask & 0xFFFFFF0000000000) == 0
                        || (EventMask & 0xFFFFFF0000000000) == 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

/*
================
FinalCheckTriggerScriptInterest

Returns whether the masks of one script fit the state of the game and the object at this moment. objecttype is 0 for a bike and 1 for a camera
================
*/
bool FinalCheckTriggerScriptInterest(sTriggerScript *pTriggerScript, void *pObject, u8 objecttype)
{
    u64 TriggerMask;
    u64 EventMask;
    u32 racepos;
    u8 bInterest;    // our name

    TriggerMask = pTriggerScript->MaskA + ((u64) pTriggerScript->MaskB << 32);
    EventMask = gScriptTriggerVar.GameEventMask;

    if (objecttype == 0) {
        EventMask |= ((sCycle *) pObject)->InterestMask;

        racepos = gAIClass.raceAIBikeDetails[((sCycle *) pObject)->cycleNum].racePos;
        EventMask |= (u64) 1 << (racepos + 15);

        if (gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE && ((sCycle *) pObject)->cycleNum == 0) {
            EventMask = (u64) -1 >> 1;
        } else {
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER1) {
                EventMask |= (u64) 1 << 44;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER2) {
                EventMask |= (u64) 1 << 45;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER3) {
                EventMask |= (u64) 1 << 46;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_PLAYER4) {
                EventMask |= (u64) 1 << 47;
            }
            if (((sCycle *) pObject)->type == CYCLE_TYPE_AI) {
                EventMask |= (u64) 1 << (((sCycle *) pObject)->rider + 48);
            }
        }
        if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
            if (((sCycle *) pObject)->cycleNum == 0) {
                EventMask = (u64) -1 >> 1;
            }
            if (gGameVar.numPlayers == 2) {
                if (((sCycle *) pObject)->cycleNum == 1) {
                    EventMask = (u64) -1 >> 1;
                }
            }
        }
        EventMask &= 0x8FFFF07F0FFFE3FF;
    } else {
        if (((sCamera *) pObject)->num == 0) {
            EventMask |= (u64) 1 << 40;
        }
        if (((sCamera *) pObject)->num == 1) {
            EventMask |= (u64) 1 << 41;
        }
        EventMask &= 0x80000F7F0000E000;
    }

    bInterest = CheckScriptInterest(TriggerMask, EventMask);
    if (bInterest == true) {
        return true;
    }
    return false;
}

/*
================
SetScriptTime

Sets the time that running scripts take for the present
================
*/
void SetScriptTime(tTime time)
{
    gScriptTriggerVar.time = time;
}

/*
================
TriggerGetTriggerScript

Returns the scripts, the variables and the sound of a trigger, whatever its shape; NULL if the shape isn't known
================
*/
sTriggerData *TriggerGetTriggerScript(sTrigger *pTrigger)
{
    sTriggerData *pTriggerData;
    sTriggerBox *pColShapeBox;
    sTriggerSphere *pColShapeSphere;
    sTriggerPoly *pColShapePoly;

    switch (pTrigger->type) {
    case TRIGGER_BOX:
        pColShapeBox = pTrigger->pData;
        pTriggerData = pColShapeBox->pData;
        break;
    case TRIGGER_SPHERE:
        pColShapeSphere = pTrigger->pData;
        pTriggerData = pColShapeSphere->pData;
        break;
    case TRIGGER_POLYGON:
        pColShapePoly = pTrigger->pData;
        pTriggerData = pColShapePoly->pData;
        break;
    default:
        pTriggerData = NULL;
        break;
    }
    return pTriggerData;
}

/*
================
TriggerExecuteScript

Runs those scripts of a trigger that fit the object, the state of the game and Type, which has the bits for what the object does. A script's Event
is 1 for coming in, 3 for being inside and 2 for leaving. objtype is 0 for a bike and 1 for a camera
================
*/
void TriggerExecuteScript(sTriggerData *pTriggerData, void *pData, u8 Type, u8 objtype)
{
    u16 counter = 0;
    u8 TempType;
    sTriggerScript *pTriggerScript;
    sScriptExecution execution;

    gScriptTriggerVar.CollisionObjectType = objtype;

    for (counter = 0; counter < pTriggerData->ScriptCount; counter++) {
        pTriggerScript = &pTriggerData->pTriggerScript[counter];
        if (FinalCheckTriggerScriptInterest(pTriggerScript, pData, objtype) == true) {
            TempType = pTriggerScript->Event;
            if ((TempType == 1 && (Type & TRIGGER_ENTER)) || (TempType == 3 && (Type & TRIGGER_INSIDE))
                    || (TempType == 2 && (Type & TRIGGER_LEAVE))) {
                gScriptTriggerVar.ScriptInstance.numObjectVars = pTriggerData->VarReqSpace;
                gScriptTriggerVar.ScriptInstance.pObject = pData;
                gScriptTriggerVar.ScriptInstance.pObjectVars = pTriggerData->pObjectVars;
                gScriptTriggerVar.ScriptInstance.execution = execution;
                ScriptExecute(&gScriptTriggerVar.ScriptInstance, pTriggerScript->pScript);
            }
        }
    }
}

/*
================
TriggerSetBit

Adds bits to the mask of what is going on in the game at the moment
================
*/
void TriggerSetBit(u64 bit)
{
    gScriptTriggerVar.GameEventMask |= bit;
}

/*
================
TriggerProcess

Collects for this tick what scripts can ask for: for each bike whether it is destroyed, uses its turbo or an air brake, and for the game its mode,
its kind and whether the race is over
================
*/
void TriggerProcess(tTime time)
{
    sGameClass *pGameVar = &gGameVar;
    sCycleClass *pCycleVar = &gCycleVar;
    u32 i;
    u32 Response;
    sControl *pControl;    // our name

    for (i = 0; i < pCycleVar->numCycles; i++) {
        pControl = &pCycleVar->pCycles[i]->control;
        Response = pControl->pCurrInput->response;
        pCycleVar->pCycles[i]->InterestMask = 0;
        if (pCycleVar->pCycles[i]->gameFlow.bIsDying == true || pCycleVar->pCycles[i]->gameFlow.bIsDead == true) {
            pCycleVar->pCycles[i]->InterestMask = 1;
        }
        if (Response & PLAYER_INPUT_TURBO) {
            pCycleVar->pCycles[i]->InterestMask |= 0x80;
        }
        if (Response & PLAYER_INPUT_AIRBRAKE_LEFT) {
            pCycleVar->pCycles[i]->InterestMask |= 0x100;
        }
        if (Response & PLAYER_INPUT_AIRBRAKE_RIGHT) {
            pCycleVar->pCycles[i]->InterestMask |= 0x200;
        }
    }

    gScriptTriggerVar.GameEventMask = 0;

    if (pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE) {
        TriggerSetBit(1 << 13);
    }
    if (pGameVar->gameSubMode == GAME_SUBMODE_STARTUP) {
        TriggerSetBit(1 << 14);
    }
    if (GameIsRaceOver(time) == true) {
        TriggerSetBit(1 << 15);
    }
    if (pGameVar->raceType == RACE_TYPE_CHAMPIONSHIP) {
        TriggerSetBit((u64) 1 << 32);
    }
    if (pGameVar->gameType == GAME_TYPE_STD) {
        TriggerSetBit((u64) 1 << 33);
    }
    if (pGameVar->raceType == RACE_TYPE_TIME_TRIAL) {
        TriggerSetBit((u64) 1 << 34);
    }
    if (pGameVar->raceType == RACE_TYPE_DEATHMATCH) {
        TriggerSetBit((u64) 1 << 35);
    }
    if (pGameVar->gameType == GAME_TYPE_COOP) {
        TriggerSetBit((u64) 1 << 36);
    }
    if (pGameVar->gameType == GAME_TYPE_VERSUS) {
        TriggerSetBit((u64) 1 << 37);
    }
    if (pGameVar->gameMode == GAME_MODE_DEMO_ACTIVE) {
        TriggerSetBit((u64) 1 << 38);
    }
}
