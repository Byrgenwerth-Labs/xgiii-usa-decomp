// AI.c -- the computer riders

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "xg3/inc/ai.h"

sAIClass gAIClass;

/*
================
AISetTargetList

Which nodes a bike can come to next. A computer rider's planned node stands first
================
*/
static inline void AISetTargetList(sAIBikeDetails *pBikeDetails, int cycle, int type) // our name
{
    int i;

    if (type == CYCLE_TYPE_AI) {
        pBikeDetails->pTargetList[0] = pBikeDetails->plannedRoute[0];

        for (i = 0; i < 4; i++) {
            sAINode *pForwardLinkNode;

            pBikeDetails->pTargetList[i + 1] = NULL;
            pForwardLinkNode = pBikeDetails->pLastNode->pForwardLinks[i];

            if (pForwardLinkNode) {
                if (pForwardLinkNode != pBikeDetails->pTargetList[0]) {
                    pBikeDetails->pTargetList[i + 1] = pForwardLinkNode;
                }
            }
        }
    } else {
        pBikeDetails->pTargetList[0] = NULL;

        for (i = 0; i < 4; i++) {
            sAINode *pForwardLinkNode;

            pBikeDetails->pTargetList[i + 1] = NULL;
            pForwardLinkNode = pBikeDetails->pLastNode->pForwardLinks[i];

            if (pForwardLinkNode) {
                pBikeDetails->pTargetList[i + 1] = pForwardLinkNode;
            }
        }
    }
}

/*
================
AIInit

Sets everything to a state without a track, and makes a matrix for a quarter turn around X
================
*/
void AIInit(void)
{
    gAIClass.pAINodes = NULL;
    gAIClass.pAINodesCalc = NULL;
    gAIClass.invSpeedSamples = 1.0f / 20.0f;
    gAIClass.pSpreadData = NULL;

    Mat33_SetRotXYZ(&gAIClass.rot90x, 0xC000, 0, 0);
}

/*
================
AITerm

Frees what AICalcNormalisedNode2NodeVectors has allocated, if it is still there
================
*/
void AITerm(void)
{
    if (gAIClass.pAINodesCalc) {
        MemBlockFree((memHandle *) &gAIClass.pAINodesCalc);
    }
}

/*
================
AIRaceInit

Prepares the computer riders for a race: the nodes of the track, what is known of each bike, and the bikes' inputs
================
*/
void AIRaceInit(void)
{
    int i;
    sCycleClass *pCycleVar = &gCycleVar;

    gAIClass.pTeamDetails = gLevelVar.pLevelRes->pTeamDetails;
    gAIClass.deadCycleCount = 0;
    gAIClass.aiSecondCount = 0;

    AINodeInit();

    gAIClass.pStartNode = AINodeGetFlaggedNode(AINODE_START);
    gAIClass.pEndNode = AINodeGetFlaggedNode(AINODE_END);

    gAIClass.trackLength = gAIClass.pStartNode->distance2End;

    InitTrackSeqments();

    for (i = 0; i < 12; i++) {
        AIClearBikeDetail(&gAIClass.raceAIBikeDetails[i], i);
    }

    for (i = 0; i < 12; i++) {
        gAIClass.aIInput[i * 2].response = PLAYER_INPUT_DEFAULT;
        gAIClass.aIInput[i * 2].steerX = 0;
        gAIClass.aIInput[i * 2].steerY = 0;
        gAIClass.aIInput[i * 2].thrust = i * 50 + 63;

        gAIClass.aIInput[i * 2 + 1].response = PLAYER_INPUT_DEFAULT;
        gAIClass.aIInput[i * 2 + 1].steerX = 0;
        gAIClass.aIInput[i * 2 + 1].steerY = 0;
        gAIClass.aIInput[i * 2 + 1].thrust = i * 50 + 63;
    }

    for (i = 0; i < pCycleVar->numCycles; i++) {
        if (pCycleVar->pCycles[i]->type == CYCLE_TYPE_AI) {
            pCycleVar->pCycles[i]->control.pCurrInput = &gAIClass.aIInput[i * 2];
            pCycleVar->pCycles[i]->control.pPrevInput = &gAIClass.aIInput[i * 2 + 1];

            AIRoutePlan(i);
        }

        AISetTargetList(&gAIClass.raceAIBikeDetails[i], i, pCycleVar->pCycles[i]->type);
    }
}

/*
================
AIProcessAnyCycle

What every bike needs in each step, the players' too: its place between the nodes, its laps and how far it still has to go
================
*/
void AIProcessAnyCycle(sCycle *pCycle, sAIBikeDetails *pBikeDetails, int cycle, tTime time)
{
    if (AINodeDetect(cycle)) {
        pBikeDetails->aiNodeDetected = 1;
        AISetTargetList(pBikeDetails, cycle, gCycleVar.pCycles[cycle]->type);
        AILapHandler(pBikeDetails, cycle, time);
    } else {
        pBikeDetails->aiNodeDetected = 0;
    }

    if (pBikeDetails->aiTakenControl == 1) {
        AIRoutePlan(cycle);
        AISetTargetList(pBikeDetails, cycle, pCycle->type);
        pBikeDetails->aiTakenControl = 2;
    }

    pBikeDetails->distanceLeft = AIGetDistance2End(cycle);
}

/*
================
AIProcess

Drives the computer riders for one step, and works out the places
================
*/
void AIProcess(tTime time)
{
    gAIClass.time = time;

    if (gGameVar.gameSubMode != GAME_SUBMODE_STARTUP) {
        sPlayerInput *pInputCur;
        sPlayerInput *pInputPrev;
        int i;
        sCycleClass *pCycleVar = &gCycleVar;    // our name

        AIPrepareLoadBalance();
        AIPrepareCycleAvoid();

        for (i = 0; i < pCycleVar->numCycles; i++) {
            sCycle *pCycle;
            sAIBikeDetails *pBikeDetails;

            pCycle = pCycleVar->pCycles[i];
            pBikeDetails = &gAIClass.raceAIBikeDetails[i];

            if (pBikeDetails->aiTakenControl == 1) {
                AIRoutePlan(i);
                AISetTargetList(pBikeDetails, i, pCycle->type);
                pBikeDetails->aiTakenControl = 2;
            }

            AIProcessAnyCycle(pCycle, pBikeDetails, i, time);

            if (pCycleVar->pCycles[i]->type == CYCLE_TYPE_AI) {
                f32 checkDistance;    // our name

                checkDistance = pCycle->control.speed * 20.0f + 0.5f;
                AIGetCycleAngleToTarget(i, checkDistance);
                AISetThrust(i);

                pInputPrev = pCycle->control.pCurrInput;
                pInputCur = pCycle->control.pPrevInput;
                pCycle->control.pCurrInput = pInputCur;
                pCycle->control.pPrevInput = pInputPrev;

                if (pBikeDetails->aiNodeDetected == 1) {
                    if (pBikeDetails->pTargetNode[0]->flags & AINODE_TURBO) {
                        int random;

                        pBikeDetails->turboEnable = AIGetTeamDetails(i)->turboValidTime * 100;
                        random = RandomGet();
                        pBikeDetails->turboRandomDelay = (random >> 10) & 0xFF;
                    }
                }

                if (pBikeDetails->spreadChangeDelay == 0) {
                    int random;

                    random = RandomGet();
                    pBikeDetails->spreadChangeDelay = ((random >> 13) & 0x7F) + 50;

                    if ((random & 0x7F) < 40) {
                        switch (pBikeDetails->spreadPos) {
                        case 0:
                            pBikeDetails->spreadPos = 1;
                            break;

                        case 6:
                            pBikeDetails->spreadPos = 5;
                            break;

                        default:
                            if ((random >> 14) & 1) {
                                pBikeDetails->spreadPos++;
                            } else {
                                pBikeDetails->spreadPos--;
                            }
                            break;
                        }
                    }
                }

                pBikeDetails->spreadChangeDelay--;
            }

            if (gAIClass.aiSecondCount == 0) {
                AIUpdateMovingAverageSpeed(i);
            }
        }

        if (gAIClass.aiSecondCount) {
            gAIClass.aiSecondCount--;
        } else {
            gAIClass.aiSecondCount = 50;
        }

        if (gGameVar.raceType == RACE_TYPE_DEATHMATCH) {
            AIDeathmatchCalcRacePos();
        } else {
            AICalcRacePos();
        }
    }
}

/*
================
AIRaceTerm

Frees what was allocated for the nodes of the track
================
*/
void AIRaceTerm(void)
{
    gAIClass.pAINodes = NULL;

    if (gAIClass.pSpreadData) {
        MemBlockFree((memHandle *) &gAIClass.pSpreadData);
        gAIClass.pSpreadData = NULL;
    }

    if (gAIClass.pAINodesCalc) {
        MemBlockFree((memHandle *) &gAIClass.pAINodesCalc);
        gAIClass.pAINodesCalc = NULL;
    }
}

/*
================
AIClearBikeDetail

Sets what is known of a bike back to the start of a race. How far to the side a computer rider passes the nodes depends on its number, and so does
the time when it may change that for the first time
================
*/
void AIClearBikeDetail(sAIBikeDetails *pBikeDetails, int cycle)
{
    int i;

    memset(pBikeDetails, 0, sizeof(sAIBikeDetails));

    pBikeDetails->pLastNode = gAIClass.pEndNode;
    pBikeDetails->pTargetNode[0] = gAIClass.pStartNode;
    pBikeDetails->pLastBranchNode = pBikeDetails->pLastNode;
    pBikeDetails->pLastMergeNode = pBikeDetails->pLastNode;

    pBikeDetails->distanceLeft = 0.0f;

    for (i = 0; i < 20; i++) {
        pBikeDetails->movingAverageSpeedSamples[i] = 2.0f;
    }

    pBikeDetails->movingAverageSpeed = 2.0f;

    switch (cycle) {
    case 0:
    case 2:
        pBikeDetails->spreadPos = 6;
        break;

    case 1:
    case 3:
        pBikeDetails->spreadPos = 0;
        break;

    case 4:
    case 6:
        pBikeDetails->spreadPos = 5;
        break;

    case 5:
    case 7:
        pBikeDetails->spreadPos = 1;
        break;

    case 8:
    case 10:
        pBikeDetails->spreadPos = 4;
        break;

    case 9:
    case 11:
        pBikeDetails->spreadPos = 2;
        break;
    }

    pBikeDetails->spreadChangeDelay = cycle * 50 + 500;
    pBikeDetails->iltAimSpeedFactor = 1.0f;
}

/*
================
AINodeLocate

The node that is so many steps in front of another one, or behind it when movement is negative. branch says which way to take
================
*/
sAINode *AINodeLocate(sAINode *pThisNode, int movement, int branch)
{
    int i;
    sAINode *pTargetNode = pThisNode;

    if (movement != 0) {
        // BUG: does nothing for a negative movement, and each step starts from pThisNode, so it never comes further than one
        for (i = 0; i < movement; i++) {
            if (movement > 0) {
                pTargetNode = pThisNode->pForwardLinks[branch];
            } else {
                pTargetNode = pThisNode->pBackwardLinks[branch];
            }
        }
    }

    return pTargetNode;
}

/*
================
AINodeLocateNextBranch

The next node in a direction behind which there is more than one way. pCount gets the number of steps to it
================
*/
sAINode *AINodeLocateNextBranch(sAINode *pThisNode, int direction, int *pCount)
{
    int branchCount;
    sAINode *pTargetNode;

    *pCount = 0;

    do {
        // BUG: pThisNode stays the same, so this never ends for a node with one way
        branchCount = AINodeCountBranches(pThisNode, direction);

        if (direction > 0) {
            pTargetNode = pThisNode->pForwardLinks[0];
        } else {
            pTargetNode = pThisNode->pBackwardLinks[0];
        }

        (*pCount)++;
    } while (branchCount == 1);

    return pTargetNode;
}

/*
================
AIRouteDecideBranch

Chooses the way that a computer rider takes behind a branch. One with the flag AINODE_PREFERRED is taken by chance, the more often the lower the
number of the first player's engine is, and always with the first four engines. Otherwise the ways where a bike can recharge its shield or its
ammunition count more when it runs out of them, and chance does the rest
================
*/
sAINode *AIRouteDecideBranch(int cycle, sAINode *pBranchNode, int branchCount)
{
    sAINode *pTargetNode = NULL;
    f32 branchDecide[4];
    sTeamDetails *pTeamDetails;
    sCycleClass *pCycleVar = &gCycleVar;
    s32 shield;
    s32 ammo;
    f32 shieldBias = 0.7f;
    f32 ammoBias = 0.7f;
    int i;
    f32 bestRoute = 0.0f;
    int done = false;

    for (i = 0; i < 4; i++) {
        branchDecide[i] = 0.0f;

        if (pBranchNode->pForwardLinks[i]) {
            branchDecide[i] = 1.0f;

            if (pBranchNode->pForwardLinks[i]->flags & AINODE_PREFERRED) {
                int random;
                int p0Engine;

                p0Engine = gGameDataVar.players[0].engineNumber;
                random = (RandomGet() >> 7) & 0xF;

                switch (p0Engine) {
                case 0:
                case 1:
                case 2:
                case 3:
                    pTargetNode = pBranchNode->pForwardLinks[i];
                    done = true;
                    break;

                case 4:
                case 5:
                case 6:
                case 7:
                    if (random < 14) {
                        pTargetNode = pBranchNode->pForwardLinks[i];
                        done = true;
                    }
                    break;

                case 8:
                case 9:
                case 10:
                case 11:
                    if (random < 12) {
                        pTargetNode = pBranchNode->pForwardLinks[i];
                        done = true;
                    }
                    break;

                case 12:
                case 13:
                case 14:
                case 15:
                default:
                    if (random < 10) {
                        pTargetNode = pBranchNode->pForwardLinks[i];
                        done = true;
                    }
                    break;
                }
            }

            if (done == true) {
                break;
            }
        }
    }

    if (!pTargetNode) {
        shield = pCycleVar->pCycles[cycle]->shield;
        ammo = pCycleVar->pCycles[cycle]->ammo;
        pTeamDetails = AIGetTeamDetails(cycle);

        if (shield < pTeamDetails->minHappyShield) {
            shieldBias = 2.0f;
        }

        if (ammo < pTeamDetails->minHappyAmmo) {
            ammoBias = 2.0f;
        }

        for (i = 0; i < 4; i++) {
            if (pBranchNode->pForwardLinks[i]) {
                if (pBranchNode->pForwardLinks[i]->flags & AINODE_SHIELD) {
                    branchDecide[i] *= shieldBias;
                }

                if (pBranchNode->pForwardLinks[i]->flags & AINODE_AMMO) {
                    branchDecide[i] *= ammoBias;
                }
            }
        }

        for (i = 0; i < 4; i++) {
            int randomBranch;
            f32 randomBias;

            randomBranch = RandomGet();
            randomBranch = (randomBranch >> 20) & 0x3F;
            randomBias = randomBranch * 0.01f + 1.0f;
            branchDecide[i] *= randomBias;
        }

        for (i = 0; i < 4; i++) {
            if (pBranchNode->pForwardLinks[i]) {
                if (branchDecide[i] > bestRoute) {
                    bestRoute = branchDecide[i];
                    pTargetNode = pBranchNode->pForwardLinks[i];
                }
            }
        }
    }

    return pTargetNode;
}

/*
================
AIRoutePlan

Plans the way of a computer rider over the next ten nodes, from the one that it is going to
================
*/
void AIRoutePlan(int cycle)
{
    sAINode *pTargetNode;
    int branchCount;
    int i;

    pTargetNode = gAIClass.raceAIBikeDetails[cycle].pTargetNode[0];

    for (i = 0; i < 10; i++) {
        gAIClass.raceAIBikeDetails[cycle].plannedRoute[i] = pTargetNode;

        branchCount = AINodeCountBranches(pTargetNode, 1);
        if (branchCount == 1) {
            pTargetNode = pTargetNode->pForwardLinks[0];
        } else {
            pTargetNode = AIRouteDecideBranch(cycle, pTargetNode, branchCount);
        }
    }
}

/*
================
AIRouteExtend

Takes the first node out of a computer rider's plan and adds one at its end
================
*/
void AIRouteExtend(int cycle)
{
    sAINode *pTargetNode;
    int branchCount;
    int i;

    for (i = 0; i < 9; i++) {
        gAIClass.raceAIBikeDetails[cycle].plannedRoute[i] = gAIClass.raceAIBikeDetails[cycle].plannedRoute[i + 1];
    }

    pTargetNode = gAIClass.raceAIBikeDetails[cycle].plannedRoute[8];

    branchCount = AINodeCountBranches(pTargetNode, 1);
    if (branchCount == 1) {
        pTargetNode = pTargetNode->pForwardLinks[0];
    } else {
        pTargetNode = AIRouteDecideBranch(cycle, pTargetNode, branchCount);
    }

    gAIClass.raceAIBikeDetails[cycle].plannedRoute[9] = pTargetNode;
}

/*
================
AISuggestTurn

Does nothing in this version and returns true
================
*/
bool AISuggestTurn(int cycle, u16 angle)
{
    return true;
}

/*
================
AISuggestAccelerate

Does nothing in this version and returns true
================
*/
bool AISuggestAccelerate(int cycle, s16 accel)
{
    return true;
}

/*
================
AIGetGridPosition

Where a bike stands at the start: at the node for its place on the grid, or at the start node when there is none
================
*/
void AIGetGridPosition(sCycleDef *pCycleDef, int gridPos)
{
    sAINode *pAINodes;
    int i;
    int gridNode = -1;
    int startNode = -1;

    pAINodes = AINodeInit();

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if (pAINodes[i].flags & AINODE_GRID) {
            // a grid node has its place where the others have their fourth link
            if ((int) pAINodes[i].pForwardLinks[3] == gridPos) {
                gridNode = i;
                break;
            }
        }

        if (pAINodes[i].flags & AINODE_START) {
            startNode = i;
        }
    }

    if (gridNode == -1) {
        gridNode = startNode;
    }

    Mat33_Mul(&pCycleDef->mat, &gAIClass.rot90x, &pAINodes[gridNode].orientation);
    Vec3_Copy(&pCycleDef->pos, &pAINodes[gridNode].pos);
    pCycleDef->pos.y += 1.0f;
}

/*
================
AINodeInit

The nodes of the level's track. The first time it finds them in the level and prepares the tables that go with them
================
*/
sAINode *AINodeInit(void)
{
    if (!gAIClass.pAINodes) {
        u16 *pAINodeLoad;

        pAINodeLoad = gLevelVar.pLevelRes->pAINodes;

        gAIClass.nodeCount = *pAINodeLoad;
        gAIClass.pAINodes = (sAINode *) (pAINodeLoad + 2);

        AICalcNormalisedNode2NodeVectors();
    }

    return gAIClass.pAINodes;
}

/*
================
CountBikesAheadOfPlayerBike

How many bikes are in front of another one, but no further than distance
================
*/
int CountBikesAheadOfPlayerBike(int playerCycle, f32 distance)
{
    int count = 0;
    int i;
    f32 playerDist2End;

    playerDist2End = gAIClass.raceAIBikeDetails[playerCycle].distanceLeft;

    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (i != playerCycle) {
            if (gAIClass.raceAIBikeDetails[i].distanceLeft + distance > playerDist2End
                    && gAIClass.raceAIBikeDetails[i].distanceLeft < playerDist2End) {
                count++;
            }
        }
    }

    return count;
}

/*
================
AITurboOvertakeTests

Lets a computer rider use its turbo to overtake a player close in front of it, now and then
================
*/
void AITurboOvertakeTests(int cycle1, int cycle2)
{
    int inputFlag;
    sTeamDetails *pTeamDetails;
    sCycle *pCycle1;
    sCycle *pCycle2;

    pCycle1 = gCycleVar.pCycles[cycle1];
    pCycle2 = gCycleVar.pCycles[cycle2];
    pTeamDetails = AIGetTeamDetails(cycle1);

    if (AIIsPlayer(pCycle2)) {
        inputFlag = pCycle1->control.pCurrInput->response | pCycle1->control.pPrevInput->response | pCycle2->control.pCurrInput->response
                | pCycle2->control.pPrevInput->response;

        if ((int) pCycle1->shield > pTeamDetails->turboOvertakeLimit * 10) {
            if (!(inputFlag & PLAYER_INPUT_TURBO)) {
                if (gAIClass.raceAIBikeDetails[cycle1].turboOvertake == 0) {
                    if (gAIClass.raceAIBikeDetails[cycle1].bike2bikeDistance[cycle2] <= 100.0f) {
                        if (gAIClass.raceAIBikeDetails[cycle1].distanceLeft > gAIClass.raceAIBikeDetails[cycle2].distanceLeft) {
                            if (CountBikesAheadOfPlayerBike(cycle2, 50.0f) < 2) {
                                if (gCycleVar.pCycles[cycle1]->bWeapons == true) {
                                    int random;    // our name

                                    random = RandomGet();
                                    if ((random & 0xF) < 3) {
                                        gAIClass.raceAIBikeDetails[cycle1].turboOvertake = 200;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
AIPrepareCycleAvoid

Works out how far each bike is from each other one
================
*/
void AIPrepareCycleAvoid(void)
{
    int i;
    int j;
    sVec3 delta;
    sCycleClass *pCycleVar = &gCycleVar;
    int numCycles;

    numCycles = pCycleVar->numCycles;

    for (i = 0; i < numCycles - 1; i++) {
        for (j = i + 1; j < numCycles; j++) {
            Vec3_Sub(&delta, &pCycleVar->pCycles[i]->control.position, &pCycleVar->pCycles[j]->control.position);

            gAIClass.raceAIBikeDetails[i].bike2bikeDistance[j] = Vec3_Len(&delta);
            gAIClass.raceAIBikeDetails[j].bike2bikeDistance[i] = gAIClass.raceAIBikeDetails[i].bike2bikeDistance[j];
        }
    }
}

/*
================
AICycle1AvoidCycle2

How much a computer rider shall steer to pass another bike, which is close in front of it and which it would catch up with
================
*/
f32 AICycle1AvoidCycle2(int cycle1, int cycle2)
{
    sCycle *pCycle1;
    sCycle *pCycle2;
    f32 angle = 0.0f;
    sCycleClass *pCycleVar = &gCycleVar;
    f32 velocity1;
    f32 velocity2;
    f32 interestDistance;

    pCycle1 = pCycleVar->pCycles[cycle1];
    pCycle2 = pCycleVar->pCycles[cycle2];

    if (CycleIsDyingOrDead(pCycle1) || CycleIsDyingOrDead(pCycle2)) {
        return angle;
    }

    velocity1 = pCycle1->control.speed;
    velocity2 = pCycle2->control.speed;
    interestDistance = 10.0f;
    interestDistance = Math_Fabs(velocity1 - velocity2) * 10.0f + interestDistance;

    if (gAIClass.raceAIBikeDetails[cycle1].bike2bikeDistance[cycle2] < interestDistance) {
        sMat33 cycle2Mat;
        f32 timeToMeet1;
        f32 timeToMeet2;
        sVec3 v1;
        sVec3 vecC1ToC2;
        f32 xDist;
        int turboFlag = false;

        Mat33_MulTranspRight(&cycle2Mat, &pCycle2->control.matrix, &pCycle1->control.matrix);

        v1.x = pCycle2->control.position.x - pCycle1->control.position.x;
        v1.y = pCycle2->control.position.y - pCycle1->control.position.y;
        v1.z = pCycle2->control.position.z - pCycle1->control.position.z;

        Vec3_MulMatTransp(&vecC1ToC2, &v1, &pCycle1->control.matrix);

        if (Math_Fabs(vecC1ToC2.z) > interestDistance) {
            return angle;
        }

        if (vecC1ToC2.z < 0.0f) {
            return angle;
        }

        xDist = vecC1ToC2.x;
        if (Math_Fabs(xDist) > 3.0f) {
            return angle;
        }

        if (Math_Fabs(vecC1ToC2.y) > 3.0f) {
            return angle;
        }

        if (cycle2Mat.Xx > 0.0f && xDist > 0.0f) {
            return angle;
        }

        if (cycle2Mat.Xx < 0.0f && xDist < 0.0f) {
            return angle;
        }

        timeToMeet2 = xDist / (velocity1 * cycle2Mat.Zx);
        timeToMeet1 = timeToMeet2 * cycle2Mat.Zz * velocity1 / velocity2;

        if (timeToMeet1 < timeToMeet2 - 1.0f || timeToMeet2 < timeToMeet1 - 1.0f) {
            if (xDist > 0.0f) {
                angle = -0.1f;
            } else if (xDist < 0.0f) {
                angle = 0.1f;
            }
            turboFlag = true;
        }

        if (turboFlag == true) {
            AITurboOvertakeTests(cycle1, cycle2);
        }
    }

    return angle;
}

/*
================
AINodeCountBranches

How many ways lead on from a node, or back from it with a direction that isn't above 0. A place on the starting grid has none
================
*/
int AINodeCountBranches(sAINode *pThisNode, int direction)
{
    int i;
    int count = 0;

    if (!(pThisNode->flags & AINODE_GRID)) {
        for (i = 0; i < 4; i++) {
            if (direction > 0) {
                if (pThisNode->pForwardLinks[i]) {
                    count++;
                }
            } else {
                if (pThisNode->pBackwardLinks[i]) {
                    count++;
                }
            }
        }
    }

    return count;
}

/*
================
AIGetCycleToCycleAngle

How far to the side the second bike is from where the first one points, between -1 and 1. pFrontBack, which may be NULL, gets how far in front
================
*/
f32 AIGetCycleToCycleAngle(int cycle1, int cycle2, f32 *pFrontBack)
{
    sVec3 *pCycle1pos;
    sVec3 *pCycle2pos;
    sVec3 v2;
    sVec3 v2MulInvObj1;

    pCycle1pos = &gCycleVar.pCycles[cycle1]->control.position;
    pCycle2pos = &gCycleVar.pCycles[cycle2]->control.position;

    v2.x = pCycle2pos->x - pCycle1pos->x;
    v2.y = pCycle2pos->y - pCycle1pos->y;
    v2.z = pCycle2pos->z - pCycle1pos->z;

    Vec3_MulMatTransp(&v2MulInvObj1, &v2, &gCycleVar.pCycles[cycle1]->control.matrix);

    AINormaliseXZ(&v2MulInvObj1);

    if (pFrontBack) {
        *pFrontBack = v2MulInvObj1.z;
    }

    return v2MulInvObj1.x;
}

/*
================
AIGetObj2ObjAngleY

How far to the side a point is from where an object points, between -1 and 1
================
*/
f32 AIGetObj2ObjAngleY(sMat33 *pObject1mat, sVec3 *pObject1Pos, sVec3 *pObject2Pos)
{
    sVec3 v2;
    sVec3 v2MulInvObj1;

    v2.x = pObject2Pos->x - pObject1Pos->x;
    v2.y = pObject2Pos->y - pObject1Pos->y;
    v2.z = pObject2Pos->z - pObject1Pos->z;

    Vec3_MulMatTransp(&v2MulInvObj1, &v2, pObject1mat);

    AINormaliseX(&v2MulInvObj1);

    return v2MulInvObj1.x;
}

/*
================
AINodeCheck

Whether a bike has just passed a node: it is no more than 50 away, beyond the node on the way and between its edges, and no more than 30 above or
below it. pDistance, which may be NULL, gets the square of the distance in the plane of the node
================
*/
static inline bool AINodeCheck(sAINode *pNode, int cycle, f32 *pDistance) // our name
{
    sVec3 delta;
    sVec3 deltaRot;
    bool result = false;
    f32 nodeWidth;
    f32 planeDist;

    nodeWidth = Math_Fabs(pNode->leftEdge);
    if (nodeWidth < Math_Fabs(pNode->rightEdge)) {
        nodeWidth = Math_Fabs(pNode->rightEdge);
    }
    nodeWidth += 2.0f;

    {
        int okFlag = false;

        Vec3_Sub(&delta, &gCycleVar.pCycles[cycle]->control.position, &pNode->pos);

        if (Vec3_Len(&delta) < 50.0f) {
            Vec3_MulMatTransp(&deltaRot, &delta, &pNode->orientation);

            planeDist = deltaRot.y;
            if (planeDist > -0.0f) {
                okFlag = true;
            }

            if (okFlag == true) {
                if (Math_Fabs(deltaRot.x) < nodeWidth) {
                    if (Math_Fabs(deltaRot.z) < 30.0f) {
                        gAIClass.lastDetectedBranchNode = pNode->aiNode;
                        result = true;
                    }
                }
            }
        }
    }

    if (pDistance) {
        if (result == true) {
            f32 height;

            height = deltaRot.z;
            *pDistance = height * height + deltaRot.x * deltaRot.x;
        } else {
            *pDistance = FLT_MAX;
        }
    }

    return result;
}

/*
================
AINodeDetect

Finds out whether a bike has passed the next node on its way, and takes it as the last one. Computer riders ask for the nodes that they can come to
and plan a new route when they passed another one than they wanted. Returns whether there was one
================
*/
bool AINodeDetect(int cycle)
{
    bool result = false;

    if (gControlClass.disablePhysics != 1) {
        sAIBikeDetails *pBikeDetails;
        f32 distSq[5];
        f32 detected[5];
        int i;
        int findCount = 0;
        int targetNodeFound = 0;
        enum eNodeDetect eNodeDetectType;
        sAINode *pTargetNode = NULL;
        f32 minDistSq = FLT_MAX;
        sAINode *pNearestFoundNode = NULL;
        sCycleClass *pCycleVar = &gCycleVar;

        pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];
        gAIClass.lastDetectedBranchNode = -1;

        if (pCycleVar->pCycles[cycle]->type == CYCLE_TYPE_AI) {
            sAINode *pRouteNode;

            pRouteNode = pBikeDetails->plannedRoute[0];

            for (i = 0; i < 5; i++) {
                detected[i] = 0.0f;

                if (pBikeDetails->pTargetList[i]) {
                    if (AINodeCheck(pBikeDetails->pTargetList[i], cycle, &distSq[i])) {
                        detected[i] = 1.0f;
                        findCount++;

                        if (i == 0) {
                            targetNodeFound = 1;
                        }
                    }
                } else {
                    distSq[i] = FLT_MAX;
                }
            }

            switch (findCount) {
            case 0:
                eNodeDetectType = NODE_DETECT_NONE;
                break;

            case 1:
                if (targetNodeFound == 1) {
                    eNodeDetectType = NODE_DETECT_TARGET;
                } else {
                    eNodeDetectType = NODE_DETECT_OTHER;

                    for (i = 0; i < 5; i++) {
                        if (detected[i] == 1.0f) {
                            pTargetNode = pBikeDetails->pTargetList[i];
                        }
                    }
                }
                break;

            case 2:
            case 3:
            case 4:
            case 5:
            default:
                for (i = 0; i < 5; i++) {
                    pTargetNode = pBikeDetails->pTargetList[i];
                    if (distSq[i] < minDistSq) {
                        pNearestFoundNode = pTargetNode;
                        minDistSq = distSq[i];
                    }
                }

                pTargetNode = pNearestFoundNode;

                if (pTargetNode == pRouteNode) {
                    eNodeDetectType = NODE_DETECT_TARGET;
                } else {
                    eNodeDetectType = NODE_DETECT_OTHER;
                }
                break;
            }

            switch (eNodeDetectType) {
            case NODE_DETECT_NONE:
                break;

            case NODE_DETECT_TARGET:
                AIRouteExtend(cycle);
                pBikeDetails->pLastNode = pBikeDetails->pTargetNode[0];
                pBikeDetails->pTargetNode[0] = pBikeDetails->plannedRoute[0];
                result = true;
                break;

            case NODE_DETECT_OTHER:
                gAIClass.raceAIBikeDetails[cycle].pLastNode = pTargetNode;
                pBikeDetails->pTargetNode[0] = pTargetNode;
                AIRoutePlan(cycle);
                AIRouteExtend(cycle);
                pBikeDetails->pLastNode = pBikeDetails->pTargetNode[0];
                pBikeDetails->pTargetNode[0] = pBikeDetails->plannedRoute[0];
                result = true;
                break;
            }
        } else {
            for (i = 0; i < 5; i++) {
                detected[i] = 0.0f;

                if (pBikeDetails->pTargetList[i]) {
                    if (AINodeCheck(pBikeDetails->pTargetList[i], cycle, &distSq[i])) {
                        detected[i] = 1.0f;
                        findCount++;

                        if (i == 0) {
                            targetNodeFound = 1;    // nothing reads it here
                        }
                    }
                } else {
                    distSq[i] = FLT_MAX;
                }
            }

            switch (findCount) {
            case 0:
                eNodeDetectType = NODE_DETECT_NONE;    // nothing reads it here
                break;

            case 1:
                result = true;
                for (i = 0; i < 5; i++) {
                    if (detected[i] == 1.0f) {
                        pTargetNode = pBikeDetails->pTargetList[i];
                    }
                }
                break;

            case 2:
            case 3:
            case 4:
            case 5:
            default:
                for (i = 0; i < 5; i++) {
                    pTargetNode = pBikeDetails->pTargetList[i];
                    if (distSq[i] < minDistSq) {
                        pNearestFoundNode = pTargetNode;
                        minDistSq = distSq[i];
                    }
                }

                pTargetNode = pNearestFoundNode;
                result = true;
                break;
            }

            if (result) {
                pBikeDetails->pLastNode = pTargetNode;
                pBikeDetails->pTargetNode[0] = pTargetNode->pForwardLinks[0];
            }
        }
    }

    return result;
}

/*
================
AIDeathmatchCalcRacePos

The places in a match without laps: behind the players that are left, in the order in which the bikes were destroyed
================
*/
void AIDeathmatchCalcRacePos(void)
{
    sAIBikeDetails *pBikeDetails;
    int i;
    int playersAlive;    // our name

    pBikeDetails = gAIClass.raceAIBikeDetails;
    playersAlive = AICountPlayersAlive();

    for (i = 0; i < 12; i++) {
        if (AIIsPlayer(gCycleVar.pCycles[i])) {
            pBikeDetails[i].racePosInternal = 13 - gAIClass.deadCycleCount - playersAlive;
        }

        pBikeDetails[i].racePos = pBikeDetails[i].racePosInternal;
    }
}

/*
================
AICalcRacePos

The places in a race: by the laps and the distance that each bike still has to go. The bikes that were destroyed come last, the first of them at the
very end
================
*/
void AICalcRacePos(void)
{
    int i;
    f32 dist2End[12];
    int position = 1;
    sAIBikeDetails *pBikeDetails = gAIClass.raceAIBikeDetails;

    for (i = 0; i < gCycleVar.numCycles; i++) {
        pBikeDetails[i].racePosInternal = -1;
        dist2End[i] = gAIClass.trackLength * 21.0f - i * 10.0f;

        if (pBikeDetails[i].deadOrder) {
            dist2End[i] = gAIClass.trackLength * 21.0f - pBikeDetails[i].deadOrder * 100.0f;
        } else {
            dist2End[i] = pBikeDetails[i].distanceLeft + (20 - pBikeDetails[i].lapNo) * gAIClass.trackLength;
        }
    }

    while (position <= gCycleVar.numCycles) {
        f32 distance = FLT_MAX;
        int bike = -1;

        for (i = 0; i < gCycleVar.numCycles; i++) {
            if (dist2End[i] < distance) {
                distance = dist2End[i];
                bike = i;
            }
        }

        pBikeDetails[bike].racePosInternal = position;
        dist2End[bike] = FLT_MAX;
        position++;
    }

    for (i = 0; i < gCycleVar.numCycles; i++) {
        pBikeDetails[i].racePos = pBikeDetails[i].racePosInternal;
    }
}

/*
================
AIGetInterpTargetPos

The point that a computer rider steers for: checkDistance ahead of it on its planned route
================
*/
void AIGetInterpTargetPos(int cycle, f32 checkDistance, sVec3 *pPos)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sAINode *pTargetNode;
    sAINode *pLastNode;
    sVec3 *pLastNodePos;
    sAIBikeDetails *pBikeDetails;
    f32 cumDistance;
    sCycle *pCycle;
    f32 cycleDist2Node;
    f32 lastNodeDistance;
    f32 overflowDistance;
    int routePosition = 0;
    int routeBranch = -1;
    int i;
    int index;    // our name
    sVec3 delta;
    sVec3 *pNodePos;

    pCycle = pCycleVar->pCycles[cycle];
    pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];

    pLastNode = pBikeDetails->pLastNode;
    pTargetNode = pBikeDetails->plannedRoute[0];
    pLastNodePos = AINodeGetPos(pLastNode, cycle);
    pNodePos = AINodeGetPos(pTargetNode, cycle);

    Vec3_Sub(&delta, &pCycle->control.position, pNodePos);
    lastNodeDistance = Vec3_Len(&delta);

    cycleDist2Node = lastNodeDistance - AIGetDistanceAlongLink(pTargetNode, pLastNode, &pCycle->control.position);
    if (cycleDist2Node < 0.0f) {
        cycleDist2Node = 0.0f;
    }
    cumDistance = cycleDist2Node;

    while (cumDistance < checkDistance) {
        lastNodeDistance = 0.0f;

        routePosition++;
        if (routePosition >= 10) {
            break;
        }

        pLastNode = pTargetNode;
        pLastNodePos = AINodeGetPos(pLastNode, cycle);
        pTargetNode = pBikeDetails->plannedRoute[routePosition];
        pNodePos = AINodeGetPos(pTargetNode, cycle);

        Vec3_Sub(&delta, pLastNodePos, pNodePos);
        lastNodeDistance = Vec3_Len(&delta);
        cumDistance += lastNodeDistance;
    }

    if (cycleDist2Node >= checkDistance) {
        pNodePos = AINodeGetPos(pTargetNode, cycle);
        pPos->x = pNodePos->x;
        pPos->y = pNodePos->y;
        pPos->z = pNodePos->z;
    } else {
        overflowDistance = lastNodeDistance - (cumDistance - checkDistance);

        for (i = 0; i < 4; i++) {
            if (pLastNode->pForwardLinks[i] == pTargetNode) {
                routeBranch = i;
                break;
            }
        }

        if (routeBranch == -1) {
            routeBranch = 0;
        }

        index = ((u32) pLastNode - (u32) gAIClass.pAINodes) / sizeof(sAINode);

        pPos->x = pLastNodePos->x - overflowDistance * gAIClass.pAINodesCalc[index].forwardLinkNormalisedVectors[routeBranch].x;
        pPos->y = pLastNodePos->y - overflowDistance * gAIClass.pAINodesCalc[index].forwardLinkNormalisedVectors[routeBranch].y;
        pPos->z = pLastNodePos->z - overflowDistance * gAIClass.pAINodesCalc[index].forwardLinkNormalisedVectors[routeBranch].z;
    }
}

/*
================
AIGetCycleAngleToTarget

Steers a computer rider to the point that is checkDistance ahead, around other bikes and weapons, and into the way of a player close behind it
================
*/
void AIGetCycleAngleToTarget(int cycle, f32 checkDistance)
{
    sCycleClass *pCycleVar = &gCycleVar;
    f32 angle;
    sCycle *pCycle;
    int newSteerX;
    sVec3 interpPos;
    int i;

    pCycle = pCycleVar->pCycles[cycle];

    AIGetInterpTargetPos(cycle, checkDistance, &interpPos);
    angle = AIGetObj2ObjAngleY(&pCycle->control.matrix, &pCycle->control.position, &interpPos);

    for (i = 0; i < pCycleVar->numCycles; i++) {
        if (i != cycle) {
            angle += AICycle1AvoidCycle2(cycle, i);
        }
    }

    angle += WeaponAI_BikeAvoidWeapons(cycle, gAIClass.time);
    angle += AICycleAntiBlocking(cycle);

    if (pCycle->weaponAffect.angle != 0.0f) {
        angle = pCycle->weaponAffect.angle;
    }

    {
        f32 anglePerTick;
        f32 scaledAnglePerTick;

        anglePerTick = angle * pCycleVar->pCycles[cycle]->control.speed / checkDistance;
        scaledAnglePerTick = anglePerTick / pCycleVar->pCycles[cycle]->control.pModel->bikeSteeringEffect;
        newSteerX = scaledAnglePerTick * 127.0f;

        if (newSteerX > 127) {
            newSteerX = 127;
        }
        if (newSteerX < -127) {
            newSteerX = -127;
        }

        pCycleVar->pCycles[cycle]->control.pPrevInput->steerX = newSteerX;
    }

    gAIClass.raceAIBikeDetails[cycle].lastAngle = angle;
}

/*
================
AIPrepareLoadBalance

Counts the computer riders in each twentieth of the track
================
*/
void AIPrepareLoadBalance(void)
{
    sCycleClass *pCycleVar = &gCycleVar;
    int i;

    for (i = 0; i < 20; i++) {
        gAIClass.loadBalanceSlots[i] = 0;
    }

    for (i = 0; i < pCycleVar->numCycles; i++) {
        sCycle *pCycle;
        sAIBikeDetails *pBikeDetails;
        f32 lapDistance2Go;
        int loadBalanceSegment;

        pCycle = pCycleVar->pCycles[i];
        pBikeDetails = &gAIClass.raceAIBikeDetails[i];
        lapDistance2Go = pBikeDetails->distanceLeft;
        loadBalanceSegment = lapDistance2Go * 20.0f / gAIClass.trackLength;

        if (loadBalanceSegment > 19) {
            loadBalanceSegment = 19;
        }

        pBikeDetails->loadBalanceSegment = loadBalanceSegment;

        if (!AIIsPlayer(pCycle)) {
            gAIClass.loadBalanceSlots[loadBalanceSegment]++;
        }
    }
}

/*
================
AIDecideTurbo

Whether a computer rider uses its turbo: on a straight, with enough shield, and only when a player is in front of it
================
*/
void AIDecideTurbo(int cycle)
{
    sAIBikeDetails *pBikeDetails;
    sPlayerInput *pPreviousInput;
    sCycleClass *pCycleVar = &gCycleVar;
    bool goTurbo = false;
    int steerX;
    int absSteerX;
    sTeamDetails *pTeamDetails;

    pTeamDetails = AIGetTeamDetails(cycle);
    pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];
    pPreviousInput = pCycleVar->pCycles[cycle]->control.pPrevInput;

    steerX = pPreviousInput->steerX;
    absSteerX = steerX < 0 ? -steerX : steerX;

    if (!(pPreviousInput->response & (PLAYER_INPUT_AIRBRAKE_LEFT | PLAYER_INPUT_AIRBRAKE_RIGHT))) {
        if (absSteerX < pTeamDetails->turboAngle) {
            if ((int) pCycleVar->pCycles[cycle]->shield > pTeamDetails->turboMinShield * 10) {
                if (pBikeDetails->turboEnable) {
                    if (pBikeDetails->turboRandomDelay == 0) {
                        goTurbo = true;
                    }
                }
            }
        }
    }

    if (goTurbo == true) {
        int countPlayers = 0;
        f32 minPlayerDistanceLeft = 0.0f;
        int i;
        int playerCount;    // our name

        playerCount = AICountPlayers();

        if (playerCount > 0) {
            minPlayerDistanceLeft = FLT_MAX;

            for (i = 0; i < pCycleVar->numCycles; i++) {
                if (AIIsPlayer(pCycleVar->pCycles[i])) {
                    countPlayers++;

                    if (gAIClass.raceAIBikeDetails[i].distanceLeft < minPlayerDistanceLeft) {
                        minPlayerDistanceLeft = gAIClass.raceAIBikeDetails[i].distanceLeft;
                    }
                }

                if (countPlayers == playerCount) {
                    break;
                }
            }
        }

        if (pBikeDetails->distanceLeft < minPlayerDistanceLeft) {
            goTurbo = false;
        }
    }

    if (!goTurbo) {
        pBikeDetails->turboLength = pTeamDetails->turboDuration * 100;
    } else {
        if (pBikeDetails->turboLength == 0) {
            pBikeDetails->turboEnable = 0;
        }

        pPreviousInput->response = PLAYER_INPUT_TURBO;
    }

    if (pBikeDetails->turboRandomDelay == 0) {
        if (pBikeDetails->turboEnable) {
            pBikeDetails->turboEnable--;
        }
        if (pBikeDetails->turboLength) {
            pBikeDetails->turboLength--;
        }
    } else {
        pBikeDetails->turboRandomDelay--;
    }
}

/*
================
AISetThrust

The computer riders' throttle, air brakes and turbo. In the first moments of a race they wait a little, each one for another time, and get a boost
for it, as a player can
================
*/
void AISetThrust(int cycle)
{
    sAIBikeDetails *pBikeDetails;
    sPlayerInput *pPreviousInput;
    sCycleClass *pCycleVar = &gCycleVar;
    int thrustTime = 0;
    int avoidILT = false;
    f32 startTurbo = 1.8f;
    sTeamDetails *pTeamDetails;

    pTeamDetails = AIGetTeamDetails(cycle);

    pCycleVar->pCycles[cycle]->control.boostOverride = 0;

    if (gControlClass.disablePhysics == 1 || gCountDownTime != 0) {
        gAIClass.aIInput[cycle * 2].thrust = -127;
        gAIClass.aIInput[cycle * 2 + 1].thrust = -127;
        return;
    }

    pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];
    pPreviousInput = pCycleVar->pCycles[cycle]->control.pPrevInput;
    pPreviousInput->response = PLAYER_INPUT_DEFAULT;

    switch (cycle) {
    case 0:
    case 1:
        break;

    case 2:
        thrustTime = 3;
        break;

    case 3:
        startTurbo += 0.2f;
        thrustTime = 8;
        break;

    case 4:
        startTurbo += 0.5f;
        thrustTime = 45;
        break;

    case 5:
        startTurbo += 0.75f;
        thrustTime = 55;
        break;

    case 6:
        startTurbo += 1.0f;
        thrustTime = 70;
        break;

    case 7:
        startTurbo += 1.3f;
        thrustTime = 80;
        break;

    case 8:
        startTurbo += 1.6f;
        thrustTime = 110;
        break;

    case 9:
        startTurbo += 2.0f;
        thrustTime = 150;
        break;

    case 10:
        startTurbo += 2.5f;
        thrustTime = 200;
        break;

    case 11:
        startTurbo += 3.0f;
        thrustTime = 250;
        break;
    }

    if (pBikeDetails->ticksSinceRaceStart < thrustTime) {
        pPreviousInput->thrust = -127;
        pBikeDetails->ticksSinceRaceStart++;

        if (startTurbo > 0.0f) {
            pPreviousInput->response = PLAYER_INPUT_TURBO;
        }
        pCycleVar->pCycles[cycle]->control.boost = startTurbo;

        pBikeDetails->turboCounter = 255;
        pBikeDetails->turboStartFlag = 1;

        pCycleVar->pCycles[cycle]->shield = pTeamDetails->initialShield * 10;
        pCycleVar->pCycles[cycle]->ammo = pTeamDetails->initialAmmo * 10;
    } else {
        int thrust;
        u8 cutThrustAngle;
        int steerX;
        int absSteerX;

        pBikeDetails->turboStartFlag = 0;
        cutThrustAngle = pTeamDetails->cutThrustAngle;

        steerX = pCycleVar->pCycles[cycle]->control.pPrevInput->steerX;
        absSteerX = steerX < 0 ? -steerX : steerX;

        if (absSteerX > pTeamDetails->airBrakeAngle) {
            pBikeDetails->airBrakeLag = 10;
            pBikeDetails->steerXonAirBrake = steerX;
        }

        if (pBikeDetails->airBrakeLag) {
            if (steerX == 0) {
                pBikeDetails->airBrakeLag = 0;
            } else {
                if (steerX < 0) {
                    pPreviousInput->response = PLAYER_INPUT_AIRBRAKE_LEFT;
                } else {
                    pPreviousInput->response = PLAYER_INPUT_AIRBRAKE_RIGHT;
                }

                if ((steerX & 0x80) == (pBikeDetails->steerXonAirBrake & 0x80)) {
                    pBikeDetails->airBrakeLag--;
                } else {
                    pBikeDetails->airBrakeLag = 0;
                }
            }
        }

        AIDecideTurbo(cycle);

        thrust = -127;

        if (pBikeDetails->ticksSinceRaceStart >= 400) {
            thrust = -126;

            switch (gGameDataVar.players[0].engineNumber) {
            case 0:
            case 1:
            case 2:
            case 3:
                thrust = -123;
                break;

            case 4:
            case 5:
            case 6:
            case 7:
                thrust = -124;
                break;

            case 8:
            case 9:
            case 10:
            case 11:
                thrust = -125;
                break;

            case 12:
            case 13:
            case 14:
            case 15:
                break;

            default:
                thrust = -127;
                break;
            }
        }

        if (absSteerX > cutThrustAngle) {
            pBikeDetails->cutThrustLag = 100;
        }

        if (pBikeDetails->cutThrustLag) {
            thrust = 0;
            pBikeDetails->cutThrustLag--;
        }

        pPreviousInput->thrust = thrust;

        if (pBikeDetails->turboOvertake) {
            if (pCycleVar->pCycles[cycle]->shield > 50.0f) {
                pPreviousInput->response |= PLAYER_INPUT_TURBO;
                avoidILT = true;
            }

            pBikeDetails->turboOvertake--;
        }

        if (!avoidILT) {
            AIApplyNewILT(cycle);
        }
    }

    if (gAIClass.raceAIBikeDetails[cycle].player2SlowAI == 1) {
        pPreviousInput->thrust = 0;
        pPreviousInput->response = PLAYER_INPUT_DEFAULT;
    }
}

/*
================
AILapHandler

Notes in which quarter of the track a bike is. One that comes from the last quarter into the first has another lap behind it
================
*/
void AILapHandler(sAIBikeDetails *pBikeDetails, int cycle, tTime time)
{
    sAINode *pLastNode;
    u8 trackSegment;

    pLastNode = pBikeDetails->pLastNode;
    trackSegment = pLastNode->trackSegment;

    if ((pBikeDetails->trackSegment == 0 || pBikeDetails->trackSegment == 1) && trackSegment == 4) {
        pBikeDetails->lapNo++;
        RiderStatsUpdateLapCount(cycle, gAIClass.time);

        if (gGameVar.numLaps == gAIClass.raceAIBikeDetails[cycle].lapNo) {
            XGSfxLastLap(cycle);
        }

        if (gAIClass.raceAIBikeDetails[cycle].lapNo <= gGameVar.numLaps) {
            AILapEndUpdateNewILT(cycle);
        }
    }

    switch (pBikeDetails->trackSegment) {
    case 0:
    case 1:
        if (trackSegment == 4) {
            pBikeDetails->trackSegment = trackSegment;
        }
        break;

    default:
        if (pBikeDetails->trackSegment == trackSegment + 1) {
            pBikeDetails->trackSegment = trackSegment;
        }
        break;
    }
}

/*
================
AINormaliseLink

The direction from one point to another, with the length 1
================
*/
void AINormaliseLink(sVec3 *pVec1, sVec3 *pVec2, sVec3 *pNormalised)
{
    pNormalised->x = pVec2->x - pVec1->x;
    pNormalised->y = pVec2->y - pVec1->y;
    pNormalised->z = pVec2->z - pVec1->z;

    Vec3_Normalise(pNormalised);
}

/*
================
AICalcNormalisedNode2NodeVectors

Works out the direction from each node to those that follow it, and prepares the places beside the nodes
================
*/
void AICalcNormalisedNode2NodeVectors(void)
{
    int i;
    int j;
    sAINode *pAINodes;
    sVec3 normalised;
    int maxNode = 0;

    pAINodes = gAIClass.pAINodes;

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if (pAINodes[i].aiNode > maxNode) {
            maxNode = pAINodes[i].aiNode;
        }
    }

    maxNode++;

    MemBlockAllocLo((memHandle *) &gAIClass.pAINodesCalc, maxNode * sizeof(sAINodeCalc));

    for (i = 0; i < gAIClass.nodeCount; i++) {
        gAIClass.pAINodesCalc[i].aiNode = pAINodes[i].aiNode;
        gAIClass.pAINodesCalc[i].aiNodeIndex = i;

        if (!(pAINodes[i].flags & AINODE_GRID)) {
            for (j = 0; j < 4; j++) {
                sAINode *pLinkNode;

                pLinkNode = pAINodes[i].pForwardLinks[j];
                if (pLinkNode) {
                    AINormaliseLink(&pLinkNode->pos, &pAINodes[i].pos, &normalised);

                    gAIClass.pAINodesCalc[i].forwardLinkNormalisedVectors[j].x = normalised.x;
                    gAIClass.pAINodesCalc[i].forwardLinkNormalisedVectors[j].y = normalised.y;
                    gAIClass.pAINodesCalc[i].forwardLinkNormalisedVectors[j].z = normalised.z;
                }
            }
        }
    }

    AICycleWidthSpreadPrepare();
}

/*
================
InitTrackSeqments

Gives each node the number of its quarter of the track, from 4 behind the start to 1 in front of the end
================
*/
void InitTrackSeqments(void)
{
    int i;
    f32 segmentLength;
    sAINode *pAINodes;

    pAINodes = gAIClass.pAINodes;
    segmentLength = 4.0f;
    segmentLength = gAIClass.trackLength / segmentLength;

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if (!(pAINodes[i].flags & AINODE_GRID)) {
            int trackSegment;

            trackSegment = (int) (pAINodes[i].distance2End / segmentLength) + 1;

            if (trackSegment > 4) {
                trackSegment = 4;
            }

            pAINodes[i].trackSegment = trackSegment;
        }
    }
}

/*
================
AIFindPlayerNodes

Looks for nothing and returns false
================
*/
bool AIFindPlayerNodes(int cycle, sAIBikeDetails *pBikeDetails)
{
    return false;
}

/*
================
AIPreparePlayerTimeout

Has a player's bike roll out without thrust once the computer has taken it over
================
*/
void AIPreparePlayerTimeout(int cycle)
{
    gAIClass.raceAIBikeDetails[cycle].player2SlowAI = 1;
}

/*
================
AITakeControlOfPlayer

Makes a player's bike one of the computer's: its inputs, its weapons, and a way for it
================
*/
void AITakeControlOfPlayer(int cycle, tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sCycle *pCycle;

    pCycle = pCycleVar->pCycles[cycle];

    if (pCycle->type != CYCLE_TYPE_AI) {
        eCycleType oldType = pCycle->type;    // our name

        pCycle->type = CYCLE_TYPE_AI;
        WeaponTypeChangeAll(cycle, oldType);

        pCycle->task.pFnCallback = CycleDefaultControl;

        pCycle->control.pCurrInput = &gAIClass.aIInput[cycle * 2];
        pCycle->control.pPrevInput = &gAIClass.aIInput[cycle * 2 + 1];

        gAIClass.raceAIBikeDetails[cycle].pTargetNode[0] = gAIClass.raceAIBikeDetails[cycle].pLastNode->pForwardLinks[0];
        gAIClass.raceAIBikeDetails[cycle].aiTakenControl = 1;

        XGSfxSonicTerm(&pCycle->sfxSonic);
        PlayerWepFreeAll(pCycle->cycleNum);
        pCycle->jumpState = JUMP_ALLOWED;
    }

    gAIClass.raceAIBikeDetails[cycle].lapStartTime = gAIClass.time;
}

/*
================
AIUpdateMovingAverageSpeed

Works out the average of the last 20 speeds of a bike
================
*/
void AIUpdateMovingAverageSpeed(int cycle)
{
    sAIBikeDetails *pBikeDetails;
    f32 speedTotal = 0.0f;
    int i;

    pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];

    for (i = 19; i > 0; i--) {
        pBikeDetails->movingAverageSpeedSamples[i] = pBikeDetails->movingAverageSpeedSamples[i - 1];
        speedTotal += pBikeDetails->movingAverageSpeedSamples[i];
    }

    pBikeDetails->movingAverageSpeedSamples[0] = gCycleVar.pCycles[cycle]->control.speed;
    speedTotal += gCycleVar.pCycles[cycle]->control.speed;

    pBikeDetails->movingAverageSpeed = speedTotal * gAIClass.invSpeedSamples;
}

/*
================
AICycleKill

Counts a bike that was destroyed, and works out the places again. Returns how many players are left
================
*/
int AICycleKill(int cycle)
{
    sAIBikeDetails *pBikeDetails = &gAIClass.raceAIBikeDetails[cycle];
    int i;
    int playerBikeCount = 0;

    pBikeDetails->deadOrder = gAIClass.deadCycleCount + 1;
    gAIClass.deadCycleCount++;

    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (!CycleIsDyingOrDead(gCycleVar.pCycles[i])) {
            playerBikeCount += AIIsPlayer(gCycleVar.pCycles[i]);
        }
    }

    if (gGameVar.raceType == RACE_TYPE_DEATHMATCH) {
        AIDeathmatchCalcRacePos();
    } else {
        AICalcRacePos();
    }

    return playerBikeCount;
}

/*
================
AICycleWidthSpreadPrepare

Works out the places beside the nodes that have the flag AINODE_SPREAD: 1, 2 and 3 to the left and to the right
================
*/
void AICycleWidthSpreadPrepare(void)
{
    int i;
    int j;
    sAINode *pAINodes;
    sAINodeSpreadData *pSpreadData;
    int spreadCount = 0;

    pAINodes = gAIClass.pAINodes;

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if (pAINodes[i].flags & AINODE_SPREAD) {
            spreadCount++;
        }
    }

    if (spreadCount == 0) {
        spreadCount++;
    }

    MemBlockAllocLo((memHandle *) &gAIClass.pSpreadData, spreadCount * sizeof(sAINodeSpreadData));

    pSpreadData = gAIClass.pSpreadData;

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if (pAINodes[i].flags & AINODE_SPREAD) {
            sVec3 nodePos;
            sVec3 spreadPos;
            int node;

            spreadPos.y = 0.0f;
            spreadPos.z = 0.0f;

            node = pAINodes[i].aiNode;

            gAIClass.pAINodesCalc[node].pSpreadData = pSpreadData;

            nodePos.x = pAINodes[i].pos.x;
            nodePos.y = pAINodes[i].pos.y;
            nodePos.z = pAINodes[i].pos.z;

            for (j = -3; j < 4; j++) {
                int spreadIndex;
                sVec3 spreadPosRot;

                if (j == 0) {
                    continue;
                }

                spreadIndex = j + 3;
                if (j > 0) {
                    spreadIndex--;
                }

                spreadPos.x = (f32) j;
                Vec3_MulMat(&spreadPosRot, &spreadPos, &pAINodes[i].orientation);

                gAIClass.pAINodesCalc[node].pSpreadData->spreadDataEntries[spreadIndex].pos.x = spreadPosRot.x + nodePos.x;
                gAIClass.pAINodesCalc[node].pSpreadData->spreadDataEntries[spreadIndex].pos.y = spreadPosRot.y + nodePos.y;
                gAIClass.pAINodesCalc[node].pSpreadData->spreadDataEntries[spreadIndex].pos.z = spreadPosRot.z + nodePos.z;
            }

            pSpreadData++;
        }
    }
}

/*
================
AILocateOvertakingCycles

Where the bikes are that come from behind and are closer than checkDistance. 100 is the distance of all others
================
*/
void AILocateOvertakingCycles(int cycle, f32 checkDistance)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sCycle *pCycle;
    sAIOvertakeInfo *pOTInfo;
    int thisRacePos;
    sVec3 distances;
    int i;

    pCycle = pCycleVar->pCycles[cycle];
    pOTInfo = &gAIClass.overtakeInfo[cycle];
    thisRacePos = gAIClass.raceAIBikeDetails[cycle].racePos;

    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (i == cycle) {
            pOTInfo->bikeDistance[i] = 100.0f;
        } else if (CycleIsDyingOrDead(pCycleVar->pCycles[i])) {
            pOTInfo->bikeDistance[i] = 100.0f;
        } else if (gAIClass.raceAIBikeDetails[i].racePos < thisRacePos) {
            pOTInfo->bikeDistance[i] = 100.0f;
        } else if (gAIClass.raceAIBikeDetails[cycle].bike2bikeDistance[i] > checkDistance) {
            pOTInfo->bikeDistance[i] = 100.0f;
        } else {
            AIGetRelativePos(&pCycle->control.matrix, &pCycle->control.position, &pCycleVar->pCycles[i]->control.position, &distances);

            if (distances.z < -checkDistance) {
                pOTInfo->bikeDistance[i] = 100.0f;
            } else {
                pOTInfo->bikeDistance[i] = distances.z;
                pOTInfo->bikeAngle[i]
                        = AIGetObj2ObjAngleY(&pCycle->control.matrix, &pCycle->control.position, &pCycleVar->pCycles[i]->control.position);
            }
        }
    }
}

/*
================
AIGetPlayerDistance

How far the nearest player is from a bike
================
*/
static inline f32 AIGetPlayerDistance(int cycle) // our name
{
    int i;
    f32 distance = FLT_MAX;

    for (i = 0; i < 2; i++) {
        if (gCycleVar.pCycles[i]) {
            if (gCycleVar.pCycles[i]->type != CYCLE_TYPE_AI) {
                if (gAIClass.raceAIBikeDetails[cycle].bike2bikeDistance[i] < distance) {
                    distance = gAIClass.raceAIBikeDetails[cycle].bike2bikeDistance[i];
                }
            }
        }
    }

    return distance;
}

/*
================
AIGetFirstLapILTChange

By how much a computer rider's first lap shall be shorter than its others, in milliseconds
================
*/
static inline u32 AIGetFirstLapILTChange(int cycle) // our name
{
    u32 changeILT = 0;

    switch (cycle) {
    case 11:
        changeILT = 13000;
        break;
    case 10:
        changeILT = 12500;
        break;
    case 9:
        changeILT = 12000;
        break;
    case 8:
        changeILT = 11500;
        break;
    case 7:
        changeILT = 11000;
        break;
    case 6:
        changeILT = 10500;
        break;
    case 5:
        changeILT = 10000;
        break;
    case 4:
        changeILT = 9500;
        break;
    case 3:
        changeILT = 9000;
        break;
    case 2:
        changeILT = 8500;
        break;
    case 1:
        changeILT = 8000;
        break;
    case 0:
        changeILT = 7500;
        break;
    }

    return changeILT;
}

/*
================
AIAdjustILTForPlayers

Makes the time for a lap longer by the class of the players' best engine: half a second for each of its four steps
================
*/
static inline u32 AIAdjustILTForPlayers(u32 idealLapTime) // our name
{
    int i;
    int engineType = 0;

    for (i = 0; i < 2; i++) {
        if (gGameDataVar.players[i].engineNumber > engineType) {
            engineType = gGameDataVar.players[i].engineNumber;
        }
    }

    if (engineType == 19) {
        idealLapTime = 15000;
    } else {
        idealLapTime += engineType % 4 * 500;
    }

    return idealLapTime;
}

/*
================
AILapEndUpdateNewILT

Sets the time in which a computer rider shall do its next lap: from the level's table, by the engines of the players and the rider's number. The
first lap may take less
================
*/
void AILapEndUpdateNewILT(int cycle)
{
    u32 idealLapTime;
    int iltEntry;
    int engineTypes[2];
    int ii;
    int engineType;
    sAILapTime *pIdealLapTimes = gLevelVar.pLevelRes->pIdealLapTimes;
    int lap;

    for (ii = 0; ii < 2; ii++) {
        engineTypes[ii] = 0;
    }

    for (ii = 0; ii < gGameVar.numPlayers; ii++) {
        engineTypes[ii] = gGameDataVar.players[ii].engineNumber;
    }

    engineType = AIGetEngineType(cycle, gGameVar.numPlayers, engineTypes);

    if (engineType != 19) {
        iltEntry = engineType * 12 + (11 - cycle);
        idealLapTime = (pIdealLapTimes[iltEntry].minutes * 60 + pIdealLapTimes[iltEntry].seconds) * 1000;
        idealLapTime = AIAdjustILTForPlayers(idealLapTime);

        lap = gAIClass.raceAIBikeDetails[cycle].lapNo;
        if (lap == 1) {
            idealLapTime -= AIGetFirstLapILTChange(cycle);
        }
    } else {
        idealLapTime = AIAdjustILTForPlayers(0);
    }

    gAIClass.raceAIBikeDetails[cycle].idealLapTime = idealLapTime;
    gAIClass.raceAIBikeDetails[cycle].lapStartTime = gAIClass.time;
}

/*
================
AIChangeSpeed

Makes a computer rider faster with the option 1, by its turbo or a boost, and slower with -1. It doesn't change from one to the other more often
than every 150 steps
================
*/
static inline void AIChangeSpeed(int cycle, u32 option) // our name
{
    sPlayerInput *pPreviousInput;

    if (gAIClass.raceAIBikeDetails[cycle].turboNoPulse) {
        gAIClass.raceAIBikeDetails[cycle].turboNoPulse--;
        option = gAIClass.raceAIBikeDetails[cycle].turboLastStatus;
    } else if (gAIClass.raceAIBikeDetails[cycle].turboLastStatus != option) {
        gAIClass.raceAIBikeDetails[cycle].turboNoPulse = 150;
        gAIClass.raceAIBikeDetails[cycle].turboLastStatus = option;
    }

    pPreviousInput = gCycleVar.pCycles[cycle]->control.pPrevInput;

    switch (option) {
    case 1:
        pPreviousInput->thrust = -127;

        if (!(pPreviousInput->response & PLAYER_INPUT_TURBO)) {
            sTeamDetails *pTeamDetails;

            pTeamDetails = AIGetTeamDetails(cycle);

            if (AIGetPlayerDistance(cycle) < 50.0f) {
                if ((int) gCycleVar.pCycles[cycle]->shield < pTeamDetails->minCheatTurboShield) {
                    if (gCycleVar.pCycles[cycle]->bBoost == true) {
                        gCycleVar.pCycles[cycle]->control.boost = 0.4f;
                    }
                } else {
                    pPreviousInput->response |= PLAYER_INPUT_TURBO;
                    gAIClass.raceAIBikeDetails[cycle].turboLastStatus = option;
                }
            } else {
                if (gCycleVar.pCycles[cycle]->bBoost == true) {
                    gCycleVar.pCycles[cycle]->control.boost = 0.4f;
                }
            }
        }

        if ((pPreviousInput->response & (PLAYER_INPUT_AIRBRAKE_LEFT | PLAYER_INPUT_AIRBRAKE_RIGHT))
                == (PLAYER_INPUT_AIRBRAKE_LEFT | PLAYER_INPUT_AIRBRAKE_RIGHT)) {
            pPreviousInput->response &= ~(PLAYER_INPUT_AIRBRAKE_LEFT | PLAYER_INPUT_AIRBRAKE_RIGHT);
        }
        break;

    case -1:
        pPreviousInput->thrust = -96;

        if (pPreviousInput->response & PLAYER_INPUT_TURBO || gCycleVar.pCycles[cycle]->control.boost > 0.0f) {
            pPreviousInput->response &= ~PLAYER_INPUT_TURBO;
            gCycleVar.pCycles[cycle]->control.boost = 0.0f;
        }

        gAIClass.raceAIBikeDetails[cycle].turboLastStatus = option;
        break;
    }
}

/*
================
AIApplyNewILT

Lets a computer rider go faster or slower, so that it does its lap in the time that was set for it
================
*/
void AIApplyNewILT(int cycle)
{
    int lap;

    lap = gAIClass.raceAIBikeDetails[cycle].lapNo - 1;

    if (lap >= 0) {
        u32 idealLapTime;
        tTime time;
        u32 lapStartTime;
        u32 lapDuration;
        s32 timeLeft;
        f32 speedReq = 0.0f;
        f32 currentSpeed;

        idealLapTime = gAIClass.raceAIBikeDetails[cycle].idealLapTime;
        time = gAIClass.time;

        lapStartTime = gRiderStatsVar.riderStats[cycle].lapTimes[lap];
        if (lap > 0 && lapStartTime == 0) {
            lapStartTime = gAIClass.raceAIBikeDetails[cycle].lapStartTime;
        }

        lapDuration = time - lapStartTime;
        timeLeft = idealLapTime - lapDuration;

        if (timeLeft > 0) {
            speedReq = gAIClass.raceAIBikeDetails[cycle].distanceLeft * 10.0f / timeLeft;
        }

        currentSpeed = gCycleVar.pCycles[cycle]->control.speed;

        if (currentSpeed < speedReq || timeLeft <= 0) {
            AIChangeSpeed(cycle, 1);
        } else if (currentSpeed > speedReq) {
            AIChangeSpeed(cycle, -1);
        }
    }
}
