// GAMEFLOW.c -- the state of each rider in a race: finished, dying, retired, and the messages about it

#include "common.h"
#include "x/inc/xrenderstate.inl"
#include "xg3/inc/vfx.h"

s32 gReplayFlashCounter = 70;
f32 gReplayStormCounter = 200.0f;
s32 gRetireCountDown;
char *gpStrRetired;
char *gpStrWinner;
char *gpStrNewRecord;
char *gpStrTimeOver;

/*
================
GameFlowLvlInit

Fetches the texts for the messages in the language of the game
================
*/
void GameFlowLvlInit(void)
{
    gpStrWinner = LanguageGetText(522);
    gpStrTimeOver = LanguageGetText(457);
    gpStrNewRecord = LanguageGetText(458);
    gpStrRetired = LanguageGetText(459);
}

/*
================
GameFlowLvlTerm
================
*/
void GameFlowLvlTerm(void)
{
}

/*
================
GameFlowIsTimeOver

Whether the clock of the race, which counts down in some races, is at 0
================
*/
bool GameFlowIsTimeOver(void)
{
    return TimerGet(&gHudVar.raceTimer) <= 0;
}

/*
================
GameFlowHandleGameState

Takes the display away from the players whose state says so, once the time for it has come
================
*/
void GameFlowHandleGameState(void)
{
    s32 i;

    for (i = 0; i < gGameVar.numPlayers; i++) {
        if (!gCycleVar.pCycles[i]->gameFlow.bDisplayHud) {
            if (!gCycleVar.pCycles[i]->gameFlow.bHudWaitDisable) {
                HudDisable(i);
            } else {
                if (TimerGet(&gCycleVar.pCycles[i]->gameFlow.hudWaitTimer) <= 0) {
                    HudDisable(i);
                }
            }
        }
    }
}

/*
================
GameFlowInitCycleState

Sets a bike's state back at the start of a race
================
*/
void GameFlowInitCycleState(s32 p)
{
    sCycle *pCycle;
    sGameFlow *pGF;

    pCycle = gCycleVar.pCycles[p];
    pGF = &pCycle->gameFlow;

    pGF->deathCounter = 50;
    pGF->bStateIsFrozen = false;
    pGF->bDisplayState = true;
    pGF->bDisplayRacePosition = false;
    pGF->bDisplayHud = true;
    pGF->bHudWaitDisable = false;
    pGF->bBeatLapRecord = false;
    pGF->newRecordCounter = -1;
    pGF->bFinishedRace = false;
    pGF->bTimeOver = false;
    pGF->bIsDying = false;
    pGF->bIsDead = false;
    pGF->bInvincible = false;
    pGF->bRetired = false;
    pGF->bWinner = false;
}

/*
================
GameFlowInitAllCyclesState
================
*/
void GameFlowInitAllCyclesState(void)
{
    s32 i;

    for (i = 0; i < gCycleVar.numCycles; i++) {
        GameFlowInitCycleState(i);
    }
}

/*
================
GameFlowAICalcState

Brings the state of the computer's bikes up to date: one that has finished can't be hurt any more, and one that is dying is dead when its countdown
ends
================
*/
void GameFlowAICalcState(void)
{
    s32 i;

    for (i = gGameVar.numPlayers; i < gCycleVar.numCycles; i++) {
        sCycle *pCycle = gCycleVar.pCycles[i];

        if (pCycle->gameFlow.bFinishedRace) {
            pCycle->gameFlow.bInvincible = true;
        }

        if (pCycle->gameFlow.bIsDying) {
            if (!pCycle->gameFlow.bStateIsFrozen) {
                if (pCycle->gameFlow.deathCounter < 0) {
                    pCycle->gameFlow.bIsDying = false;
                    pCycle->gameFlow.bIsDead = true;
                    pCycle->gameFlow.bRetired = true;
                } else {
                    pCycle->gameFlow.deathCounter--;
                }
            }
        }
    }
}

/*
================
GameFlowPlayersCalcState

Brings the state of all players up to date
================
*/
void GameFlowPlayersCalcState(tTime time)
{
    s32 p;

    for (p = 0; p < gGameVar.numPlayers; p++) {
        GameFlowPlayerCalcState(p, time);
    }
}

/*
================
GameFlowPlayerCalcState

Brings the state of a player up to date: has it finished, is it dying or dead, has it a new lap record, is its time over, and is the display still
shown
================
*/
void GameFlowPlayerCalcState(s32 p, tTime time)
{
    sCycle *pCycle;

    pCycle = gCycleVar.pCycles[p];

    if (gPlayerVar.player[p].bRaceFinished && !pCycle->gameFlow.bStateIsFrozen && !pCycle->gameFlow.bTimeOver) {
        pCycle->gameFlow.bFinishedRace = true;
        if (gGameVar.gameType == GAME_TYPE_STD) {
            pCycle->gameFlow.bDisplayState = true;
            pCycle->gameFlow.bDisplayRacePosition = true;
            pCycle->gameFlow.bStateIsFrozen = true;
            pCycle->gameFlow.bDisplayHud = false;
        }

        if (!pCycle->gameFlow.bHudWaitDisable) {
            pCycle->gameFlow.bHudWaitDisable = true;
            TimerSetup(&pCycle->gameFlow.hudWaitTimer, 5000, TIMER_COUNTS_DOWN);
        }

        pCycle->gameFlow.bInvincible = true;
    }

    if (pCycle->gameFlow.bIsDying) {
        pCycle->gameFlow.bDisplayState = true;
        if (!pCycle->gameFlow.bStateIsFrozen) {
            if (pCycle->gameFlow.deathCounter < 0) {
                pCycle->gameFlow.bIsDying = false;
                pCycle->gameFlow.bIsDead = true;
                pCycle->gameFlow.bRetired = true;
                pCycle->gameFlow.bDisplayState = true;
            } else {
                pCycle->gameFlow.deathCounter--;
            }
        }
    }

    if (pCycle->gameFlow.bBeatLapRecord) {
        pCycle->gameFlow.bBeatLapRecord = false;
        pCycle->gameFlow.newRecordCounter = 100;
    }

    if (pCycle->gameFlow.bFinishedRace) {
        if (!pCycle->gameFlow.bStateIsFrozen) {
            pCycle->gameFlow.bDisplayState = true;
            pCycle->gameFlow.bDisplayRacePosition = true;
            pCycle->gameFlow.bDisplayHud = false;
            pCycle->gameFlow.bHudWaitDisable = true;
        }
        pCycle->gameFlow.bInvincible = true;
    }

    if (pCycle->gameFlow.bRetired || pCycle->gameFlow.bIsDying) {
        pCycle->gameFlow.bDisplayHud = false;
    }

    if (GameFlowIsTimeOver()) {
        if (!pCycle->gameFlow.bRetired && !pCycle->gameFlow.bIsDying && !pCycle->gameFlow.bIsDead && !pCycle->gameFlow.bFinishedRace) {
            pCycle->gameFlow.bDisplayHud = false;
            pCycle->gameFlow.bTimeOver = true;
            pCycle->gameFlow.bDisplayState = true;
            pCycle->gameFlow.bStateIsFrozen = true;
        }
    }
}

/*
================
GameFlowEndOfRaceImmediateQuit

Tells if the race is over at once: in the demo after 30 seconds, else when the time is up, all players are dead, or all who live have finished
================
*/
bool GameFlowEndOfRaceImmediateQuit(tTime time)
{
    if (gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE) {
        if (time > 30000) {
            return true;
        }
    } else {
        s32 playersFinished = GameFlowNumPlayerBikesFinishedRace();

        if (GameFlowIsTimeOver()) {
            return true;
        }

        if (GameFlowNumPlayersAlive() == 0) {
            return true;
        }

        if (playersFinished == GameFlowNumPlayersAlive()) {
            return true;
        }
    }

    return false;
}

/*
================
GameFlowPlayerHasQualified

Whether a player has finished the race among the first three
================
*/
bool GameFlowPlayerHasQualified(s32 playerNum)
{
    return gCycleVar.pCycles[playerNum]->gameFlow.bFinishedRace && gAIClass.raceAIBikeDetails[playerNum].racePos < 4;
}

/*
================
GameFlowNumAIBikesAlive
================
*/
s32 GameFlowNumAIBikesAlive(void)
{
    s32 i;
    s32 numAIBikesAlive = 0;

    for (i = gGameVar.numPlayers; i < gCycleVar.numCycles; i++) {
        if (!gCycleVar.pCycles[i]->gameFlow.bIsDead) {
            numAIBikesAlive++;
        }
    }

    return numAIBikesAlive;
}

/*
================
GameFlowNumPlayersAlive
================
*/
s32 GameFlowNumPlayersAlive(void)
{
    s32 i;
    s32 numPlayersAlive = 0;

    for (i = 0; i < gGameVar.numPlayers; i++) {
        if (!gCycleVar.pCycles[i]->gameFlow.bIsDead) {
            numPlayersAlive++;
        }
    }

    return numPlayersAlive;
}

/*
================
GameFlowNumPlayerBikesFinishedRace
================
*/
s32 GameFlowNumPlayerBikesFinishedRace(void)
{
    s32 i;
    s32 numPlayersFinished = 0;

    for (i = 0; i < gGameVar.numPlayers; i++) {
        if (gCycleVar.pCycles[i]->gameFlow.bFinishedRace) {
            numPlayersFinished++;
        }
    }

    return numPlayersFinished;
}

/*
================
GameFlowNumAIBikesFinishedRace
================
*/
s32 GameFlowNumAIBikesFinishedRace(void)
{
    s32 i;
    s32 numAIFinished = 0;

    for (i = gGameVar.numPlayers; i < gCycleVar.numCycles; i++) {
        if (!gCycleVar.pCycles[i]->gameFlow.bIsDead) {    // BUG: asks who is alive, not who has finished
            numAIFinished++;
        }
    }

    return numAIFinished;
}

/*
================
GameFlowDisplayPlayersStates
================
*/
void GameFlowDisplayPlayersStates(void)
{
    if (gGameVar.numPlayers == 2) {
        GameFlowDisplayPlayerState(0, 2);
        GameFlowDisplayPlayerState(1, 2);
    } else {
        GameFlowDisplayPlayerState(0, 1);
    }
}

/*
================
GameFlowDisplayPlayerState

Prints a new record for a while, and above it how the race has ended for a player
================
*/
void GameFlowDisplayPlayerState(s32 playerNum, s32 numPlayers)
{
    sCycle *pCycle = gCycleVar.pCycles[playerNum];

    if (!pCycle->gameFlow.bDisplayState && pCycle->gameFlow.newRecordCounter < 0) {
        return;
    }

    if (gPauseMenuVar.bActive) {
        return;
    }

    FontSetGroupFont(gHudVar.pHudSprites->pFontGroup, 2);
    FontSetColour(0x80808080);
    FontSetJustify(FONT_JUSTIFY_CENTRE_BOTH);

    FontSetBox(-320, -120, 320, 120);

    if (pCycle->gameFlow.newRecordCounter > 0) {
        pCycle->gameFlow.newRecordCounter--;
        GameFlowDisplayNewRecord(playerNum, numPlayers);
    }

    if (pCycle->gameFlow.bFinishedRace) {
        GameFlowDisplayWinner(playerNum, numPlayers);

        if (pCycle->gameFlow.bDisplayRacePosition) {
            GameFlowDisplayPlayerPosition(playerNum, numPlayers);
        }
    } else if (pCycle->gameFlow.bRetired) {
        GameFlowDisplayRetired(playerNum, numPlayers);
    } else if (pCycle->gameFlow.bTimeOver) {
        GameFlowDisplayTimeOver(playerNum, numPlayers);
    }
}

s32 gNewY2 = -64;
s32 gNewY = -96;

/*
================
GameFlowPrintCentredString2

Prints a text in the middle of a player's half of the picture, at the height gNewY2, or of the whole picture if there is one player
================
*/
void GameFlowPrintCentredString2(s32 playerNum, s32 numPlayers, char *str)
{
    if (numPlayers == 2) {
        if (playerNum == 0) {
            FontSetBox(-320, -128, 0, 128);
            FontPrintf(-320, gNewY2, (unsigned char *) str);
        } else {
            if (playerNum == 1) {
                FontSetBox(0, -128, 320, 128);
                FontPrintf(0, gNewY2, (unsigned char *) str);
            }
        }
    } else {
        FontSetBox(-320, -128, 320, 128);
        FontPrintf(-320, -128, (unsigned char *) str);
    }
}

/*
================
GameFlowPrintCentredString

Prints a text in the middle of a player's half of the picture, at the height gNewY, or of the whole picture if there is one player
================
*/
void GameFlowPrintCentredString(s32 playerNum, s32 numPlayers, char *str)
{
    if (numPlayers == 2) {
        if (playerNum == 0) {
            FontSetBox(-320, -128, 0, 128);
            FontPrintf(-320, gNewY, (unsigned char *) str);
        } else {
            if (playerNum == 1) {
                FontSetBox(0, -128, 320, 128);
                FontPrintf(0, gNewY, (unsigned char *) str);
            }
        }
    } else {
        FontSetBox(-320, -128, 320, 128);
        FontPrintf(-320, -128, (unsigned char *) str);
    }
}

/*
================
GameFlowDisplayNewRecord
================
*/
void GameFlowDisplayNewRecord(s32 playerNum, s32 numPlayers)
{
    FontSetNonPropWidth(25);
    GameFlowPrintCentredString2(playerNum, numPlayers, gpStrNewRecord);
}

/*
================
GameFlowDisplayRetired
================
*/
void GameFlowDisplayRetired(s32 playerNum, s32 numPlayers)
{
    FontSetNonPropWidth(25);
    GameFlowPrintCentredString(playerNum, numPlayers, gpStrRetired);
}

/*
================
GameFlowDisplayWinner
================
*/
void GameFlowDisplayWinner(s32 playerNum, s32 numPlayers)
{
    FontSetNonPropWidth(25);
    GameFlowPrintCentredString(playerNum, numPlayers, gpStrWinner);
}

/*
================
GameFlowDisplayTimeOver
================
*/
void GameFlowDisplayTimeOver(s32 playerNum, s32 numPlayers)
{
    FontSetNonPropWidth(25);
    GameFlowPrintCentredString(playerNum, numPlayers, gpStrTimeOver);
}

/*
================
GameFlowDisplayPlayerPosition
================
*/
void GameFlowDisplayPlayerPosition(s32 playerNum, s32 numPlayers)
{
}

f32 gStormPos[5] = { 0.0f, 18.0f, 36.0f, 56.0f, 79.0f };

/*
================
GameFlowDisplayReplayStatus

Shows "REPLAY" and the logo of the game in turns while a replay runs
================
*/
void GameFlowDisplayReplayStatus(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 x;
    f32 y;
    f32 z = 0.1f;
    sXSprite *pSpr = (sXSprite *) 0x70000000;    // our name; the scratchpad

    if (!gPauseMenuVar.bActive) {
        FontSetGroupFont(gHudVar.pHudSprites->pFontGroup, 2);
        FontSetColour(0x80808080);
        FontSetJustify(FONT_JUSTIFY_NONE);
        if (gReplayFlashCounter > 35 && !gPauseMenuVar.bActive) {
            FontSetNonPropWidth(25);
            FontPrintf(-240, -110, "REPLAY");
        } else {
            XEnable(X_BLEND);
            XBlendFunc(X_BLEND_ALPHACHANNEL);

            pSpr->texture[0].x = 0.0f;
            pSpr->texture[0].y = 128.0f;
            pSpr->texture[1].x = 256.0f;
            pSpr->texture[1].y = 128.0f;
            pSpr->texture[2].x = 256.0f;
            pSpr->texture[2].y = 0.0f;
            pSpr->texture[3].x = 0.0f;
            pSpr->texture[3].y = 0.0f;
            x = 45.0f;
            y = 16.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[0].y = y;
            pSpr->pos[0].z = z;

            pSpr->pos[1].x = x + 128.0f;
            pSpr->pos[1].y = y;
            pSpr->pos[1].z = z;

            pSpr->pos[2].x = x + 128.0f;
            pSpr->pos[2].y = y + 64.0f;
            pSpr->pos[2].z = z;

            pSpr->pos[3].x = x;
            pSpr->pos[3].y = y + 64.0f;
            pSpr->pos[3].z = z;
            *(u32 *) &pSpr->r = 0x80808080;
            gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
            gXClass.clampMode = X_CLAMP_CLAMP;
            XSetTexture(&pG->pVfxRes->XG301->header);
            XSprite(pSpr);

            // the left half of the second texture, then its right half three times
            x += 128.0f;
            pSpr->pos[0].x = x;
            pSpr->texture[0].x = 0.0f;

            pSpr->pos[1].x = x + 32.0f;
            pSpr->texture[1].x = 64.0f;

            pSpr->pos[2].x = x + 32.0f;
            pSpr->texture[2].x = 64.0f;

            pSpr->pos[3].x = x;
            XSetTexture(&pG->pVfxRes->XG302->header);
            XSprite(pSpr);

            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            pSpr->texture[0].x = 64.0f;
            pSpr->texture[1].x = 128.0f;
            pSpr->texture[2].x = 128.0f;
            pSpr->texture[3].x = 64.0f;
            XSprite(pSpr);

            x += 18.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            XSprite(pSpr);

            x += 18.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            XSprite(pSpr);

            gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
            gXClass.clampMode = X_CLAMP_REPEAT;
        }

        gReplayFlashCounter--;
        if (gReplayFlashCounter < 0) {
            gReplayFlashCounter = 70;
        }

        GameStormLogo();
    }
}

/*
================
GameFlowDisplayDemoStatus

Shows "DEMO" and the logo of the game in turns, and a line of text, while a race runs behind the title
================
*/
void GameFlowDisplayDemoStatus(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 x;
    f32 y;
    f32 z = 0.1f;
    sXSprite *pSpr = (sXSprite *) 0x70000000;    // our name; the scratchpad

    FontSetGroupFont(gHudVar.pHudSprites->pFontGroup, 2);
    FontSetColour(0x80808080);
    FontSetJustify(FONT_JUSTIFY_NONE);
    if (!gPauseMenuVar.bActive) {
        if (gReplayFlashCounter > 35) {
            FontSetNonPropWidth(25);
            FontPrintf(-230, -110, "DEMO");
        } else {
            XEnable(X_BLEND);
            XBlendFunc(X_BLEND_ALPHACHANNEL);

            pSpr->texture[0].x = 0.0f;
            pSpr->texture[0].y = 128.0f;
            pSpr->texture[1].x = 256.0f;
            pSpr->texture[1].y = 128.0f;
            pSpr->texture[2].x = 256.0f;
            pSpr->texture[2].y = 0.0f;
            pSpr->texture[3].x = 0.0f;
            pSpr->texture[3].y = 0.0f;
            x = 45.0f;
            y = 16.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[0].y = y;
            pSpr->pos[0].z = z;

            pSpr->pos[1].x = x + 128.0f;
            pSpr->pos[1].y = y;
            pSpr->pos[1].z = z;

            pSpr->pos[2].x = x + 128.0f;
            pSpr->pos[2].y = y + 64.0f;
            pSpr->pos[2].z = z;

            pSpr->pos[3].x = x;
            pSpr->pos[3].y = y + 64.0f;
            pSpr->pos[3].z = z;
            *(u32 *) &pSpr->r = 0x80808080;
            gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
            gXClass.clampMode = X_CLAMP_CLAMP;
            XSetTexture(&pG->pVfxRes->XG301->header);
            XSprite(pSpr);

            // the left half of the second texture, then its right half three times
            x += 128.0f;
            pSpr->pos[0].x = x;
            pSpr->texture[0].x = 0.0f;

            pSpr->pos[1].x = x + 32.0f;
            pSpr->texture[1].x = 64.0f;

            pSpr->pos[2].x = x + 32.0f;
            pSpr->texture[2].x = 64.0f;

            pSpr->pos[3].x = x;
            XSetTexture(&pG->pVfxRes->XG302->header);
            XSprite(pSpr);

            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            pSpr->texture[0].x = 64.0f;
            pSpr->texture[1].x = 128.0f;
            pSpr->texture[2].x = 128.0f;
            pSpr->texture[3].x = 64.0f;
            XSprite(pSpr);

            x += 18.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            XSprite(pSpr);

            x += 18.0f;
            pSpr->pos[0].x = x;
            pSpr->pos[1].x = x + 32.0f;
            pSpr->pos[2].x = x + 32.0f;
            pSpr->pos[3].x = x;
            XSprite(pSpr);

            gXClass.dirtyRenderStates |= XDIRTY_CLAMP;
            gXClass.clampMode = X_CLAMP_REPEAT;
        }

        gReplayFlashCounter--;
        if (gReplayFlashCounter < 0) {
            gReplayFlashCounter = 70;
        }

        FontSetBox(-320, -128, 320, 128);
        FontPrintf(-260, 55, LanguageGetText(63));

        GameStormLogo();
    }
}

/*
================
GameStormLogo

Draws the five parts of a second logo, which swing apart and turn about their middle, and fade
================
*/
void GameStormLogo(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 x;
    f32 y;
    f32 z = 0.1f;
    f32 f;
    f32 cenX;
    f32 spin;
    u32 i;
    u32 col;
    sXSprite *pSpr = (sXSprite *) 0x70000000;    // our name; the scratchpad

    gReplayStormCounter -= 1.0f;
    if (gReplayStormCounter < 0.0f) {
        gReplayStormCounter = 200.0f;
    }

    XAlphaFunc(X_COMP_ALWAYS, 0);
    XEnable(X_BLEND);
    XBlendFunc(X_BLEND_ADDITIVE);
    pSpr->texture[0].x = 0.0f;
    pSpr->texture[0].y = 32.0f;
    pSpr->texture[1].x = 32.0f;
    pSpr->texture[1].y = 32.0f;
    pSpr->texture[2].x = 32.0f;
    pSpr->texture[2].y = 0.0f;
    pSpr->texture[3].x = 0.0f;
    pSpr->texture[3].y = 0.0f;
    f = gReplayStormCounter / 160.0f - 0.4f;
    if (f < 0.0f) {
        f = 0.0f;
    }

    spin = -VfxCos((s32) (f * 10000.0f));
    cenX = 540.0f;
    col = 128 - (s32) (f * 128.0f);
    col = col + (col << 8) + (col << 16);
    for (i = 0; i < 5; i++) {
        y = 30.0f;
        x = -VfxSin((s32) gReplayStormCounter * 64 + i * 128) * 300.0f;
        x *= f;
        x += gStormPos[i] + 480.0f;

        pSpr->pos[0].x = cenX + (x - cenX) * spin;
        pSpr->pos[0].y = y;
        pSpr->pos[0].z = z;

        pSpr->pos[1].x = cenX + (x + 34.0f - cenX) * spin;
        pSpr->pos[1].y = y;
        pSpr->pos[1].z = z;

        pSpr->pos[2].x = cenX + (x + 34.0f - cenX) * spin;
        pSpr->pos[2].y = y + 24.0f;
        pSpr->pos[2].z = z;

        pSpr->pos[3].x = cenX + (x - cenX) * spin;
        pSpr->pos[3].y = y + 24.0f;
        pSpr->pos[3].z = z;
        *(u32 *) &pSpr->r = col;

        XSetTexture(&pG->pVfxRes->storm[i]->header);
        XSprite(pSpr);
    }
}

/*
================
GameFlowPlayerBeatLapRecord
================
*/
void GameFlowPlayerBeatLapRecord(s32 i)
{
    gCycleVar.pCycles[i]->gameFlow.bBeatLapRecord = true;
}
