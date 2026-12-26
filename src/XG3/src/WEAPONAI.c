// WEAPONAI.c -- how the computer riders use their weapons: which one they take, at whom they fire, and how they avoid what is fired at them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xg3/inc/ai.h"

sWeaponAIData gWeaponAIVar;

/*
================
WeaponAIInit

Resets what the computer riders know about the weapons, and sets how many of each type they may have under way at once
================
*/
void WeaponAIInit(void)
{
    s32 inner;
    s32 outer;

    gWeaponAIVar.max_decision_range = -1000.0f;
    gWeaponAIVar.NumActiveAIWeps = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_VULCAN] = 25;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_VULCAN] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_VULCAN] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_ROCKETS] = 4;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_ROCKETS] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_ROCKETS] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_REARBLASTERS] = 4;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_REARBLASTERS] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_REARBLASTERS] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_HEATSEEKER] = 1;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_HEATSEEKER] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_HEATSEEKER] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_DISRUPTOR] = 1;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_DISRUPTOR] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_DISRUPTOR] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_LEECH] = 1;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_LEECH] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_LEECH] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_MICROMINES] = 7;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_MICROMINES] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_MICROMINES] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_EMP] = 1;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_EMP] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_EMP] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_FLASHMORTAR] = 2;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_FLASHMORTAR] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_FLASHMORTAR] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_REARTURRET] = 5;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_REARTURRET] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_REARTURRET] = 0;

    gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_RAILGUN] = 5;
    gWeaponAIVar.TypeWeaponsActive[WEAPON_RAILGUN] = 0;
    gWeaponAIVar.TypeWeaponsFiredTime[WEAPON_RAILGUN] = 0;

    gWeaponAIVar.NumBikesNear_Player1 = 0;
    gWeaponAIVar.NumBikesNear_Player2 = 0;

    for (outer = 0; outer < 12; outer++) {
        for (inner = 0; inner < 12; inner++) {
            gWeaponAIVar.Bike2BikeAngle[inner][outer] = 0.0f;
            gWeaponAIVar.BikeBikeInFront[inner][outer] = UNSET;
        }
    }
}

/*
================
WeaponAIProcess

Lets each bike use its weapons in this frame, as soon as the race runs. A replay has its own input
================
*/
void WeaponAIProcess(tTime time)
{
    s32 i = 0;
    sCycleClass *pCycleVar = &gCycleVar;

    if (gGameVar.gameSubMode == GAME_SUBMODE_COUNTDOWN) {
        return;
    }

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return;
    }

    if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
        return;
    }

    WeaponAI_CalcGlobals();

    for (i = 0; i < pCycleVar->numCycles; i++) {
        WeaponAI_Controller(i, time);
    }
}

/*
================
WeaponAITerm

Resets the range and the number of weapons under way
================
*/
void WeaponAITerm(void)
{
    gWeaponAIVar.NumActiveAIWeps = 0;
    gWeaponAIVar.max_decision_range = 0.0f;
}

/*
================
WeaponAI_BikeWepCol

Notes that a weapon of one bike has hit another one, when that one is a computer rider
================
*/
void WeaponAI_BikeWepCol(s32 shooter, s32 target, tTime time)
{
    sCycle *pShooter = gCycleVar.pCycles[shooter];
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->type == CYCLE_TYPE_AI) {
        pTarget->WeaponAI.TotalFiredUpon++;
        pShooter->WeaponAI.TotalHits++;
        pTarget->WeaponAI.wepbikecoltime = time;
    }
}

/*
================
WeaponAIKillWeapon

Counts a computer rider's weapon out, when it is gone
================
*/
void WeaponAIKillWeapon(sWeapon *pWeapon)
{
    sCycle *pCycle = gCycleVar.pCycles[pWeapon->owner];

    if (pCycle->type == CYCLE_TYPE_AI) {
        gWeaponAIVar.NumActiveAIWeps--;
        gWeaponAIVar.TypeWeaponsActive[pWeapon->type]--;

        if (gWeaponAIVar.NumActiveAIWeps < 0) {
            gWeaponAIVar.NumActiveAIWeps = 0;
        }
        if (gWeaponAIVar.TypeWeaponsActive[pWeapon->type] < 0) {
            gWeaponAIVar.TypeWeaponsActive[pWeapon->type] = 0;
        }
    }
}

/*
================
WeaponAICreateWeapon

Counts a computer rider's new weapon, and notes the time
================
*/
void WeaponAICreateWeapon(sWeapon *pWeapon, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[pWeapon->owner];

    if (pCycle->type == CYCLE_TYPE_AI) {
        gWeaponAIVar.NumActiveAIWeps++;
        gWeaponAIVar.TypeWeaponsActive[pWeapon->type]++;
        gWeaponAIVar.TypeWeaponsFiredTime[pWeapon->type] = time;
    }
}

/*
================
WeaponAI_Controller

What a computer rider does with its weapon in this frame, by its state
================
*/
void WeaponAI_Controller(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    if (!WeaponAI_CheckFire(cycle, time)) {
        return;
    }

    PlayerWepControl(pCycle->pCurWeapon, time);

    switch (pCycle->WeaponAI.State) {
    case STOP_FIRE:
        WeaponAI_StopFire(cycle, time);
        break;

    case FIND_TARGET:
        WeaponAI_FindTarget(cycle, time);
        break;

    case WEAPON_CYCLE:
        WeaponAI_Cycle(cycle, time);
        break;

    case ONE_OFF_FIRE:
        PlayerWepState(pCycle->pCurWeapon, 1, time);
        WeaponAI_OneOffFire(cycle, time);
        break;

    case SUSTAIN_FIRE:
        PlayerWepState(pCycle->pCurWeapon, 1, time);
        WeaponAI_SustainFire(cycle, time);
        break;

    case CHARGE_FIRE:
        PlayerWepState(pCycle->pCurWeapon, 1, time);
        WeaponAI_ChargeFire(cycle, time);
        break;

    case AUTOMATIC_FIRE:
        PlayerWepState(pCycle->pCurWeapon, 1, time);
        WeaponAI_AutomaticFire(cycle, time);
        break;

    case HELD_FIRE:
        PlayerWepState(pCycle->pCurWeapon, 1, time);
        WeaponAI_HeldFire(cycle, time);
        break;

    case WAITING:
        WeaponAI_Waiting(cycle, time);
        break;
    }
}

/*
================
WeaponAI_SustainFire

Fires a weapon that shoots as long as it is held, until its time is over
================
*/
void WeaponAI_SustainFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepFire(pCycle->pCurWeapon, cycle, 1, time);

    if (time > pCycle->WeaponAI.SustainCounter + pCycle->WeaponAI.SustainTime) {
        pCycle->WeaponAI.State = STOP_FIRE;
    }
}

/*
================
WeaponAI_OneOffFire

Fires a weapon that shoots once, and stops when it has shot
================
*/
void WeaponAI_OneOffFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    if (PlayerWepFire(pCycle->pCurWeapon, cycle, 1, time) == 0) {
        pCycle->WeaponAI.State = STOP_FIRE;
    }
}

/*
================
WeaponAI_ChargeFire

Holds a weapon that is charged first, until its time is over
================
*/
void WeaponAI_ChargeFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepFire(pCycle->pCurWeapon, cycle, 1, time);

    if (time > pCycle->WeaponAI.SustainCounter + pCycle->WeaponAI.SustainTime) {
        pCycle->WeaponAI.State = STOP_FIRE;
    }
}

/*
================
WeaponAI_AutomaticFire

Fires an automatic weapon. Its time is 0, so it stops at once
================
*/
void WeaponAI_AutomaticFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepFire(pCycle->pCurWeapon, cycle, 1, time);

    if (time > pCycle->WeaponAI.SustainCounter + pCycle->WeaponAI.SustainTime) {
        pCycle->WeaponAI.State = STOP_FIRE;
    }
}

/*
================
WeaponAI_HeldFire

Fires a weapon that is held, until its time is over
================
*/
void WeaponAI_HeldFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepFire(pCycle->pCurWeapon, cycle, 1, time);

    if (time > pCycle->WeaponAI.SustainCounter + pCycle->WeaponAI.SustainTime) {
        pCycle->WeaponAI.State = STOP_FIRE;
    }
}

/*
================
WeaponAI_Waiting

Looks for a new target as soon as the pause after the last shot is over
================
*/
void WeaponAI_Waiting(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    if (time > pCycle->WeaponAI.LastTimeFired + pCycle->WeaponAI.Waiting) {
        pCycle->WeaponAI.LastTimeFired = 0;
        pCycle->WeaponAI.Waiting = 0;
        pCycle->WeaponAI.State = FIND_TARGET;
    }
}

/*
================
WeaponAI_StopFire

Lets the weapon go, and sets how long the rider waits until it looks for the next target
================
*/
void WeaponAI_StopFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepState(pCycle->pCurWeapon, 0, time);
    PlayerWepStop(pCycle->pCurWeapon, 0, time);

    pCycle->WeaponAI.SustainCounter = 0;
    pCycle->WeaponAI.SustainTime = 0;
    pCycle->WeaponAI.LastTimeFired = time;
    pCycle->WeaponAI.Waiting = pCycle->pCurWeapon->timeBetweenShots + RandomGetRange(2000, 8000);
    pCycle->WeaponAI.State = WAITING;
    pCycle->WeaponAI.AverageWeaponFired += pCycle->pCurWeapon->type;
    pCycle->WeaponAI.TotalShotsFired++;
}

/*
================
WeaponAI_Cycle

Goes through the weapons until the wanted one is there, and then begins to fire in the way that it needs
================
*/
void WeaponAI_Cycle(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    PlayerWepAICycle(pCycle->cycleNum, time);

    if (pCycle->WeaponAI.pCurrentWeapon == pCycle->pCurWeapon) {
        switch (pCycle->WeaponAI.pCurrentWeapon->mode) {
        case PLAYERWEP_MODE_ONE_OFF:
            pCycle->WeaponAI.State = ONE_OFF_FIRE;
            break;

        case PLAYERWEP_MODE_SUSTAIN:
            pCycle->WeaponAI.State = SUSTAIN_FIRE;
            pCycle->WeaponAI.SustainCounter = RandomGetRange(2000, 5000);
            pCycle->WeaponAI.SustainTime = time;
            break;

        case PLAYERWEP_MODE_HELD:
            pCycle->WeaponAI.State = HELD_FIRE;
            pCycle->WeaponAI.SustainCounter = RandomGetRange(2000, 5000);
            pCycle->WeaponAI.SustainTime = time;
            break;

        case PLAYERWEP_MODE_AUTOMATIC:
            pCycle->WeaponAI.State = AUTOMATIC_FIRE;
            pCycle->WeaponAI.SustainCounter = 0;
            pCycle->WeaponAI.SustainTime = 0;
            break;

        case PLAYERWEP_MODE_CHARGE:
            pCycle->WeaponAI.State = CHARGE_FIRE;
            pCycle->WeaponAI.SustainCounter = RandomGetRange(2000, 5000);
            pCycle->WeaponAI.SustainTime = time;
            break;
        }
    }
}

/*
================
WeaponAI_FindTarget

Looks for a target, and for the weapon for it
================
*/
void WeaponAI_FindTarget(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    WeaponAI_FindWepTargetCombination(pCycle->cycleNum, time);
}

/*
================
WeaponAI_CheckFire

Whether a computer rider thinks about its weapons at all: it lives, has one, and a player is near enough to see it
================
*/
bool WeaponAI_CheckFire(s32 cycle, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[cycle];

    if (!pCycle->pCurWeapon) {
        return false;
    }

    if (CycleIsDyingOrDead(pCycle) == true || !pCycle->bWeapons || pCycle->type != CYCLE_TYPE_AI) {
        return false;
    }

    if (gAIClass.raceAIBikeDetails[cycle].bike2bikeDistance[0] < gWeaponAIVar.max_decision_range) {
        return true;
    }

    if (gCycleVar.numCycles >= 2) {
        if (gGameVar.numPlayers == 2) {
            if (gAIClass.raceAIBikeDetails[cycle].bike2bikeDistance[1] < gWeaponAIVar.max_decision_range) {
                return true;
            }
        }
    }

    return false;
}

/*
================
WeaponAI_FindWepTargetCombination

Rates each weapon of a bike against each possible target, and takes the best pair.
BUG: the last weapon of the list is never rated, unless it is the only one
================
*/
void WeaponAI_FindWepTargetCombination(s32 shooter, tTime time)
{
    sPlayerWep *pList;
    sPlayerWep *pEndofList;
    sPlayerWep *pCurSelectedWeapon;
    f32 bestbias = -3000.0f;
    f32 tbias = 0.0f;
    s32 besttarget;
    s32 outer;
    sCycleClass *pCycleVar = &gCycleVar;    // our name
    sCycle *pShooter = pCycleVar->pCycles[shooter];

    pCurSelectedWeapon = pShooter->WeaponAI.pCurrentWeapon;
    besttarget = pShooter->WeaponAI.Target;

    for (outer = 0; outer < pCycleVar->numCycles; outer++) {
        if (WeaponAI_CalculateViableTarget(shooter, outer, time) == true) {
            pList = pShooter->pWeaponList;
            pEndofList = pShooter->pWeaponListEnd;

            if (pList == pEndofList) {
                tbias = WeaponAI_Rules(pList, shooter, outer, time);
                if (tbias > 0.0f) {
                    if (tbias > bestbias) {
                        bestbias = tbias;
                        besttarget = outer;
                        pCurSelectedWeapon = pList;
                    }
                }
            } else {
                do {
                    tbias = WeaponAI_Rules(pList, shooter, outer, time);
                    if (tbias > 0.0f) {
                        if (tbias > bestbias) {
                            bestbias = tbias;
                            besttarget = outer;
                            pCurSelectedWeapon = pList;
                        }
                    }
                    pList = pList->pNext;
                } while (pList != pEndofList);
            }
        }
    }

    if (bestbias != -3000.0f) {
        WeaponAI_BikeSetTarget(shooter, besttarget, pCurSelectedWeapon);
    }
}

/*
================
WeaponAI_CalculateViableTarget

Whether a bike can be a target: another one that lives, of another team, and not too far away
================
*/
s32 WeaponAI_CalculateViableTarget(s32 shooter, s32 target, tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;

    if (CycleIsDyingOrDead(pCycleVar->pCycles[target])) {
        return false;
    }

    if (target == shooter) {
        return false;
    }

    if (pCycleVar->pCycles[target]->team == pCycleVar->pCycles[shooter]->team) {
        return false;
    }

    if (gAIClass.raceAIBikeDetails[shooter].bike2bikeDistance[target] > 200.0f) {
        return false;
    }

    return true;
}

/*
================
WeaponAIBikeInnit

Resets what a bike knows about weapons, and buys those of a computer rider
================
*/
void WeaponAIBikeInnit(s32 bike)
{
    sCycle *pCycle = gCycleVar.pCycles[bike];

    pCycle->WeaponAI.LastTimeFired = 0;
    pCycle->WeaponAI.outofammo = 0;
    pCycle->WeaponAI.TotalFiredUpon = 0;
    pCycle->WeaponAI.TotalHits = 0;
    pCycle->WeaponAI.FriendlyHits = 0;
    pCycle->WeaponAI.AverageWeaponFired = 1;
    pCycle->WeaponAI.TotalShotsFired = 1;
    pCycle->WeaponAI.Target = -1;
    pCycle->WeaponAI.TargetedBy = -1;
    pCycle->WeaponAI.LastShotAtBy = -1;
    pCycle->WeaponAI.cycleDir = 2;
    pCycle->WeaponAI.cycleTime = 100;
    pCycle->WeaponAI.SustainCounter = 0;
    pCycle->WeaponAI.SustainTime = 0;
    pCycle->WeaponAI.State = FIND_TARGET;
    pCycle->WeaponAI.Waiting = 0;
    pCycle->WeaponAI.wepbikecoltime = -1;

    AIWeaponsPurchase(0, bike);

    pCycle->WeaponAI.pCurrentWeapon = pCycle->pCurWeapon;
}

/*
================
AIWepSetup

Gives a weapon what the riders' decisions need: its strength, range, direction and angle
================
*/
void AIWepSetup(sPlayerWep *pWep)
{
    pWep->AIWeaponStat.strength = gLevelVar.pLevelRes->pWeaponDetails->pWeapons[pWep->type - 1].Damage;
    pWep->AIWeaponStat.min_range = gLevelVar.pLevelRes->pWeaponDetails->pWeapons[pWep->type - 1].MinRange;
    pWep->AIWeaponStat.max_range = gLevelVar.pLevelRes->pWeaponDetails->pWeapons[pWep->type - 1].MaxRange;
    pWep->AIWeaponStat.direction = gLevelVar.pLevelRes->pWeaponDetails->pWeapons[pWep->type - 1].Direction;
    pWep->AIWeaponStat.arc_size = gLevelVar.pLevelRes->pWeaponDetails->pWeapons[pWep->type - 1].ArcSize;

    if (pWep->AIWeaponStat.max_range < pWep->AIWeaponStat.min_range) {
        pWep->AIWeaponStat.max_range = pWep->AIWeaponStat.min_range + 10.0f;
    }

    if (gWeaponAIVar.max_decision_range < pWep->AIWeaponStat.max_range) {
        gWeaponAIVar.max_decision_range = pWep->AIWeaponStat.max_range;
    }
}

/*
================
WeaponAIFireWeaponDetails

Notes a shot, and how long the rider waits until the next one
================
*/
void WeaponAIFireWeaponDetails(s32 shooter, sPlayerWep *pCurrentWeapon, tTime time)
{
    sCycle *pShooter = gCycleVar.pCycles[shooter];

    pShooter->WeaponAI.LastTimeFired = time;
    pShooter->WeaponAI.Waiting = pCurrentWeapon->timeBetweenShots + RandomGetRange(3000, 7000);
    pShooter->WeaponAI.AverageWeaponFired += pCurrentWeapon->type;
    pShooter->WeaponAI.TotalShotsFired++;
}

/*
================
WeaponAI_Rules

How good a weapon is for a target now: 0 if it cannot be used, and otherwise more for each point in its favour
================
*/
f32 WeaponAI_Rules(sPlayerWep *pWep, s32 shooter, s32 target, tTime time)
{
    eWeaponAICyclePos where;
    f32 result;
    f32 direction;

    direction = gWeaponAIVar.Bike2BikeAngle[shooter][target];
    where = gWeaponAIVar.BikeBikeInFront[shooter][target];

    result = WeaponAI_GeneralRules(pWep, shooter, target, time, direction, where);

    if (result <= 0.0f) {
        return 0.0f;
    }

    switch (pWep->type) {
    case WEAPON_VULCAN:
        result += WeaponAI_RulesVulcan(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_ROCKETS:
        result += WeaponAI_RulesRockets(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_REARBLASTERS:
        result += WeaponAI_RulesRearBlasters(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_HEATSEEKER:
        result += WeaponAI_RulesHeatSeeker(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_DISRUPTOR:
        result += WeaponAI_RulesDisruptor(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_LEECH:
        result += WeaponAI_RulesLeech(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_MICROMINES:
        result += WeaponAI_RulesMicroMines(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_EMP:
        result += WeaponAI_RulesEMP(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_FLASHMORTAR:
        result += WeaponAI_RulesFlashMortar(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_REARTURRET:
        result += WeaponAI_RulesRearTurret(pWep, shooter, target, time, direction, where);
        break;

    case WEAPON_RAILGUN:
        result += WeaponAI_RulesRailGun(pWep, shooter, target, time, direction, where);
        break;
    }

    return result;
}

/*
================
WeaponAI_GeneralRules

The rules that hold for every weapon: the target is on its side and in range, the team mate is out of the way, not too much is under way already, and
there is ammunition. Then come the points for a good occasion
================
*/
f32 WeaponAI_GeneralRules(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    f32 biasval = 10.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];
    sCycle *pTarget = gCycleVar.pCycles[target];
    sTeamDetails *pShooterDetails = AIGetTeamDetails(shooter);
    s8 Shooter_racePos;
    s8 Target_racePos;

    Shooter_racePos = gAIClass.raceAIBikeDetails[shooter].racePos;
    Target_racePos = gAIClass.raceAIBikeDetails[target].racePos;

    switch (pWep->AIWeaponStat.direction) {
    case 0:
        if (where == BEHIND) {
            return 0.0f;
        }

        // BUG: both sides are compared with the same value, so only this angle counts. The same below, and for the team mate
        if (direction >= pWep->AIWeaponStat.arc_size && direction <= pWep->AIWeaponStat.arc_size) {
            result = biasval;
        }
        break;

    case 1:
        if (where == AHEAD) {
            return 0.0f;
        }

        if (direction >= pWep->AIWeaponStat.arc_size && direction <= pWep->AIWeaponStat.arc_size) {
            result = biasval;
        }
        break;

    case 2:
        // to all sides
        break;
    }

    // don't hit the team mate
    if (gAIClass.raceAIBikeDetails[shooter].bike2bikeDistance[pShooter->teammate] <= gAIClass.raceAIBikeDetails[shooter].bike2bikeDistance[target]) {
        if (gWeaponAIVar.BikeBikeInFront[shooter][pShooter->teammate] == gWeaponAIVar.BikeBikeInFront[shooter][target]) {
            if (gWeaponAIVar.Bike2BikeAngle[shooter][pShooter->teammate] >= pWep->AIWeaponStat.arc_size
                    && gWeaponAIVar.Bike2BikeAngle[shooter][pShooter->teammate] <= pWep->AIWeaponStat.arc_size) {
                return 0.0f;
            }
        }
    }

    if (gAIClass.raceAIBikeDetails[shooter].bike2bikeDistance[pShooter->teammate] <= RandomGetRange(1, 20) + 5) {
        return 0.0f;
    }

    // not too many weapons of the computer riders at once
    if (pWep->type == WEAPON_MICROMINES) {
        if (gWeaponAIVar.TypeWeaponsActive[WEAPON_MICROMINES] + 6 > gWeaponAIVar.MaxTypeWeaponsActive[WEAPON_MICROMINES]) {
            return 0.0f;
        }

        if (gWeaponAIVar.NumActiveAIWeps + 6 > 10) {
            return 0.0f;
        }
    } else {
        if (gWeaponAIVar.TypeWeaponsActive[pWep->type] + pWep->numWeaponsPerShot > gWeaponAIVar.MaxTypeWeaponsActive[pWep->type]) {
            return 0.0f;
        }

        if (gWeaponAIVar.NumActiveAIWeps + pWep->numWeaponsPerShot > 10) {
            return 0.0f;
        }
    }

    if (gAIClass.raceAIBikeDetails[shooter].bike2bikeDistance[target] >= pWep->AIWeaponStat.max_range) {
        return 0.0f;
    }

    if (pShooter->ammo - pWep->ammoUsage < 1.0f) {
        return 0.0f;
    }

    if (pShooter->ammo - pWep->ammoUsage >= gAIClass.pTeamDetails[shooter].minHappyAmmo) {
        result += biasval;
    }

    if ((int) pTarget->shield < pWep->AIWeaponStat.strength) {
        result += biasval;
    }

    if (pWep->type == pShooterDetails->PreferredWeapon - 1) {
        result += biasval;
    }

    if (pShooter->WeaponAI.LastShotAtBy == target) {
        result += biasval;
    }

    if (pTarget->type != CYCLE_TYPE_AI) {
        result += biasval;
    }

    if (Target_racePos > 2) {
        result += biasval;
    }

    if (Shooter_racePos > 6) {
        result += biasval;
    }

    return result;
}

/*
================
WeaponAI_RulesVulcan

Points for firing when the bike rides nearly straight on
================
*/
f32 WeaponAI_RulesVulcan(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];

    if (pShooter->control.steering < 0.2 && pShooter->control.steering > -0.2) {
        result = 10.0f;
    }

    return result;
}

/*
================
WeaponAI_RulesRockets

Rather not against a player
================
*/
f32 WeaponAI_RulesRockets(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = -10.0f;
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->type == CYCLE_TYPE_AI) {
        result = 0.0f;
    }

    return result;
}

/*
================
WeaponAI_RulesRearBlasters

No rules of its own
================
*/
f32 WeaponAI_RulesRearBlasters(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    return 0.0f;
}

/*
================
WeaponAI_RulesHeatSeeker

No rules of its own
================
*/
f32 WeaponAI_RulesHeatSeeker(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    return 0.0f;
}

/*
================
WeaponAI_RulesDisruptor

No rules of its own
================
*/
f32 WeaponAI_RulesDisruptor(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    return 0.0f;
}

/*
================
WeaponAI_RulesLeech

Points when the bike needs ammunition or shield itself
================
*/
f32 WeaponAI_RulesLeech(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];
    sTeamDetails *pShooterDetails = AIGetTeamDetails(shooter);    // our name

    if (pShooter->ammo < pShooterDetails->minHappyAmmo || (int) pShooter->shield < pShooterDetails->minHappyShield) {
        result = 10.0f;
    }

    return result;
}

/*
================
WeaponAI_RulesMicroMines

Points in a bend, where the mines lie in the way of those behind
================
*/
f32 WeaponAI_RulesMicroMines(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];

    if (pShooter->control.steering > 0.29 || pShooter->control.steering < -0.29) {
        result = 10.0f;
    }

    return result;
}

/*
================
WeaponAI_RulesEMP

Points against a target that has a leech in use, or that is just taking another weapon and aims at this bike
================
*/
f32 WeaponAI_RulesEMP(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    f32 biasval = 10.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->pCurWeapon) {
        if (pTarget->pCurWeapon->type == WEAPON_LEECH) {
            result += biasval;
        }
    }

    if (pTarget->bWeaponChanging == true && pShooter->WeaponAI.TargetedBy == target) {
        result += biasval;
    }

    return result;
}

/*
================
WeaponAI_RulesFlashMortar

Points against a player, and against one that is locked on to this bike
================
*/
f32 WeaponAI_RulesFlashMortar(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    f32 biasval = 10.0f;
    sCycle *pTarget = gCycleVar.pCycles[target];

    if (pTarget->type != CYCLE_TYPE_AI) {
        result += biasval;
    }

    if (pTarget->lockon.lockedOnToHim == shooter) {
        result += biasval;
    }

    return result;
}

/*
================
WeaponAI_RulesRearTurret

Whenever it is possible at all
================
*/
f32 WeaponAI_RulesRearTurret(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    return 100.0f;
}

/*
================
WeaponAI_RulesRailGun

Many points when the bike rides straight on
================
*/
f32 WeaponAI_RulesRailGun(sPlayerWep *pWep, s32 shooter, s32 target, tTime time, f32 direction, eWeaponAICyclePos where)
{
    f32 result = 0.0f;
    sCycle *pShooter = gCycleVar.pCycles[shooter];

    if (pShooter->control.steering < 0.1 && pShooter->control.steering > -0.1) {
        result = 20.0f;
    }

    return result;
}

/*
================
AIWeaponsPurchase

Gives a computer rider weapons and equipment, by the table of its team. How many it gets depends on the first player's engine. Always returns 0
================
*/
u32 AIWeaponsPurchase(tTime time, s32 bikenum)
{
    sWeaponTable *pBothTables = gLevelVar.pLevelRes->pAIWeaponBuying;
    sWeaponResource *pWeaponValues = gLevelVar.pLevelRes->pWeaponDetails;
    sEquipmentData *pEquipmentValuesTable;
    u8 inner;
    u8 equipcounter = 0;
    u8 racenum;
    u8 equipment;
    u8 *pEquipmentTable;
    sCycle *pCycle;

    pEquipmentValuesTable = pWeaponValues->pEquipment;
    pEquipmentTable = pBothTables->pEquipmentTable;

    pCycle = gCycleVar.pCycles[bikenum];

    racenum = gGameDataVar.players[0].engineNumber * 2;

    pCycle->itemList[PLAYERITEM_AMMO_MAX].val = pEquipmentValuesTable[15].Level;
    pCycle->itemList[PLAYERITEM_AMMO_CHARGE].val = pEquipmentValuesTable[16].Level;
    pCycle->itemList[PLAYERITEM_SHIELD_CHARGE].val = pEquipmentValuesTable[17].Level;
    pCycle->itemList[PLAYERITEM_SHIELD_MAX].val = pEquipmentValuesTable[18].Level;

    if (racenum < 1) {
        racenum = 1;
    }
    if (racenum > 30) {
        racenum = 30;
    }

    for (inner = 0; inner < racenum; inner++) {
        equipment = pEquipmentTable[inner * 6 + pCycle->team];

        if (equipment != 255) {
            if (equipment < 12) {
                PlayerWepAdd(bikenum, equipment, time);
            } else {
                equipcounter++;
                pCycle->itemList[equipcounter].level = 0;

                switch (equipment - 11) {
                case PLAYERITEM_AMMO_MAX:
                    pCycle->itemList[PLAYERITEM_AMMO_MAX].val = pEquipmentValuesTable[15].Level * 1.5;
                    break;

                case PLAYERITEM_SHIELD_CHARGE:
                    pCycle->itemList[PLAYERITEM_SHIELD_CHARGE].val = pEquipmentValuesTable[17].Level * 1.12;
                    break;

                case PLAYERITEM_AMMO_CHARGE:
                    pCycle->itemList[PLAYERITEM_AMMO_CHARGE].val = pEquipmentValuesTable[16].Level * 1.55;
                    break;

                case PLAYERITEM_SHIELD_MAX:
                    pCycle->itemList[PLAYERITEM_SHIELD_MAX].val = pEquipmentValuesTable[18].Level * 1.5;
                    break;
                }
            }
        }
    }

    gCycleVar.pCycles[bikenum]->pCurWeapon = gCycleVar.pCycles[bikenum]->pWeaponList;
    CycleWeaponsPodSelect(gCycleVar.pCycles[bikenum], 0);

    return 0;
}

/*
================
WeaponAI_BikeAvoidWeapons

How a computer rider steers to avoid what has been fired, from -1.5 to 1.5. For a moment after a hit it only staggers
================
*/
f32 WeaponAI_BikeAvoidWeapons(s32 cycle, tTime time)
{
    sWeapon *pWeapon;
    sCycle *pCycle = gCycleVar.pCycles[cycle];
    f32 angle = 0.0f;

    if (pCycle->WeaponAI.wepbikecoltime != -1) {
        angle = (RandomGetRange(1, 2000) - 1000) * 0.001f;

        if (time > pCycle->WeaponAI.wepbikecoltime + 100) {
            pCycle->WeaponAI.wepbikecoltime = -1;
        }
    } else {
        pWeapon = gWeaponVar.pList;

        while (pWeapon) {
            if (pWeapon->owner != cycle) {
                angle += WeaponAICycleAvoidWeapon(cycle, pWeapon);
            }

            pWeapon = pWeapon->pNext;
        }
    }

    if (angle < -1.5f) {
        angle = -1.5f;
    }

    if (angle > 1.5f) {
        angle = 1.5f;
    }

    return angle;
}

/*
================
WeaponAICycleAvoidWeapon

How a bike steers to avoid one weapon: 0 if that is not in front of it or passes at another time
================
*/
f32 WeaponAICycleAvoidWeapon(s32 cycle, sWeapon *pWeapon)
{
    f32 angle = 0.0f;
    sCycle *pCycle1;
    sMat33 object1Inv;
    sMat33 cycle1Mat;
    sMat33 cycle2Mat;
    f32 timeToMeet1;
    f32 timeToMeet2;
    sVec3 v1;
    sVec3 vecC1ToC2;
    f32 xDist;
    f32 velocity1;
    f32 velocity2;

    pCycle1 = gCycleVar.pCycles[cycle];

    if (pCycle1->pos.x > pWeapon->pos.x + 6.0f || pCycle1->pos.x < pWeapon->pos.x - 6.0f) {
        return angle;
    }

    if (pCycle1->pos.y > pWeapon->pos.y + 6.0f || pCycle1->pos.y < pWeapon->pos.y - 6.0f) {
        return angle;
    }

    if (pCycle1->pos.z > pWeapon->pos.z + 6.0f || pCycle1->pos.z < pWeapon->pos.z - 6.0f) {
        return angle;
    }

    // the weapon as the bike sees it
    Mat33_CopyInverse(&object1Inv, &pCycle1->control.matrix);
    Mat33_SetIdentity(&cycle1Mat);
    Mat33_Mul(&cycle2Mat, &pWeapon->mat, &object1Inv);

    v1.x = pWeapon->pos.x - pCycle1->control.position.x;
    v1.y = pWeapon->pos.y - pCycle1->control.position.y;
    v1.z = pWeapon->pos.z - pCycle1->control.position.z;
    Vec3_MulMat(&vecC1ToC2, &v1, &object1Inv);

    xDist = vecC1ToC2.x;
    if (fabsf(xDist) > 6.0f) {
        return angle;
    }

    if (fabsf(vecC1ToC2.y) > 6.0f) {
        return angle;
    }

    velocity1 = pCycle1->control.speed;
    if (fabsf(vecC1ToC2.z) > velocity1 * 6.0f) {
        return angle;
    }

    if (vecC1ToC2.z < 0.0f) {
        return angle;
    }

    // it moves away to the side
    if (cycle2Mat.Xx > 0.0f && xDist > 0.0f) {
        return 0.0f;
    }

    if (cycle2Mat.Xx < 0.0f && xDist < 0.0f) {
        return 0.0f;
    }

    velocity2 = pWeapon->speed;
    timeToMeet2 = xDist / (velocity1 * cycle2Mat.Zx);
    timeToMeet1 = timeToMeet2 * cycle2Mat.Zz * velocity1 / (cycle1Mat.Zz * velocity2);

    if (timeToMeet1 < timeToMeet2 - 1.0f || timeToMeet2 < timeToMeet1 - 1.0f) {
        if (xDist > 0.0f) {
            angle = -0.3f;
        } else if (xDist < 0.0f) {
            angle = 0.3f;
        }
    }

    return angle;
}

/*
================
WeaponAI_CalcGlobals

Works out for every pair of bikes which one is in front and at what angle, who are team mates, and how many bikes are near the players
================
*/
void WeaponAI_CalcGlobals(void)
{
    sCycleClass *pCycleVar = &gCycleVar;
    s32 inner = 0;
    s32 outer = 0;
    s32 counter = 0;
    f32 angle;
    f32 front = 0.0f;

    gWeaponAIVar.NumBikesNear_Player1 = 0;
    gWeaponAIVar.NumBikesNear_Player2 = 0;

    for (counter = 0; counter < pCycleVar->numCycles; counter++) {
        if (gAIClass.raceAIBikeDetails[counter].bike2bikeDistance[0] < gWeaponAIVar.max_decision_range) {
            gWeaponAIVar.NumBikesNear_Player1++;
        }

        if (gAIClass.raceAIBikeDetails[counter].bike2bikeDistance[1] < gWeaponAIVar.max_decision_range) {
            gWeaponAIVar.NumBikesNear_Player2++;
        }
    }

    for (outer = 0; outer < pCycleVar->numCycles; outer++) {
        for (inner = 0; inner < pCycleVar->numCycles; inner++) {
            angle = 0.0f;
            front = 0.0f;
            gWeaponAIVar.Bike2BikeAngle[inner][outer] = angle;
            gWeaponAIVar.BikeBikeInFront[inner][outer] = UNSET;

            if (inner != outer) {
                angle = AIGetCycleToCycleAngle(inner, outer, &front);
                gWeaponAIVar.Bike2BikeAngle[inner][outer] = angle;

                if (front >= 0.0) {
                    gWeaponAIVar.BikeBikeInFront[inner][outer] = AHEAD;
                } else {
                    gWeaponAIVar.BikeBikeInFront[inner][outer] = BEHIND;
                }

                if (pCycleVar->pCycles[inner]->team == pCycleVar->pCycles[outer]->team) {
                    pCycleVar->pCycles[inner]->teammate = outer;
                }
            }
        }
    }
}

/*
================
WeaponAI_BikeSetTarget

Gives a bike its target and the weapon for it. It then changes to that weapon
================
*/
void WeaponAI_BikeSetTarget(s32 shooter, s32 target, sPlayerWep *pWep)
{
    sCycle *pShooter = gCycleVar.pCycles[shooter];
    sCycle *pTarget = gCycleVar.pCycles[target];

    pTarget->WeaponAI.LastShotAtBy = shooter;
    pTarget->WeaponAI.TargetedBy = shooter;
    pShooter->WeaponAI.Target = target;
    pShooter->WeaponAI.pCurrentWeapon = pWep;
    pShooter->WeaponAI.State = WEAPON_CYCLE;
}
