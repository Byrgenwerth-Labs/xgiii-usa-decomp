// PlayerWepFreeAll (XG3/src/PLAYERWEP.c, 0x0012B818, 576 bytes)
//
// OPEN: 58 of 144 instructions differ. The code does the same, but the compiler keeps values in registers here that the original loads again each time: pWep->type (0x12B8B8 and 0x12B92C, also on the way without a call between
// them), pNext in the walk to the last weapon (0x12B870 and 0x12B874), numWeapons in the loop over the shots, and pWep->pPrev, which it reads before that loop.
// The original has &gCycleVar and &gWeaponVar shared, so that step of the compiler (gcse) ran, only without the loads. With -fno-gcse the loop over the shots comes out nearly as in the original, but the addresses don't.
// pWeaponVars is a guess that brought it from 68 to 58; it leaves a record that the original doesn't have.
// Tried without success: the walk as while, for and do, with pWep alone, with pWep2 or pList beside it, set before or after it (58 to 69); pChild set in the for or in front of it (68); the type read from pWep or from
// pParentPlayerwep (68); gCycleVar or pCycleVar in all places (89, 90); pWeaponVars at the top (102); a condition that is never true in the walk (58) or in each loop (93), after readMpeg; pWep2 for pWep at the second type (58).

#include "common.h"

/*
================
PlayerWepFreeAll

Takes all weapons away from a bike, from the last to the first: their sounds stop, their locks and nodes are given back, and what they have fired ends
================
*/
void PlayerWepFreeAll(s32 cycle)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sPlayerWep *pList;
    s32 ct;
    sWeapon *pChild;
    sWeaponClass *pWeaponVars;

    pList = pCycleVar->pCycles[cycle]->pWeaponList;

    if (pList) {
        sPlayerWep *pWep = pList;
        sPlayerWep *pWep2;

        while (pWep->pNext) {
            pWep2 = pWep;
            pWep = pWep2->pNext;
        }

        while (pWep) {
            if (pWep->taskValid) {
                TaskDelete(&pWep->task);
            }

            PlayerWepStop(pWep, 1, 0);

            if (pWep->type == 4) {
                if (gCycleVar.pCycles[pWep->owner]->lockon.lockedOnToHim != -1) {
                    sCycle *pTarget = gCycleVar.pCycles[pWep->target];

                    PlayerWepRemoveLock(pTarget->cycleNum, gCycleVar.pCycles[pWep->owner]->cycleNum);
                    PlayerWepLockonReset(pWep);

                    gCycleVar.pCycles[pWep->owner]->lockon.lockedOnToHim = -1;
                    pWep->target = -1;
                }
            }

            if (pWep->type == 10) {
                if (gCycleVar.pCycles[pWep->owner]->pCurWeapon->type == pWep->type) {
                    sSkeletonNode *pNode;

                    pNode = SkeletonFindNodeByTag(gCycleVar.pCycles[pWep->owner]->pSkeleton, 44);

                    if (pNode->flags & 0x4000) {
                        SkeletonNodeUnlock(pNode);
                    }
                }
            }

            pWeaponVars = &gWeaponVar;

            for (ct = 0, pChild = pWeaponVars->pList; ct < pWeaponVars->numWeapons; ct++) {
                if (pChild) {
                    if (pChild->pParentPlayerwep == pWep) {
                        if (pChild->pParentPlayerwep->type != 2 && pChild->pParentPlayerwep->type != 4) {
                            pChild->timeWhenEnds = 0;
                        }
                    }

                    pChild = pChild->pNext;
                }
            }

            pWep2 = pWep->pPrev;

            pCycleVar->pCycles[cycle]->weaponCnt--;

            MemFragDelete(gPlayerWepVar.pPool, pWep);

            pWep = pWep2;
        }
    }

    pCycleVar->pCycles[cycle]->pWeaponList = NULL;
    pCycleVar->pCycles[cycle]->pCurWeapon = NULL;
}
