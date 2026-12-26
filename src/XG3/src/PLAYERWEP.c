// PLAYERWEP.c -- the weapons that a bike carries: list, ammunition, firing, lock on a target, and the equipment of the start

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"

sPlayerWepClass gPlayerWepVar;

/*
================
PlayerWepInit

Creates the memory pool for the weapons that bikes carry
================
*/
void PlayerWepInit(void)
{
    gPlayerWepVar.pPool = NULL;
    MemFragPoolCreate(&gPlayerWepVar.pPool, 11, 132, sizeof(sPlayerWep), 0);
}

/*
================
PlayerWepTerm

Takes all weapons away from all bikes and gives the pool back
================
*/
void PlayerWepTerm(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        PlayerWepFreeAll(ct);
    }

    MemFragPoolDelete(&gPlayerWepVar.pPool);
}

/*
================
PlayerWepInitCycle

A bike begins without weapons
================
*/
void PlayerWepInitCycle(s32 cycleNum)
{
    sCycleClass *pCycleVar = &gCycleVar;

    pCycleVar->pCycles[cycleNum]->pWeaponList = NULL;
    pCycleVar->pCycles[cycleNum]->pCurWeapon = NULL;
    pCycleVar->pCycles[cycleNum]->weaponCnt = 0;
}

/*
================
PlayerWepItemInitCycle

Resets the equipment of a bike. Each of the four items begins with a bit more than its basic value
================
*/
void PlayerWepItemInitCycle(sPlayerItem *pItems)
{
    s32 ct;

    for (ct = 0; ct < 4; ct++, pItems++) {
        pItems->level = 0;

        switch (ct) {
        case PLAYERITEM_AMMO_MAX:
            pItems->val = pItems->pEquipData->Level * 1.5;
            break;

        case PLAYERITEM_AMMO_CHARGE:
            pItems->val = pItems->pEquipData->Level * 1.55;
            break;

        case PLAYERITEM_SHIELD_CHARGE:
            pItems->val = pItems->pEquipData->Level * 1.4;
            break;

        case PLAYERITEM_SHIELD_MAX:
            pItems->val = pItems->pEquipData->Level * 1.2;
            break;

        default:
            pItems->val = pItems->pEquipData->Level;
            break;
        }
    }
}

/*
================
PlayerWepInitLocks

A bike is locked on to nobody, and nobody to it. The effects and sounds of all locks end
================
*/
void PlayerWepInitLocks(sPlayerWepLocks *pLocks)
{
    pLocks->lockedOnToHim = -1;
    pLocks->pLockedOnToHimWeapon = NULL;
    pLocks->lockedOnToHimHandle = -1;
    pLocks->lockedOnToMeHandle = -1;
    pLocks->lockedOnToMeFired = 0;
    pLocks->lockedOnToMe1 = -1;
    pLocks->lockedOnToMe2 = -1;
    pLocks->pLockedOnToMeWeapon1 = NULL;
    pLocks->pLockedOnToMeWeapon2 = NULL;
    pLocks->lockedOnVfx = 0;

    PlayerWepLockonResetVfx();
    PlayerWepLockonResetSfx();
}

/*
================
PlayerWepItemAdd

Gives a bike one of the four items of equipment. pItem is the item's own place, not the start of the list
================
*/
void PlayerWepItemAdd(sPlayerItem *pItem, s32 item, s32 level)
{
    sWeaponResource *pBothTables = gLevelVar.pLevelRes->pWeaponDetails;
    sEquipmentData *pEquipmentTable = pBothTables->pEquipment;

    pItem->level = level;

    switch (item) {
    case PLAYERITEM_AMMO_MAX:
        pItem->val = pEquipmentTable[15].Level * 1.5;
        break;

    case PLAYERITEM_SHIELD_CHARGE:
        pItem->val = pEquipmentTable[17].Level * 1.12;
        break;

    case PLAYERITEM_AMMO_CHARGE:
        pItem->val = pEquipmentTable[16].Level * 1.55;
        break;

    case PLAYERITEM_SHIELD_MAX:
        pItem->val = pEquipmentTable[18].Level * 1.5;
        break;
    }
}

/*
================
PlayerWepAdd

Hangs a new weapon at the end of a bike's list. In a time trial there are none
================
*/
void PlayerWepAdd(s32 cycle, s32 weaponType, tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sPlayerWep *pWep;
    sPlayerWep *pList;

    pList = pCycleVar->pCycles[cycle]->pWeaponList;

    if (gGameVar.raceType == RACE_TYPE_TIME_TRIAL) {
        return;
    }

    if (!pList) {
        pWep = MemFragCreate(gPlayerWepVar.pPool);

        pWep->pPrev = NULL;
        pWep->pNext = NULL;

        pCycleVar->pCycles[cycle]->pWeaponList = pWep;
        pCycleVar->pCycles[cycle]->pWeaponListEnd = pWep;
    } else {
        sPlayerWep *pFindEnd;

        pFindEnd = pList;

        while (pFindEnd->pNext) {
            pFindEnd = pFindEnd->pNext;
        }

        pWep = MemFragCreate(gPlayerWepVar.pPool);

        pFindEnd->pNext = pWep;
        pWep->pPrev = pFindEnd;
        pWep->pNext = NULL;

        pCycleVar->pCycles[cycle]->pWeaponListEnd = pWep;
    }

    pCycleVar->pCycles[cycle]->weaponCnt++;

    pWep->type = weaponType;
    pWep->timeStarted = 0;
    pWep->sustain = 0;
    pWep->owner = pCycleVar->pCycles[cycle]->cycleNum;
    pWep->target = -1;
    pWep->angle = 0;
    pWep->angleMode = 0;
    pWep->pWeapon = NULL;
    pWep->pVfx1 = NULL;
    pWep->sfx.handle = -1;
    pWep->sfx.num = 0;
    pWep->level = 1;
    pWep->taskValid = PLAYERWEP_TASK_NONE;
    Mat33_Set(&pWep->mat, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f);

    PlayerWepSetup(pWep, time);

    pWep->curDamage = pWep->baseDamage;
}

/*
================
PlayerWepRemove

Takes the first weapon of a type away from a bike
================
*/
void PlayerWepRemove(s32 cycle, s32 weaponType)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sPlayerWep *pList;
    s32 ct;

    pList = pCycleVar->pCycles[cycle]->pWeaponList;

    for (ct = 0; ct < pCycleVar->pCycles[cycle]->weaponCnt; ct++, pList = pList->pNext) {
        if (pList->type == weaponType) {
            if (pList == pCycleVar->pCycles[cycle]->pWeaponList) {
                pCycleVar->pCycles[cycle]->pWeaponList = pList->pNext;
                pList->pNext->pPrev = NULL;
            } else {
                if (pList == pCycleVar->pCycles[cycle]->pWeaponListEnd) {
                    pCycleVar->pCycles[cycle]->pWeaponListEnd = pList->pPrev;
                    pList->pPrev->pNext = NULL;
                } else {
                    sPlayerWep *pTemp = pList->pPrev;
                    sPlayerWep *pTemp2 = pList->pNext;

                    pTemp->pNext = pTemp2;
                    pTemp2->pPrev = pList->pPrev;
                }
            }

            pCycleVar->pCycles[cycle]->weaponCnt--;
            MemFragDelete(gPlayerWepVar.pPool, pList);
            return;
        }
    }
}

/*
================
PlayerWepUpgrade

Sets the damage of a weapon for its level: ten percent more for each, in whole points
================
*/
void PlayerWepUpgrade(sPlayerWep *pPlWep, s32 level)
{
    f32 modify;

    modify = pPlWep->baseDamage * 0.1f;

    if (modify != 0.0f) {
        modify = pPlWep->baseDamage + (s32) (modify * level);
        pPlWep->curDamage = modify;
    } else {
        pPlWep->curDamage = 0.0f;
    }
}

/*
================
PlayerWepFire

Fires a weapon, if its owner may shoot, has ammunition and the weapon is ready. Returns 0 when it has fired, and otherwise 1, or 2 when a weapon that
is held ran out of ammunition, or 3 when it begins to charge
================
*/
s32 PlayerWepFire(sPlayerWep *pPlWep, s16 owner, s16 target, tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sWeaponDef def;
    s32 readyToFire = 0;
    f32 tempDamage = 0.0f;

    if (!pCycleVar->pCycles[owner]->bWeapons) {
        return 1;
    }

    if (!pCycleVar->pCycles[owner]->weaponShootable) {
        return 1;
    }

    if (pCycleVar->pCycles[owner]->weaponAffect.affected == WEAPON_EMP) {
        return 1;
    }

    if (gGameVar.raceType == RACE_TYPE_SECRETLAPCHALLENGE) {
        return 1;
    }

    if (pCycleVar->pCycles[owner]->ammo == 0.0f) {
        PlayerWepStop(pPlWep, 0, time);
        XGSfxAmmoExhausted(owner, time);
        return 1;
    }

    // a missile needs its target
    if (pPlWep->type == WEAPON_HEATSEEKER) {
        if (pCycleVar->pCycles[pPlWep->owner]->lockon.lockedOnToHim == -1) {
            return 1;
        }

        if (pCycleVar->pCycles[pPlWep->owner]->type != CYCLE_TYPE_AI && gVfxVar.lockon[pPlWep->owner].clamped != 2) {
            return 1;
        }
    }

    // the vulcan has to turn fast enough first
    if (pPlWep->type == WEAPON_VULCAN) {
        if (pCycleVar->pCycles[owner]->ammo - pPlWep->ammoUsage > 0.0f) {
            if (pPlWep->taskValid == PLAYERWEP_TASK_STOPPED) {
                pPlWep->task.time = time + 30;

                if (!(pPlWep->task.flags & TASK_IN_LIST)) {
                    TaskCachedInsert(&pPlWep->task);
                }

                pPlWep->taskValid = PLAYERWEP_TASK_RUNNING;
            }
        } else {
            PlayerWepStop(pPlWep, 0, time);
            XGSfxAmmoExhausted(owner, time);
            return 1;
        }

        if (pPlWep->sfx.pitch < 296) {
            return 1;
        }
    }

    // charged as long as the button is held, and fired when it is let go
    if (pPlWep->mode == PLAYERWEP_MODE_CHARGE) {
        if (pPlWep->timeStarted == 0 && pPlWep->fireState == 1) {
            if (pCycleVar->pCycles[owner]->ammo - pPlWep->ammoUsage < 0.0f) {
                PlayerWepStop(pPlWep, 0, time);
                XGSfxAmmoExhausted(owner, time);

                pPlWep->charge = 3;

                return 2;
            }

            pPlWep->sfx.pitch = 160;
            pPlWep->charge = 1;

            if (pPlWep->taskValid == PLAYERWEP_TASK_STOPPED) {
                pPlWep->task.time = time + 30;

                if (!(pPlWep->task.flags & TASK_IN_LIST)) {
                    TaskCachedInsert(&pPlWep->task);
                }

                pPlWep->taskValid = PLAYERWEP_TASK_RUNNING;
            }

            pPlWep->timeStarted = time;

            return 3;
        }

        if (pPlWep->fireState == 0 && pPlWep->charge != 3) {
            s32 timeDif;

            timeDif = time - pPlWep->timeStarted;

            if (pPlWep->charge == 2) {
                pPlWep->charge = 3;
            }

            if (pPlWep->sfx.handle != -1) {
                SfxStop(pPlWep->sfx.handle);
                pPlWep->sfx.handle = -1;
            }

            pPlWep->taskValid = PLAYERWEP_TASK_STOPPED;

            if (timeDif >= 250) {
                if (timeDif > 2000) {
                    timeDif = 2000;
                }

                readyToFire = 1;

                timeDif = timeDif * 128 / 2000;
                tempDamage = pPlWep->curDamage * timeDif * 0.0078125f;
            } else {
                readyToFire = 0;
            }
        }

        PlayerWepVibrate(pPlWep, owner, 1);
    }

    if (pPlWep->mode == PLAYERWEP_MODE_ONE_OFF || pPlWep->mode == PLAYERWEP_MODE_HELD) {
        if (pCycleVar->pCycles[owner]->ammo - pPlWep->ammoUsage < 0.0f) {
            XGSfxAmmoExhausted(owner, time);
            return 1;
        }

        if (pPlWep->timeStarted + pPlWep->timeBetweenShots < time) {
            readyToFire = 1;
            pCycleVar->pCycles[owner]->ammo -= pPlWep->ammoUsage;
        }
    }

    if (pPlWep->mode == PLAYERWEP_MODE_SUSTAIN) {
        if (pCycleVar->pCycles[owner]->ammo - pPlWep->ammoUsage < 0.0f) {
            PlayerWepStop(pPlWep, 0, time);
            XGSfxAmmoExhausted(owner, time);
            return 2;
        }

        if (pPlWep->sustain < time && pPlWep->timeStarted == 0) {
            pPlWep->timeStarted = time;
            readyToFire = 1;
        } else {
            if (!pPlWep->pWeapon) {
                return 1;
            }

            PlayerWepVibrate(pPlWep, owner, 0);
            pCycleVar->pCycles[owner]->ammo -= pPlWep->ammoUsage;
        }
    }

    if (pPlWep->mode == PLAYERWEP_MODE_AUTOMATIC) {
        if (pCycleVar->pCycles[owner]->ammo - pPlWep->ammoUsage < 0.0f) {
            XGSfxAmmoExhausted(owner, time);
            return 1;
        }

        if (pPlWep->timeStarted == 0) {
            pCycleVar->pCycles[owner]->ammo -= pPlWep->ammoUsage;
            pPlWep->timeStarted = time;
            readyToFire = 1;
        }
    }

    if (readyToFire) {
        pPlWep->timeStarted = time;

        def.pos = pCycleVar->pCycles[owner]->pos;
        def.target = target;
        def.type = pPlWep->type;
        def.owner = owner;

        if (pPlWep->mode == PLAYERWEP_MODE_CHARGE) {
            def.damage = tempDamage;
        } else {
            def.damage = pPlWep->curDamage;
        }

        if (pPlWep->type == WEAPON_REARTURRET) {
            if (pPlWep->taskValid == PLAYERWEP_TASK_STOPPED) {
                pPlWep->task.time = time + 30;
                TaskCachedInsert(&pPlWep->task);
                pPlWep->taskValid = PLAYERWEP_TASK_RUNNING;
            }
        }

        if (pPlWep->type == WEAPON_HEATSEEKER) {
            gCycleVar.pCycles[pPlWep->target]->lockon.lockedOnToMeFired = 1;
        }

        pPlWep->pos = def.pos;

        // the left and the right one in turn
        if (pPlWep->podMode == 3) {
            if (pPlWep->podCur == 1) {
                pPlWep->podCur = 2;
            } else {
                if (pPlWep->podCur == 2) {
                    pPlWep->podCur = 1;
                }
            }
        }

        PlayerWepVfx(pPlWep, &def.pos);

        PlayerWepSpawnWeapons(pPlWep, &def, time);

        PlayerWepVibrate(pPlWep, owner, 0);

        pCycleVar->pCycles[owner]->InterestMask |= 0x40;

        return 0;
    }

    return 1;
}

/*
================
PlayerWepStop

Ends the use of a weapon, when the button is let go (mode 0) or when the weapon changes (mode 1)
================
*/
void PlayerWepStop(sPlayerWep *pPlWep, s32 mode, tTime time)
{
    pPlWep->fireState = 0;

    if (pPlWep->mode == PLAYERWEP_MODE_AUTOMATIC && mode == 1) {
        if (pPlWep->pWeapon) {
            pPlWep->pWeapon->timeWhenEnds = 0;
        }

        if (pPlWep->type == WEAPON_LEECH) {
            if (pPlWep->pVfx1) {
                VfxKill(pPlWep->pVfx1);
                pPlWep->pVfx1 = NULL;
            }
        }
    } else {
        if (pPlWep->mode == PLAYERWEP_MODE_SUSTAIN) {
            if (pPlWep->pWeapon) {
                s32 ct;
                sWeapon *pWep;

                pWep = pPlWep->pWeapon;

                for (ct = 0; ct < pPlWep->numWeaponsPerShot; ct++) {
                    pWep->timeWhenEnds = 0;
                    pWep = pWep->pNext;
                }

                pPlWep->pWeapon = NULL;
            }

            pPlWep->timeStarted = 0;
            pPlWep->sustain = time + pPlWep->timeBetweenShots;

            if (pPlWep->pVfx1) {
                VfxKill(pPlWep->pVfx1);
                pPlWep->pVfx1 = NULL;
            }
        }

        if (pPlWep->type != WEAPON_VULCAN || gCycleVar.pCycles[pPlWep->owner]->gameFlow.bIsDying || gCycleVar.pCycles[pPlWep->owner]->gameFlow.bIsDead
                || gCycleVar.pCycles[pPlWep->owner]->gameFlow.bFinishedRace) {
            if (pPlWep->sfx.handle != -1) {
                SfxStop(pPlWep->sfx.handle);
                pPlWep->sfx.handle = -1;
            }

            if (pPlWep->taskValid == PLAYERWEP_TASK_RUNNING) {
                TaskDelete(&pPlWep->task);
                pPlWep->taskValid = PLAYERWEP_TASK_STOPPED;
            }
        }
    }
}

/*
================
PlayerWepVfx

Shows the muzzle flash of the weapons that have one here
================
*/
void PlayerWepVfx(sPlayerWep *pWep, sVec3 *pPos)
{
    pWep->pVfx1 = NULL;

    switch (pWep->type) {
    case WEAPON_VULCAN:
        if (!pWep->pVfx1) {
            if (pWep->podCur == 1) {
                VfxAddNew(0x24F, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Vulcan cannon flare");
                VfxAddNew(0x24F, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Vulcan cannon spurt");
            } else {
                VfxAddNew(0x250, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Vulcan cannon flare 2");
                VfxAddNew(0x250, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Vulcan cannon spurt");
            }
        }
        break;

    case WEAPON_ROCKETS:
    case WEAPON_REARBLASTERS:
    case WEAPON_HEATSEEKER:
    case WEAPON_DISRUPTOR:
    case WEAPON_LEECH:
        break;

    case WEAPON_MICROMINES:
        VfxAddNew(0x209, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Micro mine flare");
        VfxAddNew(0x209, gCycleVar.pCycles[pWep->owner], 0, NULL, NULL, NULL, "Micro mine smoke");
        XGSfxPlay3D(gXGSfxVar.vags[16], 255, 256, &pWep->pos, gCycleVar.pCycles[pWep->owner]->sfxScreen | 4, 14.0f);
        break;

    case WEAPON_EMP:
    case WEAPON_FLASHMORTAR:
    case WEAPON_REARTURRET:
        break;
    }
}

/*
================
PlayerWepSetup

Prepares a weapon for its type: the data from the table, the pod that carries it, how it is fired, the nodes that it is fired from, and its sound
================
*/
void PlayerWepSetup(sPlayerWep *pWep, tTime time)
{
    sWeaponData *pWeaponData;
    s32 ct;

    AIWepSetup(pWep);

    pWeaponData = gLevelVar.pLevelRes->pWeaponDetails->pWeapons;
    for (ct = 1; ct < pWep->type; ct++) {
        pWeaponData++;
    }

    pWep->pWeaponData = pWeaponData;

    pWep->timeBetweenShots = pWeaponData->FiringDelay;
    pWep->ammoUsage = pWeaponData->AmmoUsage;
    pWep->baseDamage = pWeaponData->Damage;

    pWep->pNode1 = NULL;
    pWep->pNode2 = NULL;

    switch (pWep->type) {
    case WEAPON_VULCAN:
        pWep->podMode = 3;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_HELD;
        PlayerWepGrabNode(pWep, 7, 6);
        pWep->numWeaponsPerShot = 1;
        pWep->sfx.num = 0;
        pWep->sfx.pitch = 128;
        pWep->sfx.handle = -1;
        pWep->sfx.vol = 60;
        pWep->spawnDelay = 0;
        TaskSet(&pWep->task, PlayerWepSfxVulcan, pWep, gGameVar.gameTimer.time);
        pWep->taskValid = PLAYERWEP_TASK_STOPPED;
        break;

    case WEAPON_ROCKETS:
        pWep->podMode = 4;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_ONE_OFF;
        PlayerWepGrabNode(pWep, 16, 12);
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 2;
        break;

    case WEAPON_REARBLASTERS:
        pWep->podMode = 4;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_SUSTAIN;
        PlayerWepGrabNode(pWep, 4, 3);
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 2;
        break;

    case WEAPON_HEATSEEKER:
        pWep->podMode = 3;
        pWep->podCur = 2;
        pWep->mode = PLAYERWEP_MODE_ONE_OFF;
        PlayerWepGrabNode(pWep, 15, 11);
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 1;
        break;

    case WEAPON_DISRUPTOR:
        pWep->podMode = 0;
        pWep->podCur = 0;
        pWep->mode = PLAYERWEP_MODE_SUSTAIN;
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 1;
        break;

    case WEAPON_LEECH:
        pWep->podMode = 1;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_AUTOMATIC;
        PlayerWepGrabNode(pWep, 6, 128);
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 1;
        break;

    case WEAPON_MICROMINES:
        pWep->podMode = 1;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_ONE_OFF;
        PlayerWepGrabNode(pWep, 42, 128);
        pWep->spawnDelay = 250;
        pWep->spawnTime = 0;
        pWep->spawnFired = 0;
        break;

    case WEAPON_EMP:
        pWep->podMode = 0;
        pWep->podCur = 0;
        pWep->mode = PLAYERWEP_MODE_AUTOMATIC;
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 1;
        break;

    case WEAPON_FLASHMORTAR:
        pWep->podMode = 3;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_ONE_OFF;
        PlayerWepGrabNode(pWep, 55, 56);
        pWep->spawnDelay = 0;
        pWep->numWeaponsPerShot = 1;
        break;

    case WEAPON_REARTURRET:
        pWep->podMode = 1;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_SUSTAIN;
        PlayerWepGrabNode(pWep, 44, 43);
        pWep->numWeaponsPerShot = 1;
        pWep->spawnDelay = 0;
        pWep->sfx.num = 7;
        pWep->sfx.pitch = 256;
        pWep->sfx.handle = -1;
        pWep->sfx.vol = 240;
        TaskSet(&pWep->task, PlayerWepSfxRearturret, pWep, gGameVar.gameTimer.time);
        pWep->taskValid = PLAYERWEP_TASK_STOPPED;
        break;

    case WEAPON_RAILGUN:
        pWep->podMode = 1;
        pWep->podCur = 1;
        pWep->mode = PLAYERWEP_MODE_CHARGE;
        PlayerWepGrabNode(pWep, 6, 128);
        pWep->numWeaponsPerShot = 1;
        pWep->spawnDelay = 0;
        pWep->sfx.num = 8;
        pWep->sfx.pitch = 160;
        pWep->sfx.handle = -1;
        pWep->sfx.vol = 220;
        TaskSet(&pWep->task, PlayerWepControlRailgun, pWep, gGameVar.gameTimer.time);
        pWep->taskValid = PLAYERWEP_TASK_STOPPED;
        break;
    }
}

/*
================
PlayerWepSpawnWeapons

Creates what a shot consists of: one weapon or several, or only the first when the others follow later
================
*/
void PlayerWepSpawnWeapons(sPlayerWep *pWep, sWeaponDef *pDef, tTime time)
{
    sWeapon *pNewWep;
    s32 ct;

    pWep->pWeapon = NULL;

    if (pWep->pNode1) {
        SkeletonUpdateNode(gCycleVar.pCycles[pWep->owner]->pSkeleton, pWep->pNode1, time);
    }
    if (pWep->pNode2) {
        SkeletonUpdateNode(gCycleVar.pCycles[pWep->owner]->pSkeleton, pWep->pNode2, time);
    }

    if (pWep->type == WEAPON_MICROMINES) {
        pWep->numWeaponsPerShot = RandomGetRange(3, 6);
    }

    for (ct = 0; ct < pWep->numWeaponsPerShot; ct++) {
        pDef->child = ct;
        pNewWep = WeaponCreate(time, pDef, pWep);
        pNewWep->pParentPlayerwep = pWep;

        if (ct == 0) {
            pWep->pWeapon = pNewWep;
        }

        // the two rockets know each other
        if (pWep->type == WEAPON_ROCKETS) {
            if (ct != 0) {
                pNewWep->pOther = pWep->pWeapon;
                pWep->pWeapon->pOther = pNewWep;
            }
        }

        if (pWep->type == WEAPON_VULCAN) {
            pWep->timeBetweenShots = 550 - pWep->sfx.pitch;
        }

        if (pWep->spawnDelay) {
            pWep->spawnFired = 1;
            break;
        }
    }
}

/*
================
PlayerWepControl

Looks after a weapon of a bike once per frame: it drops the mines of a shot one after the other, and lets a heat seeker lock on to the bike that is
nearest to the middle of the view. Without ammunition, and while a pulse holds the bike, the lock is lost
================
*/
void PlayerWepControl(sPlayerWep *pPlWep, tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;
    sCycle *pOwner;
    sCycle *pTarget;

    if (!pPlWep) {
        return;
    }

    if (pPlWep->type == WEAPON_REARTURRET) {
        PlayerWepControlRearturret(pPlWep);
    }

    if (pPlWep->spawnDelay && pPlWep->spawnFired) {
        if (pPlWep->spawnTime < time) {
            sWeaponDef def;
            sWeapon *pNewWep;    // our name

            pPlWep->spawnTime = time + pPlWep->spawnDelay;
            pPlWep->spawnFired++;

            def.pos = pCycleVars->pCycles[pPlWep->owner]->pos;
            def.owner = pPlWep->owner;
            def.target = pPlWep->target;
            def.type = pPlWep->type;
            def.damage = pPlWep->curDamage;

            pNewWep = WeaponCreate(time, &def, pPlWep);
            pNewWep->pParentPlayerwep = pPlWep;

            if (pPlWep->spawnFired == pPlWep->numWeaponsPerShot) {
                pPlWep->spawnFired = 0;
            }
        }
    }

    pOwner = pCycleVars->pCycles[pPlWep->owner];

    if (!pOwner->bWeapons) {
        return;
    }

    if (pOwner->ammo - pPlWep->ammoUsage < 0.0f) {
        if (pOwner->lockon.lockedOnToHim != -1) {
            pTarget = pCycleVars->pCycles[pPlWep->target];

            PlayerWepRemoveLock(pTarget->cycleNum, pOwner->cycleNum);
            PlayerWepLockonReset(pPlWep);
            pOwner->lockon.lockedOnToHim = -1;
            pPlWep->target = -1;
        }

        return;
    }

    if (pOwner->weaponAffect.affected == WEAPON_EMP) {
        if (pOwner->lockon.lockedOnToHim != -1) {
            pTarget = pCycleVars->pCycles[pOwner->lockon.lockedOnToHim];

            PlayerWepRemoveLock(pTarget->cycleNum, pOwner->cycleNum);
            PlayerWepLockonReset(pPlWep);
            pOwner->lockon.lockedOnToHim = -1;
            pPlWep->target = -1;
        }
    } else {
        if (pPlWep->type == WEAPON_HEATSEEKER && pOwner->ammo - pPlWep->ammoUsage >= 0.0f) {
            s32 ct;
            sVec3 ahead = { 0.0f, 0.0f, 1.0f };
            sVec3 res;
            sVec3 delta;
            s32 bestFit = -1;
            f32 bestFitAngle = 0.985f;
            f32 dist;    // our name
            f32 dot;    // our name

            // the loop sets pTarget again. That it was the bike with this number is a guess
            if (pOwner->lockon.lockedOnToHim != -1) {
                pTarget = pCycleVars->pCycles[pOwner->lockon.lockedOnToHim];    // nothing reads it
            }

            for (ct = 0; ct < pCycleVars->numCycles; ct++) {
                pTarget = pCycleVars->pCycles[ct];

                if (ct != pPlWep->owner) {
                    if (pTarget->gameFlow.bIsDead || pTarget->gameFlow.bIsDying || pTarget->gameFlow.bFinishedRace) {
                        continue;
                    }

                    if (pOwner->gameFlow.bIsDead || pOwner->gameFlow.bIsDying || pOwner->gameFlow.bFinishedRace) {
                        PlayerWepLockonReset(pPlWep);
                        pPlWep->target = -1;
                        pOwner->lockon.lockedOnToHim = -1;
                        continue;
                    }

                    if (pOwner->type != CYCLE_TYPE_AI && gVfxVar.lockon[pPlWep->owner].clamped == 2 && !pOwner->lockon.lockedOnSpeech) {
                        s32 LRPan;

                        if (gGameVar.numPlayers == 1) {
                            LRPan = 15;
                        } else {
                            if (pOwner->sfxScreen) {
                                LRPan = 22;
                            } else {
                                LRPan = 7;
                            }
                        }

                        pOwner->lockon.lockedOnSpeech = 1;
                        SfxPlay(gXGSfxVar.vags[35], 255, LRPan, 15, 256, 0x28000, 0);

                        if (pOwner->lockon.lockedOnToHimHandle != -1) {
                            SfxStop(pOwner->lockon.lockedOnToHimHandle);
                            pOwner->lockon.lockedOnToHimHandle = -1;
                        }
                    }

                    Vec3_Sub(&delta, &pTarget->pos, &pOwner->pos);
                    dist = Vec3_Len(&delta);

                    Vec3_MulMat(&res, &ahead, &pOwner->mat);
                    Vec3_Normalise(&delta);
                    dot = Vec3_Dot(&delta, &res);

                    if (dot > 0.0f && dot > 0.985f) {
                        if (dist < 140.0f) {
                            if (ct == pOwner->lockon.lockedOnToHim) {
                                return;
                            }

                            if (dot > bestFitAngle) {
                                bestFit = ct;
                                bestFitAngle = dot;
                            }
                        }
                    }
                }
            }

            if (bestFit != -1) {
                if (pOwner->lockon.lockedOnToHim != -1 && pOwner->lockon.lockedOnToHim != bestFit) {
                    pTarget = pCycleVars->pCycles[pOwner->lockon.lockedOnToHim];

                    PlayerWepRemoveLock(pTarget->cycleNum, pOwner->cycleNum);
                    PlayerWepLockonReset(pPlWep);
                }

                pPlWep->target = bestFit;
                pOwner->lockon.lockedOnToHim = bestFit;
                pTarget = pCycleVars->pCycles[bestFit];

                if (PlayerWepAddLock(pTarget->cycleNum, pOwner->cycleNum) != 2) {
                    if (pOwner->type != CYCLE_TYPE_AI && !pOwner->lockon.lockedOnVfx) {
                        s32 LRPan;

                        if (gGameVar.numPlayers == 1) {
                            LRPan = 15;
                        } else {
                            if (pOwner->sfxScreen) {
                                LRPan = 22;
                            } else {
                                LRPan = 7;
                            }
                        }

                        pOwner->lockon.lockedOnVfx = 1;
                        VfxLockonInit(pOwner->cycleNum, pTarget->cycleNum);
                        pOwner->lockon.lockedOnToHimHandle = SfxPlay(gXGSfxVar.vags[60], 250, LRPan, 15, 256, 0x20000, 0);
                        pOwner->lockon.lockedOnSpeech = 0;
                    }
                } else {
                    pPlWep->target = -1;
                    pOwner->lockon.lockedOnToHim = -1;
                }
            } else {
                if (pOwner->lockon.lockedOnToHim != bestFit) {
                    pTarget = pCycleVars->pCycles[pOwner->lockon.lockedOnToHim];
                    PlayerWepRemoveLock(pTarget->cycleNum, pOwner->cycleNum);
                }

                PlayerWepLockonReset(pPlWep);
                pPlWep->target = bestFit;
                pOwner->lockon.lockedOnToHim = bestFit;
            }
        } else {
            pOwner = pCycleVars->pCycles[pPlWep->owner];

            if (pOwner->lockon.lockedOnToHim != -1) {
                pTarget = pCycleVars->pCycles[pOwner->lockon.lockedOnToHim];

                PlayerWepRemoveLock(pTarget->cycleNum, pOwner->cycleNum);
                PlayerWepLockonReset(pPlWep);
                pPlWep->target = -1;
                pOwner->lockon.lockedOnToHim = -1;
            }
        }
    }
}

/*
================
PlayerWepLockonReset

Ends the effects, sound and announcement of a lock on the bike that owns the weapon
================
*/
void PlayerWepLockonReset(sPlayerWep *pPlWep)
{
    sCycle *pOwner = gCycleVar.pCycles[pPlWep->owner];

    if (pOwner->lockon.lockedOnVfx) {
        VfxLockonTerm(pOwner->cycleNum);
        pOwner->lockon.lockedOnVfx = 0;
    }

    if (pOwner->lockon.lockedOnToHimHandle != -1) {
        SfxStop(pOwner->lockon.lockedOnToHimHandle);
        pOwner->lockon.lockedOnToHimHandle = -1;
    }

    pOwner->lockon.lockedOnSpeech = 0;
}

/*
================
PlayerWepLockonResetVfx

Ends the effects of the locks of all bikes
================
*/
void PlayerWepLockonResetVfx(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        VfxLockonTerm(ct);
    }
}

/*
================
PlayerWepLockonResetSfx

Ends the sounds of all locks, for those who aim and for their targets
================
*/
void PlayerWepLockonResetSfx(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->lockon.lockedOnToHimHandle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->lockon.lockedOnToHimHandle);
            gCycleVar.pCycles[ct]->lockon.lockedOnToHimHandle = -1;
        }

        if (gCycleVar.pCycles[ct]->lockon.lockedOnToMeHandle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->lockon.lockedOnToMeHandle);
            gCycleVar.pCycles[ct]->lockon.lockedOnToMeHandle = -1;
        }

        gCycleVar.pCycles[ct]->lockon.lockedOnSpeech = 0;
    }
}

/*
================
PlayerWepControlRearturret

Turns the rear turret as far as what it fires has turned, and otherwise from side to side. While nobody holds its node the angle is 0
================
*/
void PlayerWepControlRearturret(sPlayerWep *pPlWep)
{
    if (pPlWep->pWeapon) {
        pPlWep->angle = pPlWep->pWeapon->angle;
    } else {
        if (pPlWep->angleMode == 0) {
            if (pPlWep->angle < 2000) {
                pPlWep->angle += 20;
            } else {
                pPlWep->angleMode = 1;
            }
        } else {
            if (pPlWep->angle > -2000) {
                pPlWep->angle -= 20;
            } else {
                pPlWep->angleMode = 0;
            }
        }
    }

    if (!(pPlWep->pNode1->flags & 0x4000)) {
        pPlWep->angle = 0;
    }

    Mat33_SetRotXYZ(&pPlWep->mat, pPlWep->angle + 4551, 4551, 16384);
}

/*
================
PlayerWepGrabNode

Finds the one or two nodes of the bike's skeleton from which a weapon is fired. second is 128 when there is only one
================
*/
void PlayerWepGrabNode(sPlayerWep *pWep, s32 first, s32 second)
{
    sCycleClass *pCycleVars = &gCycleVar;
    sCycle *pCycle;
    sSkeletonNode *pNode;

    pCycle = pCycleVars->pCycles[pWep->owner];
    pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, first);

    pWep->posOffset1.x = pNode->pos.x;
    pWep->posOffset1.y = pNode->pos.y;
    pWep->posOffset1.z = pNode->pos.z;
    pWep->pNode1 = pNode;

    if (second != 128) {
        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, second);

        pWep->posOffset2.x = pNode->pos.x;
        pWep->posOffset2.y = pNode->pos.y;
        pWep->posOffset2.z = pNode->pos.z;
        pWep->pNode2 = pNode;
    }
}

/*
================
PlayerWepSfx

Keeps the sound of a vulcan going
================
*/
void PlayerWepSfx(sPlayerWep *pPlWep)
{
    if (pPlWep->taskValid == PLAYERWEP_TASK_RUNNING) {
        if (pPlWep->type == WEAPON_VULCAN) {
            if (pPlWep->sfx.handle == -1) {
                pPlWep->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pPlWep->sfx.num], 255, pPlWep->sfx.pitch, &pPlWep->pos,
                        gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 4, 10.0f);
            } else {
                pPlWep->sfx.handle = XGSfxPlay3D(pPlWep->sfx.handle, 255, pPlWep->sfx.pitch, &pPlWep->pos,
                        gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 8, 10.0f);
            }
        }
    }
}

/*
================
PlayerWepSfxVulcan

The vulcan's sound, called by a task: it gets higher and louder while it fires, and lower again when the button is let go or the ammunition is used up
================
*/
void PlayerWepSfxVulcan(sPlayerWep *pPlWep, tTime time)
{
    sWeaponSfx *pSfx = &pPlWep->sfx;
    s32 okToUpdate = 0;

    pPlWep->pos = gCycleVar.pCycles[pPlWep->owner]->pos;

    if (gCycleVar.pCycles[pPlWep->owner]->gameFlow.bFinishedRace) {
        pPlWep->fireState = 0;
    }

    if (pPlWep->fireState == 1 && gCycleVar.pCycles[pPlWep->owner]->ammo != 0.0f) {
        if (pSfx->pitch < 384) {
            pSfx->pitch += 20;

            if (pSfx->pitch >= 384) {
                pSfx->pitch = 384;
            }
        }

        if (pSfx->vol < 120) {
            pSfx->vol += 8;

            if (pSfx->vol >= 120) {
                pSfx->vol = 120;
            }
        }

        pPlWep->task.time = time + 30;
        TaskCachedInsert(&pPlWep->task);
        okToUpdate = 1;
    }

    if (pPlWep->fireState == 0 || gCycleVar.pCycles[pPlWep->owner]->ammo == 0.0f) {
        if (pSfx->pitch > 128) {
            pSfx->pitch -= 40;

            if (pSfx->pitch <= 128) {
                pSfx->pitch = 128;
            }

            okToUpdate = 1;
            pPlWep->task.time = time + 30;

            if (!(pPlWep->task.flags & TASK_IN_LIST)) {
                TaskCachedInsert(&pPlWep->task);
            }
        } else {
            okToUpdate = 0;

            if (pPlWep->sfx.handle != -1) {
                SfxStop(pPlWep->sfx.handle);
            }

            pPlWep->sfx.handle = -1;
            pPlWep->sfx.vol = 60;
            pPlWep->sfx.pitch = 128;
            pPlWep->taskValid = PLAYERWEP_TASK_STOPPED;
        }

        if (pSfx->vol > 60) {
            pSfx->vol -= 8;

            if (pSfx->vol <= 60) {
                pSfx->vol = 60;
            }
        }
    }

    if (okToUpdate) {
        if (pPlWep->sfx.handle == -1) {
            pPlWep->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pPlWep->sfx.num], pPlWep->sfx.vol, pPlWep->sfx.pitch, &pPlWep->pos,
                    gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 4, 10.0f);
        } else {
            pPlWep->sfx.handle = XGSfxPlay3D(pPlWep->sfx.handle, pPlWep->sfx.vol, pPlWep->sfx.pitch, &pPlWep->pos,
                    gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 8, 10.0f);
        }
    }
}

/*
================
PlayerWepSfxRearturret

The rear turret's sound, called by a task: loud while it fires, and then it fades away
================
*/
void PlayerWepSfxRearturret(sPlayerWep *pPlWep, tTime time)
{
    s32 okToUpdate = 0;

    pPlWep->pos = gCycleVar.pCycles[pPlWep->owner]->pos;

    if (pPlWep->taskValid == PLAYERWEP_TASK_STOPPED) {
        return;
    }

    if (pPlWep->fireState == 1) {
        pPlWep->task.time = time + 30;
        TaskCachedInsert(&pPlWep->task);
        okToUpdate = 1;
        pPlWep->sfx.vol = 240;
    }

    if (pPlWep->fireState == 0) {
        if (pPlWep->sfx.vol > 96) {
            pPlWep->sfx.vol -= 30;

            if (pPlWep->sfx.vol <= 96) {
                pPlWep->sfx.vol = 96;
            }

            okToUpdate = 1;
            pPlWep->task.time = time + 30;
            TaskCachedInsert(&pPlWep->task);
        } else {
            if (pPlWep->sfx.handle != -1) {
                SfxStop(pPlWep->sfx.handle);
                pPlWep->sfx.handle = -1;
            }

            pPlWep->sfx.vol = 240;
            pPlWep->taskValid = PLAYERWEP_TASK_STOPPED;
        }
    }

    if (okToUpdate) {
        if (pPlWep->sfx.handle == -1) {
            pPlWep->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pPlWep->sfx.num], pPlWep->sfx.vol, pPlWep->sfx.pitch, &pPlWep->pos,
                    gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 4, 10.0f);
        } else {
            pPlWep->sfx.handle = XGSfxPlay3D(pPlWep->sfx.handle, pPlWep->sfx.vol, pPlWep->sfx.pitch, &pPlWep->pos,
                    gCycleVar.pCycles[pPlWep->owner]->sfxScreen | 8, 10.0f);
        }
    }
}

/*
================
PlayerWepControlRailgun

Charges the railgun, called by a task: it takes ammunition for up to two seconds, and its sound gets higher
================
*/
void PlayerWepControlRailgun(sPlayerWep *pPlWep, tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;

    pPlWep->pos = pCycleVars->pCycles[pPlWep->owner]->pos;

    if (pPlWep->taskValid == PLAYERWEP_TASK_RUNNING) {
        if (time - pPlWep->timeStarted > 250) {
            if (pCycleVars->pCycles[pPlWep->owner]->ammo - pPlWep->ammoUsage < 0.0f) {
                pPlWep->charge = 2;
            }

            if (time - pPlWep->timeStarted <= 2000) {
                pCycleVars->pCycles[pPlWep->owner]->ammo -= pPlWep->ammoUsage;
                pPlWep->sfx.pitch += 5;
            }

            if (pPlWep->sfx.handle == -1) {
                pPlWep->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pPlWep->sfx.num], 255, pPlWep->sfx.pitch, &pPlWep->pos,
                        pCycleVars->pCycles[pPlWep->owner]->sfxScreen | 0x2004, 24.0f);
            } else {
                pPlWep->sfx.handle = XGSfxPlay3D(pPlWep->sfx.handle, 255, pPlWep->sfx.pitch, &pPlWep->pos,
                        pCycleVars->pCycles[pPlWep->owner]->sfxScreen | 0x2008, 24.0f);
            }
        }

        pPlWep->task.time = time + 30;
        TaskCachedInsert(&pPlWep->task);
    }
}

/*
================
PlayerWepState

Tells a weapon whether the fire button is held. One that is charged fires when it is let go
================
*/
void PlayerWepState(sPlayerWep *pPlWep, s32 state, tTime time)
{
    if (pPlWep->mode == PLAYERWEP_MODE_CHARGE) {
        if ((pPlWep->fireState == 1) && (state == 0)) {
            pPlWep->fireState = 0;
            PlayerWepFire(pPlWep, pPlWep->owner, 0, time);
            pPlWep->timeStarted = 0;
        }

        if ((pPlWep->fireState == 0) && (state == 1)) {
            if (pPlWep->sfx.handle != -1) {
                SfxStop(pPlWep->sfx.handle);
                pPlWep->sfx.handle = -1;
            }

            pPlWep->timeStarted = 0;
        }

        if (pPlWep->timeStarted != 0) {
            PlayerWepVibrate(pPlWep, pPlWep->owner, 1);
        }
    }

    pPlWep->fireState = state;
}

/*
================
PlayerWepAICycleWeapon

Lets an AI bike change to a weapon, the shorter way round its list
================
*/
void PlayerWepAICycleWeapon(sPlayerWep *pPlWep, s32 cycleNum, tTime time)
{
    sCycle *pOwner;
    sPlayerWep *pCurWep;
    sPlayerWep *pCurPos;
    s32 steps = 0;
    s32 bestSteps;

    pOwner = gCycleVar.pCycles[cycleNum];
    pCurWep = pOwner->pCurWeapon;

    if (!pCurWep) {
        return;
    }

    pCurPos = pCurWep;

    while (pCurPos != pPlWep) {
        pCurPos = pCurPos->pNext;
        if (!pCurPos) {
            pCurPos = pOwner->pWeaponList;
        }
        steps++;
    }

    bestSteps = steps;
    steps = 0;
    pCurPos = pCurWep;

    while (pCurPos != pPlWep) {
        pCurPos = pCurPos->pPrev;
        if (!pCurPos) {
            pCurPos = pOwner->pWeaponListEnd;
        }
        steps++;
    }

    if (steps < bestSteps) {
        pOwner->WeaponAI.cycleDir = 2;
    } else {
        pOwner->WeaponAI.cycleDir = 1;
    }

    pOwner->WeaponAI.cycleTime = time;
}

/*
================
PlayerWepAICycle

Takes an AI bike one weapon further on its way round the list
================
*/
void PlayerWepAICycle(s32 cycleNum, tTime time)
{
    sCycle *pOwner;

    pOwner = gCycleVar.pCycles[cycleNum];

    if (time >= pOwner->WeaponAI.cycleTime) {
        pOwner->WeaponAI.cycleTime = time + 100;

        if (pOwner->WeaponAI.cycleDir == 1) {
            if (pOwner->pCurWeapon) {
                PlayerWepStop(pOwner->pCurWeapon, 1, time);

                if (pOwner->pCurWeapon->pNext) {
                    pOwner->pCurWeapon = pOwner->pCurWeapon->pNext;
                } else {
                    pOwner->pCurWeapon = pOwner->pWeaponList;
                }

                pOwner->weaponCycle = PLAYERWEP_CYCLE_DOWN;

                CycleWeaponsPodSelect(pOwner, time);
            }
        } else {
            if (pOwner->WeaponAI.cycleDir == 2) {
                if (pOwner->pCurWeapon) {
                    PlayerWepStop(pOwner->pCurWeapon, 1, time);

                    if (pOwner->pCurWeapon->pPrev) {
                        pOwner->pCurWeapon = pOwner->pCurWeapon->pPrev;
                    } else {
                        pOwner->pCurWeapon = pOwner->pWeaponListEnd;
                    }

                    pOwner->weaponCycle = PLAYERWEP_CYCLE_DOWN;

                    CycleWeaponsPodSelect(pOwner, time);
                }
            }
        }
    }
}

/*
================
PlayerWepAIFire

Fires a weapon of an AI bike. Returns 1 when that wasn't possible, and otherwise 0
================
*/
s32 PlayerWepAIFire(sPlayerWep *pPlWep, s32 owner, s32 target, tTime time)
{
    s32 ret;    // our name

    ret = PlayerWepFire(pPlWep, owner, target, time);

    return (ret == 1) || (ret == 2);
}

/*
================
PlayerWepLockonSfxWarning

Warns a player whose bike somebody has locked on to
================
*/
void PlayerWepLockonSfxWarning(sCycle *pTarget)
{
    if (pTarget->lockon.lockedOnToMeFired) {
        return;
    }

    if (pTarget->type < CYCLE_TYPE_AI) {
        s32 LRPan;

        if (gGameVar.numPlayers == 1) {
            LRPan = 15;
        } else {
            if (pTarget->sfxScreen) {
                LRPan = 22;
            } else {
                LRPan = 7;
            }
        }

        // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
        if (!gHudVar.bEnabled) {
            if (pTarget->lockon.lockedOnToMeHandle != -1) {
                SfxStop(pTarget->lockon.lockedOnToMeHandle);
                pTarget->lockon.lockedOnToMeHandle = -1;
            }
        }

        if (pTarget->lockon.lockedOnToMeHandle == -1) {
            pTarget->lockon.lockedOnToMeHandle = SfxPlay(gXGSfxVar.vags[59], 255, LRPan, 15, 256, 0x28000, 0);
        }
    }
}

/*
================
PlayerWepRemoveLock

source is no longer locked on to target. Its warning ends, unless a missile is on the way already
================
*/
void PlayerWepRemoveLock(s32 target, s32 source)
{
    sCycle *pSource = gCycleVar.pCycles[source];
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->lockon.lockedOnToMe1 == source) {
        pTarget->lockon.lockedOnToMe1 = -1;

        if ((pTarget->lockon.lockedOnToMeFired == 0) && (pTarget->lockon.lockedOnToMeHandle != -1)) {
            SfxStop(pTarget->lockon.lockedOnToMeHandle);
            pTarget->lockon.lockedOnToMeHandle = -1;
        }
    } else {
        if (pTarget->lockon.lockedOnToMe2 == source) {
            if ((pTarget->lockon.lockedOnToMeFired == 0) && (pTarget->lockon.lockedOnToMeHandle != -1)) {
                SfxStop(pTarget->lockon.lockedOnToMeHandle);
                pTarget->lockon.lockedOnToMeHandle = -1;
            }

            pTarget->lockon.lockedOnToMe2 = -1;
        }
    }

    pSource->lockon.lockedOnToHim = -1;
}

/*
================
PlayerWepAddLock

source locks on to target, which has room for two. A player drives away an AI bike there. Returns 1, or 2 when there was no room
================
*/
s32 PlayerWepAddLock(s32 target, s32 source)
{
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->lockon.lockedOnToMe1 == source || pTarget->lockon.lockedOnToMe2 == source) {
        return 1;
    }

    if (pTarget->lockon.lockedOnToMe1 != -1 && pTarget->lockon.lockedOnToMe2 != -1) {
        if (source < 2) {
            if (pTarget->lockon.lockedOnToMe1 < 2) {
                PlayerWepRemoveLock(target, pTarget->lockon.lockedOnToMe2);
                pTarget->lockon.lockedOnToMe2 = source;
            }

            // BUG: lockedOnToMe2 can be the new one now, which drives away the other player, too
            if (pTarget->lockon.lockedOnToMe2 < 2) {
                PlayerWepRemoveLock(target, pTarget->lockon.lockedOnToMe1);
                pTarget->lockon.lockedOnToMe1 = source;
            }

            PlayerWepLockonSfxWarning(pTarget);
            return 1;
        } else {
            return 2;
        }
    }

    if (pTarget->lockon.lockedOnToMe1 != -1 && pTarget->lockon.lockedOnToMe2 == -1) {
        pTarget->lockon.lockedOnToMe2 = source;
        PlayerWepLockonSfxWarning(pTarget);
        return 1;
    }

    if (pTarget->lockon.lockedOnToMe1 == -1 && pTarget->lockon.lockedOnToMe2 != -1) {
        pTarget->lockon.lockedOnToMe1 = source;
        PlayerWepLockonSfxWarning(pTarget);
        return 1;
    }

    PlayerWepLockonSfxWarning(pTarget);
    pTarget->lockon.lockedOnToMe1 = source;
    return 1;
}

/*
================
PlayerWepVibrate

Lets the pad of a player vibrate, for each weapon in its own way. misc is 1 while the railgun charges, and 0 for a shot
================
*/
void PlayerWepVibrate(sPlayerWep *pPlWep, s32 firer, s32 misc)
{
    s32 leftRumble = 0;
    s32 rightFreq = 0;

    if (gCycleVar.pCycles[firer]->type == CYCLE_TYPE_AI) {
        return;
    }

    // the type of a player's bike is the number of the player
    firer = gCycleVar.pCycles[firer]->type;

    switch (pPlWep->type) {
    case WEAPON_VULCAN:
        leftRumble = 1;
        rightFreq = 3;
        break;

    case WEAPON_ROCKETS:
        leftRumble = 8;
        rightFreq = 5;
        break;

    case WEAPON_REARBLASTERS:
        leftRumble = 15;
        rightFreq = 3;
        break;

    case WEAPON_HEATSEEKER:
        leftRumble = 8;
        rightFreq = 5;
        break;

    case WEAPON_DISRUPTOR:
        leftRumble = 4;
        rightFreq = 0;
        break;

    case WEAPON_LEECH:
        leftRumble = 2;
        rightFreq = 13;
        break;

    case WEAPON_MICROMINES:
        leftRumble = 10;
        rightFreq = 4;
        break;

    case WEAPON_EMP:
        leftRumble = 16;
        rightFreq = 11;
        break;

    case WEAPON_FLASHMORTAR:
        leftRumble = 7;
        rightFreq = 0;
        break;

    case WEAPON_REARTURRET:
        leftRumble = 7;
        rightFreq = 7;
        break;

    case WEAPON_RAILGUN:
        if (misc == 1) {
            leftRumble = 6;
            rightFreq = 2;
        } else {
            leftRumble = 28;
            rightFreq = 6;
        }
        break;
    }

    PlayerSetVibrate(leftRumble, rightFreq, firer);
}

/*
================
PlayerWepAIDebug

The name of a weapon for the debug display. It is empty in this version
================
*/
char *PlayerWepAIDebug(sPlayerWep *pPlWep)
{
    return "";
}

/*
================
PlayerWepGiveWeapons

Gives a player's bike the equipment and weapons that the player has bought
================
*/
void PlayerWepGiveWeapons(s32 cycleNum, tTime time)
{
    s32 i;
    sWeaponResource *pBothTables = gLevelVar.pLevelRes->pWeaponDetails;
    sEquipmentData *pEquipmentTable;

    PlayerWepInitCycle(cycleNum);

    pEquipmentTable = pBothTables->pEquipment;

    if (gGameDataVar.players[cycleNum].items[15] == 1) {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_AMMO_MAX].val = pEquipmentTable[15].Level * 1.5;
    } else {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_AMMO_MAX].val = pEquipmentTable[15].Level;
    }

    if (gGameDataVar.players[cycleNum].items[16] == 1) {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_AMMO_CHARGE].val = pEquipmentTable[16].Level * 1.55;
    } else {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_AMMO_CHARGE].val = pEquipmentTable[16].Level;
    }

    if (gGameDataVar.players[cycleNum].items[17] == 1) {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_SHIELD_CHARGE].val = pEquipmentTable[17].Level * 1.12;
    } else {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_SHIELD_CHARGE].val = pEquipmentTable[17].Level;
    }

    if (gGameDataVar.players[cycleNum].items[18] == 1) {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_SHIELD_MAX].val = pEquipmentTable[18].Level * 1.5;
    } else {
        gCycleVar.pCycles[cycleNum]->itemList[PLAYERITEM_SHIELD_MAX].val = pEquipmentTable[18].Level;
    }

    for (i = 1; i < 12; i++) {
        if (gGameDataVar.players[cycleNum].weapons[i - 1]) {
            PlayerWepAdd(cycleNum, i, time);
        }
    }

    gCycleVar.pCycles[cycleNum]->pCurWeapon = gCycleVar.pCycles[cycleNum]->pWeaponList;

    CycleWeaponsPodSelect(gCycleVar.pCycles[cycleNum], 0);
}
