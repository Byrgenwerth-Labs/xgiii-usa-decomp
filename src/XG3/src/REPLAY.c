// REPLAY.c -- records what the players press, and plays it back

#include "common.h"

sReplayClass gReplayVar;

/*
================
ReplayInit

Gets the memory for 60000 steps of each player
================
*/
bool ReplayInit(u32 numPlayers)
{
    sReplayClass *pReplayVar = &gReplayVar;

    if (numPlayers) {
        if (!MemBlockAllocLo((memHandle *) &pReplayVar->pReplay, numPlayers * (60000 * sizeof(sReplayData)))) {
            return false;
        }
    }

    pReplayVar->mode = REPLAY_NONE;

    ReplayReset();

    return true;
}

/*
================
ReplayTerm

Frees the memory
================
*/
void ReplayTerm(void)
{
    sReplayClass *pReplayVar = &gReplayVar;

    if (pReplayVar->pReplay) {
        MemBlockFree((memHandle *) &pReplayVar->pReplay);
    }
}

/*
================
ReplaySetMode

Lets the game record with mode 1, or play back with mode 2
================
*/
void ReplaySetMode(eReplay mode)
{
    sReplayClass *pReplayVar = &gReplayVar;

    pReplayVar->mode = mode;
}

/*
================
ReplayReset

Goes back to the start
================
*/
void ReplayReset(void)
{
    sReplayClass *pReplayVar = &gReplayVar;

    pReplayVar->pos = 0;
}

/*
================
ReplayDataPut

Records a step, as long as there is room for it
================
*/
void ReplayDataPut(sReplayData *pData)
{
    sReplayClass *pReplayVar = &gReplayVar;

    if (pReplayVar->pos < 60000) {
        pReplayVar->pReplay[pReplayVar->pos] = *pData;
        pReplayVar->pos++;
    }
}

/*
================
ReplayDataGet

The next step
================
*/
sReplayData *ReplayDataGet(void)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sReplayData *pData;

    pData = &pReplayVar->pReplay[pReplayVar->pos];
    pReplayVar->pos++;

    return pData;
}

/*
================
ReplayLoadFromDisk

Reads a recording. The file stays open when it is too long or can't be read
================
*/
bool ReplayLoadFromDisk(char *pFilename)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sFMFile *pFile;
    u32 length;

    pFile = NULL;

    if (!FMOpen(&pFile, pFilename, FM_PERMISSION_READ_ONLY)) {
        return false;
    }

    length = FMLength(pFile);

    // BUG: ten times the memory that ReplayInit gets for a player
    if (length > 4800000) {
        return false;
    }

    if (!FMRead(pFile, pReplayVar->pReplay, length)) {
        return false;
    }

    FMClose(&pFile);

    return true;
}

/*
================
ReplaySaveToDisk

Would write the recording
================
*/
bool ReplaySaveToDisk(char *pFilename)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sFMFile *pFile;

    pFile = NULL;

    if (!FMOpen(&pFile, pFilename, FM_PERMISSION_CREATE)) {
        return false;
    }

    // BUG: this reads; a function that writes was meant
    if (!FMRead(pFile, pReplayVar->pReplay, pReplayVar->pos * sizeof(sReplayData))) {
        return false;
    }

    FMClose(&pFile);

    return true;
}
