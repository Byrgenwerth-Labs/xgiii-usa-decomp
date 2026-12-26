// AICycleAntiBlocking (XG3/src/AI.c, 960 bytes): 28 of 240 instructions differ, only by registers
//
// OPEN: the original keeps the high half of gCycleVar's address in $s7 and pCycle in $fp (15A774 lui s7,gCycleVar; 15A7CC lw fp,0(v0)), ours the other way round, and so the saves of the registers at the start differ, too.
// Every other instruction and all recorded variables and blocks agree. The compiler gives out registers by uses and length of life: 7 uses over 156 instructions for the address against 6 over 133 for pCycle (0.0897 to 0.0902). One instruction more
// in pCycle's life behind the loops of AIGetBikeBehind would turn it round, one that leaves no code. Tried, about 60 forms: pCycle set in its declaration, behind blockingDetail or NULL first; blockAngle and targetBike set at other places or twice;
// a local for the bike behind, for its distance, for the speed; gCycleVar for one or all of pCycleVar's uses; the conditions joined, nested or turned round; AIIsPlayer in five and AIGetBikeBehind in nine forms (the other functions with them still match).
// `if (AIIsPlayer(...) == true)` gives the original's registers, but three instructions too many.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "xg3/inc/ai.h"

/*
================
AICycleAntiBlocking

How much a computer rider steers into the way of a player of another team who is close behind it
================
*/
f32 AICycleAntiBlocking(int cycle)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sVec3 distances;
    sCycle *pCycle;
    f32 blockAngle = 0.0f;
    int targetBike;

    pCycle = pCycleVar->pCycles[cycle];
    gAIClass.raceAIBikeDetails[cycle].blockingDetail = 0;

    targetBike = AIGetBikeBehind(cycle);
    if (targetBike != -1) {
        if (AIIsPlayer(pCycleVar->pCycles[targetBike])) {
            if (pCycleVar->pCycles[targetBike]->team != pCycleVar->pCycles[cycle]->team) {
                AIGetRelativePos(&pCycle->control.matrix, &pCycle->control.position, &pCycleVar->pCycles[targetBike]->control.position, &distances);

                if (distances.z > pCycle->control.speed * -8.0f && distances.z < 0.0f) {
                    if (distances.x < -0.5f) {
                        blockAngle = -distances.x * 0.01f;
                        gAIClass.raceAIBikeDetails[cycle].blockingDetail = 1;
                    } else if (distances.x > 0.5f) {
                        blockAngle = distances.x * 0.01f;
                        gAIClass.raceAIBikeDetails[cycle].blockingDetail = 3;
                    } else {
                        gAIClass.raceAIBikeDetails[cycle].blockingDetail = 2;
                    }
                }
            }
        }
    }

    return -blockAngle;
}
