// ai.h -- short functions of the computer riders: who is a player, the way between two nodes, the order of the race, engines and teams

#ifndef AI_H
#define AI_H

/*
================
AIIsPlayer

Whether a bike belongs to a player
================
*/
static inline bool AIIsPlayer(sCycle *pCycle) // our name
{
    if (pCycle) {
        switch (pCycle->type) {
        case CYCLE_TYPE_PLAYER1:
        case CYCLE_TYPE_PLAYER2:
        case CYCLE_TYPE_PLAYER3:
        case CYCLE_TYPE_PLAYER4:
            return true;
        }
    }

    return false;
}

/*
================
AIGetDistanceAlongLink

How far a point has come on the straight line from one node to the next
================
*/
static inline f32 AIGetDistanceAlongLink(sAINode *pTargetNode, sAINode *pLastNode, sVec3 *pObjPos) // our name
{
    sVec3 tlVec;
    sVec3 olVec;

    tlVec.x = pTargetNode->pos.x - pLastNode->pos.x;
    tlVec.y = pTargetNode->pos.y - pLastNode->pos.y;
    tlVec.z = pTargetNode->pos.z - pLastNode->pos.z;
    Vec3_Normalise(&tlVec);

    olVec.x = pObjPos->x - pLastNode->pos.x;
    olVec.y = pObjPos->y - pLastNode->pos.y;
    olVec.z = pObjPos->z - pLastNode->pos.z;

    return fabsf(Vec3_Dot(&tlVec, &olVec));
}

/*
================
AIGetDistanceToNode

How far a point between two nodes still has to go to the second one
================
*/
static inline f32 AIGetDistanceToNode(sAINode *pTargetNode, sAINode *pLastNode, sVec3 *pObjPos) // our name
{
    f32 distanceAlong;
    f32 distanceBetween;

    distanceAlong = AIGetDistanceAlongLink(pTargetNode, pLastNode, pObjPos);
    distanceBetween = pLastNode->distance2End - pTargetNode->distance2End;

    return distanceBetween - distanceAlong;
}

/*
================
AIGetDistance2End

How far a bike still has to go to the end of the lap, by the longest of the ways from its last node
================
*/
static inline f32 AIGetDistance2End(int cycle) // our name
{
    sCycleClass *pCycleVar = &gCycleVar;
    sAINode *pTargetNode;
    sAINode *pLastNode;
    f32 distance2End = 0.0f;
    f32 distance;
    int i;

    pLastNode = gAIClass.raceAIBikeDetails[cycle].pLastNode;

    for (i = 0; i < 4; i++) {
        pTargetNode = gAIClass.raceAIBikeDetails[cycle].pTargetNode[i];

        if (pTargetNode) {
            distance = AIGetDistanceToNode(pTargetNode, pLastNode, &pCycleVar->pCycles[cycle]->control.position);

            if (pTargetNode->distance2End + distance > distance2End) {
                distance2End = pTargetNode->distance2End + distance;
            }
        }
    }

    return distance2End;
}

/*
================
AIGetBikeInFront

The next living bike in front of another one, or -1
================
*/
static inline int AIGetBikeInFront(int thisBike) // our name
{
    int i;
    int thisPos;
    int frontPos;
    int targetBike = -1;
    int dead = true;
    int liveBikeCount;

    thisPos = gAIClass.raceAIBikeDetails[thisBike].racePos;
    frontPos = thisPos - 1;

    liveBikeCount = gCycleVar.numCycles;
    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (CycleIsDyingOrDead(gCycleVar.pCycles[i])) {
            liveBikeCount--;
        }
    }

    if (liveBikeCount > 0) {
        while (dead == true) {
            dead = false;

            if (frontPos < 1) {
                frontPos = gCycleVar.numCycles;
            }

            for (i = 0; i < gCycleVar.numCycles; i++) {
                if (gAIClass.raceAIBikeDetails[i].racePos == frontPos) {
                    if (gCycleVar.pCycles[i]->gameFlow.bIsDead) {
                        dead = true;
                        frontPos--;
                    }
                }
            }
        }

        if (frontPos != thisPos) {
            for (i = 0; i < gCycleVar.numCycles; i++) {
                if (i != thisBike) {
                    if (gAIClass.raceAIBikeDetails[i].racePos == frontPos) {
                        targetBike = i;
                        break;
                    }
                }
            }
        }
    }

    return targetBike;
}

/*
================
AIGetBikeBehind

The next living bike behind another one, or -1
================
*/
static inline int AIGetBikeBehind(int thisBike) // our name
{
    int i;
    int thisPos;
    int backPos;
    int targetBike = -1;
    int dead = true;
    int liveBikeCount;

    thisPos = gAIClass.raceAIBikeDetails[thisBike].racePos;
    backPos = thisPos + 1;

    liveBikeCount = gCycleVar.numCycles;
    for (i = 0; i < gCycleVar.numCycles; i++) {
        if (CycleIsDyingOrDead(gCycleVar.pCycles[i])) {
            liveBikeCount--;
        }
    }

    if (liveBikeCount > 0) {
        while (dead == true) {
            dead = false;

            if (backPos > 12) {
                backPos = 1;
            }

            for (i = 0; i < gCycleVar.numCycles; i++) {
                if (gAIClass.raceAIBikeDetails[i].racePos == backPos) {
                    if (gCycleVar.pCycles[i]->gameFlow.bIsDead) {
                        dead = true;
                        backPos++;
                    }
                }
            }
        }

        if (backPos != thisPos) {
            for (i = 0; i < gCycleVar.numCycles; i++) {
                if (i != thisBike) {
                    if (gAIClass.raceAIBikeDetails[i].racePos == backPos) {
                        targetBike = i;
                        break;
                    }
                }
            }
        }
    }

    return targetBike;
}

/*
================
AIGetRelativePos

Where a point is, seen from an object: to its side, above it and in front of it
================
*/
static inline void AIGetRelativePos(sMat33 *pObject1mat, sVec3 *pObject1Pos, sVec3 *pObject2Pos, sVec3 *pRelative) // our name
{
    sVec3 v2;

    v2.x = pObject2Pos->x - pObject1Pos->x;
    v2.y = pObject2Pos->y - pObject1Pos->y;
    v2.z = pObject2Pos->z - pObject1Pos->z;

    Vec3_MulMatTransp(pRelative, &v2, pObject1mat);
}

/*
================
AINodeGetFlaggedNode

The first node that has a flag, or NULL
================
*/
static inline sAINode *AINodeGetFlaggedNode(u32 flags) // our name
{
    int i;
    sAINode *pAINodes;
    sAINode *pAINodeFound = NULL;

    pAINodes = gAIClass.pAINodes;

    for (i = 0; i < gAIClass.nodeCount; i++) {
        if ((pAINodes[i].flags & flags) == flags) {
            pAINodeFound = &pAINodes[i];
            break;
        }
    }

    return pAINodeFound;
}

/*
================
AICountPlayers

How many of the bikes belong to players
================
*/
static inline int AICountPlayers(void) // our name
{
    int i;
    int count = 0;
    sCycleClass *pCycleVar = &gCycleVar;

    for (i = 0; i < pCycleVar->numCycles; i++) {
        count += AIIsPlayer(pCycleVar->pCycles[i]);
    }

    return count;
}

/*
================
AICountPlayersAlive

How many of the players' bikes are still running
================
*/
static inline int AICountPlayersAlive(void) // our name
{
    int i;
    int count = 0;
    sCycleClass *pCycleVar = &gCycleVar;

    for (i = 0; i < pCycleVar->numCycles; i++) {
        if (!CycleIsDyingOrDead(pCycleVar->pCycles[i])) {
            if (AIIsPlayer(pCycleVar->pCycles[i])) {
                count++;
            }
        }
    }

    return count;
}

/*
================
AIGetEngineType

Which engine a computer rider gets, so that the riders are about as fast as the players: each one gets that of one of the players. pEngineTypes has
the players' engines, and is lost. The first riders get the weaker ones
================
*/
static inline int AIGetEngineType(int cycle, int numPlayers, int *pEngineTypes) // our name
{
    int engineType = 0;
    int engineTypes[2];
    int i;
    int j;

    for (i = 0; i < 2; i++) {
        int biggestEngine = -1;
        int engine = -1;

        for (j = 0; j < 2; j++) {
            if (pEngineTypes[j] > biggestEngine) {
                biggestEngine = pEngineTypes[j];
                engine = j;
            }
        }

        engineTypes[i] = biggestEngine;
        pEngineTypes[engine] = -1;
    }

    switch (numPlayers) {
    case 0:
        engineType = 0;
        break;

    case 1:
        engineType = engineTypes[0];
        break;

    case 2:
        if (cycle > 7) {
            engineType = engineTypes[0];
        } else {
            engineType = engineTypes[1];
        }
        break;

    case 3:
        if (cycle > 8) {
            engineType = engineTypes[0];
        } else if (cycle > 5) {
            engineType = engineTypes[1];
        } else {
            engineType = engineTypes[2];
        }
        break;

    case 4:
        engineType = engineTypes[(11 - cycle) / 2];
        break;
    }

    if (engineType < 0) {
        engineType = 0;
    }

    if (engineType > 15 && engineType != 19) {
        engineType = 15;
    }

    return engineType;
}

/*
================
AINodeGetPos

Where a bike shall pass a node: in its middle, or at one of the six other places when the node lets the bikes spread
================
*/
static inline sVec3 *AINodeGetPos(sAINode *pAINode, int cycle) // our name
{
    if (!(pAINode->flags & AINODE_SPREAD)) {
        return &pAINode->pos;
    } else {
        int spreadPos;

        spreadPos = gAIClass.raceAIBikeDetails[cycle].spreadPos;

        if (spreadPos == 3) {
            return &pAINode->pos;
        } else {
            // the middle has no entry of its own
            if (spreadPos > 3) {
                spreadPos--;
            }

            return &gAIClass.pAINodesCalc[pAINode->aiNode].pSpreadData->spreadDataEntries[spreadPos].pos;
        }
    }
}

/*
================
AIGetTeamDetails

How the riders of a bike's team drive
================
*/
static inline sTeamDetails *AIGetTeamDetails(int cycle) // our name
{
    int team;

    team = gCycleVar.pCycles[cycle]->team;

    return &gAIClass.pTeamDetails[team];
}

/*
================
AINormaliseX

Divides the x of a vector by its length, and leaves the rest
================
*/
static inline void AINormaliseX(sVec3 *pV) // our name
{
    f32 len = Vec3_Len(pV);

    if (len > 0.0f) {
        pV->x *= Math_Inv(len);
    }
}

/*
================
AINormaliseXZ

Divides the x and the z of a vector by its length, and leaves the y
================
*/
static inline void AINormaliseXZ(sVec3 *pV) // our name
{
    f32 len = Vec3_Len(pV);

    if (len > 0.0f) {
        f32 invLen = Math_Inv(len);

        pV->x *= invLen;
        pV->z *= invLen;
    }
}

#endif
