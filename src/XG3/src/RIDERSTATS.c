// RIDERSTATS.c -- laps, times and places of the riders, and which rider gets which bike

#include "common.h"

sRiderStatsRandomList gRiderStatsRandomList[12] = {
    { CYCLE_RIDER0_TEAM0, 0 },
    { CYCLE_RIDER1_TEAM0, 0 },
    { CYCLE_RIDER0_TEAM1, 0 },
    { CYCLE_RIDER1_TEAM1, 0 },
    { CYCLE_RIDER0_TEAM2, 0 },
    { CYCLE_RIDER1_TEAM2, 0 },
    { CYCLE_RIDER0_TEAM3, 0 },
    { CYCLE_RIDER1_TEAM3, 0 },
    { CYCLE_RIDER0_TEAM4, 0 },
    { CYCLE_RIDER1_TEAM4, 0 },
    { CYCLE_RIDER0_TEAM5, 0 },
    { CYCLE_RIDER1_TEAM5, 0 }
};
sRiderStatsClass gRiderStatsVar;

/*
================
RiderStatsInit

Takes over the best times, in milliseconds, and the names of the teams and the riders from the menus' resource file
================
*/
void RiderStatsInit(sRiderStatsRes *pRiderStatsRes)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sResLapTimes *pTimeTrailTime;
    sResLapTimes *pBestLapTime;
    u16 *pTeamName;
    u16 *pRiderName;
    u8 lap;
    u8 team;
    u8 rider;
    u32 min;
    u32 sec;
    u32 mSec;

    pTimeTrailTime = pRiderStatsRes->pTimeTrailTimes;

    for (lap = 0; lap < 10; lap++) {
        min = pTimeTrailTime->minutes;
        sec = pTimeTrailTime->seconds;
        mSec = pTimeTrailTime->millisecs;

        pRiderStatsVar->defaultTimeTrialTimes[lap] = min * 60000 + sec * 1000 + mSec;

        pTimeTrailTime++;
    }

    pBestLapTime = pRiderStatsRes->pBestLapTimes;

    for (lap = 0; lap < 10; lap++) {
        min = pBestLapTime->minutes;
        sec = pBestLapTime->seconds;
        mSec = pBestLapTime->millisecs;

        pRiderStatsVar->defaultBestLapTimes[lap] = min * 60000 + sec * 1000 + mSec;

        pBestLapTime++;
    }

    pTeamName = pRiderStatsRes->pTeamNames;

    for (team = 0; team < CYCLE_TEAMS_MAX; team++) {
        strcpy(pRiderStatsVar->riderStats[team].teamName, LanguageGetText(*pTeamName));
        strcpy(pRiderStatsVar->riderStats[team * 2 + 1].teamName, LanguageGetText(*pTeamName));

        pTeamName++;
    }

    pRiderName = pRiderStatsRes->pRiderNames;

    for (rider = 0; rider < CYCLE_RIDERS_MAX; rider++) {
        strcpy(pRiderStatsVar->riderStats[rider].riderName, LanguageGetText(*pRiderName));

        pRiderName++;
    }
}

/*
================
RiderStatsRandomiseBikes

Gives each bike a rider: the players those that they have chosen, the others one of the rest by chance
================
*/
void RiderStatsRandomiseBikes(void)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameClass *pGameVar = &gGameVar;
    sGameDataClass *pGameDataVar = &gGameDataVar;    // our name
    bool bUsed;
    u32 bike;
    u32 riderNdx;
    u8 team;    // our name
    u8 rider;    // our name

    for (bike = 0; bike < CYCLE_RIDERS_MAX; bike++) {
        gRiderStatsRandomList[bike].cycleRider = bike;
        gRiderStatsRandomList[bike].bUsed = false;
    }

    for (bike = 0; bike < pGameVar->numBikes; bike++) {
        if (bike < pGameVar->numPlayers) {
            team = pGameDataVar->players[bike].team;
            rider = pGameDataVar->players[bike].rider;

            riderNdx = team * CYCLE_RIDERS_PER_TEAM + rider;

            pRiderStatsVar->riderStats[bike].cycleRider = riderNdx;

            gRiderStatsRandomList[riderNdx].bUsed = true;
        } else {
            do {
                riderNdx = RandomGetNDRange(0, CYCLE_RIDERS_MAX - 1);
                bUsed = gRiderStatsRandomList[riderNdx].bUsed;
            } while (bUsed);

            pRiderStatsVar->riderStats[bike].cycleRider = gRiderStatsRandomList[riderNdx].cycleRider;
            gRiderStatsRandomList[riderNdx].bUsed = true;
        }
    }
}

/*
================
RiderStatsLevelInit

Clears the laps for a new race. A replay keeps the times and the places of the race that it shows
================
*/
void RiderStatsLevelInit(void)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameClass *pGameVar = &gGameVar;
    sGameDataClass *pGameDataVar = &gGameDataVar;
    u8 rider;
    u8 laps;

    for (rider = 0; rider < CYCLE_RIDERS_MAX; rider++) {
        pRiderStatsVar->riderStats[rider].lapsCompleted = 0;
        pRiderStatsVar->riderStats[rider].bRaceStarted = false;
        if (pGameVar->gameMode == GAME_MODE_GAME_ACTIVE) {
            pRiderStatsVar->riderStats[rider].racePosition = -1;

            for (laps = 0; laps < 9; laps++) {
                pRiderStatsVar->riderStats[rider].lapTimes[laps] = 0;
            }
        }
    }

    if (pGameVar->gameMode == GAME_MODE_GAME_ACTIVE) {
        pRiderStatsVar->oldTimeTrialTime = pGameDataVar->timeTrialTimes[pGameVar->level - 1];
        pRiderStatsVar->newTimeTrialTime = 99 * 60 * 1000;
    }
}

/*
================
RiderStatsLapTimesReset

Sets the records of all tracks to those of the resource file
================
*/
void RiderStatsLapTimesReset(void)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameDataClass *pGameDataVar = &gGameDataVar;
    u8 lap;

    for (lap = 0; lap < 10; lap++) {
        pGameDataVar->timeTrialTimes[lap] = pRiderStatsVar->defaultTimeTrialTimes[lap];
        pGameDataVar->bestLapTimes[lap] = pRiderStatsVar->defaultBestLapTimes[lap];
    }
}

/*
================
RiderStatsUpdateLapCount

A bike has crossed the line at the start: counts the lap, keeps its time, and tells who has finished.
When no player is left in the race, those that still ride get the places they have now
================
*/
void RiderStatsUpdateLapCount(u8 cycleNum, tTime time)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameClass *pGameVar = &gGameVar;
    sHudClass *pHudVar = &gHudVar;
    sCycleClass *pCycleVar = &gCycleVar;
    sGameDataClass *pGameDataVar = &gGameDataVar;
    u32 lapTime;
    u8 lap;
    u8 lapsCompleted;
    u8 player;

    switch (pGameVar->gameMode) {
    case GAME_MODE_GAME_ACTIVE:
        if (!pRiderStatsVar->riderStats[cycleNum].bRaceStarted) {
            pRiderStatsVar->riderStats[cycleNum].bRaceStarted = true;
            pRiderStatsVar->riderStats[cycleNum].lapTimes[0] = time;
        } else {
            if (pRiderStatsVar->riderStats[cycleNum].lapsCompleted != pGameVar->numLaps) {
                lap = pRiderStatsVar->riderStats[cycleNum].lapsCompleted;

                // until now, the entry held when the lap began
                lapTime = pRiderStatsVar->riderStats[cycleNum].lapTimes[lap];
                pRiderStatsVar->riderStats[cycleNum].lapTimes[lap] = time - lapTime;

                pRiderStatsVar->riderStats[cycleNum].lapsCompleted++;
                lapsCompleted = pRiderStatsVar->riderStats[cycleNum].lapsCompleted;

                if (cycleNum < pGameVar->numPlayers) {
                    pHudVar->lapTimeFlash[cycleNum].bFlash = true;
                    pHudVar->lapTimeFlash[cycleNum].startFlashTime = time;

                    switch (pGameVar->raceType) {
                    case RACE_TYPE_TIME_TRIAL:
                        if (pRiderStatsVar->riderStats[cycleNum].lapTimes[lap] < pRiderStatsVar->newTimeTrialTime) {
                            pRiderStatsVar->newTimeTrialTime = pRiderStatsVar->riderStats[cycleNum].lapTimes[lap];
                        }
                        if (pRiderStatsVar->riderStats[cycleNum].lapTimes[lap] < pGameDataVar->timeTrialTimes[pGameVar->level - 1]) {
                            pGameDataVar->timeTrialTimes[pGameVar->level - 1] = pRiderStatsVar->riderStats[cycleNum].lapTimes[lap];

                            pHudVar->bestTimeFlash[cycleNum].bFlash = true;
                            pHudVar->bestTimeFlash[cycleNum].startFlashTime = time;
                            GameFlowPlayerBeatLapRecord(cycleNum);
                        }
                        break;
                    case RACE_TYPE_PRACTICE_RACE:
                    case RACE_TYPE_CHAMPIONSHIP:
                    case RACE_TYPE_DEATHMATCH:
                        if (pRiderStatsVar->riderStats[cycleNum].lapTimes[lap] < pGameDataVar->bestLapTimes[pGameVar->level - 1]) {
                            pGameDataVar->bestLapTimes[pGameVar->level - 1] = pRiderStatsVar->riderStats[cycleNum].lapTimes[lap];

                            pHudVar->lapRecordBroken[cycleNum].bFlash = true;
                            pHudVar->lapRecordBroken[cycleNum].startFlashTime = time;
                        }
                        break;
                    case RACE_TYPE_SECRETLAPCHALLENGE:
                        if (pRiderStatsVar->riderStats[cycleNum].lapTimes[lap] < pGameDataVar->secretLapChallengeTime) {
                            pGameDataVar->secretLapChallengeTime = pRiderStatsVar->riderStats[cycleNum].lapTimes[lap];
                        }
                        break;
                    }
                }

                if (lapsCompleted < pGameVar->numLaps) {
                    pRiderStatsVar->riderStats[cycleNum].lapTimes[lapsCompleted] = time;

                    if (cycleNum < pGameVar->numPlayers) {
                        if (gFrontEndVar.bReplayAfterOneLap == true) {
                            gPlayerVar.player[cycleNum].bRaceFinished = true;
                        }
                    }
                } else {
                    pRiderStatsVar->riderStats[cycleNum].racePosition = gAIClass.raceAIBikeDetails[cycleNum].racePos;
                    gCycleVar.pCycles[cycleNum]->gameFlow.bFinishedRace = true;

                    if (cycleNum < pGameVar->numPlayers) {
                        bool raceOver;

                        AITakeControlOfPlayer(cycleNum, time);
                        gPlayerVar.player[cycleNum].bRaceFinished = true;

                        raceOver = true;

                        for (player = 0; player < pGameVar->numPlayers; player++) {
                            if (!gPlayerVar.player[player].bRaceFinished && !gCycleVar.pCycles[player]->gameFlow.bIsDead) {
                                raceOver = false;
                            }
                        }

                        if (raceOver) {
                            u8 i;

                            for (i = 0; i < pGameVar->numBikes; i++) {
                                if (pRiderStatsVar->riderStats[i].racePosition == -1 && !pCycleVar->pCycles[i]->gameFlow.bIsDead) {
                                    pRiderStatsVar->riderStats[i].racePosition = gAIClass.raceAIBikeDetails[i].racePos;
                                }
                            }

                            for (player = 0; player < pGameVar->numPlayers; player++) {
                                InputResetHit(player, INPUT_KEY_CROSS);
                            }
                        }
                    }
                }
            }
        }
        break;
    case GAME_MODE_REPLAY_ACTIVE:
        if (!pRiderStatsVar->riderStats[cycleNum].bRaceStarted) {
            pRiderStatsVar->riderStats[cycleNum].bRaceStarted = true;
        } else {
            if (pRiderStatsVar->riderStats[cycleNum].lapsCompleted != pGameVar->numLaps) {
                pRiderStatsVar->riderStats[cycleNum].lapsCompleted++;
                lapsCompleted = pRiderStatsVar->riderStats[cycleNum].lapsCompleted;

                if (cycleNum < pGameVar->numPlayers && lapsCompleted == pGameVar->numLaps) {
                    AITakeControlOfPlayer(cycleNum, time);
                    gPlayerVar.player[cycleNum].bRaceFinished = true;
                }
            }
        }
        break;
    }
}

/*
================
RiderStatsQuitSetRacePositions

Gives out the places when a race is left before its end: the players have none, the others get them in the order of their bikes
================
*/
void RiderStatsQuitSetRacePositions(void)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameClass *pGameVar = &gGameVar;
    sCycleClass *pCycleVar = &gCycleVar;
    bool raceFinished = true;
    u8 i;
    u8 racePos;

    for (i = 0; i < pGameVar->numPlayers; i++) {
        if (!gPlayerVar.player[i].bRaceFinished) {
            raceFinished = false;
        }
    }

    if (!raceFinished) {
        racePos = 1;

        for (i = 0; i < pGameVar->numBikes; i++) {
            if (i < pGameVar->numPlayers) {
                pRiderStatsVar->riderStats[i].racePosition = -1;
            } else if (!pCycleVar->pCycles[i]->gameFlow.bIsDead) {
                pRiderStatsVar->riderStats[i].racePosition = racePos;
                racePos++;
            }
        }
    }
}

/*
================
RiderStatsDeadSetRacePositions

Gives the riders that haven't finished yet and still live the places that they have now
================
*/
void RiderStatsDeadSetRacePositions(void)
{
    sRiderStatsClass *pRiderStatsVar = &gRiderStatsVar;
    sGameClass *pGameVar = &gGameVar;
    sCycleClass *pCycleVar = &gCycleVar;
    u8 i;

    for (i = 0; i < pGameVar->numBikes; i++) {
        if (pRiderStatsVar->riderStats[i].racePosition == -1 && !pCycleVar->pCycles[i]->gameFlow.bIsDead) {
            pRiderStatsVar->riderStats[i].racePosition = gAIClass.raceAIBikeDetails[i].racePos;
        }
    }
}
