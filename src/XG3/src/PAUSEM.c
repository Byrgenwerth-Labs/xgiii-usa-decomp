// PAUSEM.c -- the pause menu

#include "common.h"
#include "x/inc/xrenderstate.inl"

// The tables of an older menu, which nothing uses: FRONTEND.c has the one that is shown
sPauseMenuItem gPauseMenuItems[25] = {
    { PAUSE_SUBMENU_ITEM_CONTINUE, 4, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RESTART, 5, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RELOAD, 6, 1, 1 },
    { PAUSE_SUBMENU_ITEM_QUIT, 7, 1, 1 },
    { PAUSE_SUBMENU_ITEM_SFXVOL, 8, 1, 1 },
    { PAUSE_SUBMENU_ITEM_MUSVOL, 9, 1, 1 },
    { PAUSE_SUBMENU_ITEM_VIBRATION1, 10, 1, 1 },
    { PAUSE_SUBMENU_ITEM_VIBRATION2, 11, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUGMENU, 12, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RESTART_YES, 13, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RESTART_NO, 14, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RELOAD_YES, 13, 1, 1 },
    { PAUSE_SUBMENU_ITEM_RELOAD_NO, 14, 1, 1 },
    { PAUSE_SUBMENU_ITEM_QUIT_YES, 13, 1, 1 },
    { PAUSE_SUBMENU_ITEM_QUIT_NO, 14, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_AM, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_DJ, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_DH, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_DL, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_DW, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_EB, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_MD, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_PR, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_RD, 0, 1, 1 },
    { PAUSE_SUBMENU_ITEM_DEBUG_TM, 0, 1, 1 }
};
sPauseMenuItem *gPauseMainMenuItemList1[8] = {
    &gPauseMenuItems[0], &gPauseMenuItems[1], &gPauseMenuItems[2], &gPauseMenuItems[3], &gPauseMenuItems[4],
    &gPauseMenuItems[5], &gPauseMenuItems[6], &gPauseMenuItems[8]
};
sPauseMenuItem *gPauseMainMenuItemList2[9] = {
    &gPauseMenuItems[0], &gPauseMenuItems[1], &gPauseMenuItems[2], &gPauseMenuItems[3], &gPauseMenuItems[4],
    &gPauseMenuItems[5], &gPauseMenuItems[6], &gPauseMenuItems[7], &gPauseMenuItems[8]
};
sPauseMenuItem *gPauseMainMenuItemList3[7] = {
    &gPauseMenuItems[0], &gPauseMenuItems[2], &gPauseMenuItems[3], &gPauseMenuItems[4], &gPauseMenuItems[5],
    &gPauseMenuItems[6], &gPauseMenuItems[8]
};
sPauseMenuItem *gPauseMainMenuItemList4[8] = {
    &gPauseMenuItems[0], &gPauseMenuItems[2], &gPauseMenuItems[3], &gPauseMenuItems[4], &gPauseMenuItems[5],
    &gPauseMenuItems[6], &gPauseMenuItems[7], &gPauseMenuItems[8]
};
sPauseMenuItem *gPauseRestartMenuItemList[2] = { &gPauseMenuItems[9], &gPauseMenuItems[10] };
sPauseMenuItem *gPauseReloadMenuItemList[2] = { &gPauseMenuItems[11], &gPauseMenuItems[12] };
sPauseMenuItem *gPauseQuitMenuItemList[2] = { &gPauseMenuItems[13], &gPauseMenuItems[14] };
sPauseMenuItem *gPauseDebugMenuItemList[10] = {
    &gPauseMenuItems[15], &gPauseMenuItems[16], &gPauseMenuItems[17], &gPauseMenuItems[18], &gPauseMenuItems[19],
    &gPauseMenuItems[20], &gPauseMenuItems[21], &gPauseMenuItems[22], &gPauseMenuItems[23], &gPauseMenuItems[24]
};
sPauseMenu gPauseMenuSingleOrTTRaceP1 = { NULL, NULL, 3, 1, 8, 0, gPauseMainMenuItemList1 };
sPauseMenu gPauseMenuSingleOrTTRaceP2 = { NULL, NULL, 3, 1, 9, 0, gPauseMainMenuItemList2 };
sPauseMenu gPauseMenuChampionshipRaceP1 = { NULL, NULL, 3, 1, 8, 0, gPauseMainMenuItemList3 };
sPauseMenu gPauseMenuChampionshipRaceP2 = { NULL, NULL, 3, 1, 9, 0, gPauseMainMenuItemList4 };
sPauseMenu gPauseMenuRestartYesNo = { NULL, NULL, 5, 1, 2, 0, gPauseRestartMenuItemList };
sPauseMenu gPauseMenuReloadYesNo = { NULL, NULL, 6, 1, 2, 0, gPauseReloadMenuItemList };
sPauseMenu gPauseMenuQuitYesNo = { NULL, NULL, 7, 1, 2, 0, gPauseQuitMenuItemList };
sPauseMenu gPauseMenuDebug = { NULL, NULL, 12, 1, 10, 0, gPauseDebugMenuItemList };
sPauseMenu *gPPauseMenuSingleOrTTRaceList[2] = { &gPauseMenuSingleOrTTRaceP1, &gPauseMenuSingleOrTTRaceP2 };
// BUG: the two of the championship were meant
sPauseMenu *gPPauseMenuChampionshipRaceList[2] = { &gPauseMenuSingleOrTTRaceP1, &gPauseMenuSingleOrTTRaceP2 };
u32 gDebugVarAM = 0;
u32 gDebugVarDJ = 0;
u32 gDebugVarDH = 0;
u32 gDebugVarDL = 0;
u32 gDebugVarDW = 0;
u32 gDebugVarEB = 0;
u32 gDebugVarMD = 0;
u32 gDebugVarPR = 0;
u32 gDebugVarRD = 0;
u32 gDebugVarTM = 0;
sPauseMenuClass gPauseMenuVar;

/*
================
PauseMenuInit
================
*/
void PauseMenuInit(void)
{
    sPauseMenuClass *pPauseMenuVar = &gPauseMenuVar;

    pPauseMenuVar->mode = PAUSE_MENU_MODE_UNPAUSED;

    pPauseMenuVar->bEnabled = false;

    pPauseMenuVar->bActive = false;
}

/*
================
PauseMenuEnable
================
*/
void PauseMenuEnable(void)
{
    sPauseMenuClass *pPauseMenuVar = &gPauseMenuVar;

    pPauseMenuVar->bEnabled = true;
}

/*
================
PauseMenuDisable
================
*/
void PauseMenuDisable(void)
{
    sPauseMenuClass *pPauseMenuVar = &gPauseMenuVar;

    pPauseMenuVar->bEnabled = false;
}

/*
================
PauseMenuProcess

Pauses the game when a player presses start or pulls out the pad, and then runs the menu in each frame until the players
go on, start again, load or leave
================
*/
void PauseMenuProcess(void)
{
    sPauseMenuClass *pPauseMenuVar = &gPauseMenuVar;
    sGameClass *pGameVar = &gGameVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sHudClass *pHudVar = &gHudVar;
    sMainClass *pMainVar = &gMainVar;
    u32 player;
    ePauseMenuAction action;
    bool bStartPressOrNoControl;
    bool bRaceOverOrDead;

    if (pPauseMenuVar->bEnabled) {
        tTime pauseTime = TimerGet(&pGameVar->pauseTimer);

        XScissor(0, 0, 639, 239);
        XDrawOffset(0, 0);

        XRenderForceStateChange();

        TaskRTProcess(pauseTime);

        switch (pPauseMenuVar->mode) {
        case PAUSE_MENU_MODE_UNPAUSED:
            for (player = 0; player < pGameVar->numPlayers; player++) {
                bStartPressOrNoControl = InputHit(player, INPUT_KEY_START) || !InputPadPresent(player);
                bRaceOverOrDead = pCycleVar->pCycles[player]->gameFlow.bIsDead || pCycleVar->pCycles[player]->gameFlow.bIsDying
                        || gPlayerVar.player[player].bRaceFinished;

                if (bStartPressOrNoControl && !bRaceOverOrDead) {
                    pPauseMenuVar->pauser = player;
                    pPauseMenuVar->mode = PAUSE_MENU_MODE_PAUSED;
                    pPauseMenuVar->bSetup = false;
                    pPauseMenuVar->delayCnt = 5;

                    XGSfxFadeSet(500, 0, pGameVar->pauseTimer.time);
                    SfxSetReverbVol(0);
                    XGMusicFadeSet(500, 0, 1, pGameVar->pauseTimer.time);
                    break;
                }
            }
            break;
        case PAUSE_MENU_MODE_PAUSED:
            if (!pPauseMenuVar->bSetup) {
                TimerPause(&pGameVar->gameTimer);
                if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN) {
                    TimerPause(&pHudVar->raceTimer);
                }

                pPauseMenuVar->bActive = true;
                FrontEndPauseInit();
                for (player = 0; player < pGameVar->numPlayers; player++) {
                    HudDisable(player);
                }

                pPauseMenuVar->bSetup = true;
            }

            action = FrontEndPauseProcess();

            switch (action) {
            case PAUSE_MENU_ACTION_NONE:
                break;
            case PAUSE_MENU_ACTION_UNPAUSE:
                TimerResume(&pGameVar->gameTimer);
                if (gGameVar.gameSubMode != GAME_SUBMODE_COUNTDOWN) {
                    TimerResume(&pHudVar->raceTimer);
                }

                pPauseMenuVar->bActive = false;

                XGSfxFadeSet(500, 1024, pGameVar->pauseTimer.time);
                SfxSetReverbVol(gXGSfxVar.rvbCurLev);
                XGMusicFadeSet(500, 1024, 0, pGameVar->pauseTimer.time);

                pPauseMenuVar->mode = PAUSE_MENU_MODE_UNPAUSED;
                break;
            case PAUSE_MENU_ACTION_QUIT:
                XGMusicFadeInit();
                XGMusicStop(0);
                XGSfxFadeInit();

                RiderStatsQuitSetRacePositions();

                pPauseMenuVar->mode = PAUSE_MENU_MODE_UNPAUSED;
                pMainVar->status = MAIN_STATUS_QUIT;
                break;
            case PAUSE_MENU_ACTION_RESTART:
                gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
                gGameVar.gameSubMode = GAME_SUBMODE_STARTUP;

                XGMusicFadeInit();
                XGMusicStop(0);
                XGSfxFadeInit();

                pPauseMenuVar->mode = PAUSE_MENU_MODE_UNPAUSED;

                pMainVar->status = MAIN_STATUS_RESTART;
                break;
            case PAUSE_MENU_ACTION_RELOAD:
                XGMusicFadeInit();
                XGMusicStop(0);
                XGSfxFadeInit();

                pPauseMenuVar->mode = PAUSE_MENU_MODE_UNPAUSED;
                pMainVar->status = MAIN_STATUS_RELOAD;
                break;
            }

            if (action != PAUSE_MENU_ACTION_NONE) {
                FrontEndPauseTerm();
                for (player = 0; player < pGameVar->numPlayers; player++) {
                    HudEnable(player);
                }
            }
            break;
        }
    }
}
