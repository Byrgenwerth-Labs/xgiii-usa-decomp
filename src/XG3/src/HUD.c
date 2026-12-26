// HUD.c -- the display during a race: place, laps, times, speed, shield, weapons

#include "common.h"

static void HudRenderPlayerRacePosition(u32 numPlayers, u32 player);
static void HudRenderPlayerLapCount(u32 numPlayers, u32 player);
static void HudRenderPlayerSpeed(u32 numPlayers, u32 player);
static void HudRenderPlayerInfo(u32 numPlayers, u32 player, tTime time);
static void HudRenderLapRecordBrokenTime(u32 numPlayers, u32 player, tTime time);
static void HudRenderRaceTimerHolder(u32 numPlayers, u32 player);
static void HudRenderRacePosHolder(u32 numPlayers, u32 player);
static void HudRenderLapBox(u32 numPlayers, u32 player);
static void HudRenderLapRecordBroken(u32 numPlayers, u32 player, tTime time);
static void HudRenderXButton(u32 numPlayers, u32 player, u32 xOffset);
static void HudRenderVerticalLines(u32 numPlayers, u32 player);
static void HudRenderBikesBehind(u32 numPlayers, u32 player);
static void HudRenderSpeedo(u32 numPlayers, u32 player);
static void HudRenderThrustShield(u32 numPlayers, u32 player, tTime time);
static void HudRenderAmmoGuage(u32 numPlayers, u32 player, tTime time);
static void HudRenderWeaponIcons(u32 numPlayers, u32 player, tTime time);
static void HudScaleWeapIcon(sVec2 *pVertIn, sVec2 *pVertOut, f32 xScale, f32 yScale);
static void HudCheckSfxToPlay(u32 numPlayers);
static void HudPlaySfx(void);
static void HudSfxCallBack(s16 wPlayId);
static void HudCalcPulseColour(sHudCols *pStartCol, sHudCols *pTargetCol, sHudCols *pResultCol, tTime time, u32 freq);

static u32 gHudSfxList[] = { 25, 32, 33, 31, 30, 25, 26, 39, 38, 34, 25, 44, 41, 37, 27 };
static sHudWeapIconScale gHudWeapIconScaleList[12] = {
    { 0, 0.0f, 0.0f },
    { 1, 335.0f, 230.0f },
    { 2, 244.0f, 307.0f },
    { 3, 383.0f, 186.0f },
    { 4, 339.0f, 224.0f },
    { 5, 256.0f, 309.0f },
    { 6, 256.0f, 256.0f },
    { 7, 256.0f, 256.0f },
    { 8, 298.0f, 231.0f },
    { 9, 256.0f, 256.0f },
    { 10, 332.0f, 232.0f },
    { 11, 256.0f, 256.0f }
};
static sHudCols gTeamCols[6] = {
    { 32.0f, 226.0f, 27.0f },
    { 226.0f, 36.0f, 36.0f },
    { 77.0f, 133.0f, 226.0f },
    { 211.0f, 87.0f, 198.0f },
    { 235.0f, 151.0f, 18.0f },
    { 77.0f, 200.0f, 226.0f }
};
sHudClass gHudVar;

/*
================
HudInit

Forgets all warnings, flashing times and texts of the players, and sets the race timer to ten minutes, stopped and counting down
================
*/
void HudInit(u32 numPlayers)
{
    sHudClass *pHudVar = &gHudVar;
    sHudWarnSfx *pHudWarnSfx;    // our name
    u32 player;
    u32 strCnt;
    u32 warnings;

    for (player = 0; player < numPlayers; player++) {
        pHudVar->weaponCycleStep[player] = 0;

        pHudVar->bWeapons[player] = false;
        pHudVar->bBoost[player] = false;

        pHudVar->bSGBoostFlash[player] = false;
        pHudVar->bSGMaxBoost[player] = false;

        pHudVar->lapTimeFlash[player].bFlash = false;
        pHudVar->bestTimeFlash[player].bFlash = false;
        pHudVar->lapRecordBroken[player].bFlash = false;

        pHudVar->playerHudInfo[player].racePos = 0;
        pHudVar->playerHudInfo[player].bikesAlive = 0;
        pHudVar->playerHudInfo[player].speed = 0;
        pHudVar->playerHudInfo[player].lapRecordTime = 0;
        pHudVar->playerHudInfo[player].timeLimit = 0;

        for (strCnt = 0; strCnt < HUD_STRING_MAX_STRINGS; strCnt++) {
            pHudVar->hudStrings[player].pFontStr[strCnt] = NULL;
        }

        for (warnings = 0; warnings < HUD_WARN_MAX; warnings++) {
            pHudVar->hudWarning[player][warnings].warningActive = false;
        }

        for (warnings = 0; warnings < HUD_WARN_SFX_MAX; warnings++) {
            pHudVar->warningSfx[warnings][player] = HUD_WARN_SFX_STATE_NONE;
        }
    }

    pHudWarnSfx = &pHudVar->hudWarnSfx;
    pHudWarnSfx->saying = false;
    pHudWarnSfx->sfxPlaying = false;
    pHudWarnSfx->warningPlaying = false;

    TimerSetup(&pHudVar->raceTimer, 600000, TIMER_PAUSED | TIMER_COUNTS_DOWN);
}

/*
================
HudTerm

Gives the texts of both players back
================
*/
void HudTerm(u32 numPlayers)
{
    sHudClass *pHudVar = &gHudVar;
    u32 player;
    u32 strCnt;

    for (player = 0; player < 2; player++) {
        for (strCnt = 0; strCnt < HUD_STRING_MAX_STRINGS; strCnt++) {
            if (pHudVar->hudStrings[player].pFontStr[strCnt] != NULL) {
                FontStrDelete(&pHudVar->hudStrings[player].pFontStr[strCnt]);
            }
        }
    }
}

/*
================
HudLvlInit

Does nothing
================
*/
void HudLvlInit(void)
{
}

/*
================
HudEnable

Switches the display of a player on
================
*/
void HudEnable(u32 player)
{
    sHudClass *pHudVar = &gHudVar;

    pHudVar->bEnabled[player] = true;
}

/*
================
HudDisable

Switches the display of a player off
================
*/
void HudDisable(u32 player)
{
    sHudClass *pHudVar = &gHudVar;

    pHudVar->bEnabled[player] = false;
}

/*
================
HudRenderPostRacePosition

Draws the player's place after the race, as long as the rest of the display is off. Not in time trials
================
*/
static void HudRenderPostRacePosition(u32 numPlayers, u32 player, tTime time)
{
    sGameClass *pGameVar = &gGameVar;
    sHudClass *pHudVar = &gHudVar;

    switch (pGameVar->raceType) {
    case RACE_TYPE_PRACTICE_RACE:
    case RACE_TYPE_CHAMPIONSHIP:
    case RACE_TYPE_DEATHMATCH:
    case RACE_TYPE_SECRETLAPCHALLENGE:
        FontSetScissor(false);
        if (numPlayers > 1) {
            FontSetBox(0, 0, 320, 256);
        } else {
            FontSetBox(0, 0, 640, 256);
        }
        FontSetKerning(false);

        XChangeToPipeLine(&gSpritePipe);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetTestMode(pHudVar->pBlock, 0x30000);
        DMAFontSetZBufMode(pHudVar->pBlock, 0x1000000A0);
        DMAFontSetClampMode(pHudVar->pBlock, 5);

        HudRenderRacePosHolder(numPlayers, player);

        DMAFontSetTestMode(pHudVar->pBlock, 0x70000);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);

        HudRenderPlayerRacePosition(numPlayers, player);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetZBufMode(pHudVar->pBlock, 0xA0);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);
        break;
    case RACE_TYPE_TIME_TRIAL:
        break;
    }
}

/*
================
HudRenderPostRaceContinueX

Draws the words to go on and the picture of the cross button, after a race
================
*/
static void HudRenderPostRaceContinueX(u32 numPlayers, u32 player, tTime time)
{
    sGameClass *pGameVar = &gGameVar;
    sHudClass *pHudVar = &gHudVar;
    u32 strLength;
    char buffer[64];
    f32 xPos;
    f32 yPos;

    switch (pGameVar->raceType) {
    case RACE_TYPE_PRACTICE_RACE:
    case RACE_TYPE_CHAMPIONSHIP:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_DEATHMATCH:
    case RACE_TYPE_SECRETLAPCHALLENGE:
        FontSetScissor(false);
        if (numPlayers > 1) {
            FontSetBox(0, 0, 320, 256);
        } else {
            FontSetBox(0, 0, 640, 256);
        }

        FontSetKerning(false);
        FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 3);
        FontSetJustify(FONT_JUSTIFY_NONE);

        XChangeToPipeLine(&gSpritePipe);

        pHudVar->pBlock = DMAOpen(240, 0);
        DMAFontSetTestMode(pHudVar->pBlock, 0x30000);
        DMAFontSetZBufMode(pHudVar->pBlock, 0x1000000A0);
        DMAFontSetClampMode(pHudVar->pBlock, 5);

        strcpy(buffer, LanguageGetText(118));
        strLength = FontLength(buffer);

        HudRenderXButton(numPlayers, player, strLength);

        DMAFontSetTestMode(pHudVar->pBlock, 0x70000);
        DMAClose(pHudVar->pBlock);
        DMASendBlock(pHudVar->pBlock);

        yPos = 58.0f;
        if (numPlayers > 1) {
            xPos = 140.0f - strLength;
        } else {
            xPos = 300.0f - strLength;
        }

        FontSetColour(0x80808080);
        FontPrint(xPos, yPos, buffer);

        pHudVar->pBlock = DMAOpen(240, 0);
        DMAFontSetZBufMode(pHudVar->pBlock, 0xA0);
        DMAClose(pHudVar->pBlock);
        DMASendBlock(pHudVar->pBlock);
        break;
    default:
        break;
    }
}

/*
================
HudRender

Draws the display of one player: panels and bars first, then the texts. After the player's race its place and,
in the replay, the button to go on
================
*/
void HudRender(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sGameClass *pGameVar = &gGameVar;

    if (!pHudVar->bEnabled[player]) {
        if (gPlayerVar.player[player].bRaceFinished) {
            HudRenderPostRacePosition(numPlayers, player, time);
        }

        if (GameIsRaceOver(time)) {
            if (pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE) {
                HudRenderPostRaceContinueX(numPlayers, player, time);
            }
        }

        return;
    }

    FontSetScissor(false);
    if (numPlayers > 1) {
        FontSetBox(0, 0, 320, 256);
    } else {
        FontSetBox(0, 0, 640, 256);
    }
    FontSetKerning(false);

    switch (pGameVar->raceType) {
    case RACE_TYPE_PRACTICE_RACE:
    case RACE_TYPE_CHAMPIONSHIP:
    case RACE_TYPE_DEATHMATCH:
    case RACE_TYPE_SECRETLAPCHALLENGE:
        XChangeToPipeLine(&gSpritePipe);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetTestMode(pHudVar->pBlock, 0x30000);
        DMAFontSetZBufMode(pHudVar->pBlock, 0x1000000A0);
        DMAFontSetClampMode(pHudVar->pBlock, 5);

        HudRenderRaceTimerHolder(numPlayers, player);
        HudRenderLapBox(numPlayers, player);
        HudRenderRacePosHolder(numPlayers, player);

        HudRenderSpeedo(numPlayers, player);
        HudRenderThrustShield(numPlayers, player, time);
        HudRenderAmmoGuage(numPlayers, player, time);
        HudRenderWeaponIcons(numPlayers, player, time);

        HudRenderVerticalLines(numPlayers, player);
        HudRenderBikesBehind(numPlayers, player);
        HudRenderLapRecordBroken(numPlayers, player, time);

        DMAFontSetTestMode(pHudVar->pBlock, 0x70000);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);

        HudRenderPlayerSpeed(numPlayers, player);
        HudRenderPlayerRacePosition(numPlayers, player);
        HudRenderPlayerLapCount(numPlayers, player);
        HudRenderPlayerInfo(numPlayers, player, time);
        HudRenderLapRecordBrokenTime(numPlayers, player, time);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetZBufMode(pHudVar->pBlock, 0xA0);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);
        break;
    case RACE_TYPE_TIME_TRIAL:
        XChangeToPipeLine(&gSpritePipe);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetTestMode(pHudVar->pBlock, 0x30000);
        DMAFontSetZBufMode(pHudVar->pBlock, 0x1000000A0);
        DMAFontSetClampMode(pHudVar->pBlock, 5);

        HudRenderRaceTimerHolder(numPlayers, player);
        HudRenderLapBox(numPlayers, player);

        HudRenderSpeedo(numPlayers, player);
        HudRenderThrustShield(numPlayers, player, time);

        HudRenderVerticalLines(numPlayers, player);

        DMAFontSetTestMode(pHudVar->pBlock, 0x70000);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);

        HudRenderPlayerSpeed(numPlayers, player);
        HudRenderPlayerLapCount(numPlayers, player);
        HudRenderPlayerInfo(numPlayers, player, time);

        pHudVar->pBlock = DMAOpen(240, 0);

        DMAFontSetZBufMode(pHudVar->pBlock, 0xA0);

        DMAClose(pHudVar->pBlock);

        DMASendBlock(pHudVar->pBlock);
        break;
    }

    HudCheckSfxToPlay(numPlayers);

    HudPlaySfx();
}

/*
================
HudRenderPlayerRacePosition

Prints the player's place and how many bikes are still alive. A text is only made anew when its number has changed
================
*/
static void HudRenderPlayerRacePosition(u32 numPlayers, u32 player)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sHudClass *pHudVar = &gHudVar;
    sGameClass *pGameVar = &gGameVar;
    sCycleClass *pCycleVar = &gCycleVar;
    char buffer[64];
    u32 racePos;
    u32 bikesAlive;
    u32 cycle;
    u32 strLength;
    s32 xPos;
    s32 yPos;

    if (gPlayerVar.player[player].bRaceFinished) {
        racePos = pRiderStatsVar->riderStats[player].racePosition;
    } else {
        racePos = gAIClass.raceAIBikeDetails[player].racePos;
    }

    bikesAlive = 0;
    for (cycle = 0; cycle < pGameVar->numBikes; cycle++) {
        if (!pCycleVar->pCycles[cycle]->gameFlow.bIsDead) {
            bikesAlive++;
        }
    }

    yPos = -112;
    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 2);
    FontSetJustify(FONT_JUSTIFY_NONE);

    if ((racePos != pHudVar->playerHudInfo[player].racePos)
            || (!pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION])) {
        pHudVar->playerHudInfo[player].racePos = racePos;

        if (pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION]) {
            FontStrDelete(&pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION]);
        }

        sprintf(buffer, "%d", racePos);
        strLength = FontLength(buffer);

        if (numPlayers == 1) {
            xPos = -278;
        } else {
            xPos = -118;
        }

        xPos += (37.0f - strLength) * 0.5f;

        pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION] = FontStrCreate(xPos, yPos, buffer);
        FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION], 0x80808080);
    }

    FontStrRender(pHudVar->hudStrings[player].pFontStr[HUD_STRING_PLAYER_POSITION]);

    yPos -= 1.0f;

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 1);
    FontSetJustify(FONT_JUSTIFY_NONE);

    if ((bikesAlive != pHudVar->playerHudInfo[player].bikesAlive)
            || (!pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE])) {
        pHudVar->playerHudInfo[player].bikesAlive = bikesAlive;

        if (pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE]) {
            FontStrDelete(&pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE]);
        }

        sprintf(buffer, "%d", bikesAlive);
        strLength = FontLength(buffer);

        if (numPlayers == 1) {
            xPos = -230;
        } else {
            xPos = -70;
        }

        xPos += (28.0f - strLength) * 0.5f;

        pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE] = FontStrCreate(xPos, yPos, buffer);
        FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE], 0x80808080);
    }

    FontStrRender(pHudVar->hudStrings[player].pFontStr[HUD_STRING_BIKES_ALIVE]);
}

/*
================
HudRenderPlayerLapCount

Prints the lap and the number of laps, as long as the player is in the race
================
*/
static void HudRenderPlayerLapCount(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    sGameClass *pGameVar = &gGameVar;
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    char buffer[64];
    u32 lapsCompleted;
    u32 numLaps;
    s32 xPos;

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    lapsCompleted = pRiderStatsVar->riderStats[player].lapsCompleted;
    numLaps = pGameVar->numLaps;

    if (lapsCompleted > numLaps) {
        lapsCompleted = numLaps;
    }

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 1);
    FontSetJustify(FONT_JUSTIFY_NONE);

    if ((lapsCompleted != pHudVar->playerHudInfo[player].lapsCompleted)
            || (!pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED])) {
        pHudVar->playerHudInfo[player].lapsCompleted = lapsCompleted;

        if (pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED]) {
            FontStrDelete(&pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED]);
        }

        sprintf(buffer, "%d", lapsCompleted + 1);

        if (numPlayers == 1) {
            xPos = -299;
        } else {
            xPos = -139;
        }

        pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED] = FontStrCreate(xPos, 60, buffer);
        FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED], 0x80808080);
    }

    FontStrRender(pHudVar->hudStrings[player].pFontStr[HUD_STRING_LAPS_COMPLETED]);

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 2);
    FontSetJustify(FONT_JUSTIFY_NONE);

    if ((numLaps != pHudVar->playerHudInfo[player].numLaps)
            || (!pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS])) {
        pHudVar->playerHudInfo[player].numLaps = numLaps;

        if (pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS]) {
            FontStrDelete(&pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS]);
        }

        sprintf(buffer, "%d", numLaps);

        if (numPlayers == 1) {
            xPos = -288;
        } else {
            xPos = -128;
        }

        pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS] = FontStrCreate(xPos, 71, buffer);
        FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS], 0x80808000);
    }

    FontStrRender(pHudVar->hudStrings[player].pFontStr[HUD_STRING_NUM_LAPS]);
}

/*
================
HudRenderPlayerSpeed

Prints the speed. From 1000 miles per hour on it is any number, in yellow
================
*/
static void HudRenderPlayerSpeed(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    char buffer[64];
    u32 strLength;
    s32 xPos;
    u32 mph;
    bool bColourChange;

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 1);
    FontSetJustify(FONT_JUSTIFY_NON_PROP);
    FontSetNonPropWidth(16);

    mph = pCycleVar->pCycles[player]->control.milesPerHour * gControlClass.speedoScale;
    bColourChange = false;

    if (mph >= 1000) {
        mph = RandomGetNDRange(100, 999);
        bColourChange = true;
    }

    if ((mph != pHudVar->playerHudInfo[player].speed)
            || (!pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL])) {
        pHudVar->playerHudInfo[player].speed = mph;

        if (pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL]) {
            FontStrDelete(&pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL]);
        }

        sprintf(buffer, "%d", mph);
        strLength = FontLength(buffer);

        if (numPlayers == 1) {
            xPos = 294 - strLength;
        } else {
            xPos = 134 - strLength;
        }

        pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL] = FontStrCreate(xPos, 36, buffer);

        if (bColourChange) {
            FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL], 0x80808000);
        } else {
            FontStrUpdateCol(pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL], 0x80808080);
        }
    }

    FontStrRender(pHudVar->hudStrings[player].pFontStr[HUD_STRING_MPH_VAL]);
}

/*
================
HudRenderPlayerInfo

Prints the time left, the lap record of the track and the time of the lap. After a new best time the record,
and after each lap its time, flash for five seconds
================
*/
static void HudRenderPlayerInfo(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameDataClass *pGameDataVar = &gGameDataVar;
    sGameClass *pGameVar = &gGameVar;
    char buffer[64];
    tTime timeLeft;
    u32 lapRecordTime;
    u32 lapsCompleted;
    u32 lapTime;
    f32 xCentre;
    f32 xPos;
    f32 yPos;

    if (numPlayers == 1) {
        xCentre = 320.0f;
    } else {
        xCentre = 160.0f;
    }

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 0);
    FontSetJustify(FONT_JUSTIFY_NONE);

    // the time left
    {
        u32 mins;
        u32 secs;
        u32 msecs;

        timeLeft = TimerGet(&pHudVar->raceTimer);

        mins = timeLeft / 60000;
        secs = timeLeft / 1000 % 60;
        msecs = timeLeft / 10 % 100;

        sprintf(buffer, "%01d.%02d.%02d", mins, secs, msecs);
        FontLength(buffer);

        xPos = xCentre - 90.0f;
        yPos = -79.0f;
        FontSetColour(0x80808080);
        FontPrint(xPos, yPos, buffer);
    }

    if (pGameVar->raceType == RACE_TYPE_TIME_TRIAL) {
        lapRecordTime = pGameDataVar->timeTrialTimes[pGameVar->level - 1];
    } else if (pGameVar->raceType == RACE_TYPE_SECRETLAPCHALLENGE) {
        lapRecordTime = pGameDataVar->secretLapChallengeTime;
    } else {
        lapRecordTime = pGameDataVar->bestLapTimes[pGameVar->level - 1];
    }

    // the record
    {
        u32 mins;
        u32 secs;
        u32 msecs;

        pHudVar->playerHudInfo[player].lapRecordTime = lapRecordTime;

        mins = lapRecordTime / 60000;
        secs = lapRecordTime / 1000 % 60;
        msecs = lapRecordTime / 10 % 100;

        sprintf(buffer, "%01d.%02d.%02d", mins, secs, msecs);
        FontLength(buffer);

        xPos = xCentre - 90.0f;
        yPos = -95.0f;

        if (pHudVar->bestTimeFlash[player].bFlash) {
            tTime startFlashTime;

            startFlashTime = pHudVar->bestTimeFlash[player].startFlashTime;

            if ((time - startFlashTime) % 1000 > 500) {
                FontSetColour(0x80808080);
            } else {
                FontSetColour(0x80802020);
            }

            if (time - startFlashTime > 5000) {
                pHudVar->bestTimeFlash[player].bFlash = false;
            }
        } else {
            FontSetColour(0x80808080);
        }

        FontPrint(xPos, yPos, buffer);
    }

    // the lap
    {
        u32 mins;
        u32 secs;
        u32 msecs;

        FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 1);
        FontSetJustify(FONT_JUSTIFY_NON_PROP);
        FontSetNonPropWidth(16);

        lapsCompleted = pRiderStatsVar->riderStats[player].lapsCompleted;

        if (pHudVar->lapTimeFlash[player].bFlash) {
            tTime startFlashTime;

            lapTime = pRiderStatsVar->riderStats[player].lapTimes[lapsCompleted - 1];

            mins = lapTime / 60000;
            secs = lapTime / 1000 % 60;
            msecs = lapTime / 10 % 100;

            startFlashTime = pHudVar->lapTimeFlash[player].startFlashTime;

            if ((time - startFlashTime) % 1000 > 500) {
                FontSetColour(0x80808080);
            } else {
                FontSetColour(0x80802020);
            }

            if (time - startFlashTime > 5000) {
                pHudVar->lapTimeFlash[player].bFlash = false;
            }
        } else {
            if (!pRiderStatsVar->riderStats[player].bRaceStarted) {
                msecs = 0;
                secs = 0;
                mins = 0;
            } else {
                lapTime = time - pRiderStatsVar->riderStats[player].lapTimes[lapsCompleted];

                mins = lapTime / 60000;
                secs = lapTime / 1000 % 60;
                msecs = lapTime / 10 % 100;
            }

            FontSetColour(0x80808080);
        }

        xPos = xCentre - 121.0f;
        yPos = -110.0f;

        sprintf(buffer, "%01d", mins);
        FontPrint(xPos, yPos, buffer);
        xPos += 16.0f;

        sprintf(buffer, ".");
        FontSetNonPropWidth(5);
        FontPrint(xPos, yPos, buffer);
        xPos += 5.0f;

        sprintf(buffer, "%02d", secs);
        FontSetNonPropWidth(16);
        FontPrint(xPos, yPos, buffer);
        xPos += 32.0f;

        sprintf(buffer, ".");
        FontSetNonPropWidth(5);
        FontPrint(xPos, yPos, buffer);
        xPos += 5.0f;

        sprintf(buffer, "%02d", msecs);
        FontSetNonPropWidth(16);
        FontPrint(xPos, yPos, buffer);
    }
}

/*
================
HudRenderLapRecordBrokenTime

Prints the time of a broken lap record, with the fading of its box
================
*/
static void HudRenderLapRecordBrokenTime(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    char buffer[64];
    tTime elapsedTime;
    tTime lapTime;
    u32 lapsCompleted;
    u32 trans;
    u32 colour;
    u32 mins;    // our name
    u32 secs;    // our name
    u32 msecs;    // our name
    f32 xPos;
    f32 yPos;

    if (!pHudVar->lapRecordBroken[player].bFlash) {
        return;
    }

    elapsedTime = time - pHudVar->lapRecordBroken[player].startFlashTime;

    if (elapsedTime >= 0 && elapsedTime <= 1000) {
        trans = elapsedTime * 0.128f;
    } else if (elapsedTime > 1000 && elapsedTime <= 4000) {
        trans = 128;
    } else {
        elapsedTime -= 4000;
        trans = 128.0f - elapsedTime * 0.128f;
    }

    lapsCompleted = pRiderStatsVar->riderStats[player].lapsCompleted;
    lapTime = pRiderStatsVar->riderStats[player].lapTimes[lapsCompleted];

    // nothing reads these three: they are worked out again below, for the lap before
    mins = lapTime / 60000;
    secs = lapTime / 1000 % 60;
    msecs = lapTime / 10 % 100;

    colour = (trans << 24) | 0x303786;

    FontSetGroupFont(pHudVar->pHudSprites->pFontGroup, 1);
    FontSetJustify(FONT_JUSTIFY_NON_PROP);
    FontSetNonPropWidth(16);

    lapsCompleted = pRiderStatsVar->riderStats[player].lapsCompleted;
    lapTime = pRiderStatsVar->riderStats[player].lapTimes[lapsCompleted - 1];

    mins = lapTime / 60000;
    secs = lapTime / 1000 % 60;
    msecs = lapTime / 10 % 100;

    FontSetColour(colour);

    if (numPlayers > 1) {
        xPos = 24.0f;
        yPos = -55.0f;
    } else {
        xPos = -45.0f;
        yPos = -107.0f;
    }

    sprintf(buffer, "%01d", mins);
    FontPrint(xPos, yPos, buffer);
    xPos += 16.0f;

    sprintf(buffer, ".");
    FontSetNonPropWidth(5);
    FontPrint(xPos, yPos, buffer);
    xPos += 5.0f;

    sprintf(buffer, "%02d", secs);
    FontSetNonPropWidth(16);
    FontPrint(xPos, yPos, buffer);
    xPos += 32.0f;

    sprintf(buffer, ".");
    FontSetNonPropWidth(5);
    FontPrint(xPos, yPos, buffer);
    xPos += 5.0f;

    sprintf(buffer, "%02d", msecs);
    FontSetNonPropWidth(16);
    FontPrint(xPos, yPos, buffer);
}

/*
================
HudRenderRaceTimerHolder

Draws the panel of the times with its words for the best lap and the time limit, and the storm logo
================
*/
static void HudRenderRaceTimerHolder(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    u32 i;
    sVec2 raceTimer_Verts[4] = {
        { 194.0f, -115.0f },
        { 322.0f, -115.0f },
        { 194.0f, -51.0f },
        { 322.0f, -51.0f }
    };
    sVec2 bestLap_Verts[4] = {
        { 231.0f, -100.0f },
        { 295.0f, -100.0f },
        { 231.0f, -92.0f },
        { 295.0f, -92.0f }
    };
    sVec2 timeLimit_Verts[4] = {
        { 231.0f, -84.0f },
        { 295.0f, -84.0f },
        { 231.0f, -76.0f },
        { 295.0f, -76.0f }
    };
    sVec2 stormLogo_Verts[4] = {
        { 224.0f, -65.0f },
        { 352.0f, -65.0f },
        { 224.0f, -33.0f },
        { 352.0f, -33.0f }
    };

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            raceTimer_Verts[i].x -= 160.0f;
            bestLap_Verts[i].x -= 160.0f;
            timeLimit_Verts[i].x -= 160.0f;
            stormLogo_Verts[i].x -= 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 44.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[24]);
    DMAHUDSetSprite(pHudVar->pBlock, raceTimer_Verts);

    DMAFontSetColour(pHudVar->pBlock, 10.0f, 13.0f, 168.0f, 128.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[31]);
    DMAHUDSetSprite(pHudVar->pBlock, bestLap_Verts);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 0.0f, 128.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[32]);
    DMAHUDSetSprite(pHudVar->pBlock, timeLimit_Verts);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 90.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[33]);
    DMAHUDSetSprite(pHudVar->pBlock, stormLogo_Verts);
}

/*
================
HudRenderRacePosHolder

Draws the panel of the place, with the stroke between place and number of bikes
================
*/
static void HudRenderRacePosHolder(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    u32 i;
    sVec2 racePos_Verts[4] = {
        { -279.0f, -115.0f },
        { -151.0f, -115.0f },
        { -279.0f, -83.0f },
        { -151.0f, -83.0f }
    };
    sVec2 slash_Verts[4] = {
        { -237.0f, -112.0f },
        { -229.0f, -112.0f },
        { -237.0f, -104.0f },
        { -229.0f, -104.0f }
    };

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            racePos_Verts[i].x += 160.0f;
            slash_Verts[i].x += 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 44.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[23]);
    DMAHUDSetSprite(pHudVar->pBlock, racePos_Verts);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[34]);
    DMAHUDSetSprite(pHudVar->pBlock, slash_Verts);
}

/*
================
HudRenderLapBox

Draws the panel of the laps, as long as the player is in the race
================
*/
static void HudRenderLapBox(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    u32 i;
    sVec2 lapBox_Verts[4] = {
        { -305.0f, 57.0f },
        { -241.0f, 57.0f },
        { -305.0f, 89.0f },
        { -241.0f, 89.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            lapBox_Verts[i].x += 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 44.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[25]);
    DMAHUDSetSprite(pHudVar->pBlock, lapBox_Verts);
}

/*
================
HudRenderLapRecordBroken

Draws the box behind the time of a broken lap record: it fades in for a second, stays for three and fades out
================
*/
static void HudRenderLapRecordBroken(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    f32 trans;
    tTime elapsedTime;
    sVec2 lapRecordBox_Verts[4] = {
        { -128.0f, -122.0f },
        { 128.0f, -122.0f },
        { -128.0f, -58.0f },
        { 128.0f, -58.0f }
    };
    sVec2 lapRecordBox2P_Verts[4] = {
        { 6.0f, -66.0f },
        { 134.0f, -66.0f },
        { 6.0f, -34.0f },
        { 134.0f, -34.0f }
    };

    if (!pHudVar->lapRecordBroken[player].bFlash) {
        return;
    }

    elapsedTime = time - pHudVar->lapRecordBroken[player].startFlashTime;

    if (elapsedTime >= 5000) {
        pHudVar->lapRecordBroken[player].bFlash = false;
        return;
    }

    if (elapsedTime >= 0 && elapsedTime <= 1000) {
        trans = elapsedTime * 0.128f;
    } else if (elapsedTime > 1000 && elapsedTime <= 4000) {
        trans = 128.0f;
    } else {
        elapsedTime -= 4000;
        trans = 128.0f - elapsedTime * 0.128f;
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, trans);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    if (numPlayers > 1) {
        DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[38]);
        DMAHUDSetSprite(pHudVar->pBlock, lapRecordBox2P_Verts);
    } else {
        DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[35]);
        DMAHUDSetSprite(pHudVar->pBlock, lapRecordBox_Verts);
    }
}

/*
================
HudRenderXButton

Draws the picture of the cross button. xOffset is the length of the words beside it
================
*/
static void HudRenderXButton(u32 numPlayers, u32 player, u32 xOffset)
{
    sHudClass *pHudVar = &gHudVar;
    u32 i;
    sVec2 xButton_Verts[4] = {
        { 268.0f, 65.0f },
        { 300.0f, 65.0f },
        { 268.0f, 81.0f },
        { 300.0f, 81.0f }
    };

    for (i = 0; i < 4; i++) {
        xButton_Verts[i].x -= xOffset / 2;
        xButton_Verts[i].x += 16.0f;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            xButton_Verts[i].x -= 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[37]);
    DMAHUDSetSprite(pHudVar->pBlock, xButton_Verts);
}

/*
================
HudRenderVerticalLines

Draws the lines at the left and right edges with their ends, as long as the player is in the race
================
*/
static void HudRenderVerticalLines(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    u32 i;
    f32 lineHeight;
    sVec2 leftLineTop_Verts[4] = {
        { -289.0f, -115.0f },
        { -273.0f, -115.0f },
        { -289.0f, -107.0f },
        { -273.0f, -107.0f }
    };
    sVec2 rightLineTop_Verts[4] = {
        { 305.0f, -115.0f },
        { 289.0f, -115.0f },
        { 305.0f, -107.0f },
        { 289.0f, -107.0f }
    };
    sVec2 leftLine_Verts[4] = {
        { -289.0f, -107.0f },
        { -274.0f, -107.0f },
        { -289.0f, 0.0f },
        { -274.0f, 0.0f }
    };
    sVec2 rightLine_Verts[4] = {
        { 305.0f, -107.0f },
        { 289.0f, -107.0f },
        { 305.0f, 0.0f },
        { 289.0f, 0.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            leftLineTop_Verts[i].x += 160.0f;
            leftLine_Verts[i].x += 160.0f;
            rightLineTop_Verts[i].x -= 160.0f;
            rightLine_Verts[i].x -= 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 44.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);

    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[26]);
    DMAHUDSetSprite(pHudVar->pBlock, leftLineTop_Verts);

    lineHeight = 142.0f;
    leftLine_Verts[2].y = leftLine_Verts[3].y = leftLine_Verts[0].y + lineHeight;
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[27]);
    DMAHUDSetSprite(pHudVar->pBlock, leftLine_Verts);

    leftLineTop_Verts[2].y = leftLineTop_Verts[3].y = 35.0f;
    leftLineTop_Verts[0].y = leftLineTop_Verts[1].y = 43.0f;
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[26]);
    DMAHUDSetSprite(pHudVar->pBlock, leftLineTop_Verts);

    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[26]);
    DMAHUDSetSprite(pHudVar->pBlock, rightLineTop_Verts);

    lineHeight = 130.0f;
    rightLine_Verts[2].y = rightLine_Verts[3].y = rightLine_Verts[0].y + lineHeight;
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[27]);
    DMAHUDSetSprite(pHudVar->pBlock, rightLine_Verts);

    rightLineTop_Verts[2].y = rightLineTop_Verts[3].y = 23.0f;
    rightLineTop_Verts[0].y = rightLineTop_Verts[1].y = 31.0f;
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[26]);
    DMAHUDSetSprite(pHudVar->pBlock, rightLineTop_Verts);
}

f32 transG = 128.0f;

/*
================
HudRenderBikesBehind

Draws a mark in the colour of its team at the lower edge for each bike behind the player, from 110 units on, the more opaque the nearer it is
================
*/
static void HudRenderBikesBehind(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sGameClass *pGameVar = &gGameVar;
    sAIClass *pAIClass = &gAIClass;
    sAIOvertakeInfo *pOvertakeInfo;
    u32 cycle;
    u32 team;
    f32 width;
    f32 startXPos;
    f32 xPos;
    f32 dist;
    f32 angle;
    f32 trans;
    sVec2 bikeBehind_Verts[4] = {
        { -300.0f, 87.0f },
        { -268.0f, 87.0f },
        { -300.0f, 103.0f },
        { -268.0f, 103.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (gCameraVar.camera[player].bLookBack) {
        return;
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 64.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);

    if (numPlayers > 1) {
        width = 260.0f;
        startXPos = -140.0f;
    } else {
        width = 580.0f;
        startXPos = -300.0f;
    }

    AILocateOvertakingCycles(player, 110.0f);
    pOvertakeInfo = &pAIClass->overtakeInfo[player];

    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[30]);

    for (cycle = 0; cycle < pGameVar->numBikes; cycle++) {
        dist = pOvertakeInfo->bikeDistance[cycle];
        if ((cycle == player) || (dist > 0.0f)) {
            continue;
        }

        angle = pOvertakeInfo->bikeAngle[cycle];
        team = pCycleVar->pCycles[cycle]->team;

        angle += 1.0f;
        xPos = startXPos + ((angle * width) * 0.5f);

        bikeBehind_Verts[0].x = bikeBehind_Verts[2].x = xPos;
        bikeBehind_Verts[1].x = bikeBehind_Verts[3].x = xPos + 32.0f;

        dist = -dist;

        if (dist < 10.0f) {
            trans = 128.0f;
        } else {
            trans = 128.0f - ((dist - 10.0f) * 1.28f);
        }

        DMAFontSetColour(pHudVar->pBlock, gTeamCols[team].r, gTeamCols[team].g, gTeamCols[team].b, trans);
        DMAHUDSetSprite(pHudVar->pBlock, bikeBehind_Verts);
    }
}

/*
================
HudFlashSGBoost

Lets the bar of revs be red, or not, while the player presses the thrust in time with the countdown
================
*/
void HudFlashSGBoost(u32 player, bool flash)
{
    sHudClass *pHudVar = &gHudVar;

    pHudVar->bSGBoostFlash[player] = flash;
}

/*
================
HudPlayerGetsMaxBoost

Notes that a player has the strongest push at the start
================
*/
void HudPlayerGetsMaxBoost(u32 player)
{
    sHudClass *pHudVar = &gHudVar;

    pHudVar->bSGMaxBoost[player] = true;
}

/*
================
HudRenderSpeedo

Draws the speedometer: the bar of revs grows with speed and turbo, red while the start turbo flashes
================
*/
static void HudRenderSpeedo(u32 numPlayers, u32 player)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sControl *pControl;
    u32 i;
    u32 alphaTest;
    u32 revMeter;
    sVec2 speedo_Verts[4] = {
        { 238.0f, 32.5f },
        { 366.0f, 32.5f },
        { 238.0f, 48.5f },
        { 366.0f, 48.5f }
    };
    sVec2 speedoGrey_Verts[4] = {
        { 208.0f, 34.0f },
        { 240.0f, 34.0f },
        { 208.0f, 65.0f },
        { 240.0f, 65.0f }
    };
    sVec2 revMeter_Verts[4] = {
        { 225.0f, 51.0f },
        { 353.0f, 51.0f },
        { 225.0f, 83.0f },
        { 353.0f, 83.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            speedo_Verts[i].x -= 160.0f;
            speedoGrey_Verts[i].x -= 160.0f;
            revMeter_Verts[i].x -= 160.0f;
        }
    }

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);

    pControl = &pCycleVar->pCycles[player]->control;
    revMeter = pControl->thrust * 100.0f + pControl->boost * (28.0f / gControlClass.boostPower);

    // the panel
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[17]);
    DMAHUDSetSprite(pHudVar->pBlock, speedo_Verts);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 64.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[18]);
    DMAHUDSetSprite(pHudVar->pBlock, speedoGrey_Verts);

    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[19]);
    DMAHUDSetSprite(pHudVar->pBlock, revMeter_Verts);

    // the bar: the alpha test cuts the texture off behind the value
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 2, 2, 2, 128);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    alphaTest = 128 - revMeter * 78 / 128;
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000B | ((u64) alphaTest << 4));
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[19]);
    DMAHUDSetSprite(pHudVar->pBlock, revMeter_Verts);

    // its frame
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 0.0f, 0.0f, 0.0f, 128.0f);
    if (pHudVar->bSGBoostFlash[player]) {
        DMAFontSetColour(pHudVar->pBlock, 128.0f, 0.0f, 0.0f, 128.0f);
    }
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[20]);
    DMAHUDSetSprite(pHudVar->pBlock, revMeter_Verts);
}

/*
================
HudRenderThrustShield

Draws the shield's bar. Below a third it pulses in red, and warnings are spoken below a third and a sixth
================
*/
static void HudRenderThrustShield(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sGameClass *pGameVar = &gGameVar;
    sHudWarning *pHudWarning;
    u32 alphaTest;
    u32 i;
    s32 shield;
    s32 shieldMax;
    bool bBoost;
    sHudCols resultCol;
    sHudCols startCol;
    sHudCols targetCol;
    sVec2 thrustShield_Verts[4] = {
        { 216.0f, 49.0f },
        { 280.0f, 49.0f },
        { 216.0f, 81.0f },
        { 280.0f, 81.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            thrustShield_Verts[i].x -= 160.0f;
        }
    }

    if (pGameVar->raceType == RACE_TYPE_TIME_TRIAL) {
        bBoost = pCycleVar->pCycles[player]->bBoost;

        if (bBoost && !pHudVar->bBoost[player]) {
            pHudVar->bBoost[player] = true;

            pHudVar->warningSfx[HUD_WARN_SFX_BOOST_ENABLED][player] = HUD_WARN_SFX_STATE_TO_SAY;
        }
    }

    shield = pCycleVar->pCycles[player]->shield;
    shieldMax = pCycleVar->pCycles[player]->shieldMax;

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 64.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[21]);
    DMAHUDSetSprite(pHudVar->pBlock, thrustShield_Verts);

    // the bar: the alpha test cuts the texture off behind the value
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 2, 2, 2, 128);
    alphaTest = 128 - shield * 40 / shieldMax;
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000B | ((u64) alphaTest << 4));
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[21]);
    DMAHUDSetSprite(pHudVar->pBlock, thrustShield_Verts);

    if (shield < shieldMax / 3) {
        pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_SHIELD_LOW];

        if (!pHudWarning->warningActive) {
            pHudWarning->warningActive = true;
            pHudWarning->warningTime = time;
            pHudWarning->sfxPlayTime = time;
        }

        if (shield > shieldMax / 6 && !pHudWarning->warningSfx[0] && !pHudWarning->warningSfx[1] && !pHudWarning->warningSfx[2]) {
            pHudVar->warningSfx[HUD_WARN_SFX_SHIELD_LOW][player] = HUD_WARN_SFX_STATE_TO_SAY;
            pHudWarning->warningSfx[0] = true;
        }

        if (shield <= shieldMax / 6 && shield > 20 && !pHudWarning->warningSfx[1] && !pHudWarning->warningSfx[2]) {
            if (pHudVar->warningSfx[HUD_WARN_SFX_SHIELD_LOW][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                pHudVar->warningSfx[HUD_WARN_SFX_SHIELD_LOW][player] = HUD_WARN_SFX_STATE_NONE;
            }

            pHudVar->warningSfx[HUD_WARN_SFX_SHIELD_CRITICAL][player] = HUD_WARN_SFX_STATE_TO_SAY;
            pHudWarning->warningSfx[1] = true;
        }

        if (time - pHudWarning->sfxPlayTime > 5000) {
            pHudWarning->sfxPlayTime = time;
        }

        startCol.r = 64 - shield / 8;
        startCol.g = 16.0f;
        startCol.b = shield / 8 + 16;

        targetCol.r = 128 - shield / 6;
        targetCol.g = 16.0f;
        targetCol.b = shield / 8 + 16;

        HudCalcPulseColour(&startCol, &targetCol, &resultCol, time - pHudWarning->warningTime, shield * 3);

        DMAFontSetColour(pHudVar->pBlock, resultCol.r, resultCol.g, resultCol.b, 128.0f);
    } else {
        pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_SHIELD_LOW];

        if (pHudWarning->warningActive == true) {
            for (i = 0; i < 3; i++) {
                if (pHudVar->warningSfx[i][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                    pHudVar->warningSfx[i][player] = HUD_WARN_SFX_STATE_NONE;
                }

                pHudWarning->warningSfx[i] = false;
            }

            pHudWarning->warningActive = false;
        }

        DMAFontSetColour(pHudVar->pBlock, 0.0f, 0.0f, 0.0f, 128.0f);
    }

    // the frame
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[22]);
    DMAHUDSetSprite(pHudVar->pBlock, thrustShield_Verts);
}

/*
================
HudRenderAmmoGuage

Draws the bar of the ammunition. Below a quarter it pulses in red, and a warning is spoken once
================
*/
static void HudRenderAmmoGuage(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sHudWarning *pHudWarning;
    u32 alphaTest;
    u32 i;
    s32 ammo;
    s32 ammoMax;
    sHudCols resultCol;
    sHudCols startCol;
    sHudCols targetCol;
    sVec2 ammo_Verts[4] = {
        { -289.0f, 44.0f },
        { -161.0f, 44.0f },
        { -289.0f, 76.0f },
        { -161.0f, 76.0f }
    };
    sVec2 ammoGrey_Verts[4] = {
        { -269.0f, 43.0f },
        { -205.0f, 43.0f },
        { -269.0f, 77.0f },
        { -205.0f, 77.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            ammo_Verts[i].x += 160.0f;
            ammoGrey_Verts[i].x += 160.0f;
        }
    }

    ammo = pCycleVar->pCycles[player]->ammo;
    ammoMax = pCycleVar->pCycles[player]->ammoMax;

    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 64.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[16]);
    DMAHUDSetSprite(pHudVar->pBlock, ammoGrey_Verts);

    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 64.0f);
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[15]);
    DMAHUDSetSprite(pHudVar->pBlock, ammo_Verts);

    // the bar: the alpha test cuts the texture off behind the value
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 128.0f);
    alphaTest = 128 - ammo * 78 / ammoMax;
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000B | ((u64) alphaTest << 4));
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[15]);
    DMAHUDSetSprite(pHudVar->pBlock, ammo_Verts);

    if (ammo < ammoMax / 4) {
        pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_AMMO_LOW];

        if (!pHudWarning->warningActive) {
            pHudWarning->warningActive = true;
            pHudWarning->warningTime = time;
            pHudWarning->sfxPlayTime = time;

            pHudVar->warningSfx[HUD_WARN_SFX_AMMO_LOW][player] = HUD_WARN_SFX_STATE_TO_SAY;
        }

        startCol.r = 64 - ammo / 6;
        startCol.g = 16.0f;
        startCol.b = ammo / 6 + 16;

        targetCol.r = 128 - ammo / 6;
        targetCol.g = 16.0f;
        targetCol.b = ammo / 6 + 16;

        HudCalcPulseColour(&startCol, &targetCol, &resultCol, time - pHudWarning->warningTime, ammo * 3);

        DMAFontSetColour(pHudVar->pBlock, resultCol.r, resultCol.g, resultCol.b, 128.0f);
    } else {
        pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_AMMO_LOW];

        if (pHudWarning->warningActive == true) {
            for (i = 0; i < 2; i++) {
                if (pHudVar->warningSfx[HUD_WARN_SFX_AMMO_EXHAUSTED + i][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                    pHudVar->warningSfx[HUD_WARN_SFX_AMMO_EXHAUSTED + i][player] = HUD_WARN_SFX_STATE_NONE;
                }
            }

            pHudWarning->warningSfx[0] = false;
            pHudWarning->warningActive = false;
        }

        DMAFontSetColour(pHudVar->pBlock, 0.0f, 0.0f, 0.0f, 128.0f);
    }

    // the frame
    DMAFontSetTestMode(pHudVar->pBlock, 0x3000F);
    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[14]);
    DMAHUDSetSprite(pHudVar->pBlock, ammo_Verts);
}

/*
================
HudRenderWeaponIcons

Draws the chosen weapon between the one before and the one after, each scaled to the shape of its picture. While the
player changes the weapon, the pictures move on by one place in eight steps. Also sets the warnings about the weapons
================
*/
static void HudRenderWeaponIcons(u32 numPlayers, u32 player, tTime time)
{
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sCycle *pCycle;
    sPlayerWep *pWep[4];
    sHudWarning *pHudWarning;
    u32 weaponCycleStep;
    u32 i;
    bool bWeapons;
    f32 alphaVals[4];
    sVec2 wepIconPosTemp[4];
    sVec2 wepIconScalePos[4];
    sVec2 wepIconPosNext[4] = {
        { -264.0f, 35.0f },
        { -240.0f, 35.0f },
        { -264.0f, 47.0f },
        { -240.0f, 47.0f }
    };
    sVec2 wepIconPosCur[4] = {
        { -236.0f, 42.0f },
        { -204.0f, 42.0f },
        { -236.0f, 58.0f },
        { -204.0f, 58.0f }
    };
    sVec2 wepIconPosPrev[4] = {
        { -215.0f, 61.0f },
        { -191.0f, 61.0f },
        { -215.0f, 73.0f },
        { -191.0f, 73.0f }
    };

    if (gPlayerVar.player[player].bRaceFinished) {
        return;
    }

    if (numPlayers > 1) {
        for (i = 0; i < 4; i++) {
            wepIconPosNext[i].x += 160.0f;
            wepIconPosCur[i].x += 160.0f;
            wepIconPosPrev[i].x += 160.0f;
        }
    }

    DMAFontSetBlendMode(pHudVar->pBlock, 0, 1, 0, 1, 32);
    DMAFontSetPosition(pHudVar->pBlock, 0.0f, 0.0f, 1.0f);

    // the frames
    DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, 42.0f);
    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[12]);
    DMAHUDSetSprite(pHudVar->pBlock, wepIconPosCur);

    DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[13]);
    DMAHUDSetSprite(pHudVar->pBlock, wepIconPosNext);
    DMAHUDSetSprite(pHudVar->pBlock, wepIconPosPrev);

    pCycle = pCycleVar->pCycles[player];
    bWeapons = pCycle->bWeapons;

    if (bWeapons && !pHudVar->bWeapons[player]) {
        pHudVar->bWeapons[player] = true;

        pHudVar->warningSfx[HUD_WARN_SFX_SYSTEMS_ACTIVE][player] = HUD_WARN_SFX_STATE_TO_SAY;
    }

    if (pCycle->weaponCnt == 0) {
        return;
    }

    if (!pCycle->bWeaponChanging) {
        if (pCycle->weaponAffect.affected != WEAPON_EMP && pCycle->weaponAffect.affected != WEAPON_LEECH) {
            pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_ENERGY_DRAIN];

            if (pHudWarning->warningActive == true) {
                pHudWarning->warningActive = false;

                if (pHudVar->warningSfx[HUD_WARN_SFX_ENERGY_DRAIN][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                    pHudVar->warningSfx[HUD_WARN_SFX_ENERGY_DRAIN][player] = HUD_WARN_SFX_STATE_NONE;
                }
            }

            pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_WEAPONS_OFFLINE];

            if (pHudWarning->warningActive == true) {
                pHudWarning->warningActive = false;

                pHudVar->warningSfx[HUD_WARN_SFX_WEAPONS_ONLINE][player] = HUD_WARN_SFX_STATE_TO_SAY;
            }

            if (pCycle->ammo == 0.0f) {
                alphaVals[0] = alphaVals[1] = alphaVals[2] = 32.0f;
            } else {
                alphaVals[0] = alphaVals[2] = 64.0f;
                alphaVals[1] = 128.0f;
            }
        } else {
            switch (pCycle->weaponAffect.affected) {
            case WEAPON_EMP:
                pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_ENERGY_DRAIN];

                if (pHudWarning->warningActive == true) {
                    pHudWarning->warningActive = false;

                    if (pHudVar->warningSfx[HUD_WARN_SFX_ENERGY_DRAIN][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                        pHudVar->warningSfx[HUD_WARN_SFX_ENERGY_DRAIN][player] = HUD_WARN_SFX_STATE_NONE;
                    }
                }

                pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_WEAPONS_OFFLINE];

                if (!pHudWarning->warningActive) {
                    pHudWarning->warningActive = true;
                    pHudWarning->warningTime = time;

                    pHudWarning->affectTrans[0] = RandomGetNDRange(16, 128);
                    pHudWarning->affectTrans[1] = RandomGetNDRange(16, 128);
                    pHudWarning->affectTrans[2] = RandomGetNDRange(16, 128);

                    pHudVar->warningSfx[HUD_WARN_SFX_WEAPONS_OFFLINE][player] = HUD_WARN_SFX_STATE_TO_SAY;
                } else {
                    if (time - pHudWarning->warningTime > 250) {
                        pHudWarning->warningTime = time;

                        pHudWarning->affectTrans[0] = RandomGetNDRange(16, 128);
                        pHudWarning->affectTrans[1] = RandomGetNDRange(16, 128);
                        pHudWarning->affectTrans[2] = RandomGetNDRange(16, 128);
                    }
                }

                alphaVals[0] = pHudWarning->affectTrans[0];
                alphaVals[1] = pHudWarning->affectTrans[1];
                alphaVals[2] = pHudWarning->affectTrans[2];
                break;

            case WEAPON_LEECH:
                // BUG: alphaVals isn't set here: how opaque the pictures are depends on what stood on the stack
                pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_WEAPONS_OFFLINE];

                if (pHudWarning->warningActive == true) {
                    pHudWarning->warningActive = false;

                    if (pHudVar->warningSfx[HUD_WARN_SFX_WEAPONS_OFFLINE][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                        pHudVar->warningSfx[HUD_WARN_SFX_WEAPONS_OFFLINE][player] = HUD_WARN_SFX_STATE_NONE;
                    }
                }

                pHudWarning = &pHudVar->hudWarning[player][HUD_WARN_ENERGY_DRAIN];

                if (!pHudWarning->warningActive) {
                    pHudWarning->warningActive = true;
                    pHudWarning->warningTime = time;

                    pHudVar->warningSfx[HUD_WARN_SFX_ENERGY_DRAIN][player] = HUD_WARN_SFX_STATE_TO_SAY;
                }
                break;
            }
        }

        if (!bWeapons) {
            alphaVals[0] = alphaVals[1] = alphaVals[2] = 32.0f;
        }

        pWep[1] = pCycle->pCurWeapon;

        if (pCycle->weaponCnt == 1) {
            pWep[0] = pWep[2] = pWep[1];
        } else if (pCycle->weaponCnt == 2) {
            if (pWep[1]->pPrev) {
                pWep[0] = pWep[2] = pWep[1]->pPrev;
            } else {
                pWep[0] = pWep[2] = pWep[1]->pNext;
            }
        } else {
            if (pWep[1]->pNext) {
                pWep[0] = pWep[1]->pNext;
            } else {
                pWep[0] = pCycle->pWeaponList;
            }

            if (pWep[1]->pPrev) {
                pWep[2] = pWep[1]->pPrev;
            } else {
                pWep[2] = pCycle->pWeaponListEnd;
            }
        }

        DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[1]);
        DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[1]->type]);
        HudScaleWeapIcon(wepIconPosCur, wepIconScalePos, gHudWeapIconScaleList[pWep[1]->type].xScale,
                gHudWeapIconScaleList[pWep[1]->type].yScale);
        DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

        DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[0]);
        DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[0]->type]);
        HudScaleWeapIcon(wepIconPosNext, wepIconScalePos, gHudWeapIconScaleList[pWep[0]->type].xScale,
                gHudWeapIconScaleList[pWep[0]->type].yScale);
        DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

        DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[2]);
        DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[2]->type]);
        HudScaleWeapIcon(wepIconPosPrev, wepIconScalePos, gHudWeapIconScaleList[pWep[2]->type].xScale,
                gHudWeapIconScaleList[pWep[2]->type].yScale);
        DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);
    } else {
        if (pCycle->weaponCycle == PLAYERWEP_CYCLE_UP) {
            pHudVar->weaponCycleStep[player]++;

            weaponCycleStep = pHudVar->weaponCycleStep[player];
            if (pCycle->ammo == 0.0f) {
                alphaVals[0] = 32.0f - weaponCycleStep * 4;
                alphaVals[1] = 32.0f;
                alphaVals[2] = 32.0f;
                alphaVals[3] = weaponCycleStep * 4;
            } else {
                alphaVals[0] = 64.0f - weaponCycleStep * 8;
                alphaVals[1] = 128.0f - weaponCycleStep * 8;
                alphaVals[2] = weaponCycleStep * 8 + 64.0f;
                alphaVals[3] = weaponCycleStep * 8;
            }

            if (!bWeapons) {
                alphaVals[0] = alphaVals[1] = alphaVals[2] = 32.0f;
            }

            if (pCycle->weaponCnt == 1) {
                pWep[1] = pCycle->pCurWeapon;
                pWep[0] = pWep[2] = pWep[3] = pWep[1];
            } else if (pCycle->weaponCnt == 2) {
                pWep[2] = pCycle->pCurWeapon;
                pWep[0] = pWep[2];

                if (pWep[2]->pPrev) {
                    pWep[1] = pWep[3] = pWep[2]->pPrev;
                } else {
                    pWep[1] = pWep[3] = pWep[2]->pNext;
                }
            } else if (pCycle->weaponCnt == 3) {
                pWep[2] = pCycle->pCurWeapon;

                if (pWep[2]->pNext) {
                    pWep[1] = pWep[2]->pNext;
                } else {
                    pWep[1] = pCycle->pWeaponList;
                }

                if (pWep[2]->pPrev) {
                    pWep[0] = pWep[3] = pWep[2]->pPrev;
                } else {
                    pWep[0] = pWep[3] = pCycle->pWeaponListEnd;
                }
            } else {
                pWep[2] = pCycle->pCurWeapon;

                if (pWep[2]->pNext) {
                    pWep[1] = pWep[2]->pNext;
                } else {
                    pWep[1] = pCycle->pWeaponList;
                }

                if (pWep[1]->pNext) {
                    pWep[0] = pWep[1]->pNext;
                } else {
                    pWep[0] = pCycle->pWeaponList;
                }

                if (pWep[2]->pPrev) {
                    pWep[3] = pWep[2]->pPrev;
                } else {
                    pWep[3] = pCycle->pWeaponListEnd;
                }
            }

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[0]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[0]->type]);
            HudScaleWeapIcon(wepIconPosNext, wepIconScalePos, gHudWeapIconScaleList[pWep[0]->type].xScale,
                    gHudWeapIconScaleList[pWep[0]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[1]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[1]->type]);

            wepIconPosTemp[0].x = wepIconPosCur[0].x + (wepIconPosNext[0].x - wepIconPosCur[0].x) / (8 - weaponCycleStep);
            wepIconPosTemp[1].x = wepIconPosCur[1].x + (wepIconPosNext[1].x - wepIconPosCur[1].x) / (8 - weaponCycleStep);
            wepIconPosTemp[2].x = wepIconPosTemp[0].x;
            wepIconPosTemp[3].x = wepIconPosTemp[1].x;

            wepIconPosTemp[0].y = wepIconPosCur[0].y + (wepIconPosNext[0].y - wepIconPosCur[0].y) / (8 - weaponCycleStep);
            wepIconPosTemp[2].y = wepIconPosCur[2].y + (wepIconPosNext[2].y - wepIconPosCur[2].y) / (8 - weaponCycleStep);
            wepIconPosTemp[1].y = wepIconPosTemp[0].y;
            wepIconPosTemp[3].y = wepIconPosTemp[2].y;

            HudScaleWeapIcon(wepIconPosTemp, wepIconScalePos, gHudWeapIconScaleList[pWep[1]->type].xScale,
                    gHudWeapIconScaleList[pWep[1]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[2]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[2]->type]);

            wepIconPosTemp[0].x = wepIconPosPrev[0].x + (wepIconPosCur[0].x - wepIconPosPrev[0].x) / (8 - weaponCycleStep);
            wepIconPosTemp[1].x = wepIconPosPrev[1].x + (wepIconPosCur[1].x - wepIconPosPrev[1].x) / (8 - weaponCycleStep);
            wepIconPosTemp[2].x = wepIconPosTemp[0].x;
            wepIconPosTemp[3].x = wepIconPosTemp[1].x;

            wepIconPosTemp[0].y = wepIconPosPrev[0].y + (wepIconPosCur[0].y - wepIconPosPrev[0].y) / (8 - weaponCycleStep);
            wepIconPosTemp[2].y = wepIconPosPrev[2].y + (wepIconPosCur[2].y - wepIconPosPrev[2].y) / (8 - weaponCycleStep);
            wepIconPosTemp[1].y = wepIconPosTemp[0].y;
            wepIconPosTemp[3].y = wepIconPosTemp[2].y;

            HudScaleWeapIcon(wepIconPosTemp, wepIconScalePos, gHudWeapIconScaleList[pWep[2]->type].xScale,
                    gHudWeapIconScaleList[pWep[2]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[3]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[3]->type]);
            HudScaleWeapIcon(wepIconPosPrev, wepIconScalePos, gHudWeapIconScaleList[pWep[3]->type].xScale,
                    gHudWeapIconScaleList[pWep[3]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            if (pHudVar->weaponCycleStep[player] == 7) {
                pHudVar->weaponCycleStep[player] = 0;
                pCycle->bWeaponChanging = false;
            }
        } else {
            if (pHudVar->weaponCycleStep[player] == 0) {
                pHudVar->weaponCycleStep[player] = 8;
            }

            pHudVar->weaponCycleStep[player]--;

            weaponCycleStep = pHudVar->weaponCycleStep[player];
            if (pCycle->ammo == 0.0f) {
                alphaVals[0] = 32.0f - weaponCycleStep * 4;
                alphaVals[1] = 32.0f;
                alphaVals[2] = 32.0f;
                alphaVals[3] = weaponCycleStep * 4;
            } else {
                alphaVals[0] = 64.0f - weaponCycleStep * 8;
                alphaVals[1] = 128.0f - weaponCycleStep * 8;
                alphaVals[2] = weaponCycleStep * 8 + 64.0f;
                alphaVals[3] = weaponCycleStep * 8;
            }

            if (!bWeapons) {
                alphaVals[0] = alphaVals[1] = alphaVals[2] = 32.0f;
            }

            if (pCycle->weaponCnt == 1) {
                pWep[1] = pCycle->pCurWeapon;
                pWep[0] = pWep[2] = pWep[3] = pWep[1];
            } else if (pCycle->weaponCnt == 2) {
                pWep[3] = pCycle->pCurWeapon;
                pWep[1] = pWep[3];

                if (pWep[3]->pPrev) {
                    pWep[0] = pWep[2] = pWep[3]->pPrev;
                } else {
                    pWep[0] = pWep[2] = pWep[3]->pNext;
                }
            } else if (pCycle->weaponCnt == 3) {
                pWep[1] = pCycle->pCurWeapon;

                if (pWep[1]->pNext) {
                    pWep[0] = pWep[3] = pWep[1]->pNext;
                } else {
                    pWep[0] = pWep[3] = pCycle->pWeaponList;
                }

                if (pWep[1]->pPrev) {
                    pWep[2] = pWep[1]->pPrev;
                } else {
                    pWep[2] = pCycle->pWeaponListEnd;
                }
            } else {
                pWep[1] = pCycle->pCurWeapon;

                if (pWep[1]->pNext) {
                    pWep[0] = pWep[1]->pNext;
                } else {
                    pWep[0] = pCycle->pWeaponList;
                }

                if (pWep[1]->pPrev) {
                    pWep[2] = pWep[1]->pPrev;
                } else {
                    pWep[2] = pCycle->pWeaponListEnd;
                }

                if (pWep[2]->pPrev) {
                    pWep[3] = pWep[2]->pPrev;
                } else {
                    pWep[3] = pCycle->pWeaponListEnd;
                }
            }

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[0]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[0]->type]);
            HudScaleWeapIcon(wepIconPosNext, wepIconScalePos, gHudWeapIconScaleList[pWep[0]->type].xScale,
                    gHudWeapIconScaleList[pWep[0]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[1]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[1]->type]);

            wepIconPosTemp[0].x = wepIconPosCur[0].x + (wepIconPosNext[0].x - wepIconPosCur[0].x) / (8 - weaponCycleStep);
            wepIconPosTemp[1].x = wepIconPosCur[1].x + (wepIconPosNext[1].x - wepIconPosCur[1].x) / (8 - weaponCycleStep);
            wepIconPosTemp[2].x = wepIconPosTemp[0].x;
            wepIconPosTemp[3].x = wepIconPosTemp[1].x;

            wepIconPosTemp[0].y = wepIconPosCur[0].y + (wepIconPosNext[0].y - wepIconPosCur[0].y) / (8 - weaponCycleStep);
            wepIconPosTemp[2].y = wepIconPosCur[2].y + (wepIconPosNext[2].y - wepIconPosCur[2].y) / (8 - weaponCycleStep);
            wepIconPosTemp[1].y = wepIconPosTemp[0].y;
            wepIconPosTemp[3].y = wepIconPosTemp[2].y;

            HudScaleWeapIcon(wepIconPosTemp, wepIconScalePos, gHudWeapIconScaleList[pWep[1]->type].xScale,
                    gHudWeapIconScaleList[pWep[1]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[2]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[2]->type]);

            wepIconPosTemp[0].x = wepIconPosPrev[0].x + (wepIconPosCur[0].x - wepIconPosPrev[0].x) / (8 - weaponCycleStep);
            wepIconPosTemp[1].x = wepIconPosPrev[1].x + (wepIconPosCur[1].x - wepIconPosPrev[1].x) / (8 - weaponCycleStep);
            wepIconPosTemp[2].x = wepIconPosTemp[0].x;
            wepIconPosTemp[3].x = wepIconPosTemp[1].x;

            wepIconPosTemp[0].y = wepIconPosPrev[0].y + (wepIconPosCur[0].y - wepIconPosPrev[0].y) / (8 - weaponCycleStep);
            wepIconPosTemp[2].y = wepIconPosPrev[2].y + (wepIconPosCur[2].y - wepIconPosPrev[2].y) / (8 - weaponCycleStep);
            wepIconPosTemp[1].y = wepIconPosTemp[0].y;
            wepIconPosTemp[3].y = wepIconPosTemp[2].y;

            HudScaleWeapIcon(wepIconPosTemp, wepIconScalePos, gHudWeapIconScaleList[pWep[2]->type].xScale,
                    gHudWeapIconScaleList[pWep[2]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            DMAFontSetColour(pHudVar->pBlock, 128.0f, 128.0f, 128.0f, alphaVals[3]);
            DMAFontSetTexture(pHudVar->pBlock, pHudVar->pHudSprites->ppSpriteList[pWep[3]->type]);
            HudScaleWeapIcon(wepIconPosPrev, wepIconScalePos, gHudWeapIconScaleList[pWep[3]->type].xScale,
                    gHudWeapIconScaleList[pWep[3]->type].yScale);
            DMAHUDSetSprite(pHudVar->pBlock, wepIconScalePos);

            if (pHudVar->weaponCycleStep[player] == 1) {
                pHudVar->weaponCycleStep[player] = 0;
                pCycle->bWeaponChanging = false;
            }
        }
    }
}

/*
================
HudScaleWeapIcon

Scales a picture of a weapon about its middle. 256 is the size it has
================
*/
static void HudScaleWeapIcon(sVec2 *pVertIn, sVec2 *pVertOut, f32 xScale, f32 yScale)
{
    f32 xCentre;
    f32 yCentre;
    f32 xAdjust;
    f32 yAdjust;
    u32 i;

    xCentre = (pVertIn[0].x - pVertIn[1].x) * 0.5f;
    yCentre = (pVertIn[0].y - pVertIn[2].y) * 0.5f;

    xCentre += pVertIn[1].x;
    yCentre += pVertIn[2].y;

    for (i = 0; i < 4; i++) {
        pVertOut[i].x = pVertIn[i].x - xCentre;
        pVertOut[i].y = pVertIn[i].y - yCentre;
    }

    xAdjust = xScale / 256.0f;
    yAdjust = yScale / 256.0f;

    for (i = 0; i < 4; i++) {
        pVertOut[i].x *= xAdjust;
        pVertOut[i].y *= yAdjust;
    }

    for (i = 0; i < 4; i++) {
        pVertOut[i].x += xCentre;
        pVertOut[i].y += yCentre;
    }
}

/*
================
HudCheckSfxToPlay

Takes the last warning that waits, if none is being spoken
================
*/
static void HudCheckSfxToPlay(u32 numPlayers)
{
    sHudClass *pHudVar = &gHudVar;
    sHudWarnSfx *pHudWarnSfx = &pHudVar->hudWarnSfx;
    eHudWarnSfx warnSfx;
    u32 player;

    if (pHudWarnSfx->saying) {
        return;
    }

    for (warnSfx = HUD_WARN_SFX_SHIELD_EXHAUSTED; warnSfx < HUD_WARN_SFX_MAX; warnSfx++) {
        for (player = 0; player < numPlayers; player++) {
            if (pHudVar->warningSfx[warnSfx][player] == HUD_WARN_SFX_STATE_TO_SAY) {
                pHudVar->warningSfx[warnSfx][player] = HUD_WARN_SFX_STATE_SAYING;

                pHudWarnSfx->saying = true;
                pHudWarnSfx->sfxToPlay = warnSfx;
                pHudWarnSfx->player = player;
            }
        }
    }
}

/*
================
HudPlaySfx

Speaks the warning that was taken, for shield and ammunition with a sound before it. With two players it comes from the side of the one it is for
================
*/
static void HudPlaySfx(void)
{
    sHudClass *pHudVar = &gHudVar;
    sGameClass *pGameVar = &gGameVar;
    sHudWarnSfx *pHudWarnSfx = &pHudVar->hudWarnSfx;
    bool playWarning;
    u8 lRPan;

    if (!pHudWarnSfx->saying) {
        return;
    }

    if (pHudWarnSfx->warningPlaying || pHudWarnSfx->sfxPlaying) {
        return;
    }

    playWarning = false;
    if (!pHudWarnSfx->warningPlayed) {
        switch (pHudWarnSfx->sfxToPlay) {
        case HUD_WARN_SFX_SHIELD_EXHAUSTED:
        case HUD_WARN_SFX_SHIELD_CRITICAL:
        case HUD_WARN_SFX_SHIELD_LOW:
        case HUD_WARN_SFX_AMMO_EXHAUSTED:
        case HUD_WARN_SFX_AMMO_LOW:
            playWarning = true;
            break;
        default:
            break;
        }
    }

    if (pGameVar->numPlayers > 1) {
        if (pHudWarnSfx->player == 0) {
            lRPan = 7;
        } else {
            lRPan = 22;
        }
    } else {
        lRPan = 15;
    }

    if (playWarning) {
        SfxSetCallBack(HudSfxCallBack);
        SfxPlay(gXGSfxVar.vags[gHudSfxList[HUD_WARN_SFX_MAX]], 255, lRPan, 15, 256, 0x28800, 0);
        pHudWarnSfx->warningPlaying = true;
    } else {
        SfxSetCallBack(HudSfxCallBack);
        SfxPlay(gXGSfxVar.vags[gHudSfxList[pHudWarnSfx->sfxToPlay]], 255, lRPan, 15, 256, 0x28800, 0);
        pHudWarnSfx->sfxPlaying = true;
    }
}

/*
================
HudSfxCallBack

The sound has ended: after the one before a warning comes the warning, after that nothing
================
*/
static void HudSfxCallBack(s16 wPlayId)
{
    sHudClass *pHudVar = &gHudVar;
    sHudWarnSfx *pHudWarnSfx = &pHudVar->hudWarnSfx;

    if (pHudWarnSfx->warningPlaying) {
        pHudWarnSfx->warningPlaying = false;
        pHudWarnSfx->warningPlayed = true;
    } else {
        pHudVar->warningSfx[pHudWarnSfx->sfxToPlay][pHudWarnSfx->player] = HUD_WARN_SFX_STATE_NONE;

        pHudWarnSfx->sfxPlaying = false;
        pHudVar->hudWarnSfx.saying = false;
        pHudWarnSfx->warningPlayed = false;
    }
}

/*
================
HudCalcPulseColour

Gives the colour of something that goes from one colour to another and back, in freq milliseconds, but at least 200
================
*/
static void HudCalcPulseColour(sHudCols *pStartCol, sHudCols *pTargetCol, sHudCols *pResultCol, tTime time, u32 freq)
{
    s32 dt;
    u32 rate;

    rate = MAX(freq, 200);

    time %= rate;
    dt = time;

    if (dt < (rate / 2)) {
        pResultCol->r = pStartCol->r + (((pTargetCol->r - pStartCol->r) * dt) / (rate / 2));
        pResultCol->g = pStartCol->g + (((pTargetCol->g - pStartCol->g) * dt) / (rate / 2));
        pResultCol->b = pStartCol->b + (((pTargetCol->b - pStartCol->b) * dt) / (rate / 2));
    } else {
        dt = time - (rate / 2);

        pResultCol->r = pTargetCol->r + (((pStartCol->r - pTargetCol->r) * dt) / (rate / 2));
        pResultCol->g = pTargetCol->g + (((pStartCol->g - pTargetCol->g) * dt) / (rate / 2));
        pResultCol->b = pTargetCol->b + (((pStartCol->b - pTargetCol->b) * dt) / (rate / 2));
    }
}
