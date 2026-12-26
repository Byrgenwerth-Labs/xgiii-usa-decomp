// SCRIPT.c -- the interpreter for the levels' scripts

#include "common.h"

static s32 ScriptNOP(void);
static s32 ScriptGoto(void);
static s32 ScriptGosub(void);
static s32 ScriptResume(void);
static s32 ScriptIf(void);
static s32 ScriptElse(void);
static s32 ScriptWhile(void);
static s32 ScriptEndWhile(void);
static s32 ScriptUntil(void);
static s32 ScriptSwitch(void);
static s32 ScriptEndSwitch(void);
static s32 ScriptCase(void);
static s32 ScriptDefault(void);
static s32 ScriptBreak(void);
static s32 ScriptSet(void);
static s32 ScriptEnd(void);
static s32 ScriptCallInteger(void);
static s32 ScriptEvalIntegerExpression(void);
static f32 ScriptEvalFloatExpression(void);
static void ScriptPackageParameters(sScript *pCalledScript, sScript *pParameters, u8 *pOutput);
static void ScriptCopybackParameters(sScript *pOldScript, u8 *pInput);

sScriptFnDefinition gScriptFnDefinitions[] = {
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxPlay }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxStop }, 1, { SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnSfxPlayAt }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxVol }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxPitch }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxMasterVol }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxReverbVol }, 1, { SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnSfxReverbParams }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSfxSetFade }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicPlay }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicVol }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicMasterVol }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicFade }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicPause }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicResume }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnSysTime }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnRandGet }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeWeaponHits }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeWeaponMisses }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeWeaponShots }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeWeaponSelected }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeWeaponAvailable }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeFriendlyFire }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeFriendlyKills }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeShield }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeAmmo }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeBeatenLapRecord }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeCrashes }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeRacePosition }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeLapTime }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeLap }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeTotalTime }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeKills }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnTrackTotalKills }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnTrackNumberLaps }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnEmpty }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnEmpty }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraFollowSpline }, 3,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnEmpty }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraStopFollowSpline }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraStartShake }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraStopShake }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraAttachToCycle }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraAttachToWeapon }, 0, { 0 } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraLookAt }, 3,
        { SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraDetach }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxSnowFlurry }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxSandStorm }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxSandStormLight }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxSandFalling }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxBlueLighting }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxFog }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxRainAmount }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxSnowAmount }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxRedArcing }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxShootingStar }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCycleAttachToCamera }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetFree }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetChase }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetTrack }, 0, { 0 } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetBikeRelative }, 6,
        {
            SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT
        }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetBikeOrbit }, 4,
        { SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSet }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCycleSet }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnStartGame }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnMusicMix }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_FLOAT, { ScriptFnCameraGetFOV }, 1, { SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetFOV }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT }
    },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnVfxGetRainAmount }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnVfxGetSnowAmount }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnSetupTimer }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetFiredUpon }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetWeaponHits }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetFriendlyFire }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetTotalShotsFired }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetOutOfAmmo }, 0, { 0 } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnBikeGetCurrentWeapon }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetPosVec }, 1, { SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetLerpX }, 6,
        {
            SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT
        }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetLerpY }, 6,
        {
            SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT
        }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetLerpZ }, 6,
        {
            SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT
        }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnAmmoRecharge }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnShieldRecharge }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_FLOAT, { ScriptFnBikeGetSpeed }, 0, { 0 } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraReverseOrbit }, 2, { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnAnimPlay }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnAnimPlayNext }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnAnimStop }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnAnimPause }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnAnimResume }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_INTEGER, { ScriptFnAnimGetState }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxBikeHeadlights }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxHeatHaze }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxDepthOfField }, 1, { SCRIPT_VARTYPE_FLOAT } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxTempleFireAdd }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxTempleFireKillAll }, 0, { 0 } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraFollowSplineTime }, 4,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnSplinePlay }, 5,
        {
            SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_INTEGER
        }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSplineStop }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSplinePause }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSplineResume }, 1, { SCRIPT_VARTYPE_INTEGER } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraStartFOVDist }, 3,
        { SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_INTEGER }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraStopFOVDist }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraAllowShake }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraDisAllowShake }, 1, { SCRIPT_VARTYPE_INTEGER } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeEnableWeapons }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeDisableWeapons }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeEnableBoost }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeDisableBoost }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeDisablePhysics }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeEnablePhysics }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeDisableCollisionOptim }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnBikeEnableCollisionOptim }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxCameraFlashesOn }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnVfxCameraFlashesOff }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetPopValue }, 1, { SCRIPT_VARTYPE_FLOAT } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSunLightOn }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnSunLightOff }, 0, { 0 } },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraOcclusionValue }, 2,
        { SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_INTEGER }
    },
    {
        SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetFog }, 5,
        {
            SCRIPT_VARTYPE_INTEGER, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT, SCRIPT_VARTYPE_FLOAT,
            SCRIPT_VARTYPE_FLOAT
        }
    },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetFogOn }, 0, { 0 } },
    { SCRIPT_VARTYPE_NONE, { ScriptFnCameraSetFogOff }, 0, { 0 } }
};
sScriptFnLevelVar8 gScriptLevelVar8 = { 0 };
sScriptFnGameVar8 gScriptGameVar8 = { 0 };
sScriptFnLevelVar16 gScriptLevelVar16 = { 0 };
sScriptFnGameVar16 gScriptGameVar16 = { 0 };
sScriptFnLevelVar32 gScriptLevelVar32 = { 0 };
sScriptFnGameVar32 gScriptGameVar32 = { 0 };
sScriptFnLevelVarFloat gScriptLevelVarFloat = { 0.0f };
sScriptFnGameVarFloat gScriptGameVarFloat = { 0.0f };
u8 gScriptNumParams[6] = { 0, 0, 0, 1, 2 };
sScriptCommand gScriptCommand[21] = {
    { ScriptNOP },
    { ScriptNOP },
    { ScriptEnd },
    { ScriptIf },
    { ScriptElse },
    { ScriptNOP },
    { ScriptSwitch },
    { ScriptEndSwitch },
    { ScriptCase },
    { ScriptDefault },
    { ScriptBreak },
    { ScriptWhile },
    { ScriptEndWhile },
    { ScriptNOP },
    { ScriptUntil },
    { ScriptGoto },
    { ScriptGosub },
    { NULL },
    { ScriptResume },
    { ScriptCallInteger },
    { ScriptSet }
};
sScriptClass gScriptVar;

/*
================
ScriptInit

Sets the pointers to the game script variables and clears them
================
*/
void ScriptInit(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    pScriptVars->pGameVars8 = (u8 *) &gScriptGameVar8;
    pScriptVars->pGameVars16 = (u16 *) &gScriptGameVar16;
    pScriptVars->pGameVars32 = (s32 *) &gScriptGameVar32;
    pScriptVars->pGameVarsFloat = (f32 *) &gScriptGameVarFloat;

    memset(&gScriptGameVar8, 0, sizeof(sScriptFnGameVar8));
    memset(&gScriptGameVar16, 0, sizeof(sScriptFnGameVar16));
    memset(&gScriptGameVar32, 0, sizeof(sScriptFnGameVar32));
    memset(&gScriptGameVarFloat, 0, sizeof(sScriptFnGameVarFloat));
}

/*
================
ScriptLevelInit

Sets the pointers to the level script variables, clears them, and creates the pool for script stacks
================
*/
void ScriptLevelInit(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    pScriptVars->pLevelVars8 = (u8 *) &gScriptLevelVar8;
    pScriptVars->pLevelVars16 = (u16 *) &gScriptLevelVar16;
    pScriptVars->pLevelVars32 = (s32 *) &gScriptLevelVar32;
    pScriptVars->pLevelVarsFloat = (f32 *) &gScriptLevelVarFloat;

    memset(pScriptVars->pLevelVars8, 0, sizeof(sScriptFnLevelVar8));
    memset(pScriptVars->pLevelVars16, 0, sizeof(sScriptFnLevelVar16));
    memset(pScriptVars->pLevelVars32, 0, sizeof(sScriptFnLevelVar32));
    memset(pScriptVars->pLevelVarsFloat, 0, sizeof(sScriptFnLevelVarFloat));

    MemFragPoolCreate(&pScriptVars->pPool, 10, 50, sizeof(sScriptStack) + SCRIPT_MAX_STACK_SIZE, 0);
}

/*
================
ScriptLevelTerm

Frees the memory for the stacks
================
*/
void ScriptLevelTerm(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    if (pScriptVars->pPool) {
        MemFragPoolDelete(&pScriptVars->pPool);
    }
}

/*
================
ScriptTerm

Does nothing
================
*/
void ScriptTerm(void)
{
}

/*
================
ScriptExecute

Runs a script to its end. The first byte of a script is the number of its parameters
================
*/
void ScriptExecute(sScriptInstance *pScriptInst, sScript *pScript)
{
    sScriptExecution *pScriptExec = &pScriptInst->execution;
    eScriptCommand command;
    sScriptClass *pScriptVars;
    sScriptStack *pStack;

    pScriptVars = &gScriptVar;

    pStack = MemFragCreate(pScriptVars->pPool);

    pScriptExec->bComplete = false;
    pScriptExec->pScript = &pScript[1];
    pScriptExec->pStack = (u8 *) pStack;

    pStack->pPrevParams = NULL;
    pStack->pPrevScript = NULL;
    pStack->pPrevStack = NULL;

    pScriptVars->pInstance = pScriptInst;
    pScriptVars->pExecution = pScriptExec;
    pScriptVars->pParameters = NULL;

    do {
        command = *pScriptExec->pScript;

        gScriptCommand[command].pFunction();
    } while (pScriptExec->bComplete == false);
}

/*
================
ScriptNOP

Does nothing: for the commands that only mark a place
================
*/
static s32 ScriptNOP(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    return 0;
}

/*
================
ScriptGoto

Goes on with another script, and doesn't come back. Its parameters go on the stack of this one
================
*/
static s32 ScriptGoto(void)
{
    sScript *pGotoScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);

    pGotoScript = *(sScript **) pScriptExec->pScript;

    ScriptPackageParameters(pGotoScript, &pScriptExec->pScript[4], &pScriptExec->pStack[sizeof(sScriptStack)]);

    pScriptExec->pScript = pGotoScript;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript + 1];

    return 0;
}

/*
================
ScriptGosub

Runs another script, and goes on with this one after that
================
*/
static s32 ScriptGosub(void)
{
    sScript *pGosubScript;
    sScriptStack *pStack;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);

    pGosubScript = *(sScript **) pScriptExec->pScript;

    pStack = MemFragCreate(pScriptVars->pPool);
    if (!pStack) {
        return 0;
    }

    pStack->pPrevStack = (struct _sScriptStack *) pScriptExec->pStack;
    pStack->pPrevParams = pScriptExec->pScript;

    ScriptPackageParameters(pGosubScript, &pScriptExec->pScript[4], (u8 *) (pStack + 1));

    pStack->pPrevScript = pScriptExec->pScript;

    pScriptExec->pScript = pGosubScript;
    pScriptExec->pStack = (u8 *) pStack;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript + 1];

    return 0;
}

/*
================
ScriptResume

Does nothing
================
*/
static s32 ScriptResume(void)
{
    return 0;
}

/*
================
ScriptIf

Goes to the else block if the condition is 0. The byte behind the command is how far away that is
================
*/
static s32 ScriptIf(void)
{
    int result;
    sScript *pElseScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pElseScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pElseScript;
    }

    return 0;
}

/*
================
ScriptElse

Stands at the end of the first block, and jumps over the else block
================
*/
static s32 ScriptElse(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript = &pScriptExec->pScript[pScriptExec->pScript[1] + 1];

    return 0;
}

/*
================
ScriptWhile

Leaves the loop if the condition is 0
================
*/
static s32 ScriptWhile(void)
{
    int result;
    sScript *pEndWhileScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pEndWhileScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pEndWhileScript;
    }

    return 0;
}

/*
================
ScriptEndWhile

Goes back to the start of the loop
================
*/
static s32 ScriptEndWhile(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript -= pScriptExec->pScript[1];

    return 0;
}

/*
================
ScriptUntil

Goes back to the start of the loop if the condition is 0
================
*/
static s32 ScriptUntil(void)
{
    int result;
    sScript *pRepeatScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pRepeatScript = pScriptExec->pScript - pScriptExec->pScript[1];

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pRepeatScript;
    }

    return 0;
}

/*
================
ScriptSwitch

Notes the value that the cases are compared with. There can only be one at a time
================
*/
static s32 ScriptSwitch(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptVars->switchResult = ScriptEvalIntegerExpression();

    return 0;
}

/*
================
ScriptEndSwitch

Goes on behind the switch
================
*/
static s32 ScriptEndSwitch(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    return 0;
}

/*
================
ScriptCase

Goes to the next case if the value is another one
================
*/
static s32 ScriptCase(void)
{
    sScript *pCaseScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pCaseScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    if (pScriptVars->switchResult != ScriptEvalIntegerExpression()) {
        pScriptExec->pScript = pCaseScript;
    }

    return 0;
}

/*
================
ScriptDefault

Goes on with the block
================
*/
static s32 ScriptDefault(void)
{
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    // the byte behind the command is where the block ends
    pScriptExec->pScript++;

    return 0;
}

/*
================
ScriptBreak

Goes to the end of the switch or loop
================
*/
static s32 ScriptBreak(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript];

    return 0;
}

/*
================
ScriptEnd

Ends a script, and goes on with the one that called it
================
*/
static s32 ScriptEnd(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;
    sScriptStack *pStack;

    pScriptExec = pScriptVars->pExecution;

    pStack = (sScriptStack *) pScriptExec->pStack;

    if (!pStack->pPrevStack) {
        pScriptExec->bComplete = true;

        pScriptExec->pScript = NULL;
    } else {
        pScriptExec->pStack = (u8 *) pStack->pPrevStack;

        ScriptCopybackParameters(pStack->pPrevParams, (u8 *) (pStack + 1));

        pScriptExec->pScript = pStack->pPrevScript;
    }

    MemFragDelete(pScriptVars->pPool, pStack);

    return 0;
}

/*
================
ScriptCallInteger

Calls a script function that returns an integer
================
*/
static s32 ScriptCallInteger(void)
{
    u32 i;
    u32 numArguments;
    u32 functionNumber;
    s32 retVal;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;
    sScriptFnDefinition *pScriptFunc;
    sScriptParameters parameters;
    sScriptParameters *pScriptParams;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptParams = &parameters;

    functionNumber = pScriptExec->pScript[1];
    numArguments = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    pScriptFunc = &gScriptFnDefinitions[functionNumber];

    pScriptParams->numValidParams = numArguments;

    for (i = 0; i < numArguments; i++) {
        if (pScriptFunc->varType[i] == SCRIPT_VARTYPE_INTEGER) {
            pScriptParams->uParameters.scInt[i] = ScriptEvalIntegerExpression();
        } else {
            pScriptParams->uParameters.scFloat[i] = ScriptEvalFloatExpression();
        }
    }

    retVal = pScriptFunc->uFunction.pFnInt(pScriptParams);

    return retVal;
}

/*
================
ScriptCallFloat

Calls a script function that returns a float
================
*/
static f32 ScriptCallFloat(void)
{
    u32 i;
    u32 numArguments;
    u32 functionNumber;
    f32 retVal;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;
    sScriptFnDefinition *pScriptFunc;
    sScriptParameters parameters;
    sScriptParameters *pScriptParams;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptParams = &parameters;

    functionNumber = pScriptExec->pScript[1];
    numArguments = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    pScriptFunc = &gScriptFnDefinitions[functionNumber];

    pScriptParams->numValidParams = numArguments;

    for (i = 0; i < numArguments; i++) {
        if (pScriptFunc->varType[i] == SCRIPT_VARTYPE_INTEGER) {
            pScriptParams->uParameters.scInt[i] = ScriptEvalIntegerExpression();
        } else {
            pScriptParams->uParameters.scFloat[i] = ScriptEvalFloatExpression();
        }
    }

    retVal = pScriptFunc->uFunction.pFnFloat(pScriptParams);

    return retVal;
}

/*
================
ScriptPackageParameters

Evaluates the parameters for another script and writes them to its stack
================
*/
static void ScriptPackageParameters(sScript *pCalledScript, sScript *pParameters, u8 *pOutput)
{
    sScriptExecution *pScriptExec = gScriptVar.pExecution;
    u8 paramType;
    u8 numParameters;

    numParameters = *pParameters;

    pScriptExec->pScript = &pParameters[1];

    pCalledScript++;

    while (numParameters) {
        paramType = *pCalledScript;

        pCalledScript++;

        switch ((eScriptSize) (paramType & 0x30)) {
        case SCRIPT_SIZE_8BIT:
            *pOutput = ScriptEvalIntegerExpression();
            pOutput++;
            break;
        case SCRIPT_SIZE_16BIT:
            pOutput = (u8 *) ((int) (pOutput + 1) & 0xFFFFFFFE);
            *(u16 *) pOutput = ScriptEvalIntegerExpression();
            pOutput += 2;
            break;
        case SCRIPT_SIZE_32BIT:
            pOutput = (u8 *) ((int) (pOutput + 3) & 0xFFFFFFFC);
            *(s32 *) pOutput = ScriptEvalIntegerExpression();
            pOutput += 4;
            break;
        case SCRIPT_SIZE_FLOAT:
            pOutput = (u8 *) ((int) (pOutput + 3) & 0xFFFFFFFC);
            *(f32 *) pOutput = ScriptEvalFloatExpression();
            pOutput += 4;
            break;
        }

        numParameters--;
    }
}
