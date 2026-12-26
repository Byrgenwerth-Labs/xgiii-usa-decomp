// CYCLE.c -- the bikes: their models and moving parts, their shadows, sounds and shields, and what happens when they hit something

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "x/inc/xmd.h"
#include "x/inc/xrenderstate.inl"
#include "xg3/inc/ai.h"
#include "xg3/inc/cycle.h"
#include "control/inc/control.h"

static void CycleHeadUpdate(sCycle *pCycle);

sMat33 gShadowMat;
sVec3 gShadCorn[2];

sCycleClass gCycleVar;

/*
================
CycleInit

Does nothing in this version
================
*/
void CycleInit(void)
{
}

/*
================
CycleTerm

Does nothing in this version
================
*/
void CycleTerm(void)
{
}

/*
================
CycleLoad

Loads the list of the bikes: their models, animations and textures
================
*/
void CycleLoad(void)
{
    sCycleClass *pCycleVar = &gCycleVar;

    ResLoad("Cycles.CYL", (void **) &pCycleVar->pCycleResList);
}

/*
================
CycleFree

Frees the list of the bikes
================
*/
void CycleFree(void)
{
    sCycleClass *pCycleVar = &gCycleVar;

    ResFree((void **) &pCycleVar->pCycleResList);
}

/*
================
CycleRayCastToSetPositionOnTrack

Puts a bike on the ground that is no more than 5 above or below it, along its own upright axis
================
*/
void CycleRayCastToSetPositionOnTrack(sCycle *pCycle)
{
    sP2Ray r;
    sVec3 rUpDelta;
    sVec3 rDownDelta;
    f32 scaleUp = 5.0f;
    f32 scaleDown = -5.0f;

    rUpDelta.x = pCycle->mat.Yx * scaleUp;
    rUpDelta.y = pCycle->mat.Yy * scaleUp;
    rUpDelta.z = pCycle->mat.Yz * scaleUp;

    rDownDelta.x = pCycle->mat.Yx * scaleDown;
    rDownDelta.y = pCycle->mat.Yy * scaleDown;
    rDownDelta.z = pCycle->mat.Yz * scaleDown;

    Vec3_Add(&r.s, &pCycle->pos, &rUpDelta);
    Vec3_Add(&r.e, &pCycle->pos, &rDownDelta);

    ColX_BuildRay(&r, &r.s, &r.e);

    if (ColX_FoolProofRayCast(&r, gpOctTree->pNodes)) {
        pCycle->pos = r.e;
    }
}

/*
================
CycleCreate

Makes a bike with its rider: the model and its moving parts, the player's or the computer's control, the physics, the sounds and the object for
collisions. Returns NULL if there is no memory for it
================
*/
sCycle *CycleCreate(sCycleDef *pDef, tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sCycle *pCycle = NULL;
    sCycleRes *pCycleRes;
    sOC_BikeSetup ocol;
    s32 i;

    if (!MemBlockAllocLo((memHandle *) &pCycle, sizeof(sCycle))) {
        return NULL;
    }

    pCycleVar->pCycles[pCycleVar->numCycles] = pCycle;

    MemBlockSet32((memHandle) pCycle, 0, sizeof(sCycle));

    pCycleRes = pCycleVar->pCycleResList->pCycleRes[pDef->rider];

    pCycle->cycleNum = pCycleVar->numCycles;
    pCycle->team = pCycleRes->team;
    pCycle->type = pDef->type;
    pCycle->rider = pDef->rider;
    pCycle->pCycleRes = pCycleRes;
    pCycle->brakeLightL = pCycle->brakeLightR = 0;
    pCycle->VfxAmmoCharge = pCycle->VfxShieldCharge = NULL;
    pCycle->weaponFreezeCount = 0;

    for (i = 0; i < 8; i++) {
        pCycle->sgBoost[i] = true;
    }

    if (pCycle->type == CYCLE_TYPE_PLAYER1 || pCycle->type == CYCLE_TYPE_PLAYER2) {
        pCycle->sfxScreen = pCycle->type;
    } else {
        pCycle->sfxScreen = 2;
    }

    pCycle->pSkeleton = SkeletonCreate(pCycleRes->pSkeletonDef);
    SkelAnimSetup(pCycle->pSkeleton, &pCycle->skelAnim, pCycle->channel, 6, pCycle);

    pCycle->skelAnimSfx1 = -1;
    pCycle->skelAnimSfx2 = -1;

    {
        sSkeletonNode *pNode;

        // the wheels are as large as their nodes are away from the parts that hold them
        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 23);
        pCycle->fWheelInvRadius = Vec3_InvLen(&pNode->localPos);

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 26);
        pCycle->rWheelInvRadius = Vec3_InvLen(&pNode->localPos);

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 11);
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 12);
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 15);
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 16);
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 11);
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 43);
        pCycle->pTurretNode[0] = pNode;
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 44);
        pCycle->pTurretNode[1] = pNode;
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;

        pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 45);
        pCycle->pTurretNode[2] = pNode;
        pNode->flags |= SKELETON_FLAGS_NO_RENDER;
    }

    pCycle->pMineNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 9);
    pCycle->pBrakeNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 57);
    pCycle->pHeadlightNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 5);
    pCycle->pVfxTurboL = NULL;
    pCycle->pVfxTurboR = NULL;
    pCycle->skidding = 0;
    pCycle->hitGround = 0;

    if (pDef->type == CYCLE_TYPE_AI) {
        TaskSet(&pCycle->task, CycleDefaultControl, pCycle, time);
        pCycle->control.pCurrInput = NULL;
        pCycle->control.pPrevInput = NULL;
        pCycle->cameraindex = -1;

        if (gGameVar.gameMode != GAME_MODE_DEMO_ACTIVE) {
            pDef->model = gGameDataVar.players[0].engineNumber;
        } else {
            pDef->model = 7;
        }

        WeaponAIBikeInnit(pCycleVar->numCycles);

        {
            int engineTypes[2];
            int ii;

            for (ii = 0; ii < 2; ii++) {
                engineTypes[ii] = 0;
            }

            for (ii = 0; ii < gGameVar.numPlayers; ii++) {
                engineTypes[ii] = gGameDataVar.players[ii].engineNumber;
            }

            pDef->model = AIGetEngineType(pCycleVar->numCycles, gGameVar.numPlayers, engineTypes);
        }
    } else {
        TaskSet(&pCycle->task, PlayerControl, pCycle, time);

        switch (pDef->type) {
        case CYCLE_TYPE_PLAYER1:
            pCycle->control.pCurrInput = &gPlayerVar.player[0].input;
            pCycle->control.pPrevInput = &gPlayerVar.player[0].prevInput;
            pCycle->cameraindex = 0;
            PlayerWepGiveWeapons(0, time);
            pDef->model = gGameDataVar.players[0].engineNumber;
            break;

        case CYCLE_TYPE_PLAYER2:
            pCycle->control.pCurrInput = &gPlayerVar.player[1].input;
            pCycle->control.pPrevInput = &gPlayerVar.player[1].prevInput;
            pCycle->cameraindex = 1;
            PlayerWepGiveWeapons(1, time);
            pDef->model = gGameDataVar.players[1].engineNumber;
            break;

        case CYCLE_TYPE_PLAYER3:
        case CYCLE_TYPE_PLAYER4:
            break;
        }
    }

    TaskCachedInsert(&pCycle->task);

    pCycle->mat = pDef->mat;
    pCycle->renderMat = pDef->mat;
    pCycle->pos = pDef->pos;

    CycleRayCastToSetPositionOnTrack(pCycle);

    pCycle->rechargeAmmo = 0;
    pCycle->rechargeShield = 0;
    pCycle->EnteredAmmoRecharge = 0;
    pCycle->EnteredShieldRecharge = 0;
    pCycle->rechargeHandle = -1;
    pCycle->bBoost = false;
    pCycle->bWeapons = false;
    pCycle->NumWallCollisions = 0;
    pCycle->ammoMax = pCycle->itemList[PLAYERITEM_AMMO_MAX].val;
    pCycle->ammo = pCycle->itemList[PLAYERITEM_AMMO_MAX].val;
    pCycle->shieldMax = pCycle->itemList[PLAYERITEM_SHIELD_MAX].val;
    pCycle->shield = pCycle->itemList[PLAYERITEM_SHIELD_MAX].val;
    pCycle->bPhysics = false;

    if (pDef->type == CYCLE_TYPE_AI) {
        pCycle->jumpState = JUMP_ALLOWED;
    } else {
        pCycle->jumpState = JUMP_NOT_ALLOWED;
    }

    ControlInitialise(&pCycle->control, &pCycle->pos, &pCycle->mat, pCycle);
    ControlEngage(&pCycle->control);
    ControlComputeValues(&pCycle->control, pDef->model);

    XGSfxEngineCreate(pCycle);
    XGSfxEngineInit(&pCycle->sfxEngine, &pCycle->pos);

    pCycle->oCol.type = OC_BIKE;
    ocol.pPos = &pCycle->control.position;
    ocol.pOldPos = &pCycle->control.oldPosition;
    ocol.radius = 1.5f;
    OC_InitObj(&pCycle->oCol, &ocol, pCycle);

    pCycle->weaponAffect.sfx.handle = -1;
    WeaponAffectReset(&pCycle->weaponAffect, time, 0);

    PlayerWepInitLocks(&pCycle->lockon);

    pCycle->lightCache.numLights = 0;
    pCycle->lightMask = 1 << pCycleVar->numCycles;

    // the parts that move without an animation: the rider's neck, the wheels and what they hang on
    Mat33_SetIdentity(&pCycle->neckMat);
    SkeletonNodeLock(SkeletonFindNodeByTag(pCycle->pSkeleton, 54), &pCycle->neckMat);

    Mat33_SetIdentity(&pCycle->fWheel);
    SkeletonNodeLock(SkeletonFindNodeByTag(pCycle->pSkeleton, 22), &pCycle->fWheel);

    Mat33_SetIdentity(&pCycle->rWheel);
    SkeletonNodeLock(SkeletonFindNodeByTag(pCycle->pSkeleton, 25), &pCycle->rWheel);

    Mat33_SetIdentity(&pCycle->fSuspension);
    SkeletonNodeLock(SkeletonFindNodeByTag(pCycle->pSkeleton, 53), &pCycle->fSuspension);

    Mat33_SetIdentity(&pCycle->rSuspension);
    SkeletonNodeLock(SkeletonFindNodeByTag(pCycle->pSkeleton, 24), &pCycle->rSuspension);

    pCycle->pVfxWeather = NULL;

    XGSfxMaterialInit(&pCycle->sfxMat, pCycle->cycleNum, 0);
    XGSfxSonicInit(&pCycle->sfxSonic, pCycle->cycleNum);
    XGSfxColInit(&pCycle->sfxColBike, pCycle->cycleNum, 0);
    XGSfxColInit(&pCycle->sfxColWorld, pCycle->cycleNum, 0);
    XGSfxBoostInit(&pCycle->sfxBoost, pCycle->cycleNum);
    XGSfxSkidInit(pCycle->cycleNum);
    XGSfxExplodeInit(&pCycle->sfxExplode, pCycle->cycleNum);

    {
        s32 ct;

        for (ct = 0; ct < 12; ct++) {
            pCycle->weaponAngle[ct] = 2.0f;
        }
    }

    pCycleVar->numCycles++;

    return pCycle;
}

/*
================
CycleDelete

Removes a bike with its tasks, its sounds, its skeleton, its object for collisions and its physics
================
*/
void CycleDelete(sCycle **ppCycle)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sCycle *pCycle;
    u32 channel;

    pCycle = *ppCycle;

    for (channel = 0; channel < 6; channel++) {
        TaskDelete(&pCycle->channel[channel].task);
    }

    XGSfxSonicTerm(&pCycle->sfxSonic);

    XGSfxMaterialInit(&pCycle->sfxMat, pCycle->rider, 1);

    SkeletonDelete(&pCycle->pSkeleton);

    TaskDelete(&pCycle->task);

    if (!pCycle->gameFlow.bIsDead && !pCycle->gameFlow.bIsDying) {
        OC_DeleteObject(&pCycle->oCol);
    }

    if (!pCycle->gameFlow.bIsDead && !pCycle->gameFlow.bIsDying) {
        ControlDisengage(&pCycle->control);
    }

    MemBlockFree((memHandle *) ppCycle);

    pCycleVar->numCycles--;
}

/*
================
CycleDeleteAll

Removes all bikes
================
*/
void CycleDeleteAll(void)
{
    sCycleClass *pCycleVar = &gCycleVar;
    u32 i;

    for (i = 0; i < 12; i++) {
        if (pCycleVar->pCycles[i]) {
            CycleDelete(&pCycleVar->pCycles[i]);
        }
    }
}

/*
================
CycleRenderAll

Draws the bikes that this player sees: first their shadows, then the bikes, the more roughly the further away they are, and last the reflections on
those close by
================
*/
void CycleRenderAll(tTime time, s32 player)
{
    sCycleClass *pCycleVar = &gCycleVar;
    sGameClass *pGameVar = &gGameVar;
    sCycle *pCycle;
    bool bVisibility[12];
    f32 distance[12];
    u32 i;
    s32 minLod;

    for (i = 0; i < pCycleVar->numCycles; i++) {
        pCycle = pCycleVar->pCycles[i];

        bVisibility[i] = XMDIsOnScreen(&pCycle->pos, pCycle->pSkeleton->radius, &gCameraVar.pCamera->mat, &gCameraVar.pCamera->pos, &distance[i]);
    }

    for (i = 0; i < pCycleVar->numCycles; i++) {
        pCycle = pCycleVar->pCycles[i];

        if (!pCycle->gameFlow.bIsDead && !pCycle->gameFlow.bIsDying && !pCycle->control.timeInAir) {
            CycleShadowRender(pCycle, time);
        }
    }

    for (i = 0; i < pCycleVar->numCycles; i++) {
        pCycle = pCycleVar->pCycles[i];

        if (bVisibility[i]) {
            minLod = player != i;

            if (distance[i] < XGetFloat(X_FLOAT_FOV_Z_SCALE) * 20.0f || pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE
                    || pGameVar->gameMode == GAME_MODE_DEMO_ACTIVE || pGameVar->gameSubMode == GAME_SUBMODE_STARTUP) {
                CycleRender(pCycle, time, minLod);
            } else if (distance[i] < XGetFloat(X_FLOAT_FOV_Z_SCALE) * 80.0f || pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE
                    || pGameVar->gameMode == GAME_MODE_DEMO_ACTIVE) {
                XEnable(X_IGNORE_NORMALS);
                CycleRender(pCycle, time, minLod);
                XDisable(X_IGNORE_NORMALS);
            }
        }
    }

    XEnable(X_TEXTURE_GEN);
    XTexGen(X_FAST_MAP);

    for (i = 0; i < pCycleVar->numCycles; i++) {
        pCycle = pCycleVar->pCycles[i];
        minLod = player != i;

        if (bVisibility[i] && (distance[i] < XGetFloat(X_FLOAT_FOV_Z_SCALE) * 10.0f || pGameVar->gameMode == GAME_MODE_REPLAY_ACTIVE
                || pGameVar->gameMode == GAME_MODE_DEMO_ACTIVE || pGameVar->gameSubMode == GAME_SUBMODE_STARTUP)) {
            XSetTexture(&pCycle->pCycleRes->pEnvMap->header);
            SkeletonRenderEnv(pCycle->pSkeleton, pCycle->pCycleRes->pEnvMap, &gCameraVar.pCamera->mat, &gCameraVar.pCamera->pos, time, minLod);
        }
    }

    XSetTexture(NULL);
    XDisable(X_TEXTURE_GEN);
}

/*
================
CycleRender

Draws a bike: lights it, lets the rider look at a rival close by, in front first, and hands the model over
================
*/
void CycleRender(sCycle *pCycle, tTime time, s32 minLod)
{
    f32 dist;
    int bikeInFront;    // our name
    int bikeBehind;    // our name

    if (!XIsEnabled(X_IGNORE_NORMALS)) {
        if (LightCullLighting(&pCycle->lightCache, &pCycle->pos, pCycle->lightMask)) {
            LightCalcLighting(&pCycle->lightCache, &pCycle->pos);
        }

        LightSetLighting(&pCycle->lightCache);
    }

    bikeInFront = AIGetBikeInFront(pCycle->cycleNum);
    if (bikeInFront != -1) {
        dist = gAIClass.raceAIBikeDetails[pCycle->cycleNum].bike2bikeDistance[bikeInFront];
    } else {
        dist = FLT_MAX;
    }

    if (dist < 40.0f) {
        CycleHeadSetTracking(pCycle, gCycleVar.pCycles[bikeInFront]);
    } else {
        bikeBehind = AIGetBikeBehind(pCycle->cycleNum);
        if (bikeBehind != -1) {
            dist = gAIClass.raceAIBikeDetails[pCycle->cycleNum].bike2bikeDistance[bikeBehind];
        } else {
            dist = FLT_MAX;
        }

        if (dist < 20.0f) {
            CycleHeadSetTracking(pCycle, gCycleVar.pCycles[bikeBehind]);
        } else {
            pCycle->headMode = CYCLE_HEAD_STEERING;
        }
    }

    CycleHeadUpdate(pCycle);

    SkeletonRender(pCycle->pSkeleton, &gCameraVar.pCamera->mat, &gCameraVar.pCamera->pos, time, minLod);
}

sVec3 shadowBlank[4] = {
    { -1.0f, 1.0f, 2.0f },
    { 1.0f, 1.0f, 2.0f },
    { -1.0f, -1.0f, 2.0f },
    { 1.0f, -1.0f, 2.0f }
};

f32 shadowTweak[3] = { 2.55f, 6.2f, 2.5f };

float divis = 8.0f;

/*
================
CycleShadowRender

Draws a bike's shadows, one for each light that shines on it: draws the bike from the light into the texture for shadows, lays a grid on the ground
below the bike, seen from the light too, and draws the texture on it. Bikes far away have none
================
*/
void CycleShadowRender(sCycle *pCycle, tTime time)
{
    sVfxClass *pVfxVar = &gVfxVar;    // our name
    u32 light = 0;
    u32 i;
    u32 ii;
    u32 go;
    sMat44 mat4;
    sVec3 pos;
    sVec3 norm;
    sVec3 pos2;
    sVec4 ra[10][10];
    sMat33 mat;
    sMat33 cameraMat;
    sVec3 cameraPos;
    f32 dist;
    f32 f;
    f32 fromCam;
    f32 x;
    f32 y;
    f32 t2;
    f32 s;
    u32 frame;
    u32 col;

    XDisable(X_DITHER);

    cameraMat = gCameraVar.pCamera->mat;
    cameraPos = gCameraVar.pCamera->pos;
    fromCam = VfxVu0dist(&cameraPos, &pCycle->pos) * XGetFloat(X_FLOAT_FOV_Z_SCALE);
    if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
        fromCam *= 0.5f;
    }

    if (fromCam < 40.0f) {
        for (light = 0; light < pCycle->lightCache.numLights; light++) {
            // the light, from here on in place of the camera
            cameraPos = pCycle->lightCache.lightInst[light].pLight->pos;
            norm = *(sVec3 *) &pCycle->control.matrix.Yx;
            Vec3_Scale(&norm, 5.0f);
            Vec3_Add(&cameraPos, &cameraPos, &norm);

            Vec3_Sub(&pos, &pCycle->pos, &cameraPos);
            dist = 1.0f / VfxVu0MatFaceVector(&mat4, (sVec4 *) &pos);

            if (dist > 2.0f) {
                // the brighter the light, the darker the shadow
                col = pCycle->lightCache.lightInst[light].r + pCycle->lightCache.lightInst[light].g + pCycle->lightCache.lightInst[light].b;
                col >>= 6;
                if (col > 12) {
                    col = 12;
                }
                col = col + (col << 8) + (col << 16);

                cameraMat.Xx = mat4.Xx;
                cameraMat.Xy = mat4.Xy;
                cameraMat.Xz = mat4.Xz;
                cameraMat.Yx = mat4.Yx;
                cameraMat.Yy = mat4.Yy;
                cameraMat.Yz = mat4.Yz;
                cameraMat.Zx = mat4.Zx;
                cameraMat.Zy = mat4.Zy;
                cameraMat.Zz = mat4.Zz;

                pos = pCycle->pos;
                norm = *(sVec3 *) &pCycle->control.matrix.Yx;
                Vec3_Sub(&pos, &pos, &cameraPos);
                pos2 = pos;
                Vec3_Normalise(&pos2);
                t2 = Vec3_Dot(&pos2, &norm);

                // the flatter the light falls on the ground, the finer the grid
                if (t2 > -0.14f) {
                    divis = 8.0f;
                } else if (t2 > -0.17f) {
                    divis = 7.0f;
                } else if (t2 > -0.3f) {
                    divis = 6.0f;
                } else if (t2 > -0.38f) {
                    divis = 5.0f;
                } else if (t2 > -0.5f) {
                    divis = 4.0f;
                } else {
                    divis = 3.0f;
                }

                // a grid in front of the light
                t2 = Vec3_Dot(&pos, &norm);
                f = shadowTweak[0] / (divis - 1.0f);
                y = -f * ((divis - 1.0f) * 0.5f);
                for (ii = 0; ii < (s32) divis; ii++) {
                    x = -(shadowTweak[0] / (divis - 1.0f)) * ((divis - 1.0f) * 0.5f);
                    for (i = 0; i < (s32) divis; i++) {
                        ra[ii][i].x = x;
                        ra[ii][i].y = y;
                        ra[ii][i].z = dist;
                        Vec3_MulMat((sVec3 *) &ra[ii][i], (sVec3 *) &ra[ii][i], &cameraMat);
                        x += f;
                    }
                    y += f;
                }

                // stretched to where its points lie on the ground
                go = true;
                for (ii = 0; ii < (s32) divis; ii++) {
                    for (i = 0; i < (s32) divis; i++) {
                        s = Vec3_Dot((sVec3 *) &ra[ii][i], &norm);
                        if (s >= 0.0f) {
                            go = false;
                            break;
                        }
                        s = t2 / s;
                        Vec3_Scale((sVec3 *) &ra[ii][i], s);
                        Vec3_Add((sVec3 *) &ra[ii][i], (sVec3 *) &ra[ii][i], &cameraPos);
                    }
                }

                if (go) {
                    // clear the texture
                    XDisable(X_CLIPPING);
                    XAlphaFunc(X_COMP_ALWAYS, 0);
                    XBlendFunc(X_BLEND_SUBTRACTIVE);
                    XDepthMask(false);
                    XDisable(X_DEPTH_TEST);
                    XDisable(X_BLEND);
                    XDisable(X_LIGHTING);
                    XDMAAddFlush();
                    XRenderStateSetFrameBuffer(pVfxVar->vramStart >> 13 | 2 << 16 | 2 << 24);

                    XMatrixMode(X_VIEW);
                    XLoadIdentity();
                    XMatrixMode(X_MODEL);
                    XLoadIdentity();
                    XTranslate(0.0f, 0.0f, 0.0f);

                    if (XGetInteger(X_INTEGER_HIGHRES)) {
                        XDrawOffset(-256, -96);
                        XScissor(0, 0, 128, 64);
                    } else {
                        XDrawOffset(-256, -64);
                        XScissor(0, 0, 128, 128);
                    }

                    XSetTexture(NULL);
                    XBegin(X_TRIANGLE_STRIP);
                    XColor(0, 0, 0, 128);
                    XVertex(shadowBlank[0].x, shadowBlank[0].y, shadowBlank[0].z);
                    XVertex(shadowBlank[1].x, shadowBlank[1].y, shadowBlank[1].z);
                    XVertex(shadowBlank[2].x, shadowBlank[2].y, shadowBlank[2].z);
                    XVertex(shadowBlank[3].x, shadowBlank[3].y, shadowBlank[3].z);
                    XEnd();

                    // draw the bike into it, as the light sees it
                    XMatrixMode(X_VIEW);
                    XLoadIdentity();
                    Mat33_Transpose(&cameraMat);
                    XMultMatrix33(&cameraMat);
                    XTranslate(-cameraPos.x, -cameraPos.y, -cameraPos.z);

                    f = atanf(shadowTweak[1] / dist) * 2.0f * 57.29578f; // in degrees
                    if (XGetInteger(X_INTEGER_HIGHRES)) {
                        XProjection(f, shadowTweak[2] * 0.5f, 0.01f, 15000.0f);
                    } else {
                        XProjection(f, shadowTweak[2], 0.01f, 15000.0f);
                    }

                    XRenderStateSetXYOffset((2048 - XGetInteger(X_INTEGER_WIDTH) / 2) * 16
                            | (u64) ((2048 - XGetInteger(X_INTEGER_HEIGHT) / 2) * 16) << 32);

                    mat = pCycle->renderMat;
                    XEnable(X_LIGHTING);
                    XEnable(X_IGNORE_NORMALS);
                    if (fromCam < 9.0f) {
                        XMDRenderStream(&mat, &pCycle->pos, pVfxVar->pVfxRes->HI_shadowModel->pDMAStreamSolid,
                                pVfxVar->pVfxRes->HI_shadowModel->numSolidPolygons);
                    } else {
                        XMDRenderStream(&mat, &pCycle->pos, pVfxVar->pVfxRes->LO_shadowModel->pDMAStreamSolid,
                                pVfxVar->pVfxRes->LO_shadowModel->numSolidPolygons);
                    }
                    XDisable(X_LIGHTING);
                    XDisable(X_IGNORE_NORMALS);
                    XDMAAddFlush();

                    // back to the picture
                    SplitSetScreen(gSplitVar.currScreen);
                    if (XGetInteger(X_INTEGER_FRAME_NUMBER) & 1) {
                        XRenderStateSetFrameBuffer(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER0) / 32 | 10 << 16
                                | (u64) XGetInteger(X_INTEGER_PS2_FRAMEFORMAT) << 24);
                    } else {
                        XRenderStateSetFrameBuffer(XGetInteger(X_INTEGER_PS2_FRAMEPOINTER1) / 32 | 10 << 16
                                | (u64) XGetInteger(X_INTEGER_PS2_FRAMEFORMAT) << 24);
                    }

                    XEnable(X_BLEND);
                    XEnable(X_CLIPPING);
                    XBlendFunc(X_BLEND_SUBTRACTIVE);
                    XEnable(X_DEPTH_TEST);
                    XDepthOffset(XGetFloat(X_FLOAT_FOV_Z_SCALE) * 29000000.0f);
                    XSetTexture(&gVfxVar.shadowTex.header);

                    y = 1.0f;
                    f = 1.0f / (divis - 1.0f);
                    for (ii = 0; ii < (s32) divis - 1; ii++) {
                        pVfxVar->pVertexList = pVfxVar->pSTARTVertexList;
                        pVfxVar->pUVList = pVfxVar->pSTARTUVList;
                        pVfxVar->pColourList = pVfxVar->pSTARTColourList;
                        pVfxVar->pEdgeList = pVfxVar->pSTARTEdgeList;

                        x = 0.0f;
                        for (i = 0; i < (s32) divis; i++) {
                            *(sVec4 *) &pVfxVar->pVertexList[0] = ra[ii][i];
                            *(sVec4 *) &pVfxVar->pVertexList[4] = ra[ii + 1][i];
                            pVfxVar->pVertexList += 8;

                            if (i == 0 && ii == 0) {
                                *pVfxVar->pEdgeList = 1;
                            } else {
                                *pVfxVar->pEdgeList = 0;
                            }
                            pVfxVar->pEdgeList++;
                            *pVfxVar->pEdgeList = 0;
                            pVfxVar->pEdgeList++;

                            pVfxVar->pColourList[0] = pVfxVar->pColourList[1] = col;
                            pVfxVar->pColourList += 2;

                            pVfxVar->pUVList[0] = x;
                            pVfxVar->pUVList[1] = y;
                            pVfxVar->pUVList[2] = x;
                            pVfxVar->pUVList[3] = y - f;
                            pVfxVar->pUVList += 4;
                            x += f;
                        }
                        y -= f;

                        XVertexPointer(pVfxVar->pSTARTVertexList, sizeof(sVec4));
                        XColorPointer((u8 *) pVfxVar->pSTARTColourList, sizeof(u32));
                        XTexCoordPointer(pVfxVar->pSTARTUVList, sizeof(sVec2));
                        XEdgeFlagPointer((s8 *) pVfxVar->pSTARTEdgeList, sizeof(u8));
                        XDrawArrays(X_TRIANGLE_STRIP, 0, (s32) divis * 2);
                    }

                    if (XGetInteger(X_INTEGER_HIGHRES)) {
                        XRenderStateSetXYOffset((2048 - XGetInteger(X_INTEGER_WIDTH) / 2) * 16
                                | (u64) ((2048 - XGetInteger(X_INTEGER_HEIGHT) / 2) * 16) << 32);
                    } else {
                        frame = XGetInteger(X_INTEGER_FIELD) & 1;
                        XRenderStateSetXYOffset((2048 - XGetInteger(X_INTEGER_WIDTH) / 2) * 16
                                | (u64) ((2048 - XGetInteger(X_INTEGER_HEIGHT) / 2) * 16 + frame * 8) << 32);
                    }

                    XDMAAddFlush();

                    XDepthOffset(0.0f);
                    XMatrixMode(X_MODEL);
                    XDepthMask(true);
                }
            }
        }
    }

    XEnable(X_DITHER);
}

/*
================
CycleSfx

Works out the sounds of all bikes for this frame: engine, ground, collisions, sonic boom, recharging, turbo and skidding. One that was destroyed
only has its explosion
================
*/
void CycleSfx(tTime time)
{
    sCycleClass *pCycleVar = &gCycleVar;
    u32 i;

    for (i = 0; i < pCycleVar->numCycles; i++) {
        if (pCycleVar->pCycles[i]) {
            f32 acc;

            if (pCycleVar->pCycles[i]->gameFlow.bIsDead) {
                XGSfxExplodeUpdate(&pCycleVar->pCycles[i]->sfxExplode);
                continue;
            }

            if (pCycleVar->pCycles[i]->gameFlow.bIsDying) {
                XGSfxExplodeUpdate(&pCycleVar->pCycles[i]->sfxExplode);
                continue;
            }

            acc = pCycleVar->pCycles[i]->control.speed;

            pCycleVar->pCycles[i]->sfxEngine.pitch = (s32) (acc * pCycleVar->pCycles[i]->sfxEngine.accScale + 4096.0f);

            if (pCycleVar->pCycles[i]->sfxEngine.pitch > 67000) {
                pCycleVar->pCycles[i]->sfxEngine.pitch = 67000;
            }

            pCycleVar->pCycles[i]->sfxEngine.controlThrust = pCycleVar->pCycles[i]->control.thrust;

            XGSfxEnginePlay(&pCycleVar->pCycles[i]->sfxEngine);

            XGSfxMaterialUpdate(&pCycleVar->pCycles[i]->sfxMat);

            XGSfxColUpdate(&pCycleVar->pCycles[i]->sfxColBike);
            XGSfxColUpdate(&pCycleVar->pCycles[i]->sfxColWorld);

            if (pCycleVar->pCycles[i]->type != CYCLE_TYPE_AI) {
                if (pCycleVar->pCycles[i]->control.milesPerHour * gControlClass.speedoScale > 740.0f) {
                    XGSfxSonicStart(&pCycleVar->pCycles[i]->sfxSonic, time);
                } else if (pCycleVar->pCycles[i]->control.milesPerHour * gControlClass.speedoScale < 690.0f) {
                    pCycleVar->pCycles[i]->sfxSonic.ended = 0;
                    XGSfxSonicEnd(&pCycleVar->pCycles[i]->sfxSonic, time);
                }

                XGSfxSonicUpdate(&pCycleVar->pCycles[i]->sfxSonic, time);
            }

            XGSfxRecharge(pCycleVar->pCycles[i]);

            XGSfxBoost(&pCycleVar->pCycles[i]->sfxBoost);

            XGSfxSkid(i);
        }
    }
}

/*
================
CycleSfxStop

Stops all sounds of a bike
================
*/
void CycleSfxStop(sCycle *pCycle)
{
    if (pCycle->rechargeHandle != -1) {
        SfxStop(pCycle->rechargeHandle);
        pCycle->rechargeHandle = -1;
    }

    if (pCycle->skelAnimSfx1 != -1) {
        SfxStop(pCycle->skelAnimSfx1);
        pCycle->skelAnimSfx1 = -1;
    }

    if (pCycle->skelAnimSfx2 != -1) {
        SfxStop(pCycle->skelAnimSfx2);
        pCycle->skelAnimSfx2 = -1;
    }

    XGSfxEngineStop(&pCycle->sfxEngine);

    XGSfxMaterialStop(&pCycle->sfxMat);

    XGSfxColStop(&pCycle->sfxColBike);

    XGSfxColStop(&pCycle->sfxColWorld);

    XGSfxSonicTerm(&pCycle->sfxSonic);

    XGSfxSkidStop(&pCycle->sfxSkid);

    XGSfxBoostStop(&pCycle->sfxBoost);
}

/*
================
CycleDefaultControl

The task of a computer rider's bike: only notes the time, and comes back 10 milliseconds later
================
*/
void CycleDefaultControl(void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    pCycle->lastUpdated = time;
    pCycle->task.time = time + 10;

    TaskCachedInsert(&pCycle->task);
}

/*
================
CycleWeaponsPodSelect

Opens the pod that belongs to a bike's current weapon and closes the others. Returns false when it has no weapon
================
*/
bool CycleWeaponsPodSelect(sCycle *pCycle, tTime time)
{
    if (!pCycle->pCurWeapon) {
        return false;
    }

    switch (pCycle->pCurWeapon->type) {
    case WEAPON_VULCAN:
    case WEAPON_REARBLASTERS:
    case WEAPON_DISRUPTOR:
    case WEAPON_EMP:
    case WEAPON_RAILGUN:
        pCycle->weaponShootable = 1;
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;

    case WEAPON_ROCKETS:
    case WEAPON_HEATSEEKER:
        pCycle->weaponShootable = 1;
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_OPEN, time);
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;

    case WEAPON_MICROMINES:
        pCycle->weaponShootable = 0;
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_OPEN, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;

    case WEAPON_FLASHMORTAR:
        pCycle->weaponShootable = 0;
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_OPEN_3, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;

    case WEAPON_REARTURRET:
        pCycle->weaponShootable = 0;
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_OPEN_2, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;

    case WEAPON_LEECH:
        pCycle->weaponShootable = 0;
        CycleWeaponsFPodSetState(pCycle, SKELANIM_STATE_OPEN, time);
        CycleWeaponsRPodSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        CycleWeaponsLRPodsSetState(pCycle, SKELANIM_STATE_CLOSED, time);
        break;
    }

    return true;
}

/*
================
CycleAirBrakeLSetState

Opens or closes the left air brake: at once, or when the movement that is going on has ended
================
*/
void CycleAirBrakeLSetState(sCycle *pCycle, eSkelAnimState targetState, tTime time)
{
    sSkelAnimChannel *pChannel;

    pChannel = &pCycle->skelAnim.pChannels[3];
    pCycle->airBrakeL.nextState = targetState;

    if (!pChannel->pQueue[0]) {
        CycleAirBrakeLCallback(pChannel, pCycle, time);
    }

    SkelAnimChannelSetCallback(pChannel, CycleAirBrakeLCallback, pCycle);
}

/*
================
CycleAirBrakeLCallback

Starts the movement of the left air brake to the state that was asked for last, with its sound. Called at the end of each of its movements
================
*/
bool CycleAirBrakeLCallback(sSkelAnimChannel *pChannel, void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    switch (pCycle->airBrakeL.state) {
    case SKELANIM_STATE_OPEN:
        switch (pCycle->airBrakeL.nextState) {
        case SKELANIM_STATE_CLOSED:
            if (pCycle->skelAnimSfx1 != -1) {
                SfxStop(pCycle->skelAnimSfx1);
                pCycle->skelAnimSfx1 = -1;
            }

            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_AIRBRAKE_LEFT_CLOSE], 0xFFFF, time);

            XGSfxAirbrakeSet(&pCycle->sfxEngine, 4);
            break;
        }
        break;

    case SKELANIM_STATE_CLOSED:
        switch (pCycle->airBrakeL.nextState) {
        case SKELANIM_STATE_OPEN:
            pCycle->skelAnimSfx1 = -2;

            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_AIRBRAKE_LEFT_OPEN], 0xFFFF, time);

            XGSfxAirbrakeSet(&pCycle->sfxEngine, 1);
            break;

        case SKELANIM_STATE_CLOSED:
            break;
        }
        break;
    }

    pCycle->airBrakeL.state = pCycle->airBrakeL.nextState;

    return false;
}

/*
================
CycleAirBrakeRSetState

Opens or closes the right air brake, like the left one
================
*/
void CycleAirBrakeRSetState(sCycle *pCycle, eSkelAnimState targetState, tTime time)
{
    sSkelAnimChannel *pChannel;

    pChannel = &pCycle->skelAnim.pChannels[4];
    pCycle->airBrakeR.nextState = targetState;

    if (!pChannel->pQueue[0]) {
        CycleAirBrakeRCallback(pChannel, pCycle, time);
    }

    SkelAnimChannelSetCallback(pChannel, CycleAirBrakeRCallback, pCycle);
}

/*
================
CycleAirBrakeRCallback

The same for the right air brake
================
*/
bool CycleAirBrakeRCallback(sSkelAnimChannel *pChannel, void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    switch (pCycle->airBrakeR.state) {
    case SKELANIM_STATE_OPEN:
        switch (pCycle->airBrakeR.nextState) {
        case SKELANIM_STATE_CLOSED:
            if (pCycle->skelAnimSfx2 != -1) {
                SfxStop(pCycle->skelAnimSfx2);
                pCycle->skelAnimSfx2 = -1;
            }

            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_AIRBRAKE_RIGHT_CLOSE], 0xFFFF, time);

            XGSfxAirbrakeSet(&pCycle->sfxEngine, 8);
            break;
        }
        break;

    case SKELANIM_STATE_CLOSED:
        switch (pCycle->airBrakeR.nextState) {
        case SKELANIM_STATE_OPEN:
            pCycle->skelAnimSfx2 = -3;

            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_AIRBRAKE_RIGHT_OPEN], 0xFFFF, time);

            XGSfxAirbrakeSet(&pCycle->sfxEngine, 2);
            break;

        case SKELANIM_STATE_CLOSED:
            break;
        }
        break;
    }

    pCycle->airBrakeR.state = pCycle->airBrakeR.nextState;

    return false;
}

/*
================
CycleWeaponsLRPodsSetState

Opens or closes the weapon pods at the sides, like the air brakes
================
*/
void CycleWeaponsLRPodsSetState(sCycle *pCycle, eSkelAnimState targetState, tTime time)
{
    sSkelAnimChannel *pChannel;

    pChannel = &pCycle->skelAnim.pChannels[0];
    pCycle->weaponsLRPods.nextState = targetState;

    if (!pChannel->pQueue[0]) {
        CycleWeaponsLRPodsCallback(pChannel, pCycle, time);
    }

    SkelAnimChannelSetCallback(pChannel, CycleWeaponsLRPodsCallback, pCycle);
}

/*
================
CycleWeaponsLRPodsCallback

Starts the movement of the pods at the sides. The weapon can be fired when they were to be open and are
================
*/
bool CycleWeaponsLRPodsCallback(sSkelAnimChannel *pChannel, void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    switch (pCycle->weaponsLRPods.state) {
    case SKELANIM_STATE_OPEN:
        switch (pCycle->weaponsLRPods.nextState) {
        case SKELANIM_STATE_OPEN:
            pCycle->weaponShootable = 1;
            break;

        case SKELANIM_STATE_CLOSED:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MAIN_CLOSE], 0xFFFF, time);
            break;
        }
        break;

    case SKELANIM_STATE_CLOSED:
        switch (pCycle->weaponsLRPods.nextState) {
        case SKELANIM_STATE_OPEN:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MAIN_OPEN], 0xFFFF, time);
            break;

        case SKELANIM_STATE_CLOSED:
            break;
        }
        break;
    }

    pCycle->weaponsLRPods.state = pCycle->weaponsLRPods.nextState;

    return false;
}

/*
================
CycleWeaponsRPodSetState

Opens or closes the weapon pod at the rear. It can be open for the mines, for the turret (state 2) and for the flash mortar (state 3)
================
*/
void CycleWeaponsRPodSetState(sCycle *pCycle, eSkelAnimState targetState, tTime time)
{
    sSkelAnimChannel *pChannel;

    pChannel = &pCycle->skelAnim.pChannels[1];
    pCycle->weaponsRPod.nextState = targetState;

    if (!pChannel->pQueue[0]) {
        CycleWeaponsRPodCallback(pChannel, pCycle, time);
    }

    SkelAnimChannelSetCallback(pChannel, CycleWeaponsRPodCallback, pCycle);
}

/*
================
CycleWeaponsRPodCallback

Starts the movement of the pod at the rear. From one weapon to another it closes first. The mine isn't drawn while the turret is out
================
*/
bool CycleWeaponsRPodCallback(sSkelAnimChannel *pChannel, void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    switch (pCycle->weaponsRPod.state) {
    case SKELANIM_STATE_OPEN:
        switch (pCycle->weaponsRPod.nextState) {
        case SKELANIM_STATE_OPEN:
            pCycle->weaponShootable = 1;
            break;

        case SKELANIM_STATE_OPEN_2:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MINE_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_OPEN_3:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MINE_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_CLOSED:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MINE_CLOSE], 0xFFFF, time);
            break;
        }
        break;

    case SKELANIM_STATE_OPEN_2:
        switch (pCycle->weaponsRPod.nextState) {
        case SKELANIM_STATE_OPEN:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_TURRET_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_OPEN_2:
            pCycle->weaponShootable = 1;
            SkeletonNodeLock(pCycle->pCurWeapon->pNode1, &pCycle->pCurWeapon->mat);
            break;

        case SKELANIM_STATE_OPEN_3:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_TURRET_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_CLOSED:
            {
                sSkeletonNode *pNode;

                pNode = SkeletonFindNodeByTag(pCycle->pSkeleton, 44);

                if (pNode->flags & SKELETON_FLAGS_MANUAL_UPDATE) {
                    SkeletonNodeUnlock(pNode);
                }
            }

            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_TURRET_CLOSE], 0xFFFF, time);
            break;
        }
        break;

    case SKELANIM_STATE_OPEN_3:
        switch (pCycle->weaponsRPod.nextState) {
        case SKELANIM_STATE_OPEN:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_FLASH_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_OPEN_2:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_FLASH_CLOSE], 0xFFFF, time);
            pCycle->weaponsRPod.state = SKELANIM_STATE_CLOSED;
            pCycle->weaponShootable = 0;
            return false;

        case SKELANIM_STATE_OPEN_3:
            pCycle->weaponShootable = 1;
            break;

        case SKELANIM_STATE_CLOSED:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_FLASH_CLOSE], 0xFFFF, time);
            break;
        }
        break;

    case SKELANIM_STATE_CLOSED:
        switch (pCycle->weaponsRPod.nextState) {
        case SKELANIM_STATE_OPEN:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_MINE_OPEN], 0xFFFF, time);
            break;

        case SKELANIM_STATE_OPEN_2:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_TURRET_OPEN], 0xFFFF, time);
            pCycle->pMineNode->flags |= SKELETON_FLAGS_NO_RENDER;
            break;

        case SKELANIM_STATE_OPEN_3:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_FLASH_OPEN], 0xFFFF, time);
            pCycle->pMineNode->flags &= ~SKELETON_FLAGS_NO_RENDER;
            break;

        case SKELANIM_STATE_CLOSED:
            pCycle->pMineNode->flags &= ~SKELETON_FLAGS_NO_RENDER;
            break;
        }
        break;
    }

    pCycle->weaponsRPod.state = pCycle->weaponsRPod.nextState;

    return false;
}

/*
================
CycleWeaponsFPodSetState

Opens or closes the weapon pod at the front
================
*/
void CycleWeaponsFPodSetState(sCycle *pCycle, eSkelAnimState targetState, tTime time)
{
    sSkelAnimChannel *pChannel;

    pChannel = &pCycle->skelAnim.pChannels[2];
    pCycle->weaponsFPod.nextState = targetState;

    if (!pChannel->pQueue[0]) {
        CycleWeaponsFPodCallback(pChannel, pCycle, time);
    }

    SkelAnimChannelSetCallback(pChannel, CycleWeaponsFPodCallback, pCycle);
}

/*
================
CycleWeaponsFPodCallback

Starts the movement of the pod at the front. The weapon can be fired when it was to be open and is
================
*/
bool CycleWeaponsFPodCallback(sSkelAnimChannel *pChannel, void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name

    switch (pCycle->weaponsFPod.state) {
    case SKELANIM_STATE_OPEN:
        switch (pCycle->weaponsFPod.nextState) {
        case SKELANIM_STATE_OPEN:
            pCycle->weaponShootable = 1;
            break;

        case SKELANIM_STATE_CLOSED:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_LEECH_CLOSE], 0xFFFF, time);
            break;
        }
        break;

    case SKELANIM_STATE_CLOSED:
        switch (pCycle->weaponsFPod.nextState) {
        case SKELANIM_STATE_OPEN:
            SkelAnimPlay(pChannel, pCycle->pCycleRes->pAnimDef[CYCLE_ANIM_WEAPONS_LEECH_OPEN], 0xFFFF, time);
            break;

        case SKELANIM_STATE_CLOSED:
            break;
        }
        break;
    }

    pCycle->weaponsFPod.state = pCycle->weaponsFPod.nextState;

    return false;
}

/*
================
CycleHeadSetTracking

Has a rider look at another bike
================
*/
void CycleHeadSetTracking(sCycle *pCycle, sCycle *pTarget)
{
    pCycle->headMode = CYCLE_HEAD_TRACKING;
    pCycle->pHeadTarget = pTarget;
}

/*
================
CycleHeadUpdate

Turns the rider's head a step further towards where they steer or, when they have one, towards the bike that they watch
================
*/
static void CycleHeadUpdate(sCycle *pCycle)
{
    f32 delta;
    f32 speed;
    f32 limit;
    f32 heading;
    f32 targetHeading;

    heading = pCycle->headAngle;

    if (pCycle->headMode == CYCLE_HEAD_STEERING) {
        targetHeading = pCycle->control.steering * 25.0f;
    } else {
        f32 angle;    // our name

        angle = AIGetObj2ObjAngleY(&pCycle->mat, &pCycle->pos, &pCycle->pHeadTarget->pos);
        targetHeading = angle * 3.6f;
        targetHeading = MINF(targetHeading, 1.0f);
        targetHeading = MAXF(targetHeading, -1.0f);
        targetHeading *= 50.0f;
    }

    delta = targetHeading - heading;
    speed = pCycle->headSpeed + delta * 0.02f;
    limit = delta * 0.5f;

    if (speed >= 0.0f) {
        if (speed > limit) {
            speed = limit;
        }
        if (speed < 0.0f) {
            speed = 0.0f;
        }
    } else {
        if (speed < limit) {
            speed = limit;
        }
        if (speed > 0.0f) {
            speed = 0.0f;
        }
    }

    heading += speed;

    if (heading > 50.0f) {
        heading = 50.0f;
    }
    if (heading < -50.0f) {
        heading = -50.0f;
    }

    Mat33_SetRotY(&pCycle->neckMat, heading * (65536.0f / 360.0f));
    pCycle->headAngle = heading;
    pCycle->headSpeed = speed;
}

/*
================
CycleItemsInit

Does nothing in this version
================
*/
void CycleItemsInit(sCycle *pCycle)
{
}

/*
================
CycleShieldReduce

Takes damage from a bike's shield, and destroys the bike when that is more than it had
================
*/
void CycleShieldReduce(sCycle *pCycle, f32 damage)
{
    pCycle->shield -= damage;

    if (pCycle->gameFlow.bIsDying || pCycle->gameFlow.bIsDead) {
        return;
    }

    if (pCycle->shield < 0.0f) {
        pCycle->shield = 0.0f;
        CycleKill(pCycle);
    }
}

/*
================
CycleRechargeControl

Ends the effects of recharging for a bike that has left the strip for it. While it is on one, rechargeShield or rechargeAmmo is set again in each
frame
================
*/
void CycleRechargeControl(sCycle *pCycle, tTime time)
{
    if (pCycle->rechargeShield == 1) {
        pCycle->rechargeShield = 0;
    } else {
        pCycle->EnteredShieldRecharge = 0;

        if (pCycle->VfxShieldCharge) {
            VfxKill(pCycle->VfxShieldCharge);
            pCycle->VfxShieldCharge = NULL;
        }
    }

    if (pCycle->rechargeAmmo == 1) {
        pCycle->rechargeAmmo = 0;
    } else {
        pCycle->EnteredAmmoRecharge = 0;

        if (pCycle->VfxAmmoCharge) {
            VfxKill(pCycle->VfxAmmoCharge);
            pCycle->VfxAmmoCharge = NULL;
        }
    }
}

/*
================
BikeBikeCollideInterest

Whether two bikes may be tested against each other: always
================
*/
bool BikeBikeCollideInterest(sOC *pObjA, sOC *pObjB)
{
    return true;
}

/*
================
BikeBikeCollisionIsSoft

Whether one of the two bikes takes part in soft collisions only
================
*/
bool BikeBikeCollisionIsSoft(sOC *pA, sOC *pB)
{
    sCycle *pCycleA = (sCycle *) pA->pData;
    sCycle *pCycleB = (sCycle *) pB->pData;
    sControl *pControlB = &pCycleB->control;

    return pCycleA->control.enableSoftCollision || pControlB->enableSoftCollision;
}

/*
================
BikeBikeCollisionHandler

Two bikes have hit each other. The first time, one behind the other swap speeds and two side by side swap directions; when they still touch in the
next frames, they are pushed apart. Shows the sparks on their shields, shakes the players' pads and plays the sound
================
*/
bool BikeBikeCollisionHandler(sObjObjColRep *pRep)
{
    sCycle *pCycleA = (sCycle *) pRep->pObjA->pData;
    sCycle *pCycleB = (sCycle *) pRep->pObjB->pData;
    sControl *pControlA = &pCycleA->control;
    sControl *pControlB = &pCycleB->control;
    sVec3 vA;
    sVec3 relVel;
    f32 impactSpeed;
    s32 vibration;
    sVfx_Object *pVfx;    // our name

    if (!pControlA->bikeCollisionLastFrame && !pControlB->bikeCollisionLastFrame) {
        f32 xoffset;
        f32 zoffset;    // our name

        Vec3_Sub(&vA, &pCycleB->control.position, &pCycleA->control.position);
        zoffset = Vec3_Dot(&vA, (sVec3 *) &pCycleA->control.matrix.Zx);
        xoffset = Vec3_Dot(&vA, (sVec3 *) &pCycleA->control.matrix.Xx);

        if (fabsf(xoffset) < fabsf(zoffset)) {
            // one behind the other: A becomes the one behind
            if (zoffset < 0.0f) {
                sCycle *pTempCycle;
                sControl *pTempControl;

                pVfx = VfxAddNew(0x1201, pCycleB, 0, NULL, NULL, NULL, "Shield scrape front");
                CycleAjustShieldColour(pVfx, pCycleB);
                pVfx = VfxAddNew(0x1201, pCycleA, 0, NULL, NULL, NULL, "Shield scrape back");
                CycleAjustShieldColour(pVfx, pCycleA);

                pTempCycle = pCycleA;
                pCycleA = pCycleB;
                pCycleB = pTempCycle;
                pTempControl = pControlA;
                pControlA = pControlB;
                pControlB = pTempControl;

                Vec3_Neg(&vA);
            } else {
                pVfx = VfxAddNew(0x1201, pCycleA, 0, NULL, NULL, NULL, "Shield scrape front");
                CycleAjustShieldColour(pVfx, pCycleA);
                pVfx = VfxAddNew(0x1201, pCycleB, 0, NULL, NULL, NULL, "Shield scrape back");
                CycleAjustShieldColour(pVfx, pCycleB);
            }

            pControlB->speed = pControlA->speed;
            pControlA->speed *= 0.9f;
        } else {
            sMat33 matrix;

            if (xoffset < 0.0f) {
                pVfx = VfxAddNew(0x1201, pCycleA, 0, NULL, NULL, NULL, "Shield scrape left");
                CycleAjustShieldColour(pVfx, pCycleA);
                pVfx = VfxAddNew(0x1201, pCycleB, 0, NULL, NULL, NULL, "Shield scrape right");
                CycleAjustShieldColour(pVfx, pCycleB);
            } else {
                pVfx = VfxAddNew(0x1201, pCycleB, 0, NULL, NULL, NULL, "Shield scrape left");
                CycleAjustShieldColour(pVfx, pCycleB);
                pVfx = VfxAddNew(0x1201, pCycleA, 0, NULL, NULL, NULL, "Shield scrape right");
                CycleAjustShieldColour(pVfx, pCycleA);
            }

            matrix = pControlA->matrix;
            pControlA->matrix = pControlB->matrix;
            pControlB->matrix = matrix;

            pControlA->speed *= 0.98f;
            pControlB->speed *= 0.98f;
        }
    } else {
        Vec3_ScaleCopy(&vA, &pControlA->direction, pControlA->speed);
        Vec3_ScaleCopy(&relVel, &pControlB->direction, pControlB->speed);
        Vec3_SubEq(&relVel, &vA);

        Vec3_Sub(&vA, &pControlB->position, &pControlA->position);
        Vec3_Normalise(&vA);
        impactSpeed = Vec3_Dot(&vA, &relVel);

        if (impactSpeed < 0.0f) {
            impactSpeed = 0.001f;
        } else {
            impactSpeed += 0.01f;
        }

        impactSpeed += 0.1f;
        pControlA->enableSoftCollision = true;
        pControlB->enableSoftCollision = true;

        Vec3_Scale(&vA, impactSpeed);

        if (pCycleA->type == CYCLE_TYPE_AI) {
            ControlSubDirectForce(pControlA, &vA);
        }
        if (pCycleB->type == CYCLE_TYPE_AI) {
            ControlAddDirectForce(pControlB, &vA);
        }

        if (pCycleA->type != CYCLE_TYPE_AI) {
            vibration = MAX((s32) (impactSpeed * 8.0f), 40);
            CycleApplyVibration(pCycleA, vibration, 0);
        }
        if (pCycleB->type != CYCLE_TYPE_AI) {
            vibration = MAX((s32) (impactSpeed * 8.0f), 40);
            CycleApplyVibration(pCycleB, vibration, 0);
        }
    }

    if (pControlA->speed > 0.5f) {
        pControlA->postCollisionDamper = 0.0f;
        pControlA->postCollisionSide = 0;
    }
    if (pControlB->speed > 0.5f) {
        pControlB->postCollisionDamper = 0.0f;
        pControlB->postCollisionSide = 0;
    }

    XGSfxColGet(&pCycleA->sfxColBike, &pRep->poi, 255, pCycleB);

    pControlA->bikeCollisionLastFrame = 2;
    pControlB->bikeCollisionLastFrame = 2;
    pControlA->pOtherControl = pControlB;
    pControlB->pOtherControl = pControlA;

    return true;
}

/*
================
CycleIsDyingOrDead

Whether a bike was destroyed, or is about to be
================
*/
bool CycleIsDyingOrDead(sCycle *pCycle)
{
    return pCycle->gameFlow.bIsDying || pCycle->gameFlow.bIsDead;
}

/*
================
CycleKill

Destroys a bike, unless nothing can: starts its explosion and ends its physics, its weapons, its sounds and its tasks
================
*/
void CycleKill(sCycle *pCycle)
{
    s32 channel = 0;

    if (!pCycle->gameFlow.bInvincible) {
        if (pCycle->gameFlow.bIsDead) {
            return;
        }

        pCycle->gameFlow.bIsDying = true;

        ControlDisengage(&pCycle->control);

        OC_DeleteObject(&pCycle->oCol);

        AICycleKill(pCycle->cycleNum);

        XGSfxExplodeNow(&pCycle->sfxExplode);

        VfxKillCycle(pCycle);

        pCycle->control.speed = 0.0f;

        PlayerWepFreeAll(pCycle->cycleNum);

        CycleSfxStop(pCycle);

        for (channel = 0; channel < 6; channel++) {
            TaskDelete(&pCycle->channel[channel].task);
        }

        TaskDelete(&pCycle->task);
    }
}

/*
================
BikeWorldCollisionHandler

A bike has hit a polygon of the track. Floors turn it upwards, walls turn it along the wall and cost it shield, and speed the more the straighter it
has hit them, and some polygons destroy it
================
*/
bool BikeWorldCollisionHandler(sObjWorldColRep *pRep)
{
    sCycle *pCycle;
    sControl *pControl;
    sP2Poly *pPoly;
    sControlClass *pClass = &gControlClass;
    sVec3 forward;
    sVec3 right;
    sVec3 upward;
    f32 dotp;
    f32 obliqueness;
    f32 shieldLoss;

    if (!OC_WorldReportIsValid(pRep)) {
        return false;
    }

    pCycle = (sCycle *) pRep->pObj->pData;
    pControl = &pCycle->control;
    pPoly = pRep->pPoly;

    // the bike is stuck: push it away from the polygon, harder each time
    if (pControl->collidedLastFrame == 9) {
        pControl->repeatCollisions++;
        Vec3_ScaleCopy(&right, &pPoly->n, pControl->repeatCollisions * 0.02f);
        ControlAddDampedForce(pControl, &right);
    } else {
        pControl->repeatCollisions = 0;
    }

    pControl->collidedLastFrame = 10;

    switch (pPoly->mat) {
    case 4: // destroys every bike
        pCycle->gameFlow.bInvincible = false;
        CycleKill(pCycle);

        return true;

    case 0: // ground
    case 1:
        Vec3_Cross(&forward, &pPoly->n, (sVec3 *) &pControl->matrix.Xx);
        dotp = Vec3_Dot(&forward, (sVec3 *) &pControl->matrix.Zx);

        if (dotp < 0.0f) {
            forward.x = -forward.x;
            forward.y = -forward.y;
            forward.z = -forward.z;
        }

        Vec3_Cross(&upward, (sVec3 *) &pControl->matrix.Xx, &forward);
        Vec3_Norm(&upward);
        Vec3_Norm(&forward);

        *(sVec3 *) &pControl->matrix.Yx = upward;
        *(sVec3 *) &pControl->matrix.Zx = forward;

        ControlInitiateState(pControl, pControl->pCurrState);

        pControl->direction = forward;
        pControl->speed *= 0.8f;
        break;

    case 2: // walls
    case 3:
        pCycle->NumWallCollisions++;

        obliqueness = Vec3_Dot((sVec3 *) &pControl->matrix.Xx, &pPoly->n);

        if (obliqueness >= 0.0f) {
            pCycle->barrier = 1;
        } else {
            pCycle->barrier = 2;
        }

        Vec3_Cross(&forward, (sVec3 *) &pControl->matrix.Yx, &pPoly->n);
        Vec3_Normalise(&forward);
        dotp = Vec3_Dot(&forward, (sVec3 *) &pControl->matrix.Zx);

        if (dotp < 0.0f) {
            forward.x = -forward.x;
            forward.y = -forward.y;
            forward.z = -forward.z;
            dotp = -dotp;
        }

        Vec3_ScaleAdd(&forward, &pPoly->n, 0.01f);
        Vec3_Cross(&right, &forward, (sVec3 *) &pControl->matrix.Yx);
        Vec3_Norm(&right);
        Vec3_Norm(&forward);

        *(sVec3 *) &pControl->matrix.Xx = right;
        *(sVec3 *) &pControl->matrix.Zx = forward;

        ControlInitiateState(pControl, pControl->pCurrState);

        Vec3_ScaleAdd(&forward, &pPoly->n, 0.03f);
        pControl->direction = forward;

        // BUG: dotp is 1 for a bike that drives along the wall and 0 for one that hits it straight on, so it is the first one that loses most
        shieldLoss = fabsf(dotp) * (pClass->shieldLossWorstCase - pClass->shieldLossBestCase);
        shieldLoss += pClass->shieldLossBestCase;
        shieldLoss *= pControl->speed;
        CycleShieldReduce(pCycle, shieldLoss);

        if (pCycle->barrier == 1) {
            sVfx_Object *pVfx;    // our name

            if (shieldLoss > 14.0f) {
                VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Sparks left");
            }
            pVfx = VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield scrape left");
            CycleAjustShieldColour(pVfx, pCycle);
        } else {
            sVfx_Object *pVfx;    // our name

            if (shieldLoss > 14.0f) {
                VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Sparks right");
            }
            pVfx = VfxAddNew(0x1201, pCycle, 0, NULL, NULL, NULL, "Shield scrape right");
            CycleAjustShieldColour(pVfx, pCycle);
        }

        if (pCycle->type != CYCLE_TYPE_AI) {
            s32 vibration;    // our name

            shieldLoss = MINF(shieldLoss, 40.0f);
            vibration = shieldLoss;
            PlayerSetVibrate(vibration, 0, pCycle->type != CYCLE_TYPE_PLAYER1);
        }

        dotp = fabsf(dotp) * (pClass->collisionBestCase - pClass->collisionWorstCase);
        dotp += pClass->collisionWorstCase;
        pControl->speed *= dotp;

        if (pControl->speed > 0.5f) {
            pControl->postCollisionDamper = 0.0f;
            pControl->postCollisionSide = pCycle->barrier;
        }

        XGSfxColGet(&pCycle->sfxColWorld, &pRep->poi, pPoly->mat, NULL);
        break;
    }

    return true;
}

/*
================
CycleAjustShieldColour

Gives an effect on a shield its colours, from green for a full one to red for an empty one, in five steps down to black
================
*/
void CycleAjustShieldColour(sVfx_Object *pVfx, sCycle *pCycle)
{
    s32 r;
    s32 g;

    if (!pVfx || !pCycle) {
        return;
    }

    if (pCycle->shield == 0.0f) {
        g = 0;
    } else {
        g = (s32) (pCycle->shield * 255.0f / pCycle->shieldMax);
    }

    if (g < 0) {
        g = 0;
    } else if (g > 255) {
        g = 255;
    }
    r = 255 - g;
    *(u32 *) pVfx->rgbRamps[4] = r + (g << 8);
    r = (r * 3) / 5;
    g = (g * 3) / 5;
    *(u32 *) pVfx->rgbRamps[3] = r + (g << 8);
    r = (r * 3) / 5;
    g = (g * 3) / 5;
    *(u32 *) pVfx->rgbRamps[2] = r + (g << 8);
    r = (r * 3) / 5;
    g = (g * 3) / 5;
    *(u32 *) pVfx->rgbRamps[1] = r + (g << 8);
    *(u32 *) pVfx->rgbRamps[0] = 0;
}
