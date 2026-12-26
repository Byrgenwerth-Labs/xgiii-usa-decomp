// FRONTEND.c -- the menus: their films, input, special items, shop and memory card screens, before the race and in the pause

#include "common.h"

static void FESfxAudioCallBack(s16 wPlayId);

sFrontEndClass gFrontEndVar;

/*
================
EB_Print

Does nothing in this version: the messages of the menus went here
================
*/
void EB_Print(char *pString, ...)
{
}

u8 gCupColours[4][3] = {
    { 125, 98, 40 },
    { 128, 128, 128 },
    { 128, 128, 22 },
    { 98, 118, 118 }
};

const u8 gCupLevelList[] = { 5, 1, 7, 8, 3, 6, 10, 2, 4, 9 };

char *gFEResNames[] = { "FRONTEND.FRE", "DEBUGFE.FRE", "PAUSE.FRE", "POZNOR.FRE" };

char *gFECoopMovieNames[6] = {
    "\\MpegRes\\IPU\\TEAMS\\COOP1.IPU", "\\MpegRes\\IPU\\TEAMS\\COOP2.IPU", "\\MpegRes\\IPU\\TEAMS\\COOP3.IPU",
    "\\MpegRes\\IPU\\TEAMS\\COOP4.IPU", "\\MpegRes\\IPU\\TEAMS\\COOP5.IPU", "\\MpegRes\\IPU\\TEAMS\\COOP6.IPU"
};

char *gFEMovieNames[42] = {
    "\\MpegRes\\IPU\\TEAMS\\TEAM1R1.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM2R1.IPU",
    "\\MpegRes\\IPU\\TEAMS\\TEAM3R1.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM4R1.IPU",
    "\\MpegRes\\IPU\\TEAMS\\TEAM5R1.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM6R1.IPU",
    "\\MpegRes\\IPU\\TEAMS\\TEAM1R2.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM2R2.IPU",
    "\\MpegRes\\IPU\\TEAMS\\TEAM3R2.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM4R2.IPU",
    "\\MpegRes\\IPU\\TEAMS\\TEAM5R2.IPU", "\\MpegRes\\IPU\\TEAMS\\TEAM6R2.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM00.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM01.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM02.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM03.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM04.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM05.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM06.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM07.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM08.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM09.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM10.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM11.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM12.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM13.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM14.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM15.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM16.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM17.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM18.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM19.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM20.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM21.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM22.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM23.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM24.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM25.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM26.IPU",
    "\\MpegRes\\IPU\\ITEMS\\ITEM27.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM28.IPU", "\\MpegRes\\IPU\\ITEMS\\ITEM29.IPU"
};

char *gStopperNames[2] = { "\\MpegRes\\IPU\\LEFT.IPU", "\\MpegRes\\IPU\\RIGHT.IPU" };

char *gFECupMovieNames[4][4] = {
    {
        "\\MpegRes\\IPU\\CUPS\\Cup_1_1.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_2_1.ipu",
        "\\MpegRes\\IPU\\CUPS\\Cup_4_1.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_3_1.ipu"
    },
    {
        "\\MpegRes\\IPU\\CUPS\\Cup_1_2.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_2_2.ipu",
        "\\MpegRes\\IPU\\CUPS\\Cup_4_2.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_3_2.ipu"
    },
    {
        "\\MpegRes\\IPU\\CUPS\\Cup_1_3.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_2_3.ipu",
        "\\MpegRes\\IPU\\CUPS\\Cup_4_3.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_3_3.ipu"
    },
    {
        "\\MpegRes\\IPU\\CUPS\\Cup_1_4.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_2_4.ipu",
        "\\MpegRes\\IPU\\CUPS\\Cup_4_4.ipu", "\\MpegRes\\IPU\\CUPS\\Cup_3_4.ipu"
    }
};

char *gpRiderNames[12] = {
    "Epsilon Knight", "Leoss Artimus", "Sven Illmarig", "Maxim Nemaphon", "Aculem Blade", "Garuk Claw",
    "Calista Moon", "Magenta Nuark", "Jakar Malanox", "Neo Cumulus", "Brother Brakk", "Culalem"
};

/*
================
FESetEnglishFont

Chooses one of the menus' fonts, for a text that isn't translated
================
*/
void FESetEnglishFont(u8 fontNum)
{
    FESetFont(fontNum + 50);
}

/*
================
FEInitMovie

Prepares a film that isn't loaded: notes its file name and size. When there is no such file, the name becomes empty
================
*/
void FEInitMovie(sFEMovie *pMovie, char *pFilename)
{
    sFMFile *pFile = NULL;

    pMovie->playStatus = FE_MOV_INACTIVE;
    pMovie->IPUData = NULL;
    pMovie->pSTX = NULL;
    pMovie->fileStatusFirstFrame = 0;
    pMovie->fileStatusAllFrames = 0;
    pMovie->movieNum = 0;

    strcpy(pMovie->filename, pFilename);
    if (FMOpen(&pFile, pMovie->filename, FM_PERMISSION_READ_ONLY)) {
        pMovie->fileSize = FMLength(pFile);
        FMClose(&pFile);
    } else {
        pMovie->filename[0] = '\0';
        pMovie->fileSize = 0;
    }
}

/*
================
FrontEndInit

Loads the menus that toDo stands for and prepares everything they need: language, fonts, the films of the riders, cups and shop, the first menu, the
memory card's screens, and the volumes
================
*/
void FrontEndInit(eFrontEndToDo toDo)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    XTexResetVRAM();
    FMPrepare(0x100000);
    GfxTex_Reset();
    XGSfxLvlInit(1);
    CheatInit();

    if (!ResLoad(gFEResNames[toDo], (void **) &pFEVar->pFrontEnd[toDo])) {
        exit(1);
    }
    pFEVar->pCurrFrontEnd = pFEVar->pFrontEnd[toDo];

    MpegLvlInit();
    InputSetVibrationFlags(INPUT_PAD_1, true);
    InputSetVibrationFlags(INPUT_PAD_2, true);

    if (toDo != FE_TODO_PAUSE && toDo != FE_TODO_PAUSENOR) {
        LanguageFrontEndInit(pFEVar->pCurrFrontEnd->pLanguages, gGameDataVar.language);
    } else {
        if (!gLanguageVar.pLanguage) {
            LanguageLvlInit(gGameDataVar.language);
        }
    }

    FontInit();
    FESetFont(0);
    FontSetJustify(FONT_JUSTIFY_LEFT);
    FontSetKerning(true);

    pFEVar->bCoopModeCupDisplay = false;
    pFEVar->languageTemp = gGameDataVar.language;

    if (toDo == FE_TODO_FRONTEND) {
        CheatClearFlag(CHEAT_SUPER_RACE, -1);
        CheatClearFlag(CHEAT_INFINITE_AMMO, -1);
        CheatClearFlag(CHEAT_INFINITE_SHIELD, -1);

        gFontVar.bFrontEndActive = true;
        if (pFEVar->bFirstTimeEntry) {
            RiderStatsLapTimesReset();
        }
        pFEVar->bFirstTimeEntry = false;
        pFEVar->bScalePauseMenu = true;
        RiderStatsInit(pFEVar->pCurrFrontEnd->pRiderStatsRes);

        for (i = 0; i < 3; i++) {
            pFEVar->pFrontEnd[0]->pMovieBuffers[i]->header.upload = -16;
        }
        for (i = 0; i < 12; i++) {
            FEInitMovie(&pFEVar->movies[i], gFEMovieNames[i]);
        }
        for (i = 0; i < 6; i++) {
            FEInitMovie(&pFEVar->coopMovies[i], gFECoopMovieNames[i]);
        }
        for (i = 0; i < 4; i++) {
            s32 j;

            for (j = 0; j < 4; j++) {
                FEInitMovie(&pFEVar->cupMovies[i][j], gFECupMovieNames[i][j]);
            }
        }
        for (i = 0; i < 30; i++) {
            FEInitMovie(&pFEVar->shop.shopMovies[i], gFEMovieNames[i + 12]);
        }
        FEInitMovie(&pFEVar->shop.stopperMovies[0], gStopperNames[0]);
        FEInitMovie(&pFEVar->shop.stopperMovies[1], gStopperNames[1]);

        pFEVar->bTeamSelect = false;
        if (pFEVar->nextEntry != FE_ENTRY_IGNORE) {
            FrontEndEntry(pFEVar->nextEntry);
            pFEVar->nextEntry = FE_ENTRY_IGNORE;
        }
    }

    if (toDo == FE_TODO_DEBUGFRONT) {
        FESpecialActivated(0, FE_SPECIAL_D_SETDEF);
    }

    pFEVar->buttonConfig.bAwaitNextKey = false;
    pFEVar->buttonConfig.timeLastHit = 0;
    memset(pFEVar->buttonConfig.iconItems.pItems, 0, sizeof(pFEVar->buttonConfig.iconItems.pItems));
    memset(pFEVar->buttonConfig.legendItems.pItems, 0, sizeof(pFEVar->buttonConfig.legendItems.pItems));

    pFEVar->pCurrentMenu = pFEVar->pCurrFrontEnd->ppMenus[pFEVar->pCurrFrontEnd->startMenu];
    pFEVar->pPrevMenu = NULL;
    pFEVar->pCurrentMenu->currOption = pFEVar->pCurrentMenu->defaultOption;
    FESetCurrentOption(pFEVar->pCurrentMenu, true);

    pFEVar->bDoRace = true;
    pFEVar->bGameOptionsActive = false;
    pFEVar->dolbyToPlay = 0;
    pFEVar->bDPadRepeat = false;
    pFEVar->switchTime = 0;
    pFEVar->activePad = INPUT_PAD_1;
    pFEVar->bPad2Option = false;
    pFEVar->frameCount = 0;
    pFEVar->textYScroll = 123456.7f;
    pFEVar->raceResYScroll = 0.0f;
    pFEVar->isDoing = toDo;
    pFEVar->toDoNEW = toDo;
    pFEVar->bDontUseCoopMovies = false;
    pFEVar->bRefreshText = false;
    memset(pFEVar->pTextItem, 0, sizeof(pFEVar->pTextItem));

    pFEVar->bInputPlayerName1 = true;
    pFEVar->bInputPlayerName2 = false;

    pFEVar->memCardInfo.filename[0] = '\0';
    pFEVar->memCardInfo.pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[263];
    pFEVar->memCardInfo.bConfirmMsg = false;
    pFEVar->memCardInfo.timeToRemoveMsg = 0;
    pFEVar->memCardInfo.mode = LOADSAVE_MODE_CONFIG_LOAD;
    pFEVar->memCardInfo.bWaiting = false;
    pFEVar->memCardInfo.setFileSoon = 0;
    gLoadSaveVar.loadSaveInfo.input = 0;
    pFEVar->pParentMenu = NULL;

    pFEVar->bPracticeMode = false;
    if (pFEVar->ePrevPracticeMenu >= FE_ENTRY_PRACTICE_TRK_1) {
        pFEVar->pPrevPracticeMenu = FEMenuEntry(pFEVar->ePrevPracticeMenu);
    } else {
        pFEVar->pPrevPracticeMenu = NULL;
    }

    pFEVar->numTasks = 0;
    memset(pFEVar->itemTasks, 0, sizeof(pFEVar->itemTasks) / 2);
    MemBlockAllocLo((memHandle *) &pFEVar->OnTopMenu.ppItems, 32 * sizeof(sFEItem *));
    pFEVar->OnTopMenu.numItems = 0;
    pFEVar->tweaks.verticalScale = 0.89f;
    FEApplyVerticalScale();

    pFEVar->confirmBox = FE_CONFIRM_NONE;
    pFEVar->bBackConfirm = false;
    pFEVar->pConfirmBoxTextItem = NULL;
    pFEVar->confirmBoxHitTime = 0;
    pFEVar->pwSfxPlayId = NULL;
    pFEVar->demoTimer = 0;
    pFEVar->VolumeSFXPlay = 1;

    if (pFEVar->pCurrFrontEnd->numSounds) {
        MemBlockAllocLo((memHandle *) &pFEVar->pwSfxPlayId, pFEVar->pCurrFrontEnd->numSounds * sizeof(s16));
    }

    SfxSetVolume(gXGSfxVar.userVol);
    XGMusicSetVol(gXGMusicVar.userVol);
    if (pFEVar->musicChannels < 3) {
        SfxSetMode(1);
    } else {
        SfxSetMode(2);
    }
    XGSfxLvlReverb(11, 1);
}

/*
================
FrontEndTerm

Ends the menus: stops the music and gives back films, files, fonts and language
================
*/
void FrontEndTerm(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    XGMusicStop(0);

    MemBlockFree((memHandle *) &pFEVar->OnTopMenu.ppItems);
    if (pFEVar->pCurrFrontEnd->numSounds) {
        MemBlockFree((memHandle *) &pFEVar->pwSfxPlayId);
    }

    for (i = 0; i < 12; i++) {
        while (!FEUnloadMovie(&pFEVar->movies[i])) {
            FMProcessQueue();
        }
    }

    for (i = 0; i < 6; i++) {
        while (!FEUnloadMovie(&pFEVar->coopMovies[i])) {
            FMProcessQueue();
        }
    }

    FEUnloadCupMovies(true);
    FEFreeShop(false, true);
    MpegLvlTerm();
    FMUnPrepare();
    FEUnloadText(false);
    ResFree((void **) &pFEVar->pFrontEnd[pFEVar->isDoing]);
    TexMgrReset();
    DMAHouseKeeping();
    FontTerm();

    if (pFEVar->isDoing != FE_TODO_PAUSE && pFEVar->isDoing != FE_TODO_PAUSENOR) {
        LanguageFrontEndTerm();
    } else {
        if (gLanguageVar.pLanguage) {
            LanguageLvlTerm();
        }
    }

    gFontVar.bFrontEndActive = false;
}

/*
================
FERotatePoint

Turns a point of the screen around another one. Heights count double, as the screen has only half as many lines
================
*/
void FERotatePoint(f32 *x, f32 *y, f32 aboutX, f32 aboutY, f32 angleDeg)
{
    f32 xtemp;
    f32 ytemp;
    f32 pointX;
    f32 pointY;
    f32 cosAngle; // our name
    f32 sinAngle; // our name

    aboutY *= 2.0f;

    pointX = *x - aboutX;
    pointY = (*y * 2.0f) - aboutY;

    angleDeg = DEG2RAD(angleDeg);
    cosAngle = cosf(angleDeg);
    sinAngle = sinf(angleDeg);

    xtemp = (pointX * cosAngle) + (pointY * sinAngle);
    ytemp = (pointY * cosAngle) - (pointX * sinAngle);

    xtemp += aboutX;
    ytemp += aboutY;

    *x = xtemp;
    *y = ytemp / 2.0f;
}

/*
================
FESwitchSounds

Does nothing in this version. It is called when one menu follows another
================
*/
void FESwitchSounds(sFEMenu *pNew, sFEMenu *pPrev)
{
}

/*
================
FEPreProcessMenuFlags

Does what the flags of the menu ask for that has just been opened: 1 makes it the one to go back to, 4 chooses its default option
================
*/
void FEPreProcessMenuFlags(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;

    if (pMenu->flags & FE_MENU_PARENT) {
        pFEVar->pParentMenu = pMenu;
    }

    if (pMenu->flags & FE_MENU_DEFAULT_OPTION) {
        pMenu->currOption = pMenu->defaultOption;
        FESetCurrentOption(pMenu, true);
    }
}

/*
================
FEDivertMenu

Returns the menu to be opened instead of pMenu, or pMenu itself. It leads to the end of the game or to the next speed class after a cup, back to the
state before the race when the player hasn't qualified, to the current cup, to the directory of the chosen memory card, to the player's team, and to
the last track that was practised
================
*/
sFEMenu *FEDivertMenu(sFEMenu *pMenu)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pNewMenu = pMenu;
    s32 currentTeam = 0;

    if (pNewMenu == FEMenuEntry(FE_ENTRY_RIDER_STATUS1)) {
        if (gGameDataVar.currentCup >= 4 && pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_LEAGUE_REWARD)) {
            pNewMenu = FEMenuEntry(FE_ENTRY_GAME_WINNER);
        } else if (gGameDataVar.currentCup == 0 && gGameDataVar.currentCupTrack == 0
                && pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_LEAGUE_REWARD)) {
            pNewMenu = FEMenuEntry(FE_ENTRY_NEW_SPEED_CLASS);
        }
    } else if (pNewMenu == FEMenuEntry(FE_ENTRY_GAME_OVER_DUDE)) {
        if (!pFEVar->gameInfo.bQualified) {
            s32 p;

            for (p = 0; p < 2; p++) {
                gGameDataVar.players[p].bankBalance = gGameDataContinue.players[p].bankBalance;
                gGameDataVar.players[p].careerEarnings = gGameDataContinue.players[p].careerEarnings;
                gGameDataVar.players[p].prevCupCareerEarnings = gGameDataContinue.players[p].prevCupCareerEarnings;
                memcpy(gGameDataVar.players[p].weapons, gGameDataContinue.players[p].weapons, sizeof(gGameDataVar.players[p].weapons));
                memcpy(gGameDataVar.players[p].items, gGameDataContinue.players[p].items, sizeof(gGameDataVar.players[p].items));
                memcpy(gGameDataVar.players[p].shopUnlocked, gGameDataContinue.players[p].shopUnlocked,
                        sizeof(gGameDataVar.players[p].shopUnlocked));
            }

            gGameDataVar.currentCupTrack = gGameDataContinue.currentCupTrack;
            gGameDataVar.currentCup = gGameDataContinue.currentCup;
            memcpy(gGameDataVar.timeTrialTimes, gGameDataContinue.timeTrialTimes, sizeof(gGameDataVar.timeTrialTimes));
            memcpy(gGameDataVar.cupRacePositions, gGameDataContinue.cupRacePositions, sizeof(gGameDataVar.cupRacePositions));
            gGameDataVar.bGameCompleted = gGameDataContinue.bGameCompleted;
            gGameDataVar.currentSpeedClass = gGameDataContinue.currentSpeedClass;
        } else if (gGameDataVar.currentCupTrack == 0) {
            pNewMenu = FEMenuEntry(FE_ENTRY_LEAGUE_REWARD);
        } else {
            pNewMenu = FEMenuEntry(FE_ENTRY_LEAGUE_SELECT);
        }
    } else if (pFEVar->pPrevMenu && pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_LEAGUE_SELECT)) {
        if (pNewMenu == FEMenuEntry(FE_ENTRY_LEAGUE_1) || pNewMenu == FEMenuEntry(FE_ENTRY_LEAGUE_2)
                || pNewMenu == FEMenuEntry(FE_ENTRY_LEAGUE_3) || pNewMenu == FEMenuEntry(FE_ENTRY_LEAGUE_4)) {
            if (gGameDataVar.currentCup < 4) {
                pNewMenu = FEMenuEntry(FE_ENTRY_LEAGUE_1 + gGameDataVar.currentCup);
            } else {
                pNewMenu = FEMenuEntry(FE_ENTRY_LEAGUE_4);
            }
        }
    } else if (pMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1)) {
        if (gLoadSaveVar.loadSaveInfo.cardSelected == CARD_2) {
            pNewMenu = FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_2);
        }
        FEMemCardSetFile();
        pFEVar->memCardInfo.setFileSoon = 16;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_2)) {
        if (gLoadSaveVar.loadSaveInfo.cardSelected == CARD_1 || gLoadSaveVar.loadSaveInfo.cardSelected == CARD_NONE) {
            pNewMenu = FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1);
        }
        FEMemCardSetFile();
        pFEVar->memCardInfo.setFileSoon = 16;
    } else if (!pFEVar->bTeamSelect) {
        if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_1) || pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_2)
                || pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_3) || pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_4)
                || pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_5) || pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_6)) {
            pNewMenu = FEMenuEntry(FE_ENTRY_TEAM_SELECT_1 + gGameDataVar.players[pFEVar->activePad].team);
        }
    } else {
        if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_1)) {
            currentTeam = 0;
        } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_2)) {
            currentTeam = 1;
        } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_3)) {
            currentTeam = 2;
        } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_4)) {
            currentTeam = 3;
        } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_5)) {
            currentTeam = 4;
        } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_6)) {
            currentTeam = 5;
        }
        gGameDataVar.players[pFEVar->activePad].team = currentTeam;
    }

    if (pFEVar->pPrevPracticeMenu && !pFEVar->bPracticeMode) {
        if (pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_1) || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_2)
                || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_3) || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_4)
                || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_5) || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_6)
                || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_7) || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_8)
                || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_9) || pMenu == FEMenuEntry(FE_ENTRY_PRACTICE_TRK_10)) {
            pNewMenu = pFEVar->pPrevPracticeMenu;
        }
    }

    return pNewMenu;
}

/*
================
FESwitchMenu

Opens a menu. Items of the old and the new menu with the same tag belong together: the one turns into the other. Then everything is prepared that
the menu's entry, its special items and its flags ask for
================
*/
void FESwitchMenu(sFEMenu *pNewMenu)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pPrevMenu;
    sFEItem *pNewItem = NULL;
    sFEItem *pPrevItem = NULL;
    s32 n;
    s32 p;

    if (!pFEVar->bTeamSelect) {
        pNewMenu = FEDivertMenu(pNewMenu);
    }

    pFEVar->bRiderSelect1 = pFEVar->bRiderSelect2 = false;
    pFEVar->bLinkXLocked = false;
    pPrevMenu = pFEVar->pCurrentMenu;
    pFEVar->pCurrentMenu = pNewMenu;
    pFEVar->bCoopModeCupDisplay = false;
    pFEVar->bDPadRepeat = false;
    pFEVar->bVibrationHighlighted = false;

    if (pPrevMenu != pNewMenu) {
        FERemoveItemTasks();
        EB_Print("Specials:  ");

        n = 0;
        p = 0;
        while (n < pNewMenu->numItems || p < pPrevMenu->numItems) {
            if (n < pNewMenu->numItems) {
                pNewItem = pNewMenu->ppItemsTagSorted[n];
                pNewItem->pPrevItem = NULL;
                pNewItem->pPrevState = NULL;
            }

            if (p < pPrevMenu->numItems) {
                pPrevItem = pPrevMenu->ppItemsTagSorted[p];
                pPrevItem->pPrevItem = NULL;
                pPrevItem->pPrevState = NULL;
            }

            if (n >= pNewMenu->numItems || p >= pPrevMenu->numItems) {
                n++;
                p++;
            } else {
                if (pNewItem->tag == pPrevItem->tag) {
                    pNewItem->pPrevItem = pPrevItem;
                    pNewItem->pPrevState = &pPrevItem->state[pPrevItem->currState];
                    pPrevItem->pPrevItem = pNewItem;
                    pPrevItem->pPrevState = &pNewItem->state[pNewItem->currState];
                    n++;
                    p++;
                } else if (pNewItem->tag < pPrevItem->tag) {
                    n++;
                } else if (pPrevItem->tag < pNewItem->tag) {
                    p++;
                }
            }
        }

        EB_Print("\n");

        pFEVar->OnTopMenu.numItems = 0;
        pFEVar->confirmBox = FE_CONFIRM_NONE;
        pFEVar->pConfirmBoxTextItem = NULL;

        FEPreProcessEntryPoints();
        FEPreProcessSpecials();
        FEPreProcessMenuFlags();

        pFEVar->textYScroll = 123456.7f;
        pFEVar->raceResYScroll = 0.0f;
    }

    pFEVar->switchTime = TimerGet(&pFEVar->timer);

    pFEVar->frameCount = 0;
    pFEVar->pPrevMenu = pPrevMenu;

    FESpecialHighlighted(pFEVar->pCurrentMenu->currOption, FE_SPECIAL_NOTSPECIAL);
}

/*
================
FrontEndInterpolateState

Works out how an item looks between two states: frac 0 is pFromState, 1 is pToState. What turns or scrolls by itself goes on from where it is.
Without pFromState the item only fades in, when the last menu was dark or the item is a part of the background
================
*/
void FrontEndInterpolateState(sFEItemState *pDstState, sFEItemState *pFromState, sFEItemState *pToState, f32 frac)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    f32 toAngle;
    f32 fromAngle;

    if (!pFromState) {
        if (pFEVar->pCurrentMenu == pFEVar->pPrevMenu) {
            return;
        }

        if (pFEVar->pPrevMenu) {
            if (pFEVar->pPrevMenu->numItems) {
                if (pFEVar->pPrevMenu->ppItems[0]->state[pFEVar->pPrevMenu->ppItems[0]->currState].a < 3
                        || (pFEVar->pPrevMenu->ppItems[0]->state[pFEVar->pPrevMenu->ppItems[0]->currState].r < 3
                            && pFEVar->pPrevMenu->ppItems[0]->state[pFEVar->pPrevMenu->ppItems[0]->currState].g < 3
                            && pFEVar->pPrevMenu->ppItems[0]->state[pFEVar->pPrevMenu->ppItems[0]->currState].b < 3)) {
                    pDstState->a = pToState->a * frac;
                }
            }
        }

        if ((pToState->height + pToState->scrollX) + (pToState->scrollY + pToState->rotAnim) == 0
                && (pToState->vert[1].x - pToState->vert[0].x == 256.0f
                    || pToState->vert[1].x - pToState->vert[0].x == 320.0f)) {
            pDstState->a = pToState->a * frac;
        }
        return;
    }

    if (!pToState->rotAnim) {
        toAngle = pToState->rotAngle;
        fromAngle = pFromState->rotAngle;

        while (fabsf(toAngle - fromAngle) > 180.0f) {
            if (toAngle < fromAngle) {
                toAngle += 360.0f;
            } else {
                fromAngle += 360.0f;
            }
        }
        pDstState->rotAngle = fromAngle + (toAngle - fromAngle) * frac;
    } else {
        pDstState->rotAngle = pToState->rotAngle = pFromState->rotAngle;
    }

    pDstState->aboutX = pFromState->aboutX + (pToState->aboutX - pFromState->aboutX) * frac;
    pDstState->aboutY = pFromState->aboutY + (pToState->aboutY - pFromState->aboutY) * frac;
    pDstState->r = (f32) pFromState->r + ((f32) pToState->r - (f32) pFromState->r) * frac;
    pDstState->g = (f32) pFromState->g + ((f32) pToState->g - (f32) pFromState->g) * frac;
    pDstState->b = (f32) pFromState->b + ((f32) pToState->b - (f32) pFromState->b) * frac;
    pDstState->a = (f32) pFromState->a + ((f32) pToState->a - (f32) pFromState->a) * frac;

    if (!pToState->scrollX) {
        pDstState->vert[0].x = pFromState->vert[0].x + (pToState->vert[0].x - pFromState->vert[0].x) * frac;
        pDstState->vert[1].x = pFromState->vert[1].x + (pToState->vert[1].x - pFromState->vert[1].x) * frac;
        pDstState->vert[2].x = pFromState->vert[2].x + (pToState->vert[2].x - pFromState->vert[2].x) * frac;
        pDstState->vert[3].x = pFromState->vert[3].x + (pToState->vert[3].x - pFromState->vert[3].x) * frac;
    } else {
        pDstState->vert[0].x = pToState->vert[0].x = pFromState->vert[0].x;
        pDstState->vert[1].x = pToState->vert[1].x = pFromState->vert[1].x;
        pDstState->vert[2].x = pToState->vert[2].x = pFromState->vert[2].x;
        pDstState->vert[3].x = pToState->vert[3].x = pFromState->vert[3].x;
    }

    if (!pToState->scrollY) {
        pDstState->vert[0].y = pFromState->vert[0].y + (pToState->vert[0].y - pFromState->vert[0].y) * frac;
        pDstState->vert[1].y = pFromState->vert[1].y + (pToState->vert[1].y - pFromState->vert[1].y) * frac;
        pDstState->vert[2].y = pFromState->vert[2].y + (pToState->vert[2].y - pFromState->vert[2].y) * frac;
        pDstState->vert[3].y = pFromState->vert[3].y + (pToState->vert[3].y - pFromState->vert[3].y) * frac;
    } else {
        pDstState->vert[0].y = pToState->vert[0].y = pFromState->vert[0].y;
        pDstState->vert[1].y = pToState->vert[1].y = pFromState->vert[1].y;
        pDstState->vert[2].y = pToState->vert[2].y = pFromState->vert[2].y;
        pDstState->vert[3].y = pToState->vert[3].y = pFromState->vert[3].y;
    }

    pDstState->height = (f32) pFromState->height + ((f32) pToState->height - (f32) pFromState->height) * frac;
    pDstState->scrollX = (f32) pFromState->scrollX + ((f32) pToState->scrollX - (f32) pFromState->scrollX) * frac;
    pDstState->scrollY = (f32) pFromState->scrollY + ((f32) pToState->scrollY - (f32) pFromState->scrollY) * frac;
    pDstState->rotAnim = (f32) pFromState->rotAnim + ((f32) pToState->rotAnim - (f32) pFromState->rotAnim) * frac;
}

/*
================
FERenderText

Draws the texts of the current menu
================
*/
void FERenderText(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    for (i = 0; i < 100; i++) {
        sFEItem *pItem = pFEVar->pTextItem[i];

        if (pItem) {
            if (pItem->pFontStr) {
                FontStrRender(pItem->pFontStr);
            }
        }
    }
}

/*
================
FESpecialRenderNeeded

Returns true if a special item of this kind changes its state before it is drawn (FERenderSpecialState)
================
*/
bool FESpecialRenderNeeded(u8 special)
{
    bool bSpecial;

    switch (special) {
    case FE_SPECIAL_IPU_RIDER1:
    case FE_SPECIAL_IPU_RIDER2:
    case FE_SPECIAL_IPU_SHOP_LEFT:
    case FE_SPECIAL_IPU_SHOP_MIDDLE:
    case FE_SPECIAL_IPU_SHOP_RIGHT:
    case FE_SPECIAL_OPTION_DOLBY:
    case FE_SPECIAL_OPTION_STEREO:
    case FE_SPECIAL_CONTROL_BGM:
    case FE_SPECIAL_CONTROL_SFX:
    case FE_SPECIAL_CONTROL_SPEECH:
    case FE_SPECIAL_CONFIG_ICON_X:
    case FE_SPECIAL_CONFIG_ICON_SQUARE:
    case FE_SPECIAL_CONFIG_ICON_CIRCLE:
    case FE_SPECIAL_CONFIG_ICON_TRI:
    case FE_SPECIAL_CONFIG_ICON_L1:
    case FE_SPECIAL_CONFIG_ICON_L2:
    case FE_SPECIAL_CONFIG_ICON_R1:
    case FE_SPECIAL_CONFIG_ICON_R2:
    case FE_SPECIAL_IPU_RIDER_CURRENT:
    case FE_SPECIAL_ANIMATE_STATES:
    case FE_SPECIAL_SET_MAX_BIKES:
    case FE_SPECIAL_DISPLAY_MAX_BIKES:
    case FE_SPECIAL_SET_LANGUAGE:
    case FE_SPECIAL_DISPLAY_LANGUAGE:
    case FE_SPECIAL_DISPLAY_CAMERAVIEW:
    case FE_SPECIAL_SWITCH_VULCAN:
    case FE_SPECIAL_SWITCH_ROCKETS:
    case FE_SPECIAL_SWITCH_REARBLASTERS:
    case FE_SPECIAL_SWITCH_HEATSEEKER:
    case FE_SPECIAL_SWITCH_DISRUPTOR:
    case FE_SPECIAL_SWITCH_LEECH:
    case FE_SPECIAL_SWITCH_MICROMINES:
    case FE_SPECIAL_SWITCH_EMP:
    case FE_SPECIAL_SWITCH_FLASHMORTAR:
    case FE_SPECIAL_SWITCH_REARTURRET:
    case FE_SPECIAL_SWITCH_RAILGUN:
    case FE_SPECIAL_SWITCH_CUP0:
    case FE_SPECIAL_SWITCH_CUP1:
    case FE_SPECIAL_SWITCH_CUP2:
    case FE_SPECIAL_SWITCH_CUP3:
    case FE_SPECIAL_CONFIG_ICON_L3:
    case FE_SPECIAL_CONFIG_ICON_R3:
    case FE_SPECIAL_MC_SWITCH_CUP0:
    case FE_SPECIAL_MC_SWITCH_CUP1:
    case FE_SPECIAL_MC_SWITCH_CUP2:
    case FE_SPECIAL_MC_SWITCH_CUP3:
    case FE_SPECIAL_MC_REMOVE_IF_ONE_CARD:
    case FE_SPECIAL_DISPLAY_CUP_MOVIE:
    case FE_SPECIAL_CONFIRM_BOX:
    case FE_SPECIAL_COLOURED_CUPS:
    case FE_SPECIAL_ERASE_WHEN_LOCKED_OR_MSG_DISPLAYED:
    case FE_SPECIAL_SCROLL_AND_TILE_VERTICAL:
    case FE_SPECIAL_BACK_CONFIRM_BOX:
    case FE_SPECIAL_REMOVE_WHEN_MC_WAITING:
    case FE_SPECIAL_FREE_ENGINE_MOVIE:
        bSpecial = true;
        break;
    default:
        bSpecial = false;
        break;
    }

    return bSpecial;
}

/*
================
FEEnableDisable

Gives an item its normal colour, or makes it black and nearly transparent
================
*/
void FEEnableDisable(sFEItemState *pIS, bool bEnable)
{
    if (bEnable) {
        pIS->r = pIS->g = pIS->b = pIS->a = 128;
    } else {
        pIS->r = pIS->g = pIS->b = 0;
        pIS->a = 30;
    }
}

/*
================
FEEnableDisableCup

Gives a cup the colour of the highest speed class in which it has been won, or makes it black and nearly transparent
================
*/
void FEEnableDisableCup(sFEItemState *pIS, bool bEnable, u8 cupNum)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (bEnable) {
        s8 speedClass = -1;
        s8 currentCup;
        s8 speedClassUnlocked;

        if (pFEVar->memCardInfo.bMemCardSystemActive) {
            currentCup = pFEVar->memCardInfo.confirmLoadInfo.currentCup;
            speedClassUnlocked = pFEVar->memCardInfo.confirmLoadInfo.speedClassUnlocked;
        } else {
            currentCup = gGameDataVar.currentCup;
            speedClassUnlocked = gGameDataVar.speedClassUnlocked;
        }

        if (cupNum < 3) {
            speedClass = speedClassUnlocked - 1;
            if (cupNum < currentCup) {
                speedClass++;
            }
            speedClass = (speedClass >= 4) ? 3 : speedClass;
        }

        if (speedClass < 0) {
            speedClass = 0;
        }

        pIS->r = gCupColours[speedClass][0];
        pIS->g = gCupColours[speedClass][1];
        pIS->b = gCupColours[speedClass][2];
        pIS->a = 128;
        pIS->height = 3;
    } else {
        pIS->r = pIS->g = pIS->b = 0;
        pIS->a = 30;
        pIS->height = 0;
    }
}

/*
================
FERenderCupPosition

Draws the place that a player reached in a race of the cup into its item, an R from 13 on
================
*/
void FERenderCupPosition(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 x;
    s32 y;
    sFEItemState *pIS = &pItem->state[pItem->currState];
    s32 pos = pItem->sparePads[0];

    if (!pos) {
        return;
    }

    x = (pIS->vert[0].x + pIS->vert[1].x) * 0.5f;
    y = (pIS->vert[0].y + pIS->vert[2].y) * 0.5f;

    FontSetColour(((u32) (MAX((f32) pFEVar->menuAlpha - 30.0f, 0.0f) * 0.8f) << 24) | 0x808080);
    FESetEnglishFont(3);

    if (pos < 10) {
        FontPrintChar(x - 320, y - 128, 1.5f, pos + '0');
    } else if (pos < 13) {
        char *pPosStr = "10";

        // BUG: this writes into the constant itself, which nothing keeps from being shared or read-only
        pPosStr[1] = pos - 10 + '0';
        FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);
        FEFontPrintItemNoColour(&pItem->state[pItem->currState], 3, FONT_JUSTIFY_CENTRE_BOTH, 0, pPosStr);
    } else {
        FontPrintChar(x - 320, y - 128, 1.5f, 'R');
    }
}

/*
================
FERenderSpecialState

Changes the state of a special item before it is drawn: fades it in when its film has been loaded and out when it isn't wanted, moves the sliders of
the volume, colours the cups, and marks what can't be chosen. At last the change from the previous menu is added
================
*/
void FERenderSpecialState(sFEItemState *pIS, sFEItem *pI, f32 frac)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    switch (pI->special) {
    case FE_SPECIAL_ERASE_WHEN_LOCKED_OR_MSG_DISPLAYED:
        if (!pFEVar->bLinkXLocked && pFEVar->confirmBox != FE_CONFIRM_ON_SCREEN) {
            if (pI->state[pI->currState].a < 127) {
                pI->state[pI->currState].a += MIN(128 - pI->state[pI->currState].a, 20);
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    case FE_SPECIAL_REMOVE_WHEN_MC_WAITING:
        if (pFEVar->memCardInfo.bWaiting) {
            if (pI->state[pI->currState].a > 0) {
                pI->state[pI->currState].a -= MIN(pI->state[pI->currState].a, 20);
            }
        } else {
            if (pI->state[pI->currState].a < 127) {
                pI->state[pI->currState].a += MIN(128 - pI->state[pI->currState].a, 20);
            }
        }
        break;
    case FE_SPECIAL_CONFIRM_BOX:
        if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN) {
            if (pI->state[pI->currState].a < 128) {
                pI->state[pI->currState].a += 16;
            }
        } else if (pFEVar->confirmBox == FE_CONFIRM_AVAIL) {
            pI->state[0].a = 0;
            if (pI->numStates > 1) {
                pI->state[1].a = 0;
            }
        } else {
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
            pI->state[0].a = 0;
            if (pI->numStates > 1) {
                pI->state[1].a = 0;
            }
        }
        break;
    case FE_SPECIAL_BACK_CONFIRM_BOX:
        if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN) {
            if (pI->state[pI->currState].a < 128) {
                pI->state[pI->currState].a += 16;
            }
        } else if (pFEVar->confirmBox == FE_CONFIRM_AVAIL) {
            pI->state[0].a = 0;
            if (pI->numStates > 1) {
                pI->state[1].a = 0;
            }
        } else {
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
            pI->state[pI->currState].a = 0;
            if (pI->numStates > 1) {
                pI->state[1].a = 0;
            }
        }
        break;
    case FE_SPECIAL_MC_REMOVE_IF_ONE_CARD:
        if (gLoadSaveVar.loadSaveInfo.cardInfo[0].cardStatus == CARD_NOT_PRESENT
                || gLoadSaveVar.loadSaveInfo.cardInfo[1].cardStatus == CARD_NOT_PRESENT) {
            pI->state[pI->currState].a = 0;
        } else {
            pI->state[pI->currState].a = 128;
        }
        break;
    case FE_SPECIAL_DISPLAY_CUP_MOVIE:
        if (FECurrentCupMovie()->fileStatusFirstFrame & FM_READ_DONE) {
            if (pI->state[pI->currState].a < 127) {
                pI->state[pI->currState].a += 2;
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    case FE_SPECIAL_FREE_ENGINE_MOVIE:
        if (pFEVar->shop.shopMovies[gGameDataVar.players[0].engineNumber + 11].fileStatusFirstFrame & FM_READ_DONE) {
            if (pI->state[pI->currState].a < 128) {
                pI->state[pI->currState].a += MIN(128 - pI->state[pI->currState].a, 3);
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    case FE_SPECIAL_IPU_SHOP_LEFT:
        if (pFEVar->shop.items[MAX(0, pFEVar->shop.currentItem)].pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            if (pI->state[pI->currState].a > 64) {
                pI->state[pI->currState].a -= 2;
            }
            if (pI->state[pI->currState].a < 64) {
                pI->state[pI->currState].a += 2;
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    case FE_SPECIAL_IPU_SHOP_MIDDLE:
        if (pFEVar->shop.bItemAvailable) {
            if (pFEVar->shop.items[pFEVar->shop.currentItem + 1].pMovie
                    && (pFEVar->shop.items[pFEVar->shop.currentItem + 1].pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
                if (pI->state[pI->currState].a < 127) {
                    pI->state[pI->currState].a += 2;
                }
            } else {
                pI->state[pI->currState].a = 0;
                if (pI->pPrevState) {
                    pI->pPrevState->a = 0;
                }
            }
        } else {
            // dark while it can't be bought
            if (pFEVar->shop.items[pFEVar->shop.currentItem + 1].pMovie
                    && (pFEVar->shop.items[pFEVar->shop.currentItem + 1].pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
                if (pI->state[pI->currState].a < 64) {
                    pI->state[pI->currState].a += 2;
                }
                if (pI->state[pI->currState].a > 64) {
                    pI->state[pI->currState].a -= 2;
                }
            } else {
                pI->state[pI->currState].a = 0;
                if (pI->pPrevState) {
                    pI->pPrevState->a = 0;
                }
            }
        }
        break;
    case FE_SPECIAL_IPU_SHOP_RIGHT:
        if (pFEVar->shop.items[MIN(pFEVar->shop.numItems - 1, pFEVar->shop.currentItem + 2)].pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            if (pI->state[pI->currState].a > 64) {
                pI->state[pI->currState].a -= 2;
            }
            if (pI->state[pI->currState].a < 64) {
                pI->state[pI->currState].a += 2;
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    case FE_SPECIAL_IPU_RIDER_CURRENT: {
        sFEMovie *pMovie;
        u8 playerRider = pFEVar->activePad;

        if (gGameVar.gameType == GAME_TYPE_VERSUS) {
            // the winner
            if (gRiderStatsVar.riderStats[1].racePosition > 0
                    && gRiderStatsVar.riderStats[1].racePosition < gRiderStatsVar.riderStats[0].racePosition) {
                playerRider = 1;
            }
        }

        if (pFEVar->bCoopModeCupDisplay) {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }

        if (gGameVar.gameType == GAME_TYPE_COOP && !pFEVar->bDontUseCoopMovies) {
            pMovie = &pFEVar->coopMovies[gGameDataVar.players[0].team];
        } else if (gGameDataVar.players[pFEVar->activePad].rider == 0) {
            pMovie = &pFEVar->movies[gGameDataVar.players[playerRider].team];
        } else {
            pMovie = &pFEVar->movies[gGameDataVar.players[playerRider].team + 6];
        }

        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            if (pI->state[pI->currState].a < pI->sparePads[0]) {
                pI->state[pI->currState].a += MIN(pI->sparePads[0], 3);
            }
        } else {
            pI->state[pI->currState].a = 0;
            if (pI->pPrevState) {
                pI->pPrevState->a = 0;
            }
        }
        break;
    }
    case FE_SPECIAL_IPU_RIDER1: {
        sFEMovie *pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team];

        if (pFEVar->bRiderSelect1) {
            if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
                if (pI->state[pI->currState].a < 128) {
                    pI->state[pI->currState].a += MIN(128 - pI->state[pI->currState].a, 3);
                }
            } else {
                pI->state[pI->currState].a = 0;
                if (pI->pPrevState) {
                    pI->pPrevState->a = 0;
                }
            }
        }
        break;
    }
    case FE_SPECIAL_IPU_RIDER2:
        if (pFEVar->bRiderSelect2) {
            sFEMovie *pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team + 6];

            if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
                if (pI->state[pI->currState].a < 128) {
                    pI->state[pI->currState].a += MIN(128 - pI->state[pI->currState].a, 3);
                }
            } else {
                pI->state[pI->currState].a = 0;
                if (pI->pPrevState) {
                    pI->pPrevState->a = 0;
                }
            }
        }
        break;
    case FE_SPECIAL_SET_MAX_BIKES:
    case FE_SPECIAL_DISPLAY_MAX_BIKES:
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[pI->transText], "%d", gGameDataVar.maxBikes);
        pFEVar->bRefreshText = true;
        break;
    case FE_SPECIAL_CONTROL_BGM:
        FrontEndInterpolateState(pIS, &pI->state[1], &pI->state[0], pFEVar->VolumeMusic / 255.0f);
        break;
    case FE_SPECIAL_CONTROL_SFX:
        FrontEndInterpolateState(pIS, &pI->state[1], &pI->state[0], pFEVar->VolumeSFX / 255.0f);
        break;
    case FE_SPECIAL_OPTION_DOLBY:
        *pIS = *(pI->state + (pFEVar->musicChannels < 3 ? 0 : 1));
        break;
    case FE_SPECIAL_OPTION_STEREO:
        *pIS = *(pI->state + (pFEVar->musicChannels > 2 ? 0 : 1));
        break;
    case FE_SPECIAL_SWITCH_VULCAN:
    case FE_SPECIAL_SWITCH_ROCKETS:
    case FE_SPECIAL_SWITCH_REARBLASTERS:
    case FE_SPECIAL_SWITCH_HEATSEEKER:
    case FE_SPECIAL_SWITCH_DISRUPTOR:
    case FE_SPECIAL_SWITCH_LEECH:
    case FE_SPECIAL_SWITCH_MICROMINES:
    case FE_SPECIAL_SWITCH_EMP:
    case FE_SPECIAL_SWITCH_FLASHMORTAR:
    case FE_SPECIAL_SWITCH_REARTURRET:
    case FE_SPECIAL_SWITCH_RAILGUN: {
        s32 wep = pI->special - FE_SPECIAL_SWITCH_VULCAN;

        FEEnableDisable(&pI->state[pI->currState], gGameDataVar.players[pFEVar->activePad].weapons[wep]);
        break;
    }
    case FE_SPECIAL_COLOURED_CUPS:
        pI->state[pI->currState].r = gCupColours[gGameDataVar.currentSpeedClass][0];
        pI->state[pI->currState].g = gCupColours[gGameDataVar.currentSpeedClass][1];
        pI->state[pI->currState].b = gCupColours[gGameDataVar.currentSpeedClass][2];
        break;
    case FE_SPECIAL_SWITCH_CUP0:
        FEEnableDisableCup(&pI->state[pI->currState], gGameDataVar.speedClassUnlocked != 0 || gGameDataVar.currentCup != 0,
                pI->special - FE_SPECIAL_SWITCH_CUP0);
        break;
    case FE_SPECIAL_SWITCH_CUP1:
        FEEnableDisableCup(&pI->state[pI->currState], gGameDataVar.speedClassUnlocked != 0 || gGameDataVar.currentCup > 1,
                pI->special - FE_SPECIAL_SWITCH_CUP0);
        break;
    case FE_SPECIAL_SWITCH_CUP2:
        FEEnableDisableCup(&pI->state[pI->currState], gGameDataVar.speedClassUnlocked != 0 || gGameDataVar.currentCup > 2,
                pI->special - FE_SPECIAL_SWITCH_CUP0);
        break;
    case FE_SPECIAL_SWITCH_CUP3:
        FEEnableDisable(&pI->state[pI->currState], gGameDataVar.speedClassUnlocked > 2 && gGameDataVar.tracksUnlocked > 9);
        break;
    case FE_SPECIAL_MC_SWITCH_CUP0:
        FEEnableDisableCup(&pI->state[pI->currState],
                pFEVar->memCardInfo.confirmLoadInfo.speedClassUnlocked != 0 || pFEVar->memCardInfo.confirmLoadInfo.tracksUnlocked > 2,
                pI->special - FE_SPECIAL_MC_SWITCH_CUP0);
        break;
    case FE_SPECIAL_MC_SWITCH_CUP1:
        FEEnableDisableCup(&pI->state[pI->currState],
                pFEVar->memCardInfo.confirmLoadInfo.speedClassUnlocked != 0 || pFEVar->memCardInfo.confirmLoadInfo.tracksUnlocked > 5,
                pI->special - FE_SPECIAL_MC_SWITCH_CUP0);
        break;
    case FE_SPECIAL_MC_SWITCH_CUP2:
        FEEnableDisableCup(&pI->state[pI->currState],
                pFEVar->memCardInfo.confirmLoadInfo.speedClassUnlocked != 0 || pFEVar->memCardInfo.confirmLoadInfo.tracksUnlocked > 8,
                pI->special - FE_SPECIAL_MC_SWITCH_CUP0);
        break;
    case FE_SPECIAL_MC_SWITCH_CUP3:
        FEEnableDisable(&pI->state[pI->currState],
                pFEVar->memCardInfo.confirmLoadInfo.speedClassUnlocked > 2 && pFEVar->memCardInfo.confirmLoadInfo.tracksUnlocked > 9);
        break;
    case FE_SPECIAL_ANIMATE_STATES: {
        f32 animFrac = (pFEVar->timer.time % 1000) / 500.0f;

        if (animFrac > 1.0f) {
            animFrac = 2.0f - animFrac;
        }
        FrontEndInterpolateState(pIS, &pI->state[1], &pI->state[0], animFrac);
        break;
    }
    }

    if (frac < 1.0f && pFEVar->pCurrentMenu != pFEVar->pPrevMenu) {
        FrontEndInterpolateState(pIS, pI->pPrevState, pIS, frac);
    }
}

/*
================
FEApplyVerticalScale

Makes all menus lower by tweaks.verticalScale, towards the upper edge of the screen. Items that are turned are turned back for it and then again
================
*/
void FEApplyVerticalScale(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu;
    sFEItem *pI;
    sFEItemState *pIS;
    s32 menu;
    s32 item;
    s32 numMenus;
    s32 numItems;
    s32 state;
    f32 scale;

    numMenus = pFEVar->pCurrFrontEnd->numMenus;
    scale = pFEVar->tweaks.verticalScale;
    for (menu = 0; menu < numMenus; menu++) {
        pMenu = pFEVar->pCurrFrontEnd->ppMenus[menu];
        numItems = pMenu->numItems;
        for (item = 0; item < numItems; item++) {
            pI = pMenu->ppItems[item];
            if (!pI->tag) {
                continue;
            }

            for (state = 0; state < pI->numStates; state++) {
                pIS = &pI->state[state];
                if ((pIS->aboutX != 0.0f || pIS->aboutY != 0.0f) && pIS->rotAngle != 0.0f) {
                    FERotatePoint(&pIS->vert[0].x, &pIS->vert[0].y, pIS->aboutX, pIS->aboutY, pIS->rotAngle);
                    FERotatePoint(&pIS->vert[1].x, &pIS->vert[1].y, pIS->aboutX, pIS->aboutY, pIS->rotAngle);
                    FERotatePoint(&pIS->vert[2].x, &pIS->vert[2].y, pIS->aboutX, pIS->aboutY, pIS->rotAngle);
                    FERotatePoint(&pIS->vert[3].x, &pIS->vert[3].y, pIS->aboutX, pIS->aboutY, pIS->rotAngle);
                }

                pIS->vert[0].y = floorf((pIS->vert[0].y + 256.0f) * scale - scale * 256.0f + 0.5f);
                pIS->vert[1].y = floorf((pIS->vert[1].y + 256.0f) * scale - scale * 256.0f + 0.5f);
                pIS->vert[2].y = floorf((pIS->vert[2].y + 256.0f) * scale - scale * 256.0f + 0.5f);
                pIS->vert[3].y = floorf((pIS->vert[3].y + 256.0f) * scale - scale * 256.0f + 0.5f);
                pIS->aboutY = floorf((pIS->aboutY + 256.0f) * scale - scale * 256.0f + 0.5f);

                if ((pIS->aboutX != 0.0f || pIS->aboutY != 0.0f) && pIS->rotAngle != 0.0f) {
                    FERotatePoint(&pIS->vert[0].x, &pIS->vert[0].y, pIS->aboutX, pIS->aboutY, -pIS->rotAngle);
                    FERotatePoint(&pIS->vert[1].x, &pIS->vert[1].y, pIS->aboutX, pIS->aboutY, -pIS->rotAngle);
                    FERotatePoint(&pIS->vert[2].x, &pIS->vert[2].y, pIS->aboutX, pIS->aboutY, -pIS->rotAngle);
                    FERotatePoint(&pIS->vert[3].x, &pIS->vert[3].y, pIS->aboutX, pIS->aboutY, -pIS->rotAngle);
                }
            }
        }
    }
}

/*
================
FERenderVerticalTiledSprites

Draws a sprite again and again below itself, from the upper edge of the screen to the lower one
================
*/
void FERenderVerticalTiledSprites(sDMAblock *pBlock, sVec2 *pVerts)
{
    f32 height;
    s32 numSpritesNeeded;
    f32 startY;
    s32 i;

    height = fabsf(pVerts[2].y - pVerts[0].y);
    numSpritesNeeded = 256.0f / height;
    startY = fmodf(pVerts[0].y, height);

    if (startY > 0.0f) {
        startY -= height;
        numSpritesNeeded++;
    }

    startY -= height;
    numSpritesNeeded++;

    pVerts[0].y = startY;
    pVerts[1].y = startY;
    pVerts[2].y = startY + height;
    pVerts[3].y = startY + height;

    for (i = 0; i < numSpritesNeeded; i++) {
        pVerts[0].y += height;
        pVerts[1].y += height;
        pVerts[2].y += height;
        pVerts[3].y += height;

        DMAHUDSetSprite(pBlock, pVerts);
    }
}

/*
================
FERender

Draws the sprites of the current menu, and works out where its texts stand and which colour they have. While frac is below 1 the menu changes: the
items stand between their places in the last menu and in this one, and their pictures fade into each other. It also turns and scrolls the items that
move by themselves; an item that has left the screen on one side comes back on the other
================
*/
void FERender(f32 frac)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;    // our name
    sFEMenu *pCurrMenu;
    sFEItem *pI;
    sFEItemState *pIS;
    bool bDoneWrap = false;
    s32 item;
    s32 i;
    static sFEItemState itemState;
    sDMAblock *pBlock;
    bool bResult;
    u8 bR = 0;
    u8 bG = 0;
    u8 bB = 0;
    u8 bA = 0;

    pCurrMenu = pFEVar->pCurrentMenu;
    if (pCurrMenu->numItems == 0) {
        return;
    }

    XChangeToPipeLine(&gSpritePipe);
    pBlock = DMAOpen(pCurrMenu->numItems * 20 + 64, 0);
    pBlock->fixups.maxEntries = 10;
    DMAFontSetFiltering(pBlock, BILINEAR_FILTERED);
    DMAFontSetTestMode(pBlock, 0x3000F);
    DMAFontSetClampMode(pBlock, 5);
    DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);

    for (item = 0; item < pCurrMenu->numItems; item++) {
        pI = pCurrMenu->ppItems[item];
        pIS = &pI->state[pI->currState];

        if (item == 0) {
            if (pI->state[pI->currState].vert[2].y > 200.0f && pI->state[pI->currState].vert[0].y < 2.0f) {
                pI->state[pI->currState].vert[2].y = 256.0f;
                pI->state[pI->currState].vert[3].y = 256.0f;
            }
        }

        if (item == 1) {
            DMAFontSetScissor(pBlock, 0, 0, 640, pFEVar->tweaks.verticalScale * 240.0f);
            if (pFEVar->bCheatMsgOnScreen) {
                break;
            }
        }

        if (pIS->rotAnim) {
            if (pI->pPrevState && pI->pPrevState->rotAnim) {
                pIS->rotAngle = pI->pPrevState->rotAngle;
            }
            pIS->rotAngle = fmodf(pIS->rotAngle + pIS->rotAnim / 60.0f, 360.0f);
            if (pI->pPrevState && pI->pPrevState->rotAnim) {
                pI->pPrevState->rotAngle = pIS->rotAngle;
            }
        }

        itemState = pI->state[pI->currState];
        bResult = false;
        if (pI->special) {
            bResult = FESpecialRenderNeeded(pI->special);
            if (bResult) {
                FERenderSpecialState(&itemState, pI, frac);
            }
        }
        if (!bResult && frac < 1.0f) {
            FrontEndInterpolateState(&itemState, pI->pPrevState, pIS, frac);
        }

        if (pI->pFontStr) {
            f32 height = pI->state[pI->currState].vert[2].y - pI->state[pI->currState].vert[0].y;

            FontSetBox(itemState.vert[0].x - 320.0f, itemState.vert[0].y - 128.0f, itemState.vert[1].x - 320.0f, itemState.vert[2].y - 128.0f);
            if (pI->yExtent > 100.0f && pI->yExtent > height) {
                if (pIS->a >= 50 && FEItemVisible(pIS)) {
                    if (pFEVar->frameCount == 1 || pFEVar->textYScroll > pI->yExtent || pFEVar->textYScroll == 123456.7f) {
                        pFEVar->textYScroll = -height;
                    }
                }
                FontStrUpdatePos(pI->pFontStr, itemState.vert[0].x - 320.0f, itemState.vert[0].y - pFEVar->textYScroll - 128.0f);
            } else {
                FontStrUpdatePos(pI->pFontStr, itemState.vert[0].x - 320.0f, itemState.vert[0].y - 128.0f + MIN(MAX(pI->fontNum - 1, 0), 2));
            }
            FontStrUpdateCol(pI->pFontStr, (itemState.a << 24) + (itemState.r << 16) + (itemState.g << 8) + itemState.b);
            pI->pFontStr->z = 128.0f;
        }

        if (itemState.a < 2) {
            continue;
        }

        if (itemState.rotAngle != 0.0f) {
            FERotatePoint(&itemState.vert[0].x, &itemState.vert[0].y, itemState.aboutX, itemState.aboutY, itemState.rotAngle);
            FERotatePoint(&itemState.vert[1].x, &itemState.vert[1].y, itemState.aboutX, itemState.aboutY, itemState.rotAngle);
            FERotatePoint(&itemState.vert[2].x, &itemState.vert[2].y, itemState.aboutX, itemState.aboutY, itemState.rotAngle);
            FERotatePoint(&itemState.vert[3].x, &itemState.vert[3].y, itemState.aboutX, itemState.aboutY, itemState.rotAngle);
        }

        if (pI->transText) {
            continue;
        }

        if (pIS->scrollX || pIS->scrollY) {
            bool bOffLeft = false;
            bool bOffRight = false;
            bool bOffTop = false;
            bool bOffBottom = false;
            f32 left = 999.0f;
            f32 right = -999.0f;
            f32 top = 999.0f;
            f32 bottom = -999.0f;

            for (i = 0; i < 4; i++) {
                bOffLeft |= pIS->vert[i].x < 0.0f;
                bOffRight |= pIS->vert[i].x > 640.0f;
                bOffTop |= pIS->vert[i].y < 0.0f;
                bOffBottom |= pIS->vert[i].y > 240.0f * 0.89f;
                if (pIS->vert[i].x < left) {
                    left = pIS->vert[i].x;
                }
                if (pIS->vert[i].x > right) {
                    right = pIS->vert[i].x;
                }
                if (pIS->vert[i].y < top) {
                    top = pIS->vert[i].y;
                }
                if (pIS->vert[i].y > bottom) {
                    bottom = pIS->vert[i].y;
                }
            }

            if (pIS->scrollX) {
                f32 delta = pIS->scrollX / 30.0f;

                if (!bDoneWrap) {
                    for (i = 0; i < 4; i++) {
                        pIS->vert[i].x -= delta;
                        itemState.vert[i].x -= delta;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollX) {
                                pI->pPrevState->vert[i].x -= delta;
                            }
                        }
                    }

                    if (bOffLeft && !bOffRight) {
                        pIS->vert[0].x += 640.0f;
                        pIS->vert[1].x += 640.0f;
                        pIS->vert[2].x += 640.0f;
                        pIS->vert[3].x += 640.0f;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollX) {
                                pI->pPrevState->vert[0].x += 640.0f;
                                pI->pPrevState->vert[1].x += 640.0f;
                                pI->pPrevState->vert[2].x += 640.0f;
                                pI->pPrevState->vert[3].x += 640.0f;
                            }
                        }
                        item--;
                        bDoneWrap = true;
                    } else if (!bOffLeft && bOffRight) {
                        pIS->vert[0].x -= 640.0f;
                        pIS->vert[1].x -= 640.0f;
                        pIS->vert[2].x -= 640.0f;
                        pIS->vert[3].x -= 640.0f;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollX) {
                                pI->pPrevState->vert[0].x -= 640.0f;
                                pI->pPrevState->vert[1].x -= 640.0f;
                                pI->pPrevState->vert[2].x -= 640.0f;
                                pI->pPrevState->vert[3].x -= 640.0f;
                            }
                        }
                        item--;
                        bDoneWrap = true;
                    } else {
                        bDoneWrap = false;
                    }
                } else {
                    bDoneWrap = false;
                }
            } else if (pIS->scrollY) {
                f32 delta = pIS->scrollY / 120.0f;

                if (!bDoneWrap) {
                    for (i = 0; i < 4; i++) {
                        pIS->vert[i].y += delta;
                        itemState.vert[i].y += delta;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollY) {
                                pI->pPrevState->vert[i].y += delta;
                            }
                        }
                    }

                    if (bOffTop && !bOffBottom) {
                        pIS->vert[0].y += 256.0f;
                        pIS->vert[1].y += 256.0f;
                        pIS->vert[2].y += 256.0f;
                        pIS->vert[3].y += 256.0f;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollY) {
                                pI->pPrevState->vert[0].y += 256.0f;
                                pI->pPrevState->vert[1].y += 256.0f;
                                pI->pPrevState->vert[2].y += 256.0f;
                                pI->pPrevState->vert[3].y += 256.0f;
                            }
                        }
                        item--;
                        bDoneWrap = true;
                    } else if (!bOffTop && bOffBottom) {
                        pIS->vert[0].y -= 256.0f;
                        pIS->vert[1].y -= 256.0f;
                        pIS->vert[2].y -= 256.0f;
                        pIS->vert[3].y -= 256.0f;
                        if (pI->pPrevState) {
                            if (pI->pPrevState->scrollY) {
                                pI->pPrevState->vert[0].y -= 256.0f;
                                pI->pPrevState->vert[1].y -= 256.0f;
                                pI->pPrevState->vert[2].y -= 256.0f;
                                pI->pPrevState->vert[3].y -= 256.0f;
                            }
                        }
                        if (pI->special != FE_SPECIAL_SCROLL_AND_TILE_VERTICAL) {
                            item--;
                            bDoneWrap = true;
                        }
                    }
                } else {
                    bDoneWrap = false;
                }
            }
        } else {
            if (FEItemVisible(&itemState)) {
                pI->bVisible = true;
            } else {
                pI->bVisible = false;
                continue;
            }
        }

        if (item == 0 && !bDoneWrap) {
            bR = itemState.r;
            bG = itemState.g;
            bB = itemState.b;
            bA = itemState.a;
        }

        {
            sVec2 verts[4];
            f32 shadowOffsetX = 0.0f;
            f32 shadowOffsetY = 0.0f;
            bool bMaskTopLine = false;

            if (itemState.height) {
                shadowOffsetX = fabsf(itemState.vert[1].x - itemState.vert[0].x) * itemState.height * 0.005f;
                shadowOffsetY = fabsf(itemState.vert[2].y - itemState.vert[0].y) * itemState.height * 0.005f;
                verts[0].x = itemState.vert[0].x - shadowOffsetX + itemState.height;
                verts[0].y = itemState.vert[0].y - shadowOffsetY + itemState.height * 0.5f;

                verts[1].x = itemState.vert[1].x + shadowOffsetX + itemState.height * 2.0f;
                verts[1].y = itemState.vert[1].y - shadowOffsetY + itemState.height * 0.5f;

                verts[2].x = itemState.vert[3].x - shadowOffsetX + itemState.height;
                verts[2].y = itemState.vert[3].y + shadowOffsetY + itemState.height;
                verts[3].x = itemState.vert[2].x + shadowOffsetX + itemState.height * 2.0f;
                verts[3].y = itemState.vert[2].y + shadowOffsetY + itemState.height;

                DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);
                DMAFontSetTexture(pBlock, pI->pSTX);
                DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                DMAFontSetColour(pBlock, 0.0f, 0.0f, 0.0f, floorf(itemState.a / 3.0f));
                DMAHUDSetSprite(pBlock, verts);
            }

            verts[0].x = itemState.vert[0].x - shadowOffsetX;
            verts[0].y = itemState.vert[0].y - shadowOffsetY;
            verts[1].x = itemState.vert[1].x + shadowOffsetX;
            verts[1].y = itemState.vert[1].y - shadowOffsetY;
            verts[2].x = itemState.vert[3].x - shadowOffsetX;
            verts[2].y = itemState.vert[3].y + shadowOffsetY;
            verts[3].x = itemState.vert[2].x + shadowOffsetX;
            verts[3].y = itemState.vert[2].y + shadowOffsetY;

            if (shadowOffsetY != 0.0f) {
                verts[0].y -= 0.5f;
            }

            if (pI->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[0] || pI->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[1]
                    || pI->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[2]) {
                if (itemState.a > 5 && item <= 7) {
                    bMaskTopLine = true;
                }
                DMAFontSetBlendMode(pBlock, 0, 1, 2, 1, itemState.a);
                DMAFontSetTestMode(pBlock, 0x30000);
            } else {
                DMAFontSetTestMode(pBlock, 0x3000F);
                DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);
            }

            {
                bool bDone = false;

                if (pI->pPrevItem) {
                    if (frac < 1.0f) {
                        if (pI->pPrevItem->pSTX != pI->pSTX) {
                            if (pI->pSTX->pTexture->numColours > 256) {
                                DMAFontSetBlendMode(pBlock, 0, 1, 2, 1, floorf(itemState.a * (1.0f - frac)));
                                DMAFontSetTestMode(pBlock, 0x30000);
                            }
                            DMAFontSetTexture(pBlock, pI->pPrevItem->pSTX);
                            DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                            DMAFontSetColour(pBlock, floorf(itemState.r), floorf(itemState.g), floorf(itemState.b),
                                    floorf(itemState.a * (1.0f - frac)));
                            DMAHUDSetSprite(pBlock, verts);

                            if (pI->pSTX->pTexture->numColours > 256) {
                                DMAFontSetBlendMode(pBlock, 0, 1, 2, 1, floorf(itemState.a * frac));
                                DMAFontSetTestMode(pBlock, 0x30000);
                            }
                            DMAFontSetTexture(pBlock, pI->pSTX);
                            DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                            DMAFontSetColour(pBlock, floorf(itemState.r), floorf(itemState.g), floorf(itemState.b), floorf(itemState.a * frac));
                            DMAHUDSetSprite(pBlock, verts);
                            bDone = true;

                            if (bMaskTopLine) {
                                verts[2].y = verts[0].y + 2.0f;
                                verts[3].y = verts[1].y + 2.0f;
                                DMAFontSetTestMode(pBlock, 0x3000F);
                                DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);
                                DMAFontSetTexture(pBlock, pFEVar->pCurrFrontEnd->ppMenus[0]->ppItems[0]->pSTX);
                                DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                                DMAFontSetColour(pBlock, bR, bG, bB, bA);
                                DMAHUDSetSprite(pBlock, verts);
                            }
                        }
                    }
                }

                if (!bDone) {
                    DMAFontSetTexture(pBlock, pI->pSTX);
                    DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                    DMAFontSetColour(pBlock, floorf(itemState.r), floorf(itemState.g), floorf(itemState.b), floorf(itemState.a));

                    if (pI->special == FE_SPECIAL_SCROLL_AND_TILE_VERTICAL) {
                        if (!bDoneWrap) {
                            FERenderVerticalTiledSprites(pBlock, verts);
                        }
                    }

                    if (bMaskTopLine) {
                        DMAHUDSetSprite(pBlock, verts);
                        verts[2].y = verts[0].y + 2.0f;
                        verts[3].y = verts[1].y + 2.0f;
                        DMAFontSetTestMode(pBlock, 0x3000F);
                        DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);
                        DMAFontSetTexture(pBlock, pFEVar->pCurrFrontEnd->ppMenus[0]->ppItems[0]->pSTX);
                        DMAFontSetPosition(pBlock, -320.0f, -128.0f, 128.0f);
                        DMAFontSetColour(pBlock, bR, bG, bB, bA);
                        DMAHUDSetSprite(pBlock, verts);
                    } else {
                        DMAHUDSetSprite(pBlock, verts);
                    }
                }
            }
        }
    }

    DMAClose(pBlock);
    DMASendBlock(pBlock);
}

/*
================
FESetCurrentOption

Marks the current option of a menu: its pieces get state 1, those of the other options state 0. Without bStateOnly they change over to it little by
little
================
*/
void FESetCurrentOption(sFEMenu *pMenu, bool bStateOnly)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 option;
    u32 state;
    u32 piece;
    u32 i;
    bool bSwitched = false;

    if (!pMenu->pOptions) {
        return;
    }

    if (!bStateOnly) {
        FEInitText();

        for (i = 0; i < pMenu->numItems; i++) {
            pMenu->ppItems[i]->pPrevState = NULL;
        }
    }

    for (option = 0; option < pMenu->pOptions->numOptions; option++) {
        if (option == pMenu->currOption) {
            state = 1;
        } else {
            state = 0;
        }

        for (piece = 0; piece < pMenu->pOptions->options[option].numPieces; piece++) {
            if (!bStateOnly) {
                pMenu->pOptions->options[option].pItem[piece]->pPrevState =
                        &pMenu->pOptions->options[option].pItem[piece]->state[pMenu->pOptions->options[option].pItem[piece]->currState];
                bSwitched = true;
            }

            pMenu->pOptions->options[option].pItem[piece]->currState = state;
        }
    }

    if (bSwitched) {
        pFEVar->switchTime = TimerGet(&pFEVar->timer);
        pFEVar->pPrevMenu = pFEVar->pCurrentMenu;
    }
}

/*
================
FESpecialUnHighlighted

Does nothing in this version. It is called when the pad leaves an option
================
*/
void FESpecialUnHighlighted(s8 option, eFESpecials overRide)
{
}

/*
================
FESpecialHighlighted

Does what belongs to a special option when the pad reaches it: tries the vibration out, stays on the track of the cup that comes next, or sets how
many people play. overRide stands for the option's own kind when it isn't FE_SPECIAL_NOTSPECIAL
================
*/
void FESpecialHighlighted(s8 option, eFESpecials overRide)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    eFESpecials special = FE_SPECIAL_NOTSPECIAL;
    u16 pieces;
    u16 i;
    bool bOverRide;

    if (overRide != FE_SPECIAL_NOTSPECIAL) {
        special = overRide;
        bOverRide = true;
    } else {
        bOverRide = false;
    }

    if (!bOverRide) {
        if (!pMenu->pOptions) {
            return;
        }
        if (pMenu->pOptions->numOptions <= 0) {
            return;
        }

        pieces = pMenu->pOptions->options[option].numPieces;
        for (i = 0; i < pieces; i++) {
            special = pMenu->pOptions->options[option].pItem[i]->special;
            if (special != FE_SPECIAL_NOTSPECIAL) {
                break;
            }
        }

        if (special == FE_SPECIAL_NOTSPECIAL) {
            return;
        }
    }

    switch (special) {
    case FE_SPECIAL_VIBRATION_OFF:
        if (pFEVar->bVibrationHighlighted) {
            PlayerPadSetVibrate(0, 0, pFEVar->activePad);
        }
        pFEVar->bVibrationHighlighted = true;
        break;
    case FE_SPECIAL_VIBRATION_ON:
        if (pFEVar->bVibrationHighlighted) {
            PlayerPadSetVibrate(40, 14, pFEVar->activePad);
        }
        pFEVar->bVibrationHighlighted = true;
        break;
    case FE_SPECIAL_CUPTRACKSELECT1:
    case FE_SPECIAL_CUPTRACKSELECT2:
    case FE_SPECIAL_CUPTRACKSELECT3:
    case FE_SPECIAL_CUPTRACKSELECT4:
        pMenu->currOption = gGameDataVar.currentCupTrack;
        FESetCurrentOption(pFEVar->pCurrentMenu, true);
        break;
    case FE_SPECIAL_LINKMODE_STD:
        gGameDataVar.linkMode = FE_LINKMODE_STD;
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            gGameVar.gameType = GAME_TYPE_STD;
        }
        break;
    case FE_SPECIAL_LINKMODE_COOP:
        gGameDataVar.linkMode = FE_LINKMODE_COOP;
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            gGameVar.gameType = GAME_TYPE_COOP;
        }
        break;
    case FE_SPECIAL_LINKMODE_VS_1:
        gGameDataVar.linkMode = FE_LINKMODE_VS_1;
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            gGameVar.gameType = GAME_TYPE_VERSUS;
        }
        break;
    case FE_SPECIAL_LINKMODE_VS_2:
        gGameDataVar.linkMode = FE_LINKMODE_VS_2;
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            gGameVar.gameType = GAME_TYPE_VERSUS;
        }
        break;
    }
}

/*
================
FEProcessAnActivatedSpecial

Does what the special item that has been chosen stands for. scanCode is the button, bOverRide keeps the settings of the debug menu as they are.
Returns false when the menu that the item leads to mustn't be opened
================
*/
bool FEProcessAnActivatedSpecial(eFESpecials special, sFEItem *pItem, s32 scanCode, bool bOverRide)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    bool bDoMenuLink = true;

    switch (special) {
    case FE_SPECIAL_ACTIVATE_LINK_PARENT:
        if (pFEVar->bGameOptionsActive) {
            pFEVar->bGameOptionsActive = false;
        }
        bDoMenuLink = false;
        FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
        FESwitchMenu(pFEVar->pParentMenu);
        break;
    case FE_SPECIAL_MC_MODE_GAMELOAD:
        FEMemCardSystemInit(LOADSAVE_MODE_GAME_LOAD);
        break;
    case FE_SPECIAL_MC_MODE_GAMESAVE:
        FEMemCardSystemInit(LOADSAVE_MODE_GAME_SAVE);
        break;
    case FE_SPECIAL_MC_MODE_CONFIGLOAD:
        FEMemCardSystemInit(LOADSAVE_MODE_CONFIG_LOAD);
        break;
    case FE_SPECIAL_MC_MODE_CONFIGSAVE:
        FEMemCardSystemInit(LOADSAVE_MODE_CONFIG_SAVE);
        FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_MC_MODE_VS1_LOAD:
        gLoadSaveVar.loadSaveInfo.playerNum = 0;
        FEMemCardSystemInit(LOADSAVE_MODE_GAME_VERSUS_LOAD);
        break;
    case FE_SPECIAL_MC_MODE_VS2_LOAD:
        gLoadSaveVar.loadSaveInfo.playerNum = 1;
        FEMemCardSystemInit(LOADSAVE_MODE_GAME_VERSUS_LOAD);
        break;
    case FE_SPECIAL_SHOP_BUY:
        pFEVar->shop.bBuyMode = true;
        break;
    case FE_SPECIAL_SHOP_SELL:
        pFEVar->shop.bBuyMode = false;
        break;
    case FE_SPECIAL_OPTION_DATA_LOADSAVE:
        FEMemCardSystemInit(LOADSAVE_MODE_CONFIG_SAVE);
        FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
        bDoMenuLink = false;
        break;
    case FE_SPECIAL_GENERAL_OPTIONS_DONE:
        gGameDataVar.language = pFEVar->languageTemp;
        gGameDataVar.maxBikes = pFEVar->maxBikesTemp;
        gGameDataVar.defaultCameraMode = pFEVar->defCameraTemp;
        LanguageFrontEndSet(gGameDataVar.language);
        break;
    case FE_SPECIAL_AUDIO_OPTIONS_DONE:
        gGameDataVar.audio.volumeBGM = gXGMusicVar.userVol = pFEVar->VolumeMusic;
        gGameDataVar.audio.volumeSFX = gXGSfxVar.userVol = pFEVar->VolumeSFX;
        gGameDataVar.audio.musicChannels = pFEVar->musicChannels;
        if (pFEVar->musicChannels < 3) {
            SfxSetMode(1);
        } else {
            SfxSetMode(2);
        }
        break;
    case FE_SPECIAL_MC_MSG_CONFIRM:
        gLoadSaveVar.loadSaveInfo.yesNo = YES;
        gLoadSaveVar.loadSaveInfo.input |= LOADSAVE_INPUT_ACCEPT;
        bDoMenuLink = false;
        break;
    case FE_SPECIAL_MC_MSG_CANCEL:
        gLoadSaveVar.loadSaveInfo.yesNo = NO;
        gLoadSaveVar.loadSaveInfo.input |= LOADSAVE_INPUT_ACCEPT;
        bDoMenuLink = false;
        break;
    case FE_SPECIAL_CUPTRACKSELECT1:
    case FE_SPECIAL_CUPTRACKSELECT2:
    case FE_SPECIAL_CUPTRACKSELECT3:
    case FE_SPECIAL_CUPTRACKSELECT4: {
        s32 trackIdx;

        gGameDataVar.currentCupTrack = special - FE_SPECIAL_CUPTRACKSELECT1;
        trackIdx = gGameDataVar.currentCup * 3 + gGameDataVar.currentCupTrack;
        gGameVar.level = gCupLevelList[trackIdx];
        gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
        break;
    }
    case FE_SPECIAL_SET_VIEW_COCKPIT:
        gGameDataVar.defaultCameraMode = CAMERA_MODE_CHASE_COCKPIT;
        break;
    case FE_SPECIAL_SET_VIEW_FAR:
        gGameDataVar.defaultCameraMode = CAMERA_MODE_CHASE_FAR;
        break;
    case FE_SPECIAL_CONTROLLER_1:
        pFEVar->activePad = INPUT_PAD_1;
        EB_Print("Controller 1 has control.\n");
        break;
    case FE_SPECIAL_CONTROLLER_2:
        pFEVar->activePad = INPUT_PAD_2;
        EB_Print("Controller 2 has control.\n");
        break;
    case FE_SPECIAL_VIBRATION_OFF:
        gGameDataVar.players[pFEVar->activePad].bVibration = false;
        PlayerPadSetVibrate(0, 0, pFEVar->activePad);
        EB_Print("VIBRATION (OFF) for Player %d.\n", pFEVar->activePad);
        break;
    case FE_SPECIAL_VIBRATION_ON:
        gGameDataVar.players[pFEVar->activePad].bVibration = true;
        PlayerPadSetVibrate(40, 14, pFEVar->activePad);
        EB_Print("VIBRATION (ON) for Player %d.\n", pFEVar->activePad);
        break;
    case FE_SPECIAL_D_TRACK:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.level < 10) {
            gGameVar.level++;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.level > 1) {
            gGameVar.level--;
        }
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[150], "Track %2d", gGameVar.level);
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_BIKEMODEL:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.bikeModel < 15) {
            gGameVar.bikeModel++;
            gGameDataVar.players[0].engineNumber = gGameDataVar.players[1].engineNumber = gGameVar.bikeModel;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.bikeModel > 0) {
            gGameVar.bikeModel--;
            gGameDataVar.players[0].engineNumber = gGameDataVar.players[1].engineNumber = gGameVar.bikeModel;
        }
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[159], "Bike Model %2d", gGameVar.bikeModel);
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_PLAYERS:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.numPlayers < 2) {
            gGameVar.numPlayers++;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.numPlayers > 0) {
            gGameVar.numPlayers--;
        }
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[154], "Players %2d", gGameVar.numPlayers);
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_BIKES:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.numBikes < 12) {
            gGameVar.numBikes++;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.numBikes > (gGameVar.numPlayers > 1 ? gGameVar.numPlayers : 1)) {
            gGameVar.numBikes--;
        }
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[158], "Bikes %2d", gGameVar.numBikes);
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_WEAPONAI:
        if (scanCode == INPUT_KEY_CROSS) {
            gGameVar.bWeaponAI = !gGameVar.bWeaponAI;
        }
        if (scanCode == INPUT_KEY_SQUARE) {
            gGameVar.bWeaponAI = !gGameVar.bWeaponAI;
        }
        // BUG: the two texts are the wrong way round; FE_SPECIAL_D_SETDEF has them right
        if (gGameVar.bWeaponAI) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[253], "Weapon AI - OFF");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[253], "Weapon AI - ON");
        }
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_TRIGGERMASKS:
        if (scanCode == INPUT_KEY_CROSS) {
            pFEVar->bTriggerMasks = !pFEVar->bTriggerMasks;
        }
        if (scanCode == INPUT_KEY_SQUARE) {
            pFEVar->bTriggerMasks = !pFEVar->bTriggerMasks;
        }
        if (pFEVar->bTriggerMasks) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[295], "Trigger Masks - ON");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[295], "Trigger Masks - OFF");
        }
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_REPLAY1LAP:
        if (scanCode == INPUT_KEY_CROSS) {
            pFEVar->bReplayAfterOneLap = !pFEVar->bReplayAfterOneLap;
        }
        if (scanCode == INPUT_KEY_SQUARE) {
            pFEVar->bReplayAfterOneLap = !pFEVar->bReplayAfterOneLap;
        }
        if (pFEVar->bReplayAfterOneLap) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[296], "Replay after 1 Lap - ON");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[296], "Replay after 1 Lap - OFF");
        }
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_RACETYPE:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.raceType < RACE_TYPE_DEATHMATCH) {
            gGameVar.raceType++;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.raceType > RACE_TYPE_PRACTICE_RACE) {
            gGameVar.raceType--;
        }
        switch (gGameVar.raceType) {
        case RACE_TYPE_DEATHMATCH:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Deathmatch");
            break;
        case RACE_TYPE_CHAMPIONSHIP:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Championship");
            break;
        case RACE_TYPE_TIME_TRIAL:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Time Trial");
            break;
        case RACE_TYPE_PRACTICE_RACE:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Practice");
            break;
        default:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Unknown");
            break;
        }
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_GAMETYPE:
        if (scanCode == INPUT_KEY_CROSS && gGameVar.gameType <= GAME_TYPE_VERSUS) {
            gGameVar.gameType++;
        }
        if (scanCode == INPUT_KEY_SQUARE && gGameVar.gameType > GAME_TYPE_STD) {
            gGameVar.gameType--;
        }
        switch (gGameVar.gameType) {
        case GAME_TYPE_COOP:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Co-operative");
            break;
        case GAME_TYPE_STD:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Standard");
            break;
        case GAME_TYPE_VERSUS:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Versus");
            break;
        default:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Unknown");
            break;
        }
        FEUnloadText(0);
        FECreateText(pFEVar->pCurrentMenu);
        break;
    case FE_SPECIAL_D_PAUSE:
        pFEVar->toDoNEW = FE_TODO_PAUSE;
        break;
    case FE_SPECIAL_D_SETDEF:
        if (!bOverRide) {
            gGameVar.level = 3;
            gGameVar.numPlayers = 1;
            gGameVar.raceType = RACE_TYPE_PRACTICE_RACE;
            gGameVar.numBikes = 4;
            gGameVar.bikeModel = 7;
            gGameVar.bWeaponAI = true;
            pFEVar->bTriggerMasks = false;
            gGameVar.gameType = GAME_TYPE_STD;
            gGameDataVar.players[0].engineNumber = gGameDataVar.players[1].engineNumber = 7;
            pFEVar->bReplayAfterOneLap = false;
        }
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[150], "Track %2d", gGameVar.level);
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[154], "Players %2d", gGameVar.numPlayers);
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[158], "Bikes %2d", gGameVar.numBikes);
        sprintf((char *) gLanguageVar.pLanguage->ppStringTable[159], "Bike Model %2d", gGameVar.bikeModel);
        if (gGameVar.bWeaponAI) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[253], "Weapon AI - ON");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[253], "Weapon AI - OFF");
        }
        if (pFEVar->bTriggerMasks) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[295], "Trigger Masks - ON");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[295], "Trigger Masks - OFF");
        }
        if (pFEVar->bReplayAfterOneLap) {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[296], "Replay after 1 Lap - ON");
        } else {
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[296], "Replay after 1 Lap - OFF");
        }
        switch (gGameVar.gameType) {
        case GAME_TYPE_COOP:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Co-operative");
            break;
        case GAME_TYPE_STD:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Standard");
            break;
        case GAME_TYPE_VERSUS:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Versus");
            break;
        default:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[461], "Game Type: Unknown");
            break;
        }
        switch (gGameVar.raceType) {
        case RACE_TYPE_DEATHMATCH:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Deathmatch");
            break;
        case RACE_TYPE_CHAMPIONSHIP:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Championship");
            break;
        case RACE_TYPE_TIME_TRIAL:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Time Trial");
            break;
        case RACE_TYPE_PRACTICE_RACE:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Practice");
            break;
        default:
            sprintf((char *) gLanguageVar.pLanguage->ppStringTable[156], "Race Type: Unknown");
            break;
        }
        if (!bOverRide) {
            FEUnloadText(0);
            FECreateText(pFEVar->pCurrentMenu);
        }
        break;
    case FE_SPECIAL_D_STARTFE:
        pFEVar->toDoNEW = FE_TODO_FRONTEND;
        break;
    case FE_SPECIAL_D_STARTGAME:
        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
        pFEVar->toDoNEW = FE_TODO_GAME;
        break;
    case FE_SPECIAL_PAUSE_RESTART:
        pFEVar->toDoNEW = FE_TODO_RESTART_GAME;
        break;
    case FE_SPECIAL_PAUSE_QUIT:
        pFEVar->toDoNEW = FE_TODO_DEBUGFRONT;
        break;
    case FE_SPECIAL_GAME_OVER_CONTINUE:
        break;
    }

    return bDoMenuLink;
}

/*
================
FESpecialActivated

Does what the current option stands for when it is chosen, or what overRide stands for when it isn't FE_SPECIAL_NOTSPECIAL. Returns false when the
menu that the option leads to mustn't be opened
================
*/
bool FESpecialActivated(s32 scanCode, eFESpecials overRide)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    eFESpecials special = FE_SPECIAL_NOTSPECIAL;
    sFEItem *pItem;
    u16 option;
    u16 pieces;
    u16 i;
    bool bOverRide;
    bool bDoMenuLink = true;

    if (overRide != FE_SPECIAL_NOTSPECIAL) {
        special = overRide;
        bOverRide = true;
    } else {
        bOverRide = false;
    }

    if (overRide != FE_SPECIAL_NOTSPECIAL) {
        bDoMenuLink = FEProcessAnActivatedSpecial(special, NULL, scanCode, bOverRide);
        return bDoMenuLink;
    }

    if (!bOverRide) {
        if (!pMenu->pOptions || pMenu->pOptions->numOptions <= 0) {
            return true;
        }

        option = pMenu->currOption;
        pieces = pMenu->pOptions->options[option].numPieces;

        for (i = 0; i < pieces; i++) {
            pItem = pMenu->pOptions->options[option].pItem[i];
            special = pItem->special;
            if (special != FE_SPECIAL_NOTSPECIAL) {
                bDoMenuLink = FEProcessAnActivatedSpecial(special, pItem, scanCode, bOverRide);
            }
        }

        if (special == FE_SPECIAL_NOTSPECIAL) {
            return bDoMenuLink;
        }
    }

    return bDoMenuLink;
}

/*
================
FERemoveItemTasks

Forgets the functions that the items of the last menu had
================
*/
void FERemoveItemTasks(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    pFEVar->numTasks = 0;
    memset(pFEVar->itemTasks, 0, sizeof(pFEVar->itemTasks));
}

/*
================
FEAddItemTask

Lets a function be called for an item in every frame as long as the menu is open. There is room for 32
================
*/
void FEAddItemTask(void *pFnTask, sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 task = pFEVar->numTasks;

    pFEVar->itemTasks[task].pFnTask = pFnTask;
    pFEVar->itemTasks[task].pItem = pItem;
    task++;
    pFEVar->numTasks = task;
}

/*
================
FEProcessTasks

Calls the functions of the menu's items
================
*/
void FEProcessTasks(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 task;
    sFEItem *pItem; // our name

    for (task = 0; task < pFEVar->numTasks; task++) {
        pItem = pFEVar->itemTasks[task].pItem;
        pFEVar->itemTasks[task].pFnTask(pItem);
    }
}

/*
================
FETaskScreenAdjust

Lets the pad move the picture on the screen. Cross keeps the new place, triangle goes back to the old one, and circle puts the picture into the
middle
================
*/
void FETaskScreenAdjust(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    static s32 delay = 0;

    if (delay < 0x7FFFFFFF) {
        delay++;
    }

    if (delay >= 3) {
        if (InputHeld(pFEVar->activePad, INPUT_KEY_LEFT)) {
            delay = 0;
            if (pFEVar->screenAdjustX > -38) {
                pFEVar->screenAdjustX -= 2;
            }
            XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        } else if (InputHeld(pFEVar->activePad, INPUT_KEY_RIGHT)) {
            delay = 0;
            if (pFEVar->screenAdjustX < 38) {
                pFEVar->screenAdjustX += 2;
            }
            XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        } else if (InputHeld(pFEVar->activePad, INPUT_KEY_UP)) {
            delay = 0;
            if (pFEVar->screenAdjustY > -40) {
                pFEVar->screenAdjustY -= 2;
            }
            XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        } else if (InputHeld(pFEVar->activePad, INPUT_KEY_DOWN)) {
            delay = 0;
            if (pFEVar->screenAdjustY < 40) {
                pFEVar->screenAdjustY += 2;
            }
            XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        }
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        gGameDataVar.screenOffsetX = pFEVar->screenAdjustX;
        gGameDataVar.screenOffsetY = pFEVar->screenAdjustY;
        FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
        pFEVar->screenAdjustX = gGameDataVar.screenOffsetX;
        pFEVar->screenAdjustY = gGameDataVar.screenOffsetY;
        XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_CIRCLE)) {
        pFEVar->screenAdjustX = 0;
        pFEVar->screenAdjustY = 0;
        XVideoAdjust(pFEVar->screenAdjustX, pFEVar->screenAdjustY);
        FEProcessButtonSFX(INPUT_KEY_CIRCLE, pFEVar->pCurrentMenu);
    }
}

/*
================
FESetGameControlsFromGameDataVar

Gives the actions of a race the buttons that a player (1 or 2) has chosen in the menu
================
*/
void FESetGameControlsFromGameDataVar(u8 player)
{
    s32 i;
    u8 unUsed[2];
    u8 myScanCodes[10][2] = {
        { INPUT_KEY_CROSS, 0 },
        { INPUT_KEY_SQUARE, 0 },
        { INPUT_KEY_CIRCLE, 0 },
        { INPUT_KEY_TRIANGLE, 0 },
        { INPUT_KEY_L1, 0 },
        { INPUT_KEY_L2, 0 },
        { INPUT_KEY_L3, 0 },
        { INPUT_KEY_R1, 0 },
        { INPUT_KEY_R2, 0 },
        { INPUT_KEY_R3, 0 }
    };

    for (i = 0; i < 10; i++) {
        s32 j;

        for (j = 0; j < 8; j++) {
            if (gGameDataVar.players[player - 1].controllerConfig[j] == myScanCodes[i][0]) {
                myScanCodes[i][1] = 1;
            }
        }
    }

    // BUG: this tests the button instead of the mark behind it, and the counter begins again in every round: unUsed keeps what the stack held
    for (i = 0; i < 10; i++) {
        s32 numUnused = 0; // our name

        if (myScanCodes[i][0] == 0) {
            unUsed[numUnused] = myScanCodes[i][0];
            numUnused++;
        }
    }

    if (player == 1) {
        gPlayer1Controls[4].key = gGameDataVar.players[0].controllerConfig[3];
        gPlayer1Controls[5].key = gGameDataVar.players[0].controllerConfig[0];
        gPlayer1Controls[6].key = gGameDataVar.players[0].controllerConfig[1];
        gPlayer1Controls[7].key = gGameDataVar.players[0].controllerConfig[2];
        gPlayer1Controls[8].key = gGameDataVar.players[0].controllerConfig[4];
        gPlayer1Controls[9].key = gGameDataVar.players[0].controllerConfig[5];
        gPlayer1Controls[11].key = gGameDataVar.players[0].controllerConfig[6];
        gPlayer1Controls[12].key = gGameDataVar.players[0].controllerConfig[7];

        gPlayer1Controls[10].key = unUsed[0];
        gPlayer1Controls[13].key = unUsed[1];
    } else if (player == 2) {
        gPlayer2Controls[4].key = gGameDataVar.players[1].controllerConfig[3];
        gPlayer2Controls[5].key = gGameDataVar.players[1].controllerConfig[0];
        gPlayer2Controls[6].key = gGameDataVar.players[1].controllerConfig[1];
        gPlayer2Controls[7].key = gGameDataVar.players[1].controllerConfig[2];
        gPlayer2Controls[8].key = gGameDataVar.players[1].controllerConfig[4];
        gPlayer2Controls[9].key = gGameDataVar.players[1].controllerConfig[5];
        gPlayer2Controls[11].key = gGameDataVar.players[1].controllerConfig[6];
        gPlayer2Controls[12].key = gGameDataVar.players[1].controllerConfig[7];

        gPlayer2Controls[10].key = unUsed[0];
        gPlayer2Controls[13].key = unUsed[1];
    }
}

/*
================
FESetButtonConfig

Gives an action another button; the action that had it gets the old one in exchange. Returns false if one of the actions before this one uses the
button
================
*/
bool FESetButtonConfig(sFEControllerConfig *pConfig, s8 key, u8 scancode)
{
    s8 findKey;

    for (findKey = 0; findKey < key; findKey++) {
        if (pConfig->config[findKey] == scancode) {
            return false;
        }
    }

    for (findKey = 0; findKey < 8; findKey++) {
        if (pConfig->config[findKey] == scancode) {
            pConfig->config[findKey] = pConfig->config[key];
            pConfig->config[key] = scancode;
            break;
        }
    }

    if (findKey == 8) {
        pConfig->config[key] = scancode;
    }

    return true;
}

/*
================
FETaskButtonConfig

Lets the active player give the eight controls new buttons, one after the other: takes the next button, and puts the icon of each button beside the
control it belongs to. When all have been chosen the player keeps them, begins again, or goes back to the usual ones
================
*/
void FETaskButtonConfig(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEControllerConfig *pConfig;
    s32 i;
    sFEItemState *pIS;

    if (pFEVar->activePad == INPUT_PAD_1) {
        pConfig = &pFEVar->buttonConfig.play1Config;
    } else {
        pConfig = &pFEVar->buttonConfig.play2Config;
    }

    if (TimerGet(&pFEVar->timer) - pFEVar->buttonConfig.timeLastHit > 200) {
        if (pFEVar->buttonConfig.bAwaitNextKey) {
            if (InputHit(pFEVar->activePad, INPUT_KEY_CIRCLE)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_CIRCLE)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_CROSS)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_L1)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_L1)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_L2)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_L2)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_R1)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_R1)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_R2)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_R2)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_L3)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_L3)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_R3)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_R3)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_SQUARE)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_SQUARE)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            } else if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
                if (FESetButtonConfig(pConfig, pFEVar->buttonConfig.currentControl, INPUT_KEY_TRIANGLE)) {
                    pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
                    pFEVar->buttonConfig.currentControl++;
                    FEPlaySfx(1);
                } else {
                    FEPlaySfx(2);
                }
            }

            // that was the last control
            if (pFEVar->buttonConfig.currentControl >= 8) {
                s32 itemTop;

                pFEVar->buttonConfig.bAwaitNextKey = false;
                for (itemTop = 0; itemTop < pFEVar->OnTopMenu.numItems; itemTop++) {
                    pFEVar->OnTopMenu.ppItems[itemTop]->state[pFEVar->OnTopMenu.ppItems[itemTop]->currState].a = 128;
                }
                pFEVar->pCurrentMenu->currOption = 0;
                FESetCurrentOption(pFEVar->pCurrentMenu, true);
            }
        } else if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            pFEVar->buttonConfig.timeLastHit = TimerGet(&pFEVar->timer);
            if (pFEVar->pCurrentMenu->currOption == 1) {
                s32 itemTop;

                pFEVar->buttonConfig.bAwaitNextKey = true;
                pFEVar->buttonConfig.currentControl = 0;
                for (itemTop = 0; itemTop < pFEVar->OnTopMenu.numItems; itemTop++) {
                    pFEVar->OnTopMenu.ppItems[itemTop]->state[pFEVar->OnTopMenu.ppItems[itemTop]->currState].a = 20;
                }
                return;
            }

            if (pFEVar->pCurrentMenu->currOption == 0) {
                f32 frac = (f32) (TimerGet(&pFEVar->timer) - pFEVar->switchTime) / pFEVar->pCurrFrontEnd->wipeTimeMS;

                if (frac >= 1.0f) {
                    if (pFEVar->activePad == INPUT_PAD_1) {
                        memcpy(gGameDataVar.players[0].controllerConfig, &pFEVar->buttonConfig.play1Config, sizeof(sFEControllerConfig));
                        FESetGameControlsFromGameDataVar(1);
                    } else {
                        memcpy(gGameDataVar.players[1].controllerConfig, &pFEVar->buttonConfig.play2Config, sizeof(sFEControllerConfig));
                        FESetGameControlsFromGameDataVar(2);
                    }
                    FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
                }
            }
        } else if (InputHit(pFEVar->activePad, INPUT_KEY_CIRCLE)) {
            if (pFEVar->activePad == INPUT_PAD_1) {
                FEControllerButtonDefaults(&pFEVar->buttonConfig.play1Config);
            } else {
                FEControllerButtonDefaults(&pFEVar->buttonConfig.play2Config);
            }
            FEPlaySfx(14);
        }
    }

    for (i = 0; i < 8; i++) {
        pFEVar->buttonConfig.legendItems.pItems[i]->currState = 0;
    }

    if (pFEVar->buttonConfig.bAwaitNextKey) {
        s32 x;
        s32 y;
        eInputPad pad;

        for (pad = INPUT_PAD_1; pad <= INPUT_PAD_2; pad++) {
            InputResetAllHit(pad);
        }

        x = pFEVar->buttonConfig.iconItems.pItems[0]->state[0].vert[0].x + 40.0f - 320.0f;
        y = pFEVar->buttonConfig.legendItems.pItems[pFEVar->buttonConfig.currentControl]->state[0].vert[0].y + 2.0f - 128.0f;
        pFEVar->buttonConfig.legendItems.pItems[pFEVar->buttonConfig.currentControl]->currState = 1;

        FESetFont(1);
        FontSetJustify(FONT_JUSTIFY_NONE);
        FontSetColour(0x80808080);
        FontPrint(x, y, LanguageGetText(474));
    }

    for (i = 0; i < 10; i++) {
        if (pFEVar->buttonConfig.iconItems.pItems[i]) {
            pIS = &pFEVar->buttonConfig.iconItems.pItems[i]->state[pFEVar->buttonConfig.iconItems.pItems[i]->currState];
            pIS->a = 0;
        }
    }

    for (i = 0; i < 8; i++) {
        switch (pConfig->config[i]) {
        case INPUT_KEY_CROSS:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[0]->state[pFEVar->buttonConfig.iconItems.pItems[0]->currState];
            break;
        case INPUT_KEY_SQUARE:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[1]->state[pFEVar->buttonConfig.iconItems.pItems[1]->currState];
            break;
        case INPUT_KEY_CIRCLE:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[2]->state[pFEVar->buttonConfig.iconItems.pItems[2]->currState];
            break;
        case INPUT_KEY_TRIANGLE:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[3]->state[pFEVar->buttonConfig.iconItems.pItems[3]->currState];
            break;
        case INPUT_KEY_L1:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[4]->state[pFEVar->buttonConfig.iconItems.pItems[4]->currState];
            break;
        case INPUT_KEY_L2:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[5]->state[pFEVar->buttonConfig.iconItems.pItems[5]->currState];
            break;
        case INPUT_KEY_R1:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[6]->state[pFEVar->buttonConfig.iconItems.pItems[6]->currState];
            break;
        case INPUT_KEY_R2:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[7]->state[pFEVar->buttonConfig.iconItems.pItems[7]->currState];
            break;
        case INPUT_KEY_L3:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[8]->state[pFEVar->buttonConfig.iconItems.pItems[8]->currState];
            break;
        case INPUT_KEY_R3:
            pIS = &pFEVar->buttonConfig.iconItems.pItems[9]->state[pFEVar->buttonConfig.iconItems.pItems[9]->currState];
            break;
        default:
            // BUG: the lines below write through it
            pIS = NULL;
            break;
        }

        FEMoveSpriteY(pIS, pFEVar->buttonConfig.legendItems.pItems[i]->state[0].vert[0].y);
        if (!pFEVar->buttonConfig.bAwaitNextKey || i < pFEVar->buttonConfig.currentControl) {
            pIS->a = 128;
        } else {
            pIS->a = 30;
        }
    }
}

/*
================
FETaskNameDisplay

Writes the name into an item that is being asked for, or that has been given: a player's, or the one of a saved game
================
*/
void FETaskNameDisplay(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sVec2 *pPosTL;
    sVec2 *pPosBR;
    s32 x;
    s32 y;
    char displayName[32];

    if (pFEVar->bInputPlayerName1) {
        strcpy(displayName, gGameDataVar.players[0].name);
    } else if (pFEVar->bInputPlayerName2) {
        strcpy(displayName, gGameDataVar.players[1].name);
    } else if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MSGBOX_CONFIRMLOAD)) {
        strcpy(displayName, pFEVar->memCardInfo.confirmLoadInfo.name);
    } else {
        strcpy(displayName, pFEVar->memCardInfo.filename);
    }

    pPosTL = &pItem->state[pItem->currState].vert[0];
    pPosBR = &pItem->state[pItem->currState].vert[2];

    x = pPosTL->x;
    y = pPosTL->y;
    x -= 320;
    y -= 128;

    FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);
    FESetEnglishFont(pItem->fontNum);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FontSetBox(pPosTL->x - 320.0f, pPosTL->y - 128.0f, pPosBR->x - 320.0f, pPosBR->y - 128.0f);
    FontPrint(x, y, (u8 *) displayName);
}

/*
================
FETaskNameDisplayP1

Writes the first player's name into an item
================
*/
void FETaskNameDisplayP1(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sVec2 *pPosTL;
    sVec2 *pPosBR;
    char displayName[32];
    s32 x;
    s32 y;

    strcpy(displayName, gGameDataVar.players[0].name);

    pPosTL = &pItem->state[pItem->currState].vert[0];
    pPosBR = &pItem->state[pItem->currState].vert[2];

    y = (pPosBR->y + pPosTL->y) * 0.5f;
    x = pPosTL->x;
    x -= 320;
    y -= 128;

    FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);
    FESetEnglishFont(pItem->fontNum);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FontSetBox(pPosTL->x - 320.0f, pPosTL->y - 128.0f, pPosBR->x - 320.0f, pPosBR->y - 128.0f);
    FontPrint(x, y, (u8 *) displayName);
}

/*
================
FETaskNameDisplayP2

Writes the second player's name into an item
================
*/
void FETaskNameDisplayP2(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sVec2 *pPosTL;
    sVec2 *pPosBR;
    char displayName[32];
    s32 x;
    s32 y;

    strcpy(displayName, gGameDataVar.players[1].name);

    pPosTL = &pItem->state[pItem->currState].vert[0];
    pPosBR = &pItem->state[pItem->currState].vert[2];

    y = (pPosBR->y + pPosTL->y) * 0.5f;
    x = pPosTL->x;
    x -= 320;
    y -= 128;

    FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);
    FESetEnglishFont(pItem->fontNum);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FontSetBox(pPosTL->x - 320.0f, pPosTL->y - 128.0f, pPosBR->x - 320.0f, pPosBR->y - 128.0f);
    FontPrint(x, y, (u8 *) displayName);
}

/*
================
FEMoveSpriteX

Moves an item so that its left edge is at posX. It keeps its width
================
*/
void FEMoveSpriteX(sFEItemState *pIS, f32 posX)
{
    sVec2 *pVert = pIS->vert;
    f32 width = pVert[1].x - pVert[0].x;

    pVert[0].x = posX;
    pVert[1].x = posX + width;
    pVert[2].x = posX + width;
    pVert[3].x = posX;
}

/*
================
FEMoveSpriteY

Moves an item so that its upper edge is at posY. It keeps its height
================
*/
void FEMoveSpriteY(sFEItemState *pIS, f32 posY)
{
    sVec2 *pVert = pIS->vert;
    f32 height = pVert[2].y - pVert[0].y;

    pVert[0].y = posY;
    pVert[1].y = posY;
    pVert[2].y = posY + height;
    pVert[3].y = posY + height;
}

/*
================
FEFreeShop

Removes the films of the shop, with bAndTeamMovies those of the riders and the teams, too. With bBlockUntilFree it waits for the files that are
still being read
================
*/
void FEFreeShop(bool bAndTeamMovies, bool bBlockUntilFree)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;
    s32 i;

    for (i = 0; i < 30; i++) {
        if ((pShop->shopMovies[i].fileStatusAllFrames & FM_READ_DONE) || (pShop->shopMovies[i].fileStatusFirstFrame & FM_READ_DONE)) {
            if (bBlockUntilFree) {
                while (!FEUnloadMovie(&pShop->shopMovies[i])) {
                    FMProcessQueue();
                }
            } else {
                FEUnloadMovie(&pShop->shopMovies[i]);
            }
        }
    }

    for (i = 0; i < 2; i++) {
        if ((pShop->stopperMovies[i].fileStatusAllFrames & FM_READ_DONE) || (pShop->stopperMovies[i].fileStatusFirstFrame & FM_READ_DONE)) {
            if (bBlockUntilFree) {
                while (!FEUnloadMovie(&pShop->stopperMovies[i])) {
                    FMProcessQueue();
                }
            } else {
                FEUnloadMovie(&pShop->stopperMovies[i]);
            }
        }
    }

    if (bAndTeamMovies) {
        for (i = 0; i < 12; i++) {
            if ((pFEVar->movies[i].fileStatusFirstFrame & FM_READ_DONE) || (pFEVar->movies[i].fileStatusAllFrames & FM_READ_DONE)) {
                if (bBlockUntilFree) {
                    while (!FEUnloadMovie(&pFEVar->movies[i])) {
                        FMProcessQueue();
                    }
                } else {
                    FEUnloadMovie(&pFEVar->movies[i]);
                }
            }
        }

        for (i = 0; i < 6; i++) {
            if ((pFEVar->coopMovies[i].fileStatusFirstFrame & FM_READ_DONE) || (pFEVar->coopMovies[i].fileStatusAllFrames & FM_READ_DONE)) {
                if (bBlockUntilFree) {
                    while (!FEUnloadMovie(&pFEVar->coopMovies[i])) {
                        FMProcessQueue();
                    }
                } else {
                    FEUnloadMovie(&pFEVar->coopMovies[i]);
                }
            }
        }
    }
}

/*
================
FEShopInit

Fills the shop's list with what the player can buy or can sell: the upgrades first, then the weapons, then the other items, with a stopper on both
sides. An empty list gets one line that says so
================
*/
void FEShopInit(bool bBuy)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;
    sWeaponData *pWeapons = pFEVar->pCurrFrontEnd->pWeaponInfo->pWeapons;
    sEquipmentData *pEquipment = pFEVar->pCurrFrontEnd->pWeaponInfo->pEquipment;
    s32 numItems = pFEVar->pCurrFrontEnd->pWeaponInfo->NumItems;
    s32 numWeapons = pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons;
    s32 i;

    pShop->bActive = true;
    pShop->bLeft = false;
    pShop->bRight = false;
    pShop->currentItem = 0;
    pShop->currentItemF = 0.0f;
    pShop->scrollSpeed = 0.0006f;
    pShop->numItems = 0;

    pShop->items[pShop->numItems].bNeedInMem = false;
    pShop->items[pShop->numItems].pName = "Left stopper should never be current";
    pShop->items[pShop->numItems].pDescription = "Left Stopper should never be current";
    pShop->items[pShop->numItems].bAvail = false;
    pShop->items[pShop->numItems].pMovie = &pShop->stopperMovies[0];
    pShop->items[pShop->numItems].value = 0;
    pShop->items[pShop->numItems].shopItem = 0;
    pShop->items[pShop->numItems].level = 0;
    pShop->numItems++;

    for (i = 0; i < numItems; i++) {
        if (i + numWeapons >= 11 && i + numWeapons < 26) {
            if (bBuy && gGameDataVar.players[pFEVar->activePad].shopUnlocked[i + numWeapons]) {
                if (gGameDataVar.players[pFEVar->activePad].items[i] == 0) {
                    pShop->items[pShop->numItems].bNeedInMem = false;
                    if (i < 18) {
                        pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 338];
                        pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 367];
                    } else if (i == 18) {
                        pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[498];
                        pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[499];
                    }
                    pShop->items[pShop->numItems].bAvail = true;
                    pShop->items[pShop->numItems].value = pEquipment[i].Cost;
                    pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i + numWeapons];
                    pShop->items[pShop->numItems].shopItem = i + numWeapons;
                    pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].items[i];
                    pShop->numItems++;
                }
            } else if (!bBuy && gGameDataVar.players[pFEVar->activePad].items[i] != 0 && i >= 15) {
                pShop->items[pShop->numItems].bNeedInMem = false;
                if (i < 18) {
                    pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 338];
                    pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 367];
                } else if (i == 18) {
                    pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[498];
                    pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[499];
                }
                pShop->items[pShop->numItems].bAvail = true;
                pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i + numWeapons];
                pShop->items[pShop->numItems].value = pEquipment[i].ReSellPrice;
                pShop->items[pShop->numItems].shopItem = i + numWeapons - 1;
                pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].items[i];
                pShop->numItems++;
            }
        }
    }

    for (i = 0; i < numWeapons; i++) {
        if (bBuy && gGameDataVar.players[pFEVar->activePad].shopUnlocked[i]) {
            if (gGameDataVar.players[pFEVar->activePad].weapons[i] == 0) {
                pShop->items[pShop->numItems].bNeedInMem = false;
                pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + 338];
                pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + 367];
                pShop->items[pShop->numItems].bAvail = true;
                pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i];
                pShop->items[pShop->numItems].value = pWeapons[i].Cost;
                pShop->items[pShop->numItems].shopItem = i;
                pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].weapons[i];
                pShop->numItems++;
            }
        } else if (!bBuy && gGameDataVar.players[pFEVar->activePad].weapons[i] != 0) {
            pShop->items[pShop->numItems].bNeedInMem = false;
            pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + 338];
            pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + 367];
            pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i];
            // the first weapon can't be sold
            if (i == 0) {
                pShop->items[pShop->numItems].value = 0;
                pShop->items[pShop->numItems].bAvail = false;
            } else {
                pShop->items[pShop->numItems].bAvail = true;
                pShop->items[pShop->numItems].value = pWeapons[i].ReSellPrice;
            }
            pShop->items[pShop->numItems].shopItem = i;
            pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].weapons[i];
            pShop->numItems++;
        }
    }

    for (i = 0; i < numItems; i++) {
        if (i + numWeapons < 11 || i + numWeapons >= 26) {
            if (bBuy && gGameDataVar.players[pFEVar->activePad].shopUnlocked[i + numWeapons]) {
                if (gGameDataVar.players[pFEVar->activePad].items[i] == 0) {
                    pShop->items[pShop->numItems].bNeedInMem = false;
                    if (i < 18) {
                        pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 338];
                        pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 367];
                    } else if (i == 18) {
                        pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[498];
                        pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[499];
                    }
                    pShop->items[pShop->numItems].bAvail = true;
                    pShop->items[pShop->numItems].value = pEquipment[i].Cost;
                    pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i + numWeapons];
                    pShop->items[pShop->numItems].shopItem = i + numWeapons;
                    pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].items[i];
                    pShop->numItems++;
                }
            } else if (!bBuy && gGameDataVar.players[pFEVar->activePad].items[i] != 0 && i >= 15) {
                pShop->items[pShop->numItems].bNeedInMem = false;
                if (i < 18) {
                    pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 338];
                    pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[i + numWeapons + 367];
                } else if (i == 18) {
                    pShop->items[pShop->numItems].pName = (char *) gLanguageVar.pLanguage->ppStringTable[498];
                    pShop->items[pShop->numItems].pDescription = (char *) gLanguageVar.pLanguage->ppStringTable[499];
                }
                pShop->items[pShop->numItems].bAvail = true;
                pShop->items[pShop->numItems].pMovie = &pShop->shopMovies[i + numWeapons];
                pShop->items[pShop->numItems].value = pEquipment[i].ReSellPrice;
                pShop->items[pShop->numItems].shopItem = i + numWeapons;
                if (i + numWeapons >= 11 && i + numWeapons < 26) {
                    pShop->items[pShop->numItems].shopItem = i + numWeapons - 1;
                }
                pShop->items[pShop->numItems].level = gGameDataVar.players[pFEVar->activePad].items[i];
                pShop->numItems++;
            }
        }
    }

    if (pShop->numItems < 2) {
        pShop->items[pShop->numItems].bNeedInMem = false;
        pShop->items[pShop->numItems].pName = (char *) LanguageGetText(504);
        pShop->items[pShop->numItems].pDescription = (char *) LanguageGetText(504);
        pShop->items[pShop->numItems].bAvail = false;
        pShop->items[pShop->numItems].pMovie = NULL;
        pShop->items[pShop->numItems].value = 0;
        pShop->items[pShop->numItems].shopItem = 0;
        pShop->items[pShop->numItems].level = 0;
        pShop->numItems++;
    }

    pShop->items[pShop->numItems].bNeedInMem = false;
    pShop->items[pShop->numItems].pName = "Right stopper should never be current";
    pShop->items[pShop->numItems].pDescription = "Right Stopper should never be current";
    pShop->items[pShop->numItems].bAvail = false;
    pShop->items[pShop->numItems].pMovie = &pShop->stopperMovies[1];
    pShop->items[pShop->numItems].value = 0;
    pShop->items[pShop->numItems].shopItem = 0;
    pShop->items[pShop->numItems].level = 0;
    pShop->numItems++;
}

/*
================
FEShopItemAvailable

Returns true if the active player can buy the current item of the shop, or can sell it. The first weapon can't be sold
================
*/
bool FEShopItemAvailable(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;
    u8 shopItem = pShop->items[pShop->currentItem + 1].shopItem;
    bool bAvail = false;
    s32 playerWithBank;

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        playerWithBank = pFEVar->activePad;
    } else {
        playerWithBank = 0;
    }

    if (pShop->bBuyMode) {
        if (shopItem < pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons) {
            if (gGameDataVar.players[pFEVar->activePad].weapons[shopItem] == 0) {
                if (gGameDataVar.players[playerWithBank].bankBalance >= pShop->items[pShop->currentItem + 1].value) {
                    bAvail = true;
                }
            }
        } else {
            shopItem -= pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons;
            if (gGameDataVar.players[pFEVar->activePad].items[shopItem] == 0) {
                if (gGameDataVar.players[playerWithBank].bankBalance >= pShop->items[pShop->currentItem + 1].value) {
                    bAvail = true;
                }
            }
        }
    } else {
        if (shopItem < pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons) {
            if (gGameDataVar.players[pFEVar->activePad].weapons[shopItem] != 0) {
                if (shopItem != 0) {
                    bAvail = true;
                }
            }
        } else {
            shopItem -= pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons;
            if (gGameDataVar.players[pFEVar->activePad].items[shopItem] != 0) {
                bAvail = true;
            }
        }
    }

    return bAvail;
}

/*
================
FETaskShop

Works on the shop in every frame: loads the films of the items near the current one and removes the others, scrolls to the next item when the pad is
held to a side, and buys or sells the item when the button is pressed. Item 0 stands left of the first one that can be chosen
================
*/
void FETaskShop(sFEItem *pItem)
{
    static bool bShift = false;
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;
    s32 i;
    f32 scrollFrac;
    sFEMovie *pMovie;
    sFEItemState *ppIS[3];
    bool bShiftAlpha = false;
    s32 playerWithBank;

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        playerWithBank = pFEVar->activePad;
    } else {
        playerWithBank = 0;
    }

    for (i = 0; i < 3; i++) {
        ppIS[i] = &pShop->ppItem[i]->state[pShop->ppItem[i]->currState];
    }

    scrollFrac = fmodf(pShop->currentItemF, 1.0f);

    for (i = 0; i < 32; i++) {
        pShop->items[i].bNeedInMem = false;
    }
    pShop->items[MAX(pShop->currentItem - 3, 0)].bNeedInMem = true;
    pShop->items[MAX(pShop->currentItem - 2, 0)].bNeedInMem = true;
    pShop->items[MAX(pShop->currentItem - 1, 0)].bNeedInMem = true;
    pShop->items[MAX(0, pShop->currentItem)].bNeedInMem = true;
    pShop->items[pShop->currentItem + 1].bNeedInMem = true;
    pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 2)].bNeedInMem = true;
    pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 3)].bNeedInMem = true;
    pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 4)].bNeedInMem = true;
    pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 5)].bNeedInMem = true;

    for (i = 0; i < pShop->numItems; i++) {
        pMovie = pShop->items[i].pMovie;
        if (pMovie) {
            if (pShop->items[i].bNeedInMem) {
                if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
                    if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
                        printf("MemAlloc failed! Shop could not allocate memory for movie!\n");
                        return;
                    }

                    pMovie->IPUData[0x20801] = 'E';
                    pMovie->IPUData[0x20802] = 'C';
                    pMovie->IPUData[0x20803] = 'B';

                    FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
                }
            } else {
                FEUnloadMovie(pMovie);
            }
        }
    }

    if (!gFMVar.concurReadQueue.ticksBusy) {
        if (pShop->items[pShop->currentItem + 1].pMovie) {
            for (i = 0; i < 3; i++) {
                if (!pShop->bLeft && !pShop->bRight && (pShop->items[MAX(pShop->currentItem - 2, 0)].pMovie->fileStatusFirstFrame & FM_READ_DONE)
                        && (pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 4)].pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
                    s32 shopItem = pShop->currentItem + (i + 1) % 3;

                    pMovie = pShop->items[shopItem].pMovie;
                    if (i < 1 || shopItem == 0 || shopItem == pShop->numItems - 1) {
                        if (gFMVar.concurReadQueue.queueLen == 0 && (pMovie->fileStatusFirstFrame & FM_READ_DONE)
                                && pMovie->fileStatusAllFrames == 0) {
                            FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, pMovie->fileSize, &pMovie->fileStatusAllFrames);
                        }
                    }
                }
            }
        }
    }

    for (i = 0; i < pShop->numItems; i++) {
        if (i - pShop->currentItem > 2 || i < pShop->currentItem) {
            pMovie = pShop->items[i].pMovie;
            if (pMovie) {
                if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
                    if (pMovie->playStatus != FE_MOV_INACTIVE) {
                        if (MpegFreeMovie(pMovie->movieNum)) {
                            pMovie->playStatus = FE_MOV_INACTIVE;
                        }
                    }
                }
            }
        }
    }

    for (i = 0; i < 3; i++) {
        pMovie = pShop->items[i + pShop->currentItem].pMovie;
        if (pMovie) {
            if (pMovie->playStatus == FE_MOV_INACTIVE) {
                if (FEItemVisible(&pShop->ppItem[i]->state[pShop->ppItem[i]->currState])) {
                    if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
                        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[(i + pShop->currentItem) % 3];
                        pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
                        MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
                        MpegNextFrame(pMovie->movieNum);
                        pMovie->playStatus = FE_MOV_FIRSTFRAME;
                    }
                }
            } else if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
                if (pMovie->fileStatusAllFrames & FM_READ_STARTED) {
                    if (pMovie->IPUData[0x20801] != 'E' && pMovie->IPUData[0x20802] != 'C' && pMovie->IPUData[0x20803] != 'B') {
                        MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);
                        pMovie->playStatus = FE_MOV_PLAYING;
                    }
                }
            }

            if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
                MpegMovieToVram(pMovie->movieNum);
            }
        }
    }

    if (pShop->bLeft) {
        if (!FEItemVisible(ppIS[2])) {
            pShop->currentItem = pShop->currentItemF - 0.5f;
            bShift = true;
            bShiftAlpha = true;
        }
    } else if (pShop->bRight) {
        if (!FEItemVisible(ppIS[0])) {
            pShop->currentItem = pShop->currentItemF + 0.8f;
            bShift = true;
            bShiftAlpha = true;
        }
    }

    for (i = 0; i < 3; i++) {
        pShop->ppItem[i]->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[(i + pShop->currentItem) % 3];
        if (pShop->ppItem[i]->pPrevItem) {
            pShop->ppItem[i]->pPrevItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[(i + pShop->currentItem) % 3];
        }
    }

    if (pFEVar->confirmBox != FE_CONFIRM_ON_SCREEN) {
        if (InputHeld(pFEVar->activePad, INPUT_KEY_LEFT) && !pShop->bRight && pShop->currentItem > 0
                && (pShop->items[MAX(pShop->currentItem - 1, 0)].pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
            if (!pShop->bSFXPlaying) {
                FEPlaySfx(5);
                pShop->bSFXPlaying = true;
            }
            pShop->items[pShop->currentItem + 1].bAvail = true;
            pShop->bLeft = true;
            pShop->currentItemF = MAX(pShop->currentItemF - 0.00001f, 0.0f);
        } else if (InputHeld(pFEVar->activePad, INPUT_KEY_RIGHT) && !pShop->bLeft && pShop->currentItem < pShop->numItems - 3
                && (pShop->items[MIN(pShop->numItems - 1, pShop->currentItem + 3)].pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
            if (!pShop->bSFXPlaying) {
                FEPlaySfx(5);
                pShop->bSFXPlaying = true;
            }
            pShop->items[pShop->currentItem + 1].bAvail = true;
            pShop->currentItemF += 0.00001f;
            pShop->bRight = true;
        }
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT) && pShop->currentItem == 0) {
        FEPlaySfx(2);
    }
    if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT) && pShop->currentItem >= pShop->numItems - 3) {
        FEPlaySfx(2);
    }

    scrollFrac = fmodf(pShop->currentItemF, 1.0f);
    pShop->scrollSpeed = 0.04f - fabsf(scrollFrac - 0.5f) * 0.0394f;

    if (scrollFrac != 0.0f) {
        if (pShop->bLeft) {
            pShop->currentItemF -=
                    pShop->scrollSpeed < fmodf(fabsf(pShop->currentItemF), 1.0f) ? pShop->scrollSpeed : fmodf(fabsf(pShop->currentItemF), 1.0f);
        } else if (pShop->bRight) {
            pShop->currentItemF += pShop->scrollSpeed < 1.0f - fmodf(fabsf(pShop->currentItemF), 1.0f)
                    ? pShop->scrollSpeed : 1.0f - fmodf(fabsf(pShop->currentItemF), 1.0f);
        }
    } else {
        pShop->scrollSpeed = 0.0006f;
        pShop->bLeft = pShop->bRight = false;
        pShop->bSFXPlaying = false;
    }

    scrollFrac = fmodf(pShop->currentItemF, 1.0f);
    if (scrollFrac != 0.0f) {
        f32 deltaX;

        if (pShop->bRight) {
            deltaX = scrollFrac * 320.0f;
            deltaX = -deltaX;
        } else {
            deltaX = (1.0f - scrollFrac) * 320.0f;
        }

        if (bShift) {
            if (pShop->bRight) {
                if (bShiftAlpha) {
                    ppIS[0]->a = ppIS[1]->a;
                    ppIS[1]->a = ppIS[2]->a;
                }
                deltaX += 320.0f;
            } else if (pShop->bLeft) {
                if (bShiftAlpha) {
                    ppIS[2]->a = ppIS[1]->a;
                    ppIS[1]->a = ppIS[0]->a;
                }
                deltaX -= 320.0f;
            }
        }

        for (i = 0; i < 3; i++) {
            FEMoveSpriteX(ppIS[i], pShop->initPosX[i] + deltaX);
        }
    } else {
        bShift = false;
        pShop->bSFXPlaying = false;
    }

    if (pShop->bLeft || pShop->bRight) {
        InputResetAllHit(pFEVar->activePad);
        pShop->bItemAvailable = false;
    } else {
        pShop->bItemAvailable = FEShopItemAvailable();

        if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            u8 shopItem = pShop->items[pShop->currentItem + 1].shopItem;

            if (pShop->bBuyMode) {
                if (shopItem < pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons) {
                    if (gGameDataVar.players[pFEVar->activePad].weapons[shopItem] == 0) {
                        if (gGameDataVar.players[playerWithBank].bankBalance < pShop->items[pShop->currentItem + 1].value) {
                            pShop->items[pShop->currentItem + 1].bAvail = false;
                            FEPlaySfx(2);
                        } else {
                            gGameDataVar.players[pFEVar->activePad].weapons[shopItem]++;
                            gGameDataVar.players[playerWithBank].bankBalance -= pShop->items[pShop->currentItem + 1].value;
                            FEPlaySfx(8);
                            pShop->items[pShop->currentItem + 1].bAvail = false;
                            pShop->items[pShop->currentItem + 1].level = 255;
                        }
                    }
                } else {
                    shopItem -= pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons;
                    if (gGameDataVar.players[pFEVar->activePad].items[shopItem] == 0) {
                        if (gGameDataVar.players[playerWithBank].bankBalance < pShop->items[pShop->currentItem + 1].value) {
                            pShop->items[pShop->currentItem + 1].bAvail = false;
                            FEPlaySfx(2);
                        } else {
                            gGameDataVar.players[pFEVar->activePad].items[shopItem]++;
                            gGameDataVar.players[playerWithBank].bankBalance -= pShop->items[pShop->currentItem + 1].value;
                            FEPlaySfx(8);
                            pShop->items[pShop->currentItem + 1].bAvail = false;
                            pShop->items[pShop->currentItem + 1].level = 255;
                        }
                    } else {
                        FEPlaySfx(2);
                    }
                }
            } else {
                if (shopItem < pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons) {
                    if (gGameDataVar.players[pFEVar->activePad].weapons[shopItem] != 0 && shopItem != 0) {
                        gGameDataVar.players[pFEVar->activePad].weapons[shopItem]--;
                        gGameDataVar.players[playerWithBank].bankBalance += pShop->items[pShop->currentItem + 1].value;
                        FEPlaySfx(8);
                        pShop->items[pShop->currentItem + 1].bAvail = false;
                    } else {
                        FEPlaySfx(2);
                    }
                } else {
                    shopItem -= pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons;
                    if (gGameDataVar.players[pFEVar->activePad].items[shopItem] != 0) {
                        gGameDataVar.players[pFEVar->activePad].items[shopItem]--;
                        gGameDataVar.players[playerWithBank].bankBalance += pShop->items[pShop->currentItem + 1].value;
                        FEPlaySfx(8);
                        pShop->items[pShop->currentItem + 1].bAvail = false;
                    }
                }
            }
        }
    }
}

/*
================
FETaskNameInput

Lets a player spell a name, or the name of a saved game, with a row of characters that scrolls to both sides. The one in the middle is the largest
and is added to the name with the button; the last one of the row, drawn as OK, ends the input
================
*/
void FETaskNameInput(sFEItem *pItem)
{
    static f32 currentCharF = -1.0f;
    static f32 scrollSpeed = 0.06f;
    static bool bLeft = false;
    static bool bRight = false;
    static bool bSFXPlaying = false;
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 x;
    s32 y;
    s32 chWidth;
    s32 zoomAtX;
    sVec2 *pPosTL;
    sVec2 *pPosBR;
    s32 currentChar;
    char alphabet[11];
    char *pName;
    s32 nameLen;
    bool bLowercase;
    f32 scale;
    s32 charLimit;
    s32 i; // our name

    charLimit = 15;
    chWidth = 90;

    pName = gGameDataVar.players[pFEVar->activePad].name;
    if (!pFEVar->bInputPlayerName1 && !pFEVar->bInputPlayerName2) {
        pName = pFEVar->memCardInfo.filename;
        charLimit = 6;
    }

    if (pFEVar->nameInput.currentChar == -1) {
        currentCharF = 37.0f;
    }

    nameLen = strlen(pName);
    pPosTL = &pItem->state[pItem->currState].vert[0];
    pPosBR = &pItem->state[pItem->currState].vert[2];

    // a word begins with a capital
    if (pName[nameLen - 1] == ' ' || nameLen == 0) {
        strcpy(pFEVar->nameInput.alphabet, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_*ABCDEFGHIJKLMNOPQRSTUV...");
        bLowercase = false;
    } else {
        strcpy(pFEVar->nameInput.alphabet, "abcdefghijklmnopqrstuvwxyz0123456789_*abcdefghijklmnopqrstuv...");
        bLowercase = true;
    }

    if (currentCharF < 0.0f) {
        currentCharF = pFEVar->nameInput.currentChar;
    }

    if (InputHeld(pFEVar->activePad, INPUT_KEY_LEFT) && !bRight) {
        f32 moveX;

        if (!bSFXPlaying) {
            FEPlaySfx(0);
            bSFXPlaying = true;
        }

        moveX = MIN(fmodf(fabsf(currentCharF), 1.0f), scrollSpeed);
        if (moveX == 0.0f) {
            currentCharF -= scrollSpeed;
        } else {
            currentCharF -= moveX;
        }

        if (fmodf(currentCharF, 1.0f) == 0.0f) {
            bSFXPlaying = false;
        }

        if (scrollSpeed < 0.15f) {
            scrollSpeed += 0.0005f;
        }
        bLeft = true;
    } else if (InputHeld(pFEVar->activePad, INPUT_KEY_RIGHT) && !bLeft) {
        f32 moveX;

        if (!bSFXPlaying) {
            FEPlaySfx(0);
            bSFXPlaying = true;
        }

        moveX = MIN(1.0f - fmodf(fabsf(currentCharF), 1.0f), scrollSpeed);
        if (moveX == 0.0f) {
            currentCharF += scrollSpeed;
        } else {
            currentCharF += moveX;
        }

        if (fmodf(currentCharF, 1.0f) == 0.0f) {
            bSFXPlaying = false;
        }

        if (scrollSpeed < 0.15f) {
            scrollSpeed += 0.0005f;
        }
        bRight = true;
    } else {
        // released between two characters: go on to the next one
        if (fmodf(currentCharF, 1.0f) != 0.0f) {
            if (bLeft) {
                currentCharF -= MIN(fmodf(fabsf(currentCharF), 1.0f), scrollSpeed);
            } else if (bRight) {
                currentCharF += MIN(1.0f - fmodf(fabsf(currentCharF), 1.0f), scrollSpeed);
            }
        } else {
            bSFXPlaying = false;
            scrollSpeed = 0.06f;
            bLeft = bRight = false;
        }
    }

    if (currentCharF < 0.0f) {
        currentCharF += 38.0f;
    } else if (currentCharF >= 38.0f) {
        currentCharF -= 38.0f;
    }

    pFEVar->nameInput.currentChar = currentCharF;
    if (pFEVar->nameInput.currentChar != 37) {
        gLoadSaveVar.loadSaveInfo.yesNo = NO;
    } else {
        gLoadSaveVar.loadSaveInfo.yesNo = YES;
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        char ch = pFEVar->nameInput.currentChar;

        if (bLeft) {
            ch = floorf(currentCharF);
        }
        if (bRight) {
            ch = ceilf(currentCharF);
        }

        if (ch >= 38) {
            return;
        }

        if (ch != 37) {
            if (nameLen >= charLimit) {
                FEPlaySfx(2);
                return;
            }

            // the first character replaces the name of the rider
            if (strcasecmp(pName,
                    gpRiderNames[gGameDataVar.players[pFEVar->activePad].rider + gGameDataVar.players[pFEVar->activePad].team * 2]) == 0) {
                pName[0] = '\0';
                nameLen = 0;
                bLowercase = false;
            }
        }

        if (ch >= 36) {
            if (ch == 36) {
                ch = ' ';
            } else if (ch == 37) {
                FEProcessButtonSFX(INPUT_KEY_SQUARE, pFEVar->pCurrentMenu);
                if (charLimit < 10) {
                    gLoadSaveVar.loadSaveInfo.input = LOADSAVE_INPUT_ACCEPT;
                    gLoadSaveVar.loadSaveInfo.yesNo = YES;
                }
                return;
            }
        } else if (ch >= 26 && ch < 36) {
            ch = ch - 26 + '0';
            bLowercase = false;
        } else if (bLowercase) {
            ch += 'a';
        } else {
            ch += 'A';
        }

        FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
        pName[nameLen] = ch;
        nameLen++;
        pName[nameLen] = '\0';
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_CIRCLE)) {
        if (nameLen > 0) {
            pName[nameLen - 1] = '\0';
            FEPlaySfx(14);
        } else {
            FEPlaySfx(2);
        }
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_START)) {
        FEPlaySfx(1);
        if (charLimit < 10) {
            gLoadSaveVar.loadSaveInfo.input = LOADSAVE_INPUT_ACCEPT;
            gLoadSaveVar.loadSaveInfo.yesNo = YES;
        } else {
            FEProcessButton(pFEVar->activePad, INPUT_KEY_CROSS);
        }
    }

    // left and right have been used here
    InputHit(INPUT_PAD_1, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_1, INPUT_KEY_RIGHT);
    InputHit(INPUT_PAD_2, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_2, INPUT_KEY_RIGHT);

    x = (pPosTL->x + pPosBR->x) * 0.5f;
    y = (pPosTL->y + pPosBR->y) * 0.5f;
    x -= 320;
    y -= 128;

    zoomAtX = x;
    x -= chWidth * 4;
    currentChar = pFEVar->nameInput.currentChar - 4;
    if (currentChar < 0) {
        currentChar += 38;
    }
    strncpy(alphabet, &pFEVar->nameInput.alphabet[currentChar], sizeof(alphabet) - 1);
    alphabet[sizeof(alphabet) - 1] = '\0';

    FontSetScissor(false);
    FESetEnglishFont(3);
    FontSetJustify(FONT_JUSTIFY_NON_PROP);
    FontSetNonPropWidth(chWidth);

    for (i = 0; i < sizeof(alphabet) - 1; i++) {
        s32 drawX;
        f32 distance;
        f32 maxScale;

        if (bLowercase) {
            maxScale = 1.0f;
        } else {
            maxScale = 0.85f;
        }

        scale = 1.0f;
        drawX = x - chWidth * fmodf(currentCharF, 1.0f) + i * chWidth;
        distance = fabsf((f32) zoomAtX - (f32) drawX);
        scale += MAX(chWidth - distance, 0.0f) / chWidth * maxScale;
        FontSetColour(((u32) ((MAX(scale, 1.6f) - 1.0f) * 128.0f) << 24) | 0x808080);
        if (alphabet[i] == '*') {
            FontSetColour(0x8040DEFF);
            FontPrintChar(drawX - scale * 9.0f, y, scale * 0.5f, 'O');
            FontPrintChar(drawX + scale * 9.0f, y, scale * 0.5f, 'K');
        } else {
            FontPrintChar(drawX, y, scale, alphabet[i]);
        }
    }
}

/*
================
FETaskVolumeSFX

Changes the volume of the sounds with left and right while its option is chosen, plays a sound to try it out, and shows the volume in percent
================
*/
void FETaskVolumeSFX(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    bool bActive = false;
    s32 i;
    s32 pieces;
    s32 playSfx = 0;

    pieces = pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].numPieces;
    for (i = 0; i < pieces; i++) {
        if (pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].pItem[i]->special == FE_SPECIAL_CONTROL_SFX) {
            bActive = true;
            playSfx = 1;
            break;
        }
    }

    if (!bActive) {
        return;
    }

    InputHit(INPUT_PAD_1, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_1, INPUT_KEY_RIGHT);
    InputHit(INPUT_PAD_2, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_2, INPUT_KEY_RIGHT);

    if (InputHeld(pFEVar->activePad, INPUT_KEY_LEFT)) {
        pFEVar->VolumeSFX -= 4;
        pFEVar->VolumeSFX = MAX(pFEVar->VolumeSFX, 0);
        SfxSetVolume(pFEVar->VolumeSFX);
    }

    if (InputHeld(pFEVar->activePad, INPUT_KEY_RIGHT)) {
        pFEVar->VolumeSFX += 4;
        pFEVar->VolumeSFX = MIN(pFEVar->VolumeSFX, 255);
        SfxSetVolume(pFEVar->VolumeSFX);
    }

    if (playSfx) {
        SfxSetCallBack(FESfxAudioCallBack);
        if (pFEVar->VolumeSFXPlay) {
            SfxPlay(gXGSfxVar.vags[64], 190, 15, 15, 286, 0x1800, 0);
            pFEVar->VolumeSFXPlay = 0;
        }
    }

    FontSetColour(0x80808080);
    if (pFEVar->VolumeSFX == 0) {
        FEFontPrintItemNoColour(&pItem->state[0], 1, FONT_JUSTIFY_CENTRE_BOTH, 0, (char *) LanguageGetText(292));
    } else {
        char stringBuf[8];

        sprintf(stringBuf, "%d", (s32) (pFEVar->VolumeSFX / 2.55f));
        FEFontPrintItemNoColour(&pItem->state[0], 1, FONT_JUSTIFY_CENTRE_BOTH, 0, stringBuf);
    }
}

/*
================
FESfxAudioCallBack

Called when a sound that tries out the volume has ended: the next one may be played
================
*/
static void FESfxAudioCallBack(s16 wPlayId)
{
    gFrontEndVar.VolumeSFXPlay = 1;
}

/*
================
FETaskOptionDolby

Switches between two and four channels while their option is chosen, and plays a test then. The first option of the menu keeps the settings for
volume and channels
================
*/
void FETaskOptionDolby(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    bool bActive = false;
    s32 i;
    s32 pieces;

    pieces = pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].numPieces;
    for (i = 0; i < pieces; i++) {
        if (pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].pItem[i]->special == FE_SPECIAL_OPTION_DOLBY) {
            bActive = true;
            break;
        }
    }

    if (pFEVar->pCurrentMenu->currOption == 0) {
        if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            gGameDataVar.audio.volumeBGM = gXGMusicVar.userVol = pFEVar->VolumeMusic;
            gGameDataVar.audio.volumeSFX = gXGSfxVar.userVol = pFEVar->VolumeSFX;
            gGameDataVar.audio.musicChannels = pFEVar->musicChannels;
            XGMusicSetVol(pFEVar->VolumeMusic);
            SfxSetVolume(pFEVar->VolumeSFX);
            if (pFEVar->musicChannels < 3) {
                SfxSetMode(1);
            } else {
                SfxSetMode(2);
            }

            FEProcessButton(pFEVar->activePad, INPUT_KEY_CROSS);
        }
    }

    if (bActive) {
        if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
            pFEVar->musicChannels = 4;
            if (!pFEVar->dolbyToPlay) {
                pFEVar->dolbyToPlay = 30;
            }
            if (pFEVar->musicChannels < 3) {
                SfxSetMode(1);
            } else {
                SfxSetMode(2);
            }
        }

        if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
            pFEVar->musicChannels = 2;
            if (!pFEVar->dolbyToPlay) {
                pFEVar->dolbyToPlay = 13;
            }
        }
    }
}

/*
================
FEPlayDolbyEffects

Plays the test of the channels: one sound after the other, while dolbyToPlay counts down
================
*/
void FEPlayDolbyEffects(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s16 wSampleId;
    u8 bFBPan;

    if (pFEVar->musicChannels >= 3) {
        bFBPan = 30;
    } else {
        bFBPan = 15;
    }

    if (pFEVar->dolbyToPlay > 0) {
        wSampleId = pFEVar->pCurrFrontEnd->pSounds[9] >> 2;

        switch (pFEVar->dolbyToPlay) {
        case 30:
            SfxPlay(wSampleId, 255, 0, 0, 256, 0x1000, 0);
            break;
        case 23:
            SfxPlay(wSampleId, 255, 30, 0, 256, 0x1000, 0);
            break;
        case 13:
            SfxPlay(wSampleId, 255, 0, bFBPan, 256, 0x1000, 0);
            break;
        case 1:
            SfxPlay(wSampleId, 255, 30, bFBPan, 256, 0x1000, 0);
            break;
        }

        pFEVar->dolbyToPlay--;
    }
}

/*
================
FETaskPauseResume

Goes back to the game when the player presses the button in the pause menu
================
*/
void FETaskPauseResume(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        SfxPlay(gXGSfxVar.vags[63], 255, 15, 15, 256, 0x31000, 0);
        pFEVar->toDoNEW = FE_TODO_GAME;
    }
}

/*
================
FETaskPressStart

Waits for start or cross on the first screen. After 30 seconds without any button a demo race begins on a random track
================
*/
void FETaskPressStart(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (InputTestAnyKeyHeld(INPUT_PAD_1) || InputTestAnyKeyHeld(INPUT_PAD_2)) {
        pFEVar->demoTimer = TimerGet(&pFEVar->timer);
    } else if (TimerGet(&pFEVar->timer) > pFEVar->demoTimer + 30000) {
        gGameVar.numPlayers = 0;
        gGameVar.gameMode = GAME_MODE_DEMO_ACTIVE;
        gGameVar.gameType = GAME_TYPE_STD;
        gGameVar.raceType = RACE_TYPE_PRACTICE_RACE;
        gGameVar.level = (rand() % 10) + 1;
        gGameVar.numBikes = 12;
        gGameDataVar.players[0].engineNumber = (rand() % 4) + 6;
        pFEVar->toDoNEW = FE_TODO_GAME;
        pFEVar->nextEntry = FE_ENTRY_PRESS_START;
    }

    if (InputHit(INPUT_PAD_1, INPUT_KEY_CROSS) || InputHit(INPUT_PAD_1, INPUT_KEY_START)) {
        if (gXGMusicVar.cdState != 1) {
            XGMusicPlay(11);
        }
        FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
        FEProcessButton(INPUT_PAD_1, INPUT_KEY_START);
    }
}

/*
================
FEPositionRequired

Works out the lowest place in the next race of the cup with which the player can still earn enough money to qualify: 1 to 12, or 0 when no race is
left
================
*/
u8 FEPositionRequired(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sPrizesAndPrices *pPrices;
    u8 racesLeft;
    u8 position = 0;
    s32 cashRequired;
    s32 cashEarned;
    u32 previousEarnings;
    s8 i;

    racesLeft = 3 - gGameDataVar.currentCupTrack;
    if (gGameDataVar.currentCup == 3) {
        racesLeft = 1 - gGameDataVar.currentCupTrack;
    }

    previousEarnings = gGameDataVar.players[0].prevCupCareerEarnings;
    pPrices = pFEVar->pCurrFrontEnd->pRacePrices;

    if (gGameVar.gameType == GAME_TYPE_STD) {
        cashRequired = pPrices->earningRequired[gGameDataVar.currentSpeedClass][gGameDataVar.currentCup];
    } else {
        cashRequired = pPrices->coopEarningRequired[gGameDataVar.currentSpeedClass][gGameDataVar.currentCup];
    }

    cashRequired += previousEarnings;
    cashEarned = gGameDataVar.players[0].careerEarnings;

    if (cashEarned >= cashRequired) {
        position = 12;
    } else {
        for (i = 2; i > 3 - racesLeft; i--) {
            cashEarned += pPrices->cupRacePrizes[gGameDataVar.currentSpeedClass][0];
            if (gGameVar.gameType == GAME_TYPE_COOP) {
                cashEarned += pPrices->cupRacePrizes[gGameDataVar.currentSpeedClass][1];
            }
        }

        cashRequired -= cashEarned;
        if (racesLeft) {
            for (i = 11; i >= 0; i--) {
                s32 cashAvailableThisPosition = pPrices->cupRacePrizes[gGameDataVar.currentSpeedClass][i];

                if (gGameVar.gameType == GAME_TYPE_COOP) {
                    // BUG: for the first place this takes the value in front of the list
                    cashAvailableThisPosition += pPrices->cupRacePrizes[gGameDataVar.currentSpeedClass][i - 1];
                }

                if (cashAvailableThisPosition >= cashRequired) {
                    position = i + 1;
                    break;
                }
            }
        } else {
            position = 0;
        }
    }

    pFEVar->gameInfo.positionRequired = position;
    return position;
}

/*
================
FEProcessSpecialsOnceBuilt

Goes on to the next menu when the current one only waits, and starts what belongs to its special items once the change to it has ended. frac is the
part of the change that is over
================
*/
void FEProcessSpecialsOnceBuilt(f32 frac)
{
    static bool bDone = false;
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    sFEItem *pItem;
    s32 item;

    if (pFEVar->pPrevMenu == pMenu) {
        return;
    }

    if (pMenu->flags & FE_MENU_TIMED) {
        // two such menus one after the other: the first one stays longer
        if (pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[eX]]->flags & FE_MENU_TIMED) {
            if (frac > 3.0f) {
                FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[eX]]);
                return;
            }
        } else {
            if (frac > 1.0f) {
                FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[eX]]);
                return;
            }
        }
    }

    if (frac >= 1.0f) {
        if (bDone) {
            return;
        }
        bDone = true;
    } else {
        bDone = false;
        return;
    }

    for (item = 0; item < pMenu->numItems; item++) {
        pItem = pMenu->ppItems[item];
        if (pItem->special == FE_SPECIAL_NOTSPECIAL) {
            continue;
        }

        switch (pItem->special) {
        case FE_SPECIAL_DISPLAY_NAME:
            pFEVar->bInputPlayerName1 = true;
            FEAddItemTask(FETaskNameDisplay, pItem);
            break;
        case FE_SPECIAL_SHOP_ITEM_NAME:
            FEAddItemTask(FETaskShopItemName, pItem);
            break;
        case FE_SPECIAL_SHOP_DESCRIPTION:
            FEAddItemTask(FETaskShopDescription, pItem);
            break;
        case FE_SPECIAL_SCREEN_OFFSET:
            // even numbers only
            if (gGameDataVar.screenOffsetX % 2 == 1) {
                gGameDataVar.screenOffsetX--;
            }
            if (gGameDataVar.screenOffsetY % 2 == 1) {
                gGameDataVar.screenOffsetY--;
            }
            pFEVar->screenAdjustX = gGameDataVar.screenOffsetX;
            pFEVar->screenAdjustY = gGameDataVar.screenOffsetY;
            FEAddItemTask(FETaskScreenAdjust, pItem);
            break;
        case FE_SPECIAL_NAME_INPUT:
            pFEVar->nameInput.currentChar = -1;
            if (pFEVar->activePad == INPUT_PAD_2 && strcasecmp("NameUndefined", gGameDataVar.players[1].name) == 0) {
                strcpy(gGameDataVar.players[pFEVar->activePad].name,
                        gpRiderNames[gGameDataVar.players[1].rider + gGameDataVar.players[1].team * 2]);
            }
            FEAddItemTask(FETaskNameInput, pItem);
            break;
        case FE_SPECIAL_CONTROL_SFX:
            FEAddItemTask(FETaskVolumeSFX, pItem);
            break;
        case FE_SPECIAL_CONTROL_BGM:
            FEAddItemTask(FETaskVolumeBGM, pItem);
            break;
        case FE_SPECIAL_PRESS_START:
            pFEVar->demoTimer = TimerGet(&pFEVar->timer);
            FEAddItemTask(FETaskPressStart, pItem);
            break;
        case FE_SPECIAL_PAUSE_RESUME:
            FEAddItemTask(FETaskPauseResume, pItem);
            break;
        case FE_SPECIAL_OPTION_DOLBY:
            FEAddItemTask(FETaskOptionDolby, pItem);
            break;
        case FE_SPECIAL_REMOVE_SHOP_MOVIES:
            FEAddItemTask(FETaskShopControl, pItem);
            FEFreeShop(true, false);
            break;
        case FE_SPECIAL_D_STARTFE:
            pFEVar->toDoNEW = FE_TODO_FRONTEND;
            break;
        case FE_SPECIAL_D_STARTGAME:
            gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
            gGameDataVar.currentSpeedClass = gGameDataVar.players[0].engineNumber / 4;
            switch (gGameDataVar.currentSpeedClass) {
            case 0:
                gGameVar.numLaps = 2;
                break;
            case 1:
                gGameVar.numLaps = 3;
                break;
            case 2:
                gGameVar.numLaps = 3;
                break;
            case 3:
                gGameVar.numLaps = 4;
                break;
            }
            pFEVar->toDoNEW = FE_TODO_GAME;
            break;
        case FE_SPECIAL_FAKE_POSITION:
            FEAddItemTask(FETaskFakePosition, pItem);
            break;
        case FE_SPECIAL_FAKE_EXIT:
            FESwitchMenu(FEMenuEntry(pFEVar->nextEntry));
            pFEVar->pPrevMenu = NULL;
            pFEVar->nextEntry = FE_ENTRY_IGNORE;
            break;
        case FE_SPECIAL_RACE:
            break;
        }
    }

    FEProcessEntryPointsOnceBuilt();
}

/*
================
FEAllowRiderMovieToStart

Gives the active player a rider of the team, 0 or 1, and the rider's name; in co-op the second player gets the other one. Returns false if both
players would be the same rider
================
*/
bool FEAllowRiderMovieToStart(u8 rider)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    gGameDataVar.players[pFEVar->activePad].rider = rider;
    strcpy(gGameDataVar.players[pFEVar->activePad].name,
            gpRiderNames[gGameDataVar.players[pFEVar->activePad].rider + gGameDataVar.players[pFEVar->activePad].team * 2]);

    if (gGameVar.gameType == GAME_TYPE_COOP) {
        gGameDataVar.players[1].team = gGameDataVar.players[0].team;
        gGameDataVar.players[1].rider = (gGameDataVar.players[0].rider + 1) & 1;
        strcpy(gGameDataVar.players[1].name, gpRiderNames[gGameDataVar.players[1].rider + gGameDataVar.players[1].team * 2]);
    }

    if (pFEVar->activePad == INPUT_PAD_2) {
        if (gGameDataVar.players[0].team == gGameDataVar.players[1].team
                && gGameDataVar.players[0].rider == gGameDataVar.players[1].rider) {
            return false;
        }
    }

    return true;
}

/*
================
FETaskRider1Movie

Works on the film of a team's first rider in every frame: loads its beginning and shows its first picture. On the screen where this rider is chosen
the button loads the rest and plays it, and the menu goes on when it has ended
================
*/
void FETaskRider1Movie(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMovie *pMovie;
    s32 movieBuffer;

    if (pFEVar->bTeamSelect) {
        return;
    }

    // the second player of a team gets the rider that the first one has left
    if (pFEVar->bRiderSelect1 || pFEVar->bRiderSelect2 || gGameVar.gameType != GAME_TYPE_COOP || gGameDataVar.players[1].rider == 1) {
        movieBuffer = 0;
        pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team];
    } else {
        movieBuffer = 1;
        pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team + 6];
    }

    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];

    if (pFEVar->pCurrentMenu->links[eX] < 255) {
        if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
            if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
                printf("MemAlloc failed! Rider 1 could not allocate memory for movie!\n");
                return;
            }

            pMovie->IPUData[0x20801] = 'E';
            pMovie->IPUData[0x20802] = 'C';
            pMovie->IPUData[0x20803] = 'B';
            FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
            return;
        }
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_FAILED) || (pMovie->fileStatusAllFrames & FM_READ_FAILED)) {
        return;
    }

    if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED) {
            if (pItem->state[pItem->currState].a < 2) {
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        }
    }

    if (pMovie->playStatus == FE_MOV_INACTIVE) {
        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
            pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
            MpegNextFrame(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_FIRSTFRAME;
        } else {
            if (pFEVar->bRiderSelect1) {
                pFEVar->bLinkXLocked = true;
            }
            return;
        }
    }

    if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
        MpegMovieToVram(pMovie->movieNum);
    }

    if (pFEVar->bRiderSelect1) {
        pFEVar->bLinkXLocked = pMovie->playStatus == FE_MOV_INACTIVE;
        if (pMovie->playStatus == FE_MOV_PLAYING) {
            InputResetHit(pFEVar->activePad, INPUT_KEY_LEFT);
            InputResetHit(pFEVar->activePad, INPUT_KEY_RIGHT);
        }

        if (pMovie->playStatus == FE_MOV_PLAYWHENREADY) {
            if (pMovie->IPUData[0x20801] != 'E' && pMovie->IPUData[0x20802] != 'C' && pMovie->IPUData[0x20803] != 'B'
                    && pMovie->fileStatusAllFrames != 0) {
                s32 movieIndex;

                pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
                MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_START | MPEG_MOVIE_ONCE);
                pMovie->playStatus = FE_MOV_PLAYING;
                movieIndex = gGameDataVar.players[pFEVar->activePad].team;
                MpegMovieSfxInit(pMovie->movieNum, pFEVar->pCurrFrontEnd->ppMovieSfx[movieIndex]);
                gSfxVar.fadeMasterVol = 1024;
                SfxSetVolume(gXGSfxVar.userVol);
                return;
            }
        }

        if (pMovie->fileStatusAllFrames == 0 && InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            if (FEAllowRiderMovieToStart(0)) {
                FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
                FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, pMovie->fileSize, &pMovie->fileStatusAllFrames);
                pMovie->playStatus = FE_MOV_PLAYWHENREADY;
            } else {
                FEPlaySfx(2);
            }
        }

        if (pMovie->playStatus == FE_MOV_PLAYING
                && (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)
                    || (pMovie->playStatus == FE_MOV_PLAYING && (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED)))) {
            gSfxVar.fadeMasterVol = 0;
            pItem->state[pItem->currState].a = 0;
            SfxSetVolume(gXGSfxVar.userVol);
            FEProcessButton(pFEVar->activePad, INPUT_KEY_CROSS);
            MpegFreeMovie(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_INACTIVE;
        } else if (pMovie->playStatus == FE_MOV_PLAYING && InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
            if (!(gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED)) {
                gSfxVar.fadeMasterVol = 0;
                SfxSetVolume(gXGSfxVar.userVol);
                FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        } else if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            if (FEAllowRiderMovieToStart(0)) {
                if (pMovie->playStatus == FE_MOV_FIRSTFRAME && (pMovie->fileStatusAllFrames & FM_READ_DONE)) {
                    pMovie->playStatus = FE_MOV_PLAYWHENREADY;
                }
            } else {
                FEPlaySfx(2);
            }
        }
    } else if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (pItem->state[pItem->currState].a < 2) {
            MpegFreeMovie(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_INACTIVE;
        }
    }
}

/*
================
FETaskRider2Movie

Works on the film of a team's second rider in every frame: loads its beginning and shows its first picture. On the screen where this rider is chosen
the button loads the rest and plays it, and the menu goes on when it has ended
================
*/
void FETaskRider2Movie(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMovie *pMovie;
    s32 movieBuffer = 0;

    if (pFEVar->bTeamSelect) {
        return;
    }

    // the second player of a team gets the rider that the first one has left
    if (pFEVar->bRiderSelect1 || pFEVar->bRiderSelect2 || gGameVar.gameType != GAME_TYPE_COOP || gGameDataVar.players[1].rider == 1) {
        movieBuffer = 1;
        pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team + 6];
    } else {
        pMovie = &pFEVar->movies[gGameDataVar.players[pFEVar->activePad].team];
    }

    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];

    if (pFEVar->pCurrentMenu->links[eX] < 255) {
        if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
            if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
                printf("MemAlloc failed! Rider 2 could not allocate memory for movie!\n");
                return;
            }

            pMovie->IPUData[0x20801] = 'E';
            pMovie->IPUData[0x20802] = 'C';
            pMovie->IPUData[0x20803] = 'B';
            FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
            return;
        }
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_FAILED) || (pMovie->fileStatusAllFrames & FM_READ_FAILED)) {
        return;
    }

    if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED) {
            if (pItem->state[pItem->currState].a < 2) {
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        }
    }

    if (pMovie->playStatus == FE_MOV_INACTIVE) {
        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
            pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
            MpegNextFrame(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_FIRSTFRAME;
        } else {
            if (pFEVar->bRiderSelect2) {
                pFEVar->bLinkXLocked = true;
            }
            return;
        }
    }

    if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
        MpegMovieToVram(pMovie->movieNum);
    }

    if (pFEVar->bRiderSelect2) {
        pFEVar->bLinkXLocked = pMovie->playStatus == FE_MOV_INACTIVE;
        if (pMovie->playStatus == FE_MOV_PLAYING) {
            InputResetHit(pFEVar->activePad, INPUT_KEY_LEFT);
            InputResetHit(pFEVar->activePad, INPUT_KEY_RIGHT);
        }

        if (pMovie->playStatus == FE_MOV_PLAYWHENREADY) {
            if (pMovie->IPUData[0x20801] != 'E' && pMovie->IPUData[0x20802] != 'C' && pMovie->IPUData[0x20803] != 'B'
                    && pMovie->fileStatusAllFrames != 0) {
                s32 movieIndex;

                pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
                MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_START | MPEG_MOVIE_ONCE);
                pMovie->playStatus = FE_MOV_PLAYING;
                movieIndex = gGameDataVar.players[pFEVar->activePad].team + 6;
                MpegMovieSfxInit(pMovie->movieNum, pFEVar->pCurrFrontEnd->ppMovieSfx[movieIndex]);
                gSfxVar.fadeMasterVol = 1024;
                SfxSetVolume(gXGSfxVar.userVol);
                return;
            }
        }

        if (pMovie->fileStatusAllFrames == 0 && InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            if (FEAllowRiderMovieToStart(1)) {
                FEProcessButtonSFX(INPUT_KEY_CROSS, pFEVar->pCurrentMenu);
                FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, pMovie->fileSize, &pMovie->fileStatusAllFrames);
                pMovie->playStatus = FE_MOV_PLAYWHENREADY;
            } else {
                FEPlaySfx(2);
            }
        }

        if (pMovie->playStatus == FE_MOV_PLAYING
                && (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)
                    || (pMovie->playStatus == FE_MOV_PLAYING && (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED)))) {
            gSfxVar.fadeMasterVol = 0;
            pItem->state[pItem->currState].a = 0;
            SfxSetVolume(gXGSfxVar.userVol);
            FEProcessButton(pFEVar->activePad, INPUT_KEY_CROSS);
            MpegFreeMovie(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_INACTIVE;
        } else if (pMovie->playStatus == FE_MOV_PLAYING && InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
            if (!(gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED)) {
                gSfxVar.fadeMasterVol = 0;
                SfxSetVolume(gXGSfxVar.userVol);
                FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        } else if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            if (FEAllowRiderMovieToStart(1)) {
                if (pMovie->playStatus == FE_MOV_FIRSTFRAME && (pMovie->fileStatusAllFrames & FM_READ_DONE)) {
                    pMovie->playStatus = FE_MOV_PLAYWHENREADY;
                }
            } else {
                FEPlaySfx(2);
            }
        }
    } else if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (pItem->state[pItem->currState].a < 2) {
            MpegFreeMovie(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_INACTIVE;
        }
    }
}

/*
================
FETaskCupMovie

Works on the film of a cup in every frame: loads its beginning, shows its first picture, then loads the rest and plays it. In the first three
seconds the button doesn't lead on
================
*/
void FETaskCupMovie(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMovie *pMovie;

    if (TimerGet(&pFEVar->timer) < pFEVar->switchTime + 3000) {
        pFEVar->memCardInfo.bWaiting = true;
        pFEVar->bLinkXLocked = true;
        InputHit(pFEVar->activePad, INPUT_KEY_CROSS);
    } else {
        pFEVar->memCardInfo.bWaiting = false;
        pFEVar->bLinkXLocked = false;
    }

    pMovie = FECurrentCupMovie();
    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[2];

    if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
        if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
            printf("MemAlloc failed! Cup movie could not allocate memory for movie!\n");
            return;
        }

        pMovie->IPUData[0x20801] = 'E';
        pMovie->IPUData[0x20802] = 'C';
        pMovie->IPUData[0x20803] = 'B';
        FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
        return;
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_FAILED) || (pMovie->fileStatusAllFrames & FM_READ_FAILED)) {
        return;
    }

    if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED) {
            if (pItem->state[pItem->currState].a < 2) {
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        }
    }

    if (pMovie->playStatus == FE_MOV_INACTIVE) {
        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[2];
            pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
            MpegNextFrame(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_FIRSTFRAME;
        }
    }

    if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[2];
        MpegMovieToVram(pMovie->movieNum);
    }

    if (pMovie->playStatus == FE_MOV_PLAYWHENREADY) {
        if (pMovie->IPUData[0x20801] != 'E' && pMovie->IPUData[0x20802] != 'C' && pMovie->IPUData[0x20803] != 'B'
                && pMovie->fileStatusAllFrames != 0) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[2];
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);
            pMovie->playStatus = FE_MOV_PLAYING;
            return;
        }
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_DONE) && pMovie->fileStatusAllFrames == 0) {
        FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, pMovie->fileSize, &pMovie->fileStatusAllFrames);
        pMovie->playStatus = FE_MOV_PLAYWHENREADY;
    }
}

/*
================
FETaskEngineMovie

Works on the film of the engine that the first player has won, in every frame: loads its beginning, shows its first picture, then loads the rest and
plays it. In the first three seconds the button doesn't lead on
================
*/
void FETaskEngineMovie(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMovie *pMovie;
    s32 movieBuf = (gGameDataVar.players[0].rider + 1) & 1;

    if (TimerGet(&pFEVar->timer) < pFEVar->switchTime + 3000) {
        pFEVar->memCardInfo.bWaiting = true;
        pFEVar->bLinkXLocked = true;
        InputHit(pFEVar->activePad, INPUT_KEY_CROSS);
    } else {
        pFEVar->memCardInfo.bWaiting = false;
        pFEVar->bLinkXLocked = false;
    }

    pMovie = &pFEVar->shop.shopMovies[gGameDataVar.players[0].engineNumber + 11];
    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuf];

    if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
        if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
            printf("MemAlloc failed! Cup movie could not allocate memory for movie!\n");
            return;
        }

        pMovie->IPUData[0x20801] = 'E';
        pMovie->IPUData[0x20802] = 'C';
        pMovie->IPUData[0x20803] = 'B';
        FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
        return;
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_FAILED) || (pMovie->fileStatusAllFrames & FM_READ_FAILED)) {
        return;
    }

    if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED) {
            if (pItem->state[pItem->currState].a < 2) {
                MpegFreeMovie(pMovie->movieNum);
                pMovie->playStatus = FE_MOV_INACTIVE;
            }
        }
    }

    if (pMovie->playStatus == FE_MOV_INACTIVE) {
        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuf];
            pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
            MpegNextFrame(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_FIRSTFRAME;
        }
    }

    if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuf];
        MpegMovieToVram(pMovie->movieNum);
    }

    if (pMovie->playStatus == FE_MOV_PLAYWHENREADY) {
        if (pMovie->IPUData[0x20801] != 'E' && pMovie->IPUData[0x20802] != 'C' && pMovie->IPUData[0x20803] != 'B'
                && pMovie->fileStatusAllFrames != 0) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuf];
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_START | MPEG_MOVIE_REPEAT);
            pMovie->playStatus = FE_MOV_PLAYING;
            return;
        }
    }

    if ((pMovie->fileStatusFirstFrame & FM_READ_DONE) && pMovie->fileStatusAllFrames == 0) {
        FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, pMovie->fileSize, &pMovie->fileStatusAllFrames);
        pMovie->playStatus = FE_MOV_PLAYWHENREADY;
    }
}

/*
================
FETaskCurrentRiderMovie

Shows the first picture of a film: the one of the active player's rider, of the team in co-op, or of the better rider after a race between two
players
================
*/
void FETaskCurrentRiderMovie(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMovie *pMovie;
    u8 movieBuffer;
    u8 playerRider = pFEVar->activePad;

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        if (gRiderStatsVar.riderStats[1].racePosition > 0
                && gRiderStatsVar.riderStats[1].racePosition < gRiderStatsVar.riderStats[0].racePosition) {
            playerRider = 1;
        }
    }

    if (gGameVar.gameType == GAME_TYPE_COOP && !pFEVar->bDontUseCoopMovies) {
        movieBuffer = 2;
        pMovie = &pFEVar->coopMovies[gGameDataVar.players[0].team];
    } else if (gGameDataVar.players[playerRider].rider == 0) {
        pMovie = &pFEVar->movies[gGameDataVar.players[playerRider].team];
        movieBuffer = gGameDataVar.players[playerRider].rider;
    } else {
        pMovie = &pFEVar->movies[gGameDataVar.players[playerRider].team + 6];
        movieBuffer = gGameDataVar.players[playerRider].rider;
    }

    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];

    if (pMovie->fileStatusFirstFrame + pMovie->fileStatusAllFrames == 0) {
        if (!MemBlockAllocLo((memHandle *) &pMovie->IPUData, MAX(0x20000, pMovie->fileSize) + 2056)) {
            printf("MemAlloc failed! Cur Rider could not allocate memory for movie!\n");
            return;
        }

        pMovie->IPUData[0x20801] = 'E';
        pMovie->IPUData[0x20802] = 'C';
        pMovie->IPUData[0x20803] = 'B';
        FMAddFileToReadQueue(pMovie->filename, pMovie->IPUData, MIN(0x20000, pMovie->fileSize), &pMovie->fileStatusFirstFrame);
        return;
    }

    if (pMovie->fileStatusFirstFrame & FM_READ_FAILED) {
        return;
    }

    if (!(pMovie->fileStatusFirstFrame & FM_READ_DONE)) {
        return;
    }

    if (pMovie->playStatus == FE_MOV_PLAYING) {
        if (!pFEVar->bRiderSelect1 && !pFEVar->bRiderSelect2) {
            if (gMpegVar.movies[pMovie->movieNum].status & MPEG_MOVIE_STOPPED) {
                if (pItem->state[pItem->currState].a < 2) {
                    MpegFreeMovie(pMovie->movieNum);
                    pMovie->playStatus = FE_MOV_INACTIVE;
                }
            }
        }
    }

    if (pMovie->playStatus == FE_MOV_INACTIVE) {
        if (pMovie->fileStatusFirstFrame & FM_READ_DONE) {
            pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
            pMovie->movieNum = MpegAddTextureMovie(pMovie->IPUData, pMovie->fileSize, pMovie->pSTX, 1);
            MpegMovieStatus(pMovie->movieNum, MPEG_MOVIE_STOPPED);
            MpegNextFrame(pMovie->movieNum);
            pMovie->playStatus = FE_MOV_FIRSTFRAME;
        }
    }

    if (pMovie->playStatus == FE_MOV_FIRSTFRAME) {
        pMovie->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[movieBuffer];
        if (pItem->state[pItem->currState].a) {
            MpegMovieToVram(pMovie->movieNum);
        }
    }
}

/*
================
FEFindCustomItem

Returns the item that holds what is special about a team: its two colours, its three logos or its name. While the memory card is in use the team of
the saved game counts
================
*/
sFEItem *FEFindCustomItem(s32 team, u16 special)
{
    sFEFrontEnd *pCurrFrontEnd = gFrontEndVar.pCurrFrontEnd;
    sFEItem *pItem = NULL;
    s32 menu;
    s32 item;

    if (gFrontEndVar.memCardInfo.bMemCardSystemActive) {
        team = gFrontEndVar.memCardInfo.confirmLoadInfo.team;
    }

    switch (special) {
    case FE_SPECIAL_COLOUR_BACKGROUND:
        menu = pCurrFrontEnd->teamCustom[team].background.menuNum;
        item = pCurrFrontEnd->teamCustom[team].background.itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    case FE_SPECIAL_COLOUR_TEXTBOX:
        menu = pCurrFrontEnd->teamCustom[team].textbox.menuNum;
        item = pCurrFrontEnd->teamCustom[team].textbox.itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    case FE_SPECIAL_LOGO1:
        menu = pCurrFrontEnd->teamCustom[team].logo[0].menuNum;
        item = pCurrFrontEnd->teamCustom[team].logo[0].itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    case FE_SPECIAL_LOGO2:
        menu = pCurrFrontEnd->teamCustom[team].logo[1].menuNum;
        item = pCurrFrontEnd->teamCustom[team].logo[1].itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    case FE_SPECIAL_LOGO3:
        menu = pCurrFrontEnd->teamCustom[team].logo[2].menuNum;
        item = pCurrFrontEnd->teamCustom[team].logo[2].itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    case FE_SPECIAL_TEXT_CURRENT_TEAM:
        menu = pCurrFrontEnd->teamCustom[team].teamText.menuNum;
        item = pCurrFrontEnd->teamCustom[team].teamText.itemNum;
        pItem = pCurrFrontEnd->ppMenus[menu]->ppItems[item];
        break;
    }

    return pItem;
}

/*
================
FEApplyCustom

Gives an item the colour, the logo or the name of a team. That is the team of the active player, of the saved game while the memory card is in use,
of the better rider after a race between two players, or for the third logo the team that has won the race
================
*/
void FEApplyCustom(sFEItem *pItem, u8 special)
{
    sFEItem *pCI;
    sFEItemState *pIS;
    sFEItemState *pCIS;
    s32 team;
    sFrontEndClass *pFEVar = &gFrontEndVar;

    pIS = &pItem->state[pItem->currState];
    team = gGameDataVar.players[pFEVar->activePad].team;

    if (pFEVar->memCardInfo.bMemCardSystemActive) {
        team = pFEVar->memCardInfo.confirmLoadInfo.team;
    }

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        if (gRiderStatsVar.riderStats[1].racePosition > 0
                && gRiderStatsVar.riderStats[1].racePosition < gRiderStatsVar.riderStats[0].racePosition) {
            team = gGameDataVar.players[1].team;
        }
    }

    switch (special) {
    case FE_SPECIAL_COLOUR_BACKGROUND:
    case FE_SPECIAL_COLOUR_TEXTBOX:
        pCI = FEFindCustomItem(team, special);
        pCIS = &pCI->state[pCI->currState];

        pIS->r = pCIS->r;
        pIS->g = pCIS->g;
        pIS->b = pCIS->b;
        break;
    case FE_SPECIAL_LOGO1:
    case FE_SPECIAL_LOGO2:
        pCI = FEFindCustomItem(team, special);
        pCIS = &pCI->state[pCI->currState];

        pItem->pSTX = pCI->pSTX;
        pIS->vert[1].x = pIS->vert[0].x + (pCIS->vert[1].x - pCIS->vert[0].x);
        pIS->vert[2].x = pIS->vert[0].x + (pCIS->vert[1].x - pCIS->vert[0].x);
        pIS->vert[2].y = pIS->vert[0].y + (pCIS->vert[2].y - pCIS->vert[0].y);
        pIS->vert[3].y = pIS->vert[0].y + (pCIS->vert[2].y - pCIS->vert[0].y);
        break;
    case FE_SPECIAL_LOGO3: {
        s32 i;
        s32 winTeam = team;

        for (i = 0; i < 12; i++) {
            if (gRiderStatsVar.riderStats[i].racePosition == 1) {
                winTeam = gRiderStatsVar.riderStats[i].cycleRider / 2;
                break;
            }
        }

        pCI = FEFindCustomItem(winTeam, special);
        pCIS = &pCI->state[pCI->currState];

        pItem->pSTX = pCI->pSTX;
        pIS->vert[1].x = pIS->vert[0].x + (pCIS->vert[1].x - pCIS->vert[0].x);
        pIS->vert[2].x = pIS->vert[0].x + (pCIS->vert[1].x - pCIS->vert[0].x);
        pIS->vert[2].y = pIS->vert[0].y + (pCIS->vert[2].y - pCIS->vert[0].y);
        pIS->vert[3].y = pIS->vert[0].y + (pCIS->vert[2].y - pCIS->vert[0].y);
        break;
    }
    case FE_SPECIAL_TEXT_CURRENT_TEAM:
        pCI = FEFindCustomItem(team, FE_SPECIAL_TEXT_CURRENT_TEAM);
        pCIS = &pCI->state[pCI->currState];

        pIS->r = pCIS->r;
        pIS->g = pCIS->g;
        pIS->b = pCIS->b;
        pItem->transText = pCI->transText;
        if (pItem->pFontStr) {
            FontStrDelete(&pItem->pFontStr);
        }
        break;
    }
}

/*
================
FETaskMaxBikes

Lets the pad choose how many bikes take part in a race, from 6 to 12
================
*/
void FETaskMaxBikes(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
        if (gGameVar.numBikes > 6) {
            gGameVar.numBikes--;
        }
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
        if (gGameVar.numBikes < 12) {
            gGameVar.numBikes++;
        }
    }
}

/*
================
FESetMovieSize

Gives the item of a film another size around the same centre, except on the screens where a rider is chosen
================
*/
void FESetMovieSize(sFEItemState *pIS, f32 width, f32 height)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    f32 centerX;
    f32 centerY;

    if (pFEVar->bRiderSelect1 || pFEVar->bRiderSelect2) {
        return;
    }

    width /= 2.09f;
    height /= 2.1f;

    centerX = (pIS->vert[0].x + pIS->vert[1].x) * 0.5f;
    centerY = (pIS->vert[0].y + pIS->vert[3].y) * 0.5f;

    pIS->vert[0].x = centerX - width;
    pIS->vert[0].y = centerY - height;
    pIS->vert[1].x = centerX + width;
    pIS->vert[1].y = centerY - height;
    pIS->vert[2].x = centerX + width;
    pIS->vert[2].y = centerY + height;
    pIS->vert[3].x = centerX - width;
    pIS->vert[3].y = centerY + height;
}

/*
================
FETaskSetLanguage

Lets the pad go through the languages, and takes the one that is shown when the button is pressed
================
*/
void FETaskSetLanguage(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
        if (gGameDataVar.language > LANGUAGE_ENGLISH) {
            gGameDataVar.language--;
        }
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
        // BUG: LANGUAGE_MAX itself is no language
        if (gGameDataVar.language < LANGUAGE_MAX) {
            gGameDataVar.language++;
        }
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        LanguageFrontEndSet(gGameDataVar.language);
    }
}

/*
================
FETaskPauseMenuVibration

Works on the vibration screen of the pause menu: each player switches it on with left and off with right and feels it at once. Cross keeps the
choice, triangle forgets it
================
*/
void FETaskPauseMenuVibration(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    s32 piece;
    s32 option;
    s32 pad;
    sFEMenuOption *pOption;
    static s8 tempVibro[2] = { -1, -1 };

    if (tempVibro[0] == -1) {
        tempVibro[0] = !gGameDataVar.players[0].bVibration;
        tempVibro[1] = !gGameDataVar.players[1].bVibration;
    }

    for (option = 0; option < 2; option++) {
        pOption = &pMenu->pOptions->options[option];
        for (piece = 0; piece < pOption->numPieces; piece++) {
            if (tempVibro[0] == option) {
                pOption->pItem[piece]->currState = 1;
            } else {
                pOption->pItem[piece]->currState = 0;
            }
        }
    }

    if (!InputPadPresent(INPUT_PAD_2)) {
        tempVibro[1] = 50;
    }

    for (option = 0; option < 2; option++) {
        pOption = &pMenu->pOptions->options[option + 2];
        for (piece = 0; piece < pOption->numPieces; piece++) {
            if (tempVibro[1] == option) {
                pOption->pItem[piece]->currState = 1;
            } else {
                pOption->pItem[piece]->currState = 0;
            }
        }
    }

    for (pad = 0; pad < 2; pad++) {
        if (InputHit(pad, INPUT_KEY_LEFT)) {
            tempVibro[pad] = 0;
            PlayerPadSetVibrate(40, 14, pad);
            InputSetVibrationFlags(pad, true);
        }
        if (InputHit(pad, INPUT_KEY_RIGHT)) {
            tempVibro[pad] = 1;
            PlayerPadSetVibrate(0, 0, pad);
            InputSetVibrationFlags(pad, true);
        }
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        gGameDataVar.players[0].bVibration = (tempVibro[0] + 1) % 2;
        gGameDataVar.players[1].bVibration = (tempVibro[1] + 1) % 2;
        tempVibro[0] = tempVibro[1] = -1;
        FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
        PlayerPadSetVibrate(0, 0, pFEVar->activePad);
        InputSetVibrationFlags(INPUT_PAD_1, gGameDataVar.players[0].bVibration);
        InputSetVibrationFlags(INPUT_PAD_2, gGameDataVar.players[1].bVibration);
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
        tempVibro[0] = tempVibro[1] = -1;
        PlayerPadSetVibrate(0, 0, pFEVar->activePad);
        FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
        InputSetVibrationFlags(INPUT_PAD_1, gGameDataVar.players[0].bVibration);
        InputSetVibrationFlags(INPUT_PAD_2, gGameDataVar.players[1].bVibration);
    }

    InputResetAllHit(INPUT_PAD_1);
    InputResetAllHit(INPUT_PAD_2);
}

/*
================
FEPreProcessSpecials

Goes through the items of a menu that has just been opened and prepares the special ones: gives them their texts and films, hides what isn't
available, and adds the functions that work on them in every frame. A text number of 12345 stands for a text that such a function prints itself
================
*/
void FEPreProcessSpecials(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    sFEItem *pItem;
    s32 item;
    bool bVibroActive = gGameDataVar.players[pFEVar->activePad].bVibration;

    pFEVar->pLockItem = NULL;

    for (item = 0; item < pMenu->numItems; item++) {
        pItem = pMenu->ppItems[item];

        if (pItem->special) {
            switch (pItem->special) {
            case FE_SPECIAL_FREE_ENGINE_TEXT:
                pItem->transText = gGameDataVar.players[0].engineNumber + pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons + 366;
                break;
            case FE_SPECIAL_STARCOM_UNLOCK_MSG:
                if (gGameDataVar.currentCup >= 4 && gGameDataVar.players[0].team != 5) {
                    pItem->state[pItem->currState].a = 128;
                } else {
                    pItem->state[pItem->currState].a = 0;
                }
                break;
            case FE_SPECIAL_TEAM_CHEAT_REVEAL_BUTTONS:
                {
                    u8 cheat = gGameDataVar.players[0].team;

                    if (cheat >= 3) {
                        cheat++;
                    }
                    // nothing reads cheat after this, and the two values are a guess
                    if (cheat == 4) {
                        cheat = 0;
                    } else {
                        cheat = 1;
                    }
                    pItem->transText = gGameDataVar.players[0].team + 515;
                    if (pItem->pPrevItem) {
                        pItem->pPrevItem->transText = pItem->transText;
                    }
                }
                // falls through
            case FE_SPECIAL_TEAM_CHEAT_REVEAL_TITLE:
                if (gGameDataVar.currentCup >= 4) {
                    pItem->state[pItem->currState].a = 128;
                } else {
                    pItem->state[pItem->currState].a = 0;
                }
                break;
            case FE_SPECIAL_SWITCH_VULCAN:
            case FE_SPECIAL_SWITCH_ROCKETS:
            case FE_SPECIAL_SWITCH_REARBLASTERS:
            case FE_SPECIAL_SWITCH_HEATSEEKER:
            case FE_SPECIAL_SWITCH_DISRUPTOR:
            case FE_SPECIAL_SWITCH_LEECH:
            case FE_SPECIAL_SWITCH_MICROMINES:
            case FE_SPECIAL_SWITCH_EMP:
            case FE_SPECIAL_SWITCH_FLASHMORTAR:
            case FE_SPECIAL_SWITCH_REARTURRET:
            case FE_SPECIAL_SWITCH_RAILGUN:
            case FE_SPECIAL_SWITCH_CUP0:
            case FE_SPECIAL_SWITCH_CUP1:
            case FE_SPECIAL_SWITCH_CUP2:
            case FE_SPECIAL_SWITCH_CUP3:
                pItem->state[0].a = 0;
                if (pItem->numStates > 1) {
                    pItem->state[1].a = 0;
                }
                break;
            case FE_SPECIAL_MC_FILE0:
                FEAddItemTask(FETaskMemCardFile0, pItem);
                break;
            case FE_SPECIAL_MC_FILE1:
                FEAddItemTask(FETaskMemCardFile1, pItem);
                break;
            case FE_SPECIAL_MC_FILE2:
                FEAddItemTask(FETaskMemCardFile2, pItem);
                break;
            case FE_SPECIAL_MC_MESSAGE_TEXT:
                pItem->transText = 12345;
                FEAddItemTask(FETaskMemCardMsg, pItem);
                break;
            case FE_SPECIAL_DISPLAY_NAME_P1:
                pFEVar->bInputPlayerName1 = true;
                FEAddItemTask(FETaskNameDisplayP1, pItem);
                break;
            case FE_SPECIAL_DISPLAY_NAME_P2:
                pFEVar->bInputPlayerName2 = true;
                FEAddItemTask(FETaskNameDisplayP2, pItem);
                break;
            case FE_SPECIAL_DISPLAY_FILENAME:
                if (pMenu == FEMenuEntry(FE_ENTRY_MSGBOX_CONFIRMLOAD)) {
                    pItem->transText = 12345;
                }
                pFEVar->bInputPlayerName1 = false;
                pFEVar->bInputPlayerName2 = false;
                FEAddItemTask(FETaskNameDisplay, pItem);
                break;
            case FE_SPECIAL_DISPLAY_BANK:
                pItem->transText = 12345;
                FEAddItemTask(FETaskBankDisplay, pItem);
                break;
            case FE_SPECIAL_RACE_REWARD:
                pItem->transText = 12345;
                FEAddItemTask(FETaskRaceRewardDisplay, pItem);
                break;
            case FE_SPECIAL_DISPLAY_CAR_EARNINGS:
                pItem->transText = 12345;
                FEAddItemTask(FETaskEarningsDisplay, pItem);
                break;
            case FE_SPECIAL_MC_DISPLAY_CLASS:
                pItem->transText = 12345;
                FEAddItemTask(FETaskMCDisplayClass, pItem);
                break;
            case FE_SPECIAL_DISPLAY_TO_WIN_LEAGUE:
                pItem->transText = 12345;
                FEAddItemTask(FETaskToWinLeague, pItem);
                break;
            case FE_SPECIAL_DISPLAY_POS_REQUIRED:
                pItem->transText = 12345;
                pFEVar->gameInfo.positionRequired = FEPositionRequired();
                FEAddItemTask(FETaskPosRequired, pItem);
                break;
            case FE_SPECIAL_DISPLAY_PRICE:
                pItem->transText = 12345;
                FEAddItemTask(FETaskPriceDisplay, pItem);
                break;
            case FE_SPECIAL_CUP_RACE_RES_TOP:
                pFEVar->raceResYScroll = 0.0f;
                FEAddItemTask(FETaskRaceResultTop, pItem);
                break;
            case FE_SPECIAL_CUP_RACE_RES_BOT:
                FEAddItemTask(FETaskRaceResultBottom, pItem);
                break;
            case FE_SPECIAL_TIMETRIAL_REWARD:
                FEAddItemTask(FETaskTimeTrialReward, pItem);
                break;
            case FE_SPECIAL_TIMETRIAL_PRICE:
                {
                    s32 price = pFEVar->pCurrFrontEnd->pRacePrices->timeTrialEntryPrices[gGameDataVar.currentSpeedClass];

                    if (gGameDataVar.players[0].bankBalance < price) {
                        pFEVar->bLinkXLocked = true;
                        if (pFEVar->pLockItem) {
                            pFEVar->pLockItem->state[pFEVar->pLockItem->currState].a = 128;
                        }
                    }
                }
                pItem->transText = 12345;
                FEAddItemTask(FETaskTimeTrialPrice, pItem);
                break;
            case FE_SPECIAL_TT_YOUR_BEST_LAP:
                pItem->transText = 12345;
                FEAddItemTask(FETaskDisplayPlayerBestLap, pItem);
                break;
            case FE_SPECIAL_TT_LAP_RECORD:
                pItem->transText = 12345;
                FEAddItemTask(FETaskDisplayLapRecord, pItem);
                break;
            case FE_SPECIAL_TT_OLD_LAP_REC:
                pItem->transText = 12345;
                FEAddItemTask(FETaskDisplayOldLapRecord, pItem);
                break;
            case FE_SPECIAL_CUPTRACKSELECT1:
            case FE_SPECIAL_CUPTRACKSELECT2:
            case FE_SPECIAL_CUPTRACKSELECT3:
                if (gGameVar.gameType != GAME_TYPE_COOP) {
                    s32 currentTrackIdx = pItem->special - FE_SPECIAL_CUPTRACKSELECT1 + pFEVar->currentDisplayedCupScreen * 3;

                    if (currentTrackIdx < 10) {
                        pItem->sparePads[0] = gGameDataVar.cupRacePositions[currentTrackIdx];
                        FEAddItemTask(FERenderCupPosition, pItem);
                    }
                }
                break;
            case FE_SPECIAL_REMOVE_SHOP_MOVIES:
                if (gGameDataVar.linkMode != FE_LINKMODE_STD) {
                    s32 i;

                    pFEVar->bCoopModeCupDisplay = true;
                    for (i = 0; i < 12; i++) {
                        FEUnloadMovie(&pFEVar->movies[i]);
                    }
                }
                pFEVar->shop.bActive = false;
                break;
            case FE_SPECIAL_LEAGUE_NAME:
                pItem->transText = 140;
                if (gGameDataVar.currentCup == 0) {
                    if (gGameDataVar.currentSpeedClass < 3) {
                        pItem->transText = 142;
                    } else {
                        pItem->transText = 143;
                    }
                } else {
                    pItem->transText = (gGameDataVar.currentCup + 3) % 4 + 140;
                }
                pItem->transText = pFEVar->gameInfo.lastRaceLeague + 140; // BUG: whatever was worked out above is lost
                break;
            case FE_SPECIAL_DISPLAY_LANGUAGE:
                switch (gGameDataVar.language) {
                case LANGUAGE_ENGLISH:
                    pItem->transText = 174;
                    break;
                case LANGUAGE_FRENCH:
                    pItem->transText = 237;
                    break;
                case LANGUAGE_GERMAN:
                    pItem->transText = 238;
                    break;
                case LANGUAGE_ITALIAN:
                    pItem->transText = 239;
                    break;
                case LANGUAGE_SPANISH:
                    pItem->transText = 240;
                    break;
                }
                break;
            case FE_SPECIAL_DISPLAY_CAMERAVIEW:
                switch (pFEVar->defCameraTemp) {
                case CAMERA_MODE_CHASE_COCKPIT:
                    pItem->transText = 234;
                    break;
                case CAMERA_MODE_CHASE_FAR:
                    pItem->transText = 236;
                    break;
                default:
                    pFEVar->defCameraTemp = CAMERA_MODE_CHASE_FAR;
                    break;
                }
                break;
            case FE_SPECIAL_DISPLAY_SHOPINFO:
                if (pFEVar->shop.bBuyMode) {
                    pItem->transText = 50;
                } else {
                    pItem->transText = 51;
                }
                break;
            case FE_SPECIAL_DISPLAY_CREDITS_OR_OPT:
                if (pFEVar->bPAL) {
                    pItem->transText = 126;
                } else {
                    pItem->transText = 294;
                }
                break;
            case FE_SPECIAL_CREDITS_OR_OPT:
                if (pFEVar->bPAL) {
                    pItem->transText = 126;
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eX]
                            = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eCoopX]
                            = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eVs1X]
                            = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eVs2X]
                            = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
                } else {
                    pItem->transText = 294;
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_CREDITS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eCoopX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_CREDITS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eVs1X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_CREDITS];
                    pFEVar->pCurrentMenu->pOptions->options[4].pItem[0]->links[eVs2X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_CREDITS];
                }
                break;
            case FE_SPECIAL_RIDER_SELECT_SCREEN1:
                pFEVar->bRiderSelect1 = true;
                break;
            case FE_SPECIAL_RIDER_SELECT_SCREEN2:
                pFEVar->bRiderSelect2 = true;
                break;
            case FE_SPECIAL_PAUSE_VIBRO:
                FEAddItemTask(FETaskPauseMenuVibration, NULL);
                break;
            case FE_SPECIAL_X_LOCK_CUP1_ONLY:
            case FE_SPECIAL_X_LOCK_CUP2_ONLY:
            case FE_SPECIAL_X_LOCK_CUP3_ONLY:
            case FE_SPECIAL_X_LOCK_CUP4_ONLY:
                if (gGameDataVar.currentCup != pItem->special - FE_SPECIAL_X_LOCK_CUP1_ONLY && !pFEVar->bCheats) {
                    pFEVar->bLinkXLocked = true;
                    if (gGameDataVar.currentCup < pItem->special - FE_SPECIAL_X_LOCK_CUP1_ONLY) {
                        pItem->transText = 413;
                    } else {
                        pItem->transText = 249;
                    }
                    pItem->state[pItem->currState].a = 128;
                } else {
                    if (pItem->pPrevItem) {
                        pItem->transText = pItem->pPrevItem->transText;
                    }
                    pItem->state[pItem->currState].a = 0;
                }
                break;
            case FE_SPECIAL_X_LOCK_TRACK1_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK2_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK3_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK4_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK5_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK6_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK7_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK8_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK9_ONLY:
            case FE_SPECIAL_X_LOCK_TRACK10_ONLY:
                {
                    s32 trackIdx = pItem->special - FE_SPECIAL_X_LOCK_TRACK1_ONLY + 1;

                    pFEVar->pLockItem = pItem;
                    if (gGameDataVar.tracksUnlocked < trackIdx && !pFEVar->bCheats && !pFEVar->bUnlockTracks) {
                        pFEVar->bLinkXLocked = true;
                        pItem->state[pItem->currState].a = 128;
                        break;
                    }

                    if (pFEVar->bLinkXLocked) {
                        pItem->state[pItem->currState].a = 128;
                        break;
                    }
                }
                pItem->state[pItem->currState].a = 0;
                break;
            case FE_SPECIAL_X_LOCK_STARCOM:
                if (!gGameDataVar.bGameCompleted) {
                    pFEVar->bLinkXLocked = true;
                    pItem->state[pItem->currState].a = 128;
                    break;
                }
                // falls through
            case FE_SPECIAL_ERASE_WHEN_LOCKED_OR_MSG_DISPLAYED:
                pItem->state[pItem->currState].a = 0;
                break;
            case FE_SPECIAL_SWITCH_CUPCLASS0:
                pItem->transText = 416;
                pItem->transText += gGameDataVar.speedClassUnlocked;
                if (gGameDataVar.currentCup > 0) {
                    pItem->transText++;
                }
                pItem->transText = MAX(417, pItem->transText);
                pItem->transText = MIN(420, pItem->transText);
                break;
            case FE_SPECIAL_SWITCH_CUPCLASS1:
                pItem->transText = 416;
                pItem->transText += gGameDataVar.speedClassUnlocked;
                if (gGameDataVar.currentCup > 1) {
                    pItem->transText++;
                }
                pItem->transText = MAX(417, pItem->transText);
                pItem->transText = MIN(420, pItem->transText);
                break;
            case FE_SPECIAL_SWITCH_CUPCLASS2:
                pItem->transText = 416;
                pItem->transText += gGameDataVar.speedClassUnlocked;
                if (gGameDataVar.currentCup > 2) {
                    pItem->transText++;
                }
                pItem->transText = MAX(417, pItem->transText);
                pItem->transText = MIN(420, pItem->transText);
                break;
            case FE_SPECIAL_SWITCH_CUPCLASS3:
                pItem->transText = 420;
                break;
            case FE_SPECIAL_BIKE_CLASS:
                pItem->transText = gGameDataVar.currentSpeedClass + 417;
                pItem->transText = MIN(420, pItem->transText);
                break;
            case FE_SPECIAL_BIKE_POWER:
                pItem->transText = gGameDataVar.players[pFEVar->activePad].engineNumber + 421;
                break;
            case FE_SPECIAL_SET_STORED_CONFIG:
                memcpy(&pFEVar->buttonConfig.play1Config, gGameDataVar.players[0].controllerConfig, sizeof(pFEVar->buttonConfig.play1Config));
                memcpy(&pFEVar->buttonConfig.play2Config, gGameDataVar.players[1].controllerConfig, sizeof(pFEVar->buttonConfig.play2Config));
                break;
            case FE_SPECIAL_SET_STORED_VOLUMES:
                pFEVar->VolumeMusic = gXGMusicVar.userVol = gGameDataVar.audio.volumeBGM;
                pFEVar->VolumeSFX = gXGSfxVar.userVol = gGameDataVar.audio.volumeSFX;
                pFEVar->musicChannels = gGameDataVar.audio.musicChannels;
                SfxSetVolume(gXGSfxVar.userVol);
                XGMusicSetVol(gXGMusicVar.userVol);
                if (pFEVar->musicChannels < 3) {
                    SfxSetMode(1);
                } else {
                    SfxSetMode(2);
                }
                pFEVar->maxBikesTemp = gGameDataVar.maxBikes;
                pFEVar->languageTemp = gGameDataVar.language;
                pFEVar->defCameraTemp = gGameDataVar.defaultCameraMode;
                if (pFEVar->isDoing == FE_TODO_PAUSE || pFEVar->isDoing == FE_TODO_PAUSENOR) {
                    if (gXGMusicVar.play321) {
                        XGMusicStop(1);
                        gXGMusicVar.play321 = 0;
                        gXGMusicVar.fadeVol = 0;
                    } else {
                        gXGMusicVar.fade2MasterVol = gXGMusicVar.sonicPauseStore;
                        gXGMusicVar.fadeVol = 0;
                        XGMusicPause(0);
                    }
                }
                break;
            case FE_SPECIAL_TEXT_MC_TITLE:
                if (pFEVar->memCardInfo.mode == LOADSAVE_MODE_GAME_LOAD || pFEVar->memCardInfo.mode == LOADSAVE_MODE_GAME_VERSUS_LOAD) {
                    pItem->transText = 111;
                } else if (pFEVar->memCardInfo.mode == LOADSAVE_MODE_GAME_SAVE) {
                    pItem->transText = 288;
                } else if (pFEVar->memCardInfo.mode == LOADSAVE_MODE_CONFIG_LOAD) {
                    pItem->transText = 289;
                } else if (pFEVar->memCardInfo.mode == LOADSAVE_MODE_CONFIG_SAVE) {
                    pItem->transText = 290;
                }
                break;
            case FE_SPECIAL_TEXT_MC_INFOBAR:
                if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1)) {
                    pItem->transText = 526;
                } else {
                    pItem->transText = 527;
                }
                break;
            case FE_SPECIAL_STATS_RIDER1:
                pItem->transText = gGameDataVar.players[pFEVar->activePad].team * 2 + 264;
                break;
            case FE_SPECIAL_STATS_RIDER2:
                pItem->transText = gGameDataVar.players[pFEVar->activePad].team * 2 + 265;
                break;
            case FE_SPECIAL_MC_DISPLAY_TEAM:
                {
                    s32 curTeam = gGameDataVar.players[pFEVar->activePad].team;

                    gGameDataVar.players[pFEVar->activePad].team = pFEVar->memCardInfo.confirmLoadInfo.team;
                    FEApplyCustom(pItem, FE_SPECIAL_TEXT_CURRENT_TEAM);
                    gGameDataVar.players[pFEVar->activePad].team = curTeam;
                }
                break;
            case FE_SPECIAL_DISPLAY_QUALIFICATION_MSG:
                if (!pFEVar->gameInfo.bQualified) {
                    pItem->transText = 455;
                } else if (gGameDataVar.currentCupTrack) {
                    pItem->transText = 454;
                } else {
                    pItem->transText = 12345;
                }
                break;
            case FE_SPECIAL_DISPLAY_CONTINUE_LEAGUE:
                if (gGameDataVar.currentCupTrack) {
                    pItem->transText = 453;
                } else {
                    pItem->transText = 75;
                }
                break;
            case FE_SPECIAL_DISPLAY_PROMOTION_MSG:
                if (pFEVar->gameInfo.lastRaceSpeedClass == 3 && pFEVar->gameInfo.lastRaceLeague == 3) {
                    pItem->transText = 472;
                } else {
                    switch (gGameDataVar.currentCup) {
                    case 0:
                        pItem->transText = 452;
                        break;
                    case 1:
                        pItem->transText = 449;
                        break;
                    case 2:
                        pItem->transText = 450;
                        break;
                    case 3:
                        pItem->transText = 451;
                        break;
                    }
                }
                break;
            case FE_SPECIAL_SHOP_DESCRIPTION:
            case FE_SPECIAL_SHOP_ITEM_NAME:
                pItem->transText = 12345;
                break;
            case FE_SPECIAL_COLOUR_BACKGROUND:
            case FE_SPECIAL_COLOUR_TEXTBOX:
            case FE_SPECIAL_LOGO1:
            case FE_SPECIAL_LOGO2:
            case FE_SPECIAL_LOGO3:
            case FE_SPECIAL_TEXT_CURRENT_TEAM:
                FEApplyCustom(pItem, pItem->special);
                break;
            case FE_SPECIAL_ALWAYS_ON_TOP:
            addOnTop:
                pFEVar->OnTopMenu.ppItems[pFEVar->OnTopMenu.numItems] = pItem;
                pFEVar->OnTopMenu.numItems++;
                break;
            case FE_SPECIAL_CONFIRM_BOX:
                pFEVar->bBackConfirm = false;
                pFEVar->confirmBox = FE_CONFIRM_AVAIL;
                pItem->state[pItem->currState].a = 0;
                if (pItem->transText) {
                    pFEVar->pConfirmBoxTextItem = pItem;
                }
                goto addOnTop;
            case FE_SPECIAL_BACK_CONFIRM_BOX:
                pFEVar->bBackConfirm = true;
                pFEVar->confirmBox = FE_CONFIRM_AVAIL;
                pItem->state[pItem->currState].a = 0;
                if (pItem->transText) {
                    pFEVar->pConfirmBoxTextItem = pItem;
                }
                goto addOnTop;
            case FE_SPECIAL_VIBRATION_OFF:
                if (pFEVar->pCurrentMenu->pOptions) {
                    if (pFEVar->pCurrentMenu->pOptions->numOptions > 1) {
                        if (bVibroActive) {
                            pFEVar->pCurrentMenu->currOption = 1;
                        } else {
                            pFEVar->pCurrentMenu->currOption = 0;
                        }
                        FESetCurrentOption(pFEVar->pCurrentMenu, true);
                    }
                }
                break;
            case FE_SPECIAL_LINKMODE_STD:
                if (!pFEVar->pCurrentMenu->pOptions) {
                    gGameDataVar.linkMode = FE_LINKMODE_STD;
                }
                break;
            case FE_SPECIAL_LINKMODE_COOP:
                if (!pFEVar->pCurrentMenu->pOptions || pFEVar->pCurrentMenu->pOptions->numOptions == 0) {
                    gGameDataVar.linkMode = FE_LINKMODE_COOP;
                }
                break;
            case FE_SPECIAL_LINKMODE_VS_1:
                if (!pFEVar->pCurrentMenu->pOptions || pFEVar->pCurrentMenu->pOptions->numOptions == 0) {
                    gGameDataVar.linkMode = FE_LINKMODE_VS_1;
                }
                break;
            case FE_SPECIAL_LINKMODE_VS_2:
                if (!pFEVar->pCurrentMenu->pOptions || pFEVar->pCurrentMenu->pOptions->numOptions == 0) {
                    gGameDataVar.linkMode = FE_LINKMODE_VS_2;
                }
                break;
            case FE_SPECIAL_CONTROLLER_1:
                if (!pFEVar->pCurrentMenu->pOptions || pFEVar->pCurrentMenu->pOptions->numOptions == 0) {
                    pFEVar->activePad = INPUT_PAD_1;
                }
                break;
            case FE_SPECIAL_CONTROLLER_1_ALWAYS:
                pFEVar->activePad = INPUT_PAD_1;
                break;
            case FE_SPECIAL_CONTROLLER_2:
                if (!pFEVar->pCurrentMenu->pOptions || pFEVar->pCurrentMenu->pOptions->numOptions == 0) {
                    pFEVar->activePad = INPUT_PAD_2;
                }
                break;
            case FE_SPECIAL_CONTROLLER_2_ALWAYS:
                pFEVar->activePad = INPUT_PAD_2;
                break;
            case FE_SPECIAL_CONTROLLER_ANY:
                pFEVar->activePad = INPUT_PAD_1;
                EB_Print("Controller ANY -> Controller 1 only!!.\n");
                break;
            case FE_SPECIAL_IPU_RIDER1:
                FESetMovieSize(&pItem->state[pItem->currState], 320.0f, 160.0f);
                pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[0];
                FEAddItemTask(FETaskRider1Movie, pItem);
                break;
            case FE_SPECIAL_IPU_RIDER2:
                FESetMovieSize(&pItem->state[pItem->currState], 320.0f, 160.0f);
                pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[1];
                FEAddItemTask(FETaskRider2Movie, pItem);
                break;
            case FE_SPECIAL_IPU_RIDER_CURRENT:
                if (!pItem->sparePads[0]) {
                    pItem->sparePads[0] = pItem->state[pItem->currState].a;
                }
                if (!pItem->pPrevState) {
                    pItem->state[pItem->currState].a = 0;
                }
                FESetMovieSize(&pItem->state[pItem->currState], 320.0f, 160.0f);
                pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[gGameDataVar.players[pFEVar->activePad].rider];
                FEAddItemTask(FETaskCurrentRiderMovie, pItem);
                break;
            case FE_SPECIAL_DISPLAY_CUP_MOVIE:
                {
                    s32 i;

                    pItem->state[pItem->currState].a = 0;
                    if (pItem->pPrevState) {
                        pItem->pPrevState->a = 0;
                    }
                    pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[2];
                    if (pItem->pPrevItem) {
                        pItem->pPrevItem->pSTX = pItem->pSTX;
                    }
                    if (gGameDataVar.linkMode == FE_LINKMODE_COOP) {
                        pFEVar->bCoopModeCupDisplay = true;
                    }
                    for (i = 0; i < 6; i++) {
                        FEUnloadMovie(&pFEVar->coopMovies[i]);
                    }
                }
                FEAddItemTask(FETaskCupMovie, pItem);
                break;
            case FE_SPECIAL_FREE_ENGINE_MOVIE:
                FESetMovieSize(&pItem->state[pItem->currState], 320.0f, 160.0f);
                pItem->state[pItem->currState].a = 0;
                pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[(gGameDataVar.players[pFEVar->activePad].rider + 1) & 1];
                if (pItem->pPrevItem) {
                    pItem->pPrevItem->pSTX = pItem->pSTX;
                    pItem->pPrevItem->state[pItem->pPrevItem->currState].a = 0;
                }
                FEAddItemTask(FETaskEngineMovie, pItem);
                break;
            case FE_SPECIAL_IPU_SHOP_LEFT:
                pFEVar->shop.ppItem[0] = pItem;
                pFEVar->shop.initPosX[0] = -128.0f;
                break;
            case FE_SPECIAL_IPU_SHOP_MIDDLE:
                pFEVar->shop.ppItem[1] = pItem;
                pFEVar->shop.initPosX[1] = 192.0f;
                FEShopInit(pFEVar->shop.bBuyMode);
                FEAddItemTask(FETaskShop, pItem);
                break;
            case FE_SPECIAL_IPU_SHOP_RIGHT:
                pFEVar->shop.ppItem[2] = pItem;
                pFEVar->shop.initPosX[2] = 512.0f;
                break;
            case FE_SPECIAL_CONFIG_ICON_X:
            case FE_SPECIAL_CONFIG_ICON_SQUARE:
            case FE_SPECIAL_CONFIG_ICON_CIRCLE:
            case FE_SPECIAL_CONFIG_ICON_TRI:
            case FE_SPECIAL_CONFIG_ICON_L1:
            case FE_SPECIAL_CONFIG_ICON_L2:
            case FE_SPECIAL_CONFIG_ICON_R1:
            case FE_SPECIAL_CONFIG_ICON_R2:
                if (!pFEVar->buttonConfig.iconItems.pItems[pItem->special - FE_SPECIAL_CONFIG_ICON_X]) {
                    pFEVar->buttonConfig.iconItems.pItems[pItem->special - FE_SPECIAL_CONFIG_ICON_X] = pItem;
                }
                break;
            case FE_SPECIAL_CONFIG_ICON_L3:
                if (!pFEVar->buttonConfig.iconItems.pItems[8]) {
                    pFEVar->buttonConfig.iconItems.pItems[8] = pItem;
                }
                break;
            case FE_SPECIAL_CONFIG_ICON_R3:
                if (!pFEVar->buttonConfig.iconItems.pItems[9]) {
                    pFEVar->buttonConfig.iconItems.pItems[9] = pItem;
                }
                break;
            case FE_SPECIAL_CONFIG_ACCEL:
            case FE_SPECIAL_CONFIG_FIRE:
            case FE_SPECIAL_CONFIG_TURBO:
            case FE_SPECIAL_CONFIG_REARVIEW:
            case FE_SPECIAL_CONFIG_WEAP_DOWN:
            case FE_SPECIAL_CONFIG_BRAKE_LEFT:
            case FE_SPECIAL_CONFIG_WEAP_UP:
            case FE_SPECIAL_CONFIG_BRAKE_RIGHT:
                if (!pFEVar->buttonConfig.legendItems.pItems[pItem->special - FE_SPECIAL_CONFIG_ACCEL]) {
                    pFEVar->buttonConfig.legendItems.pItems[pItem->special - FE_SPECIAL_CONFIG_ACCEL] = pItem;
                }
                break;
            case FE_SPECIAL_TRACKSELECT_1:
            case FE_SPECIAL_TRACKSELECT_2:
            case FE_SPECIAL_TRACKSELECT_3:
            case FE_SPECIAL_TRACKSELECT_4:
            case FE_SPECIAL_TRACKSELECT_5:
            case FE_SPECIAL_TRACKSELECT_6:
            case FE_SPECIAL_TRACKSELECT_7:
            case FE_SPECIAL_TRACKSELECT_8:
            case FE_SPECIAL_TRACKSELECT_9:
            case FE_SPECIAL_TRACKSELECT_10:
                gGameVar.level = pItem->special - FE_SPECIAL_TRACKSELECT_1 + 1;
                gGameVar.level = gCupLevelList[gGameVar.level - 1];
                if (pFEVar->bPracticeMode) {
                    pFEVar->ePrevPracticeMenu = pItem->special - FE_SPECIAL_TRACKSELECT_1 + FE_ENTRY_PRACTICE_TRK_1;
                    pFEVar->pPrevPracticeMenu = pFEVar->pCurrentMenu;
                }
                break;
            }
        } else {
            if (pItem->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[0] || pItem->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[1]
                    || pItem->pSTX == pFEVar->pCurrFrontEnd->pMovieBuffers[2]) {
                if (!pItem->sparePads[0]) {
                    pItem->sparePads[0] = pItem->state[pItem->currState].a;
                }
                FESetMovieSize(&pItem->state[pItem->currState], 320.0f, 160.0f);
                pItem->pSTX = pFEVar->pCurrFrontEnd->pMovieBuffers[gGameDataVar.players[pFEVar->activePad].rider];
                FEAddItemTask(FETaskCurrentRiderMovie, pItem);
            }
        }
    }
}

/*
================
FEProcessMenuLink

Opens the menu that a button leads to, from the current option or from the menu itself. A link for two players that isn't there is replaced by the
usual one. When the game options have been changed, triangle leads to their saving. Returns true if a menu was opened
================
*/
bool FEProcessMenuLink(s32 scanCode)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    s32 menuLink = 0;
    s32 newMenuIdx;

    if (pFEVar->bGameOptionsActive) {
        if (scanCode == INPUT_KEY_TRIANGLE) {
            if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_GAME_OPTIONS)) {
                if (memcmp(&gGameDataCopy, &gGameDataVar, sizeof(sGameDataClass)) != 0) {
                    FESwitchMenu(FEMenuEntry(FE_ENTRY_CONFIG_AUTO_SAVE));
                    return true;
                } else {
                    pFEVar->bGameOptionsActive = false;
                }
            }
        }
    }

    if (scanCode == INPUT_KEY_TRIANGLE) {
        if (pFEVar->pCurrentMenu->flags & FE_MENU_BACK_TO_PARENT) {
            if (pFEVar->pParentMenu) {
                EB_Print("Going back to parent menu\n");
                FESwitchMenu(pFEVar->pParentMenu);
                return true;
            }
        }
    }

    switch (scanCode) {
    case INPUT_KEY_CROSS:
        switch (gGameDataVar.linkMode) {
        case FE_LINKMODE_STD:
            menuLink = eX;
            break;
        case FE_LINKMODE_COOP:
            menuLink = eCoopX;
            break;
        case FE_LINKMODE_VS_1:
            menuLink = eVs1X;
            break;
        case FE_LINKMODE_VS_2:
            menuLink = eVs2X;
            break;
        default:
            menuLink = eX;
            break;
        }
        break;
    case INPUT_KEY_TRIANGLE:
        switch (gGameDataVar.linkMode) {
        case FE_LINKMODE_STD:
            menuLink = eTriangle;
            break;
        case FE_LINKMODE_COOP:
            menuLink = eCoopTriangle;
            break;
        case FE_LINKMODE_VS_1:
            menuLink = eVs1Triangle;
            break;
        case FE_LINKMODE_VS_2:
            menuLink = eVs2Triangle;
            break;
        default:
            menuLink = eX;
            break;
        }
        break;
    case INPUT_KEY_UP:
        menuLink = eUp;
        break;
    case INPUT_KEY_DOWN:
        menuLink = eDown;
        break;
    case INPUT_KEY_LEFT:
        menuLink = eLeft;
        break;
    case INPUT_KEY_RIGHT:
        menuLink = eRight;
        break;
    case INPUT_KEY_SQUARE:
        menuLink = eSquare;
        break;
    case INPUT_KEY_CIRCLE:
        menuLink = eCircle;
        break;
    case INPUT_KEY_START:
        menuLink = eStart;
        break;
    case INPUT_KEY_SELECT:
        menuLink = eSelect;
        break;
    }

tryAgain:
    if (pMenu->pOptions && scanCode == INPUT_KEY_CROSS) {
        if (pMenu->pOptions->numOptions > 0 && pFEVar->confirmBox != FE_CONFIRM_AVAIL) {
            u32 piece = 0;
            u8 link; // our name

            do {
                link = pMenu->pOptions->options[pMenu->currOption].pItem[piece]->links[menuLink];
                if (link != 255) {
                    FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[link]);
                    return true;
                }
                piece++;
            } while (piece < pMenu->pOptions->options[pMenu->currOption].numPieces);
        }
    }

    newMenuIdx = pMenu->links[menuLink];
    if (newMenuIdx != 255) {
        FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[newMenuIdx]);
        return true;
    }

    if (menuLink == eCoopX) {
        menuLink = eX;
        goto tryAgain;
    }

    if (menuLink == eVs1X) {
        menuLink = eX;
        goto tryAgain;
    }

    if (menuLink == eVs2X) {
        menuLink = eX;
        goto tryAgain;
    }

    if (menuLink == eCoopTriangle) {
        menuLink = eTriangle;
        goto tryAgain;
    }

    if (menuLink == eVs1Triangle) {
        menuLink = eTriangle;
        goto tryAgain;
    }

    if (menuLink == eVs2Triangle) {
        menuLink = eTriangle;
        goto tryAgain;
    }

    return false;
}

/*
================
FESpecialDirection

Works on a press to the left or right on the current option, when the option is a special one: the pad changes a setting there. overRide stands for
the option's own kind when it isn't FE_SPECIAL_NOTSPECIAL. Returns true if the press was used up. After a change in the debug menu its texts are
made anew
================
*/
bool FESpecialDirection(s32 scanCode, s8 option, eFESpecials overRide)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    eFESpecials special = FE_SPECIAL_NOTSPECIAL;
    sFEItem *pItem = NULL;
    u16 pieces;
    u16 i;
    bool bOverRide;
    bool bNewDebugMenu = false;
    bool bDidSpecial = false;

    if (overRide != FE_SPECIAL_NOTSPECIAL) {
        special = overRide;
        bOverRide = true;
    } else {
        bOverRide = false;
    }

    if (!bOverRide) {
        pieces = pMenu->pOptions->options[option].numPieces;
        for (i = 0; i < pieces; i++) {
            pItem = pMenu->pOptions->options[option].pItem[i];
            special = pItem->special;
            if (special != FE_SPECIAL_NOTSPECIAL) {
                break;
            }
        }

        if (special == FE_SPECIAL_NOTSPECIAL) {
            return false;
        }
    }

    pFEVar->bDPadRepeat = false;
    pFEVar->switchTime = TimerGet(&pFEVar->timer);
    FESetCurrentOption(pFEVar->pCurrentMenu, false);

    switch (special) {
    case FE_SPECIAL_DISPLAY_MAX_BIKES:
        if (scanCode == INPUT_KEY_RIGHT) {
            if (pFEVar->maxBikesTemp < 12) {
                pFEVar->maxBikesTemp++;
                pFEVar->bRefreshText = true;
            }
            bDidSpecial = true;
        } else if (scanCode == INPUT_KEY_LEFT) {
            if (pFEVar->maxBikesTemp > 6) {
                pFEVar->maxBikesTemp--;
                pFEVar->bRefreshText = true;
            }
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_DISPLAY_LANGUAGE:
        if (scanCode == INPUT_KEY_RIGHT) {
            if (pFEVar->languageTemp < LANGUAGE_SPANISH) {
                pFEVar->bRefreshText = true;
                pFEVar->languageTemp++;
            }
            bDidSpecial = true;
        } else if (scanCode == INPUT_KEY_LEFT) {
            if (pFEVar->languageTemp > LANGUAGE_ENGLISH) {
                pFEVar->bRefreshText = true;
                pFEVar->languageTemp--;
            }
            bDidSpecial = true;
        }

        switch (pFEVar->languageTemp) {
        case LANGUAGE_ENGLISH:
            pItem->transText = 174;
            break;
        case LANGUAGE_FRENCH:
            pItem->transText = 237;
            break;
        case LANGUAGE_GERMAN:
            pItem->transText = 238;
            break;
        case LANGUAGE_ITALIAN:
            pItem->transText = 239;
            break;
        case LANGUAGE_SPANISH:
            pItem->transText = 240;
            break;
        }
        break;
    case FE_SPECIAL_DISPLAY_CAMERAVIEW:
        if (scanCode == INPUT_KEY_RIGHT) {
            pFEVar->defCameraTemp = (pFEVar->defCameraTemp + 2) & 3;
            pFEVar->bRefreshText = true;
            bDidSpecial = true;
        } else if (scanCode == INPUT_KEY_LEFT) {
            pFEVar->defCameraTemp = (pFEVar->defCameraTemp + 2) & 3;
            pFEVar->bRefreshText = true;
            bDidSpecial = true;
        }

        switch (pFEVar->defCameraTemp) {
        case CAMERA_MODE_CHASE_COCKPIT:
            pItem->transText = 234;
            break;
        case CAMERA_MODE_CHASE_FAR:
            pItem->transText = 236;
            break;
        }
        break;
    case FE_SPECIAL_D_WEAPONAI:
        if (scanCode == INPUT_KEY_RIGHT) {
            gGameVar.bWeaponAI = !gGameVar.bWeaponAI;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_LEFT) {
            gGameVar.bWeaponAI = !gGameVar.bWeaponAI;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_D_TRIGGERMASKS:
        if (scanCode == INPUT_KEY_RIGHT) {
            pFEVar->bTriggerMasks = !pFEVar->bTriggerMasks;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_LEFT) {
            pFEVar->bTriggerMasks = !pFEVar->bTriggerMasks;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_D_REPLAY1LAP:
        if (scanCode == INPUT_KEY_RIGHT) {
            pFEVar->bReplayAfterOneLap = !pFEVar->bReplayAfterOneLap;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_LEFT) {
            pFEVar->bReplayAfterOneLap = !pFEVar->bReplayAfterOneLap;
            bNewDebugMenu = true;
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_D_PLAYERS:
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.numPlayers < 2) {
            gGameVar.numPlayers++;
            if (gGameVar.numPlayers > gGameVar.numBikes) {
                gGameVar.numBikes = gGameVar.numPlayers;
            }
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.numPlayers > 0) {
            gGameVar.numPlayers--;
            bNewDebugMenu = true;
        }
        break;
    case FE_SPECIAL_D_BIKES:
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.numBikes < 12) {
            gGameVar.numBikes++;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.numBikes > MAX(1, gGameVar.numPlayers)) {
            gGameVar.numBikes--;
            bNewDebugMenu = true;
        }
        break;
    case FE_SPECIAL_D_TRACK:
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.level < 10) {
            gGameVar.level++;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.level > 1) {
            gGameVar.level--;
            bNewDebugMenu = true;
        }
        break;
    case FE_SPECIAL_D_RACETYPE:
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.raceType < RACE_TYPE_DEATHMATCH) {
            gGameVar.raceType++;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.raceType > RACE_TYPE_PRACTICE_RACE) {
            gGameVar.raceType--;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_D_GAMETYPE:
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.gameType < GAME_TYPE_VERSUS) {
            gGameVar.gameType++;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.gameType > GAME_TYPE_STD) {
            gGameVar.gameType--;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        break;
    case FE_SPECIAL_D_BIKEMODEL:
        if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
            bDidSpecial = true;
        }
        if (scanCode == INPUT_KEY_RIGHT && gGameVar.bikeModel < 15) {
            gGameVar.bikeModel++;
            gGameDataVar.players[0].engineNumber = gGameDataVar.players[1].engineNumber = gGameVar.bikeModel;
            bNewDebugMenu = true;
        }
        if (scanCode == INPUT_KEY_LEFT && gGameVar.bikeModel > 0) {
            gGameVar.bikeModel--;
            gGameDataVar.players[0].engineNumber = gGameDataVar.players[1].engineNumber = gGameVar.bikeModel;
            bNewDebugMenu = true;
        }
        break;
    }

    if (bNewDebugMenu) {
        FESpecialActivated(0, FE_SPECIAL_D_SETDEF);
        bDidSpecial = bNewDebugMenu;
        FEUnloadText(false);
        FECreateText(pFEVar->pCurrentMenu);
    }

    return bDidSpecial;
}

/*
================
FEProcessMenuPress

Moves to the option before or behind the current one, unless a special option has a use for the press. In the main menu and the game options the
entries for two players are left out as long as there is no second pad. Returns true if the press was used up
================
*/
bool FEProcessMenuPress(s32 scanCode)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;

    if (pMenu->pOptions) {
        if (pMenu->pOptions->numOptions >= 2) {
            s8 prevOption = pMenu->currOption;
            bool newOption = true;

            if (FESpecialDirection(scanCode, prevOption, FE_SPECIAL_NOTSPECIAL)) {
                return true;
            }

            if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_AUDIO_OPTIONS)) {
                if (scanCode == INPUT_KEY_LEFT || scanCode == INPUT_KEY_RIGHT) {
                    return false;
                }
            }

tryAgain:
            switch (scanCode) {
            case INPUT_KEY_UP:
            case INPUT_KEY_LEFT:
                pMenu->currOption = (pMenu->currOption - 1 + pMenu->pOptions->numOptions) % pMenu->pOptions->numOptions;
                break;
            case INPUT_KEY_RIGHT:
            case INPUT_KEY_DOWN:
                pMenu->currOption = (pMenu->currOption + 1 + pMenu->pOptions->numOptions) % pMenu->pOptions->numOptions;
                break;
            default:
                newOption = false;
                break;
            }

            if (newOption) {
                pFEVar->bPad2Option = false;

                if (((pMenu->currOption == 1 || pMenu->currOption == 3) && pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU))
                        || (pMenu->currOption == 1 && pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_GAME_OPTIONS))) {
                    pFEVar->bPad2Option = true;
                    if (!pFEVar->bPadPresent[1]) {
                        goto tryAgain;
                    }
                }

                FESetCurrentOption(pMenu, false);
                FESpecialUnHighlighted(prevOption, FE_SPECIAL_NOTSPECIAL);
                FESpecialHighlighted(pMenu->currOption, FE_SPECIAL_NOTSPECIAL);
                pFEVar->bDPadRepeat = false;
                return true;
            }
        }
    }

    return false;
}

/*
================
FEPlaySfx

Plays one of the menus' sounds
================
*/
void FEPlaySfx(u8 soundIdx)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (soundIdx < pFEVar->pCurrFrontEnd->numSounds) {
        SfxPlay(pFEVar->pCurrFrontEnd->pSounds[soundIdx] >> 2, 255, 15, 15, 256, 0x1000, 0);
    }
}

/*
================
FEProcessButtonSFX

Plays the sounds that a menu has for a button. A front end without sounds of its own takes the usual ones. pMenu may be NULL for the current menu
================
*/
void FEProcessButtonSFX(s32 scanCode, sFEMenu *pMenu)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    if (!pMenu) {
        pMenu = pFEVar->pCurrentMenu;
    }

    switch (scanCode) {
    case INPUT_KEY_TRIANGLE:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eTriangle) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[62], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    case INPUT_KEY_CROSS:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eX) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[63], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    case INPUT_KEY_SELECT:
    case INPUT_KEY_START:
    case INPUT_KEY_SQUARE:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eSquare || pMenu->sfxItems[i].button == eStart
                    || pMenu->sfxItems[i].button == eSelect) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[63], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    case INPUT_KEY_CIRCLE:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eCircle) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[63], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    case INPUT_KEY_UP:
    case INPUT_KEY_LEFT:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eUp || pMenu->sfxItems[i].button == eLeft) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[64], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    case INPUT_KEY_RIGHT:
    case INPUT_KEY_DOWN:
        for (i = 0; i < 8; i++) {
            if (pMenu->sfxItems[i].button == eDown || pMenu->sfxItems[i].button == eRight) {
                if (pFEVar->pCurrFrontEnd->numSounds) {
                    SfxPlay(pFEVar->pCurrFrontEnd->pSounds[pMenu->sfxItems[i].sfxNum] >> 2, 255, 15, 15, 256, 0x1000, 0);
                } else {
                    SfxPlay(gXGSfxVar.vags[64], 255, 15, 15, 256, 0x1000, 0);
                }
            }
        }
        break;
    }
}

/*
================
FEProcessButton

Does what a button of the active pad asks for: opens another menu, does what a special option stands for, or moves to another option, with the sound
for it
================
*/
void FEProcessButton(eInputPad pad, s32 scanCode)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (pad != pFEVar->activePad) {
        return;
    }

    switch (scanCode) {
    case INPUT_KEY_SELECT:
    case INPUT_KEY_START:
    case INPUT_KEY_TRIANGLE:
    case INPUT_KEY_CIRCLE:
    case INPUT_KEY_SQUARE:
        if (FEProcessMenuLink(scanCode)) {
            FEProcessButtonSFX(scanCode, pFEVar->pPrevMenu);
        }
        break;
    case INPUT_KEY_CROSS:
        if (!pFEVar->bLinkXLocked && FESpecialActivated(scanCode, FE_SPECIAL_NOTSPECIAL)) {
            if (FEProcessMenuLink(scanCode)) {
                FEProcessButtonSFX(scanCode, pFEVar->pPrevMenu);
            } else {
                if (pFEVar->isDoing == FE_TODO_PAUSE || pFEVar->isDoing == FE_TODO_PAUSENOR) {
                    SfxPlay(gXGSfxVar.vags[63], 255, 15, 15, 256, 0x31000, 0);
                } else {
                    FEPlaySfx(2);
                }
            }
        } else if (pFEVar->bLinkXLocked) {
            if (!pFEVar->bRiderSelect1 && !pFEVar->bRiderSelect2) {
                FEPlaySfx(2);
            }
        }
        break;
    case INPUT_KEY_UP:
    case INPUT_KEY_RIGHT:
    case INPUT_KEY_DOWN:
    case INPUT_KEY_LEFT: {
        bool bDoneSFX = false;

        if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN || pFEVar->confirmBox == FE_CONFIRM_NONE) {
            if (FEProcessMenuPress(scanCode)) {
                FEProcessButtonSFX(scanCode, pFEVar->pPrevMenu);
                bDoneSFX = true;
            }
        }

        if (FEProcessMenuLink(scanCode)) {
            if (!bDoneSFX) {
                FEProcessButtonSFX(scanCode, pFEVar->pPrevMenu);
            }
        }
        break;
    }
    }
}

/*
================
FEProcessInput

Looks for a button on both pads and passes on the first one. While the memory card is in use only its two questions are answered in this way. Start
ends the pause menu
================
*/
void FEProcessInput(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    eInputPad pad;
    s32 code;

    if (pFEVar->memCardInfo.bMemCardSystemActive) {
        if (pFEVar->pCurrentMenu != FEMenuEntry(FE_ENTRY_MSGBOX_CONFIRMLOAD)
                && pFEVar->pCurrentMenu != FEMenuEntry(FE_ENTRY_MSGBOX_MC_YESNO)) {
            return;
        }
    }

    if (pFEVar->isDoing == FE_TODO_PAUSE || pFEVar->isDoing == FE_TODO_PAUSENOR) {
        if (InputHit(pFEVar->activePad, INPUT_KEY_START)) {
            pFEVar->toDoNEW = FE_TODO_GAME;
        }
    }

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        for (code = 0; code < 16; code++) {
            if (InputHit(pad, code)) {
                FEProcessButton(pad, code);
                return;
            }
        }
    }
}

/*
================
FETimeBar

Draws a bar at the upper edge of the screen. It would be as wide as the screen for 16.6 milliseconds, the time of one picture
================
*/
void FETimeBar(s32 ms)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sVec2 verts[4];
    sDMAblock *pBlock;
    f32 width;

    width = (f32) ms * (640.0f / 16.6f);
    verts[0].x = 0.0f;
    verts[0].y = 5.0f;
    verts[1].x = width;
    verts[1].y = 5.0f;
    verts[2].x = 0.0f;
    verts[2].y = 0.0f;
    verts[3].x = width;
    verts[3].y = 0.0f;

    XChangeToPipeLine(&gSpritePipe);
    pBlock = DMAOpen(16, 0);
    DMAFontSetTestMode(pBlock, 0x7000F);
    DMAFontSetClampMode(pBlock, 5);
    DMAFontSetBlendMode(pBlock, 0, 1, 0, 1, 0);
    DMAFontSetTexture(pBlock, pFEVar->pCurrFrontEnd->ppMenus[0]->ppItems[0]->pSTX);
    DMAFontSetPosition(pBlock, -320.0f, -128.0f, 10.1f);
    DMAFontSetColour(pBlock, floorf(width / 5.0f), 86.0f, 0.0f, 128.0f);
    DMAHUDSetSprite(pBlock, verts);
    DMAClose(pBlock);
    DMASendBlock(pBlock);
}

/*
================
FEUnloadCupMovies

Removes the films of all cups. With bBlockUntilFree it waits for the files that are still being read
================
*/
void FEUnloadCupMovies(bool bBlockUntilFree)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 speedClass;
    s32 cup;

    for (speedClass = 0; speedClass < 4; speedClass++) {
        for (cup = 0; cup < 4; cup++) {
            if (bBlockUntilFree) {
                while (!FEUnloadMovie(&pFEVar->cupMovies[speedClass][cup])) {
                    FMProcessQueue();
                }
            } else {
                FEUnloadMovie(&pFEVar->cupMovies[speedClass][cup]);
            }
        }
    }
}

/*
================
FEUnloadMovie

Stops a film and gives back its memory. Returns false as long as its file is still being read
================
*/
bool FEUnloadMovie(sFEMovie *pMov)
{
    if (pMov->fileStatusFirstFrame == 0 && pMov->fileStatusAllFrames == 0) {
        return true;
    }

    if ((pMov->fileStatusFirstFrame & FM_READ_DONE) || (pMov->fileStatusAllFrames & FM_READ_DONE)) {
        if (pMov->playStatus != FE_MOV_INACTIVE) {
            MpegFreeMovie(pMov->movieNum);
        }
    }

    if ((pMov->fileStatusFirstFrame & FM_READ_QUEUED) && !(pMov->fileStatusFirstFrame & FM_READ_DONE)) {
        return false;
    }

    if ((pMov->fileStatusAllFrames & FM_READ_QUEUED) && !(pMov->fileStatusAllFrames & FM_READ_DONE)) {
        return false;
    }

    if ((pMov->fileStatusFirstFrame & FM_READ_DONE) || (pMov->fileStatusAllFrames & FM_READ_DONE)) {
        MemBlockFree((memHandle *) &pMov->IPUData);
        pMov->IPUData = NULL;
        pMov->pSTX = NULL;
        pMov->playStatus = FE_MOV_INACTIVE;
        pMov->fileStatusAllFrames = 0;
        pMov->fileStatusFirstFrame = 0;
        return true;
    }

    if ((pMov->fileStatusFirstFrame & FM_READ_FAILED) || (pMov->fileStatusAllFrames & FM_READ_FAILED)) {
        if (pMov->IPUData != NULL) {
            MemBlockFree((memHandle *) &pMov->IPUData);
        }
    }

    return true;
}

/*
================
FEInitText

Puts the texts of the menu to where their items stand and gives them the items' colours
================
*/
void FEInitText(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 i;
    sFEItemState *pIS;

    for (i = 0; i < 100; i++) {
        if (pFEVar->pTextItem[i]) {
            if (pFEVar->pTextItem[i]->pFontStr) {
                pIS = &pFEVar->pTextItem[i]->state[pFEVar->pTextItem[i]->currState];

                FontStrUpdatePos(pFEVar->pTextItem[i]->pFontStr, pIS->vert[0].x - 320.0f,
                        pIS->vert[0].y - 128.0f + MIN(MAX(pFEVar->pTextItem[i]->fontNum - 1, 0), 2));
                FontStrUpdateCol(pFEVar->pTextItem[i]->pFontStr, (pIS->a << 24) + (pIS->r << 16) + (pIS->g << 8) + pIS->b);
            }
        }
    }
}

/*
================
FEUnloadText

Removes the texts of a menu. With keepNeeded an item that the next menu has, too, hands its text on to it
================
*/
void FEUnloadText(bool keepNeeded)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 i;

    if (!keepNeeded) {
        pFEVar->bRefreshText = false;
    }

    for (i = 0; i < 100; i++) {
        if (pFEVar->pTextItem[i]) {
            if (pFEVar->pTextItem[i]->pFontStr) {
                if (!keepNeeded || !pFEVar->pTextItem[i]->pPrevItem) {
                    FontStrDelete(&pFEVar->pTextItem[i]->pFontStr);
                } else {
                    pFEVar->pTextItem[i]->pPrevItem->pFontStr = pFEVar->pTextItem[i]->pFontStr;
                    pFEVar->pTextItem[i]->pFontStr = NULL;
                    pFEVar->pTextItem[i] = pFEVar->pTextItem[i]->pPrevItem;
                }
            }
        }
    }
}

/*
================
FEItemVisible

Returns true if one of an item's corners, or its centre, is on the screen
================
*/
bool FEItemVisible(sFEItemState *pIS)
{
    if ((pIS->vert[0].x >= 0.0f && pIS->vert[0].x <= 640.0f && pIS->vert[0].y >= 0.0f && pIS->vert[0].y <= 256.0f)
            || (pIS->vert[1].x >= 0.0f && pIS->vert[1].x <= 640.0f && pIS->vert[1].y >= 0.0f && pIS->vert[1].y <= 256.0f)
            || (pIS->vert[2].x >= 0.0f && pIS->vert[2].x <= 640.0f && pIS->vert[2].y >= 0.0f && pIS->vert[2].y <= 256.0f)
            || (pIS->vert[3].x >= 0.0f && pIS->vert[3].x <= 640.0f && pIS->vert[3].y >= 0.0f && pIS->vert[3].y <= 256.0f)) {
        return true;
    } else {
        sVec2 center = { 0 };
        s32 i;

        for (i = 0; i < 4; i++) {
            center.x += pIS->vert[i].x;
            center.y += pIS->vert[i].y;
        }

        center.x /= 4.0f;
        center.y /= 4.0f;

        if (center.x >= 0.0f && center.x <= 640.0f && center.y >= 0.0f && center.y <= 256.0f) {
            return true;
        }
    }

    return false;
}

/*
================
FECreateText

Makes the texts of a menu ready for drawing. Texts that can't be seen are left out, unless they belong to a special item or change their state
================
*/
void FECreateText(sFEMenu *pMenu)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEItem *pItem;
    sFEItemState *pState;
    u32 item;
    u32 textIdx = 0; // our name

    memset(pFEVar->pTextItem, 0, sizeof(pFEVar->pTextItem));

    for (item = 0; item < pMenu->numItems; item++) {
        pItem = pMenu->ppItems[item];
        pState = &pItem->state[pItem->currState];

        if (pItem->transText > 0 && pItem->transText < 12345) {
            if (pItem->numStates < 2) {
                if (pState->a < 4 && !pItem->pPrevItem && !pItem->special) {
                    continue;
                }

                if (!pItem->special && !FEItemVisible(pState)) {
                    continue;
                }
            }

            pFEVar->pTextItem[textIdx] = pItem;
            if (!pItem->pFontStr) {
                FontSetColour((pState->a << 24) + (pState->r << 16) + (pState->g << 8) + pState->b);
                FontSetJustify(pItem->fontJustify);
                FontSetScissor(pItem->flags & 2);

                if (strlen((char *) gLanguageVar.pLanguage->ppStringTable[pItem->transText]) > 100) {
                    FontSetScissor(true);
                } else {
                    FontSetScissor(false);
                }

                if (pState->vert[0].x < pState->vert[1].x) {
                    FontSetBox(pState->vert[0].x - 320.0f, pState->vert[0].y - 128.0f,
                            pState->vert[1].x - 320.0f, pState->vert[2].y - 128.0f);

                    if (pItem->transText >= 417 && pItem->transText <= 420) {
                        gFontVar.bFrontEndActive = false;
                        FESetFont(pItem->fontNum);
                        gFontVar.bFrontEndActive = true;
                    } else {
                        FESetFont(pItem->fontNum);
                    }

                    pItem->pFontStr = FontStrCreate(pState->vert[0].x, pState->vert[0].y, LanguageGetText(pItem->transText));
                    pItem->yExtent = gFontVar.yExtent;
                } else {
                    gFontVar.bError = true;
                }

                if (gFontVar.bError) {
                    char debugOut[64];

                    gFontVar.bError = false;
                    pItem->pFontStr = NULL;
                    strncpy(debugOut, (char *) LanguageGetText(pItem->transText), 50);
                    debugOut[50] = '\0';
                    EB_Print("Item %d skipped a text box... not zapped though\n(%s...).\n", item, debugOut);
                } else {
                    pItem->pFontStr->x = pState->vert[0].x - 640.0f;
                    pItem->pFontStr->y = pState->vert[0].y - 128.0f;
                }
            }
            textIdx++;
        }
    }

    FontSetScissor(false);
}

/*
================
FEControllerButtonDefaults

Gives the actions of a player's pad their usual buttons
================
*/
void FEControllerButtonDefaults(sFEControllerConfig *pConfig)
{
    pConfig->config[0] = INPUT_KEY_CROSS;
    pConfig->config[1] = INPUT_KEY_SQUARE;
    pConfig->config[2] = INPUT_KEY_CIRCLE;
    pConfig->config[3] = INPUT_KEY_TRIANGLE;
    pConfig->config[4] = INPUT_KEY_L1;
    pConfig->config[5] = INPUT_KEY_L2;
    pConfig->config[6] = INPUT_KEY_R1;
    pConfig->config[7] = INPUT_KEY_R2;
}

/*
================
FrontEndMainInit

Sets the menus up, once, when the game starts
================
*/
void FrontEndMainInit(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    pFEVar->nextEntry = FE_ENTRY_PRESS_START;

    pFEVar->bTriggerMasks = false;
    pFEVar->bReplayAfterOneLap = false;

    GameDataInit();
    FESetGameControlsFromGameDataVar(1);
    FESetGameControlsFromGameDataVar(2);

    pFEVar->musicChannels = gGameDataVar.audio.musicChannels;
    pFEVar->VolumeMusic = gXGMusicVar.userVol;
    pFEVar->VolumeSFX = gXGSfxVar.userVol;

    pFEVar->maxBikesTemp = gGameDataVar.maxBikes;
    pFEVar->defCameraTemp = CAMERA_MODE_CHASE_FAR;

    pFEVar->gameInfo.bQualified = false;
    pFEVar->gameInfo.positionRequired = 0;
    pFEVar->gameInfo.raceReward = 1234;
    pFEVar->gameInfo.timeTrialReward = 1235;
    pFEVar->gameInfo.toWinLeague = 1236;
    pFEVar->gameInfo.lastRaceSpeedClass = 0;
    pFEVar->gameInfo.lastRaceLeagueTrack = 0;
    pFEVar->gameInfo.lastRaceLeague = 0;

    pFEVar->bScalePauseMenu = true;
    pFEVar->bFirstTimeEntry = true;
    pFEVar->bCheats = false;

    pFEVar->shop.bActive = false;
    pFEVar->shop.bItemAvailable = false;
    pFEVar->shop.bSFXPlaying = false;

    pFEVar->screenAdjustX = pFEVar->screenAdjustY = 0;

    pFEVar->bCheatMsgOnScreen = false;
    pFEVar->bUnlockTracks = false;

    pFEVar->tweaks.movieWidth = 320.0f;
    pFEVar->tweaks.movieHeight = 160.0f;

    pFEVar->tweaks.textAntiAliasX = 0.3f;
    pFEVar->tweaks.textAntiAliasY = 0.5f;

    pFEVar->tweaks.textAntiAliasAlpha1 = 128.0f;
    pFEVar->tweaks.textAntiAliasAlpha2 = 30.0f;

    pFEVar->tweaks.fullScreenAntiAliasAlpha = 32;

    pFEVar->ePrevPracticeMenu = FE_ENTRY_PRACTICE_TRK_1;

    pFEVar->bPAL = false;
}

/*
================
FEMemCardSystemTerm

Ends the work with the memory card
================
*/
void FEMemCardSystemTerm(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    EB_Print("MC: Terminating Mem Card System!\n");
    pFEVar->memCardInfo.bConfirmMsg = false;
    pFEVar->memCardInfo.bMemCardSystemActive = false;
}

/*
================
FEMemCardSystemInit

Begins the work with the memory card; mode tells what is saved or loaded. Notes the menu that comes afterwards and the one to go back to
================
*/
void FEMemCardSystemInit(eLoadSaveMode mode)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFELoadSave *pMCI = &pFEVar->memCardInfo;

    pFEVar->memCardInfo.bMemCardSystemActive = true;
    pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[263];

    switch (mode) {
    case LOADSAVE_MODE_CONFIG_SAVE:
    case LOADSAVE_MODE_CONFIG_LOAD:
        pMCI->pNextMenu = pFEVar->pParentMenu;
        pMCI->pPrevMenu = pFEVar->pPrevMenu;
        break;
    case LOADSAVE_MODE_GAME_SAVE:
        pMCI->pNextMenu = FEMenuEntry(FE_ENTRY_RIDER_STATUS1);
        pMCI->pPrevMenu = pFEVar->pPrevMenu;
        break;
    case LOADSAVE_MODE_GAME_LOAD:
        pMCI->pNextMenu = FEMenuEntry(FE_ENTRY_RIDER_STATUS1);
        pMCI->pPrevMenu = pFEVar->pCurrentMenu;
        break;
    case LOADSAVE_MODE_GAME_VERSUS_LOAD:
        if (gLoadSaveVar.loadSaveInfo.playerNum == 0) {
            pMCI->pNextMenu = FEMenuEntry(FE_ENTRY_VS_P2_LOAD);
            pMCI->pPrevMenu = pFEVar->pPrevMenu;
        } else if (gLoadSaveVar.loadSaveInfo.playerNum == 1) {
            pMCI->pNextMenu = FEMenuEntry(FE_ENTRY_VERSUS_MAIN);
            pMCI->pPrevMenu = pFEVar->pPrevMenu;
        }
        break;
    }

    pMCI->mode = mode;

    EB_Print("MC: Activating Mem Card System!\n");

    LoadSaveInit(mode);
}

/*
================
FEDisplayMemCardFilename

Writes the name of a saved game into an item, and whether it is a game of one player or of a team. File -1 is the new one when something is saved
================
*/
void FEDisplayMemCardFilename(s8 fileNum, sFEItem *pItem)
{
    sLoadSaveInfo *pLSI = &gLoadSaveVar.loadSaveInfo;
    char pFilename[32];
    sLoadSaveCardInfo *pCard;
    s32 fontNum = 1;
    bool bCoopFile;
    bool bDisplayType = false;

    if (pLSI->cardSelected == CARD_NONE) {
        return;
    }

    if (gFrontEndVar.menuAlpha < 64) {
        return;
    }

    pCard = &pLSI->cardInfo[pLSI->cardSelected];
    bCoopFile = pCard->multi[fileNum];

    if (fileNum < pCard->entriesFound && fileNum >= 0 && gLoadSaveVar.loadSaveMode != LOADSAVE_MODE_CONFIG_SAVE) {
        bDisplayType = true;
    }

    pFilename[0] = '\0';
    if (pCard->cardStatus == CARD_UNFORMATTED) {
        if (fileNum == -1) {
            strcpy(pFilename, (char *) LanguageGetText(462));
            fontNum = 0;
        }
    } else if (pCard->cardStatus == CARD_OKAY) {
        if (pCard->bDirectoryRead) {
            if (fileNum == -1) {
                if (gFrontEndVar.memCardInfo.mode == LOADSAVE_MODE_GAME_SAVE || gFrontEndVar.memCardInfo.mode == LOADSAVE_MODE_CONFIG_SAVE) {
                    if (pCard->bFreeSpace) {
                        strcpy(pFilename, (char *) LanguageGetText(440));
                    } else if (pCard->entriesFound == 0) {
                        strcpy(pFilename, (char *) LanguageGetText(441));
                    }
                } else {
                    pFilename[0] = '\0';
                }
            } else if (fileNum < -1) {
                pFilename[0] = '\0';
            } else if (fileNum < pCard->entriesFound) {
                strncpy(pFilename, pCard->entryNames[fileNum], 8);
                pFilename[8] = '\0';
            }
        }
    }

    if (pFilename[0] != '\0') {
        if (pItem->sparePads[0] == 1) {
            FontSetColour(((gFrontEndVar.menuAlpha >> 1) << 24) | 0xFFFFFF);
        } else {
            FontSetColour(gFrontEndVar.menuAlpha << 24);
        }

        if (fontNum == 0) {
            gFontVar.bFrontEndActive = false;
        }
        FEFontPrintItemNoColour(&pItem->state[pItem->currState], fontNum, FONT_JUSTIFY_CENTRE_BOTH, 1, pFilename);
        if (fontNum == 0) {
            gFontVar.bFrontEndActive = true;
        }

        if (bDisplayType) {
            if (bCoopFile) {
                sprintf(pFilename, (char *) LanguageGetText(510));
            } else {
                sprintf(pFilename, (char *) LanguageGetText(509));
            }

            if (pItem->sparePads[0] == 1) {
                FontSetColour(((gFrontEndVar.menuAlpha >> 2) << 24) | 0xFFFFFF);
            } else {
                FontSetColour((gFrontEndVar.menuAlpha >> 1) << 24);
            }

            FEFontPrintItemNoColour(&pItem->state[pItem->currState], 2, FONT_JUSTIFY_CENTRE, 4, pFilename);
        }
    }
}

/*
================
FETaskMemCardFile0

Shows the saved game above the selected one
================
*/
void FETaskMemCardFile0(sFEItem *pItem)
{
    sFELoadSave *pMCI = &gFrontEndVar.memCardInfo;

    pItem->sparePads[0] = 1;
    FEDisplayMemCardFilename(pMCI->selectedFile - 1, pItem);
}

/*
================
FETaskMemCardFile1

Shows the selected saved game
================
*/
void FETaskMemCardFile1(sFEItem *pItem)
{
    sFELoadSave *pMCI = &gFrontEndVar.memCardInfo;

    pItem->sparePads[0] = 2;
    FEDisplayMemCardFilename(pMCI->selectedFile, pItem);
}

/*
================
FETaskMemCardFile2

Shows the saved game below the selected one
================
*/
void FETaskMemCardFile2(sFEItem *pItem)
{
    sFELoadSave *pMCI = &gFrontEndVar.memCardInfo;

    pItem->sparePads[0] = 1;
    FEDisplayMemCardFilename(pMCI->selectedFile + 1, pItem);
}

/*
================
FEMemCardSetFile

Chooses the file on which the screens of the memory card begin: the new one if there is room for a game, or if there are no settings yet, otherwise
the first one
================
*/
void FEMemCardSetFile(void)
{
    sFELoadSave *pMCI = &gFrontEndVar.memCardInfo;

    pMCI->selectedFile = 0;
    pMCI->selectedFileF = 0.0f;

    switch (pMCI->mode) {
    case LOADSAVE_MODE_GAME_SAVE:
        if (gLoadSaveVar.loadSaveInfo.cardSelected != CARD_NONE) {
            if (gLoadSaveVar.loadSaveInfo.cardInfo[gLoadSaveVar.loadSaveInfo.cardSelected].bFreeSpace) {
                pMCI->selectedFile = -1;
                pMCI->selectedFileF = -1.0f;
            } else {
                pMCI->selectedFile = 0;
                pMCI->selectedFileF = 0.0f;
            }
        }
        break;
    case LOADSAVE_MODE_CONFIG_SAVE:
        if (gLoadSaveVar.loadSaveInfo.cardSelected != CARD_NONE) {
            if (gLoadSaveVar.loadSaveInfo.cardInfo[gLoadSaveVar.loadSaveInfo.cardSelected].entriesFound == 0) {
                pMCI->selectedFile = -1;
                pMCI->selectedFileF = -1.0f;
                break;
            }
            pMCI->selectedFile = 0;
            pMCI->selectedFileF = 0.0f;
        }
        break;
    case LOADSAVE_MODE_CONFIG_LOAD:
        pMCI->selectedFile = 0;
        pMCI->selectedFileF = 0.0f;
        break;
    case LOADSAVE_MODE_GAME_LOAD:
        pMCI->selectedFile = 0;
        pMCI->selectedFileF = 0.0f;
        break;
    case LOADSAVE_MODE_GAME_VERSUS_LOAD:
        pMCI->selectedFile = 0;
        pMCI->selectedFileF = 0.0f;
        break;
    }
}

/*
================
FESetSlotString

Puts the number of the chosen slot into a text that names the other slot of the memory cards, in the language of the text
================
*/
void FESetSlotString(unsigned char *pString)
{
    unsigned char *pChar;
    char *pSlotName1 = NULL;
    char *pSlotName2 = NULL;
    u8 charIdx = 0;
    bool bFinished = false;

    switch (gGameDataVar.language) {
    case LANGUAGE_ENGLISH:
        pSlotName1 = "slot 1";
        pSlotName2 = "slot 2";
        charIdx = 5;
        break;
    case LANGUAGE_FRENCH:
        pSlotName1 = "No1";
        pSlotName2 = "No2";
        charIdx = 2;
        break;
    case LANGUAGE_GERMAN:
        pSlotName1 = "Steckplatz 1";
        pSlotName2 = "Steckplatz 2";
        charIdx = 11;
        break;
    case LANGUAGE_SPANISH:
        pSlotName1 = "memoria) 1";
        pSlotName2 = "memoria) 2";
        charIdx = 9;
        break;
    }

    while (!bFinished) {
        bFinished = true;
        if (gLoadSaveVar.loadSaveInfo.cardSelected == CARD_1) {
            if ((pChar = (unsigned char *) strstr((char *) pString, pSlotName2)) != NULL) {
                if (!strstr((char *) pString, pSlotName1)) {
                    pChar[charIdx] = '1';
                    bFinished = false;
                }
            }
        } else if (gLoadSaveVar.loadSaveInfo.cardSelected == CARD_2) {
            if ((pChar = (unsigned char *) strstr((char *) pString, pSlotName1)) != NULL) {
                if (!strstr((char *) pString, pSlotName2)) {
                    pChar[charIdx] = '2';
                    bFinished = false;
                }
            }
        }
    }
}

/*
================
FETaskMemCard

Works on the memory card screens in every frame: passes the buttons on to the loading and saving, shows the message and the menu for the step it has
reached, and chooses the file on the directory screens
================
*/
void FETaskMemCard(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = NULL;
    sFEMenu *pCurMenu = pFEVar->pCurrentMenu;
    sFELoadSave *pMCI = &pFEVar->memCardInfo;
    sLoadSaveInfo *pLSI = &gLoadSaveVar.loadSaveInfo;
    sLoadSaveCardInfo *pCard;
    bool bOnCorrectScreen = false;
    bool bOnDirectoryScreen = false;

    if (!pFEVar->memCardInfo.bConfirmMsg && InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
        pLSI->input |= LOADSAVE_INPUT_ACCEPT;
        if (!pMCI->bWaiting) {
            FEPlaySfx(1);
        }
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
        pLSI->input |= LOADSAVE_INPUT_BACK;
        if (!pMCI->bWaiting
                && pLSI->screen != LOADSAVE_CONFIG_LOAD_COMPLETED
                && pLSI->screen != LOADSAVE_CONFIG_SAVE_COMPLETED
                && pLSI->screen != LOADSAVE_FORMAT_FAILED
                && pLSI->screen != LOADSAVE_GAME_LOAD_COMPLETED
                && pLSI->screen != LOADSAVE_GAME_SAVE_COMPLETED
                && pLSI->screen != LOADSAVE_LOAD_FAILED
                && pLSI->screen != LOADSAVE_LOAD_SUCCESSFUL
                && pLSI->screen != LOADSAVE_SAVE_FAILED
                && pLSI->screen != LOADSAVE_SAVE_SUCCESSFUL
                && pLSI->screen != LOADSAVE_NO_CARDS
                && pLSI->screen != LOADSAVE_DUPLICATE_NAME
                && pLSI->screen != LOADSAVE_NO_SAVES_FOUND
                && pLSI->screen != LOADSAVE_NO_SAVES_BOTH_FOUND
                && pLSI->screen != LOADSAVE_NO_SPACE_CONFIG
                && pLSI->screen != LOADSAVE_NO_SPACE_GAME
                && pLSI->screen != LOADSAVE_NO_SPACE_BOTH_CONFIG
                && pLSI->screen != LOADSAVE_NO_SPACE_BOTH_GAME) {
            FEPlaySfx(3);
        }
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_UP)) {
        pLSI->input |= LOADSAVE_INPUT_CARD_1;
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_DOWN)) {
        pLSI->input |= LOADSAVE_INPUT_CARD_2;
    }

    LoadSaveProcess(pFEVar->frameCount);
    pLSI->input = 0;

    switch (pLSI->screen) {
    case LOADSAVE_CHECKING_CARDS:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[263];
        pMCI->bWaiting = true;
        break;
    case LOADSAVE_LOAD_SUCCESSFUL:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[287];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_SAVE_SUCCESSFUL:
        if (pFEVar->bGameOptionsActive) {
            pFEVar->bGameOptionsActive = false;
        }
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[284];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_CARDS:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[281];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SAVES_BOTH_FOUND:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[532];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SPACE_BOTH_CONFIG:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[531];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SPACE_BOTH_GAME:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[530];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_FORMATTING:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[243];
        pMCI->bWaiting = true;
        break;
    case LOADSAVE_DUPLICATE_NAME:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[282];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_SAVING:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[280];
        pMCI->bWaiting = true;
        break;
    case LOADSAVE_SAVE_FAILED:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[283];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_LOAD_FAILED:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[396];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_FORMAT_FAILED:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[278];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_LOAD_CONFIRM_Q:
        if (gLoadSaveVar.loadSaveInfo.cardSelected < 2
                && gLoadSaveVar.loadSaveInfo.cardInfo[gLoadSaveVar.loadSaveInfo.cardSelected].cardStatus == CARD_OKAY) {
            strcpy(pFEVar->memCardInfo.filename,
                    gLoadSaveVar.loadSaveInfo.cardInfo[gLoadSaveVar.loadSaveInfo.cardSelected].entryNames[pFEVar->memCardInfo.selectedFile]);
            pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[204];
            pMCI->bWaiting = false;
        }
        break;
    case LOADSAVE_CONFIG_SAVE_Q:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[397];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_CONFIG_OVERWRITE_Q:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[442];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_GAME_OVERWRITE_Q:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[475];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_FORMAT_Q:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[242];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NAME_INPUT:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[182];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_SCREEN_BACK:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[263];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_CONFIG_LOAD_Q:
        pMCI->pMessage = (char *) gLanguageVar.pLanguage->ppStringTable[289];
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_SCREEN_DIRECTORY:
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_CONFIG_LOAD_COMPLETED:
    case LOADSAVE_CONFIG_SAVE_COMPLETED:
    case LOADSAVE_GAME_LOAD_COMPLETED:
    case LOADSAVE_GAME_SAVE_COMPLETED:
        pMCI->pMessage = NULL;
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SAVES_FOUND:
        pMCI->pMessage = (char *) LanguageGetText(285);
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SPACE_CONFIG:
        pMCI->pMessage = (char *) LanguageGetText(529);
        pMCI->bWaiting = false;
        break;
    case LOADSAVE_NO_SPACE_GAME:
        pMCI->pMessage = (char *) LanguageGetText(528);
        pMCI->bWaiting = false;
        break;
    }

    if (pMCI->pMessage) {
        FESetSlotString((u8 *) pMCI->pMessage);
    }

    pFEVar->memCardInfo.bConfirmMsg = false;

    switch (pLSI->screen) {
    case LOADSAVE_CHECKING_CARDS:
    case LOADSAVE_NO_CARDS:
    case LOADSAVE_FORMATTING:
    case LOADSAVE_FORMAT_FAILED:
    case LOADSAVE_DUPLICATE_NAME:
    case LOADSAVE_SAVING:
    case LOADSAVE_SAVE_SUCCESSFUL:
    case LOADSAVE_SAVE_FAILED:
    case LOADSAVE_LOAD_SUCCESSFUL:
    case LOADSAVE_LOAD_FAILED:
    case LOADSAVE_NO_SAVES_FOUND:
    case LOADSAVE_NO_SAVES_BOTH_FOUND:
    case LOADSAVE_NO_SPACE_CONFIG:
    case LOADSAVE_NO_SPACE_GAME:
    case LOADSAVE_NO_SPACE_BOTH_CONFIG:
    case LOADSAVE_NO_SPACE_BOTH_GAME:
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_MSGBOX_WAIT))) {
            bOnCorrectScreen = true;
        }
        break;
    case LOADSAVE_SCREEN_DIRECTORY:
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1)) || pCurMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_2)) {
            bOnCorrectScreen = true;
        }
        break;
    case LOADSAVE_LOAD_CONFIRM_Q:
        pFEVar->memCardInfo.bConfirmMsg = true;
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_MSGBOX_CONFIRMLOAD))) {
            bOnCorrectScreen = true;
        }
        break;
    case LOADSAVE_FORMAT_Q:
    case LOADSAVE_CONFIG_SAVE_Q:
    case LOADSAVE_CONFIG_OVERWRITE_Q:
    case LOADSAVE_GAME_OVERWRITE_Q:
        pFEVar->memCardInfo.bConfirmMsg = true;
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_MSGBOX_MC_YESNO))) {
            bOnCorrectScreen = true;
        }
        break;
    case LOADSAVE_NAME_INPUT:
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_ENTER_FILENAME))) {
            bOnCorrectScreen = true;
            pFEVar->bInputPlayerName2 = false;
            pFEVar->bInputPlayerName1 = false;
        }
        break;
    case LOADSAVE_CONFIG_LOAD_Q:
        if (pCurMenu == (pMenu = FEMenuEntry(FE_ENTRY_MSGBOX_MC_YESNO))) {
            bOnCorrectScreen = true;
        }
        break;
    case LOADSAVE_SCREEN_BACK:
        pMenu = pMCI->pPrevMenu;
        bOnCorrectScreen = false;
        FEMemCardSystemTerm();
        break;
    case LOADSAVE_CONFIG_LOAD_COMPLETED:
    case LOADSAVE_CONFIG_SAVE_COMPLETED:
    case LOADSAVE_GAME_LOAD_COMPLETED:
    case LOADSAVE_GAME_SAVE_COMPLETED:
        pMenu = pMCI->pNextMenu;
        bOnCorrectScreen = false;
        FEMemCardSystemTerm();
        break;
    }

    if (!bOnCorrectScreen) {
        FESwitchMenu(pMenu);
    }

    if (pLSI->cardSelected != CARD_NONE) {
        pMenu = pFEVar->pCurrentMenu;
        if (pMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1)) {
            bOnDirectoryScreen = true;
            if (pMCI->selectedCard != CARD_1) {
                pMCI->selectedCard = CARD_1;
            }
        } else if (pMenu == FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_2)) {
            bOnDirectoryScreen = true;
            if (pMCI->selectedCard != CARD_2) {
                pMCI->selectedCard = CARD_2;
            }
        }

        pCard = &pLSI->cardInfo[pLSI->cardSelected];
        if (pMCI->selectedCard != pLSI->cardSelected) {
            pMCI->selectedCard = pLSI->cardSelected;
            switch (pMCI->selectedCard) {
            case CARD_NONE:
                break;
            case CARD_1:
                pMenu = FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_1);
                if (pFEVar->pCurrentMenu != pMenu) {
                    FESwitchMenu(pMenu);
                }
                break;
            case CARD_2:
                pMenu = FEMenuEntry(FE_ENTRY_MEM_CARD_DIR_2);
                if (pFEVar->pCurrentMenu != pMenu) {
                    FESwitchMenu(pMenu);
                }
                break;
            }
        }

        if (bOnDirectoryScreen && pFEVar->frac >= 1.0f) {
            if (pCard->cardStatus == CARD_OKAY && pCard->bDirectoryRead) {
                if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
                    // file -1 is a new one
                    if (pMCI->selectedFile > 0 || (pCard->bFreeSpace && pMCI->selectedFile >= 0)) {
                        pMCI->selectedFile--;
                        EB_Print("MC: Selected mem card file %d.\n", pMCI->selectedFile);
                        FEPlaySfx(0);
                    } else {
                        FEPlaySfx(2);
                    }
                } else if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
                    if (pMCI->selectedFile < pCard->entriesFound - 1) {
                        pMCI->selectedFile++;
                        EB_Print("MC: Selected mem card file %d.\n", pMCI->selectedFile);
                        FEPlaySfx(0);
                    } else {
                        FEPlaySfx(2);
                    }
                }
            }

            pLSI->selectionId = pMCI->selectedFile;
        }
    }
}

/*
================
FEPreProcessEntryPoints

Does what belongs to the menu that is about to be built: which films it uses, which of its links are locked, the team that its screen stands for.
The films of the other teams are removed when the team has changed
================
*/
void FEPreProcessEntryPoints(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    s32 currentTeam = gGameDataVar.players[pFEVar->activePad].team;
    s32 i;

    pFEVar->bTeamSelect = false;
    pFEVar->bDontUseCoopMovies = false;

    if (pMenu == FEMenuEntry(FE_ENTRY_RIDER_STATUS1)) {
        pFEVar->bDontUseCoopMovies = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RIDER_STATUS2)) {
        pFEVar->bDontUseCoopMovies = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_REWARD)) {
        pFEVar->bDontUseCoopMovies = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_SELECT)) {
        if (pFEVar->bGameOptionsActive) {
            pFEVar->bGameOptionsActive = false;
        }
        FEUnloadCupMovies(false);
        FEFreeShop(false, false);
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_1)) {
        pFEVar->currentDisplayedCupScreen = 0;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_2)) {
        pFEVar->currentDisplayedCupScreen = 1;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_3)) {
        pFEVar->currentDisplayedCupScreen = 2;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_LEAGUE_4)) {
        pFEVar->currentDisplayedCupScreen = 3;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_GAME_OPTIONS)) {
        // so that it can be put back
        if (!pFEVar->bGameOptionsActive) {
            gGameDataCopy = gGameDataVar;
            pFEVar->bGameOptionsActive = true;
        }
    } else if (pMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
        if (pFEVar->bGameOptionsActive) {
            pFEVar->bGameOptionsActive = false;
        }
        FEMemCardSystemTerm();
    } else if (pMenu == FEMenuEntry(FE_ENTRY_CREDITS)) {
        if (pFEVar->bPAL) {
            pMenu->links[eTriangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eCoopTriangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eVs1Triangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eVs2Triangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eCoopX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eVs1X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eVs2X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
            pMenu->links[eStart] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GENERAL_OPTIONS];
        } else {
            pMenu->links[eTriangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eCoopTriangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eVs1Triangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eVs2Triangle] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eCoopX] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eVs1X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eVs2X] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
            pMenu->links[eStart] = pFEVar->pCurrFrontEnd->pEntryPoints[FE_ENTRY_GAME_OPTIONS];
        }
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RIDER_SELECT1)) {
        pFEVar->bRiderSelect1 = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RIDER_SELECT2)) {
        pFEVar->bRiderSelect2 = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RACE_PRACTICE)) {
        pFEVar->bLinkXLocked = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_GAME_WINNER)) {
        pFEVar->bLinkXLocked = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RACE_STD_COOP)) {
        pFEVar->bLinkXLocked = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RACE_TIMETRIAL)) {
        pFEVar->bLinkXLocked = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_RACE_VERSUS)) {
        pFEVar->bLinkXLocked = true;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_BUTTON_CONFIG)) {
        FEAddItemTask(FETaskButtonConfig, NULL);
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_1)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 0;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_2)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 1;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_3)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 2;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_4)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 3;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_5)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 4;
    } else if (pMenu == FEMenuEntry(FE_ENTRY_TEAM_SELECT_6)) {
        pFEVar->bTeamSelect = true;
        gGameDataVar.players[pFEVar->activePad].team = 5;
    }

    if (currentTeam != gGameDataVar.players[pFEVar->activePad].team || pFEVar->bTeamSelect) {
        for (i = 0; i < 12; i++) {
            if (i != gGameDataVar.players[pFEVar->activePad].team && i != gGameDataVar.players[pFEVar->activePad].team + 6) {
                FEUnloadMovie(&pFEVar->movies[i]);
            }
        }
        for (i = 0; i < 6; i++) {
            if (i != gGameDataVar.players[pFEVar->activePad].team && i != gGameDataVar.players[pFEVar->activePad].team + 6) {
                FEUnloadMovie(&pFEVar->coopMovies[i]);
            }
        }
    }

    // the other rider of the team
    if (gGameVar.gameType == GAME_TYPE_COOP) {
        gGameDataVar.players[1].team = gGameDataVar.players[0].team;
        gGameDataVar.players[1].rider = (gGameDataVar.players[0].rider + 1) & 1;
    }
}

/*
================
FERaceReward

Returns the money for the race that has just ended. The cheats for winning change the places first, the one for the double prize counts at the end,
and both are used up then. After a race between two players the rewards stand in gameInfo.vsReward instead
================
*/
s32 FERaceReward(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 player;
    s32 rider;
    s32 reward = 0;
    s32 pos[2] = { 0 };
    s32 champPrize = 0;

    if ((gGameCheatsVar.playerCheats[0] & CHEAT_WIN_THIS_RACE) && (gGameCheatsVar.playerCheats[1] & CHEAT_WIN_THIS_RACE) && gGameVar.numPlayers > 1) {
        for (rider = 0; rider < 12; rider++) {
            if (gRiderStatsVar.riderStats[rider].racePosition == 1) {
                gRiderStatsVar.riderStats[rider].racePosition = gRiderStatsVar.riderStats[0].racePosition;
                gRiderStatsVar.riderStats[0].racePosition = 1;
                break;
            }
        }

        for (rider = 0; rider < 12; rider++) {
            if (gRiderStatsVar.riderStats[rider].racePosition == 2) {
                gRiderStatsVar.riderStats[rider].racePosition = gRiderStatsVar.riderStats[1].racePosition;
                gRiderStatsVar.riderStats[1].racePosition = 2;
                break;
            }
        }
    } else if (gGameCheatsVar.playerCheats[0] & CHEAT_WIN_THIS_RACE) {
        for (rider = 0; rider < 12; rider++) {
            if (gRiderStatsVar.riderStats[rider].racePosition == 1) {
                gRiderStatsVar.riderStats[rider].racePosition = gRiderStatsVar.riderStats[0].racePosition;
                gRiderStatsVar.riderStats[0].racePosition = 1;
                break;
            }
        }
    } else if (gGameCheatsVar.playerCheats[1] & CHEAT_WIN_THIS_RACE) {
        for (rider = 0; rider < 12; rider++) {
            if (gRiderStatsVar.riderStats[rider].racePosition == 1) {
                gRiderStatsVar.riderStats[rider].racePosition = gRiderStatsVar.riderStats[1].racePosition;
                gRiderStatsVar.riderStats[1].racePosition = 1;
                break;
            }
        }
    }

    for (player = 0; player < gGameVar.numPlayers; player++) {
        pos[player] = gRiderStatsVar.riderStats[player].racePosition;
        if (pos[player] > 0) {
            champPrize += pFEVar->pCurrFrontEnd->pRacePrices->cupRacePrizes[pFEVar->gameInfo.lastRaceSpeedClass][pos[player] - 1];
        }
    }

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        pFEVar->gameInfo.vsReward[0] = pFEVar->gameInfo.vsReward[1] = 0;

        if (pos[0] > 0) {
            reward = pFEVar->pCurrFrontEnd->pRacePrices->cupRacePrizes[pFEVar->gameInfo.lastRaceSpeedClass][pos[0] - 1];
            if (gGameCheatsVar.playerCheats[0] & CHEAT_DOUBLE_PRIZEMONEY) {
                reward *= 2;
            }
            gGameCheatsVar.playerCheats[0] &= ~CHEAT_WIN_THIS_RACE;
            gGameCheatsVar.playerCheats[0] &= ~CHEAT_DOUBLE_PRIZEMONEY;
            pFEVar->gameInfo.vsReward[0] = reward;
        }

        if (pos[1] > 0) {
            reward = pFEVar->pCurrFrontEnd->pRacePrices->cupRacePrizes[pFEVar->gameInfo.lastRaceSpeedClass][pos[1] - 1];
            if (gGameCheatsVar.playerCheats[1] & CHEAT_DOUBLE_PRIZEMONEY) {
                reward *= 2;
            }
            gGameCheatsVar.playerCheats[1] &= ~CHEAT_WIN_THIS_RACE;
            gGameCheatsVar.playerCheats[1] &= ~CHEAT_DOUBLE_PRIZEMONEY;
            pFEVar->gameInfo.vsReward[1] = reward;
        }

        return 0;
    }

    switch (gGameVar.raceType) {
    case RACE_TYPE_CHAMPIONSHIP:
        reward = champPrize;
        break;
    case RACE_TYPE_DEATHMATCH:
        if (pos[0] == 1 || pos[1] == 1) {
            reward = champPrize;
        }
        break;
    case RACE_TYPE_TIME_TRIAL: {
        f32 seconds = ((f32) gRiderStatsVar.oldTimeTrialTime - (f32) gRiderStatsVar.newTimeTrialTime) * 0.001f;

        // 99 minutes stand for a lap that wasn't finished
        if (seconds <= 0.0f || gRiderStatsVar.newTimeTrialTime == 99 * 60 * 1000) {
            reward = 0;
        } else {
            reward = seconds * pFEVar->pCurrFrontEnd->pRacePrices->timeTrialRewards[pFEVar->gameInfo.lastRaceSpeedClass];
        }
        break;
    }
    case RACE_TYPE_PRACTICE_RACE:
        reward = 0;
        break;
    }

    if ((gGameCheatsVar.playerCheats[0] & CHEAT_DOUBLE_PRIZEMONEY) || (gGameCheatsVar.playerCheats[1] & CHEAT_DOUBLE_PRIZEMONEY)) {
        reward *= 2;
    }

    gGameCheatsVar.playerCheats[0] &= ~CHEAT_WIN_THIS_RACE;
    gGameCheatsVar.playerCheats[1] &= ~CHEAT_WIN_THIS_RACE;
    gGameCheatsVar.playerCheats[0] &= ~CHEAT_DOUBLE_PRIZEMONEY;
    gGameCheatsVar.playerCheats[1] &= ~CHEAT_DOUBLE_PRIZEMONEY;

    return reward;
}

/*
================
FEUnlockNextEngine

Lets the shop offer each player only the engine that follows their own, and only if it has a price
================
*/
void FEUnlockNextEngine(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 p;
    s32 i;

    for (p = 0; p < 2; p++) {
        for (i = 0; i < 15; i++) {
            gGameDataVar.players[p].shopUnlocked[11 + i] = 0;
        }

        gGameDataVar.players[p].shopUnlocked[11 + gGameDataVar.players[p].engineNumber] = 1;

        if (gGameDataVar.players[p].engineNumber > 0) {
            gGameDataVar.players[p].shopUnlocked[11 + gGameDataVar.players[p].engineNumber - 1] = 0;
        }

        for (i = 0; i < 15; i++) {
            if (pFEVar->pCurrFrontEnd->pWeaponInfo->pEquipment[i].Cost == 0) {
                gGameDataVar.players[p].shopUnlocked[11 + i] = 0;
            }
        }
    }
}

/*
================
FEProcessEntryPointsOnceBuilt

Does what belongs to the menu that has just been built. The race menus stand for a race: reached from another menu they set it up and start it, or
show made-up results when no race is wanted, and after the race they pay the reward, open the next track, league or class and go on to their next
menu
================
*/
void FEProcessEntryPointsOnceBuilt(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu *pMenu = pFEVar->pCurrentMenu;
    sFEMenu **ppMenus = pFEVar->pCurrFrontEnd->ppMenus;
    u16 *pEntrys = pFEVar->pCurrFrontEnd->pEntryPoints;

    pFEVar->bPracticeMode = false;

    if (pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_1]] || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_2]]
            || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_3]] || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_4]]
            || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_5]] || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_6]]
            || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_7]] || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_8]]
            || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_9]] || pMenu == ppMenus[pEntrys[FE_ENTRY_PRACTICE_TRK_10]]) {
        pFEVar->bPracticeMode = true;
    } else if (pMenu == ppMenus[pEntrys[FE_ENTRY_RACE_STD_COOP]]) {
        // the last league is a single race
        if (gGameDataVar.currentCup == 3) {
            gGameVar.level = gCupLevelList[9];
            gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
        }

        pFEVar->nextEntry = FE_ENTRY_RACE_STD_COOP;
        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
        switch (gGameDataVar.currentSpeedClass) {
        case 0:
            gGameVar.numLaps = 2;
            break;
        case 1:
            gGameVar.numLaps = 3;
            break;
        case 2:
            gGameVar.numLaps = 3;
            break;
        case 3:
            gGameVar.numLaps = 4;
            break;
        }

        if (pFEVar->bDoRace && pFEVar->pPrevMenu) {
            gGameVar.numBikes = 12;
            gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
            if (gGameVar.gameType == GAME_TYPE_STD) {
                gGameVar.numPlayers = 1;
            } else {
                gGameVar.numPlayers = 2;
            }

            if (gGameDataVar.currentCupTrack == 0) {
                gGameDataContinue = gGameDataVar;
            }
            pFEVar->toDoNEW = FE_TODO_GAME;
        } else if (pFEVar->pPrevMenu) {
            gGameVar.numBikes = 12;
            gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
            FEUnlockNextEngine();
            if (gGameVar.gameType == GAME_TYPE_STD) {
                gGameVar.numPlayers = 1;
            } else {
                gGameVar.numPlayers = 2;
            }

            if (gGameDataVar.currentCupTrack == 0) {
                gGameDataContinue = gGameDataVar;
            }
            FESwitchMenu(FEMenuEntry(FE_ENTRY_FAKE_RACE_POS));
        } else {
            u8 racesLeft;    // our name, and nothing reads it

            pFEVar->gameInfo.lastRaceSpeedClass = gGameDataVar.currentSpeedClass;
            pFEVar->gameInfo.lastRaceLeagueTrack = gGameDataVar.currentCupTrack;
            pFEVar->gameInfo.lastRaceLeague = gGameDataVar.currentCup;
            pFEVar->gameInfo.raceReward = FERaceReward();
            gGameDataVar.players[0].bankBalance += pFEVar->gameInfo.raceReward;
            gGameDataVar.players[0].careerEarnings += pFEVar->gameInfo.raceReward;

            if (gGameDataVar.currentCup == 3) {
                racesLeft = 1 - gGameDataVar.currentCupTrack;
            } else {
                racesLeft = 3 - gGameDataVar.currentCupTrack;
            }

            gGameDataVar.currentCupTrack++;
            pFEVar->gameInfo.bQualified = FEPositionRequired() != 0;
            gGameDataVar.currentCupTrack--;

            if (pFEVar->gameInfo.bQualified) {
                s32 currentTrackIdx = gGameDataVar.currentCupTrack + gGameDataVar.currentCup * 3;
                s32 unlocked = currentTrackIdx + 1;

                if (gGameDataVar.tracksUnlocked < unlocked) {
                    gGameDataVar.tracksUnlocked = unlocked;
                }

                if (gGameVar.numPlayers == 1) {
                    gGameDataVar.cupRacePositions[currentTrackIdx] = gRiderStatsVar.riderStats[0].racePosition;
                } else if (gGameVar.numPlayers == 2) {
                    gGameDataVar.cupRacePositions[currentTrackIdx] =
                            gRiderStatsVar.riderStats[0].racePosition < gRiderStatsVar.riderStats[1].racePosition
                            ? gRiderStatsVar.riderStats[0].racePosition : gRiderStatsVar.riderStats[1].racePosition;
                }

                if (gGameDataVar.currentCupTrack < 2 && gGameDataVar.currentCup < 3) {
                    gGameDataVar.currentCupTrack++;
                } else if (gGameDataVar.currentCup < 2 || (gGameDataVar.currentCup < 3 && gGameDataVar.currentSpeedClass == 3)) {
                    gGameDataVar.currentCupTrack = 0;
                    gGameDataVar.currentCup++;
                    gGameDataVar.players[0].prevCupCareerEarnings = gGameDataVar.players[0].careerEarnings;
                } else if (gGameDataVar.currentCup == 3) {
                    gGameDataVar.currentCup = 5;
                    gGameDataVar.currentCupTrack = 0;
                    gGameDataVar.tracksUnlocked = 50;
                    gGameDataVar.bGameCompleted = true;
                } else {
                    s32 engineNum;
                    s32 i;
                    s32 player;

                    memset(gGameDataVar.cupRacePositions, 0, 10);
                    gGameDataVar.players[0].prevCupCareerEarnings = gGameDataVar.players[0].careerEarnings;
                    gGameDataVar.currentSpeedClass++;
                    gGameDataVar.currentCup = 0;
                    gGameDataVar.currentCupTrack = 0;

                    // the engine of the new class, and the next one in the shop
                    engineNum = gGameDataVar.currentSpeedClass * 4 - 1;
                    engineNum = MIN(engineNum, 12);
                    for (player = 0; player < 2; player++) {
                        for (i = 0; i < engineNum; i++) {
                            gGameDataVar.players[player].shopUnlocked[i + pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons] = false;
                        }
                        gGameDataVar.players[player].items[engineNum] = 1;
                        gGameDataVar.players[player].shopUnlocked[engineNum + 1 + pFEVar->pCurrFrontEnd->pWeaponInfo->NumWeapons] = true;
                    }
                    FEUpdateEngineNumbers();

                    if (gGameDataVar.speedClassUnlocked < gGameDataVar.currentSpeedClass) {
                        gGameDataVar.speedClassUnlocked = gGameDataVar.currentSpeedClass;
                    }
                }

                FEUnlockNextEngine();
            } else {
                memset(gGameDataVar.cupRacePositions, 0, 10);
            }

            FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[0]]);
        }
    } else if (pMenu == ppMenus[pEntrys[FE_ENTRY_RACE_TIMETRIAL]]) {
        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
        pFEVar->nextEntry = FE_ENTRY_RACE_TIMETRIAL;
        gGameVar.raceType = RACE_TYPE_TIME_TRIAL;
        gGameVar.numLaps = 9;

        if (pFEVar->bDoRace && pFEVar->pPrevMenu) {
            if (gGameVar.gameType == GAME_TYPE_STD) {
                gGameVar.numPlayers = 1;
                gGameVar.numBikes = 1;
            } else {
                gGameVar.numPlayers = 2;
                gGameVar.numBikes = 2;
            }
            pFEVar->toDoNEW = FE_TODO_GAME;
        } else if (pFEVar->pPrevMenu) {
            gGameVar.raceType = RACE_TYPE_TIME_TRIAL;
            gGameVar.numLaps = 9;
            if (gGameVar.gameType == GAME_TYPE_STD) {
                gGameVar.numBikes = 12;
                gGameVar.numPlayers = 1;
            } else {
                gGameVar.numPlayers = 2;
                gGameVar.numBikes = 12;
            }

            gRiderStatsVar.oldTimeTrialTime = 71500;
            gRiderStatsVar.newTimeTrialTime = 74321;
            FESwitchMenu(FEMenuEntry(FE_ENTRY_FAKE_RACE_POS));
        } else {
            pFEVar->gameInfo.lastRaceSpeedClass = gGameDataVar.currentSpeedClass;
            pFEVar->gameInfo.lastRaceLeagueTrack = gGameDataVar.currentCupTrack;
            pFEVar->gameInfo.lastRaceLeague = gGameDataVar.currentCup;
            pFEVar->gameInfo.timeTrialReward = FERaceReward();
            FEUnlockNextEngine();

            gGameDataVar.players[0].bankBalance += pFEVar->gameInfo.timeTrialReward;
            gGameDataVar.players[0].careerEarnings += pFEVar->gameInfo.timeTrialReward;

            FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[0]]);
        }
    } else if (pMenu == ppMenus[pEntrys[FE_ENTRY_RACE_VERSUS]]) {
        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
        pFEVar->nextEntry = FE_ENTRY_RACE_VERSUS;

        if (pFEVar->bDoRace && pFEVar->pPrevMenu) {
            switch (gGameDataVar.currentSpeedClass) {
            case 0:
                gGameVar.numLaps = 2;
                break;
            case 1:
                gGameVar.numLaps = 3;
                break;
            case 2:
                gGameVar.numLaps = 3;
                break;
            case 3:
                gGameVar.numLaps = 4;
                break;
            }

            gGameVar.numPlayers = 2;
            gGameVar.numBikes = 12;
            gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
            gGameVar.gameType = GAME_TYPE_VERSUS;
            pFEVar->toDoNEW = FE_TODO_GAME;
        } else if (pFEVar->pPrevMenu) {
            gGameVar.numPlayers = 2;
            gGameVar.numBikes = 12;
            gGameVar.raceType = RACE_TYPE_CHAMPIONSHIP;
            gGameVar.gameType = GAME_TYPE_VERSUS;
            FESwitchMenu(FEMenuEntry(FE_ENTRY_FAKE_RACE_POS));
        } else {
            FEUnlockNextEngine();

            pFEVar->gameInfo.lastRaceSpeedClass = gGameDataVar.currentSpeedClass;
            pFEVar->gameInfo.lastRaceLeagueTrack = gGameDataVar.currentCupTrack;
            pFEVar->gameInfo.lastRaceLeague = gGameDataVar.currentCup;
            pFEVar->gameInfo.raceReward = FERaceReward();

            gGameDataVar.players[0].bankBalance += pFEVar->gameInfo.vsReward[0];
            gGameDataVar.players[0].careerEarnings += pFEVar->gameInfo.vsReward[0];
            gGameDataVar.players[1].bankBalance += pFEVar->gameInfo.vsReward[1];
            gGameDataVar.players[1].careerEarnings += pFEVar->gameInfo.vsReward[1];

            FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[0]]);
        }
    } else if (pMenu == ppMenus[pEntrys[FE_ENTRY_RACE_PRACTICE]]) {
        gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
        pFEVar->nextEntry = FE_ENTRY_RACE_PRACTICE;
        gGameVar.raceType = RACE_TYPE_PRACTICE_RACE;

        if (pFEVar->bDoRace && pFEVar->pPrevMenu) {
            switch (gGameDataVar.currentSpeedClass) {
            case 0:
                gGameVar.numLaps = 2;
                break;
            case 1:
                gGameVar.numLaps = 3;
                break;
            case 2:
                gGameVar.numLaps = 3;
                break;
            case 3:
                gGameVar.numLaps = 4;
                break;
            }

            if (gGameVar.gameType == GAME_TYPE_STD) {
                gGameVar.numPlayers = 1;
            } else {
                gGameVar.numPlayers = 2;
            }
            gGameVar.numBikes = 12;
            pFEVar->toDoNEW = FE_TODO_GAME;
        } else if (pFEVar->pPrevMenu) {
            s32 i;

            gGameVar.numBikes = 12;
            for (i = 0; i < gGameVar.numBikes; i++) {
                gRiderStatsVar.riderStats[i].racePosition = rand() % gGameVar.numBikes + 1;
            }
            FESwitchMenu(FEMenuEntry(FE_ENTRY_FAKE_RACE_POS));
        } else {
            FEUnlockNextEngine();
            FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pMenu->links[0]]);
        }
    } else if (pMenu == ppMenus[pEntrys[FE_ENTRY_GAME_WINNER]]) {
        pFEVar->nextEntry = FE_ENTRY_GAME_WINNER;
        if (pFEVar->pPrevMenu) {
            pFEVar->toDoNEW = FE_TODO_GAME_WINNER_MOVIE;
        } else {
            FESwitchMenu(ppMenus[pMenu->links[0]]);
        }
    }
}

/*
================
FETaskShopControl

Leaves the shop when the player presses triangle, unless a film is still being loaded
================
*/
void FETaskShopControl(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i; // our name

    if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
        FEFreeShop(false, false);

        if (pFEVar->shop.numItems == 0) {
            FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
            return;
        }

        // BUG: the loop ends in its first round, so only the film of the first item is looked at
        for (i = 0; i < pFEVar->shop.numItems; i++) {
            if (pFEVar->shop.items[i].pMovie->fileStatusFirstFrame + pFEVar->shop.items[i].pMovie->fileStatusAllFrames <= 0) {
                FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
            }
            break;
        }
    }
}

/*
================
FECheckControllerPresence

Notes which pads are there. Without a second pad the option that needs it is left
================
*/
void FECheckControllerPresence(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    pFEVar->bPadPresent[0] = InputPadPresent(INPUT_PAD_1);
    pFEVar->bPadPresent[1] = InputPadPresent(INPUT_PAD_2);

    if (!pFEVar->bPadPresent[1] && pFEVar->bPad2Option) {
        pFEVar->bPad2Option = false;
        FEProcessButton(pFEVar->activePad, INPUT_KEY_DOWN);
    }
}

/*
================
FEConfirmBoxTask

Works on the box that asks whether the player is sure: opens it when cross is pressed, or triangle where the question is about going back, moves
between its two answers, and keeps all other buttons from the menu meanwhile
================
*/
void FEConfirmBoxTask(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    bool bDone = false;

    if (pFEVar->shop.bActive) {
        if (!pFEVar->shop.bItemAvailable) {
            InputHit(pFEVar->activePad, INPUT_KEY_CROSS);
            return;
        }
    }

    if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN) {
        if (pFEVar->pCurrentMenu->currOption == 0) {
            if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
                if (pFEVar->confirmBoxHitTime < TimerGet(&pFEVar->timer) - 400) {
                    pFEVar->confirmBox = FE_CONFIRM_AVAIL;
                    pFEVar->confirmBoxHitTime = TimerGet(&pFEVar->timer);
                }
                bDone = true;
            }
        }

        if (InputHit(pFEVar->activePad, INPUT_KEY_TRIANGLE)) {
            if (pFEVar->confirmBoxHitTime < TimerGet(&pFEVar->timer) - 400) {
                pFEVar->confirmBox = FE_CONFIRM_AVAIL;
                pFEVar->confirmBoxHitTime = TimerGet(&pFEVar->timer);
            }
            return;
        }

        if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
            if (pFEVar->pCurrentMenu->currOption == 1) {
                FEPlaySfx(0);
            }
            pFEVar->pCurrentMenu->currOption = 0;
            FESetCurrentOption(pFEVar->pCurrentMenu, true);
        }

        if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
            if (pFEVar->pCurrentMenu->currOption == 0) {
                FEPlaySfx(0);
            }
            pFEVar->pCurrentMenu->currOption = 1;
            FESetCurrentOption(pFEVar->pCurrentMenu, true);
        }

        if (InputHitCheckOnly(pFEVar->activePad, INPUT_KEY_CROSS)) {
            pFEVar->confirmBox = FE_CONFIRM_AVAIL;
            if (pFEVar->bBackConfirm) {
                InputReset(pFEVar->activePad);
                FEProcessButton(pFEVar->activePad, INPUT_KEY_TRIANGLE);
            }
            return;
        }

        if (!bDone) {
            if (pFEVar->bBackConfirm) {
                InputResetAllHit(pFEVar->activePad);
            } else {
                u8 prevState = gInputVar.padInput[pFEVar->activePad].prevButtonState[INPUT_KEY_CROSS]; // our name
                u8 state = gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_CROSS]; // our name

                InputResetAllHit(pFEVar->activePad);
                InputResetAllHeld(pFEVar->activePad);
                gInputVar.padInput[pFEVar->activePad].prevButtonState[INPUT_KEY_CROSS] = prevState;
                gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_CROSS] = state;
            }
        }
    } else if (pFEVar->confirmBox == FE_CONFIRM_AVAIL) {
        s32 scanCode = pFEVar->bBackConfirm ? INPUT_KEY_TRIANGLE : INPUT_KEY_CROSS;

        if (InputHit(pFEVar->activePad, scanCode)) {
            FEPlaySfx(1);
            pFEVar->pCurrentMenu->currOption = 0;
            FESetCurrentOption(pFEVar->pCurrentMenu, true);
            if (pFEVar->confirmBoxHitTime < TimerGet(&pFEVar->timer) - 400) {
                pFEVar->confirmBox = FE_CONFIRM_ON_SCREEN;
                pFEVar->confirmBoxHitTime = TimerGet(&pFEVar->timer);
                pFEVar->confirmBoxHitTime = TimerGet(&pFEVar->timer);
            }
        }
    }
}

/*
================
FECheatProcess

Looks after the cheats that both players enter with their pads, and writes the name of a new one over the menu. Two of them take effect here: the
one for all tracks and the one for money. The secret race is only offered in the main menu
================
*/
void FECheatProcess(s32 timer)
{
    sFrontEndClass *pFEVar = &gFrontEndVar; // our name
    u32 player;
    u32 cheat;
    u32 shadow;

    CheatReadKeys(timer);
    pFEVar->bCheatMsgOnScreen = false;

    for (player = 0; player < 2; player++) {
        cheat = CheatMessage(player, timer);

        if (cheat == CHEAT_MSG_SUPER_RACE
                && (pFEVar->isDoing != FE_TODO_FRONTEND || pFEVar->pCurrentMenu != FEMenuEntry(FE_ENTRY_MAIN_MENU))) {
            u8 p;

            for (p = 0; p < 2; p++) {
                gGameCheatsVar.playerCheats[p] &= ~CHEAT_SUPER_RACE;
            }
            continue;
        }

        if (!cheat) {
            continue;
        }

        if (cheat == CHEAT_MSG_SUPER_RACE && !(gGameCheatsVar.playerCheats[player] & 0x20)) {
            continue;
        }

        pFEVar->bCheatMsgOnScreen = true;
        FESetEnglishFont(2);
        FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);
        FontSetColour(0x50000000);
        FontSetBox(-320, player * 128 - 128, 320, player * 128);
        FontSetScissor(false);

        for (shadow = 0; shadow < 4; shadow += 2) {
            // once in black, then again two dots further up and to the left
            if (cheat < CHEAT_MSG_UNLOCK_TRACKS) {
                FontPrintf(-320 - shadow, -128 - shadow + player * 128, "%s %s",
                        LanguageGetText(player + 415), LanguageGetText(cheat + 477));
            } else if (cheat == CHEAT_MSG_UNLOCK_TRACKS) {
                pFEVar->bUnlockTracks = true;
                FontPrintf(-320 - shadow, -128 - shadow + player * 128, "%s %s",
                        LanguageGetText(player + 415), LanguageGetText(496));
            } else if (cheat == CHEAT_MSG_LOADSAMONEY) {
                gGameDataVar.players[player].bankBalance = 500000;
                FontPrintf(-320 - shadow, -128 - shadow + player * 128, "%s %s",
                        LanguageGetText(player + 415), LanguageGetText(506));
            } else if (cheat == CHEAT_MSG_SUPER_RACE) {
                FontPrintf(-320 - shadow, -128 - shadow + player * 128, "%s %s",
                        LanguageGetText(player + 415), LanguageGetText(514));
            }
            FontSetColour(0x60B0C0FE);
        }
    }
}

/*
================
FEDEBUGTextDisplay

Does nothing in this version
================
*/
void FEDEBUGTextDisplay(void)
{
}

/*
================
FEUpdateEngineNumbers

Notes the best engine that each player owns, 0 for none
================
*/
void FEUpdateEngineNumbers(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;
    s32 p;

    if (pFEVar->isDoing == FE_TODO_FRONTEND) {
        for (p = 0; p < 2; p++) {
            gGameDataVar.players[p].engineNumber = 0;
            for (i = 14; i >= 0; i--) {
                if (gGameDataVar.players[p].items[i] == 1) {
                    gGameDataVar.players[p].engineNumber = i + 1;
                    break;
                }
            }
        }
    }
}

/*
================
FrontEndProcess

One frame of the menus: works out how far the change from the previous menu is, draws the menu with its films and texts, does its tasks, looks after
the memory card, and passes on the input. Returns what the game is to do next
================
*/
eMainToDo FrontEndProcess(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 frameTime;
    f32 frac;

    pFEVar->isDoing = pFEVar->toDoNEW;
    frameTime = TimerGet(&pFEVar->timer);
    InputGetAnalogue();

    if (pFEVar->pPrevMenu == pFEVar->pCurrentMenu) {
        frac = (f32) (TimerGet(&pFEVar->timer) - pFEVar->switchTime) / (pFEVar->pCurrFrontEnd->wipeTimeMS * 0.5f);
    } else {
        frac = (f32) (TimerGet(&pFEVar->timer) - pFEVar->switchTime) / pFEVar->pCurrFrontEnd->wipeTimeMS;
    }

    pFEVar->frac = frac;
    if (pFEVar->pCurrentMenu == pFEVar->pPrevMenu) {
        pFEVar->menuAlpha = 128;
    } else {
        pFEVar->menuAlpha = MIN(frac, 1.0f) * 128.0f;
    }

    ((sColour *) &antiTweak)->a = pFEVar->tweaks.fullScreenAntiAliasAlpha;

    if (frac > 1.0f && pFEVar->textYScroll != 123456.7f) {
        pFEVar->textYScroll += pFEVar->bGameOptionsActive ? 0.1875f : 0.075f;
    } else {
        pFEVar->textYScroll = 123456.7f;
    }

    if (pFEVar->isDoing == FE_TODO_FRONTEND) {
        MpegPlayAllTextures();
        if (pFEVar->shop.numItems == 0) {
            MpegUploadAllTexturesEvenStopped();
        } else {
            MpegUploadAllTextures();
        }
    }

    switch (pFEVar->frameCount) {
    case 1:
        pFEVar->bRefreshText = true;
        break;
    case 2:
        FESwitchSounds(pFEVar->pCurrentMenu, pFEVar->pPrevMenu);
        break;
    case 3:
        if (pFEVar->isDoing == FE_TODO_FRONTEND) {
            FEUpdateEngineNumbers();
        }
        break;
    case 4:
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            s32 i;

            for (i = 0; i < 12; i++) {
                FEUnloadMovie(&pFEVar->movies[i]);
            }
            for (i = 0; i < 6; i++) {
                FEUnloadMovie(&pFEVar->coopMovies[i]);
            }
        }
        break;
    case 16:
        if (pFEVar->pCurrentMenu == FEMenuEntry(FE_ENTRY_MAIN_MENU)) {
            GameDataNewCareer();
            pFEVar->ePrevPracticeMenu = FE_ENTRY_PRACTICE_TRK_1;
            pFEVar->pPrevPracticeMenu = NULL;
        }
        break;
    }

    if (pFEVar->bRefreshText) {
        FEUnloadText(false);
        FECreateText(pFEVar->pCurrentMenu);
    }

    FERender(frac);
    if (!pFEVar->bCheatMsgOnScreen) {
        FERenderText();
    }

    // the items that are always on top are drawn as a menu of their own
    if (pFEVar->OnTopMenu.numItems != 0 && frac >= 1.0f) {
        if (pFEVar->pCurrentMenu != FEMenuEntry(FE_ENTRY_BUTTON_CONFIG)) {
            sFEMenu *pMenu = pFEVar->pCurrentMenu; // our name

            pFEVar->pCurrentMenu = &pFEVar->OnTopMenu;
            FERender(frac);
            pFEVar->pCurrentMenu = pMenu;
        }
    }

    if (pFEVar->frac >= 1.0f && (!pFEVar->bLinkXLocked || (pFEVar->bBackConfirm && pFEVar->confirmBox != FE_CONFIRM_NONE))) {
        FEConfirmBoxTask();
        if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN && pFEVar->pConfirmBoxTextItem) {
            FEFontPrintItem(&pFEVar->pConfirmBoxTextItem->state[pFEVar->pConfirmBoxTextItem->currState],
                    pFEVar->pConfirmBoxTextItem->fontNum, pFEVar->pConfirmBoxTextItem->fontJustify, 0,
                    (char *) LanguageGetText(pFEVar->pConfirmBoxTextItem->transText));
        }
    } else if (pFEVar->frac < 1.0f && pFEVar->confirmBox == FE_CONFIRM_AVAIL) {
        InputResetAllHit(pFEVar->activePad);
    }

    if (!pFEVar->bCheatMsgOnScreen) {
        FEProcessTasks();
    }
    FEProcessSpecialsOnceBuilt(frac);

    if (pFEVar->memCardInfo.bMemCardSystemActive) {
        FETaskMemCard(NULL);
        if (pFEVar->memCardInfo.setFileSoon != 0) {
            pFEVar->memCardInfo.setFileSoon--;
        }
        if (pFEVar->memCardInfo.setFileSoon == 1 || pFEVar->memCardInfo.setFileSoon == 8) {
            FEMemCardSetFile();
        }
    }

    FEDEBUGTextDisplay();
    FECheckControllerPresence();
    FECheatProcess(frameTime);

    if (pFEVar->frameCount > 5 && frac >= 1.01f && !pFEVar->bCheatMsgOnScreen) {
        // what is still held from the menu before counts again
        if (!pFEVar->bDPadRepeat) {
            if (frac > 2.2f) {
                gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_DOWN] = 0;
                gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_UP] = 0;
                gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_LEFT] = 0;
                gInputVar.padInput[pFEVar->activePad].buttonState[INPUT_KEY_RIGHT] = 0;
                pFEVar->bDPadRepeat = true;
            }
        }
        FEProcessInput();
    } else {
        InputResetAllHit(INPUT_PAD_1);
        InputResetAllHit(INPUT_PAD_2);
    }

    SfxDoSfx();

    if (!(pFEVar->timer.flags & TIMER_PAUSED)) {
        TimerPause(&pFEVar->timer);
        FMProcessQueue();
        TimerResume(&pFEVar->timer);
    }
    TimerGet(&pFEVar->timer);

    pFEVar->frameCount++;
    return pFEVar->toDoNEW;
}

/*
================
FrontEndPauseInit

Opens the pause menu at its first screen and forgets what was left from the last time
================
*/
void FrontEndPauseInit(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    gFontVar.bFrontEndActive = true;
    TimerSetup(&pFEVar->timer, 0, 0);
    pFEVar->frameCount = 1;
    CheatInit();

    pFEVar->pCurrentMenu = pFEVar->pCurrFrontEnd->ppMenus[pFEVar->pCurrFrontEnd->startMenu];
    for (i = 0; i < pFEVar->pCurrentMenu->numItems; i++) {
        pFEVar->pCurrentMenu->ppItems[i]->pPrevItem = NULL;
        pFEVar->pCurrentMenu->ppItems[i]->pPrevState = NULL;
    }

    pFEVar->pPrevMenu = NULL;
    pFEVar->pCurrentMenu->currOption = pFEVar->pCurrentMenu->defaultOption;
    FESetCurrentOption(pFEVar->pCurrentMenu, true);

    pFEVar->switchTime = 0;
    pFEVar->pPrevMenu = NULL;
    pFEVar->activePad = (eInputPad) gPauseMenuVar.pauser;
    pFEVar->bTeamSelect = false;
    pFEVar->toDoNEW = FE_TODO_PAUSE;
    pFEVar->textYScroll = 0.0f;
    pFEVar->raceResYScroll = 0.0f;
    pFEVar->numTasks = 0;
    pFEVar->bRefreshText = false;
    memset(pFEVar->pTextItem, 0, sizeof(pFEVar->pTextItem));
    pFEVar->memCardInfo.pMessage = NULL;
    pFEVar->OnTopMenu.numItems = 0;
    pFEVar->tweaks.verticalScale = 0.89f;

    if (pFEVar->bScalePauseMenu) {
        FEApplyVerticalScale();
        pFEVar->bScalePauseMenu = false;
    }
}

/*
================
FrontEndPauseResInit

Loads the pause menu and prepares it. A race of the championship and a time trial have one of their own, unless two players race against each other
================
*/
void FrontEndPauseResInit(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 i;

    TimerSetup(&pFEVar->timer, 0, 0);
    pFEVar->frameCount = 1;

    if (gGameVar.gameType != GAME_TYPE_VERSUS
            && (gGameVar.raceType == RACE_TYPE_CHAMPIONSHIP || gGameVar.raceType == RACE_TYPE_TIME_TRIAL)) {
        if (!ResLoad(gFEResNames[FE_TODO_PAUSENOR], (void **) &pFEVar->pFrontEnd[FE_TODO_PAUSENOR])) {
            exit(1);
        }
        pFEVar->pCurrFrontEnd = pFEVar->pFrontEnd[FE_TODO_PAUSENOR];
    } else {
        if (!ResLoad(gFEResNames[FE_TODO_PAUSE], (void **) &pFEVar->pFrontEnd[FE_TODO_PAUSE])) {
            exit(1);
        }
        pFEVar->pCurrFrontEnd = pFEVar->pFrontEnd[FE_TODO_PAUSE];
    }

    pFEVar->pCurrentMenu = pFEVar->pCurrFrontEnd->ppMenus[pFEVar->pCurrFrontEnd->startMenu];
    for (i = 0; i < pFEVar->pCurrentMenu->numItems; i++) {
        pFEVar->pCurrentMenu->ppItems[i]->pPrevItem = NULL;
        pFEVar->pCurrentMenu->ppItems[i]->pPrevState = NULL;
    }

    pFEVar->pPrevMenu = NULL;
    pFEVar->pCurrentMenu->currOption = pFEVar->pCurrentMenu->defaultOption;
    FESetCurrentOption(pFEVar->pCurrentMenu, true);

    pFEVar->switchTime = 0;
    pFEVar->pPrevMenu = NULL;
    pFEVar->activePad = (eInputPad) gPauseMenuVar.pauser;
    pFEVar->bTeamSelect = false;
    pFEVar->toDoNEW = FE_TODO_PAUSE;
    pFEVar->textYScroll = 0.0f;
    pFEVar->raceResYScroll = 0.0f;
    pFEVar->numTasks = 0;
    pFEVar->bRefreshText = false;
    memset(pFEVar->pTextItem, 0, sizeof(pFEVar->pTextItem));
    pFEVar->memCardInfo.pMessage = NULL;
    pFEVar->OnTopMenu.numItems = 0;
    pFEVar->tweaks.verticalScale = 0.89f;

    if (pFEVar->bScalePauseMenu) {
        FEApplyVerticalScale();
        pFEVar->bScalePauseMenu = false;
    }

    pFEVar->pwSfxPlayId = NULL;
    if (pFEVar->pCurrFrontEnd->numSounds) {
        MemBlockAllocLo((memHandle *) &pFEVar->pwSfxPlayId, pFEVar->pCurrFrontEnd->numSounds * sizeof(s16));
    }
}

/*
================
FrontEndPauseTerm

Ends the pause menu
================
*/
void FrontEndPauseTerm(void)
{
    FEUnloadText(false);
    gFontVar.bFrontEndActive = false;
}

/*
================
FrontEndPauseFreeRes

Gives back the memory of the pause menu
================
*/
void FrontEndPauseFreeRes(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (pFEVar->pFrontEnd[FE_TODO_PAUSENOR]) {
        ResFree((void **) &pFEVar->pFrontEnd[FE_TODO_PAUSENOR]);
    }
    if (pFEVar->pFrontEnd[FE_TODO_PAUSE]) {
        ResFree((void **) &pFEVar->pFrontEnd[FE_TODO_PAUSE]);
    }

    if (pFEVar->pCurrFrontEnd->numSounds) {
        MemBlockFree((memHandle *) &pFEVar->pwSfxPlayId);
    }

    pFEVar->pCurrFrontEnd = NULL;
}

/*
================
FrontEndPauseProcess

Works on the pause menu for a frame. Returns what the player chose
================
*/
ePauseMenuAction FrontEndPauseProcess(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    FrontEndProcess();

    switch (pFEVar->toDoNEW) {
    case FE_TODO_FRONTEND:
    case FE_TODO_DEBUGFRONT:
        return PAUSE_MENU_ACTION_QUIT;
    case FE_TODO_RESTART_GAME:
        return PAUSE_MENU_ACTION_RESTART;
    case FE_TODO_RELOAD_GAME:
        return PAUSE_MENU_ACTION_RELOAD;
    case FE_TODO_PAUSE:
        return PAUSE_MENU_ACTION_NONE;
    default:
        return PAUSE_MENU_ACTION_UNPAUSE;
    }
}

/*
================
FrontEndLoop

Runs the menus, picture after picture, until they lead somewhere else. A cheat starts the secret lap challenge from here. Returns what the game does
next
================
*/
eMainToDo FrontEndLoop(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    TimerSetup(&pFEVar->timer, 0, 0);
    pFEVar->demoTimer = TimerGet(&pFEVar->timer);
    pFEVar->frameCount = 1;

    if (pFEVar->isDoing == FE_TODO_FRONTEND && pFEVar->pCurrentMenu != FEMenuEntry(FE_ENTRY_PRESS_START)) {
        XGMusicPlay(11);
    }

    while (!sceGsSyncV(0)) {
    }

    do {
        InputGet();
        XClear(3);
        FrontEndProcess();
        FEPlayDolbyEffects();
        XGMusicControl(pFEVar->timer.time);
        VfxAntiAliasFrontEnd();
        XSwapBuffers();

        if ((gGameCheatsVar.playerCheats[0] & CHEAT_SUPER_RACE) && !pFEVar->bCheatMsgOnScreen) {
            gGameVar.level = 5;
            pFEVar->nextEntry = FE_ENTRY_PRESS_START;
            gGameVar.gameType = GAME_TYPE_STD;
            gGameVar.gameMode = GAME_MODE_GAME_ACTIVE;
            gGameVar.numLaps = 3;
            gGameVar.numBikes = 1;
            gGameVar.raceType = RACE_TYPE_SECRETLAPCHALLENGE;
            gGameVar.numPlayers = 1;
            gGameDataVar.players[0].engineNumber = 19;
            gGameDataVar.secretLapChallengeTime = 20000;
            pFEVar->toDoNEW = FE_TODO_GAME;
        }
    } while (pFEVar->isDoing == pFEVar->toDoNEW);

    switch (pFEVar->toDoNEW) {
    case FE_TODO_GAME:
        XGMusicStop(0);
        gPauseMenuVar.mode = PAUSE_MENU_MODE_UNPAUSED;
        return MAIN_TODO_GAME;
    case FE_TODO_FRONTEND:
        return MAIN_TODO_FRONTEND;
    case FE_TODO_DEBUGFRONT:
        XGMusicStop(0);
        return MAIN_TODO_DEBUG_FRONTEND;
    case FE_TODO_PAUSE:
        return MAIN_TODO_PAUSEMENU;
    case FE_TODO_GAME_WINNER_MOVIE:
        return MAIN_TODO_WINNER_MOVIE;
    default:
        XGMusicStop(0);
        return MAIN_TODO_QUIT;
    }
}

/*
================
FEMenuEntry

Returns the menu at one of the places where the front end can be entered
================
*/
sFEMenu *FEMenuEntry(eFrontEndEntry entry)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEMenu **ppMenus = pFEVar->pCurrFrontEnd->ppMenus;
    u16 *pEntrys = pFEVar->pCurrFrontEnd->pEntryPoints;

    return ppMenus[pEntrys[entry]];
}

/*
================
FrontEndEntry

Sets the menu that the front end begins with
================
*/
void FrontEndEntry(eFrontEndEntry initMenu)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    pFEVar->pCurrFrontEnd->startMenu = pFEVar->pCurrFrontEnd->pEntryPoints[initMenu];
}
