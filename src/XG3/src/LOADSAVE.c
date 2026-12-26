// LOADSAVE.c -- saving and loading on memory cards

#include "common.h"

static void LoadSaveGetFileListForMode(eCard card);
static bool LoadSaveWriteFile(eCard card, char *fileName, u32 numBytes, u8 *pData, bool *result);
static bool LoadSaveFileExists(eCard card, char *fileName, bool *result, bool *exists);
static bool LoadSaveFileErase(eCard card, char *fileName, bool *result);
static bool LoadSaveFileRename(eCard card, char *old, char *new, bool *result);

char gXG3ProductId[14] = "BASLUS-20302*";
char gXG3GameConfigId[14] = "BASLUS-20302C";
char gXG3GameId[15] = "BASLUS-20302M*";
char gXG3GameVersusId[15] = "BASLUS-20302MC";
char gXG3GameSingleId[15] = "BASLUS-20302MS";
char gXG3GameSpecialId[16] = "BASLUS-20302MS*";
char gXG3GameConfigSavedName[18] = "XG3 Game Settings";
char gXG3GameSavedName[16] = "XG3 Saved Game ";
static sceVu0IVECTOR gBgColorIcon1[4] = {
    { 128 },
    { 0, 128 },
    { 0, 0, 128 },
    { 128, 128, 128 }
};
static sceVu0FVECTOR gLightDirIcon1[3] = { { 0.5f, -0.5f, 0.5f } };
static sceVu0FVECTOR gLightColIcon1[3] = { { 0.9f, 0.9f, 0.9f } };
static u32 gBgTransIcon1 = 96;
static sceVu0FVECTOR gAmbientIcon1 = { 0.5f, 0.5f, 0.5f };
static char *gIcon1Names[3] = { "slime1.ico", "slime1.ico", "slime1.ico" };
static u32 gIcon1Sizes[3] = { 70264, 70264, 70264 };
static sceVu0IVECTOR gBgColorIcon2[4] = {
    { 128 },
    { 0, 128 },
    { 0, 0, 128 },
    { 128, 128, 128 }
};
static sceVu0FVECTOR gLightDirIcon2[3] = { { 0.5f, -0.5f, 0.5f } };
static sceVu0FVECTOR gLightColIcon2[3] = { { 0.9f, 0.9f, 0.9f } };
static u32 gBgTransIcon2 = 96;
static sceVu0FVECTOR gAmbientIcon2 = { 0.5f, 0.5f, 0.5f };
static char *gIcon2Names[3] = { "slime1.ico", "slime2.ico", "slime3.ico" };
static u32 gIcon2Sizes[3] = { 75808, 50680, 63856 };
char revolt2ProductId[14] = "BASLUS-20153*";
char revolt2GameId[14] = "BASLUS-20153G";
char revolt2TrackId[14] = "BASLUS-20153T";
char revolt2TrackNameGeneric[22] = "RC Revenge Pro Track ";
char revolt2GameSaveName[26] = "RC Revenge Pro Saved Game";
sOldTempMenuSystem *pMenuSystemG = &oldTempMenuSystem;
sLoadSaveClass gLoadSaveVar;
char gXG3GameSaveName[32];
char gXG3GameSaveId[24];
char gXG3GameLoadId[24];
char gXG3GameSaveIdToDelete[24];
char trackSaveNamesG[15][16];
char revolt2TrackSaveName[32];
char revolt2TrackSaveId[24];
char revolt2TrackSaveIdToDelete[24];
sOldTempMenuSystem oldTempMenuSystem;
sTempActiveMenu tempActiveMenu;

/*
================
LoadSaveAllocateSaveGameBuffer

Gets the memory for a file, 8 KB of zeros
================
*/
static u32 LoadSaveAllocateSaveGameBuffer(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name

    MemBlockAllocLo(&pLoadSaveVar->pSaveGameBuffer, 8192);
    MemBlockSet32(pLoadSaveVar->pSaveGameBuffer, 0, 8192);

    return 0;
}

/*
================
LoadSaveFreeSaveGameBuffer

Gives the memory for a file back
================
*/
static u32 LoadSaveFreeSaveGameBuffer(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name

    MemBlockFree(&pLoadSaveVar->pSaveGameBuffer);

    return 0;
}

/*
================
LoadSaveFindAnyGameSaves

Looks for a saved game in what was read of a card's directory. Returns the number of the first entry, or -1
================
*/
static s32 LoadSaveFindAnyGameSaves(eCard card)
{
    sCardClass *pCardVar = &gCardVar;
    char fileName[64];
    s32 i;

    for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
        if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
            strcpy(fileName, "/");
            strcat(fileName, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);
            strcat(fileName, "/");
            strcat(fileName, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);

            if (CardFileExists(card, fileName)) {
                return i;
            }
        }
    }

    return -1;
}

/*
================
LoadSaveFindAnyConfigSaves

Looks for saved settings in what was read of a card's directory. Returns the number of the first entry, or -1
================
*/
static s32 LoadSaveFindAnyConfigSaves(eCard card)
{
    sCardClass *pCardVar = &gCardVar;
    char fileName[64];
    s32 i;

    strcpy(fileName, "/");
    strcat(fileName, gXG3GameConfigId);
    strcat(fileName, "/");
    strcat(fileName, gXG3GameConfigId);

    for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
        if (strncmp(gXG3GameConfigId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameConfigId)) == 0) {
            if (CardFileExists(card, fileName)) {
                return i;
            }
        }
    }

    return -1;
}

/*
================
LoadSaveGetSaveNameForSelectionId

Puts the directory name of a card's saved game into gXG3GameLoadId, selectionId being its number in the list. Returns false if there are fewer
================
*/
static bool LoadSaveGetSaveNameForSelectionId(eCard card, s32 selectionId)
{
    sCardClass *pCardVar = &gCardVar;
    s32 i;
    bool bFound;
    u8 savesFound;

    savesFound = 0;
    bFound = false;

    for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
        if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
            if (selectionId == savesFound) {
                strcpy(gXG3GameLoadId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);
                bFound = true;
                break;
            }

            savesFound++;
        }
    }

    return bFound;
}

/*
================
LoadSaveGetGameIdForOverwrite

Puts the directory name of a card's saved game, by its number in the list, into gXG3GameSaveIdToDelete: it goes when the new one is there
================
*/
static void LoadSaveGetGameIdForOverwrite(eCard card, s32 saveNdx)
{
    sCardClass *pCardVar = &gCardVar;
    s32 i;
    s8 savesFound;

    savesFound = 0;

    for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
        if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
            if (saveNdx == savesFound) {
                strcpy(gXG3GameSaveIdToDelete, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);
                break;
            }

            savesFound++;
        }
    }
}

/*
================
LoadSaveRemoveTrailingSpacesFromName

Copies a name without the spaces at its end. The character 0xC5 becomes a 1
================
*/
static void LoadSaveRemoveTrailingSpacesFromName(char *srcStr, char *dstStr)
{
    char c;
    char *end;

    end = dstStr;

    while ((c = *srcStr++) != '\0') {
        if (c == '\xC5') {
            c = '1';
        }

        *dstStr++ = c;

        if (c != ' ') {
            end = dstStr;
        }
    }

    *end = '\0';
}

/*
================
LoadSaveCheckForBlankSaveName

Tells if a name is empty or has only spaces
================
*/
static bool LoadSaveCheckForBlankSaveName(char *saveName)
{
    s32 i;
    bool blank;

    blank = true;

    for (i = strlen(saveName) - 1; i >= 0; i--) {
        if (saveName[i] != ' ') {
            blank = false;
            break;
        }
    }

    return blank;
}

/*
================
LoadSaveGenerateDefaultGameSaveName

Makes the first name that no saved game on the card has: C1 to C40, or T1 to T40 for a game of two players together
================
*/
static void LoadSaveGenerateDefaultGameSaveName(eCard card, char *saveName, eGameTypes gameType)
{
    sCardClass *pCardVar = &gCardVar;
    char *pEntryName;    // our name
    s32 i;
    s32 j;
    bool unique;

    for (j = 0; j < 40; j++) {
        unique = true;

        if (gameType == GAME_TYPE_STD) {
            sprintf(saveName, "C%d", j + 1);
        } else {
            sprintf(saveName, "T%d", j + 1);
        }

        for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
            if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
                pEntryName = (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName;
                pEntryName += strlen(gXG3GameId);

                if (strcmp(pEntryName, saveName) == 0) {
                    unique = false;
                    break;
                }
            }
        }

        if (unique == true) {
            break;
        }
    }
}

/*
================
LoadSaveCheckForUniqueGameSaveName

Tells if no saved game on the card has this name. The one that is to be overwritten may have it
================
*/
static bool LoadSaveCheckForUniqueGameSaveName(eCard card, char *saveName, bool overwriteExistingSave, eGameTypes gameType)
{
    sCardClass *pCardVar = &gCardVar;
    char *pOverwriteName;
    char *pEntryName;    // our name
    char saveNameNoSpaces[32];
    s32 i;
    bool unique;

    unique = true;

    LoadSaveRemoveTrailingSpacesFromName(saveName, saveNameNoSpaces);

    if (overwriteExistingSave == true) {
        pOverwriteName = gXG3GameSaveIdToDelete;
        pOverwriteName += strlen(gXG3GameId);

        if (strcmp(saveNameNoSpaces, pOverwriteName) == 0) {
            return true;
        }
    }

    for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
        if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
            pEntryName = (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName;
            pEntryName += strlen(gXG3GameId);

            if (strcmp(pEntryName, saveNameNoSpaces) == 0) {
                unique = false;
                break;
            }
        }
    }

    return unique;
}

/*
================
LoadSaveCopyLoadedDataToViewBuffer

Gives the menu what it shows of a loaded game before the player accepts it
================
*/
static void LoadSaveCopyLoadedDataToViewBuffer(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name
    sGameDataClass *pSaveGameBuffer;

    pSaveGameBuffer = (sGameDataClass *) pLoadSaveVar->pSaveGameBuffer;

    strcpy(gFrontEndVar.memCardInfo.confirmLoadInfo.name, pSaveGameBuffer->players[0].name);

    gFrontEndVar.memCardInfo.confirmLoadInfo.bankBalance = pSaveGameBuffer->players[0].bankBalance;
    gFrontEndVar.memCardInfo.confirmLoadInfo.careerEarnings = pSaveGameBuffer->players[0].careerEarnings;
    gFrontEndVar.memCardInfo.confirmLoadInfo.rider = pSaveGameBuffer->players[0].rider;
    gFrontEndVar.memCardInfo.confirmLoadInfo.team = pSaveGameBuffer->players[0].team;

    gFrontEndVar.memCardInfo.confirmLoadInfo.speedClassUnlocked = pSaveGameBuffer->speedClassUnlocked;
    gFrontEndVar.memCardInfo.confirmLoadInfo.tracksUnlocked = pSaveGameBuffer->tracksUnlocked;

    gFrontEndVar.memCardInfo.confirmLoadInfo.currentCup = pSaveGameBuffer->currentCup;
}

/*
================
LoadSaveCopyGameDataToGameSaveBuffer

Puts the state of the game into the memory of the file, with its checksum behind it
================
*/
static void LoadSaveCopyGameDataToGameSaveBuffer(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sGameDataClass *pSaveGameBuffer;
    u32 checksum;    // our name

    pSaveGameBuffer = (sGameDataClass *) pLoadSaveVar->pSaveGameBuffer;

    *pSaveGameBuffer++ = gGameDataVar;

    checksum = ResCalcChecksum(0, (u32 *) pLoadSaveVar->pSaveGameBuffer, sizeof(sGameDataClass));

    *(u32 *) pSaveGameBuffer = checksum;
}

/*
================
LoadSaveCopyGameSaveBufferToPlayer2Data

Takes the player out of a loaded game as the second player of this one, with the settings of the pad
================
*/
static void LoadSaveCopyGameSaveBufferToPlayer2Data(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name
    sGameDataClass *pGameData;
    sGameDataPlayer *pPlayerData;    // our name

    pGameData = &gGameDataVar;
    pPlayerData = &pGameData->players[1];

    *pPlayerData = ((sGameDataClass *) pLoadSaveVar->pSaveGameBuffer)->players[0];

    FESetGameControlsFromGameDataVar(2);
}

/*
================
LoadSaveCopyGameSaveBufferToGameData

Takes over a loaded game, with its settings for pads, sound, picture and language, and notes whether it is one of two players together
================
*/
static void LoadSaveCopyGameSaveBufferToGameData(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sGameClass *pGameVar = &gGameVar;
    sGameDataClass *pGameData;

    pGameData = &gGameDataVar;

    *pGameData = *(sGameDataClass *) pLoadSaveVar->pSaveGameBuffer;

    gGameDataContinue = gGameDataVar;

    FESetGameControlsFromGameDataVar(1);
    FESetGameControlsFromGameDataVar(2);

    gXGSfxVar.userVol = pGameData->audio.volumeSFX;
    gXGMusicVar.userVol = pGameData->audio.volumeBGM;

    XGMusicSetVol(pGameData->audio.volumeBGM);
    SfxSetVolume(pGameData->audio.volumeSFX);

    if (pGameData->audio.musicChannels < 3) {
        SfxSetMode(1);
    } else {
        SfxSetMode(2);
    }

    XVideoAdjust(pGameData->screenOffsetX, pGameData->screenOffsetY);

    LanguageFrontEndSet(pGameData->language);

    if (pLoadSaveVar->loadSaveMode != LOADSAVE_MODE_GAME_VERSUS_LOAD) {
        if (strncmp(gXG3GameVersusId, gXG3GameLoadId, strlen(gXG3GameVersusId)) == 0) {
            pGameVar->gameType = GAME_TYPE_COOP;
        } else {
            pGameVar->gameType = GAME_TYPE_STD;
        }
    }
}

/*
================
LoadSaveExtractConfigFromGameSaveBuffer

Takes over only the settings of a loaded file. The volumes are set at once if bSetAudio says so
================
*/
static void LoadSaveExtractConfigFromGameSaveBuffer(bool bSetAudio)
{
    sGameDataPlayer *pPlayerData;
    sGameDataPlayer *pPlayerSavedData;
    sGameDataClass *pSaveGameBuffer;
    sGameDataClass *pGameData;
    u8 i;

    pSaveGameBuffer = (sGameDataClass *) gLoadSaveVar.pSaveGameBuffer;
    pGameData = &gGameDataVar;

    pPlayerData = &pGameData->players[0];
    pPlayerSavedData = &pSaveGameBuffer->players[0];

    pPlayerData->bVibration = pPlayerSavedData->bVibration;

    for (i = 0; i < 8; i++) {
        pPlayerData->controllerConfig[i] = pPlayerSavedData->controllerConfig[i];
    }

    pPlayerData = &pGameData->players[1];
    pPlayerSavedData = &pSaveGameBuffer->players[1];

    pPlayerData->bVibration = pPlayerSavedData->bVibration;

    for (i = 0; i < 8; i++) {
        pPlayerData->controllerConfig[i] = pPlayerSavedData->controllerConfig[i];
    }

    FESetGameControlsFromGameDataVar(1);
    FESetGameControlsFromGameDataVar(2);

    pGameData->audio = pSaveGameBuffer->audio;

    if (bSetAudio) {
        gXGSfxVar.userVol = pGameData->audio.volumeSFX;
        gXGMusicVar.userVol = pGameData->audio.volumeBGM;

        XGMusicSetVol(pGameData->audio.volumeBGM);
        SfxSetVolume(pGameData->audio.volumeSFX);

        if (pGameData->audio.musicChannels < 3) {
            SfxSetMode(1);
        } else {
            SfxSetMode(2);
        }
    }

    pGameData->screenOffsetX = pSaveGameBuffer->screenOffsetX;
    pGameData->screenOffsetY = pSaveGameBuffer->screenOffsetY;

    XVideoAdjust(pGameData->screenOffsetX, pGameData->screenOffsetY);

    pGameData->language = pSaveGameBuffer->language;
    pGameData->maxBikes = pSaveGameBuffer->maxBikes;
}

/*
================
LoadSaveValidateGameSaveChecksum

Tells if the checksum behind the loaded data is right
================
*/
static bool LoadSaveValidateGameSaveChecksum(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name
    sGameDataClass *pSaveGameBuffer;
    u32 checksum;    // our name

    pSaveGameBuffer = (sGameDataClass *) pLoadSaveVar->pSaveGameBuffer;
    pSaveGameBuffer++;    // the checksum stands behind the data

    checksum = ResCalcChecksum(0, (u32 *) pLoadSaveVar->pSaveGameBuffer, sizeof(sGameDataClass));

    return *(u32 *) pSaveGameBuffer == checksum;
}

/*
================
LoadSaveSetupClass

Counts from 44 and from 2 down to 0 and does nothing else
================
*/
void LoadSaveSetupClass(sLoadSaveData *pLoadSaveData)
{
    s32 i;

    for (i = 0; i < 45; i++) {
    }

    for (i = 0; i < 3; i++) {
    }
}

/*
================
LoadSaveInit

Gets ready to load or save, with nothing known about the memory cards
================
*/
void LoadSaveInit(eLoadSaveMode mode)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;

    pLoadSaveVar->loadSaveMode = mode;
    pLoadSaveVar->cardSelected = CARD_1;

    pLoadSaveVar->card1Status = CARD_NOT_PRESENT;
    pLoadSaveVar->cardStatus = CARD_NOT_PRESENT;
    pLoadSaveVar->card2Status = CARD_NOT_PRESENT;
    pLoadSaveVar->status = STATE_FIRST_TIME;

    pLoadSaveVar->pSaveGameBuffer = NULL;
    pLoadSaveVar->pGameSaveData = NULL;

    pLoadSaveVar->checkingCards = false;
    pLoadSaveVar->checkingForSave = false;
    pLoadSaveVar->card1Checked = false;
    pLoadSaveVar->card2Checked = false;

    pLoadSaveVar->checkCard1ForSave = true;
    pLoadSaveVar->checkCard2ForSave = true;

    CardMarkAllRefreshNeeded();
}

/*
================
LoadSaveCheckIfCardInSlot1

Asks up to seven times if there is a memory card in the first slot
================
*/
bool LoadSaveCheckIfCardInSlot1(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    s32 retries;

    retries = 6;

    do {
        pLoadSaveVar->card1Status = CardGetStatus(CARD_1);

        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
            return true;
        }
    } while (retries--);

    return false;
}

/*
================
LoadSaveAutoLoadGameConfig

Loads the settings from the first memory card when the game starts, with three tries. Tells if that went well
================
*/
bool LoadSaveAutoLoadGameConfig(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sCardClass *pCardVar = &gCardVar;    // our name
    s32 retries;
    bool configLoaded;
    char fileName[64];

    pLoadSaveVar->cardSelected = CARD_1;
    configLoaded = false;
    retries = 3;

    while (retries-- && !configLoaded) {
        pLoadSaveVar->card1Status = CardGetStatus(CARD_1);

        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
            CardGetDirectory(pLoadSaveVar->cardSelected, gXG3GameConfigId, 99, pCardVar->cardDirectory[pLoadSaveVar->cardSelected].dirTable);

            if (LoadSaveFindAnyConfigSaves(pLoadSaveVar->cardSelected) == -1) {
                break;
            }

            LoadSaveAllocateSaveGameBuffer();

            strcpy(fileName, "/");
            strcat(fileName, gXG3GameConfigId);
            strcat(fileName, "/");
            strcat(fileName, gXG3GameConfigId);

            if (CardReadData(pLoadSaveVar->cardSelected, fileName, 8192, pLoadSaveVar->pSaveGameBuffer)) {
                if (LoadSaveValidateGameSaveChecksum() == true) {
                    LoadSaveExtractConfigFromGameSaveBuffer(false);

                    configLoaded = true;
                }
            }

            LoadSaveFreeSaveGameBuffer();
        }
    }

    return configLoaded;
}

/*
================
LoadSaveCheckFreeSpaceOnCards

Tells if one of the two cards has room for a game (202 clusters) and the settings (82), or has them already. Waits for the cards, with three tries
================
*/
eLoadSaveFreeSpace LoadSaveCheckFreeSpaceOnCards(void)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sCardClass *pCardVar = &gCardVar;
    s32 retries;
    bool freeSpace;
    bool bConfigFoundCard1;
    bool bConfigFoundCard2;
    bool bGameFoundCard1;
    bool bGameFoundCard2;

    freeSpace = false;
    retries = 3;

    while (retries-- && !freeSpace) {
        pLoadSaveVar->card1Status = CardGetStatus(CARD_1);
        CardGetDirectory(CARD_1, gXG3ProductId, 99, pCardVar->cardDirectory[CARD_1].dirTable);

        if (LoadSaveFindAnyConfigSaves(CARD_1) != -1) {
            bConfigFoundCard1 = true;
        } else {
            bConfigFoundCard1 = false;
        }

        if (LoadSaveFindAnyGameSaves(CARD_1) != -1) {
            bGameFoundCard1 = true;
        } else {
            bGameFoundCard1 = false;
        }

        if (bConfigFoundCard1 && bGameFoundCard1) {
            freeSpace = true;
        } else if (bConfigFoundCard1) {
            if (pCardVar->cardDirectory[CARD_1].freeClusters >= 202) {
                freeSpace = true;
            }
        } else if (bGameFoundCard1) {
            if (pCardVar->cardDirectory[CARD_1].freeClusters >= 82) {
                freeSpace = true;
            }
        }

        pLoadSaveVar->card2Status = CardGetStatus(CARD_2);
        CardGetDirectory(CARD_2, gXG3ProductId, 99, pCardVar->cardDirectory[CARD_2].dirTable);

        if (LoadSaveFindAnyConfigSaves(CARD_2) != -1) {
            bConfigFoundCard2 = true;
        } else {
            bConfigFoundCard2 = false;
        }

        if (LoadSaveFindAnyGameSaves(CARD_2) != -1) {
            bGameFoundCard2 = true;
        } else {
            bGameFoundCard2 = false;
        }

        if (bConfigFoundCard2 && bGameFoundCard2) {
            freeSpace = true;
        } else if (bConfigFoundCard2) {
            if (pCardVar->cardDirectory[CARD_2].freeClusters >= 202) {
                freeSpace = true;
            }
        } else if (bGameFoundCard2) {
            if (pCardVar->cardDirectory[CARD_2].freeClusters >= 82) {
                freeSpace = true;
            }
        }

        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
            if (pLoadSaveVar->card1Status == CARD_UNFORMATTED) {
                freeSpace = true;
            } else if (pCardVar->cardDirectory[CARD_1].freeClusters >= 284) {
                freeSpace = true;
            }
        }

        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
            if (pLoadSaveVar->card2Status == CARD_UNFORMATTED) {
                freeSpace = true;
            } else if (pCardVar->cardDirectory[CARD_2].freeClusters >= 284) {
                freeSpace = true;
            }
        }

        if (pLoadSaveVar->card1Status == CARD_NOT_PRESENT && pLoadSaveVar->card2Status == CARD_NOT_PRESENT) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_NOCARDS_FOUND;
            pLoadSaveVar->freeSpaceChecked = true;
            return LOADSAVE_FS_NOCARDS_FOUND;
        }
    }

    if (!freeSpace) {
        if (pLoadSaveVar->card1Status == CARD_OKAY && pLoadSaveVar->card2Status == CARD_OKAY) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_BOTH;
            pLoadSaveVar->freeSpaceChecked = true;
            return LOADSAVE_FS_CARDFULL_BOTH;
        } else if (pLoadSaveVar->card1Status == CARD_OKAY) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_1;
            pLoadSaveVar->freeSpaceChecked = true;
            return LOADSAVE_FS_CARDFULL_1;
        } else {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_2;
            pLoadSaveVar->freeSpaceChecked = true;
            return LOADSAVE_FS_CARDFULL_2;
        }
    }

    return LOADSAVE_FS_SPACE_OK;
}

/*
================
LoadSaveKeepCheckingFreeSpaceOnCards

The same question as LoadSaveCheckFreeSpaceOnCards, asked in each frame without waiting: one step at a time, first the state of both cards, every 25
frames, then their directories where they have changed, then the files. Until all is known it returns the last answer
================
*/
eLoadSaveFreeSpace LoadSaveKeepCheckingFreeSpaceOnCards(u32 frameCnt)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sCardClass *pCardVar = &gCardVar;
    eCardStatus card1Status;
    eCardStatus card2Status;
    bool bConfigFoundCard1;
    bool bConfigFoundCard2;
    bool bGameFoundCard1;
    bool bGameFoundCard2;
    bool freeSpace;

    freeSpace = false;
    bConfigFoundCard1 = bConfigFoundCard2 = false;
    bGameFoundCard1 = bGameFoundCard2 = false;

    if (!pLoadSaveVar->checkingForSave) {
        pLoadSaveVar->freeSpaceChecked = false;

        if (!pLoadSaveVar->checkingDirs) {
            if (!pLoadSaveVar->checkingCards) {
                if ((frameCnt % 25) == 0) {
                    if (!pLoadSaveVar->card1Checked) {
                        if (CardCheckStatusASync(CARD_1)) {
                            pLoadSaveVar->checkingCards = true;
                        }
                    } else {
                        if (CardCheckStatusASync(CARD_2)) {
                            pLoadSaveVar->checkingCards = true;
                        }
                    }
                }
            } else {
                if (!pLoadSaveVar->card1Checked) {
                    if (CardGetStatusASync(CARD_1, &card1Status)) {
                        pLoadSaveVar->card1Status = card1Status;
                        pLoadSaveVar->checkingCards = false;
                        pLoadSaveVar->card1Checked = true;
                        pLoadSaveVar->card2Checked = false;
                    }
                } else {
                    if (CardGetStatusASync(CARD_2, &card2Status)) {
                        pLoadSaveVar->card2Status = card2Status;
                        pLoadSaveVar->checkingCards = false;
                        pLoadSaveVar->card1Checked = false;
                        pLoadSaveVar->card2Checked = false;
                        pLoadSaveVar->checkingDirs = true;
                    }
                }
            }
        } else {
            if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                if (pCardVar->cardDirectory[CARD_1].bRefreshNeeded) {
                    CardGetDirectory(CARD_1, gXG3ProductId, 99, pCardVar->cardDirectory[CARD_1].dirTable);
                    pCardVar->cardDirectory[CARD_1].bRefreshNeeded = false;
                    pLoadSaveVar->checkCard1ForSave = true;
                }
            }

            if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                if (pCardVar->cardDirectory[CARD_2].bRefreshNeeded) {
                    CardGetDirectory(CARD_2, gXG3ProductId, 99, pCardVar->cardDirectory[CARD_2].dirTable);
                    pCardVar->cardDirectory[CARD_2].bRefreshNeeded = false;
                    pLoadSaveVar->checkCard2ForSave = true;
                }
            }

            pLoadSaveVar->checkingForSave = true;
            pLoadSaveVar->checkingDirs = false;
        }
    } else {
        if (!pLoadSaveVar->card1Checked) {
            if (pLoadSaveVar->checkCard1ForSave) {
                if (LoadSaveFindAnyConfigSaves(CARD_1) != -1) {
                    bConfigFoundCard1 = true;
                } else {
                    bConfigFoundCard1 = false;
                }

                if (LoadSaveFindAnyGameSaves(CARD_1) != -1) {
                    bGameFoundCard1 = true;
                } else {
                    bGameFoundCard1 = false;
                }

                pLoadSaveVar->checkCard1ForSave = false;
            }

            if (bConfigFoundCard1 && bGameFoundCard1) {
                freeSpace = true;
            } else if (bConfigFoundCard1) {
                if (pCardVar->cardDirectory[CARD_1].freeClusters >= 202) {
                    freeSpace = true;
                }
            } else if (bGameFoundCard1) {
                if (pCardVar->cardDirectory[CARD_1].freeClusters >= 82) {
                    freeSpace = true;
                }
            }

            pLoadSaveVar->card1Checked = true;
            pLoadSaveVar->card2Checked = false;
        } else if (!pLoadSaveVar->card2Checked) {
            if (pLoadSaveVar->checkCard2ForSave) {
                if (LoadSaveFindAnyConfigSaves(CARD_2) != -1) {
                    bConfigFoundCard2 = true;
                } else {
                    bConfigFoundCard2 = false;
                }

                if (LoadSaveFindAnyGameSaves(CARD_2) != -1) {
                    bGameFoundCard2 = true;
                } else {
                    bGameFoundCard2 = false;
                }

                pLoadSaveVar->checkCard2ForSave = false;
            }

            if (bConfigFoundCard2 && bGameFoundCard2) {
                freeSpace = true;
            } else if (bConfigFoundCard2) {
                if (pCardVar->cardDirectory[CARD_2].freeClusters >= 202) {
                    freeSpace = true;
                }
            } else if (bGameFoundCard2) {
                if (pCardVar->cardDirectory[CARD_2].freeClusters >= 82) {
                    freeSpace = true;
                }
            }

            pLoadSaveVar->card2Checked = true;
        }

        if (pLoadSaveVar->card1Checked && pLoadSaveVar->card2Checked) {
            pLoadSaveVar->checkingForSave = false;
            pLoadSaveVar->freeSpaceChecked = true;
            pLoadSaveVar->checkingCards = false;
            pLoadSaveVar->card1Checked = false;
            pLoadSaveVar->card2Checked = false;
        }
    }

    if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
        if (pLoadSaveVar->card1Status == CARD_UNFORMATTED) {
            freeSpace = true;
        } else if (pCardVar->cardDirectory[CARD_1].freeClusters >= 284) {
            freeSpace = true;
        }
    }

    if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
        if (pLoadSaveVar->card2Status == CARD_UNFORMATTED) {
            freeSpace = true;
        } else if (pCardVar->cardDirectory[CARD_2].freeClusters >= 284) {
            freeSpace = true;
        }
    }

    if (!freeSpace) {
        if (!pLoadSaveVar->freeSpaceChecked) {
            return pLoadSaveVar->loadSaveFreeSpace;
        }

        if (pLoadSaveVar->card1Status == CARD_NOT_PRESENT && pLoadSaveVar->card2Status == CARD_NOT_PRESENT) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_NOCARDS_FOUND;
            return LOADSAVE_FS_NOCARDS_FOUND;
        }

        if (pLoadSaveVar->card1Status == CARD_OKAY && pLoadSaveVar->card2Status == CARD_OKAY) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_BOTH;
            return LOADSAVE_FS_CARDFULL_BOTH;
        } else if (pLoadSaveVar->card1Status == CARD_OKAY) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_1;
            return LOADSAVE_FS_CARDFULL_1;
        }

        if (pLoadSaveVar->card2Status == CARD_OKAY) {
            pLoadSaveVar->loadSaveFreeSpace = LOADSAVE_FS_CARDFULL_2;
            return LOADSAVE_FS_CARDFULL_2;
        }
    }

    return LOADSAVE_FS_SPACE_OK;
}

/*
================
LoadSaveCheckCardStatus

Checks a card without waiting: begins a check every 25th frame and writes the result into cardStatus when it has come
================
*/
static void LoadSaveCheckCardStatus(eCard card, eCardStatus *cardStatus, u32 frameCnt)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;

    if (!pLoadSaveVar->checkingCards) {
        if (frameCnt % 25 == 0) {
            if (CardCheckStatusASync(card)) {
                pLoadSaveVar->checkingCards = true;
            }
        }
    } else {
        if (CardGetStatusASync(card, cardStatus)) {
            pLoadSaveVar->checkingCards = false;
        }
    }
}

/*
================
LoadSaveProcess

Runs the saving and loading for one frame: a machine of states that watches the cards, reads their directories,
asks the player and writes or reads a file step by step. frameCnt counts the frames, every 25th looks for new cards.
The menu puts the buttons into loadSaveInfo.input and shows loadSaveInfo.screen
================
*/
s32 LoadSaveProcess(u32 frameCnt)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sCardClass *pCardVar = &gCardVar;
    sGameClass *pGameVar = &gGameVar;
    sLoadSaveInfo *pLoadSaveInfo = &pLoadSaveVar->loadSaveInfo;

    switch (pLoadSaveVar->status) {
    case STATE_FIRST_TIME:
        pLoadSaveVar->status = STATE_INITIALISING;
        pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
        break;
    case STATE_INITIALISING:
        pLoadSaveVar->status = STATE_PRE_CHECKING;
        pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
        break;
    case STATE_PRE_CHECKING:
        CardWaitASyncFuncTerm();

        pLoadSaveVar->checkingCards = false;
        pLoadSaveVar->card1Checked = false;
        pLoadSaveVar->card2Checked = false;
        pLoadSaveVar->cardsChecked = false;

        pLoadSaveVar->status = STATE_CHECKING;
        pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
        break;
    case STATE_CHECKING: {
        eCardStatus card1Status;
        eCardStatus card2Status;

        card1Status = pLoadSaveVar->card1Status;
        card2Status = pLoadSaveVar->card2Status;

        pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;

        if (!pLoadSaveVar->checkingCards) {
            if (frameCnt % 25 == 0) {
                if (!pLoadSaveVar->card1Checked) {
                    if (CardCheckStatusASync(CARD_1)) {
                        pLoadSaveVar->checkingCards = true;
                    }
                } else {
                    if (CardCheckStatusASync(CARD_2)) {
                        pLoadSaveVar->checkingCards = true;
                    }
                }
            }
        } else {
            if (!pLoadSaveVar->card1Checked) {
                if (CardGetStatusASync(CARD_1, &card1Status)) {
                    pLoadSaveVar->checkingCards = false;

                    pLoadSaveVar->card1Checked = true;
                    pLoadSaveVar->card2Checked = false;
                }
            } else {
                if (CardGetStatusASync(CARD_2, &card2Status)) {
                    pLoadSaveVar->card1Checked = false;
                    pLoadSaveVar->card2Checked = true;
                    pLoadSaveVar->cardsChecked = true;
                }
            }
        }
        pLoadSaveVar->card1Status = card1Status;
        pLoadSaveVar->card2Status = card2Status;

        if (pLoadSaveVar->cardsChecked) {
            pLoadSaveVar->card1PrevStatus = card1Status;
            pLoadSaveVar->card2PrevStatus = card2Status;

            pLoadSaveVar->checkingCards = false;
            pLoadSaveVar->card1Checked = false;
            pLoadSaveVar->card2Checked = false;

            pLoadSaveVar->status = STATE_PRE_READING_DIR;
        }
        break;
    }
    case STATE_PRE_READING_DIR:
        CardWaitASyncFuncTerm();

        pLoadSaveVar->status = STATE_READING_DIR;
        break;
    case STATE_READING_DIR: {
        sLoadSaveCardInfo *pLoadSaveCard1Info = &pLoadSaveVar->loadSaveInfo.cardInfo[0];
        sLoadSaveCardInfo *pLoadSaveCard2Info = &pLoadSaveVar->loadSaveInfo.cardInfo[1];

        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
            if (pLoadSaveVar->card1Status != CARD_UNFORMATTED) {
                CardChangeDirectory(CARD_1, "/", NULL);
            }
        }
        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
            if (pLoadSaveVar->card2Status != CARD_UNFORMATTED) {
                CardChangeDirectory(CARD_2, "/", NULL);
            }
        }

        switch (pLoadSaveVar->loadSaveMode) {
        case LOADSAVE_MODE_CONFIG_SAVE:
            if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card1Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_1, gXG3GameConfigId, 99, pCardVar->cardDirectory[0].dirTable);
                }
            }
            if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card2Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_2, gXG3GameConfigId, 99, pCardVar->cardDirectory[1].dirTable);
                }
            }
            break;
        case LOADSAVE_MODE_GAME_SAVE:
        case LOADSAVE_MODE_GAME_LOAD:
            if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card1Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_1, gXG3GameId, 99, pCardVar->cardDirectory[0].dirTable);
                }
            }
            if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card2Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_2, gXG3GameId, 99, pCardVar->cardDirectory[1].dirTable);
                }
            }
            break;
        case LOADSAVE_MODE_GAME_VERSUS_LOAD:
            if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card1Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_1, gXG3GameSpecialId, 99, pCardVar->cardDirectory[0].dirTable);
                }
            }
            if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                if (pLoadSaveVar->card2Status != CARD_UNFORMATTED) {
                    CardGetDirectory(CARD_2, gXG3GameSpecialId, 99, pCardVar->cardDirectory[1].dirTable);
                }
            }
            break;
        }

        pCardVar->cardDirectory[0].bRefreshNeeded = false;
        pCardVar->cardDirectory[1].bRefreshNeeded = false;

        if (pLoadSaveVar->card1Status != CARD_UNFORMATTED) {
            if (pCardVar->cardDirectory[0].entriesFound >= 0) {
                LoadSaveGetFileListForMode(CARD_1);
            } else {
                pLoadSaveCard1Info->entriesFound = 0;
                pLoadSaveCard1Info->bFreeSpace = false;
            }
        } else {
            pLoadSaveCard1Info->bFreeSpace = true;
            pLoadSaveCard1Info->entriesFound = 0;
        }
        if (pLoadSaveVar->card2Status != CARD_UNFORMATTED) {
            if (pCardVar->cardDirectory[1].entriesFound >= 0) {
                LoadSaveGetFileListForMode(CARD_2);
            } else {
                pLoadSaveCard2Info->entriesFound = 0;
                pLoadSaveCard2Info->bFreeSpace = false;
            }
        } else {
            pLoadSaveCard2Info->bFreeSpace = true;
            pLoadSaveCard2Info->entriesFound = 0;
        }
        if (pLoadSaveVar->cardSelected == CARD_NONE) {
            pLoadSaveVar->cardSelected = CARD_1;
        }

        switch (pLoadSaveVar->loadSaveMode) {
        case LOADSAVE_MODE_CONFIG_SAVE:
        case LOADSAVE_MODE_GAME_SAVE:
            if (pLoadSaveVar->cardSelected == CARD_1) {
                if (pLoadSaveVar->card1Status == CARD_NOT_PRESENT || pLoadSaveVar->card1Status == CARD_LIBRARY_BUG) {
                    if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                        if (pLoadSaveCard2Info->entriesFound || pLoadSaveCard2Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                            pLoadSaveVar->cardSelected = CARD_2;
                        } else {
                            pLoadSaveVar->cardSelected = CARD_2;
                            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                            }
                        }
                    } else {
                        pLoadSaveVar->cardSelected = CARD_NONE;
                        pLoadSaveInfo->screen = LOADSAVE_NO_CARDS;
                    }
                } else {
                    if (!pLoadSaveCard1Info->entriesFound && !pLoadSaveCard1Info->bFreeSpace) {
                        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                            if (pLoadSaveCard2Info->entriesFound || pLoadSaveCard2Info->bFreeSpace) {
                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_2;
                            } else {
                                if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                    pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_BOTH_CONFIG;
                                } else {
                                    pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_BOTH_GAME;
                                }
                            }
                        } else {
                            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                            }
                        }
                    } else {
                        pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                    }
                }
            } else if (pLoadSaveVar->cardSelected == CARD_2) {
                if (pLoadSaveVar->card2Status == CARD_NOT_PRESENT || pLoadSaveVar->card2Status == CARD_LIBRARY_BUG) {
                    if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                        if (pLoadSaveCard1Info->entriesFound || pLoadSaveCard1Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                            pLoadSaveVar->cardSelected = CARD_1;
                        } else {
                            pLoadSaveVar->cardSelected = CARD_1;
                            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                            }
                        }
                    } else {
                        pLoadSaveVar->cardSelected = CARD_NONE;
                        pLoadSaveInfo->screen = LOADSAVE_NO_CARDS;
                    }
                } else {
                    if (!pLoadSaveCard2Info->entriesFound && !pLoadSaveCard2Info->bFreeSpace) {
                        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                            if (pLoadSaveCard1Info->entriesFound || pLoadSaveCard1Info->bFreeSpace) {
                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_1;
                            } else {
                                if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                    pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_BOTH_CONFIG;
                                } else {
                                    pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_BOTH_GAME;
                                }
                            }
                        } else {
                            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                            }
                        }
                    } else {
                        pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                    }
                }
            }
            break;
        case LOADSAVE_MODE_GAME_VERSUS_LOAD:
        case LOADSAVE_MODE_GAME_LOAD:
            if (pLoadSaveVar->cardSelected == CARD_1) {
                if (pLoadSaveVar->card1Status == CARD_NOT_PRESENT || pLoadSaveVar->card1Status == CARD_LIBRARY_BUG) {
                    if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                        pLoadSaveVar->cardSelected = CARD_2;
                        if (pLoadSaveCard2Info->entriesFound) {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        }
                    } else {
                        pLoadSaveVar->cardSelected = CARD_NONE;
                        pLoadSaveInfo->screen = LOADSAVE_NO_CARDS;
                    }
                } else {
                    if (!pLoadSaveCard1Info->entriesFound) {
                        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                            if (pLoadSaveCard2Info->entriesFound) {
                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_2;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_BOTH_FOUND;
                            }
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        }
                    } else {
                        pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                    }
                }
            } else if (pLoadSaveVar->cardSelected == CARD_2) {
                if (pLoadSaveVar->card2Status == CARD_NOT_PRESENT || pLoadSaveVar->card2Status == CARD_LIBRARY_BUG) {
                    if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                        pLoadSaveVar->cardSelected = CARD_1;
                        if (pLoadSaveCard1Info->entriesFound) {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        }
                    } else {
                        pLoadSaveVar->cardSelected = CARD_NONE;
                        pLoadSaveInfo->screen = LOADSAVE_NO_CARDS;
                    }
                } else {
                    if (!pLoadSaveCard2Info->entriesFound) {
                        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                            if (pLoadSaveCard1Info->entriesFound) {
                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_1;
                            } else {
                                pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_BOTH_FOUND;
                            }
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        }
                    } else {
                        pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                    }
                }
            }
            break;
        }

        pLoadSaveVar->status = STATE_PRE_WAITING;
        break;
    }
    case STATE_PRE_WAITING:
        CardWaitASyncFuncTerm();

        pLoadSaveVar->checkingCards = false;
        pLoadSaveVar->card1Checked = false;
        pLoadSaveVar->card2Checked = false;

        pLoadSaveVar->status = STATE_WAITING;
        break;
    case STATE_WAITING: {
        sLoadSaveCardInfo *pLoadSaveCardInfo;
        sLoadSaveCardInfo *pLoadSaveCard1Info;
        sLoadSaveCardInfo *pLoadSaveCard2Info;
        eCardStatus card1Status;
        eCardStatus card2Status;

        card1Status = pLoadSaveVar->card1Status;
        card2Status = pLoadSaveVar->card2Status;

        pLoadSaveCard1Info = &pLoadSaveVar->loadSaveInfo.cardInfo[0];
        pLoadSaveCard2Info = &pLoadSaveVar->loadSaveInfo.cardInfo[1];

        if (!pLoadSaveVar->checkingCards) {
            if (frameCnt % 25 == 0) {
                if (!pLoadSaveVar->card1Checked) {
                    if (CardCheckStatusASync(CARD_1)) {
                        pLoadSaveVar->checkingCards = true;
                    }
                } else {
                    if (CardCheckStatusASync(CARD_2)) {
                        pLoadSaveVar->checkingCards = true;
                    }
                }
            }
        } else {
            if (!pLoadSaveVar->card1Checked) {
                if (CardGetStatusASync(CARD_1, &card1Status)) {
                    pLoadSaveVar->checkingCards = false;

                    pLoadSaveVar->card1Checked = true;
                    pLoadSaveVar->card2Checked = false;
                }
            } else {
                if (CardGetStatusASync(CARD_2, &card2Status)) {
                    pLoadSaveVar->checkingCards = false;

                    pLoadSaveVar->card1Checked = false;
                    pLoadSaveVar->card2Checked = true;
                }
            }
        }
        pLoadSaveVar->card1PrevStatus = pLoadSaveVar->card1Status;
        pLoadSaveVar->card2PrevStatus = pLoadSaveVar->card2Status;

        pLoadSaveVar->card1Status = card1Status;
        pLoadSaveVar->card2Status = card2Status;

        if (pLoadSaveVar->card1Status != pLoadSaveVar->card1PrevStatus || pLoadSaveVar->card2Status != pLoadSaveVar->card2PrevStatus) {
            pLoadSaveVar->status = STATE_PRE_CHECKING;
            break;
        }

        if ((pLoadSaveInfo->input & LOADSAVE_INPUT_CARD_2) && pLoadSaveVar->cardSelected == CARD_1) {
            if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                switch (pLoadSaveVar->loadSaveMode) {
                case LOADSAVE_MODE_CONFIG_SAVE:
                    if (pLoadSaveCard1Info->entriesFound || pLoadSaveCard1Info->bFreeSpace) {
                        pLoadSaveVar->cardSelected = CARD_2;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard2Info->entriesFound && !pLoadSaveCard2Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                case LOADSAVE_MODE_GAME_SAVE:
                    if (pLoadSaveCard1Info->entriesFound || pLoadSaveCard1Info->bFreeSpace) {
                        pLoadSaveVar->cardSelected = CARD_2;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard2Info->entriesFound && !pLoadSaveCard2Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                case LOADSAVE_MODE_GAME_VERSUS_LOAD:
                case LOADSAVE_MODE_GAME_LOAD:
                    if (pLoadSaveCard1Info->entriesFound) {
                        pLoadSaveVar->cardSelected = CARD_2;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard2Info->entriesFound) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                }
            }
        } else if ((pLoadSaveInfo->input & LOADSAVE_INPUT_CARD_1) && pLoadSaveVar->cardSelected == CARD_2) {
            if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                switch (pLoadSaveVar->loadSaveMode) {
                case LOADSAVE_MODE_CONFIG_SAVE:
                    if (pLoadSaveCard2Info->entriesFound || pLoadSaveCard2Info->bFreeSpace) {
                        pLoadSaveVar->cardSelected = CARD_1;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard1Info->entriesFound && !pLoadSaveCard1Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_CONFIG;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                case LOADSAVE_MODE_GAME_SAVE:
                    if (pLoadSaveCard2Info->entriesFound || pLoadSaveCard2Info->bFreeSpace) {
                        pLoadSaveVar->cardSelected = CARD_1;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard1Info->entriesFound && !pLoadSaveCard1Info->bFreeSpace) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SPACE_GAME;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                case LOADSAVE_MODE_GAME_VERSUS_LOAD:
                case LOADSAVE_MODE_GAME_LOAD:
                    if (pLoadSaveCard2Info->entriesFound) {
                        pLoadSaveVar->cardSelected = CARD_1;
                        FEPlaySfx(0);

                        if (!pLoadSaveCard1Info->entriesFound) {
                            pLoadSaveInfo->screen = LOADSAVE_NO_SAVES_FOUND;
                        } else {
                            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                        }
                    }
                    break;
                }
            }
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            bool bGoBack;
            bool bGoOtherCard;

            bGoOtherCard = false;
            bGoBack = false;

            if (pLoadSaveVar->cardSelected == CARD_NONE) {
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_BACK;
                break;
            }

            switch (pLoadSaveVar->loadSaveMode) {
            case LOADSAVE_MODE_CONFIG_SAVE:
            case LOADSAVE_MODE_GAME_SAVE:
                if (pLoadSaveVar->cardSelected == CARD_1) {
                    if (!pLoadSaveCard1Info->entriesFound && !pLoadSaveCard1Info->bFreeSpace) {
                        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                            if (!pLoadSaveCard2Info->entriesFound && !pLoadSaveCard2Info->bFreeSpace) {
                                bGoBack = true;
                            } else {
                                bGoOtherCard = true;

                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_2;
                            }
                        } else {
                            bGoBack = true;
                        }
                    }
                } else {
                    if (!pLoadSaveCard2Info->entriesFound && !pLoadSaveCard2Info->bFreeSpace) {
                        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                            if (!pLoadSaveCard1Info->entriesFound && !pLoadSaveCard1Info->bFreeSpace) {
                                bGoBack = true;
                            } else {
                                bGoOtherCard = true;

                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_1;
                            }
                        } else {
                            bGoBack = true;
                        }
                    }
                }
                break;
            case LOADSAVE_MODE_GAME_VERSUS_LOAD:
            case LOADSAVE_MODE_GAME_LOAD:
                if (pLoadSaveVar->cardSelected == CARD_1) {
                    if (!pLoadSaveCard1Info->entriesFound) {
                        if (pLoadSaveVar->card2Status != CARD_NOT_PRESENT && pLoadSaveVar->card2Status != CARD_LIBRARY_BUG) {
                            if (!pLoadSaveCard2Info->entriesFound) {
                                bGoBack = true;
                            } else {
                                bGoOtherCard = true;

                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_2;
                            }
                        } else {
                            bGoBack = true;
                        }
                    }
                } else {
                    if (!pLoadSaveCard2Info->entriesFound) {
                        if (pLoadSaveVar->card1Status != CARD_NOT_PRESENT && pLoadSaveVar->card1Status != CARD_LIBRARY_BUG) {
                            if (!pLoadSaveCard1Info->entriesFound) {
                                bGoBack = true;
                            } else {
                                bGoOtherCard = true;

                                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
                                pLoadSaveVar->cardSelected = CARD_1;
                            }
                        } else {
                            bGoBack = true;
                        }
                    }
                }
                break;
            }

            if (bGoBack) {
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_BACK;
                break;
            }
            if (bGoOtherCard) {
                break;
            }

            CardWaitASyncFuncTerm();

            pLoadSaveVar->checkingCards = false;
            pLoadSaveVar->card1Checked = false;
            pLoadSaveVar->card2Checked = false;

            if (pLoadSaveVar->cardSelected == CARD_1) {
                pLoadSaveVar->cardStatus = pLoadSaveVar->card1Status;
                pLoadSaveVar->cardPrevStatus = pLoadSaveVar->card1Status;
            } else {
                pLoadSaveVar->cardStatus = pLoadSaveVar->card2Status;
                pLoadSaveVar->cardPrevStatus = pLoadSaveVar->card2Status;
            }

            switch (pLoadSaveVar->loadSaveMode) {
            case LOADSAVE_MODE_CONFIG_SAVE:
                if ((pLoadSaveVar->cardSelected == CARD_1 && pLoadSaveVar->card1Status == CARD_UNFORMATTED)
                        || (pLoadSaveVar->cardSelected == CARD_2 && pLoadSaveVar->card2Status == CARD_UNFORMATTED)) {
                    pLoadSaveVar->status = STATE_CONFIRMING_FORMAT;
                    pLoadSaveInfo->screen = LOADSAVE_FORMAT_Q;
                } else if (pLoadSaveInfo->selectionId == -1) {
                    pLoadSaveVar->status = STATE_CONFIG_SAVE_Q;
                    pLoadSaveInfo->screen = LOADSAVE_CONFIG_SAVE_Q;

                    pLoadSaveVar->overwriteExistingConfig = false;
                } else {
                    pLoadSaveVar->status = STATE_CONFIG_OVERWRITE_Q;
                    pLoadSaveInfo->screen = LOADSAVE_CONFIG_OVERWRITE_Q;
                }
                break;
            case LOADSAVE_MODE_GAME_VERSUS_LOAD:
                if (!((pLoadSaveVar->cardSelected == CARD_1 && pLoadSaveVar->card1Status == CARD_UNFORMATTED)
                        || (pLoadSaveVar->cardSelected == CARD_2 && pLoadSaveVar->card2Status == CARD_UNFORMATTED))) {
                    if (LoadSaveGetSaveNameForSelectionId(pLoadSaveVar->cardSelected, pLoadSaveInfo->selectionId)) {
                        char fileName[64];

                        LoadSaveAllocateSaveGameBuffer();

                        strcpy(fileName, "/");
                        strcat(fileName, gXG3GameLoadId);
                        strcat(fileName, "/");
                        strcat(fileName, gXG3GameLoadId);

                        if (CardReadData(pLoadSaveVar->cardSelected, fileName, 8192, pLoadSaveVar->pSaveGameBuffer)) {
                            if (LoadSaveValidateGameSaveChecksum() == true) {
                                LoadSaveCopyLoadedDataToViewBuffer();

                                pLoadSaveVar->status = STATE_GAME_LOAD_Q;
                                pLoadSaveInfo->screen = LOADSAVE_LOAD_CONFIRM_Q;
                            } else {
                                LoadSaveFreeSaveGameBuffer();

                                pLoadSaveVar->status = STATE_LOAD_FAILED;
                                pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                            }
                        } else {
                            LoadSaveFreeSaveGameBuffer();

                            pLoadSaveVar->status = STATE_LOAD_FAILED;
                            pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                        }
                    } else {
                        pLoadSaveVar->status = STATE_LOAD_FAILED;
                        pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                    }
                }
                break;
            case LOADSAVE_MODE_GAME_SAVE:
                if ((pLoadSaveVar->cardSelected == CARD_1 && pLoadSaveVar->card1Status == CARD_UNFORMATTED)
                        || (pLoadSaveVar->cardSelected == CARD_2 && pLoadSaveVar->card2Status == CARD_UNFORMATTED)) {
                    pLoadSaveVar->status = STATE_CONFIRMING_FORMAT;
                    pLoadSaveInfo->screen = LOADSAVE_FORMAT_Q;
                } else if (pLoadSaveInfo->selectionId == -1) {
                    pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_2;
                    pLoadSaveInfo->screen = LOADSAVE_NAME_INPUT;

                    pLoadSaveVar->overwriteExistingSave = false;

                    strcpy(gFrontEndVar.memCardInfo.filename, "");
                } else {
                    LoadSaveGetGameIdForOverwrite(pLoadSaveVar->cardSelected, pLoadSaveInfo->selectionId);

                    pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_2_OVERWRITE_Q;
                    pLoadSaveInfo->screen = LOADSAVE_GAME_OVERWRITE_Q;

                    pLoadSaveVar->overwriteExistingSave = true;
                }
                break;
            case LOADSAVE_MODE_GAME_LOAD:
                if (!((pLoadSaveVar->cardSelected == CARD_1 && pLoadSaveVar->card1Status == CARD_UNFORMATTED)
                        || (pLoadSaveVar->cardSelected == CARD_2 && pLoadSaveVar->card2Status == CARD_UNFORMATTED))) {
                    if (LoadSaveGetSaveNameForSelectionId(pLoadSaveVar->cardSelected, pLoadSaveInfo->selectionId)) {
                        char fileName[64];

                        LoadSaveAllocateSaveGameBuffer();

                        strcpy(fileName, "/");
                        strcat(fileName, gXG3GameLoadId);
                        strcat(fileName, "/");
                        strcat(fileName, gXG3GameLoadId);

                        if (CardReadData(pLoadSaveVar->cardSelected, fileName, 8192, pLoadSaveVar->pSaveGameBuffer)) {
                            if (LoadSaveValidateGameSaveChecksum() == true) {
                                LoadSaveCopyLoadedDataToViewBuffer();

                                pLoadSaveVar->status = STATE_GAME_LOAD_Q;
                                pLoadSaveInfo->screen = LOADSAVE_LOAD_CONFIRM_Q;
                            } else {
                                LoadSaveFreeSaveGameBuffer();

                                pLoadSaveVar->status = STATE_LOAD_FAILED;
                                pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                            }
                        } else {
                            LoadSaveFreeSaveGameBuffer();

                            pLoadSaveVar->status = STATE_LOAD_FAILED;
                            pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                        }
                    } else {
                        pLoadSaveVar->status = STATE_LOAD_FAILED;
                        pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
                    }
                }
                break;
            }
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            if (pLoadSaveVar->cardSelected != CARD_NONE) {
                pLoadSaveCardInfo = &pLoadSaveVar->loadSaveInfo.cardInfo[pLoadSaveVar->cardSelected];

                if (!pLoadSaveCardInfo->entriesFound) {
                    if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_GAME_LOAD || pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_GAME_VERSUS_LOAD) {
                        break;
                    }

                    if (!pLoadSaveCardInfo->bFreeSpace) {
                        if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE || pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_GAME_SAVE) {
                            break;
                        }
                    }
                }

                pLoadSaveInfo->screen = LOADSAVE_SCREEN_BACK;
            }
        }
        break;
    }
    case STATE_CONFIRMING_FORMAT:
        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY && pLoadSaveVar->cardStatus != CARD_UNFORMATTED) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_DO_FORMATTING;
                pLoadSaveInfo->screen = LOADSAVE_FORMATTING;
            } else {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    case STATE_DO_FORMATTING:
        CardWaitASyncFuncTerm();

        if (CardFormatASync(pLoadSaveVar->cardSelected)) {
            pLoadSaveVar->status = STATE_AWAIT_FORMATTING_END;
        } else {
            pLoadSaveVar->status = STATE_FORMAT_FAILED;
            pLoadSaveInfo->screen = LOADSAVE_FORMAT_FAILED;
        }
        break;
    case STATE_AWAIT_FORMATTING_END: {
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (result == true) {
                pLoadSaveVar->cardStatus = CardGetStatus(pLoadSaveVar->cardSelected);

                if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                    pLoadSaveVar->overwriteExistingConfig = false;

                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING;
                    pLoadSaveInfo->screen = LOADSAVE_SAVING;
                } else {
                    pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_1;
                    pLoadSaveInfo->screen = LOADSAVE_NAME_INPUT;

                    strcpy(gFrontEndVar.memCardInfo.filename, "");
                }
            } else {
                pLoadSaveVar->status = STATE_FORMAT_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_FORMAT_FAILED;
            }
        }
        break;
    }
    case STATE_FORMAT_FAILED:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_CHECKING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
        }
        break;
    case STATE_GAME_SAVE_TYPE_1: {
        char defaultSaveName[40];

        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY && pLoadSaveVar->cardPrevStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        pLoadSaveVar->cardPrevStatus = pLoadSaveVar->cardStatus;

        if ((pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) && pLoadSaveInfo->yesNo == YES) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (pGameVar->gameType == GAME_TYPE_STD) {
                strcpy(gXG3GameSaveId, gXG3GameSingleId);
            } else {
                strcpy(gXG3GameSaveId, gXG3GameVersusId);
            }
            strcpy(gXG3GameSaveName, gXG3GameSavedName);

            if (LoadSaveCheckForBlankSaveName(gFrontEndVar.memCardInfo.filename) == true) {
                LoadSaveGenerateDefaultGameSaveName(pLoadSaveVar->cardSelected, defaultSaveName, pGameVar->gameType);
                strcat(gXG3GameSaveId, defaultSaveName);
                strcat(gXG3GameSaveName, defaultSaveName);
            } else {
                strcat(gXG3GameSaveId, gFrontEndVar.memCardInfo.filename);
                strcat(gXG3GameSaveName, gFrontEndVar.memCardInfo.filename);
            }

            LoadSaveRemoveTrailingSpacesFromName(gXG3GameSaveId, gXG3GameSaveId);
            LoadSaveRemoveTrailingSpacesFromName(gXG3GameSaveName, gXG3GameSaveName);

            pLoadSaveVar->status = STATE_DO_GAME_SAVING;
            pLoadSaveInfo->screen = LOADSAVE_SAVING;

            pLoadSaveVar->overwriteExistingSave = false;
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    }
    case STATE_GAME_SAVE_TYPE_2: {
        char defaultSaveName[40];

        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY && pLoadSaveVar->cardPrevStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        pLoadSaveVar->cardPrevStatus = pLoadSaveVar->cardStatus;

        if ((pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) && pLoadSaveInfo->yesNo == YES) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (LoadSaveCheckForUniqueGameSaveName(pLoadSaveVar->cardSelected, gFrontEndVar.memCardInfo.filename,
                    pLoadSaveVar->overwriteExistingSave, pGameVar->gameType)) {
                if (pGameVar->gameType == GAME_TYPE_STD) {
                    strcpy(gXG3GameSaveId, gXG3GameSingleId);
                } else {
                    strcpy(gXG3GameSaveId, gXG3GameVersusId);
                }
                strcpy(gXG3GameSaveName, gXG3GameSavedName);

                if (LoadSaveCheckForBlankSaveName(gFrontEndVar.memCardInfo.filename) == true) {
                    LoadSaveGenerateDefaultGameSaveName(pLoadSaveVar->cardSelected, defaultSaveName, pGameVar->gameType);
                    strcat(gXG3GameSaveId, defaultSaveName);
                    strcat(gXG3GameSaveName, defaultSaveName);
                } else {
                    strcat(gXG3GameSaveId, gFrontEndVar.memCardInfo.filename);
                    strcat(gXG3GameSaveName, gFrontEndVar.memCardInfo.filename);
                }

                LoadSaveRemoveTrailingSpacesFromName(gXG3GameSaveId, gXG3GameSaveId);
                LoadSaveRemoveTrailingSpacesFromName(gXG3GameSaveName, gXG3GameSaveName);

                pLoadSaveVar->status = STATE_DO_GAME_SAVING;
                pLoadSaveInfo->screen = LOADSAVE_SAVING;
            } else {
                pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_2_DUPLICATE_NAME;
                pLoadSaveInfo->screen = LOADSAVE_DUPLICATE_NAME;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    }
    case STATE_GAME_SAVE_TYPE_2_OVERWRITE_Q: {
        char *pOverwriteName;

        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_2;
                pLoadSaveInfo->screen = LOADSAVE_NAME_INPUT;

                pLoadSaveVar->overwriteExistingSave = true;

                pOverwriteName = gXG3GameSaveIdToDelete;
                pOverwriteName += strlen(gXG3GameId);

                strcpy(gFrontEndVar.memCardInfo.filename, pOverwriteName);
            } else {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    }
    case STATE_GAME_SAVE_TYPE_2_DUPLICATE_NAME:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_GAME_SAVE_TYPE_2;
            pLoadSaveInfo->screen = LOADSAVE_NAME_INPUT;
        }
        break;
    case STATE_DO_GAME_SAVING:
        CardWaitASyncFuncTerm();

        LoadSaveAllocateSaveGameBuffer();

        LoadSaveCopyGameDataToGameSaveBuffer();

        if (pLoadSaveVar->overwriteExistingSave) {
            if (strcmp(gXG3GameSaveIdToDelete, gXG3GameSaveId) != 0) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_A;
                pLoadSaveVar->subState = SUBSTATE_FILE_RENAME;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_B;
            }
        } else {
            if (!CardChangeDirectoryASync(pLoadSaveVar->cardSelected, gXG3GameSaveId, NULL)) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_A;
            }
        }
        break;
    case STATE_DO_GAME_SAVING_PATH3_A: {
        bool result;

        if (LoadSaveFileRename(pLoadSaveVar->cardSelected, gXG3GameSaveIdToDelete, gXG3GameSaveId, &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_B;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_B:
        if (!CardChangeDirectoryASync(pLoadSaveVar->cardSelected, gXG3GameSaveId, NULL)) {
            pLoadSaveVar->status = STATE_SAVE_FAILED;
            pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
        } else {
            pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_C;
        }
        break;
    case STATE_DO_GAME_SAVING_PATH3_C: {
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_D;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_D: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gXG3GameSaveIdToDelete, &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_E;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_E: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, "icon.sys", &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_F;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_F: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[0], &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_G;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_G: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[1], &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH3_H;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH3_H: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[2], &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                CardCreateIconHeader(&pCardVar->icon, gBgColorIcon2, gLightDirIcon2, gLightColIcon2, &gAmbientIcon2, gXG3GameSaveName,
                        gIcon2Names, gBgTransIcon2, 30);

                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_D;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_A: {
        char directoryName[64];
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                strcpy(directoryName, "/");
                strcat(directoryName, gXG3GameSaveId);

                if (!CardCreateDirectoryASync(pLoadSaveVar->cardSelected, directoryName)) {
                    pLoadSaveVar->status = STATE_SAVE_FAILED;
                    pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_B;
                }
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_A;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_B: {
        char directoryName[64];
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                strcpy(directoryName, "/");
                strcat(directoryName, gXG3GameSaveId);

                if (!CardChangeDirectoryASync(pLoadSaveVar->cardSelected, directoryName, NULL)) {
                    pLoadSaveVar->status = STATE_SAVE_FAILED;
                    pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_C;
                }
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_C: {
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                CardCreateIconHeader(&pCardVar->icon, gBgColorIcon2, gLightDirIcon2, gLightColIcon2, &gAmbientIcon2, gXG3GameSaveName,
                        gIcon2Names, gBgTransIcon2, 30);

                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_D;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_D: {
        bool result;

        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, "icon.sys", sizeof(sceMcIconSys), (u8 *) &pCardVar->icon, &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_E;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_E: {
        sGameDataClass *pGameDataVar = &gGameDataVar;
        bool result;
        u8 iconNdx;

        iconNdx = pGameDataVar->players[0].team;
        if (pGameVar->gameType == GAME_TYPE_COOP) {
            iconNdx += 6;
        }
        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gIcon2Names[0], gIcon2Sizes[0], gFrontEndVar.pCurrFrontEnd->pMemCardIcons[iconNdx],
                &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_F;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_F: {
        sGameDataClass *pGameDataVar = &gGameDataVar;
        bool result;
        u8 iconNdx;

        iconNdx = pGameDataVar->players[0].team + 19;
        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gIcon2Names[1], gIcon2Sizes[1], gFrontEndVar.pCurrFrontEnd->pMemCardIcons[iconNdx],
                &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_G;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH1_G: {
        sGameDataClass *pGameDataVar = &gGameDataVar;
        bool result;
        u8 iconNdx;

        iconNdx = pGameDataVar->players[0].team + 13;
        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gIcon2Names[2], gIcon2Sizes[2], gFrontEndVar.pCurrFrontEnd->pMemCardIcons[iconNdx],
                &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_FINAL;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_A: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, "icon.sys", &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_B;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_C;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_B: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, "icon.sys", &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_C;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_C: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gIcon2Names[0], &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_D;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_E;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_D: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[0], &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_E;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_E: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gIcon2Names[1], &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_F;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_G;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_F: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[1], &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_G;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_G: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gIcon2Names[2], &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_H;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_I;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_H: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon2Names[2], &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_I;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_I: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gXG3GameSaveId, &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_J;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_K;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_J: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gXG3GameSaveId, &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH2_K;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_GAME_SAVING_PATH2_K:
        CardCreateIconHeader(&pCardVar->icon, gBgColorIcon2, gLightDirIcon2, gLightColIcon2, &gAmbientIcon2, gXG3GameSaveName, gIcon2Names,
                gBgTransIcon2, 30);

        pLoadSaveVar->status = STATE_DO_GAME_SAVING_PATH1_D;
        pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
        break;
    case STATE_DO_GAME_SAVING_FINAL: {
        bool result;

        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gXG3GameSaveId, 8192, pLoadSaveVar->pSaveGameBuffer, &result)) {
            LoadSaveFreeSaveGameBuffer();

            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_SAVE_SUCCESSFUL;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_SUCCESSFUL;
            }
        }
        break;
    }
    case STATE_SAVE_SUCCESSFUL:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (pLoadSaveVar->pSaveGameBuffer) {
                LoadSaveFreeSaveGameBuffer();
            }

            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE) {
                pLoadSaveInfo->screen = LOADSAVE_CONFIG_SAVE_COMPLETED;
            } else {
                pLoadSaveInfo->screen = LOADSAVE_GAME_SAVE_COMPLETED;
            }
        }
        break;
    case STATE_SAVE_FAILED:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (pLoadSaveVar->pSaveGameBuffer) {
                LoadSaveFreeSaveGameBuffer();
            }

            pLoadSaveVar->status = STATE_PRE_CHECKING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
        }
        break;
    case STATE_LOAD_FAILED:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (pLoadSaveVar->pSaveGameBuffer) {
                LoadSaveFreeSaveGameBuffer();
            }

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    case STATE_LOAD_SUCCESSFUL:
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            if (pLoadSaveVar->pSaveGameBuffer) {
                LoadSaveFreeSaveGameBuffer();
            }

            if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_LOAD) {
                pLoadSaveInfo->screen = LOADSAVE_CONFIG_LOAD_COMPLETED;
            } else {
                pLoadSaveInfo->screen = LOADSAVE_GAME_LOAD_COMPLETED;
            }
        }
        break;
    case STATE_GAME_LOAD_Q: {
        sGameClass *pGameVar = &gGameVar;

        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY) {
            LoadSaveFreeSaveGameBuffer();

            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                SfxPlay(0, 0, 15, 15, 256, 0, 0);

                if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_GAME_VERSUS_LOAD) {
                    if (pLoadSaveInfo->playerNum == 0) {
                        LoadSaveCopyGameSaveBufferToGameData();
                    } else {
                        LoadSaveCopyGameSaveBufferToPlayer2Data();
                    }

                    pGameVar->gameType = GAME_TYPE_VERSUS;
                } else {
                    LoadSaveCopyGameSaveBufferToGameData();
                }

                LoadSaveFreeSaveGameBuffer();

                pLoadSaveVar->status = STATE_LOAD_SUCCESSFUL;
                pLoadSaveInfo->screen = LOADSAVE_LOAD_SUCCESSFUL;
            } else {
                SfxPlay(0, 0, 15, 15, 256, 0, 0);

                LoadSaveFreeSaveGameBuffer();

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            LoadSaveFreeSaveGameBuffer();

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    }
    case STATE_CONFIG_LOAD_Q:
        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                SfxPlay(0, 0, 15, 15, 256, 0, 0);

                pLoadSaveVar->status = STATE_CONFIG_LOADING;
            } else {
                SfxPlay(0, 0, 15, 15, 256, 0, 0);

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    case STATE_CONFIG_LOADING: {
        char fileName[64];

        strcpy(fileName, "/");
        strcat(fileName, gXG3GameConfigId);
        strcat(fileName, "/");
        strcat(fileName, gXG3GameConfigId);

        LoadSaveAllocateSaveGameBuffer();

        CardWaitASyncFuncTerm();

        if (CardReadData(pLoadSaveVar->cardSelected, fileName, 8192, pLoadSaveVar->pSaveGameBuffer)) {
            if (LoadSaveValidateGameSaveChecksum() == true) {
                LoadSaveExtractConfigFromGameSaveBuffer(true);

                pLoadSaveVar->status = STATE_LOAD_SUCCESSFUL;
                pLoadSaveInfo->screen = LOADSAVE_LOAD_SUCCESSFUL;
            } else {
                pLoadSaveVar->status = STATE_LOAD_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
            }
        } else {
            pLoadSaveVar->status = STATE_LOAD_FAILED;
            pLoadSaveInfo->screen = LOADSAVE_LOAD_FAILED;
        }

        LoadSaveFreeSaveGameBuffer();
        break;
    }
    case STATE_CONFIG_SAVE_Q:
        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING;
                pLoadSaveInfo->screen = LOADSAVE_SAVING;

                pLoadSaveVar->overwriteExistingConfig = false;
            } else {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    case STATE_CONFIG_OVERWRITE_Q:
        LoadSaveCheckCardStatus(pLoadSaveVar->cardSelected, &pLoadSaveVar->cardStatus, frameCnt);

        if (pLoadSaveVar->cardStatus != CARD_OKAY) {
            pLoadSaveVar->status = STATE_INITIALISING;
            pLoadSaveInfo->screen = LOADSAVE_CHECKING_CARDS;
            break;
        }

        if (pLoadSaveInfo->input & LOADSAVE_INPUT_ACCEPT) {
            if (pLoadSaveInfo->yesNo == YES) {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING;
                pLoadSaveInfo->screen = LOADSAVE_SAVING;

                pLoadSaveVar->overwriteExistingConfig = true;
            } else {
                FEPlaySfx(1);

                pLoadSaveVar->status = STATE_PRE_WAITING;
                pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
            }
        }
        if (pLoadSaveInfo->input & LOADSAVE_INPUT_BACK) {
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;
            pLoadSaveInfo->screen = LOADSAVE_SCREEN_DIRECTORY;
        }
        break;
    case STATE_CONFIG_SAVING:
        pLoadSaveVar->waitCount--;
        if (pLoadSaveVar->waitCount == 0) {
            pLoadSaveVar->status = STATE_DO_CONFIG_SAVING;
        }
        break;
    case STATE_DO_CONFIG_SAVING:
        CardWaitASyncFuncTerm();

        LoadSaveAllocateSaveGameBuffer();

        LoadSaveCopyGameDataToGameSaveBuffer();

        if (!CardChangeDirectoryASync(pLoadSaveVar->cardSelected, gXG3GameConfigId, NULL)) {
            pLoadSaveVar->status = STATE_SAVE_FAILED;
            break;
        }

        if (pLoadSaveVar->overwriteExistingConfig == true) {
            pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH1_A;
        } else {
            pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_A;
        }
        break;
    case STATE_DO_CONFIG_SAVING_PATH1_A: {
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH1_B;
                pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH1_B: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gXG3GameConfigId, &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH1_C;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH1_C: {
        bool result;

        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gXG3GameConfigId, 8192, pLoadSaveVar->pSaveGameBuffer, &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_SAVE_SUCCESSFUL;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_SUCCESSFUL;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
                pLoadSaveInfo->screen = LOADSAVE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH2_A: {
        char directoryName[64];
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                strcpy(directoryName, "/");
                strcat(directoryName, gXG3GameConfigId);

                if (!CardCreateDirectoryASync(pLoadSaveVar->cardSelected, directoryName)) {
                    pLoadSaveVar->status = STATE_SAVE_FAILED;
                } else {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_B;
                }
            } else {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_A;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH2_B: {
        char directoryName[64];
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            } else {
                strcpy(directoryName, "/");
                strcat(directoryName, gXG3GameConfigId);

                if (!CardChangeDirectoryASync(pLoadSaveVar->cardSelected, directoryName, NULL)) {
                    pLoadSaveVar->status = STATE_SAVE_FAILED;
                } else {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_C;
                }
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH2_C: {
        bool result;

        if (CardWaitASyncFuncResult(&result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            } else {
                CardCreateIconHeader(&pCardVar->icon, gBgColorIcon1, gLightDirIcon1, gLightColIcon1, &gAmbientIcon1, gXG3GameConfigSavedName,
                        gIcon1Names, gBgTransIcon1, 18);

                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_D;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH2_D: {
        bool result;

        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, "icon.sys", sizeof(sceMcIconSys), (u8 *) &pCardVar->icon, &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_E;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH2_E: {
        bool result;

        if (LoadSaveWriteFile(pLoadSaveVar->cardSelected, gIcon1Names[0], gIcon1Sizes[0], gFrontEndVar.pCurrFrontEnd->pMemCardIcons[12],
                &result)) {
            if (!result) {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            } else {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH1_C;
                pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_A: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, "icon.sys", &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_B;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_C;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_B: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, "icon.sys", &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_C;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_C: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gIcon1Names[0], &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_D;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_I;
                    pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_D: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gIcon1Names[0], &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_I;
                pLoadSaveVar->subState = SUBSTATE_FILE_EXISTS;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_I: {
        bool result;
        bool exists;

        if (LoadSaveFileExists(pLoadSaveVar->cardSelected, gXG3GameConfigId, &result, &exists)) {
            if (result == true) {
                if (exists == true) {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_J;
                    pLoadSaveVar->subState = SUBSTATE_FILE_ERASE;
                } else {
                    pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_K;
                }
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_J: {
        bool result;

        if (LoadSaveFileErase(pLoadSaveVar->cardSelected, gXG3GameConfigId, &result)) {
            if (result == true) {
                pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH3_K;
            } else {
                pLoadSaveVar->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }
    case STATE_DO_CONFIG_SAVING_PATH3_K:
        CardCreateIconHeader(&pCardVar->icon, gBgColorIcon1, gLightDirIcon1, gLightColIcon1, &gAmbientIcon1, gXG3GameConfigSavedName,
                gIcon1Names, gBgTransIcon1, 18);

        pLoadSaveVar->status = STATE_DO_CONFIG_SAVING_PATH2_D;
        pLoadSaveVar->subState = SUBSTATE_FILE_OPEN;
        break;
    case STATE_SHOW_ERROR:
        if (pLoadSaveVar->waitCount != 0) {
            pLoadSaveVar->waitCount--;
        } else if (InputHit(INPUT_PAD_1, INPUT_KEY_CROSS) || InputHit(INPUT_PAD_1, INPUT_KEY_CROSS)) {
            // BUG: the first pad was asked twice, the second never
            SfxPlay(0, 0, 15, 15, 256, 0, 0);

            pLoadSaveVar->status = STATE_PRE_WAITING;

            InputResetHit(INPUT_PAD_1, INPUT_KEY_CROSS);
            InputResetHit(INPUT_PAD_2, INPUT_KEY_CROSS);
        }
        break;
    }

    pLoadSaveInfo->cardSelected = pLoadSaveVar->cardSelected;

    pLoadSaveInfo->cardInfo[0].cardStatus = pLoadSaveVar->card1Status;
    pLoadSaveInfo->cardInfo[1].cardStatus = pLoadSaveVar->card2Status;

    pLoadSaveInfo->cardInfo[0].bDirectoryRead = !pCardVar->cardDirectory[0].bRefreshNeeded;
    pLoadSaveInfo->cardInfo[1].bDirectoryRead = !pCardVar->cardDirectory[1].bRefreshNeeded;

    return 0;
}

/*
================
LoadSaveGetFileListForMode

Lists the files of a card that suit what is to be done (settings, a game, a game for a second player), leaves out those that can't be opened, and
tells if there is room for a new one
================
*/
static void LoadSaveGetFileListForMode(eCard card)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;    // our name
    sCardClass *pCardVar = &gCardVar;
    sLoadSaveCardInfo *pLoadSaveCardInfo;
    char *userFileName;
    char fileName[64];
    s32 i;
    s32 entriesCount;

    pLoadSaveCardInfo = &pLoadSaveVar->loadSaveInfo.cardInfo[card];

    pLoadSaveCardInfo->bFreeSpace = false;
    entriesCount = 0;

    switch (pLoadSaveVar->loadSaveMode) {
    case LOADSAVE_MODE_CONFIG_SAVE:
        for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
            if (strncmp(gXG3GameConfigId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameConfigId)) == 0) {
                strcpy(fileName, "/");
                strcat(fileName, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);
                strcat(fileName, "/");
                strcat(fileName, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName);

                if (!CardFileExists(card, fileName)) {
                    pCardVar->cardDirectory[card].dirTable[i].EntryName[0] = '\0';
                    continue;
                }

                strcpy(pLoadSaveCardInfo->entryNames[entriesCount], "Config");

                entriesCount++;
            }
        }

        pLoadSaveCardInfo->entriesFound = entriesCount;

        if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_CONFIG_SAVE && entriesCount == 0) {
            if (pCardVar->cardDirectory[card].freeClusters >= 82) {
                pLoadSaveCardInfo->bFreeSpace = true;
            }
        }
        break;
    case LOADSAVE_MODE_GAME_VERSUS_LOAD:
        for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
            if (strncmp(gXG3GameSingleId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameSingleId)) == 0) {
                userFileName = (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName;

                strcpy(fileName, "/");
                strcat(fileName, userFileName);
                strcat(fileName, "/");
                strcat(fileName, userFileName);

                userFileName += strlen(gXG3GameSingleId);

                strcpy(pLoadSaveCardInfo->entryNames[entriesCount], userFileName);

                entriesCount++;
            }
        }

        pLoadSaveCardInfo->entriesFound = entriesCount;
        break;
    case LOADSAVE_MODE_GAME_SAVE:
    case LOADSAVE_MODE_GAME_LOAD:
        for (i = 0; i < pCardVar->cardDirectory[card].entriesFound; i++) {
            if (strncmp(gXG3GameId, (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName, strlen(gXG3GameId) - 1) == 0) {
                userFileName = (char *) pCardVar->cardDirectory[card].dirTable[i].EntryName;

                strcpy(fileName, "/");
                strcat(fileName, userFileName);
                strcat(fileName, "/");
                strcat(fileName, userFileName);

                if (!CardFileExists(card, fileName)) {
                    pCardVar->cardDirectory[card].dirTable[i].EntryName[0] = '\0';
                    continue;
                }

                if (strncmp(gXG3GameVersusId, userFileName, strlen(gXG3GameVersusId)) == 0) {
                    pLoadSaveCardInfo->multi[entriesCount] = true;
                } else {
                    pLoadSaveCardInfo->multi[entriesCount] = false;
                }

                userFileName += strlen(gXG3GameId);

                strcpy(pLoadSaveCardInfo->entryNames[entriesCount], userFileName);

                entriesCount++;
            }
        }

        pLoadSaveCardInfo->entriesFound = entriesCount;

        if (pLoadSaveVar->loadSaveMode == LOADSAVE_MODE_GAME_SAVE) {
            if (pCardVar->cardDirectory[card].freeClusters >= 202) {
                pLoadSaveCardInfo->bFreeSpace = true;
            }
        }
        break;
    }
}

/*
================
LoadSaveWriteFile

Opens, writes and closes a file on a card, a step in each call. Returns true at the end, with the success in *result
================
*/
static bool LoadSaveWriteFile(eCard card, char *fileName, u32 numBytes, u8 *pData, bool *result)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    sCardClass *pCardVar = &gCardVar;
    bool retVal;

    retVal = false;

    switch (pLoadSaveVar->subState) {
    case SUBSTATE_FILE_OPEN:
        if (!CardOpenFileASync(card, fileName, SCE_CREAT | SCE_RDWR)) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_OPEN;
            retVal = false;
        }
        break;
    case SUBSTATE_WAIT_FILE_OPEN:
        if (!CardWaitASyncOpenResult(result)) {
            retVal = false;
        } else {
            if (*result == true) {
                pLoadSaveVar->subState = SUBSTATE_FILE_WRITE;
                retVal = false;
            } else {
                retVal = true;
            }
        }
        break;
    case SUBSTATE_FILE_WRITE:
        if (!CardWriteDataASync(card, fileName, numBytes, pData)) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_WRITE;
            retVal = false;
        }
        break;
    case SUBSTATE_WAIT_FILE_WRITE:
        if (!CardWaitASyncWriteResult(result)) {
            retVal = false;
        } else {
            if (*result == true && pCardVar->bytesWritten == numBytes) {
                pLoadSaveVar->subState = SUBSTATE_FILE_CLOSE;
                retVal = false;
            } else {
                *result = false;
                retVal = true;
            }
        }
        break;
    case SUBSTATE_FILE_CLOSE:
        if (!CardCloseFileASync()) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_CLOSE;
            retVal = false;
        }
        break;
    case SUBSTATE_WAIT_FILE_CLOSE:
        if (!CardWaitASyncFuncResult(result)) {
            retVal = false;
        } else {
            pLoadSaveVar->subState = SUBSTATE_INVALID;
            retVal = true;
        }
        break;
    case SUBSTATE_INVALID:
    default:
        break;
    }

    return retVal;
}

/*
================
LoadSaveFileExists

Tells in *exists if a file is on a card, by opening and closing it, a step in each call. Returns true at the end, with the success in *result
================
*/
static bool LoadSaveFileExists(eCard card, char *fileName, bool *result, bool *exists)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    bool retVal;

    retVal = false;

    switch (pLoadSaveVar->subState) {
    case SUBSTATE_FILE_EXISTS:
        if (!CardFileExistsASync(card, fileName)) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_EXISTS;
            retVal = false;
        }
        break;
    case SUBSTATE_WAIT_FILE_EXISTS:
        if (!CardWaitASyncExistResult(result)) {
            retVal = false;
        } else {
            if (*result == true) {
                pLoadSaveVar->subState = SUBSTATE_FILE_CLOSE;
                retVal = false;
            } else {
                retVal = true;
                *result = true;
                *exists = false;
            }
        }
        break;
    case SUBSTATE_FILE_CLOSE:
        if (!CardCloseFileASync()) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_CLOSE;
            retVal = false;
        }
        break;
    case SUBSTATE_WAIT_FILE_CLOSE:
        if (!CardWaitASyncFuncResult(result)) {
            retVal = false;
        } else {
            pLoadSaveVar->subState = SUBSTATE_INVALID;
            *exists = true;
            retVal = true;
        }
        break;
    case SUBSTATE_INVALID:
    default:
        break;
    }

    return retVal;
}

/*
================
LoadSaveFileErase

Deletes a file of a card, a step in each call. Returns true at the end, with the success in *result
================
*/
static bool LoadSaveFileErase(eCard card, char *fileName, bool *result)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    bool retVal;

    retVal = false;

    switch (pLoadSaveVar->subState) {
    case SUBSTATE_FILE_ERASE:
        if (!CardFileEraseASync(card, fileName)) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_ERASE;
        }
        break;
    case SUBSTATE_WAIT_FILE_ERASE:
        if (CardWaitASyncFuncResult(result)) {
            pLoadSaveVar->subState = SUBSTATE_INVALID;
            retVal = true;
        }
        break;
    case SUBSTATE_INVALID:
    default:
        break;
    }

    return retVal;
}

/*
================
LoadSaveFileRename

Renames a file of a card, a step in each call. Returns true at the end, with the success in *result
================
*/
static bool LoadSaveFileRename(eCard card, char *old, char *new, bool *result)
{
    sLoadSaveClass *pLoadSaveVar = &gLoadSaveVar;
    bool retVal;

    retVal = false;

    switch (pLoadSaveVar->subState) {
    case SUBSTATE_FILE_RENAME:
        if (!CardFileRenameASync(card, old, new)) {
            *result = false;
            retVal = true;
        } else {
            pLoadSaveVar->subState = SUBSTATE_WAIT_FILE_RENAME;
        }
        break;
    case SUBSTATE_WAIT_FILE_RENAME:
        if (CardWaitASyncFuncResult(result)) {
            pLoadSaveVar->subState = SUBSTATE_INVALID;
            retVal = true;
        }
        break;
    case SUBSTATE_INVALID:
    default:
        break;
    }

    return retVal;
}
