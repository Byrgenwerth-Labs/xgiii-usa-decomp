// GAMEDATA.c -- the data of the game that is saved: careers, records and options

#include "common.h"

sGameDataClass gGameDataVar;
sGameDataClass gGameDataCopy;
sGameDataClass gGameDataContinue;

/*
================
GameDataInitControllerConfig

Sets the actions of the eight buttons to the standard ones
================
*/
void GameDataInitControllerConfig(u8 *pConfig)
{
    pConfig[0] = 14;
    pConfig[1] = 15;
    pConfig[2] = 13;
    pConfig[3] = 12;
    pConfig[4] = 10;
    pConfig[5] = 8;
    pConfig[6] = 11;
    pConfig[7] = 9;
}

/*
================
GameDataInit

Sets all the data that is saved to its values for a new player
================
*/
void GameDataInit(void)
{
    sGameDataClass *pGDVar = &gGameDataVar;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        strcpy(pGDVar->players[i].name, "NameUndefined");
        pGDVar->players[i].team = 0;
        pGDVar->players[i].rider = 0;
        pGDVar->players[i].bankBalance = 0;
        pGDVar->players[i].careerEarnings = 0;
        pGDVar->players[i].prevCupCareerEarnings = 0;
        memset(pGDVar->players[i].weapons, 0, sizeof(pGDVar->players[i].weapons));
        memset(pGDVar->players[i].items, 0, sizeof(pGDVar->players[i].items));

        pGDVar->players[i].engineNumber = 0;

        // the first weapon is there from the start
        pGDVar->players[i].weapons[0] = 1;

        pGDVar->players[i].bVibration = true;

        GameDataInitControllerConfig(pGDVar->players[i].controllerConfig);

        // the shop has all weapons, and five of the other things
        memset(pGDVar->players[i].shopUnlocked, 0, sizeof(pGDVar->players[i].shopUnlocked));

        for (j = 0; j < 11; j++) {
            pGDVar->players[i].shopUnlocked[j] = 1;
        }
        pGDVar->players[i].shopUnlocked[11] = 1;

        for (j = 26; j < 30; j++) {
            pGDVar->players[i].shopUnlocked[j] = 1;
        }
    }

    pGDVar->currentSpeedClass = 0;
    pGDVar->currentCup = 0;
    pGDVar->currentCupTrack = 0;
    pGDVar->bGameCompleted = false;

    memset(pGDVar->cupRacePositions, 0, sizeof(pGDVar->cupRacePositions));

    pGDVar->tracksUnlocked = 1;
    pGDVar->speedClassUnlocked = 0;

    pGDVar->maxBikes = 12;

    GameDataSetLanguageFromSCF();

    pGDVar->defaultCameraMode = CAMERA_MODE_CHASE_FAR;

    pGDVar->screenOffsetX = 0;
    pGDVar->screenOffsetY = 0;

    XVideoAdjust(0, 0);

    pGDVar->audio.volumeBGM = 230;
    pGDVar->audio.volumeSFX = 205;
    pGDVar->audio.volumeSpeech = gXGSpeechVar.masterVol;
    pGDVar->audio.musicChannels = 2;

    pGDVar->linkMode = FE_LINKMODE_STD;
}

/*
================
GameDataNewCareer

Resets what belongs to a career: money, weapons, the shop, the tracks that are open and the best times
================
*/
void GameDataNewCareer(void)
{
    sGameDataClass *pGDVar = &gGameDataVar;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        strcpy(pGDVar->players[i].name, "NameUndefined");
        pGDVar->players[i].team = 0;
        pGDVar->players[i].rider = 0;
        pGDVar->players[i].bankBalance = 0;
        pGDVar->players[i].careerEarnings = 0;
        pGDVar->players[i].prevCupCareerEarnings = 0;

        memset(pGDVar->players[i].weapons, 0, sizeof(pGDVar->players[i].weapons));
        memset(pGDVar->players[i].items, 0, sizeof(pGDVar->players[i].items));

        pGDVar->players[i].engineNumber = 0;

        // the first weapon is there from the start
        pGDVar->players[i].weapons[0] = 1;

        // the shop has all weapons, and five of the other things
        memset(pGDVar->players[i].shopUnlocked, 0, sizeof(pGDVar->players[i].shopUnlocked));

        for (j = 0; j < 11; j++) {
            pGDVar->players[i].shopUnlocked[j] = 1;
        }
        pGDVar->players[i].shopUnlocked[11] = 1;

        for (j = 26; j < 30; j++) {
            pGDVar->players[i].shopUnlocked[j] = 1;
        }

        if (gFrontEndVar.bCheats) {
            gGameDataVar.bGameCompleted = true;
            // BUG: these two are set back below
            gGameDataVar.tracksUnlocked = 50;
            gGameDataVar.speedClassUnlocked = 6;
            gGameDataVar.players[i].bankBalance = gGameDataVar.players[1].bankBalance = 800000;
            pGDVar->players[i].careerEarnings = 800000;
        }
    }

    pGDVar->currentSpeedClass = 0;
    pGDVar->currentCup = 0;
    pGDVar->currentCupTrack = 0;
    memset(pGDVar->cupRacePositions, 0, sizeof(pGDVar->cupRacePositions));

    pGDVar->tracksUnlocked = 1;
    pGDVar->speedClassUnlocked = 0;

    RiderStatsLapTimesReset();
}

/*
================
GameDataSetLanguageFromSCF

Sets the language to English, whatever the console's own is
================
*/
void GameDataSetLanguageFromSCF(void)
{
    gGameDataVar.language = LANGUAGE_ENGLISH;
}
