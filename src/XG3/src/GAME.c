// GAME.c -- a race: its setup, its loop and its end

#include "common.h"
#include "x/inc/xrenderstate.inl"
#include "x/inc/xmath.inl"

static void GameCalcPlayerStartGridTurbos(tTime time);
static void GameModeProcess(tTime time);
static void GameDoubleFrameRateProcess(void *pData, tTime time);

f32 gCountDownTicker = 0.0f;
sVec3 posTable[12] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { -5000.0f, 1000.0f, 2000.0f },
    { -5500.0f, 1000.0f, 2000.0f },
    { -6000.0f, 1000.0f, 2000.0f }
};
sGameClass gGameVar;
s32 gCountDownTime;
sTask gGameCountDownTask;
sLevel *gpLevelRes;
sTask gDoubleFrameRateTask;
s32 gReplayDisplayPlayerStateTicker;

/*
================
GameDefaultsInit

Sets the race that starts without the menus
================
*/
void GameDefaultsInit(void)
{
    sGameClass *pGameVar = &gGameVar;

    pGameVar->level = 3;

    pGameVar->numPlayers = 1;
    pGameVar->numBikes = 4;
    pGameVar->bikeModel = 7;
    pGameVar->bWeaponAI = true;

    pGameVar->gameType = GAME_TYPE_STD;

    pGameVar->gameMode = GAME_MODE_GAME_ACTIVE;

    pGameVar->numLaps = 1;
}

/*
================
GameInit

Loads what a race needs. It stays when the race is started again
================
*/
void GameInit(void)
{
    sGameClass *pGameVar = &gGameVar;

    PlayerInit(pGameVar->numPlayers);

    ReplayInit(pGameVar->numPlayers);

    TriggerInit();
    SlipStreamInit();

    GfxTex_Reset();

    FMPrepare(0x100000);

    XGSfxLvlInit(1);

    XGMusicLoadingStart(10);

    LevelLoad(pGameVar->level);
    FrontEndPauseResInit();

    LanguageLvlInit(gGameDataVar.language);

    gpLevelRes = gLevelVar.pLevelRes;
    gCycleVar.pCycleResList = gpLevelRes->pCycleRes;

    gHudVar.pHudSprites = gpLevelRes->pHudRes;

    FMUnPrepare();

    AIInit();
    CheatInit();

    VfxInit();

    LightInit(gLevelVar.pLevelRes->pLightRes);

    FontInit();

    SplitInit();

    AlphaInit(152);

    pGameVar->gameSubMode = GAME_SUBMODE_STARTUP;

    RiderStatsRandomiseBikes();

    SfxMuteCores(1);

    if (gpLevelRes->pAdditives) {
        sAdditiveList *pAdditives = gpLevelRes->pAdditives;    // our name
        sXMD **ppShape;
        s32 i;

        ppShape = &pAdditives->pFirstShape;

        for (i = 0; i < pAdditives->numShapes; i++) {
            if (!*ppShape) {
                break;
            }
            (*ppShape)->flags |= 0x20;
            ppShape++;
        }
    }
}

/*
================
GameTerm
================
*/
void GameTerm(void)
{
    AlphaTerm();

    SplitTerm();

    FontTerm();

    SlipStreamTerm();

    TriggerTerm();

    PlayerTerm();

    ReplayTerm();

    LightTerm();

    AITerm();

    VfxTerm();

    LanguageLvlTerm();
    FrontEndPauseFreeRes();
    LevelFree();

    WorldTerm();

    DMAHouseKeeping();

    TexMgrReset();
}

/*
================
GameSetUniqueGameType

Gives each pair of a kind of race and a number of players its own number, 0 to 11
================
*/
void GameSetUniqueGameType(void)
{
    switch (gGameVar.raceType) {
    case RACE_TYPE_PRACTICE_RACE:
    case RACE_TYPE_SECRETLAPCHALLENGE:
        switch (gGameVar.gameType) {
        case GAME_TYPE_STD:
            gGameVar.gameUniqueMode = 6;
            break;
        case GAME_TYPE_COOP:
            gGameVar.gameUniqueMode = 7;
            break;
        case GAME_TYPE_VERSUS:
            gGameVar.gameUniqueMode = 8;
            break;
        }
        break;
    case RACE_TYPE_CHAMPIONSHIP:
        switch (gGameVar.gameType) {
        case GAME_TYPE_STD:
            gGameVar.gameUniqueMode = 3;
            break;
        case GAME_TYPE_COOP:
            gGameVar.gameUniqueMode = 4;
            break;
        case GAME_TYPE_VERSUS:
            gGameVar.gameUniqueMode = 5;
            break;
        }
        break;
    case RACE_TYPE_TIME_TRIAL:
        switch (gGameVar.gameType) {
        case GAME_TYPE_STD:
            gGameVar.gameUniqueMode = 9;
            break;
        case GAME_TYPE_COOP:
            gGameVar.gameUniqueMode = 10;
            break;
        case GAME_TYPE_VERSUS:
            gGameVar.gameUniqueMode = 11;
            break;
        }
        break;
    case RACE_TYPE_DEATHMATCH:
        switch (gGameVar.gameType) {
        case GAME_TYPE_STD:
            gGameVar.gameUniqueMode = 0;
            break;
        case GAME_TYPE_COOP:
            gGameVar.gameUniqueMode = 1;
            break;
        case GAME_TYPE_VERSUS:
            gGameVar.gameUniqueMode = 2;
            break;
        }
        break;
    }
}

/*
================
GameLevelInit

Sets a race up from what GameInit has loaded: the bikes on the grid, the cameras, the display
================
*/
void GameLevelInit(void)
{
    sGameClass *pGameVar = &gGameVar;

    gReplayDisplayPlayerStateTicker = 400;
    GameChangeScreenColour(255, 255, 255);
    WeaponAIInit();
    GameChangeScreenColour(255, 0, 255);

    GameSetUniqueGameType();

    gRetireCountDown = 200;
    GameFlowLvlInit();

    ControlInit();

    CycleInit();

    GameChangeScreenColour(255, 0, 0);
    PlayerLevelInit(pGameVar->numPlayers);

    PlayerWepInit();
    GameChangeScreenColour(128, 128, 0);

    GameChangeScreenColour(128, 128, 128);
    WeaponInit();
    GameChangeScreenColour(0, 128, 128);

    TaskInit();

    TaskRTInit();

    GameChangeScreenColour(128, 0, 128);
    WorldInit(gLevelVar.pLevelRes->pWorld);
    GameChangeScreenColour(0, 0, 128);

    XGSfxLvlInit(0);

    OC_LvlInit();
    ColX_LvlInit();

    TriggerLvlInit(0);

    SlipStreamLvlInit();

    GameChangeScreenColour(255, 255, 0);

    {
        sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
        sCycleDef cycleDef;
        u8 i;

        for (i = 0; i < pGameVar->numBikes; i++) {
            if (i < pGameVar->numPlayers) {
                cycleDef.type = i;
            } else {
                cycleDef.type = CYCLE_TYPE_AI;
            }

            cycleDef.rider = pRiderStatsVar->riderStats[i].cycleRider;
            cycleDef.model = gGameVar.bikeModel;

            AIGetGridPosition(&cycleDef, 12 - i);
            CycleCreate(&cycleDef, 0);
            cycleDef.rider++;
        }
    }

    AIRaceInit();

    GameChangeScreenColour(0, 255, 255);

    VfxLvlInit();

    TaskSet(&gDoubleFrameRateTask, GameDoubleFrameRateProcess, NULL, 0);
    TaskCachedInsert(&gDoubleFrameRateTask);

    FontSetGroupFont(gLevelVar.pLevelRes->pFontGroup, 0);

    PauseMenuInit();

    HudInit(pGameVar->numPlayers);

    RiderStatsLevelInit();

    ReplayReset();

    if (pGameVar->gameSubMode == GAME_SUBMODE_STARTUP) {
        XGSfxLvlReverb(gGameVar.level, 1);

        XGMusicFlybyStart(gGameVar.level);
        XGMusicSetVol(gXGMusicVar.userVol);

        // the flight over the track has the whole picture, also with two players
        CameraLvlInit(1);

        SplitSetupScreen(0, 0, 0, 639, 239, 0, 0);
    } else if (pGameVar->numPlayers == 0) {
        CameraLvlInit(1);

        SplitSetupScreen(0, 0, 0, 639, 239, 0, 0);
    } else if (pGameVar->numPlayers == 1) {
        CameraLvlInit(1);

        SplitSetupScreen(0, 0, 0, 639, 239, 0, 0);
    } else if (pGameVar->numPlayers == 2) {
        CameraLvlInit(2);

        SplitSetupScreen(0, 0, 0, 320, 239, -160, 0);
        SplitSetupScreen(1, 320, 0, 320, 239, 160, 0);
    }

    XGSfxStopAll(0);

    XGMusicLoadingStop();

    {
        u8 player;

        for (player = 0; player < 2; player++) {
            InputResetAllHit(player);
        }
    }

    GameFlowInitAllCyclesState();

    Trigger_Execute_InnitScripts(0);

    GameChangeScreenColour(0, 0, 0);
}

/*
================
GameLevelTerm
================
*/
void GameLevelTerm(void)
{
    sGameClass *pGameVar = &gGameVar;

    GameFlowLvlTerm();

    InputClearVibrationVals();

    TaskDelete(&gDoubleFrameRateTask);

    if (gGameCountDownTask.flags & TASK_IN_LIST) {
        TaskDelete(&gGameCountDownTask);
    }

    PlayerWepTerm();

    WeaponAITerm();

    WeaponTerm();

    TriggerLvlTerm(0);

    XGSfxLvlTerm();

    XGMusicLvlTerm();

    CameraLvlTerm();

    CycleDeleteAll();

    SlipStreamLvlTerm();

    OC_LvlTerm();
    ColX_LvlTerm();

    HudTerm(pGameVar->numPlayers);

    VfxLvlTerm();

    WorldTerm();

    TaskRTTerm();

    TaskTerm();

    ControlTerm();

    PlayerLevelTerm();

    CycleTerm();

    AIRaceTerm();
}

/*
================
GameLoop

Runs a race, one frame after the other, until gMainVar.status says otherwise, and returns what to do next
================
*/
eMainToDo GameLoop(void)
{
    sGameClass *pGameVar = &gGameVar;
    sMainClass *pMainVar = &gMainVar;
    sCameraClass *pCameraVar = &gCameraVar;
    tTime prevTime = 0;
    tTime currentTime;
    u32 screen;

    TimerSetup(&pGameVar->gameTimer, 0, 0);
    TimerSetup(&pGameVar->pauseTimer, 0, 0);

    pMainVar->status = MAIN_STATUS_RUNNING;

    while (!sceGsSyncV(0)) {
    }
    SysTimerGet();

    do {
        XClear(3);

        XTexAlpha();

        XTimeBarStart(0);

        ConStart();

        currentTime = TimerGet(&pGameVar->gameTimer);

        XTimeBarEnd(0);
        XTimeBarStart(1);

        GameModeProcess(currentTime);

        XTimeBarEnd(1);

        // a long stop, as in the debugger, must not become a long step of the race
        if (currentTime > prevTime + 1000) {
            currentTime = prevTime + 33;
            TimerSet(&pGameVar->gameTimer, currentTime);
        }

        prevTime = currentTime;

        XTimeBarStart(2);

        InputGet();

        if (gFrontEndVar.isDoing != FE_TODO_PAUSE && gFrontEndVar.isDoing != FE_TODO_PAUSENOR) {
            sGameDataClass *pGDVar = &gGameDataVar;
            u8 player;

            for (player = 0; player < 2; player++) {
                InputSetVibrationFlags(player, pGDVar->players[player].bVibration);
            }
        }

        XTimeBarEnd(2);
        XTimeBarStart(3);

        TaskProcess(currentTime);

        XTimeBarEnd(3);
        XTimeBarStart(4);

        if (!(gGameVar.gameTimer.flags & TIMER_PAUSED)) {
            MpegPlayAllTextures();
        }

        XTimeBarEnd(4);
        XTimeBarStart(5);

        SfxDoSfx();

        XTimeBarEnd(5);
        XTimeBarStart(6);

        XGMusicControl(currentTime);

        XTimeBarEnd(6);
        XTimeBarStart(7);

        CycleSfx(currentTime);

        XTimeBarEnd(7);
        XTimeBarStart(8);

        // the picture
        {
            sCamera *pCamera;    // our name

            for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
                pCamera = &pCameraVar->camera[screen];

                SplitSetupCamera(screen, &pCamera->mat, &pCamera->pos, pCamera->fov, 0.0f, 1.0f);
            }

            XMatrixMode(X_MODEL);
            XLoadIdentity();

            for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
                pCameraVar->pCamera = &pCameraVar->camera[screen];

                SplitSetScreen(screen);

                if (pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE || pGameVar->gameMode == GAME_MODE_DEMO_ACTIVE
                        || pGameVar->gameSubMode == GAME_SUBMODE_STARTUP) {
                    WorldRender(&gCameraVar.pCamera->mat, &gCameraVar.pCamera->pos, currentTime, 20000.0f, 0);
                } else {
                    WorldRender(&gCameraVar.pCamera->mat, &gCameraVar.pCamera->pos, currentTime, pCameraVar->pCamera->popvalue,
                            pCameraVar->pCamera->occlusionflags);
                }
            }

            XTimeBarStart(9);

            for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
                pCameraVar->pCamera = &pCameraVar->camera[screen];

                SplitSetScreen(screen);

                CycleRenderAll(currentTime, screen);
            }

            XTimeBarEnd(9);

            for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
                pCameraVar->pCamera = &pCameraVar->camera[screen];

                SplitSetScreen(screen);

                AlphaRender();
            }

            XTimeBarEnd(8);
            XTimeBarStart(10);

            VfxUpdate(currentTime);

            XDisable(X_LIGHTING);

            for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
                pCameraVar->pCamera = &pCameraVar->camera[screen];

                SplitSetScreen(screen);

                gVfxVar.fogOn = pCameraVar->pCamera->fogOn;
                gVfxVar.fogColour = pCameraVar->pCamera->fogColour;
                gVfxVar.fogIntAdd = pCameraVar->pCamera->fogIntAdd;
                gVfxVar.fogDistance = pCameraVar->pCamera->fogDistance;
                gVfxVar.fogDistAdd = pCameraVar->pCamera->fogDistAdd;
                gVfxVar.fogDistScale = pCameraVar->pCamera->fogDistScale;

                VfxRender(screen);
            }

            XTimeBarEnd(10);
            XTimeBarStart(11);

            if ((pGameVar->gameMode == GAME_MODE_GAME_ACTIVE || pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE)
                    && pGameVar->gameSubMode != GAME_SUBMODE_STARTUP && pMainVar->status != MAIN_STATUS_SPECIAL) {
                for (screen = 0; screen < pGameVar->numPlayers; screen++) {
                    pCameraVar->pCamera = &pCameraVar->camera[screen];

                    SplitSetScreen(screen);

                    HudRender(pGameVar->numPlayers, screen, currentTime);
                }
            }

            XTimeBarEnd(11);
        }

        XTimeBarStart(12);

        if (pGameVar->gameMode != GAME_MODE_DEMO_ACTIVE) {
            PauseMenuProcess();
        }

        XTimeBarEnd(12);

        switch (pGameVar->gameMode) {
        case GAME_MODE_DEMO_ACTIVE:
            GameFlowDisplayDemoStatus();
            break;
        case GAME_MODE_GAME_ACTIVE:
            GameFlowDisplayPlayersStates();
            break;
        case GAME_MODE_REPLAY_ACTIVE:
            if (gReplayDisplayPlayerStateTicker >= 0) {
                gReplayDisplayPlayerStateTicker--;
                GameFlowDisplayPlayersStates();
            }
            break;
        }

        XTimeBarStart(13);

        ConEnd();

        XTimeBarEnd(13);
        XTimeBarStart(14);

        MpegUploadAllTextures();

        for (screen = 0; screen < pCameraVar->numCamerasActive; screen++) {
            VfxGetSunObscure(screen);
        }

        XTimeBarEnd(14);
        XTimeBarStart(15);

        XSwapBuffers();

        XTimeBarEnd(15);
    } while (pMainVar->status == MAIN_STATUS_RUNNING);

    return MAIN_TODO_FRONTEND;
}

/*
================
GameCalcPlayerStartGridTurbos

Rates how well the players press the thrust in time with the countdown, and gives those who do it a push at the start.
A player begins with eight points: each second, thrust in the half second before the beat costs one, and so does no thrust on the beat
================
*/
static void GameCalcPlayerStartGridTurbos(tTime time)
{
    s32 p;

    for (p = 0; p < gGameVar.numPlayers; p++) {
        sCycle *pCycle = gCycleVar.pCycles[p];
        sControl *pControl = &pCycle->control;
        f32 fTime = gCountDownTicker;
        u32 startGridBoost;    // our name

        HudFlashSGBoost(p, false);

        if (fTime > 0.0f && fTime < 0.9f) {
            if (pControl->thrust > 0.5f && pCycle->sgBoost[0]) {
                pCycle->sgBoost[0] = false;
                pControl->startGridBoost--;
            }
        } else if (fTime > 0.9f && fTime < 1.4f) {
            if (pControl->thrust > 0.5f && pCycle->sgBoost[1]) {
                pCycle->sgBoost[1] = false;
            }
            if (!pCycle->sgBoost[1] && pCycle->sgBoost[0]) {
                HudFlashSGBoost(p, true);
            }
        } else if (fTime > 1.4f && fTime <= 1.9f) {
            if (gCycleVar.pCycles[p]->sgBoost[1]) {
                pCycle->sgBoost[1] = false;
                pControl->startGridBoost--;
            }
            if (pControl->thrust > 0.5f && pCycle->sgBoost[2]) {
                pCycle->sgBoost[2] = false;
                pControl->startGridBoost--;
            }
        } else if (fTime > 1.9f && fTime <= 2.4f) {
            if (pControl->thrust > 0.5f && pCycle->sgBoost[3]) {
                pCycle->sgBoost[3] = false;
            }
            if (!pCycle->sgBoost[3] && pCycle->sgBoost[2]) {
                HudFlashSGBoost(p, true);
            }
        } else if (fTime > 2.4f && fTime <= 2.9f) {
            if (pCycle->sgBoost[3]) {
                pCycle->sgBoost[3] = false;
                pControl->startGridBoost--;
            }
            if (pControl->thrust > 0.5f && pCycle->sgBoost[4]) {
                pCycle->sgBoost[4] = false;
                pControl->startGridBoost--;
            }
        } else if (fTime > 2.9f && fTime <= 3.4f) {
            if (pControl->thrust > 0.5f && pCycle->sgBoost[5]) {
                pCycle->sgBoost[5] = false;
            }
            if (!pCycle->sgBoost[5] && pCycle->sgBoost[4]) {
                HudFlashSGBoost(p, true);
            }
        } else if (fTime > 3.4f && fTime <= 3.9f) {
            if (pCycle->sgBoost[5]) {
                pCycle->sgBoost[5] = false;
                pControl->startGridBoost--;
            }
            if (pControl->thrust > 0.5f && pCycle->sgBoost[6]) {
                pCycle->sgBoost[6] = false;
                pControl->startGridBoost--;
            }
        } else if (fTime > 3.9f && fTime <= 4.4f) {
            if (pControl->thrust > 0.5f && pCycle->sgBoost[7]) {
                pCycle->sgBoost[7] = false;
            }
            if (!pCycle->sgBoost[7] && pCycle->sgBoost[6]) {
                HudFlashSGBoost(p, true);
            }
        } else if (fTime >= 4.4f && pCycle->sgBoost[7]) {
            pCycle->sgBoost[7] = false;
            pControl->startGridBoost--;
        }

        startGridBoost = pControl->startGridBoost;

        if (fTime > 4.4f && startGridBoost > 4) {
            switch (startGridBoost - 4) {
            case 1:
                pControl->boost = 1.0f;
                break;
            case 2:
                pControl->boost = 1.5f;
                break;
            case 3:
                pControl->boost = 2.0f;
                break;
            case 4:
                pControl->boost = 2.5f;
                HudPlayerGetsMaxBoost(p);
                XGSfxIon(pCycle->cycleNum);
                break;
            }
        }
    }
}

/*
================
GameModeProcess

Decides if the race goes on: whether it has ended, whether a replay follows, whether a player wants to leave
================
*/
static void GameModeProcess(tTime time)
{
    sMainClass *pMainVar = &gMainVar;
    sGameClass *pGameVar = &gGameVar;
    u32 player;

    GameFlowPlayersCalcState(time);
    GameFlowAICalcState();
    GameFlowHandleGameState();

    switch (pGameVar->gameMode) {
    case GAME_MODE_DEMO_ACTIVE:
        if (GameFlowEndOfRaceImmediateQuit(time)) {
            XGMusicStop(0);

            pMainVar->status = MAIN_STATUS_QUIT;
        }

        if (InputTestAnyKeyHeld(INPUT_PAD_1) || InputTestAnyKeyHeld(INPUT_PAD_2)) {
            XGMusicStop(0);

            pMainVar->status = MAIN_STATUS_QUIT;
        }
        break;
    case GAME_MODE_GAME_ACTIVE:
        if (GameFlowEndOfRaceImmediateQuit(time)) {
            s32 playersFinished = GameFlowNumPlayerBikesFinishedRace();

            if (playersFinished == GameFlowNumPlayersAlive() && GameFlowNumPlayersAlive() != 0) {
                gRetireCountDown = -1;
            }

            if (!gPauseMenuVar.bActive) {
                gRetireCountDown--;
            }

            if (gRetireCountDown < 0) {
                if (GameFlowIsTimeOver() || GameFlowNumPlayersAlive() == 0) {
                    RiderStatsDeadSetRacePositions();

                    if (pGameVar->raceType == RACE_TYPE_SECRETLAPCHALLENGE) {
                        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
                        gGameVar.gameSubMode = GAME_SUBMODE_STARTUP;

                        XGMusicFadeInit();
                        XGMusicStop(0);

                        XGSfxFadeInit();

                        SfxSetReverbVol(0);

                        pMainVar->status = MAIN_STATUS_RESTART;
                    } else {
                        pMainVar->status = MAIN_STATUS_QUIT;
                    }
                } else {
                    RiderStatsDeadSetRacePositions();

                    if (pGameVar->raceType == RACE_TYPE_PRACTICE_RACE || pGameVar->raceType == RACE_TYPE_CHAMPIONSHIP
                            || pGameVar->raceType == RACE_TYPE_TIME_TRIAL || pGameVar->raceType == RACE_TYPE_SECRETLAPCHALLENGE) {
                        u8 controlPad;

                        pGameVar->gameMode = GAME_MODE_REPLAY_ACTIVE;

                        for (controlPad = 0; controlPad < gGameVar.numPlayers; controlPad++) {
                            InputResetAllHit(controlPad);
                        }

                        XGSfxEngineRanges();

                        XGMusicChain(12, 500, pGameVar->pauseTimer.time);
                    } else {
                        pMainVar->status = MAIN_STATUS_QUIT;
                    }
                }
            }
        }
        break;
    case GAME_MODE_REPLAY_ACTIVE:
        if (GameFlowNumPlayersAlive() == 0) {
            if (!gPauseMenuVar.bActive) {
                gRetireCountDown--;
            }

            if (gRetireCountDown < 0) {
                pMainVar->status = MAIN_STATUS_QUIT;
            }
        }

        for (player = 0; player < pGameVar->numPlayers; player++) {
            if (InputHit(player, INPUT_KEY_CROSS)) {
                XGMusicStop(0);

                pMainVar->status = MAIN_STATUS_QUIT;
                break;
            }
        }
        break;
    }

    if (time < 5000) {
        GameCalcPlayerStartGridTurbos(time);
    }

    if (pGameVar->gameSubMode == GAME_SUBMODE_STARTUP) {
        XGSpeechPlayStartup(gGameVar.level);

        gControlClass.disablePhysics = 0;
        gControlClass.disableMovements = 1;
        gControlClass.disableRotations = 1;
        gControlClass.disableInputs = 0;

        if (InputHit(INPUT_PAD_1, INPUT_KEY_CROSS) || (pGameVar->numPlayers > 1 && InputHit(INPUT_PAD_2, INPUT_KEY_CROSS))) {
            GameEndStartup();
        }
    }
}

/*
================
GameCountDownTask

Counts from four to zero before the start, with a sound for each second. It runs every 16 milliseconds
================
*/
void GameCountDownTask(void *pData, tTime time)
{
    if (gCountDownTime == 5) {
        gCountDownTime = 4;
        gCountDownTicker = 0.0f;
    }

    gCountDownTicker += 0.016f;

    if (gCountDownTicker > 0.2f && gXGSfxVar.triggerStop) {
        gXGSfxVar.triggerStop = 0;
    }

    switch ((u32) gCountDownTicker) {
    case 0:
        gCountDownTime = 4;
        break;
    case 1:
        if (gCountDownTime != 3) {
            SfxPlay(gXGSfxVar.vags[54], 250, 15, 15, 256, 0, 0);
        }
        gCountDownTime = 3;
        break;
    case 2:
        if (gCountDownTime != 2) {
            SfxPlay(gXGSfxVar.vags[54], 250, 15, 15, 256, 0, 0);
        }
        gCountDownTime = 2;
        break;
    case 3:
        if (gCountDownTime != 1) {
            SfxPlay(gXGSfxVar.vags[54], 250, 15, 15, 256, 0, 0);
        }
        gCountDownTime = 1;
        break;
    case 4:
        if (gCountDownTime != 0) {
            SfxPlay(gXGSfxVar.vags[55], 250, 15, 15, 256, 0, 0);
        }
        gCountDownTime = 0;
        break;
    }

    if (gCountDownTicker < 5.0f) {
        gGameCountDownTask.time = time + 16;
        TaskCachedInsert(&gGameCountDownTask);
    } else {
        gCountDownTicker = 0.0f;
    }

    if (gCountDownTime == 2) {
        XGMusicFlybyStop();
        XGMusicSetVol(0);
    }
}

/*
================
GameIsRaceOver
================
*/
bool GameIsRaceOver(tTime time)
{
    return GameFlowEndOfRaceImmediateQuit(time);
}

/*
================
GameEndStartup

Ends the flight over the track: the race is set up again, and begins with the countdown
================
*/
void GameEndStartup(void)
{
    gGameVar.gameSubMode = GAME_SUBMODE_COUNTDOWN;
    gMainVar.status = MAIN_STATUS_SPECIAL;
    gCountDownTime = 5;
    gCountDownTicker = 0.0f;

    XGMusicFlybyStop();
    XGMusicSetVol(0);
}

/*
================
GameDoubleFrameRateProcess

One step of the race itself, a hundred times a second: the bikes, the weapons, the collisions, the cameras
================
*/
static void GameDoubleFrameRateProcess(void *pData, tTime time)
{
    sGameClass *pGameVar = &gGameVar;

    if (pGameVar->gameSubMode == GAME_SUBMODE_COUNTDOWN) {
        u32 p;

        for (p = 0; p < 2; p++) {
            HudEnable(p);
        }

        gControlClass.disablePhysics = 0;
        gControlClass.disableMovements = 1;
        gControlClass.disableRotations = 1;
        gControlClass.disableInputs = 0;

        if (gCountDownTime <= 0) {
            XGMusicPlayLevel(gGameVar.level);
            XGMusicSetVol(gXGMusicVar.userVol);
            gXGMusicVar.mixStartTime = time + 1000;

            pGameVar->gameSubMode = GAME_SUBMODE_RACE;
            if (pGameVar->gameMode == GAME_MODE_GAME_ACTIVE) {
                TimerResume(&gHudVar.raceTimer);
            }

            gControlClass.disablePhysics = 0;
            gControlClass.disableMovements = 0;
            gControlClass.disableRotations = 0;
            gControlClass.disableInputs = 0;
        }
    } else if (pGameVar->gameSubMode == GAME_SUBMODE_RACE) {
        if (GameIsRaceOver(time)) {
            ReplaySetMode(REPLAY_NONE);
        }
    }

    XTimeBarStart(0);

    if (gGameVar.bWeaponAI) {
        WeaponAIProcess(time);
    }

    XTimeBarEnd(0);
    XTimeBarStart(1);

    AIProcess(time);

    XTimeBarEnd(1);
    XTimeBarStart(2);

    ControlProcess(time);

    XTimeBarEnd(2);
    XTimeBarStart(3);

    WeaponProcessAll(time);

    XTimeBarEnd(3);
    XTimeBarStart(4);

    TriggerProcess(time);
    ScriptProcess(time);

    XTimeBarEnd(4);
    XTimeBarStart(5);

    gNumObjObjColReps = 0;
    OC_RecomputeExtents();

    OC_WorldDetect(time);

    OC_InterObjectDetect(time);

    OC_ProcessFuturePairs(time);

    OC_ParseObjWorldCollisionReports(time);
    OC_ParseObjObjCollisionReports(time);

    XTimeBarEnd(5);
    XTimeBarStart(6);

    ControlCompleteFrame();

    XTimeBarEnd(6);
    XTimeBarStart(7);

    CameraProcess(time);

    XTimeBarEnd(7);
    XTimeBarStart(8);

    gDoubleFrameRateTask.time = time + 10;
    TaskCachedInsert(&gDoubleFrameRateTask);

    CheatApplyCheats();
}

/*
================
GameChangeScreenColour
================
*/
void GameChangeScreenColour(s32 r, s32 g, s32 b)
{
}
