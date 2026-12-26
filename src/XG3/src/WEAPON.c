// WEAPON.c -- what has been fired: missiles, mines, shots and beams, how they fly, what they hit and what that does to the bikes

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "control/inc/control.h"
#include "xg3/inc/cycle.h"

sWeaponClass gWeaponVar;

/*
================
WeaponInit

Creates the memory pool for what is fired. The list is empty
================
*/
void WeaponInit(void)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    MemFragPoolCreate(&pWeaponVars->pPool, 10, 60, sizeof(sWeapon), 0);

    pWeaponVars->pList = NULL;
    pWeaponVars->numWeapons = 0;
}

/*
================
WeaponCreate

Fires something: it gets its place at the end of the list and is set up for its type
================
*/
sWeapon *WeaponCreate(tTime time, sWeaponDef *pDef, sPlayerWep *pPlWep)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pTheNewWeapon;

    pTheNewWeapon = MemFragCreate(pWeaponVars->pPool);

    pTheNewWeapon->type = pDef->type;
    pTheNewWeapon->owner = pDef->owner;
    pTheNewWeapon->target = pDef->target;
    pTheNewWeapon->pos = pDef->pos;
    pTheNewWeapon->angle = 0;
    pTheNewWeapon->angleMode = 0;
    pTheNewWeapon->child = pDef->child;
    pTheNewWeapon->pAINode = NULL;
    pTheNewWeapon->damage = pDef->damage;

    pTheNewWeapon->sfx1.handle = -1;
    pTheNewWeapon->sfx1.num = 0;
    pTheNewWeapon->sfx2.handle = -1;
    pTheNewWeapon->sfx2.num = 0;
    pTheNewWeapon->sfxCol.handle = -1;
    pTheNewWeapon->sfxCol.num = 0;

    pTheNewWeapon->pParentPlayerwep = pPlWep;

    WeaponAllocateFunctions(pTheNewWeapon);

    pTheNewWeapon->pSetupFn(pTheNewWeapon, time);

    pTheNewWeapon->pNext = NULL;
    pTheNewWeapon->pPrev = NULL;

    pTheNewWeapon->timeStarted = time;

    if (pWeaponVars->numWeapons == 0) {
        pWeaponVars->pList = pTheNewWeapon;
        pTheNewWeapon->pPrev = NULL;
    } else {
        sWeapon *pFindEnd;

        pFindEnd = pWeaponVars->pList;

        while (pFindEnd->pNext) {
            pFindEnd = pFindEnd->pNext;
        }

        pFindEnd->pNext = pTheNewWeapon;
        pTheNewWeapon->pPrev = pFindEnd;
    }

    pWeaponVars->numWeapons++;

    WeaponAICreateWeapon(pTheNewWeapon, time);

    return pTheNewWeapon;
}

/*
================
WeaponAllocateFunctions

Gives a weapon the functions of its type
================
*/
void WeaponAllocateFunctions(sWeapon *pWeapon)
{
    switch (pWeapon->type) {
    case WEAPON_VULCAN:
        pWeapon->pSetupFn = WeaponSetupVulcan;
        pWeapon->pControlFn = WeaponControlVulcan;
        pWeapon->pTerminateFn = WeaponTerminateVulcan;
        pWeapon->pWorldColFn = WeaponWorldColVulcan;
        pWeapon->pBikeColFn = WeaponBikeColVulcan;
        break;
    case WEAPON_ROCKETS:
        pWeapon->pSetupFn = WeaponSetupRockets;
        pWeapon->pControlFn = WeaponControlRockets;
        pWeapon->pTerminateFn = WeaponTerminateRockets;
        pWeapon->pWorldColFn = WeaponWorldColRockets;
        pWeapon->pBikeColFn = WeaponBikeColRockets;
        break;
    case WEAPON_REARBLASTERS:
        pWeapon->pSetupFn = WeaponSetupRearblasters;
        pWeapon->pControlFn = WeaponControlRearblasters;
        pWeapon->pTerminateFn = WeaponTerminateRearblasters;
        pWeapon->pWorldColFn = WeaponWorldColRearblasters;
        pWeapon->pBikeColFn = WeaponBikeColRearblasters;
        break;
    case WEAPON_HEATSEEKER:
        pWeapon->pSetupFn = WeaponSetupHeatseeker;
        pWeapon->pControlFn = WeaponControlHeatseeker;
        pWeapon->pTerminateFn = WeaponTerminateHeatseeker;
        pWeapon->pWorldColFn = WeaponWorldColHeatseeker;
        pWeapon->pBikeColFn = WeaponBikeColHeatseeker;
        break;
    case WEAPON_DISRUPTOR:
        pWeapon->pSetupFn = WeaponSetupDisruptor;
        pWeapon->pControlFn = WeaponControlDisruptor;
        pWeapon->pTerminateFn = WeaponTerminateDisruptor;
        pWeapon->pWorldColFn = WeaponWorldColDisruptor;
        pWeapon->pBikeColFn = WeaponBikeColDisruptor;
        break;
    case WEAPON_LEECH:
        pWeapon->pSetupFn = WeaponSetupLeech;
        pWeapon->pControlFn = WeaponControlLeech;
        pWeapon->pTerminateFn = WeaponTerminateLeech;
        pWeapon->pWorldColFn = WeaponWorldColLeech;
        pWeapon->pBikeColFn = WeaponBikeColLeech;
        break;
    case WEAPON_MICROMINES:
        pWeapon->pSetupFn = WeaponSetupMicromines;
        pWeapon->pControlFn = WeaponControlMicromines;
        pWeapon->pTerminateFn = WeaponTerminateMicromines;
        pWeapon->pWorldColFn = WeaponWorldColMicromines;
        pWeapon->pBikeColFn = WeaponBikeColMicromines;
        break;
    case WEAPON_EMP:
        pWeapon->pSetupFn = WeaponSetupEMP;
        pWeapon->pControlFn = WeaponControlEMP;
        pWeapon->pTerminateFn = WeaponTerminateEMP;
        pWeapon->pWorldColFn = WeaponWorldColEMP;
        pWeapon->pBikeColFn = WeaponBikeColEMP;
        break;
    case WEAPON_FLASHMORTAR:
        pWeapon->pSetupFn = WeaponSetupFlashmortar;
        pWeapon->pControlFn = WeaponControlFlashmortar;
        pWeapon->pTerminateFn = WeaponTerminateFlashmortar;
        pWeapon->pWorldColFn = WeaponWorldColFlashmortar;
        pWeapon->pBikeColFn = WeaponBikeColFlashmortar;
        break;
    case WEAPON_REARTURRET:
        pWeapon->pSetupFn = WeaponSetupRearturret;
        pWeapon->pControlFn = WeaponControlRearturret;
        pWeapon->pTerminateFn = WeaponTerminateRearturret;
        pWeapon->pWorldColFn = WeaponWorldColRearturret;
        pWeapon->pBikeColFn = WeaponBikeColRearturret;
        break;
    case WEAPON_RAILGUN:
        pWeapon->pSetupFn = WeaponSetupRailgun;
        pWeapon->pControlFn = WeaponControlRailgun;
        pWeapon->pTerminateFn = WeaponTerminateRailgun;
        pWeapon->pWorldColFn = WeaponWorldColRailgun;
        pWeapon->pBikeColFn = WeaponBikeColRailgun;
        break;
    }
}

/*
================
WeaponDestroy

Takes a weapon out of the list, the collision and the counts of the AI, and gives its memory back
================
*/
void WeaponDestroy(sWeapon *pWeapon)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    if (pWeapon->pParentPlayerwep) {
        if (pWeapon->pParentPlayerwep->pWeapon) {
            pWeapon->pParentPlayerwep->pWeapon = NULL;
        }
    }

    if (pWeapon->oColValid) {
        OC_DeleteObject(&pWeapon->oCol);
    }

    if (pWeapon->pPrev) {
        if (pWeapon->pNext) {
            pWeapon->pPrev->pNext = pWeapon->pNext;
            pWeapon->pNext->pPrev = pWeapon->pPrev;
        } else {
            pWeapon->pPrev->pNext = NULL;
        }
    }

    if (!pWeapon->pPrev) {
        if (pWeaponVars->pList->pNext) {
            pWeaponVars->pList = pWeapon->pNext;
            pWeaponVars->pList->pPrev = NULL;
        } else {
            pWeaponVars->pList->pNext = NULL;
            pWeaponVars->pList->pPrev = NULL;
            pWeaponVars->pList = NULL;
        }
    }

    WeaponAIKillWeapon(pWeapon);
    MemFragDelete(pWeaponVars->pPool, pWeapon);

    pWeaponVars->numWeapons--;
    if (pWeaponVars->numWeapons == 0) {
        pWeaponVars->pList = NULL;
    }
}

/*
================
WeaponTypeChangeAll

Counts the weapons of a bike among those that the weapon AI looks at, if type is that of a player
================
*/
void WeaponTypeChangeAll(s32 owner, s32 type)
{
    sWeapon *pWeapon = gWeaponVar.pList;

    while (pWeapon) {
        if (type < CYCLE_TYPE_AI && pWeapon->owner == owner) {
            gWeaponAIVar.NumActiveAIWeps++;
            gWeaponAIVar.TypeWeaponsActive[pWeapon->type]++;
        }

        pWeapon = pWeapon->pNext;
    }
}

/*
================
WeaponTerm

Destroys all weapons, from the last to the first, and gives the pool back
================
*/
void WeaponTerm(void)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    s32 i;
    s32 numDel;
    sWeapon *pWeapon;
    sWeapon *pWeaponStore;

    numDel = pWeaponVars->numWeapons;
    pWeapon = pWeaponVars->pList;

    for (i = 0; i < numDel - 1; i++) {
        pWeapon = pWeapon->pNext;
    }

    for (i = 0; i < numDel; i++) {
        pWeaponStore = pWeapon->pPrev;
        WeaponDestroy(pWeapon);
        pWeapon = pWeaponStore;
    }

    MemFragPoolDelete(&pWeaponVars->pPool);
}

/*
================
WeaponTestExpiry

Ends a weapon when its time is over. Returns 1 then, and otherwise 2
================
*/
s32 WeaponTestExpiry(sWeapon *pWeapon, tTime time)
{
    if (pWeapon->timeWhenEnds == -1) {
        return 2;
    }

    if (pWeapon->timeWhenEnds < time) {
        pWeapon->pTerminateFn(pWeapon);
        return 1;
    }

    return 2;
}

/*
================
WeaponProcessAll

Moves all weapons, once per frame, and looks after the bikes that they hold
================
*/
void WeaponProcessAll(tTime time)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pWeapon;
    s32 ct;

    WeaponAffectProcessAll(time);

    for (ct = 0, pWeapon = pWeaponVars->pList; ct < pWeaponVars->numWeapons; ct++, pWeapon = pWeapon->pNext) {
        // BUG: a weapon that ends here has given its memory back before pNext is read, and with one weapon less the last one isn't moved this time
        pWeapon->pControlFn(pWeapon, time);
    }
}

/*
================
WeaponSetupVulcan

Starts a shot of the vulcan at one of the two barrels. Where the track in front of the bike rises it is aimed a little up
================
*/
void WeaponSetupVulcan(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sVec3 vel = { 0.0f, 0.0f, 0.56f };
    sOC_WeaponSetup ocol;
    float len;
    sSkeletonNode *pNode;

    if (pWeapon->pParentPlayerwep->podCur == 1) {
        pNode = pWeapon->pParentPlayerwep->pNode1;
        pWeapon->angle = 0;
    } else {
        pNode = pWeapon->pParentPlayerwep->pNode2;
        pWeapon->angle = 1;
    }

    pWeapon->pos = pNode->pos;
    pWeapon->timeWhenEnds = time + 3000;

    pWeapon->speed = 3.0f;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = pWeapon->speed;

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->oColValid = true;
    pWeapon->target = -1;
    pWeapon->mode = 0;

    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->pos;
    ocol.pOldPos = &pWeapon->oldPos;
    ocol.radius = 0.1f;
    ocol.representation = 1;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->mat = pOwner->mat;

    {
        sVec3 posStart;
        sVec3 posEnd;
        sVec3 pos2;

        // the track below a point in front of the bike
        posStart.x = 0.0f;
        posStart.y = 7.0f;
        posStart.z = 35.0f;
        Vec3_MulMat(&pos2, &posStart, &pWeapon->mat);
        Vec3_Add(&posStart, &pos2, &pWeapon->pos);

        posEnd.x = 0.0f;
        posEnd.y = -14.0f;
        posEnd.z = 0.0f;
        Vec3_MulMat(&pos2, &posEnd, &pWeapon->mat);
        Vec3_Add(&posEnd, &pos2, &posStart);

        ColX_BuildRay(&pWeapon->ray, &posStart, &posEnd);
        pWeapon->pPoly = ColX_FoolProofRayCastHandlesOW(&pWeapon->ray, gpOctTree->pNodes);

        if (pWeapon->pPoly) {
            Vec3_Sub(&pos2, &posStart, &pWeapon->ray.e);
            len = Vec3_Len(&pos2) - 7.6;

            if (len < 0.0f) {
                vel.y -= len * pOwner->control.speed * 0.1f;
            }
        }
    }

    Vec3_MulMat(&pWeapon->vel, &vel, &pWeapon->mat);

    pWeapon->pVfx = VfxAddNew(0x34A, pWeapon, 0, NULL, NULL, NULL, "Vulcan cannon bullet");
    pWeapon->pVfx2 = VfxAddNew(0x34A, pWeapon, 0, NULL, NULL, NULL, "Vulcan cannon bullet 2");

    XGSfxPlay3D(gXGSfxVar.vags[1], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
}

/*
================
WeaponControlVulcan

Moves a shot of the vulcan straight on
================
*/
void WeaponControlVulcan(sWeapon *pWeapon, tTime time)
{
    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    pWeapon->oldPos = pWeapon->pos;

    pWeapon->pos.x += pWeapon->vel.x;
    pWeapon->pos.y += pWeapon->vel.y;
    pWeapon->pos.z += pWeapon->vel.z;
}

/*
================
WeaponTerminateVulcan

Ends a shot of the vulcan
================
*/
void WeaponTerminateVulcan(sWeapon *pWeapon)
{
    if (pWeapon->pVfx) {
        VfxDelete(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxDelete(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColVulcan

A shot of the vulcan hits the track and ends there
================
*/
void WeaponWorldColVulcan(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;
    pWep->timeWhenEnds = 0;

    VfxAddNew(0, NULL, 0, NULL, &pRep->poi, NULL, "Vulcan cannon hit");
    XGSfxPlay3D(gXGSfxVar.vags[24], 255, 256, &pRep->poi, gCycleVar.pCycles[pWep->owner]->sfxScreen | 0x44, 14.0f);
}

/*
================
WeaponBikeColVulcan

A shot of the vulcan hits a bike other than its owner's, and takes some of the shield
================
*/
void WeaponBikeColVulcan(sObjObjColRep *pRep)
{
    sWeapon *pWep;
    sCycle *pCycle;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->owner != pCycle->cycleNum) {
        pWep->timeWhenEnds = 0;
        pWep->mode = 1;

        VfxAddNew(0x247, pCycle, 0, NULL, NULL, NULL, "Vulcan cannon hit");
        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 5, 5);
        pCycle->InterestMask |= 8;
        VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");
        XGSfxPlay3D(gXGSfxVar.vags[23], 255, 256, &pWep->pos, pCycle->sfxScreen | 0x44, 14.0f);
        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponSetupRockets

Starts one of the two rockets, a little faster than its bike. bezPos is 1 as long as it flies free, and 0 when it has the track below it
================
*/
void WeaponSetupRockets(sWeapon *pWeapon, tTime time)
{
    sVec3 vel = { 0.0f, 0.0f, 0.01f };
    sOC_WeaponSetup ocol;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sSkeletonNode *pNode;
    f32 len;
    sVec3 pos;
    sVec3 pos2;

    if (pWeapon->child == 0) {
        pNode = pWeapon->pParentPlayerwep->pNode1;
    } else {
        pNode = pWeapon->pParentPlayerwep->pNode2;
    }

    pWeapon->pos = pNode->pos;
    pWeapon->timeWhenEnds = time + 4000;

    len = pOwner->control.speed;
    len += 0.01f;
    vel.z = len;
    pWeapon->speed = len;
    pWeapon->acc = 0.0f;
    Vec3_MulMat(&pWeapon->vel, &vel, &pOwner->mat);

    pWeapon->pVfx = VfxAddNew(0x34A, pWeapon, 0, NULL, NULL, NULL, "Rocket smoke");
    pWeapon->pVfx2 = VfxAddNew(0x130A, pWeapon, 0, NULL, NULL, NULL, "Rocket flare");
    pWeapon->pVfx3 = VfxAddNew(0x130A, pWeapon, 0, NULL, NULL, NULL, "Rocket flame");

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;

    pWeapon->oColValid = true;
    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->pos;
    ocol.pOldPos = &pWeapon->oldPos;
    ocol.radius = 0.1f;
    ocol.representation = 1;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->mat = pOwner->mat;

    pWeapon->pAINode = WeaponGetNearestNode(pWeapon);
    pWeapon->pMiscAINode = pWeapon->pAINode;

    pos.x = 0.0f;
    pos.y = -3.0f;
    pos.z = 0.0f;
    Vec3_MulMat(&pos2, &pos, &pWeapon->mat);
    Vec3_Add(&pos, &pos2, &pWeapon->pos);
    ColX_BuildRay(&pWeapon->ray, &pWeapon->pos, &pos);

    pWeapon->pPoly = ColX_FoolProofRayCastHandlesOW(&pWeapon->ray, gpOctTree->pNodes);

    if (pWeapon->pPoly) {
        pWeapon->bezPos = 0.0;
    } else {
        pWeapon->bezPos = 1.0;
    }

    // the height that it keeps above the track
    Vec3_Sub(&pos2, &pWeapon->pos, &pWeapon->ray.e);
    len = Vec3_Len(&pos2);
    pWeapon->miscPos.y = len;

    XGSfxPlay3D(gXGSfxVar.vags[12], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 0x44, 14.0f);

    pWeapon->sfx1.pitch = 256;
    pWeapon->sfx1.vol = 220;
    pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos, pOwner->sfxScreen | 0x44, 14.0f);
}

/*
================
WeaponControlRockets

Moves a rocket: it gets faster, follows the track at its height, and turns with the ground below it. Without ground it flies straight on
================
*/
void WeaponControlRockets(sWeapon *pWeapon, tTime time)
{
    sMat33 final;
    sVec3 delta2;
    f32 angle;
    sVec3 endPos;
    sVec3 endPos2;
    sP2Poly *pPoly;
    sVec3 vel;
    sVec3 norm;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    f32 len;    // our name

    if (pWeapon->sfx1.handle == -1) {
        pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                pOwner->sfxScreen | 0x44, 14.0f);
    } else {
        pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                pOwner->sfxScreen | 0x48, 14.0f);
    }

    pWeapon->oldPos = pWeapon->pos;

    if (pWeapon->acc < 1.8f) {
        pWeapon->speed = pOwner->control.speed + pWeapon->acc;

        if (pWeapon->acc < 0.6f) {
            pWeapon->acc += 0.006f;
        } else {
            pWeapon->acc += 0.015f;
        }
    }

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    if (pWeapon->bezPos == 1.0) {
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);
        return;
    }

    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);

    delta2.x = 0.0f;
    delta2.y = -3.0f;
    delta2.z = 0.0f;
    Vec3_MulMat(&endPos, &delta2, &pWeapon->mat);
    Vec3_Add(&endPos2, &endPos, &pWeapon->pos);
    ColX_BuildRay(&pWeapon->ray, &pWeapon->pos, &endPos2);

    pPoly = ColX_FoolProofRayCastHandlesOW(&pWeapon->ray, gpOctTree->pNodes);

    if (!pPoly) {
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);
        pWeapon->bezPos = 1.0;
        return;
    }

    if (pPoly->mat == 2 || pPoly->mat == 3) {
        VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Rocket flash");
        pWeapon->pTerminateFn(pWeapon);
        return;
    }

    Vec3_Sub(&delta2, &pWeapon->pos, &pWeapon->ray.e);
    len = Vec3_Len(&delta2);

    // another piece of the track: turn with it
    if (pPoly != pWeapon->pPoly) {
        sVec3 vecX;
        sVec3 vecY;
        sVec3 vecZ;
        sVec3 Zpre = { 0.0f, 0.0f, 1.0f };

        pWeapon->pPoly = pPoly;

        vecY = pPoly->n;
        Vec3_MulMat(&vecZ, &Zpre, &pWeapon->mat);
        Vec3_Normalise(&vecZ);
        Vec3_Cross(&vecX, &vecZ, &vecY);
        Vec3_Normalise(&vecX);

        pWeapon->mat.Xx = vecX.x;
        pWeapon->mat.Xy = vecX.y;
        pWeapon->mat.Xz = vecX.z;

        pWeapon->mat.Yx = vecY.x;
        pWeapon->mat.Yy = vecY.y;
        pWeapon->mat.Yz = vecY.z;

        pWeapon->mat.Zx = vecZ.x;
        pWeapon->mat.Zy = vecZ.y;
        pWeapon->mat.Zz = vecZ.z;

        angle = -Math_ArcTan((pWeapon->miscPos.y - len) / pWeapon->speed);
        Mat33_SetRotX(&final, angle);
        Mat33_Mul(&pWeapon->mat, &final, &pWeapon->mat);
    }

    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = pWeapon->speed;
    Vec3_MulMat(&pWeapon->vel, &vel, &pWeapon->mat);

    // back to its height
    Vec3_NormCopy(&norm, &pWeapon->ray.dir);
    Vec3_ScaleCopy(&delta2, &norm, -pWeapon->miscPos.y);
    Vec3_Add(&delta2, &delta2, &pWeapon->ray.e);

    pWeapon->pos.x = delta2.x;
    pWeapon->pos.y = delta2.y;
    pWeapon->pos.z = delta2.z;
}

/*
================
WeaponTerminateRockets

Ends a rocket and its sound
================
*/
void WeaponTerminateRockets(sWeapon *pWeapon)
{
    if (pWeapon->pVfx) {
        VfxDelete(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxDelete(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    if (pWeapon->pVfx3) {
        VfxDelete(pWeapon->pVfx3);
        pWeapon->pVfx3 = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColRockets

A rocket hits the track and explodes
================
*/
void WeaponWorldColRockets(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;
    pWep->timeWhenEnds = 0;

    XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWep->pos, gCycleVar.pCycles[pWep->owner]->sfxScreen | 0x44, 84.0f);
    VfxAddNew(0x240, NULL, 0, NULL, &pRep->poi, NULL, "Rocket flash");
}

/*
================
WeaponBikeColRockets

A rocket hits a bike other than its owner's: it explodes, and takes some of the shield
================
*/
void WeaponBikeColRockets(sObjObjColRep *pRep)
{
    sWeapon *pWep;
    sCycle *pCycle;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->owner != pCycle->cycleNum) {
        pWep->timeWhenEnds = 0;

        XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWep->pos, pCycle->sfxScreen | 0x44, 14.0f);
        VfxAddNew(0x241, pCycle, 0, NULL, NULL, NULL, "Rocket flash");
        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 8, 8);
        pCycle->InterestMask |= 8;
        VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");
        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponSetupRearblasters

Lights one of the two burners at the back. The first one pushes the bike. pos is the burner, miscPos2 the end of its flame, and mode the time at which
it is hot
================
*/
void WeaponSetupRearblasters(sWeapon *pWeapon, tTime time)
{
    sVec3 endPos = { 0.0f, 0.0f, 0.0f };
    sOC_WeaponSetup ocol;
    sSkeletonNode *pNode;

    pWeapon->timeWhenEnds = -1;

    if (pWeapon->child == 0) {
        VfxAddNew(0x1203, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster pre heat");
        VfxAddNew(0x1203, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster pre fire");

        XGSfxPlay3D(gXGSfxVar.vags[9], 255, 256, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 4, 14.0f);

        pNode = pWeapon->pParentPlayerwep->pNode1;
    } else {
        VfxAddNew(0x1204, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster pre heat");
        VfxAddNew(0x1204, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster pre fire");

        pNode = pWeapon->pParentPlayerwep->pNode2;
    }

    endPos.z = -pWeapon->pParentPlayerwep->pWeaponData->MaxRange;

    pWeapon->pos = pNode->pos;
    pWeapon->timeWhenEnds = -1;

    Vec3_MulMat(&pWeapon->miscPos, &endPos, &gCycleVar.pCycles[pWeapon->owner]->mat);

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;
    pWeapon->oColValid = true;

    Vec3_Add(&pWeapon->miscPos2, &pWeapon->pos, &pWeapon->miscPos);

    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->miscPos2;
    ocol.pOldPos = &pWeapon->pos;
    ocol.radius = 0.0f;
    ocol.representation = 0;
    ocol.bWorldDetect = false;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->pVfx = NULL;
    pWeapon->pVfx2 = NULL;

    pWeapon->mode = time + 300;
    pWeapon->sfx1.handle = -1;
    pWeapon->angle = 0;

    if (pWeapon->child == 0) {
        sControl *pControl = &gCycleVar.pCycles[pWeapon->owner]->control;    // our name

        pControl->boostExtra = 0.19f;
    }
}

/*
================
WeaponControlRearblasters

Moves a flame with its bike, and shows it as soon as it is hot. What is locked on to the bike flies to the end of the flame
================
*/
void WeaponControlRearblasters(sWeapon *pWeapon, tTime time)
{
    sVec3 endPos;
    sSkeletonNode *pNode;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    endPos.x = 0.0f;
    endPos.y = 0.0f;
    endPos.z = -pWeapon->pParentPlayerwep->pWeaponData->MaxRange;

    if (pWeapon->child == 0) {
        sControl *pControl = &gCycleVar.pCycles[pWeapon->owner]->control;

        if (pWeapon->angle == 1) {
            if (pWeapon->sfx1.handle == -1) {
                pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[10], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
            } else {
                pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, 255, 256, &pWeapon->pos, pOwner->sfxScreen | 8, 14.0f);
            }
        }

        if (pWeapon->mode < time && !pWeapon->pVfx) {
            pWeapon->pVfx = VfxAddNew(0x1303, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster");
            pWeapon->pVfx2 = VfxAddNew(0x1303, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster bits");

            pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[10], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);

            pWeapon->angle = 1;
        }

        pNode = pWeapon->pParentPlayerwep->pNode1;

        pControl->boostExtra = 0.19f;
    } else {
        if (pWeapon->mode < time && !pWeapon->pVfx) {
            pWeapon->pVfx = VfxAddNew(0x1304, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster");
            pWeapon->pVfx2 = VfxAddNew(0x1304, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster bits");
        }

        pNode = pWeapon->pParentPlayerwep->pNode2;
    }

    pWeapon->pos = pNode->pos;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    Vec3_MulMat(&pWeapon->miscPos, &endPos, &pOwner->mat);
    Vec3_Add(&pWeapon->miscPos2, &pWeapon->pos, &pWeapon->miscPos);

    if (pOwner->lockon.lockedOnToMe1 != -1) {
        sCycle *pOriginator = gCycleVar.pCycles[pOwner->lockon.lockedOnToMe1];
        sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

        if (pIncoming) {
            pIncoming->angle = 1;
            pIncoming->miscPos = pWeapon->miscPos2;
        }
    }

    if (pOwner->lockon.lockedOnToMe2 != -1) {
        sCycle *pOriginator = gCycleVar.pCycles[pOwner->lockon.lockedOnToMe2];
        sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

        if (pIncoming) {
            pIncoming->angle = 1;
            pIncoming->miscPos = pWeapon->miscPos2;
        }
    }
}

/*
================
WeaponTerminateRearblasters

Puts out a flame. While its bike lives it steams afterwards, and the extra push ends
================
*/
void WeaponTerminateRearblasters(sWeapon *pWeapon)
{
    if (!CycleIsDyingOrDead(gCycleVar.pCycles[pWeapon->owner])) {
        if (pWeapon->child == 0) {
            sControl *pControl = &gCycleVar.pCycles[pWeapon->owner]->control;

            if (pWeapon->pVfx) {
                VfxAddNew(0x243, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster steam");
            }

            XGSfxPlay3D(gXGSfxVar.vags[11], 255, 156, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x2004, 14.0f);

            pControl->boostExtra = 0.0f;
        } else {
            if (pWeapon->pVfx) {
                VfxAddNew(0x244, gCycleVar.pCycles[pWeapon->owner], 0, NULL, NULL, NULL, "Rear blaster steam");
            }
        }
    }

    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxKill(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColRearblasters

Does nothing: the flames pass through the track
================
*/
void WeaponWorldColRearblasters(sObjWorldColRep *pRep)
{
}

/*
================
WeaponBikeColRearblasters

A flame reaches a bike other than its owner's, and takes some of the shield
================
*/
void WeaponBikeColRearblasters(sObjObjColRep *pRep)
{
    sWeapon *pWep;
    sCycle *pCycle;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->owner != pCycle->cycleNum) {
        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 15, 5);
        pCycle->InterestMask |= 8;
        if (RandomGetRange(0, 20) == 0) {
            VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");
        }
    }
}

/*
================
WeaponSetupHeatseeker

Starts a missile that flies to its target on a curve. miscPos is the start of the curve and miscPos2 its middle, as far in front of the bike as the
target is away. mode is the number of steps that it takes
================
*/
void WeaponSetupHeatseeker(sWeapon *pWeapon, tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;
    sCycle *pOwner;
    sCycle *pTarget;
    sVec3 vel = { 0.0f, 0.0f, 0.07f };
    sVec3 delta;
    sOC_WeaponSetup ocol;
    f32 tempFloat;
    sSkeletonNode *pNode;
    f32 len;

    pNode = pWeapon->pParentPlayerwep->pNode1;
    pWeapon->pos = pNode->pos;

    pOwner = pCycleVars->pCycles[pWeapon->owner];

    pWeapon->timeWhenEnds = time + 9000;

    Vec3_MulMat(&pWeapon->vel, &vel, &pOwner->mat);

    tempFloat = pOwner->control.speed + 0.07f;
    vel.z = tempFloat;
    pWeapon->speed = tempFloat;

    pWeapon->pVfx = VfxAddNew(0x130A, pWeapon, 0, NULL, NULL, NULL, "Heat seeker trail");
    pWeapon->pVfx2 = VfxAddNew(0x130A, pWeapon, 0, NULL, NULL, NULL, "Heat seeker flare");
    pWeapon->pVfx3 = VfxAddNew(0x34A, pWeapon, 0, NULL, NULL, NULL, "Heat seeker smoke");

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = pWeapon->pParentPlayerwep->target;

    pTarget = pCycleVars->pCycles[pWeapon->target];

    Vec3_Sub(&delta, &pWeapon->pos, &pTarget->pos);
    tempFloat = Vec3_Len(&delta);

    pWeapon->mode = tempFloat / pWeapon->speed;
    len = pWeapon->mode;
    pWeapon->bezStep = 1.0f / len;

    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = tempFloat;
    Vec3_MulMat(&pWeapon->miscPos2, &vel, &pOwner->mat);
    pWeapon->miscPos2.x += pWeapon->pos.x;
    pWeapon->miscPos2.y += pWeapon->pos.y;
    pWeapon->miscPos2.z += pWeapon->pos.z;

    pWeapon->bezPos = 0.0;

    pWeapon->miscPos = pWeapon->pos;

    pWeapon->mat = pOwner->mat;

    pWeapon->oColValid = true;
    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->pos;
    ocol.pOldPos = &pWeapon->oldPos;
    ocol.radius = 0.1f;
    ocol.representation = 1;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->angle = 0;

    pOwner->lockon.pLockedOnToHimWeapon = pWeapon;

    XGSfxPlay3D(gXGSfxVar.vags[12], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 0x44, 14.0f);

    pWeapon->sfx1.pitch = 256;
    pWeapon->sfx1.vol = 220;
    pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos, pOwner->sfxScreen | 0x44, 14.0f);

    // BUG: the volume and the pitch of sfx2 are never set
    if (gGameVar.numBikes == 2) {
        pWeapon->sfx2.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx2.vol, pWeapon->sfx2.pitch, &pWeapon->pos,
                pTarget->sfxScreen | 0x44, 14.0f);
    }
}

/*
================
WeaponControlHeatseeker

Moves a missile on its curve towards the target. angle says what has drawn it away: 1 rear blasters, so that it flies to the end of their flame and
explodes there; 2 a flash grenade, to which it flies straight
================
*/
void WeaponControlHeatseeker(sWeapon *pWeapon, tTime time)
{
    sVec3 aimPos;
    sVec3 targetPos;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    if (pWeapon->sfx1.handle == -1) {
        pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 14.0f);
    } else {
        pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x48, 14.0f);
    }

    if (gGameVar.numBikes == 2) {
        if (pWeapon->sfx2.handle == -1) {
            pWeapon->sfx2.handle = XGSfxPlay3D(gXGSfxVar.vags[13], pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                    gCycleVar.pCycles[pWeapon->target]->sfxScreen | 0x44, 14.0f);
        } else {
            pWeapon->sfx2.handle = XGSfxPlay3D(pWeapon->sfx2.handle, pWeapon->sfx1.vol, pWeapon->sfx1.pitch, &pWeapon->pos,
                    gCycleVar.pCycles[pWeapon->target]->sfxScreen | 0x48, 14.0f);
        }
    }

    if (pWeapon->angle == 0) {
        targetPos = gCycleVar.pCycles[pWeapon->target]->pos;
        targetPos.y += 0.68f;
    } else {
        if (pWeapon->angle == 1) {
            targetPos = pWeapon->miscPos;
        } else {
            sVec3 dell;
            f32 len;    // our name

            Vec3_Sub(&dell, &pWeapon->miscPos, &pWeapon->pos);
            Vec3_Copy(&pWeapon->vel, &dell);

            len = Vec3_Len(&dell);
            Vec3_Normalise(&dell);

            if (len < 1.0f) {
                XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 84.0f);
                VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Rocket flash");
                pWeapon->timeWhenEnds = 0;
            }

            Vec3_Scale(&dell, pWeapon->speed + gCycleVar.pCycles[pWeapon->owner]->control.speed);
            Vec3_Add(&pWeapon->pos, &pWeapon->pos, &dell);

            pWeapon->oldPos = pWeapon->pos;
            return;
        }
    }

    aimPos = WeaponBezier3(&pWeapon->miscPos, &pWeapon->miscPos2, &targetPos, pWeapon->bezPos);

    // the warning in the target's ear gets higher
    // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
    if (gCycleVar.pCycles[pWeapon->target]->type < CYCLE_TYPE_AI && gHudVar.bEnabled
            && gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeFired) {
        if (gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle != -1) {
            f32 pitch = pWeapon->bezPos * 256.0;    // our name

            SfxEffectPitch(gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle, (int) pitch + 256);
        }
    }

    pWeapon->bezPos += pWeapon->bezStep;

    if (pWeapon->bezPos > 1.0) {
        pWeapon->bezPos = 1.0;

        if (pWeapon->angle == 1) {
            pWeapon->timeWhenEnds = 0;

            XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 84.0f);
            VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Rocket flash");
            return;
        }
    }

    Vec3_Sub(&pWeapon->vel, &aimPos, &pWeapon->pos);

    pWeapon->pos = aimPos;
    pWeapon->oldPos = pWeapon->pos;
}

/*
================
WeaponTerminateHeatseeker

Ends a missile, and the warning that its target hears, unless somebody else is still locked on to it
================
*/
void WeaponTerminateHeatseeker(sWeapon *pWeapon)
{
    gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeFired = 0;

    if (gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle != -1) {
        SfxEffectPitch(gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle, 256);

        if (gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMe1 == -1
                && gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMe2 == -1) {
            SfxStop(gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle);
            gCycleVar.pCycles[pWeapon->target]->lockon.lockedOnToMeHandle = -1;
        }
    }

    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxKill(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    if (pWeapon->pVfx3) {
        VfxKill(pWeapon->pVfx3);
        pWeapon->pVfx3 = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    if (pWeapon->sfx2.handle != -1) {
        SfxStop(pWeapon->sfx2.handle);
        pWeapon->sfx2.handle = -1;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColHeatseeker

A missile that hits the track ends there with a flash
================
*/
void WeaponWorldColHeatseeker(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;

    pWep->timeWhenEnds = 0;

    VfxAddNew(0x240, NULL, 0, NULL, &pRep->poi, NULL, "Mega spark");
}

/*
================
WeaponBikeColHeatseeker

A missile hits a bike other than its owner's: it explodes, and takes some of the shield
================
*/
void WeaponBikeColHeatseeker(sObjObjColRep *pRep)
{
    sWeapon *pWep;
    sCycle *pCycle;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->owner != pCycle->cycleNum) {
        pWep->timeWhenEnds = 0;

        VfxAddNew(0x241, pCycle, 0, NULL, NULL, NULL, "Rocket flash");
        XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWep->pos, pCycle->sfxScreen | 0x44, 84.0f);
        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 10, 9);
        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponSetupDisruptor

Starts the field around a bike. It stays until the player lets go
================
*/
void WeaponSetupDisruptor(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner;

    pWeapon->timeWhenEnds = -1;

    pOwner = gCycleVar.pCycles[pWeapon->owner];

    pWeapon->oColValid = false;
    pWeapon->range = pWeapon->pParentPlayerwep->pWeaponData->MaxRange;

    pWeapon->pVfx = VfxAddNew(0x341, pOwner, 0, NULL, NULL, NULL, "Disrupter");

    pWeapon->sfx1.handle = -1;
    pWeapon->sfx2.handle = -1;
    pWeapon->sfx1.num = 5;
    pWeapon->sfx2.num = 6;
    pWeapon->sfx1.pitch = 256;
    pWeapon->sfx2.pitch = 256;
    pWeapon->sfx1.vol = 240;
    pWeapon->sfx2.vol = 240;
}

/*
================
WeaponControlDisruptor

Pushes away every bike in range, the more the nearer it is, and takes hold of it. Every now and then the ground flashes
================
*/
void WeaponControlDisruptor(sWeapon *pWeapon, tTime time)
{
    s32 ct;
    sCycleClass *pCycleVars = &gCycleVar;    // our name
    sVec3 delta;
    sCycle *pOwner = pCycleVars->pCycles[pWeapon->owner];
    s32 hitCount = 0;
    f32 len;    // our name

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    for (ct = 0; ct < pCycleVars->numCycles; ct++) {
        if (ct != pWeapon->owner) {
            Vec3_Sub(&delta, &pCycleVars->pCycles[ct]->pos, &pCycleVars->pCycles[pWeapon->owner]->pos);
            len = Vec3_Len(&delta);

            if (len < pWeapon->range) {
                f32 howFarIn;
                f32 repulseStrength;
                sVec3 repulseVec;
                sMat33 inv;

                hitCount++;

                if (pWeapon->sfx2.handle == -1) {
                    pWeapon->sfx2.handle = XGSfxPlay3D(gXGSfxVar.vags[pWeapon->sfx2.num], pWeapon->sfx2.vol, 256, &pOwner->pos,
                            pOwner->sfxScreen | 4, 14.0f);
                } else {
                    pWeapon->sfx2.handle = XGSfxPlay3D(pWeapon->sfx2.handle, pWeapon->sfx2.vol, 256, &pOwner->pos,
                            pOwner->sfxScreen | 8, 14.0f);
                }

                howFarIn = pWeapon->range - len;

                if (howFarIn > pWeapon->pParentPlayerwep->pWeaponData->MinRange) {
                    howFarIn = pWeapon->pParentPlayerwep->pWeaponData->MinRange;
                }

                repulseStrength = howFarIn / pWeapon->pParentPlayerwep->pWeaponData->MinRange;
                repulseStrength *= pCycleVars->pCycles[ct]->control.speed;

                // the push as the bike sees it: mostly to the side, and never forward
                Vec3_Normalise(&delta);
                Mat33_CopyInverse(&inv, &pCycleVars->pCycles[ct]->mat);
                Vec3_MulMat(&delta, &delta, &inv);

                repulseVec.x = delta.x * repulseStrength * 0.12f;
                repulseVec.y = delta.y * repulseStrength * 0.015f;
                repulseVec.z = delta.z * repulseStrength * 0.06f;

                if (repulseVec.z > 0.0f) {
                    repulseVec.z = 0.0f;
                }

                Vec3_MulMat(&repulseVec, &repulseVec, &pCycleVars->pCycles[ct]->mat);
                ControlAddDirectForce(&pCycleVars->pCycles[ct]->control, &repulseVec);

                if (pCycleVars->pCycles[ct]->weaponAffect.affected) {
                    if (pCycleVars->pCycles[ct]->weaponAffect.pWep->type != WEAPON_DISRUPTOR) {
                        WeaponAffectSet(&pCycleVars->pCycles[ct]->weaponAffect, pWeapon, ct, time);
                        pCycleVars->pCycles[ct]->weaponAffect.timeMisc = time;
                    }

                    if (pCycleVars->pCycles[ct]->weaponAffect.timeMisc < time) {
                        pCycleVars->pCycles[ct]->weaponAffect.timeMisc = time + 500;
                        VfxAddNew(0x2C1, gCycleVar.pCycles[pWeapon->owner], 0x81, gCycleVar.pCycles[ct], NULL, NULL, "Disrupter arc over");
                    }
                } else {
                    WeaponAffectSet(&pCycleVars->pCycles[ct]->weaponAffect, pWeapon, ct, time);
                    pCycleVars->pCycles[ct]->weaponAffect.timeMisc = time;
                }
            } else {
                if (pCycleVars->pCycles[ct]->weaponAffect.pWep == pWeapon) {
                    WeaponAffectReset(&pCycleVars->pCycles[ct]->weaponAffect, time, 0);
                }
            }

            if (RandomGetRange(0, 30) == 0) {
                VfxAddNew(0x247, pCycleVars->pCycles[pWeapon->owner], 8, pCycleVars->pCycles[pWeapon->owner], NULL, NULL, "Electric ground");
            }
        }
    }

    if (hitCount == 0) {
        if (pWeapon->sfx2.handle != -1) {
            SfxStop(pWeapon->sfx2.handle);
            pWeapon->sfx2.handle = -1;
        }
    }

    if (pWeapon->sfx1.handle == -1) {
        pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[pWeapon->sfx1.num], pWeapon->sfx1.vol, 256, &pOwner->pos, pOwner->sfxScreen | 4, 14.0f);
    } else {
        pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, pWeapon->sfx1.vol, 256, &pOwner->pos, pOwner->sfxScreen | 8, 14.0f);
    }
}

/*
================
WeaponTerminateDisruptor

Ends the field and its effect on the other bikes
================
*/
void WeaponTerminateDisruptor(sWeapon *pWeapon)
{
    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
    }

    if (pWeapon->sfx2.handle != -1) {
        SfxStop(pWeapon->sfx2.handle);
    }

    WeaponAffectRemoveThis(pWeapon, 0);
    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColDisruptor

Does nothing: the field doesn't hit anything
================
*/
void WeaponWorldColDisruptor(sObjWorldColRep *pRep)
{
}

/*
================
WeaponBikeColDisruptor

Does nothing: the field doesn't hit anything
================
*/
void WeaponBikeColDisruptor(sObjObjColRep *pRep)
{
}

/*
================
WeaponSetupLeech

Starts a beam at the front of the bike, which looks for a bike to grab
================
*/
void WeaponSetupLeech(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner;
    sSkeletonNode *pNode;

    pOwner = gCycleVar.pCycles[pWeapon->owner];

    pNode = pWeapon->pParentPlayerwep->pNode1;
    pWeapon->pos = pNode->pos;

    pWeapon->timeWhenEnds = time + 2750;

    pWeapon->miscPos.x = 0.0f;
    pWeapon->miscPos.y = 0.0f;
    pWeapon->miscPos.z = 0.32f;

    pWeapon->pVfx = NULL;
    pWeapon->pVfx2 = NULL;

    pWeapon->mode = 0;
    pWeapon->target = -1;
    pWeapon->angle = 0;

    pWeapon->oColValid = false;
    pWeapon->pVfx = VfxAddNew(0x342, pOwner, 10, pWeapon, NULL, NULL, "Leech grab");

    pWeapon->sfx1.handle = -1;
}

/*
================
WeaponControlLeech

Moves the beam of a leech. While it grows (mode 0) it follows the track, and looks for a bike that it sweeps across. Then it holds this bike (mode
1), and gives what it takes from its shield to the owner, until the bike gets away or the time is over. At last it is drawn in again (mode 2).
miscPos is the end of the beam as the owner sees it, and angle its direction once it has held a bike
================
*/
void WeaponControlLeech(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sSkeletonNode *pNode;
    sMat33 matt;
    sMat33 matt2;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    pNode = pWeapon->pParentPlayerwep->pNode1;

    if (pWeapon->mode == 0 || pWeapon->mode == 2) {
        sVec3 delta2;
        sVec3 endPos;
        sVec3 endPos2;
        sVec3 norm;
        sMat33 inv;

        if (pWeapon->mode == 2) {
            pWeapon->miscPos.z -= 3.5f;

            if (pWeapon->miscPos.y > 0.25f) {
                pWeapon->miscPos.y -= 0.25f;
            } else if (pWeapon->miscPos.y < -0.25f) {
                pWeapon->miscPos.y += 0.25f;
            } else {
                pWeapon->miscPos.y = 0.0f;
            }

            if (pWeapon->miscPos.z < 0.0f) {
                pWeapon->miscPos.z = 0.0f;
                pWeapon->timeWhenEnds = 0;
            }

            if (pWeapon->sfx1.handle != -1) {
                SfxStop(pWeapon->sfx1.handle);
                pWeapon->sfx1.handle = -1;
            }

            if (pWeapon->angle) {
                Mat33_SetRotY(&matt2, pWeapon->angle);
                Mat33_Mul(&matt, &matt2, &pOwner->mat);
                Vec3_MulMat(&pWeapon->vel, &pWeapon->miscPos, &matt);
            } else {
                Vec3_MulMat(&pWeapon->vel, &pWeapon->miscPos, &pOwner->mat);
            }

            Vec3_Add(&pWeapon->pos, &pNode->pos, &pWeapon->vel);
            return;
        }

        pWeapon->miscPos.z += 0.32f;

        if (pWeapon->sfx1.handle == -1) {
            pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[20], 255, 256, &gCycleVar.pCycles[pWeapon->owner]->pos,
                    gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 14.0f);
        } else {
            pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, 255, 256, &gCycleVar.pCycles[pWeapon->owner]->pos,
                    gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x48, 14.0f);
        }

        Vec3_MulMat(&pWeapon->vel, &pWeapon->miscPos, &pOwner->mat);
        Vec3_Add(&pWeapon->pos, &pNode->pos, &pWeapon->vel);

        // the track below the end of the beam
        delta2.x = 0.0f;
        delta2.y = -3.0f;
        delta2.z = 0.0f;
        Vec3_MulMat(&endPos, &delta2, &pOwner->mat);
        Vec3_Add(&endPos2, &endPos, &pWeapon->pos);
        ColX_BuildRay(&pWeapon->ray, &pWeapon->pos, &endPos2);

        if (!ColX_FoolProofRayCastHandlesOW(&pWeapon->ray, gpOctTree->pNodes)) {
            sVec3 leechLen;

            Vec3_Sub(&leechLen, &gCycleVar.pCycles[pWeapon->owner]->pos, &pWeapon->ray.s);
            pWeapon->miscPos.z = Vec3_Len(&leechLen);
        } else {
            // BUG: nothing uses this one
            Vec3_Sub(&delta2, &pWeapon->pos, &pWeapon->ray.e);
            Vec3_Sub(&delta2, &pNode->pos, &pWeapon->ray.e);
            Mat33_CopyInverse(&inv, &pOwner->mat);
            Vec3_MulMat(&delta2, &delta2, &inv);
            pWeapon->miscPos.y = 0.65f - delta2.y;

            Vec3_NormCopy(&norm, &pWeapon->ray.dir);
            Vec3_ScaleCopy(&delta2, &norm, -0.65f);
            Vec3_Add(&delta2, &delta2, &pWeapon->ray.e);

            pWeapon->pos.x = delta2.x;
            pWeapon->pos.y = delta2.y;
            pWeapon->pos.z = delta2.z;
        }

        if (pWeapon->mode == 0) {
            sVec3 targetDelta;
            s32 ct;
            f32 angle;
            s32 dis;
            s32 bestTarget = -1;
            s32 bestDist = pWeapon->miscPos.z;
            f32 frontBack;

            pWeapon->target = -1;

            if (pWeapon->timeWhenEnds - 75 < time) {
                pWeapon->mode = 2;
                pWeapon->timeWhenEnds += 1000;
                return;
            }

            for (ct = 0; ct < gCycleVar.numCycles; ct++) {
                s32 sweptPast = 0;

                if (ct == pWeapon->owner) {
                    continue;
                }

                pWeapon->target = ct;

                Vec3_Sub(&targetDelta, &pOwner->pos, &gCycleVar.pCycles[ct]->pos);
                dis = Vec3_Len(&targetDelta);

                angle = AIGetCycleToCycleAngle(pOwner->cycleNum, gCycleVar.pCycles[ct]->cycleNum, &frontBack);

                if (frontBack < 0.0f) {
                    continue;
                }

                // 2 means that there is no angle of an earlier frame
                if (gCycleVar.pCycles[ct]->weaponAngle[pWeapon->owner] != 2.0f) {
                    if (angle > 0.0f && gCycleVar.pCycles[ct]->weaponAngle[pWeapon->owner] < 0.0f) {
                        sweptPast = 1;
                    }

                    if (angle < 0.0f && gCycleVar.pCycles[ct]->weaponAngle[pWeapon->owner] > 0.0f) {
                        sweptPast = 1;
                    }
                }

                gCycleVar.pCycles[ct]->weaponAngle[pWeapon->owner] = angle;

                if (fabsf(angle) < 0.015f || sweptPast) {
                    if (dis < bestDist) {
                        bestTarget = ct;
                        bestDist = dis;
                    }
                }
            }

            pWeapon->target = -1;

            if (bestTarget != -1) {
                pWeapon->mode = 1;
                pWeapon->timeWhenEnds = pWeapon->timeStarted + 6750;
                pWeapon->target = bestTarget;

                for (ct = 0; ct < gCycleVar.numCycles; ct++) {
                    gCycleVar.pCycles[ct]->weaponAngle[pWeapon->owner] = 2.0f;
                }

                if (pWeapon->sfx1.handle != -1) {
                    SfxStop(pWeapon->sfx1.handle);
                    pWeapon->sfx1.handle = -1;
                }

                pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[21], 255, 256, &pWeapon->pos,
                        gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 14.0f);

                if (pWeapon->pVfx) {
                    VfxDelete(pWeapon->pVfx);
                    pWeapon->pVfx = NULL;
                }

                pWeapon->pVfx = VfxAddNew(0x34A, pWeapon, 2, gCycleVar.pCycles[pWeapon->owner], NULL, NULL, "Leech pull in");

                WeaponAffectSet(&gCycleVar.pCycles[bestTarget]->weaponAffect, pWeapon, pWeapon->target, time);

                gCycleVar.pCycles[bestTarget]->WeaponAI.TotalFiredUpon++;
                pOwner->WeaponAI.TotalHits++;
            }
        }
    } else {
        if (pWeapon->mode == 1) {
            sCycle *pOwner;
            sCycle *pTarget;
            sVec3 delta;
            f32 angleSin;
            s32 retract = 0;
            f32 len;    // our name

            pOwner = gCycleVar.pCycles[pWeapon->owner];
            pTarget = gCycleVar.pCycles[pWeapon->target];

            if (pWeapon->sfx1.handle == -1) {
                pWeapon->sfx1.handle = XGSfxPlay3D(gXGSfxVar.vags[21], 255, 256, &pOwner->pos, pOwner->sfxScreen | 0x44, 14.0f);
            } else {
                pWeapon->sfx1.handle = XGSfxPlay3D(pWeapon->sfx1.handle, 255, 256, &pOwner->pos, pOwner->sfxScreen | 0x48, 14.0f);
            }

            delta.x = 0.0f;
            delta.z = 0.0f;
            delta.y = 0.65f;
            Vec3_MulMat(&delta, &delta, &pTarget->mat);
            Vec3_Add(&pWeapon->pos, &delta, &pTarget->pos);

            CycleShieldReduce(pTarget, pWeapon->damage);
            CycleApplyVibration(pTarget, 3, 2);

            pOwner->shield += pWeapon->damage;

            if (CycleIsDyingOrDead(pTarget) || pTarget->shield < 125.0f) {
                retract = 1;
            }

            angleSin = AIGetCycleToCycleAngle(pOwner->cycleNum, pTarget->cycleNum, NULL);

            if (fabs(angleSin) > 0.4f) {
                retract = 1;
            }

            if (pOwner->shield >= pOwner->shieldMax) {
                pOwner->shield = pOwner->shieldMax;
            }

            pTarget->InterestMask |= 8;

            Vec3_Sub(&delta, &pWeapon->pos, &pOwner->pos);

            len = Vec3_Len(&delta);

            pWeapon->range = pWeapon->miscPos.z + 5.0f;

            if (len > pWeapon->range || pWeapon->timeWhenEnds - 75 < time || retract) {
                pWeapon->angle = Math_ArcSin(angleSin);
                pWeapon->miscPos.z = len;
                pWeapon->mode = 2;
                pWeapon->timeWhenEnds = time + 1000;
            }
        }
    }
}

/*
================
WeaponTerminateLeech

Lets go of the bike that the beam holds, and ends the beam
================
*/
void WeaponTerminateLeech(sWeapon *pWeapon)
{
    if (pWeapon->pParentPlayerwep) {
        pWeapon->pParentPlayerwep->timeStarted = 0;

        if (pWeapon->pParentPlayerwep->pVfx1) {
            VfxKill(pWeapon->pParentPlayerwep->pVfx1);
            pWeapon->pParentPlayerwep->pVfx1 = NULL;
        }
    }

    if (pWeapon->pVfx) {
        VfxDelete(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    WeaponAffectRemoveThis(pWeapon, 0);
    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColLeech

Does nothing: the beam doesn't hit anything
================
*/
void WeaponWorldColLeech(sObjWorldColRep *pRep)
{
}

/*
================
WeaponBikeColLeech

Does nothing: the beam doesn't hit anything
================
*/
void WeaponBikeColLeech(sObjObjColRep *pRep)
{
}

/*
================
WeaponSetupMicromines

Throws one of the mines up and back, each a little differently. miscPos is its speed as the bike sees it. mode is 2 until it falls
================
*/
void WeaponSetupMicromines(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sVec3 vel;
    sOC_WeaponSetup ocol;
    sSkeletonNode *pNode;

    pNode = pWeapon->pParentPlayerwep->pNode1;
    pWeapon->pos = pNode->pos;

    pWeapon->timeWhenEnds = time + 3000;

    vel.x = (RandomGetRange(0, 100) - 50) * 0.1f;
    vel.y = (RandomGetRange(0, 40) + 120) * 0.1f;
    vel.z = -(RandomGetRange(0, 40) + 100) * 0.1f;

    vel.x /= 350.0f;
    vel.y /= 350.0f;
    vel.z /= 350.0f;

    pWeapon->miscPos = vel;

    vel.z += pOwner->control.speed;
    Vec3_MulMat(&pWeapon->vel, &vel, &pOwner->mat);

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;

    pWeapon->oColValid = true;
    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->pos;
    ocol.pOldPos = &pWeapon->oldPos;
    ocol.radius = 0.02f;
    ocol.representation = 1;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->pVfx = VfxAddNew(0x14A, pWeapon, 0, NULL, NULL, NULL, "Micro mine");
    pWeapon->pVfx2 = VfxAddNew(0x34A, pWeapon, 0, NULL, NULL, NULL, "Micro mine 2");

    pWeapon->sfx1.range = 5;
    pWeapon->sfx1.pitch = RandomGetRange(0, 32) + 240;
    pWeapon->sfx2.range = 20;
    pWeapon->sfx2.pitch = RandomGetRange(0, 72) + 220;

    pWeapon->mode = 2;
}

/*
================
WeaponControlMicromines

Moves a mine. As long as it rises it goes with its bike, and then it falls by itself and loses its speed
================
*/
void WeaponControlMicromines(sWeapon *pWeapon, tTime time)
{
    sVec3 grav;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    if (pWeapon->mode == 2) {
        sVec3 vel;

        vel = pWeapon->miscPos;
        pWeapon->miscPos.y -= 0.002857f;
        vel.z += pOwner->control.speed;

        pWeapon->mat = pOwner->mat;
        Vec3_MulMat(&pWeapon->vel, &vel, &pWeapon->mat);
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);

        pWeapon->oldPos = pWeapon->pos;

        if (pWeapon->miscPos.y < 0.0f) {
            pWeapon->mode = 0;
            Vec3_MulMatTransp(&pWeapon->miscPos2, &pWeapon->vel, &pWeapon->mat);
        }
    } else {
        grav.x = 0.0f;
        grav.y = 0.002857f;
        grav.z = 0.0025f;

        Vec3_Sub(&pWeapon->miscPos2, &pWeapon->miscPos2, &grav);

        if (pWeapon->miscPos2.z < 0.0f) {
            pWeapon->miscPos2.z = 0.0f;
        }

        Vec3_MulMat(&pWeapon->vel, &pWeapon->miscPos2, &pWeapon->mat);

        pWeapon->oldPos = pWeapon->pos;
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);
    }
}

/*
================
WeaponTerminateMicromines

Lets a mine explode
================
*/
void WeaponTerminateMicromines(sWeapon *pWeapon)
{
    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxKill(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    XGSfxPlay3D(gXGSfxVar.vags[17], 255, pWeapon->sfx2.pitch, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44,
            pWeapon->sfx2.range);
    VfxAddNew(0, NULL, 0, NULL, &pWeapon->pos, NULL, "Micro mine explosion");
    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColMicromines

Lets a mine bounce off the track. It loses a tenth of its speed each time, until it is slow (mode 1). After that only vel is turned round, which
WeaponControlMicromines sets anew
================
*/
void WeaponWorldColMicromines(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;

    if (pRep->pPoly->mat == 2) {
        Vec3_Normalise(&pWep->vel);
        Vec3_Scale(&pWep->vel, 0.2f);
    }

    ColX_ReflectRayPoly(&pWep->vel, &pRep->pPoly->n);

    pWep->miscPos = pWep->vel;

    if (pWep->mode == 0) {
        f32 len;    // our name

        pWep->vel.x *= 0.9f;
        pWep->vel.y *= 0.9f;
        pWep->vel.z *= 0.9f;

        len = Vec3_Len(&pWep->vel);

        XGSfxPlay3D(gXGSfxVar.vags[18], 255, pWep->sfx1.pitch, &pWep->pos, gCycleVar.pCycles[pWep->owner]->sfxScreen | 0x2044,
                pWep->sfx1.range);

        Vec3_MulMatTransp(&pWep->miscPos2, &pWep->vel, &pWep->mat);

        if (len <= 0.05f) {
            pWep->vel = pWep->miscPos;
            pWep->mode = 1;
        }
    }
}

/*
================
WeaponBikeColMicromines

A mine hits a bike other than its owner's: it explodes, takes some of the shield, and makes the bike wobble
================
*/
void WeaponBikeColMicromines(sObjObjColRep *pRep)
{
    sWeapon *pWep;
    sCycle *pCycle;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->owner != pCycle->cycleNum) {
        pWep->timeWhenEnds = 0;

        CycleShieldReduce(pCycle, pWep->damage);
        pCycle->InterestMask |= 8;
        VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");
        WeaponWobbleBike(pCycle, pWep);
        CycleApplyVibration(pCycle, 10, 11);
        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponSetupEMP

Starts a pulse around a bike. It frees the bike from a leech
================
*/
void WeaponSetupEMP(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner;

    pWeapon->timeWhenEnds = time + 2500;

    pOwner = gCycleVar.pCycles[pWeapon->owner];

    pWeapon->oColValid = false;
    pWeapon->range = 0;
    pWeapon->mode = 0;

    if (pOwner->weaponAffect.affected) {
        if (pOwner->weaponAffect.pWep->type == WEAPON_LEECH) {
            pOwner->weaponAffect.pWep->timeWhenEnds = 0;
        }
    }

    VfxAddNew(0x241, pOwner, 0, NULL, NULL, NULL, "EMP initial burst");
    VfxAddNew(0x241, pOwner, 0, NULL, NULL, NULL, "EMP fire ring");
    pWeapon->pVfx2 = VfxAddNew(0x341, pOwner, 0, NULL, NULL, NULL, "EMP shockwave");

    XGSfxPlay3D(gXGSfxVar.vags[15], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
}

/*
================
WeaponControlEMP

Moves the pulse with its bike as it grows. It takes hold of each bike that it reaches, once (the bits of mode say of which it has), and destroys
the missiles that are locked on to its owner
================
*/
void WeaponControlEMP(sWeapon *pWeapon, tTime time)
{
    s32 ct;
    sCycle *pCycle;
    sCycleClass *pCycleVars = &gCycleVar;
    sVec3 delta;
    s32 dist;
    sCycle *pOwner;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    pOwner = pCycleVars->pCycles[pWeapon->owner];

    pWeapon->pos = pOwner->pos;
    pWeapon->range = pWeapon->pVfx2->radius + 0.22f;

    EMPDestroyOtherIncoming(pWeapon);

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (ct != pWeapon->owner && !((pWeapon->mode >> ct) & 1)) {
            pCycle = pCycleVars->pCycles[ct];

            Vec3_Sub(&delta, &pCycle->pos, &pWeapon->pos);
            dist = Vec3_Len(&delta);

            if (dist < pWeapon->range) {
                WeaponAffectSet(&pCycle->weaponAffect, pWeapon, pCycle->cycleNum, time);
                pWeapon->mode |= 1 << ct;
            }

            if (pOwner->lockon.lockedOnToMe1 != -1) {
                sCycle *pOriginator = gCycleVar.pCycles[pOwner->lockon.lockedOnToMe1];
                sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

                if (pIncoming) {
                    sVec3 range;

                    Vec3_Sub(&range, &pOwner->pos, &pIncoming->pos);

                    if (Vec3_Len(&range) < pWeapon->range) {
                        XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 84.0f);
                        VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Rocket flash");
                        pIncoming->timeWhenEnds = 0;
                    }
                }
            }

            if (pOwner->lockon.lockedOnToMe2 != -1) {
                sCycle *pOriginator = gCycleVar.pCycles[pOwner->lockon.lockedOnToMe2];
                sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

                if (pIncoming) {
                    sVec3 range;

                    Vec3_Sub(&range, &pOwner->pos, &pIncoming->pos);

                    if (Vec3_Len(&range) < pWeapon->range) {
                        XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44, 84.0f);
                        VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Rocket flash");
                        pIncoming->timeWhenEnds = 0;
                    }
                }
            }
        }
    }
}

/*
================
WeaponTerminateEMP

Ends the pulse. The weapon can be fired again from now on
================
*/
void WeaponTerminateEMP(sWeapon *pWeapon)
{
    if (pWeapon->pParentPlayerwep) {
        pWeapon->pParentPlayerwep->timeStarted = 0;
    }

    if (pWeapon->pVfx2) {
        VfxKill(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColEMP

Does nothing: the pulse doesn't hit anything
================
*/
void WeaponWorldColEMP(sObjWorldColRep *pRep)
{
}

/*
================
WeaponBikeColEMP

Does nothing: the pulse doesn't hit anything
================
*/
void WeaponBikeColEMP(sObjObjColRep *pRep)
{
}

/*
================
EMPDestroyOtherIncoming

Lets the leeches go that hold the owner of a pulse, and destroys the rockets, vulcan shots and mines of the others within its range
================
*/
void EMPDestroyOtherIncoming(sWeapon *pWeapon)
{
    s32 ct;
    sVec3 delta;
    sWeapon *pTestWeapon;

    pTestWeapon = gWeaponVar.pList;

    // BUG: after a weapon that has been tested it doesn't go on to the next one, so the rest of the list is never reached
    for (ct = 0; ct < gWeaponVar.numWeapons; ct++) {
        if (!pTestWeapon) {
            continue;
        }

        if (pWeapon->owner == pTestWeapon->owner) {
            pTestWeapon = pTestWeapon->pNext;
            continue;
        }

        if (pTestWeapon->type == WEAPON_HEATSEEKER || pTestWeapon->type == WEAPON_EMP) {
            pTestWeapon = pTestWeapon->pNext;
            continue;
        }

        if (pTestWeapon->type == WEAPON_LEECH) {
            if (pTestWeapon->mode == 1 && pTestWeapon->target == pWeapon->owner) {
                pTestWeapon->timeWhenEnds += 1000;
                pTestWeapon->mode = 2;
            }
        }

        Vec3_Sub(&delta, &pWeapon->pos, &pTestWeapon->pos);
        if (Vec3_Len(&delta) < pWeapon->range) {
            switch (pTestWeapon->type) {
            case WEAPON_ROCKETS:
                pTestWeapon->timeWhenEnds = 0;
                XGSfxPlay3D(gXGSfxVar.vags[14], 255, 256, &pTestWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44,
                        84.0f);
                VfxAddNew(0x240, NULL, 0, NULL, &pTestWeapon->pos, NULL, "Rocket flash");
                break;
            case WEAPON_VULCAN:
                pTestWeapon->timeWhenEnds = 0;
                XGSfxPlay3D(gXGSfxVar.vags[24], 255, 256, &pTestWeapon->pos, gCycleVar.pCycles[pWeapon->owner]->sfxScreen | 0x44,
                        14.0f);
                VfxAddNew(0, NULL, 0, NULL, &pTestWeapon->pos, NULL, "Vulcan cannon hit");
                break;
            case WEAPON_MICROMINES:
                pTestWeapon->timeWhenEnds = 0;
                break;
            }
        }
    }
}

/*
================
WeaponSetupFlashmortar

Throws a flash grenade up from one of the two tubes. miscPos is its speed as the bike sees it
================
*/
void WeaponSetupFlashmortar(sWeapon *pWeapon, tTime time)
{
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sVec3 vel = { 0.0f, 0.0571f, 0.0f };
    sOC_WeaponSetup ocol;
    f32 len;
    sSkeletonNode *pNode;

    if (pWeapon->pParentPlayerwep->podCur == 1) {
        pNode = pWeapon->pParentPlayerwep->pNode1;
        VfxAddNew(0x256, pOwner, 0, NULL, NULL, NULL, "Flash tube smoke");
    } else {
        VfxAddNew(0x257, pOwner, 0, NULL, NULL, NULL, "Flash tube smoke");
        pNode = pWeapon->pParentPlayerwep->pNode2;
    }

    pWeapon->pos = pNode->pos;

    pWeapon->timeWhenEnds = time + 2000;

    len = pOwner->control.speed;
    vel.z += len;

    Vec3_MulMat(&pWeapon->vel, &vel, &gCycleVar.pCycles[pWeapon->owner]->mat);

    pWeapon->pVfx = VfxAddNew(0x30A, pWeapon, 0, NULL, NULL, NULL, "Flash sparks");
    pWeapon->pVfx2 = VfxAddNew(0x30A, pWeapon, 0, NULL, NULL, NULL, "Flash fizzer");

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;
    pWeapon->mode = 0;

    pWeapon->oColValid = true;
    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->pos;
    ocol.pOldPos = &pWeapon->oldPos;
    ocol.radius = 0.08f;
    ocol.representation = 1;
    ocol.bWorldDetect = false;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->angle = 0;
    pWeapon->miscPos = vel;

    pWeapon->mat = gCycleVar.pCycles[pWeapon->owner]->mat;

    pWeapon->sfx1.handle = -1;
    pWeapon->sfx2.handle = -1;
    pWeapon->sfx1.num = 3;
    pWeapon->sfx2.num = 4;

    XGSfxPlay3D(gXGSfxVar.vags[4], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
}

/*
================
WeaponControlFlashmortar

Moves a flash grenade with its bike until it starts to fall, its time is over, or it hits the track. Missiles that are locked on to the bike fly to
it. Then it explodes (mode is 1), and each bike that the light reaches is blinded once, unless the light comes from the side. The bits of angleMode
say which bikes it has reached
================
*/
void WeaponControlFlashmortar(sWeapon *pWeapon, tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;
    sCycle *pOwner = pCycleVars->pCycles[pWeapon->owner];

    pWeapon->oldPos = pWeapon->pos;

    if (pWeapon->mode == 0) {
        if (pWeapon->timeWhenEnds < time || pWeapon->angle == 1) {
            pWeapon->mode = 1;
            pWeapon->oColValid = false;
            OC_DeleteObject(&pWeapon->oCol);

            pWeapon->timeWhenEnds = time + 1200;

            VfxKill(pWeapon->pVfx);
            VfxKill(pWeapon->pVfx2);
            pWeapon->pVfx = NULL;
            pWeapon->pVfx2 = NULL;

            pWeapon->pVfx = VfxAddNew(0x340, NULL, 0, NULL, &pWeapon->pos, NULL, "Flash explode");
            VfxAddNew(0x240, NULL, 0, NULL, &pWeapon->pos, NULL, "Flash explode 2");

            XGSfxPlay3D(gXGSfxVar.vags[pWeapon->sfx1.num], 255, 256, &pWeapon->pos,
                    pCycleVars->pCycles[pWeapon->owner]->sfxScreen | 4, 84.0f);

            pWeapon->angleMode = 0;
        } else {
            f32 len;

            pWeapon->miscPos.y -= 0.0008f;

            len = pCycleVars->pCycles[pWeapon->owner]->control.speed;
            pWeapon->miscPos.z = len;

            pWeapon->mat = pCycleVars->pCycles[pWeapon->owner]->mat;

            Vec3_MulMat(&pWeapon->vel, &pWeapon->miscPos, &pWeapon->mat);
            Vec3_Add(&pWeapon->pos, &pWeapon->pos, &pWeapon->vel);

            if (pWeapon->miscPos.y < 0.0f) {
                pWeapon->angle = 1;
            }

            if (pOwner->lockon.lockedOnToMe1 != -1) {
                sCycle *pOriginator = pCycleVars->pCycles[pOwner->lockon.lockedOnToMe1];
                sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

                if (pIncoming) {
                    pIncoming->angle = 2;
                    pIncoming->miscPos = pWeapon->pos;
                }
            }

            if (pOwner->lockon.lockedOnToMe2 != -1) {
                sCycle *pOriginator = gCycleVar.pCycles[pOwner->lockon.lockedOnToMe2];
                sWeapon *pIncoming = pOriginator->lockon.pLockedOnToHimWeapon;

                if (pIncoming) {
                    pIncoming->angle = 2;
                    pIncoming->miscPos = pWeapon->pos;
                }
            }
        }
    } else {
        sVec3 delta;
        s32 ct;
        sCycle *pCycle;

        if (WeaponTestExpiry(pWeapon, time) == 1) {
            return;
        }

        pWeapon->range = pWeapon->pVfx->radius;

        for (ct = 0; ct < pCycleVars->numCycles; ct++) {
            if (ct != pWeapon->owner && !((pWeapon->angleMode >> ct) & 1)) {
                pCycle = pCycleVars->pCycles[ct];

                Vec3_Sub(&delta, &pCycle->pos, &pWeapon->pos);

                if (Vec3_Len(&delta) < pWeapon->range) {
                    sVec3 vr;

                    Vec3_MulMatTransp(&vr, &delta, &pCycle->mat);
                    Vec3_Normalise(&vr);

                    if (fabsf(vr.x) > 0.8f) {
                        pWeapon->angleMode |= 1 << ct;
                        continue;
                    }

                    pWeapon->angleMode |= 1 << ct;

                    if (pCycle->type < CYCLE_TYPE_AI) {
                        VfxScreenFXInit(1, pCycle->cycleNum, 3.0f);
                        SfxPlay(gXGSfxVar.vags[61], 255, 15, 15, 256, 0, 0);
                    } else {
                        WeaponAffectSet(&pCycle->weaponAffect, pWeapon, pCycle->cycleNum, time);
                    }
                }
            }
        }
    }
}

/*
================
WeaponTerminateFlashmortar

Ends the light of a flash grenade
================
*/
void WeaponTerminateFlashmortar(sWeapon *pWeapon)
{
    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColFlashmortar

A flash grenade hits the track: it explodes in the next frame
================
*/
void WeaponWorldColFlashmortar(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;
    pWep->angle = 1;
}

/*
================
WeaponBikeColFlashmortar

Shows the light in the eyes of a player's bike, once for each bike (the bits of range)
================
*/
void WeaponBikeColFlashmortar(sObjObjColRep *pRep)
{
    sCycle *pCycle;
    sWeapon *pWep;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (pWep->mode == 1) {
        if (pCycle->type != CYCLE_TYPE_AI) {
            if (!((pWep->range >> pCycle->cycleNum) & 1)) {
                pWep->range |= 1 << pCycle->cycleNum;

                VfxAddNew(0x24A, pWep, 0, NULL, NULL, NULL, "Flash hit eye spots");
                VfxAddNew(0x24A, pWep, 0, NULL, NULL, NULL, "Flash hit crackle");
            }
        }
    }
}

/*
================
WeaponSetupRearturret

Starts to fire with the turret at the back. pos is the end of the barrel, and miscPos2 the end of its line of fire
================
*/
void WeaponSetupRearturret(sWeapon *pWeapon, tTime time)
{
    sOC_WeaponSetup ocol;
    sVec3 endPos = { 0.0f, 0.0f, 0.0f };
    sVec3 barrelOffset = { 0.0f, 0.0f, -0.1f };
    sVec3 bPos;
    sMat33 barrelMat;
    sSkeletonNode *pNode = pWeapon->pParentPlayerwep->pNode1;
    sVec3 delta;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];

    pWeapon->timeWhenEnds = -1;

    endPos.z = -pWeapon->pParentPlayerwep->pWeaponData->MaxRange;

    Mat33_SetRotXYZ(&barrelMat, pWeapon->pParentPlayerwep->angle, 4551, 16384);
    Mat33_Mul(&pWeapon->mat, &barrelMat, &pWeapon->pParentPlayerwep->pNode2->mat);

    Vec3_MulMat(&bPos, &barrelOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pNode->pos, &bPos);

    Vec3_Sub(&delta, &pWeapon->pos, &pOwner->pos);
    pWeapon->bezStep = Vec3_Len(&delta);
    pWeapon->vel = pWeapon->pos;

    Vec3_MulMat(&pWeapon->miscPos, &endPos, &pOwner->mat);

    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;
    pWeapon->mode = 10;
    pWeapon->range = 0;
    pWeapon->angle = pWeapon->pParentPlayerwep->angle;
    pWeapon->angleMode = pWeapon->pParentPlayerwep->angleMode;

    pWeapon->oColValid = true;

    Vec3_Add(&pWeapon->miscPos2, &pWeapon->pos, &pWeapon->miscPos);

    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->miscPos2;
    ocol.pOldPos = &pWeapon->pos;
    ocol.radius = 0.0f;
    ocol.representation = 0;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    pWeapon->pVfx = VfxAddNew(0x1309, pOwner, 0, NULL, NULL, NULL, "Rear turret smoke");
    pWeapon->pVfx2 = VfxAddNew(0x1309, pOwner, 0, NULL, NULL, NULL, "Rear turret flare");
    pWeapon->pVfx3 = VfxAddNew(0x1309, pOwner, 0, NULL, NULL, NULL, "Rear turret spit");
}

/*
================
WeaponControlRearturret

Turns the turret towards the nearest bike behind it. Without one in reach it swings from side to side
================
*/
void WeaponControlRearturret(sWeapon *pWeapon, tTime time)
{
    sVec3 endPos;
    s16 angle = 0;
    s32 lockon = 0;
    sVec3 delta;
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sCycle *pTarget;
    sSkeletonNode *pNode;
    sVec3 barrelOffset = { 0.0f, 0.0f, -0.1f };
    sVec3 bPos;
    sMat33 barrelMat;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    endPos.x = 0.0f;
    endPos.y = 0.0f;
    endPos.z = -pWeapon->pParentPlayerwep->pWeaponData->MaxRange;
    pNode = pWeapon->pParentPlayerwep->pNode1;

    pWeapon->target = WeaponAcquireTarget(pWeapon, 5);

    if (pWeapon->target != -1) {
        angle = WeaponAim(pWeapon);
        pTarget = gCycleVar.pCycles[pWeapon->target];

        Vec3_Sub(&delta, &pOwner->pos, &pTarget->pos);

        if (Vec3_Len(&delta) < pWeapon->pParentPlayerwep->pWeaponData->MaxRange) {
            if (pWeapon->angle > 32768) {
                pWeapon->angle -= 65536;
            }

            if (abs(angle) < 2000) {
                lockon = 1;
            }
        }
    }

    if (lockon) {
        if (pWeapon->angle < angle) {
            pWeapon->angle += 20;

            if (pWeapon->angle > angle) {
                pWeapon->angle = angle;
            }

            pWeapon->angleMode = 0;
        } else {
            if (pWeapon->angle > angle) {
                pWeapon->angle -= 20;

                if (pWeapon->angle < angle) {
                    pWeapon->angle = angle;
                }

                pWeapon->angleMode = 1;
            }
        }
    } else {
        if (pWeapon->angleMode == 0) {
            if (pWeapon->angle < 2000) {
                pWeapon->angle += 20;
            } else {
                pWeapon->angleMode = 1;
            }
        } else {
            if (pWeapon->angle > -2000) {
                pWeapon->angle -= 20;
            } else {
                pWeapon->angleMode = 0;
            }
        }
    }

    Mat33_SetRotXYZ(&barrelMat, pWeapon->angle, 4551, 16384);
    Mat33_Mul(&pWeapon->mat, &barrelMat, &pWeapon->pParentPlayerwep->pNode2->mat);

    Vec3_MulMat(&bPos, &barrelOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pNode->pos, &bPos);

    Vec3_MulMat(&pWeapon->miscPos, &endPos, &pWeapon->mat);
    Vec3_Add(&pWeapon->miscPos2, &pWeapon->pos, &pWeapon->miscPos);

    pWeapon->pParentPlayerwep->angle = pWeapon->angle;
    pWeapon->pParentPlayerwep->angleMode = pWeapon->angleMode;
}

/*
================
WeaponTerminateRearturret

Stops the fire of the turret
================
*/
void WeaponTerminateRearturret(sWeapon *pWeapon)
{
    if (pWeapon->sfx1.handle != -1) {
        SfxStop(pWeapon->sfx1.handle);
        pWeapon->sfx1.handle = -1;
    }

    if (pWeapon->pVfx) {
        VfxKill(pWeapon->pVfx);
        pWeapon->pVfx = NULL;
    }

    if (pWeapon->pVfx2) {
        VfxKill(pWeapon->pVfx2);
        pWeapon->pVfx2 = NULL;
    }

    if (pWeapon->pVfx3) {
        VfxKill(pWeapon->pVfx3);
        pWeapon->pVfx3 = NULL;
    }

    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColRearturret

The line of fire hits the track: every tenth time (mode) a bullet is shown there
================
*/
void WeaponWorldColRearturret(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;

    pWep->range++;
    if (pWep->range % pWep->mode == 0) {
        VfxAddNew(0x240, NULL, 0, NULL, &pRep->poi, NULL, "Rear turret bullet hit");
    }
}

/*
================
WeaponBikeColRearturret

The line of fire hits a bike: every tenth time (mode) a bullet takes some of its shield
================
*/
void WeaponBikeColRearturret(sObjObjColRep *pRep)
{
    sCycle *pCycle;
    sWeapon *pWep;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    pWep->range++;

    if (pWep->range % pWep->mode == 0) {
        VfxAddNew(0x240, NULL, 0, NULL, &pRep->poi, NULL, "Rear turret bullet hit");
        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 4, 4);
        pCycle->InterestMask |= 8;
        VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");
        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponSetupRailgun

Fires the railgun: a beam from the front of the bike, which stays for a fifth of a second. A shot that was charged sounds different
================
*/
void WeaponSetupRailgun(sWeapon *pWeapon, tTime time)
{
    sOC_WeaponSetup ocol;
    sVec3 endPos = { 0.0f, 0.0f, 0.0f };
    sCycle *pOwner = gCycleVar.pCycles[pWeapon->owner];
    sSkeletonNode *pNode = pWeapon->pParentPlayerwep->pNode1;

    pWeapon->timeWhenEnds = time + 200;

    endPos.z = pWeapon->pParentPlayerwep->pWeaponData->MaxRange;
    Vec3_MulMat(&pWeapon->miscPos, &endPos, &pOwner->mat);

    pWeapon->pos = pNode->pos;
    pWeapon->oldPos = pWeapon->pos;
    pWeapon->target = -1;
    pWeapon->mode = 0;
    pWeapon->range = 0;

    pWeapon->miscPos.x += pWeapon->pos.x;
    pWeapon->miscPos.y += pWeapon->pos.y;
    pWeapon->miscPos.z += pWeapon->pos.z;

    pWeapon->oColValid = true;
    pWeapon->oCol.type = OC_WEAPON;
    ocol.pPos = &pWeapon->miscPos;
    ocol.pOldPos = &pWeapon->pos;
    ocol.radius = 0.0f;
    ocol.representation = 0;
    ocol.bWorldDetect = true;
    OC_InitObj(&pWeapon->oCol, &ocol, pWeapon);

    VfxAddNew(0xC2, pOwner, 0, NULL, NULL, &pWeapon->miscPos, "Rail gun rings");
    VfxAddNew(0x242, pOwner, 0, NULL, NULL, &pWeapon->miscPos, "Rail gun flash");
    VfxAddNew(0x242, pOwner, 0, NULL, NULL, &pWeapon->miscPos, "Rail gun headlight");
    VfxAddNew(0x242, pOwner, 0, NULL, NULL, &pWeapon->miscPos, "Rail gun headlight 2");

    if (pWeapon->damage == pWeapon->pParentPlayerwep->baseDamage) {
        XGSfxPlay3D(gXGSfxVar.vags[19], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
    } else {
        XGSfxPlay3D(gXGSfxVar.vags[2], 255, 256, &pWeapon->pos, pOwner->sfxScreen | 4, 14.0f);
    }
}

/*
================
WeaponControlRailgun

Moves the beam with its bike. Once it has hit the track (bit 12 of mode) its end stays there
================
*/
void WeaponControlRailgun(sWeapon *pWeapon, tTime time)
{
    sVec3 endPos;
    sSkeletonNode *pNode;

    if (WeaponTestExpiry(pWeapon, time) == 1) {
        return;
    }

    endPos.x = 0.0f;
    endPos.y = 0.0f;
    endPos.z = pWeapon->pParentPlayerwep->pWeaponData->MaxRange;
    pNode = pWeapon->pParentPlayerwep->pNode1;

    pWeapon->pos = pNode->pos;

    if (!(pWeapon->mode & 0x1000)) {
        Vec3_MulMat(&pWeapon->miscPos, &endPos, &gCycleVar.pCycles[pWeapon->owner]->mat);

        pWeapon->miscPos.x += pWeapon->pos.x;
        pWeapon->miscPos.y += pWeapon->pos.y;
        pWeapon->miscPos.z += pWeapon->pos.z;
    }
}

/*
================
WeaponTerminateRailgun

Ends the beam
================
*/
void WeaponTerminateRailgun(sWeapon *pWeapon)
{
    WeaponDestroy(pWeapon);
}

/*
================
WeaponWorldColRailgun

The beam hits the track: it ends there
================
*/
void WeaponWorldColRailgun(sObjWorldColRep *pRep)
{
    sWeapon *pWep;

    pWep = pRep->pObj->pData;

    if (!(pWep->mode & 0x1000)) {
        VfxAddNew(0x240, NULL, 0, NULL, &pRep->poi, NULL, "Mega spark");

        pWep->mode |= 0x1000;
        pWep->miscPos = pRep->poi;
    }
}

/*
================
WeaponBikeColRailgun

The beam hits a bike: it takes some of the shield, once per shot for each bike (the lower bits of mode)
================
*/
void WeaponBikeColRailgun(sObjObjColRep *pRep)
{
    sCycle *pCycle;
    sWeapon *pWep;

    pCycle = pRep->pObjA->pData;
    pWep = pRep->pObjB->pData;

    if (!((pWep->mode >> pCycle->cycleNum) & 1)) {
        VfxAddNew(0x241, pCycle, 0, NULL, NULL, NULL, "Rocket bike hit 1");
        VfxAddNew(0x241, pCycle, 0, NULL, NULL, NULL, "Rocket bike hit 2");

        CycleShieldReduce(pCycle, pWep->damage);
        CycleApplyVibration(pCycle, 18, 12);
        pCycle->InterestMask |= 8;
        VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield hit");

        pWep->mode |= 1 << pCycle->cycleNum;

        WeaponAI_BikeWepCol(pWep->owner, pCycle->cycleNum, pRep->time);
    }
}

/*
================
WeaponWorldCollisionHandler

A weapon has hit the track: each kind does something else. Returns true if there was nothing to do
================
*/
bool WeaponWorldCollisionHandler(sObjWorldColRep *pRep)
{
    if (OC_WorldReportIsValid(pRep)) {
        sWeapon *pWeapon = pRep->pObj->pData;

        pWeapon->pWorldColFn(pRep);

        return false;
    }

    return true;
}

/*
================
WeaponWeaponCollisionHandler

Two weapons of different bikes have hit each other: both end
================
*/
bool WeaponWeaponCollisionHandler(sObjObjColRep *pRep)
{
    sWeapon *pWepA;
    sWeapon *pWepB;

    if (!OC_ReportIsValid(pRep)) {
        return false;
    }

    pWepA = pRep->pObjA->pData;
    pWepB = pRep->pObjB->pData;

    if (pWepA->owner != pWepB->owner) {
        pWepA->timeWhenEnds = 0;
        pWepB->timeWhenEnds = 0;

        PlayerWepStop(pWepA->pParentPlayerwep, 0, pRep->time);
        PlayerWepStop(pWepB->pParentPlayerwep, 0, pRep->time);

        VfxAddNew(0x200, NULL, 0, NULL, &pRep->poi, NULL, "Sparkle hit 1");

        return true;
    }

    return false;
}

/*
================
WeaponBikeCollisionHandler

Like BikeWeaponCollisionHandler, with the weapon first
================
*/
bool WeaponBikeCollisionHandler(sObjObjColRep *pRep)
{
    sOC *pTemp;

    pTemp = pRep->pObjA;
    pRep->pObjA = pRep->pObjB;
    pRep->pObjB = pTemp;

    return BikeWeaponCollisionHandler(pRep);
}

/*
================
BikeWeaponCollisionHandler

A weapon has hit a bike: each kind does something else
================
*/
bool BikeWeaponCollisionHandler(sObjObjColRep *pRep)
{
    sWeapon *pWep;

    if (OC_ReportIsValid(pRep)) {
        pWep = pRep->pObjB->pData;
        pWep->pBikeColFn(pRep);

        return true;
    }

    return false;
}

/*
================
WeaponWeaponCollideInterest

Whether two weapons can hit each other: rear blasters never do, and mines and rockets not those of the same bike
================
*/
bool WeaponWeaponCollideInterest(sOC *pObjA, sOC *pObjB)
{
    sWeapon *pWepA;
    sWeapon *pWepB;

    pWepA = pObjA->pData;
    pWepB = pObjB->pData;

    if (pWepA->type == WEAPON_MICROMINES && pWepB->type == WEAPON_MICROMINES && pWepA->owner == pWepB->owner) {
        return false;
    }

    if (pWepA->type == WEAPON_REARBLASTERS || pWepB->type == WEAPON_REARBLASTERS) {
        return false;
    }

    if (pWepA->type == WEAPON_ROCKETS && pWepB->type == WEAPON_ROCKETS && pWepA->owner == pWepB->owner) {
        return false;
    }

    return true;
}

/*
================
BikeWeaponCollideInterest

Whether a weapon can hit a bike: not its owner, and not a bike that it holds already
================
*/
bool BikeWeaponCollideInterest(sOC *pObjA, sOC *pObjB)
{
    sWeapon *pWep;
    sCycle *pCyc;

    pWep = pObjB->pData;
    pCyc = pObjA->pData;

    if (pCyc->weaponAffect.pWep == pWep) {
        return false;
    }

    return pCyc->cycleNum != pWep->owner;
}

/*
================
WeaponBikeCollideInterest

Like BikeWeaponCollideInterest, with the weapon first
================
*/
bool WeaponBikeCollideInterest(sOC *pObjA, sOC *pObjB)
{
    return BikeWeaponCollideInterest(pObjB, pObjA);
}

/*
================
BikeOutsideWorldHandler

Does nothing for a bike that leaves the world
================
*/
void BikeOutsideWorldHandler(sOC *pObj)
{
}

/*
================
WeaponOutsideWorldHandler

Does nothing for a weapon that leaves the world: it ends by itself when its time is over
================
*/
void WeaponOutsideWorldHandler(sOC *pObj)
{
}

/*
================
BikeWeaponCollisionIsSoft

A weapon never pushes a bike away as something solid does
================
*/
bool BikeWeaponCollisionIsSoft(sOC *pA, sOC *pB)
{
    return true;
}

/*
================
WeaponBikeCollisionIsSoft

Like BikeWeaponCollisionIsSoft, with the weapon first
================
*/
bool WeaponBikeCollisionIsSoft(sOC *pA, sOC *pB)
{
    return BikeWeaponCollisionIsSoft(pB, pA);
}

/*
================
WeaponAffectSet

A weapon takes hold of a bike. What held it before lets go. Disruptor and leech hold it until they end themselves
================
*/
void WeaponAffectSet(sWeaponAffect *pWeaponAffect, sWeapon *pWep, s32 cycle, tTime time)
{
    if (pWeaponAffect->pWep) {
        if (pWeaponAffect->pWep->type == WEAPON_EMP) {
            WeaponAffectReset(pWeaponAffect, time, 1);
        } else {
            WeaponAffectReset(pWeaponAffect, time, 0);
        }
    }

    pWeaponAffect->affected = pWep->type;
    pWeaponAffect->pWep = pWep;

    switch (pWeaponAffect->affected) {
    case WEAPON_EMP:
        pWeaponAffect->timeWhenExpires = pWep->timeWhenEnds + 1000;
        break;

    case WEAPON_DISRUPTOR:
        if (gCycleVar.pCycles[cycle]->type < CYCLE_TYPE_AI) {
            pWeaponAffect->sfx.num = 6;
            pWeaponAffect->sfx.vol = 255;
            pWeaponAffect->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pWeaponAffect->sfx.num], pWeaponAffect->sfx.vol, 256,
                    &gCycleVar.pCycles[cycle]->pos, gCycleVar.pCycles[cycle]->sfxScreen | 0x2004, 14.0f);
        }

        pWeaponAffect->timeWhenExpires = -1;
        break;

    case WEAPON_LEECH:
        if (gCycleVar.pCycles[cycle]->type < CYCLE_TYPE_AI) {
            pWeaponAffect->sfx.num = 21;
            pWeaponAffect->sfx.vol = 220;
            pWeaponAffect->sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pWeaponAffect->sfx.num], pWeaponAffect->sfx.vol, 256,
                    &gCycleVar.pCycles[cycle]->pos, gCycleVar.pCycles[cycle]->sfxScreen | 0x2004, 14.0f);
        }

        pWeaponAffect->timeWhenExpires = -1;
        break;

    case WEAPON_FLASHMORTAR:
        if (gCycleVar.pCycles[cycle]->type == CYCLE_TYPE_AI) {
            pWeaponAffect->timeWhenExpires = time + 2000;
        } else {
            pWeaponAffect->timeWhenExpires = 0;
        }
        break;

    default:
        pWeaponAffect->timeWhenExpires = time + 1000;
        break;
    }

    pWeaponAffect->timeWhenHit = time;
    pWeaponAffect->timeMisc = 0;
    pWeaponAffect->cycle = cycle;

    WeaponAffectSetVfx(pWeaponAffect);
}

/*
================
WeaponAffectReset

Ends the hold of a weapon on a bike. After a pulse the bike's own weapon comes out again, unless flag is set because another weapon takes hold at
once
================
*/
void WeaponAffectReset(sWeaponAffect *pWeaponAffect, tTime time, s32 flag)
{
    if (pWeaponAffect->affected == WEAPON_EMP && !flag) {
        sCycle *pCycle = gCycleVar.pCycles[pWeaponAffect->cycle];

        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);

        CycleWeaponsPodSelect(pCycle, time);
    }

    pWeaponAffect->affected = 0;
    pWeaponAffect->pWep = NULL;
    pWeaponAffect->timeWhenExpires = 0;
    pWeaponAffect->timeWhenHit = 0;
    pWeaponAffect->cycle = 0;
    pWeaponAffect->angle = 0.0f;

    if (pWeaponAffect->pVfx1) {
        VfxKill(pWeaponAffect->pVfx1);
        pWeaponAffect->pVfx1 = NULL;
    }

    if (pWeaponAffect->pVfx2) {
        VfxKill(pWeaponAffect->pVfx2);
        pWeaponAffect->pVfx2 = NULL;
    }

    if (pWeaponAffect->sfx.handle != -1) {
        SfxStop(pWeaponAffect->sfx.handle);
        pWeaponAffect->sfx.handle = -1;
    }

    pWeaponAffect->sfx.num = -1;
}

/*
================
WeaponAffectSetVfx

Shows on a bike that a pulse has hit it
================
*/
void WeaponAffectSetVfx(sWeaponAffect *pWeaponAffect)
{
    switch (pWeaponAffect->affected) {
    case WEAPON_EMP:
        pWeaponAffect->pVfx1 = VfxAddNew(0x341, gCycleVar.pCycles[pWeaponAffect->cycle], 0, NULL, NULL, NULL, "EMP hit");
        pWeaponAffect->pVfx2 = VfxAddNew(0x341, gCycleVar.pCycles[pWeaponAffect->cycle], 0, NULL, NULL, NULL, "EMP hit 2");
        break;

    case WEAPON_DISRUPTOR:
        break;
    }
}

/*
================
WeaponAffectProcessAll

Looks after each bike that a weapon holds, once per frame: it can't fire, a pulse moves its pods, and a flash mortar gives it an angle at which a
computer rider steers off
================
*/
void WeaponAffectProcessAll(tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (pCycleVars->pCycles[ct]->weaponAffect.affected) {
            if (pCycleVars->pCycles[ct]->pCurWeapon) {
                PlayerWepStop(pCycleVars->pCycles[ct]->pCurWeapon, 0, time);
            }

            if (pCycleVars->pCycles[ct]->weaponAffect.affected == WEAPON_EMP) {
                WeaponAffectPods(&pCycleVars->pCycles[ct]->weaponAffect, time);
            }

            if (pCycleVars->pCycles[ct]->weaponAffect.affected == WEAPON_FLASHMORTAR) {
                if (pCycleVars->pCycles[ct]->weaponAffect.angle == 0.0f) {
                    s32 angle;    // our name

                    angle = RandomGetRange(10, 30);
                    if (RandomGetRange(0, 1)) {
                        angle = -angle;
                    }

                    pCycleVars->pCycles[ct]->weaponAffect.angle = angle * 0.01f;
                }
            }

            if (pCycleVars->pCycles[ct]->weaponAffect.timeWhenExpires != -1) {
                if (pCycleVars->pCycles[ct]->weaponAffect.timeWhenExpires < time) {
                    WeaponAffectReset(&pCycleVars->pCycles[ct]->weaponAffect, time, 0);
                }

                if (pCycleVars->pCycles[ct]->weaponAffect.sfx.num != -1) {
                    if (pCycleVars->pCycles[ct]->weaponAffect.sfx.handle == -1) {
                        pCycleVars->pCycles[ct]->weaponAffect.sfx.handle = XGSfxPlay3D(gXGSfxVar.vags[pCycleVars->pCycles[ct]->weaponAffect.sfx.num],
                                pCycleVars->pCycles[ct]->weaponAffect.sfx.vol, 256, &pCycleVars->pCycles[ct]->pos,
                                pCycleVars->pCycles[ct]->sfxScreen | 0x2004, 14.0f);
                    } else {
                        pCycleVars->pCycles[ct]->weaponAffect.sfx.handle = XGSfxPlay3D(pCycleVars->pCycles[ct]->weaponAffect.sfx.handle,
                                pCycleVars->pCycles[ct]->weaponAffect.sfx.vol, 256, &pCycleVars->pCycles[ct]->pos,
                                pCycleVars->pCycles[ct]->sfxScreen | 0x2008, 14.0f);
                    }
                }
            }
        }
    }
}

/*
================
WeaponAffectRemoveThis

Lets go of each bike that this weapon holds
================
*/
void WeaponAffectRemoveThis(sWeapon *pWeapon, tTime time)
{
    sCycleClass *pCycleVars = &gCycleVar;
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (pCycleVars->pCycles[ct]->weaponAffect.affected) {
            if (pCycleVars->pCycles[ct]->weaponAffect.pWep == pWeapon) {
                WeaponAffectReset(&pCycleVars->pCycles[ct]->weaponAffect, time, 0);
            }
        }
    }
}

/*
================
WeaponAffectPods

Opens or closes one of a bike's pods at random, now and then
================
*/
void WeaponAffectPods(sWeaponAffect *pWeaponAffect, tTime time)
{
    sCycle *pCycle = gCycleVar.pCycles[pWeaponAffect->cycle];
    s32 open;

    // BUG: open is set again before anything reads it
    if (RandomGetRange(0, 10) < 5) {
        open = 1;    // nothing reads it
    }

    if (RandomGetRange(0, 3) == 0) {
        if (RandomGetRange(0, 10) < 5) {
            open = 1;
        } else {
            open = 0;
        }

        switch (RandomGetRange(0, 3)) {
        case 0:
            if (open) {
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_OPEN, time);
            } else {
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
            }
            break;

        case 1:
            if (open) {
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_OPEN_3, time);
            } else {
                CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
            }
            break;

        case 2:
            if (open) {
                CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_OPEN, time);
            } else {
                CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
            }
            break;

        case 3:
            if (open) {
                CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_OPEN, time);
            } else {
                CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
            }
            break;
        }
    }
}

/*
================
WeaponBezier3

The point at mu (0 to 1) of a curve from start to end that is drawn towards mid
================
*/
sVec3 WeaponBezier3(sVec3 *start, sVec3 *mid, sVec3 *end, double mu)
{
    double mum1;    // our name
    double mum12;    // our name
    double mu2;    // our name
    sVec3 p;

    mu2 = mu * mu;
    mum1 = 1 - mu;
    mum12 = mum1 * mum1;

    p.x = start->x * mum12 + 2 * mid->x * mum1 * mu + end->x * mu2;
    p.y = start->y * mum12 + 2 * mid->y * mum1 * mu + end->y * mu2;
    p.z = start->z * mum12 + 2 * mid->z * mum1 * mu + end->z * mu2;

    return p;
}

/*
================
WeaponBezierDraw

Does nothing in this version
================
*/
void WeaponBezierDraw(void)
{
}

/*
================
WeaponBezierDrawLine

Does nothing in this version
================
*/
void WeaponBezierDrawLine(sVec3 *pStart, sVec3 *pEnd, s32 col, s32 owner)
{
}

/*
================
WeaponAim

How far a weapon's target is off the line straight behind the owner, as an angle that is negative on one side. 0 without a target
================
*/
u16 WeaponAim(sWeapon *pWeapon)
{
    sCycleClass *pCycleVars = &gCycleVar;
    sCycle *pSource;
    sCycle *pTarget;
    sVec3 forward = { 0.0f, 0.0f, 1.0f };
    sVec3 forwardOwner;
    sVec3 delta;
    sVec3 finalDelta;
    u16 retVal;

    if (pWeapon->target == -1) {
        return 0;
    }

    pSource = pCycleVars->pCycles[pWeapon->owner];
    pTarget = pCycleVars->pCycles[pWeapon->target];

    Vec3_Sub(&delta, &pWeapon->pos, &pTarget->pos);
    Vec3_Norm(&delta);

    Vec3_MulMat(&forwardOwner, &forward, &pSource->mat);
    retVal = Math_ArcCos(Vec3_Dot(&forwardOwner, &delta));

    // to the other side
    Vec3_MulMatTransp(&finalDelta, &delta, &pSource->mat);
    if (finalDelta.x < 0.0f) {
        retVal = -retVal;
    }

    return retVal;
}

/*
================
WeaponAcquireTarget

The bike that is nearest to a weapon, or -1. Of flags, bit 0 has to be set, bit 1 leaves out the bikes behind the owner and bit 2 those in front of it
================
*/
s32 WeaponAcquireTarget(sWeapon *pWeapon, s32 flags)
{
    s32 ct;
    sVec3 delta;
    sVec3 ahead = { 0.0f, 0.0f, 1.0f };
    sVec3 bikeVec;
    s32 dist;
    s32 bestDist = -1;
    s32 bestCycle;
    sCycleClass *pCycleVars = &gCycleVar;
    f32 dp;

    bestCycle = -1;

    if (flags & 1) {
        Vec3_MulMat(&bikeVec, &ahead, &pCycleVars->pCycles[pWeapon->owner]->mat);
        Vec3_Normalise(&bikeVec);

        for (ct = 0; ct < pCycleVars->numCycles; ct++) {
            if (ct != pWeapon->owner) {
                Vec3_Sub(&delta, &pWeapon->pos, &pCycleVars->pCycles[ct]->pos);
                dist = Vec3_Len(&delta);
                Vec3_Norm(&delta);

                dp = Vec3_Dot(&bikeVec, &delta);

                if (flags & 2) {
                    if (dp > 0.0f) {
                        continue;
                    }
                }

                if (flags & 4) {
                    if (dp < 0.0f) {
                        continue;
                    }
                }

                if (bestDist == -1) {
                    bestDist = dist;
                    bestCycle = ct;
                }

                if (dist < bestDist) {
                    bestDist = dist;
                    bestCycle = ct;
                }
            }
        }

        return bestCycle;
    }

    return -1;
}

/*
================
WeaponTrackAdjust

Tilts a weapon up or down to follow the track: towards the first node of the track beyond the point where it will be in 15 frames
================
*/
void WeaponTrackAdjust(sWeapon *pWeapon, s32 nodes)
{
    sAINode *pNode;
    sMat33 inv;
    sVec3 delta;
    sVec3 invDelta;
    sMat33 rotMat;
    s16 finalAngle;
    sVec3 move;

    Mat33_CopyInverse(&inv, &pWeapon->mat);

    move = pWeapon->vel;
    move.x *= 15.0f;
    move.y *= 15.0f;
    move.z *= 15.0f;

    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &move);
    pNode = WeaponGetNearestNode(pWeapon);

    if (pNode) {
        Vec3_Sub(&pWeapon->pos, &pWeapon->pos, &move);

        Vec3_Sub(&delta, &pNode->pos, &pWeapon->pos);
        Vec3_MulMat(&invDelta, &delta, &inv);
        invDelta.y += 0.658f;

        finalAngle = -Math_ArcTan(invDelta.y / invDelta.z);

        if (finalAngle > 800) {
            finalAngle = 800;
        } else {
            if (finalAngle < -800) {
                finalAngle = -800;
            }
        }

        Mat33_SetRotX(&rotMat, finalAngle);
        Mat33_Mul(&pWeapon->mat, &rotMat, &pWeapon->mat);
    }
}

/*
================
WeaponGetNearestNode

The nearest node of the track that lies in front of a weapon, or NULL. Once it has a node, only that one and those that follow it are looked at
================
*/
sAINode *WeaponGetNearestNode(sWeapon *pWeapon)
{
    static int te; // nothing reads these two
    static int te2;
    sAINode *pNode;
    sAIClass *pAIVars = &gAIClass;
    s32 ct;
    sVec3 delta;
    sAINode *pBestNode = NULL;
    f32 bestLen = FLT_MAX;
    sMat33 inv;
    sVec3 newVec;
    f32 len;    // our name

    pNode = pWeapon->pAINode;

    Mat33_CopyInverse(&inv, &pWeapon->mat);

    if (!pNode) {
        for (ct = 0, pNode = pAIVars->pAINodes; ct < pAIVars->nodeCount; ct++, pNode++) {
            Vec3_Sub(&delta, &pWeapon->pos, &pNode->pos);
            len = Vec3_Len(&delta);

            if (pNode->flags & 0x10) {
                continue;
            }

            if (len < bestLen || ct == 0) {
                Vec3_MulMat(&newVec, &delta, &inv);

                if (newVec.z < 0.0f) {
                    pBestNode = pNode;
                    bestLen = len;
                }
            }
        }

        te = 1;
    } else {
        s32 branches;
        s32 ct;

        te2++;

        Vec3_Sub(&delta, &pWeapon->pos, &pWeapon->pAINode->pos);
        pBestNode = pWeapon->pAINode;
        bestLen = Vec3_Len(&delta);
        Vec3_MulMat(&newVec, &delta, &inv);

        // it is behind the weapon already
        if (newVec.z > 0.0f) {
            pBestNode = NULL;
            bestLen = FLT_MAX;
        }

        branches = AINodeCountBranches(pWeapon->pAINode, 1);

        for (ct = 0; ct < branches; ct++) {
            pNode = pWeapon->pAINode->pForwardLinks[ct];

            Vec3_Sub(&delta, &pWeapon->pos, &pNode->pos);
            len = Vec3_Len(&delta);

            if (pNode->flags & 0x10) {
                continue;
            }

            if (len < bestLen) {
                Vec3_MulMat(&newVec, &delta, &inv);

                if (newVec.z < 0.0f) {
                    pBestNode = pNode;
                    bestLen = len;
                }
            }
        }
    }

    return pBestNode;
}

/*
================
WeaponWobbleBike

A mine (nothing else) pushes a bike away, mostly to the side, and brakes it
================
*/
void WeaponWobbleBike(sCycle *pCycle, sWeapon *pWep)
{
    if (pWep->type == WEAPON_MICROMINES) {
        sVec3 repulseVec;
        sVec3 delta;

        Vec3_Sub(&delta, &pCycle->pos, &pWep->pos);
        Vec3_MulMatTransp(&delta, &delta, &pCycle->mat);
        Vec3_Normalise(&delta);

        // how strong the push is each way, and then the push
        repulseVec.x = pCycle->control.speed * 1.6f;
        repulseVec.y = pCycle->control.speed * -0.3f;
        repulseVec.z = pCycle->control.speed * -0.3f;

        repulseVec.x = delta.x * repulseVec.x;
        repulseVec.y = delta.y * repulseVec.y;
        repulseVec.z = delta.z * repulseVec.z;

        if (repulseVec.z > 0.0f) {
            repulseVec.z = -repulseVec.z;
        }

        Vec3_MulMat(&repulseVec, &repulseVec, &pCycle->mat);
        ControlAddDirectForce(&pCycle->control, &repulseVec);
    }
}

/*
================
WeaponTestInit

Gives a bike each of the weapons
================
*/
void WeaponTestInit(s32 cycleNum)
{
    s32 ct;

    PlayerWepInitCycle(cycleNum);

    for (ct = 1; ct < 12; ct++) {
        PlayerWepAdd(cycleNum, ct, 0);
    }

    gCycleVar.pCycles[cycleNum]->pCurWeapon = gCycleVar.pCycles[cycleNum]->pWeaponList;

    CycleWeaponsPodSelect(gCycleVar.pCycles[cycleNum], 0);
}
