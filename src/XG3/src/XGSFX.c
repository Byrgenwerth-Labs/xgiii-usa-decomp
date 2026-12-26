// XGSFX.c -- the sounds of the game: 3D sounds, engines, collisions, materials, sonic boom, boosts, triggers and what scripts play

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

s32 gDopAvgIndex = 0;
f32 gSCAL = 0.3f;
f32 gSCALz = 2.35f;
s32 yOff = 0;
int gNoEngines = 0;
sXGSfxClass gXGSfxVar;
s32 gDopAvg[4];

/*
================
XGSfxInit

Sets up the sounds of the game: the reverb, the two fades, the bank XG3.SND with the sounds that are always loaded (the game stops here if it can't
be loaded), the audio mode and volume of the options, and the tasks
================
*/
void XGSfxInit(void)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;

    pXGSfxVars->rvbLevel = 0;
    pXGSfxVars->rvbAttr.mode = 1;
    pXGSfxVars->rvbAttr.depth_L = 0;
    pXGSfxVars->rvbAttr.depth_R = 0;
    pXGSfxVars->rvbAttr.delay = 0;
    pXGSfxVars->rvbAttr.feedback = 0;
    pXGSfxVars->rvbTaskValid = 0;
    TaskSet(&pXGSfxVars->rvbTask, XGSfxReverbTask, NULL, gGameVar.gameTimer.time);

    pXGSfxVars->fadeTarget = 1024;
    pXGSfxVars->oldFadeTarget = 1024;
    pXGSfxVars->oldFadeMasterVol = 1024;
    pXGSfxVars->oldFadeStep = 0;

    pXGSfxVars->sonicFadeTarget = 1024;
    pXGSfxVars->sonicOldFadeTarget = 1024;
    pXGSfxVars->sonicFadeMasterVol = 1024;
    pXGSfxVars->sonicOldFadeMasterVol = 1024;
    pXGSfxVars->sonicFadeTime = 0;
    pXGSfxVars->sonicFadeMode = 0;
    pXGSfxVars->sonicFadeStep = 0;

    pXGSfxVars->userVol = gGameDataVar.audio.volumeSFX;

    pXGSfxVars->endOfGenericAddr = 0;
    pXGSfxVars->firstAfterGenericIndex = 0;

    pXGSfxVars->pSfxRes = NULL;
    FMPrepare(0x100000);
    if (!ResLoad("XG3.SND", &pXGSfxVars->pSfxRes)) {
        while (1) {
        }
    }
    FMUnPrepare();

    if (gGameDataVar.audio.musicChannels == 2) {
        SfxSetMode(1);
    } else {
        SfxSetMode(2);
    }

    SfxSetVolume(gGameDataVar.audio.volumeSFX);
    XGMusicSetVolMix(gGameDataVar.audio.volumeSFX, 0);

    TaskRTSet(&pXGSfxVars->fadeTask, XGSfxFadeTask, NULL, gGameVar.gameTimer.time);
    TaskSet(&pXGSfxVars->sonicFadeTask, XGSfxSonicFadeTask, NULL, gGameVar.gameTimer.time);
}

/*
================
XGSfxTerm

Frees the bank with the sounds that are always loaded
================
*/
void XGSfxTerm(void)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;

    if (pXGSfxVars->pSfxRes) {
        MemBlockFree(&pXGSfxVars->pSfxRes);
    }
}

/*
================
XGSfxLvlTerm

Stops all sounds of the level and removes the tasks of the fades and the reverb
================
*/
void XGSfxLvlTerm(void)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;

    XGSfxSonicTermAll();
    XGSfxEngineStopAll();
    XGSfxRechargeStopAll();
    XGSfxColStopAll();
    XGSfxMaterialStopAll();
    XGSfxBoostTermAll();
    XGSfxSkidTermAll();
    XGSfxExplodeTermAll();

    SfxMuteCores(0);

    SfxDoSfx();
    XGSfxStopAll(0);
    SfxDoSfx();

    SfxMuteCores(1);

    TaskDelete(&pXGSfxVars->sonicFadeTask);
    TaskRTDelete(&pXGSfxVars->fadeTask);
    TaskDelete(&pXGSfxVars->rvbTask);
}

/*
================
XGSfxLvlInit

Prepares the sounds for a new level. With clearVags the sound memory behind the bank that is always loaded is given free
================
*/
void XGSfxLvlInit(s32 clearVags)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    s32 ct;

    if (clearVags) {
        pXGSfxVars->ambientCt = 0;
        gSfxVar.SPUCurrentAddr = pXGSfxVars->endOfGenericAddr;

        for (ct = pXGSfxVars->firstAfterGenericIndex; ct < 140; ct++) {
            gSfxVar.effectList[ct].dwAddr = 0;
            gSfxVar.effectList[ct].dwSize = 0;
            gSfxVar.effectList[ct].dwImgAddr = 0;
            gSfxVar.effectList[ct].dwImgSize = 0;
            gSfxVar.effectList[ct].dwLoop = 0;
            gSfxVar.effectList[ct].dwLoopAddr = 0;
            gSfxVar.effectList[ct].dwMulti = 0;
        }
    }

    XGSfxFadeInit();

    pXGSfxVars->sonic = 0;
    pXGSfxVars->triggerPrep = 0;

    pXGSfxVars->shieldHandle[0] = 0;
    pXGSfxVars->shieldHandle[1] = 0;
    pXGSfxVars->ammoHandle[0] = 0;
    pXGSfxVars->ammoHandle[1] = 0;
    pXGSfxVars->ammoExhaustedTime[0] = 0;
    pXGSfxVars->ammoExhaustedTime[1] = 0;
    pXGSfxVars->finalLapHandle[0] = 0;
    pXGSfxVars->finalLapHandle[1] = 0;
    pXGSfxVars->ionHandle[0] = 0;
    pXGSfxVars->ionHandle[1] = 0;

    pXGSfxVars->shieldCallbackPlayId[0] = -1;
    pXGSfxVars->shieldCallbackPlayId[1] = -1;
    pXGSfxVars->ammoCallbackPlayId[0] = -1;
    pXGSfxVars->ammoCallbackPlayId[1] = -1;

    pXGSfxVars->triggerStop = 1;

    for (ct = 0; ct < 2; ct++) {
        pXGSfxVars->crowd1[ct] = -1;
        pXGSfxVars->crowd2[ct] = -1;
    }
}

/*
================
XGSfxLvlReverb

Sets the reverb that belongs to a track (1 to 11). With initVol it begins silent
================
*/
void XGSfxLvlReverb(s32 level, s32 initVol)
{
    sceSdEffectAttr attr;

    if (initVol) {
        gXGSfxVar.rvbLevel = 0;
        gXGSfxVar.rvbCurLev = 0;
    }

    switch (level) {
    case 1:
        attr.mode = 3;
        attr.depth_L = 22500;
        attr.depth_R = 22500;
        attr.delay = 0;
        attr.feedback = 0;
        SfxSetReverbAttr(&attr, 0);
        break;

    case 2:
    case 8:
        attr.mode = 6;
        attr.depth_L = 12000;
        attr.depth_R = 12000;
        attr.delay = 53;
        attr.feedback = 66;
        if (level == 2 || level == 8) {
            gXGSfxVar.rvbLevel = 40;
            gXGSfxVar.rvbCurLev = 40;
            SfxSetReverbAttr(&attr, 40);
        } else {
            SfxSetReverbAttr(&attr, 0);
        }
        break;

    case 4:
    case 7:
        attr.mode = 0;
        attr.depth_L = 0;
        attr.depth_R = 0;
        attr.delay = 4;
        attr.feedback = 0;
        SfxSetReverbAttr(&attr, 0);
        break;

    case 3:
    case 5:
        attr.mode = 2;
        attr.depth_L = 21200;
        attr.depth_R = 21200;
        attr.delay = 4;
        attr.feedback = 0;
        SfxSetReverbAttr(&attr, 0);
        break;

    case 6:
    case 10:
        attr.mode = 3;
        attr.depth_L = 21760;
        attr.depth_R = 21760;
        attr.delay = 31;
        attr.feedback = 0;
        SfxSetReverbAttr(&attr, 0);
        break;

    case 9:
        attr.mode = 5;
        attr.depth_L = 24000;
        attr.depth_R = 24000;
        attr.delay = 0;
        attr.feedback = 0;
        gXGSfxVar.rvbLevel = 100;
        gXGSfxVar.rvbCurLev = 100;
        SfxSetReverbAttr(&attr, 100);
        break;

    case 11:
        attr.mode = 2;
        attr.delay = 50;
        attr.feedback = 25;
        attr.depth_L = 30000;
        attr.depth_R = 30000;
        gSfxVar.reverbCall = 0;
        gXGSfxVar.rvbLevel = 20;
        gXGSfxVar.rvbCurLev = 20;
        SfxSetReverbAttr(&attr, 20);
        break;
    }
}

/*
================
XGSfxLvlReverbRepeat

Does nothing in this version
================
*/
void XGSfxLvlReverbRepeat(void)
{
}

/*
================
VAGConstructDaemon

Takes over a sample that has been loaded: sends it to the memory of the SPU2 and returns its number, shifted left by 2. The two samples of the crowd
are recognised by their size
================
*/
void *VAGConstructDaemon(void *pResource)
{
    u32 sfxHandle;

    if (gXGMusicVar.loading) {
        XGMusicLoadingStop();
        SfxMuteCores(0);
    }

    sfxHandle = SfxTransEffect(pResource, NULL, 0);

    if (gSfxVar.effectList[sfxHandle].dwSize == 33744) {
        gXGSfxVar.crowdVag1 = sfxHandle;
    }

    if (gSfxVar.effectList[sfxHandle].dwSize == 26320) {
        gXGSfxVar.crowdVag2 = sfxHandle;
    }

    return (void *) (sfxHandle << 2);
}

/*
================
SFXConstructDaemon

Takes over a table of sounds that has been loaded: finds the sample of each sound and prepares its loop. After the first table the end of the used
sound memory is noted, for XGSfxLvlInit
================
*/
void *SFXConstructDaemon(void *pResource)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    s32 i;

    if (gXGMusicVar.loading) {
        XGMusicLoadingStop();
    }

    if (!pXGSfxVars->endOfGenericAddr) {
        s32 ct;

        pXGSfxVars->endOfGenericAddr = gSfxVar.SPUCurrentAddr;

        for (ct = 0; ct < 140; ct++) {
            if (!gSfxVar.effectList[ct].dwSize) {
                break;
            }
        }

        pXGSfxVars->firstAfterGenericIndex = ct;
    }

    for (i = 0; i < ((sSfxResource *) pResource)->noVags; i++) {
        s32 handle;

        handle = (s32) ResFixup(((sSfxResource *) pResource)->pSfxData->effectHandle);
        handle >>= 2;

        pXGSfxVars->vags[i] = handle;

        SfxInitDynamicLoop(handle, ((sSfxResource *) pResource)->pSfxData->dynamicLoop);

        ((sSfxResource *) pResource)->pSfxData++;
    }

    return pResource;
}

/*
================
XGSfxSetMode

Sets the audio mode (mono, stereo, ...) and stops all sounds
================
*/
void XGSfxSetMode(s32 mode)
{
    SfxSetMode(mode);
    XGSfxStopAll(99);
}

/*
================
XGSfxPlay3D

Starts a sound at a place in the world, or moves one that is playing. num is the number of the effect to start with flag 4, or that of the playing
sound with flag 8. Volume and panning follow from the distance and direction to the camera, the second one's with flag 1; range is the distance
where the sound falls silent. The pitch follows the movement, with flag 0x2000 only roughly. Returns the number of the playing sound, or -1 when it
is out of range or can't be played
================
*/
s16 XGSfxPlay3D(s16 num, s16 vol, s16 pitch, sVec3 *pPos, u32 flags, f32 range)
{
    sSfxClass *pSfxVars = &gSfxVar;    // our name
    sVec3 delta;
    sVec3 right;
    sVec3 s_pos;
    f32 dist;    // our name
    f32 v;
    sCamera *pCamera;
    sMat33 inv;
    s8 bLRPan;
    s8 bFBPan;
    sDoppler doppler;
    s32 dopAvg;
    f32 tempDopAvg;
    f32 tempPan;
    sVec3 relPos;

    if (flags & 8) {
        if (SfxStealVoice(num) == -1) {
            return -1;
        }
    }

    if (flags & 1) {
        pCamera = &gCameraVar.camera[1];
    } else {
        pCamera = &gCameraVar.camera[0];
    }

    Vec3_Sub(&delta, pPos, &pCamera->pos);
    dist = Vec3_Len(&delta);

    if (dist >= range) {
        if (!(flags & 0x10)) {
            if (flags & 8) {
                SfxStopNow(num);
            }
            return -1;
        }
        if (!(flags & 0x200)) {
            return -1;
        }
    }

    v = vol * (range - dist);
    vol = v / range;

    if (flags & 0x180) {
        if (vol < 24) {
            if (flags & 0x88) {
                SfxStopNow(num);
            }
            return -1;
        }
    }

    if (dist == 0.0f) {
        bLRPan = 15;
        bFBPan = 15;
    } else {
        Vec3_NormCopy(&s_pos, &delta);

        if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
            // BUG: without effect, whatever was set here: it is worked out below in any case. That it was bLRPan is a guess
            bLRPan = 15;
        }

        Mat33_CopyInverse(&inv, &pCamera->mat);

        right.x = inv.Xx;
        right.y = inv.Yx;
        right.z = inv.Zx;

        tempPan = (s_pos.x * right.x + s_pos.y * right.y + s_pos.z * right.z) * 16.0f;
        tempPan += 15.0f;
        tempPan = MAXF(0.0f, tempPan);
        tempPan = MINF(30.0f, tempPan);
        bLRPan = tempPan;

        Vec3_MulMat(&relPos, &delta, &inv);

        if (relPos.z > 5.0f) {
            relPos.z = 5.0f;
        }
        if (relPos.z < -5.0f) {
            relPos.z = -5.0f;
        }

        bFBPan = relPos.z * 3.0f;
        bFBPan += 15;
    }

    if (gGameVar.numPlayers == 2) {
        if (flags & 1) {
            bLRPan += 7;
            if (bLRPan > 30) {
                bLRPan = 30;
            }
        } else {
            bLRPan -= 7;
            if (bLRPan < 0) {
                bLRPan = 0;
            }
        }
    }

    tempDopAvg = dist * 64.0f;
    dopAvg = tempDopAvg;

    if ((flags & 0x2008) == 8) {
        XGSfxDopplerApply(&pSfxVars->playList[num].doppler, dopAvg, 0);
        pitch += pSfxVars->playList[num].doppler.pitch;
    }

    if (flags & 4) {
        s32 retHandle;

        if (!(flags & 0x2000)) {
            s32 cameraOldAvg;
            f32 tempCameraOldAvg;
            sVec3 cameraOldDelta;

            Vec3_Sub(&cameraOldDelta, pPos, &pCamera->oldPos);
            tempCameraOldAvg = Vec3_Len(&cameraOldDelta);

            tempCameraOldAvg = tempCameraOldAvg * 64.0f;
            cameraOldAvg = tempCameraOldAvg;

            doppler.pitch = 0;
            doppler.sign = 0;
            doppler.avg = cameraOldAvg;

            doppler.subAvg[0] = cameraOldAvg;
            doppler.subAvg[1] = cameraOldAvg;
            doppler.subAvg[2] = cameraOldAvg;
            doppler.subAvg[3] = cameraOldAvg;
            doppler.subAvgIndex = 0;

            XGSfxDopplerApply(&doppler, dopAvg, 1);
            pitch += doppler.pitch;
        }

        if (flags & 0x400) {
            retHandle = SfxPlay(num, vol, bLRPan, bFBPan, pitch, flags, 0x101);
        } else {
            retHandle = SfxPlay(num, vol, bLRPan, bFBPan, pitch, flags, 0x100);
        }

        if (retHandle != -1) {
            pSfxVars->playList[retHandle].doppler.avg = doppler.avg;
            pSfxVars->playList[retHandle].doppler.sign = doppler.sign;
            pSfxVars->playList[retHandle].doppler.pitch = doppler.pitch;
        }

        return retHandle;
    }

    if (flags & 8) {
        SfxEffectLRPan(num, bLRPan);
        SfxEffectFBPan(num, bFBPan);
        SfxEffectVol(num, vol);
        SfxEffectPitch(num, pitch);
        return num;
    }

    return -1;
}

/*
================
XGSfxPlay3DCombine

As XGSfxPlay3D for a sound that both cameras hear, played only once: with the higher of the two volumes, and the panning of both weighted with their
volumes. flags has 4 to start sample num and 8 to go on with sound num, and 0x10 to leave a sound that can't be heard alone. Nothing calls it
================
*/
s16 XGSfxPlay3DCombine(s16 num, s16 vol, s16 pitch, sVec3 *pPos, u16 flags, f32 range)
{
    sVec3 delta;
    sVec3 centre;
    sVec3 right;
    sVec3 forward;
    sVec3 s_pos;
    s32 dist;
    s32 v;
    sCamera *pCamera;
    s32 count;
    sMat33 inv;
    s8 bLRPan;
    s8 bFBPan;
    s8 oldLRPan;
    s8 oldFBPan;
    s16 oldVol;
    s16 finalVol;
    s16 share;    // our name
    s16 oldShare;    // our name

    oldLRPan = 15;
    oldFBPan = 15;
    oldVol = 0;

    for (count = 0; count < 2; count++) {
        pCamera = &gCameraVar.camera[count];

        centre.x = pCamera->pos.x;
        centre.y = pCamera->pos.y;
        centre.z = pCamera->pos.z;

        delta.x = pPos->x - centre.x;
        delta.y = pPos->y - centre.y;
        delta.z = pPos->z - centre.z;

        if (fabs(delta.x) > range || fabs(delta.y) > range || fabs(delta.z) > range) {
            dist = range;
        } else {
            dist = Vec3_Len(&delta);
        }

        v = vol * (range - dist);
        if (v < 0) {
            v = 0;
        }

        finalVol = v / range;

        if (dist == 0 || dist == range) {
            bLRPan = 15;
            bFBPan = 15;
        } else {
            Vec3_NormCopy(&s_pos, &delta);
            Mat33_CopyInverse(&inv, &pCamera->mat);

            right.x = inv.Xx;
            right.y = inv.Yx;
            right.z = inv.Zx;

            // BUG: the vectors have the length 1, so the panning is always the middle, 15; the divisors are for numbers with a fixed point
            bLRPan = (s_pos.x * right.x + s_pos.y * right.y + s_pos.z * right.z) / 1048576.0f;
            bLRPan += 15;
            if (bLRPan < 0) {
                bLRPan = 0;
            }
            if (bLRPan > 30) {
                bLRPan = 30;
            }

            if (gSfxVar.mode == 2) {
                forward.x = inv.Xz;
                forward.y = inv.Yz;
                forward.z = inv.Zz;

                bFBPan = (s_pos.x * forward.x + s_pos.y * forward.y + s_pos.z * forward.z) / 524288.0f;
                bFBPan += 15;
                if (bFBPan < 0) {
                    bFBPan = 0;
                }
                if (bFBPan > 30) {
                    bFBPan = 30;
                }
            } else {
                bFBPan = 15;
            }
        }

        if (count == 0) {
            oldLRPan = bLRPan;
            oldFBPan = bFBPan;
            oldVol = finalVol;
        }
    }

    if (finalVol == 0 && oldVol == 0) {
        if (!(flags & 0x10)) {
            SfxStopNow(num);
        }
        return -1;
    }

    share = (finalVol << 10) / (oldVol + finalVol);
    oldShare = (oldVol << 10) / (oldVol + finalVol);

    bLRPan = oldShare * oldLRPan / 1024 + share * bLRPan / 1024;
    bFBPan = oldShare * oldFBPan / 1024 + share * bFBPan / 1024;

    if (finalVol < oldVol) {
        finalVol = oldVol;
    }

    if (flags & 4) {
        return SfxPlay(num, finalVol, bLRPan, bFBPan, pitch, 0, 0);
    }

    if (flags & 8) {
        SfxEffectLRPan(num, bLRPan);
        SfxEffectFBPan(num, bFBPan);
        SfxEffectVol(num, finalVol);
        SfxEffectPitch(num, pitch);
        return num;
    }

    return -1;
}

/*
================
XGSfxDopplerApply

Changes the pitch in pDop for a sound whose distance is now dopAvg: higher while it comes nearer, lower while it goes away. The mean of the last
four distances is compared with the one before. Without flag the pitch goes there in steps of a quarter
================
*/
void XGSfxDopplerApply(sDoppler *pDop, s32 dopAvg, s32 flag)
{
    s32 dopDif;
    s32 dopDifStep;
    s32 newDopAvg = 0;
    s32 ct;
    s32 index;

    index = pDop->subAvgIndex;
    pDop->subAvg[index] = dopAvg;
    pDop->subAvgIndex++;
    if (pDop->subAvgIndex == 4) {
        pDop->subAvgIndex = 0;
    }

    for (ct = 0; ct < 4; ct++) {
        newDopAvg += pDop->subAvg[ct];
    }

    newDopAvg /= 4;

    dopDif = ABS(pDop->avg - newDopAvg) / 2;

    if (dopDif > 30) {
        dopDif = 30;
    }

    if (!flag) {
        dopDifStep = dopDif / 4;
    } else {
        dopDifStep = dopDif;
    }

    if (dopAvg > pDop->avg) {
        pDop->sign = 1;
    } else {
        pDop->sign = 0;
    }

    if (!pDop->sign) {
        pDop->pitch += dopDifStep;
        if (pDop->pitch > dopDif) {
            pDop->pitch = dopDif;
        }
    } else {
        pDop->pitch -= dopDifStep;
        if (pDop->pitch < -dopDif) {
            pDop->pitch = -dopDif;
        }
    }

    if (!dopDif) {
        pDop->pitch = 0;
    }

    pDop->avg = newDopAvg;
}

/*
================
XGSfxStopAll

Stops all sounds and voices but those of the music, 22, 23, 46 and 47. flags isn't used
================
*/
void XGSfxStopAll(s32 flags)
{
    s32 i = 0;

    for (i = 0; i < 48; i++) {
        if (i != 23 && i != 47 && i != 22 && i != 46) {
            SfxStopNow(i);
        }
    }

    SfxKillAllChannels();
    gXGSfxVar.rvbLevel = 0;
}

/*
================
XGSfxEngineInit

Prepares the engine sound of a cycle and switches it on
================
*/
void XGSfxEngineInit(sEngineParams *pEngine, sVec3 *pPos)
{
    if (!gNoEngines) {
        pEngine->pPos = pPos;
    }

    pEngine->sonicFade = 1024;
    pEngine->sonicFadeTarget = 1024;
    pEngine->disable = 0;
}

/*
================
XGSfxEngineCreate

Reads the engine sound of a cycle from its EFX resource: the loops, the single sounds, and how far it is heard. Without a resource no cycle has an
engine sound
================
*/
void XGSfxEngineCreate(void *pData)
{
    sCycle *pCycle = (sCycle *) pData;
    sSfxClass *pSfxVars = &gSfxVar;    // our name
    sEfxResource *pRes;
    s32 i;
    sEngineParams *pEngine;
    s32 loopingCt = 0;
    s32 mode = 0;
    sEfxResourceLoopBlock *pEfxLoop;
    sEfxResourceSingleBlock *pEfxSingle;

    pRes = pCycle->pCycleRes->pSfxEngineRes;
    pEngine = &pCycle->sfxEngine;

    pEfxLoop = pRes->pEfxLoop;
    pEfxSingle = pRes->pEfxSingle;

    // BUG: pRes was used above already
    if (!pRes) {
        gNoEngines = 1;
        return;
    }

    for (i = 0; i < pRes->noVags; i++) {
        if (!mode) {
            if (pSfxVars->effectList[pRes->pEfxLoop->handle >> 2].dwLoop) {
                pEngine->loop[i].vag = pRes->pEfxLoop->handle >> 2;

                pEngine->loop[i].begin = pRes->pEfxLoop->startPos;
                pEngine->loop[i].end = pRes->pEfxLoop->endPos;
                pEngine->loop[i].finishFadeUp = pRes->pEfxLoop->finishFadeUp;
                pEngine->loop[i].startFadeDown = pRes->pEfxLoop->startFadeDown;

                pEngine->loop[i].pitchStart = pRes->pEfxLoop->startPitch;
                pEngine->loop[i].pitchEnd = pRes->pEfxLoop->endPitch;
                pEngine->loop[i].pitchEndPos = pRes->pEfxLoop->endPitchPos;

                pEngine->loop[i].volBegin = pRes->pEfxLoop->volBegin;
                pEngine->loop[i].volFinishFadeUp = pRes->pEfxLoop->volFinishFadeUp;
                pEngine->loop[i].volStartFadeDown = pRes->pEfxLoop->volStartFadeDown;
                pEngine->loop[i].volEnd = pRes->pEfxLoop->volEnd;

                pEngine->loop[i].type = pRes->pEfxLoop->type;

                pEngine->loop[i].accelFadeCt = 0;
                pEngine->loop[i].accelFadeRate = 16;

                pEngine->loop[i].handle = -1;
                pEngine->loop[i].handle2 = -1;

                loopingCt++;
                pRes->pEfxLoop++;
            } else {
                mode = i;
                i = pRes->noVags;
            }
        }
    }

    for (i = 0; i < pRes->noVags - mode; i++) {
        pEngine->single[i].vag = pRes->pEfxSingle->handle >> 2;
        pEngine->single[i].begin = pRes->pEfxSingle->pos;

        if (pRes->pEfxSingle->type < 0) {
            pEngine->single[i].type = 1;
        } else {
            pEngine->single[i].type = 0;
        }

        pEngine->single[i].pitch = pRes->pEfxSingle->pitch;
        pEngine->single[i].vol = abs(pRes->pEfxSingle->type);
        pEngine->single[i].handle = -1;

        pRes->pEfxSingle++;
    }

    pEngine->numLoops = loopingCt;
    pEngine->numSingles = pRes->noVags - loopingCt;

    pRes->pEfxLoop = pEfxLoop;
    pRes->pEfxSingle = pEfxSingle;

    pEngine->type = pCycle->type;
    pEngine->controlThrust = 0.0f;

    switch (pCycle->team) {
    case CYCLE_TEAM0:
        pEngine->accScale = 28000.0f;
        break;
    case CYCLE_TEAM1:
        pEngine->accScale = 22000.0f;
        break;
    case CYCLE_TEAM2:
        pEngine->accScale = 25000.0f;
        break;
    case CYCLE_TEAM3:
        pEngine->accScale = 32000.0f;
        break;
    case CYCLE_TEAM4:
    case CYCLE_TEAM5:
        pEngine->accScale = 30000.0f;
        break;
    }

    pEngine->airVolFactor = 1024;
    pEngine->airVolMode = 0;

    if (gGameVar.gameMode == GAME_MODE_GAME_ACTIVE) {
        pEngine->range = 70;
    } else {
        pEngine->range = 315;
    }
}

/*
================
XGSfxEngineRanges

How far the engines are heard: 70 in the game, 315 in a replay or a demo
================
*/
void XGSfxEngineRanges(void)
{
    s32 ct;
    sEngineParams *pEngine;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        pEngine = &gCycleVar.pCycles[ct]->sfxEngine;

        if (gGameVar.gameMode == GAME_MODE_GAME_ACTIVE) {
            pEngine->range = 70;
        } else {
            pEngine->range = 315;
        }
    }
}

/*
================
XGSfxEngineStopAll

Stops the engine sound of every cycle
================
*/
void XGSfxEngineStopAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        XGSfxEngineStop(&gCycleVar.pCycles[ct]->sfxEngine);
    }
}

/*
================
XGSfxEnginePlay

Plays the engine of a cycle for its present pitch. Each looping sound belongs to a part of the pitch's range, is faded in and out at its ends, and
sounds that belong to accelerating are faded by accelFadeCt. The single sounds are started when the pitch passes their place, up or down. With two
players the player's engine is played for both screens
================
*/
void XGSfxEnginePlay(sEngineParams *pEngine)
{
    s32 ct;
    s32 totalPitch;
    s32 totalVol;
    s32 totalVol2;

    if (pEngine->disable) {
        return;
    }

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return;
    }

    if (gNoEngines) {
        return;
    }

    pEngine->vol = pEngine->airVolFactor * 240 / 1024;

    for (ct = 0; ct < pEngine->numLoops; ct++) {
        if (pEngine->pitch > pEngine->loop[ct].begin && pEngine->pitch < pEngine->loop[ct].end) {
            s32 range;
            s32 volRange;

            if (pEngine->pitch > pEngine->loop[ct].finishFadeUp && pEngine->pitch < pEngine->loop[ct].startFadeDown) {
                range = pEngine->loop[ct].startFadeDown - pEngine->loop[ct].finishFadeUp;
                volRange = pEngine->loop[ct].volStartFadeDown - pEngine->loop[ct].volFinishFadeUp;

                pEngine->loop[ct].vol = pEngine->loop[ct].volFinishFadeUp
                        + (pEngine->pitch - pEngine->loop[ct].finishFadeUp) * volRange / range;
            } else if (pEngine->pitch > pEngine->loop[ct].startFadeDown) {
                range = pEngine->loop[ct].end - pEngine->loop[ct].startFadeDown;
                volRange = pEngine->loop[ct].volEnd - pEngine->loop[ct].volStartFadeDown;

                pEngine->loop[ct].vol = pEngine->loop[ct].volStartFadeDown
                        + (pEngine->pitch - pEngine->loop[ct].startFadeDown) * volRange / range;
            } else if (pEngine->pitch < pEngine->loop[ct].finishFadeUp) {
                range = pEngine->loop[ct].finishFadeUp - pEngine->loop[ct].begin;
                volRange = pEngine->loop[ct].volFinishFadeUp - pEngine->loop[ct].volBegin;

                pEngine->loop[ct].vol = pEngine->loop[ct].volBegin + (pEngine->pitch - pEngine->loop[ct].begin) * volRange / range;
            }

            if (pEngine->loop[ct].type & 1) {
                if (pEngine->oldPitch < pEngine->pitch && pEngine->loop[ct].accelFadeCt < pEngine->loop[ct].accelFadeRate) {
                    pEngine->loop[ct].accelFadeCt++;
                }

                if (pEngine->pitch < pEngine->oldPitch) {
                    if (pEngine->loop[ct].accelFadeCt != 0) {
                        pEngine->loop[ct].accelFadeCt--;
                    }
                }

                if (pEngine->loop[ct].type & 2) {
                    pEngine->loop[ct].vol -= (pEngine->loop[ct].accelFadeRate - pEngine->loop[ct].accelFadeCt) * (pEngine->loop[ct].vol / 2)
                            / pEngine->loop[ct].accelFadeRate;
                } else {
                    pEngine->loop[ct].vol -= (pEngine->loop[ct].accelFadeRate - pEngine->loop[ct].accelFadeCt) * pEngine->loop[ct].vol
                            / pEngine->loop[ct].accelFadeRate;
                }
            }

            if (pEngine->loop[ct].pitchStart != pEngine->loop[ct].pitchEnd) {
                if (pEngine->pitch > pEngine->loop[ct].pitchEndPos) {
                    pEngine->loop[ct].pitch = pEngine->loop[ct].pitchEnd;
                } else {
                    s32 pitchRange;

                    pitchRange = pEngine->loop[ct].pitchEnd - pEngine->loop[ct].pitchStart;
                    range = pEngine->loop[ct].pitchEndPos - pEngine->loop[ct].begin;

                    pEngine->loop[ct].pitch = (pEngine->pitch - pEngine->loop[ct].begin) * pitchRange / range;
                    pEngine->loop[ct].pitch += pEngine->loop[ct].pitchStart;
                }
            } else {
                pEngine->loop[ct].pitch = pEngine->loop[ct].pitchStart;
            }

            if ((pEngine->loop[ct].type & 4) || (pEngine->loop[ct].type & 8)) {
                if (pEngine->controlThrust != 0.0f && pEngine->loop[ct].accelFadeCt < pEngine->loop[ct].accelFadeRate) {
                    pEngine->loop[ct].accelFadeCt++;
                }

                if (pEngine->controlThrust == 0.0f) {
                    if (pEngine->loop[ct].accelFadeCt != 0) {
                        pEngine->loop[ct].accelFadeCt--;
                    }
                }

                if (pEngine->loop[ct].type & 4) {
                    pEngine->loop[ct].pitch -= (pEngine->loop[ct].accelFadeRate - pEngine->loop[ct].accelFadeCt)
                            * (pEngine->loop[ct].pitch / 2) / pEngine->loop[ct].accelFadeRate;
                } else {
                    pEngine->loop[ct].pitch += (pEngine->loop[ct].accelFadeRate - pEngine->loop[ct].accelFadeCt)
                            * (pEngine->loop[ct].pitch / 2) / pEngine->loop[ct].accelFadeRate;
                }
            }

            totalPitch = pEngine->loop[ct].pitch;
            totalVol = pEngine->loop[ct].vol * pEngine->vol / 256;

            if (gGameVar.numPlayers == 2) {
                totalVol2 = totalVol;

                if (pEngine->sonicFade > pEngine->sonicFadeTarget) {
                    pEngine->sonicFade -= 20;
                    if (pEngine->sonicFade < pEngine->sonicFadeTarget) {
                        pEngine->sonicFade = pEngine->sonicFadeTarget;
                    }
                } else if (pEngine->sonicFade < pEngine->sonicFadeTarget) {
                    pEngine->sonicFade += 20;
                    if (pEngine->sonicFade > pEngine->sonicFadeTarget) {
                        pEngine->sonicFade = pEngine->sonicFadeTarget;
                    }
                }

                if (pEngine->type == 0) {
                    totalVol = totalVol * pEngine->sonicFade / 1024;
                }
                if (pEngine->type == 1) {
                    totalVol2 = totalVol * pEngine->sonicFade / 1024;
                }

                if (pEngine->type != 2) {
                    if (pEngine->loop[ct].handle2 == -1) {
                        pEngine->loop[ct].handle2 = XGSfxPlay3D(pEngine->loop[ct].vag, totalVol2, totalPitch, pEngine->pPos, 5, pEngine->range);
                    } else {
                        pEngine->loop[ct].handle2 = XGSfxPlay3D(pEngine->loop[ct].handle2, totalVol2, totalPitch, pEngine->pPos, 9,
                                pEngine->range);
                    }
                }
            }

            if (pEngine->loop[ct].handle == -1) {
                pEngine->loop[ct].handle = XGSfxPlay3D(pEngine->loop[ct].vag, totalVol, totalPitch, pEngine->pPos, 0x44, pEngine->range);
            } else {
                pEngine->loop[ct].handle = XGSfxPlay3D(pEngine->loop[ct].handle, totalVol, totalPitch, pEngine->pPos, 0x48, pEngine->range);
            }
        } else {
            if (pEngine->loop[ct].handle != -1) {
                SfxStop(pEngine->loop[ct].handle);
                pEngine->loop[ct].handle = -1;
            }
            if (pEngine->loop[ct].handle2 != -1) {
                SfxStop(pEngine->loop[ct].handle2);
                pEngine->loop[ct].handle2 = -1;
            }
        }
    }

    if (pEngine->type < 2) {
        for (ct = 0; ct < pEngine->numSingles; ct++) {
            totalVol = pEngine->single[ct].vol * pEngine->vol / 256;
            totalVol = totalVol * gXGSfxVar.sonicFadeMasterVol / 1024;

            if (pEngine->single[ct].type == 0) {
                if (pEngine->oldPitch < pEngine->single[ct].begin && pEngine->pitch >= pEngine->single[ct].begin) {
                    pEngine->single[ct].handle = XGSfxPlay3D(pEngine->single[ct].vag, totalVol, pEngine->single[ct].pitch, pEngine->pPos,
                            pEngine->type | 0x44, pEngine->range);
                }
            } else {
                if (pEngine->oldPitch > pEngine->single[ct].begin && pEngine->pitch <= pEngine->single[ct].begin) {
                    pEngine->single[ct].handle = XGSfxPlay3D(pEngine->single[ct].vag, totalVol, pEngine->single[ct].pitch, pEngine->pPos,
                            pEngine->type | 0x44, pEngine->range);
                }
            }
        }
    }

    pEngine->oldPitch = pEngine->pitch;
}

/*
================
XGSfxEngineStop

Stops the loops of an engine and switches it off
================
*/
void XGSfxEngineStop(sEngineParams *pEngine)
{
    s32 ct;

    for (ct = 0; ct < pEngine->numLoops; ct++) {
        if (pEngine->loop[ct].handle != -1) {
            SfxStopNow(pEngine->loop[ct].handle);
            pEngine->loop[ct].handle = -1;
        }

        if (pEngine->loop[ct].handle2 != -1) {
            SfxStopNow(pEngine->loop[ct].handle2);
            pEngine->loop[ct].handle2 = -1;
        }
    }

    pEngine->disable = 1;
}

/*
================
XGSfxCalcReverb

Does nothing in this version
================
*/
void XGSfxCalcReverb(s32 split)
{
}

/*
================
XGSfxReverbTask

Brings the volume of the reverb nearer to rvbLevel by 10 every 50 ms
================
*/
void XGSfxReverbTask(s32 nothing, tTime time)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    s32 cont = 1;

    if (pXGSfxVars->rvbDir == 0) {
        pXGSfxVars->rvbCurLev += 10;
        if (pXGSfxVars->rvbCurLev >= pXGSfxVars->rvbLevel) {
            pXGSfxVars->rvbCurLev = pXGSfxVars->rvbLevel;
            pXGSfxVars->rvbTaskValid = 0;
            cont = 0;
        }
    }

    if (pXGSfxVars->rvbDir == 1) {
        pXGSfxVars->rvbCurLev -= 10;
        if (pXGSfxVars->rvbCurLev <= pXGSfxVars->rvbLevel) {
            pXGSfxVars->rvbCurLev = pXGSfxVars->rvbLevel;
            pXGSfxVars->rvbTaskValid = 0;
            cont = 0;
        }
    }

    if (cont) {
        SfxSetReverbVol(pXGSfxVars->rvbCurLev);

        if (pXGSfxVars->rvbTask.flags & TASK_IN_LIST) {
            pXGSfxVars->rvbTask.time = time + 50;
        } else {
            pXGSfxVars->rvbTask.time = time + 50;
            TaskCachedInsert(&pXGSfxVars->rvbTask);
        }
    }
}

/*
================
XGSfxRadiusParams

Returns the place on the line from pStart to pEnd that is nearest to pMyPos
================
*/
sVec3 XGSfxRadiusParams(sVec3 *pStart, sVec3 *pEnd, sVec3 *pMyPos)
{
    f32 top;
    f32 len;
    f32 u;
    sVec3 theLine;
    sVec3 intermed;
    sVec3 perp;

    Vec3_Sub(&theLine, pStart, pEnd);
    len = Vec3_Len(&theLine);

    intermed.x = (pMyPos->x - pStart->x) * (pEnd->x - pStart->x);
    intermed.y = (pMyPos->y - pStart->y) * (pEnd->y - pStart->y);
    intermed.z = (pMyPos->z - pStart->z) * (pEnd->z - pStart->z);

    top = intermed.x + intermed.y + intermed.z;

    len = len * len;

    u = top / len;

    if (u < 0.0f) {
        perp.x = pStart->x;
        perp.y = pStart->y;
        perp.z = pStart->z;
    } else if (u > 1.0f) {
        perp.x = pEnd->x;
        perp.y = pEnd->y;
        perp.z = pEnd->z;
    } else {
        perp.x = pStart->x + u * (pEnd->x - pStart->x);
        perp.y = pStart->y + u * (pEnd->y - pStart->y);
        perp.z = pStart->z + u * (pEnd->z - pStart->z);
    }

    return perp;
}

/*
================
XGSfxAmbientProcess

Does nothing in this version
================
*/
void XGSfxAmbientProcess(void)
{
}

/*
================
XGSfxTriggerPrepare

Prepares the sound of a trigger of the track: a sphere, or a box that is heard along a line
================
*/
void XGSfxTriggerPrepare(void *pData, s32 type)
{
    sTriggerData *pTrigDat = NULL;
    sSfxTrigger *pSfxData;
    s32 range = 0;

    if (type == TRIGGER_SPHERE) {
        sTriggerSphere *pSphere = (sTriggerSphere *) ((sTrigger *) pData)->pData;

        pTrigDat = (sTriggerData *) pSphere->pData;
        pSfxData = (sSfxTrigger *) pTrigDat->pSfxData;

        // BUG: a sphere with a script and no sound comes here, too, and pSfxData is NULL then
        if (pSfxData->sourceVol == 512) {
            pSphere->radius = pSfxData->range * 2;
        } else {
            pSphere->radius = pSfxData->range;
        }
    } else if (type == TRIGGER_BOX) {
        sTriggerBox *pBox = (sTriggerBox *) ((sTrigger *) pData)->pData;

        pTrigDat = (sTriggerData *) pBox->pData;

        if (!pTrigDat->pSfxData) {
            return;
        }

        pSfxData = (sSfxTrigger *) pTrigDat->pSfxData;

        pBox->dim.x = 200.0f;
        ((sTrigger *) pData)->pOC->radius = Vec3_Len(&pBox->dim);

        pSfxData->radStart = SfxGetLinePoints(pBox, 0, NULL);
        pSfxData->radEnd = SfxGetLinePoints(pBox, 1, &range);
    }

    pSfxData = (sSfxTrigger *) pTrigDat->pSfxData;

    if (!pSfxData) {
        return;
    }

    if (pTrigDat->pTriggerScript) {
        pSfxData->type |= 4;
    }

    if (range) {
        pSfxData->range = range;
    }

    pSfxData->handle = -1;
    pSfxData->timer = 0;
    pSfxData->scriptMode = 0;
}

/*
================
SfxGetLinePoints

Returns one end of the line along the x axis through the middle of a trigger box: the lower one for type 0, else the upper one. For the upper one
the half length of the line is stored at pRange, if that is not NULL
================
*/
sVec3 SfxGetLinePoints(void *pData, int type, s32 *pRange)
{
    sTriggerBox *pBox = (sTriggerBox *) pData;    // our name
    sVec3 retVal;

    if (type == 0) {
        sVec3 start;

        start.x = pBox->dim.x * 0.5f - pBox->dim.x;
        start.y = 0.0f;
        start.z = 0.0f;

        Vec3_MulMat(&retVal, &start, &pBox->mat);

        retVal.x += pBox->pos.x;
        retVal.y += pBox->pos.y;
        retVal.z += pBox->pos.z;
    } else {
        sVec3 end;

        end.x = pBox->dim.x - pBox->dim.x * 0.5f;
        end.y = 0.0f;
        end.z = 0.0f;

        Vec3_MulMat(&retVal, &end, &pBox->mat);

        retVal.x += pBox->pos.x;
        retVal.y += pBox->pos.y;
        retVal.z += pBox->pos.z;

        if (pRange) {
            *pRange = pBox->dim.x - end.x;
        }
    }

    return retVal;
}

/*
================
XGSfxLoadAmbient

Does nothing in this version
================
*/
void XGSfxLoadAmbient(void *pData)
{
}

/*
================
XGSfxTriggerReplayFudge

Stops the sounds of the crowd in a replay or demo
================
*/
void XGSfxTriggerReplayFudge(void)
{
    s32 ct;
    s32 endCt = 0;

    if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
        endCt = gGameVar.numPlayers;
    }

    if (gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE) {
        endCt = 1;
    }

    for (ct = 0; ct < endCt; ct++) {
        if (gXGSfxVar.crowd1[ct] != -1) {
            if (gXGSfxVar.pCrowdTrig1) {
                XGSfxTriggerStop(gXGSfxVar.pCrowdTrig1);
                gXGSfxVar.crowd1[ct] = -1;
            }
        }

        if (gXGSfxVar.crowd2[ct] != -1) {
            if (gXGSfxVar.pCrowdTrig2) {
                XGSfxTriggerStop(gXGSfxVar.pCrowdTrig2);
                gXGSfxVar.crowd2[ct] = -1;
            }
        }
    }
}

/*
================
XGSfxTriggerStop

Stops the sound of a trigger. With two players a sound along a line or one that follows the speed is played for each, and handle has the numbers of
both, 16 bits each
================
*/
void XGSfxTriggerStop(sSfxTrigger *pSfxTrig)
{
    if (gGameVar.numPlayers == 2) {
        if (pSfxTrig->sourceVol == 512 || pSfxTrig->pointOrLine == 1) {
            s16 handle1;    // our name
            s16 handle2;

            handle1 = pSfxTrig->handle;
            handle2 = pSfxTrig->handle >> 16;

            if (handle1 != -1) {
                SfxStop(handle1);
            }

            if (handle2 != -1) {
                SfxStop(handle2);
                handle2 = -1;    // BUG: nothing reads this copy again, and pSfxTrig->handle keeps both numbers
            }
        } else {
            SfxStop(pSfxTrig->handle);
            pSfxTrig->handle = -1;
        }
    } else {
        if (pSfxTrig->handle != -1) {
            SfxStop(pSfxTrig->handle);
            pSfxTrig->handle = -1;
        }
    }
}

/*
================
XGSfxFadeInit

Ends a fade: all sounds have their full volume again
================
*/
void XGSfxFadeInit(void)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;

    gSfxVar.fadeMasterVol = 1024;
    SfxSetVolume(gSfxVar.bMasterVolReal);

    if (gXGMusicVar.cdState == 1) {
        XGMusicSetVolMix(gSfxVar.bMasterVolReal, 0);
    }

    pXGSfxVars->fadeTarget = 1024;
    pXGSfxVars->oldFadeTarget = 1024;
    pXGSfxVars->oldFadeMasterVol = 1024;
    pXGSfxVars->oldFadeStep = 0;
    gSfxVar.fadeMasterVol = 1024;
}

/*
================
XGSfxFadeSet

Begins to fade the volume of the sounds to targetVol within duration milliseconds; XGSfxFadeTask makes the steps. When a fade is interrupted,
duration is shortened by the part of it that was still to come
================
*/
void XGSfxFadeSet(s32 duration, s32 targetVol, tTime time)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    sSfxClass *pSfxVars = &gSfxVar;
    s32 steps;
    s32 diff;

    pXGSfxVars->fadeTime = time + duration;
    pXGSfxVars->fadeTarget = targetVol;

    diff = targetVol - pSfxVars->fadeMasterVol;
    if (diff < 0) {
        pXGSfxVars->fadeMode = 1;
    } else if (diff > 0) {
        pXGSfxVars->fadeMode = 2;
    } else {
        return;
    }

    steps = duration / 60;
    if (!steps) {
        steps = 1;
    }

    pXGSfxVars->fadeStep = ABS(diff) / steps;

    if (pXGSfxVars->oldFadeTarget != pSfxVars->fadeMasterVol) {
        s32 range;
        s32 percent;

        range = ABS(pXGSfxVars->oldFadeMasterVol - pXGSfxVars->oldFadeTarget);

        percent = (ABS(pXGSfxVars->oldFadeTarget - pSfxVars->fadeMasterVol) * 100) / range;
        percent = 100 - percent;

        duration = (duration * percent) / 100;

        if (duration < 60) {
            return;
        }

        pXGSfxVars->fadeTime = pXGSfxVars->fadeTask.time + duration;
        pXGSfxVars->fadeStep = pXGSfxVars->oldFadeStep;
    } else {
        if (pXGSfxVars->fadeTask.flags & TASK_IN_LIST) {
            pXGSfxVars->fadeTime = pXGSfxVars->fadeTask.time + duration;
        } else {
            pXGSfxVars->fadeTask.time = time + 60;
            TaskRTCachedInsert(&pXGSfxVars->fadeTask);
        }
    }

    pXGSfxVars->oldFadeTarget = pXGSfxVars->fadeTarget;
    pXGSfxVars->oldFadeMasterVol = pSfxVars->fadeMasterVol;
    pXGSfxVars->oldFadeStep = pXGSfxVars->fadeStep;
}

/*
================
XGSfxFadeTask

Changes the volume by one step every 60 ms, until the time that XGSfxFadeSet has set
================
*/
void XGSfxFadeTask(s32 nothing, tTime time)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    sSfxClass *pSfxVars = &gSfxVar;

    if (time >= pXGSfxVars->fadeTime) {
        pSfxVars->fadeMasterVol = pXGSfxVars->fadeTarget;
        pXGSfxVars->oldFadeTarget = pXGSfxVars->fadeTarget;
        pXGSfxVars->oldFadeMasterVol = pXGSfxVars->fadeTarget;

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
        return;
    }

    if (pXGSfxVars->fadeMode == 1) {
        pSfxVars->fadeMasterVol -= pXGSfxVars->fadeStep;
        if (pSfxVars->fadeMasterVol < pXGSfxVars->fadeTarget) {
            pSfxVars->fadeMasterVol = pXGSfxVars->fadeTarget;
        }

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
    }

    if (pXGSfxVars->fadeMode == 2) {
        pSfxVars->fadeMasterVol += pXGSfxVars->fadeStep;
        if (pSfxVars->fadeMasterVol > pXGSfxVars->fadeTarget) {
            pSfxVars->fadeMasterVol = pXGSfxVars->fadeTarget;
        }

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
    }

    pXGSfxVars->fadeTask.time = time + 60;
    TaskRTCachedInsert(&pXGSfxVars->fadeTask);
}

/*
================
XGSfxColInit

Forgets the collision sound of a cycle. With stopExisting one that plays is stopped
================
*/
void XGSfxColInit(sSfxCol *pCol, s32 owner, s32 stopExisting)
{
    if (stopExisting) {
        if (pCol->loopHandle != -1) {
            SfxStop(pCol->loopHandle);
        }
    }

    pCol->loopHandle = -1;
    pCol->loopHandle2 = -1;

    pCol->type = -1;
    pCol->oldType = -1;

    pCol->loopVag = -1;
    pCol->loopVag2 = -1;

    pCol->vol = 0;
    pCol->pitch = 0;

    pCol->owner = owner;

    pCol->pData = NULL;
    pCol->pos.x = 0.0f;
    pCol->pos.y = 0.0f;
    pCol->pos.z = 0.0f;
}

/*
================
XGSfxColGet

Records the position, data pointer and default volume and pitch of a collision sound, and selects its sound indices from colxMat.
For bike-to-bike collisions (material 255), pData points to the other cycle and the sound is armed only if the other cycle has none active
================
*/
void XGSfxColGet(sSfxCol *pCol, sVec3 *pPos, s32 colxMat, void *pData)
{
    pCol->pos.x = pPos->x;
    pCol->pos.y = pPos->y;
    pCol->pos.z = pPos->z;

    pCol->pData = pData;

    pCol->vol = 220;
    pCol->pitch = 256;

    switch (colxMat) {
    case 2:
        pCol->type = 49;
        pCol->loopVag = -1;
        pCol->loopVag2 = 49;
        break;

    case 255: {
        sCycle *pCycle = (sCycle *) pData;    // our name

        if (pCycle->sfxColBike.type == -1) {
            pCol->type = 50;
            pCol->loopVag = -1;
            pCol->loopVag2 = 50;
        }
        break;
    }

    default:
        pCol->type = -1;
        pCol->loopVag = -1;
        break;
    }
}

/*
================
XGSfxColUpdate

The work of each frame for a collision sound: starts it when the kind of collision has changed, and stops it when there is none or in the pause menu
================
*/
void XGSfxColUpdate(sSfxCol *pCol)
{
    sCycle *pCycle = gCycleVar.pCycles[pCol->owner];    // our name

    if (gPauseMenuVar.mode == PAUSE_MENU_MODE_PAUSED) {
        XGSfxColInit(pCol, pCol->owner, 1);
        return;
    }

    if (pCol->type == -1) {
        if (pCol->loopHandle != -1) {
            SfxStop(pCol->loopHandle);
            pCol->loopHandle = -1;
        }
    } else if (pCol->type != pCol->oldType) {
        if (pCol->loopHandle != -1) {
            SfxStop(pCol->loopHandle);
            pCol->loopHandle = -1;
        }

        if (pCol->loopVag2 != -1) {
            pCol->loopHandle2 = XGSfxPlay3D(gXGSfxVar.vags[pCol->loopVag2], pCol->vol, pCol->pitch, &pCol->pos,
                    pCycle->sfxScreen | 0x2004, 15.0f);
        }
    }

    pCol->oldType = pCol->type;
    pCol->type = -1;
}

/*
================
XGSfxColStop

Stops a collision sound
================
*/
void XGSfxColStop(sSfxCol *pSfxCol)
{
    if (pSfxCol->loopHandle != -1) {
        SfxStop(pSfxCol->loopHandle);
        pSfxCol->loopHandle = -1;
    }
}

/*
================
XGSfxColStopAll

Stops the collision sounds of all cycles
================
*/
void XGSfxColStopAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->sfxColBike.loopHandle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->sfxColBike.loopHandle);
            gCycleVar.pCycles[ct]->sfxColBike.loopHandle = -1;
        }

        if (gCycleVar.pCycles[ct]->sfxColWorld.loopHandle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->sfxColWorld.loopHandle);
            gCycleVar.pCycles[ct]->sfxColWorld.loopHandle = -1;
        }
    }
}

/*
================
XGSfxMaterialInit

Forgets the sound that a cycle makes on the ground. With stopExisting one that plays is stopped
================
*/
void XGSfxMaterialInit(sSfxMaterial *pMat, s32 cycle, s32 stopExisting)
{
    if (stopExisting) {
        if (pMat->loopHandle != -1) {
            SfxStop(pMat->loopHandle);
            pMat->loopHandle = -1;
        }
    }

    pMat->type = -1;
    pMat->oldType = -1;
    pMat->loopHandle = -1;
    pMat->loopVag = -1;
    pMat->singleVag = 0;
    pMat->vol = 0;
    pMat->pitch = 0;

    pMat->pitchMin = 0;
    pMat->pitchMax = 0;
    pMat->pitchMul = 0;

    pMat->volMin = 0;
    pMat->volMax = 0;
    pMat->volMul = 0;

    pMat->airCount = 0;

    pMat->owner = cycle;
}

/*
================
XGSfxMaterialClear

The same without a new owner, and one that plays is always stopped
================
*/
void XGSfxMaterialClear(sSfxMaterial *pMat)
{
    if (pMat->loopHandle != -1) {
        SfxStop(pMat->loopHandle);
        pMat->loopHandle = -1;
    }

    pMat->type = -1;
    pMat->oldType = -1;
    pMat->loopVag = -1;
    pMat->singleVag = 0;
    pMat->vol = 0;
    pMat->pitch = 0;

    pMat->pitchMin = 0;
    pMat->pitchMax = 0;
    pMat->pitchMul = 0;

    pMat->volMin = 0;
    pMat->volMax = 0;
    pMat->volMul = 0;

    pMat->airCount = 0;
}

/*
================
XGSfxMaterialGet

Chooses the sound for the kind of ground under a cycle, and how its pitch and volume follow the speed. Any other kind means that the cycle is in the
air
================
*/
void XGSfxMaterialGet(sSfxMaterial *pMat, s32 colxMat)
{
    switch (colxMat) {
    case 0:
        XGSfxMaterialLanding(pMat);
        pMat->type = 47;
        pMat->loopVag = 47;
        pMat->pitchMin = 226;
        pMat->pitchMax = 256;
        pMat->pitchMul = 30;
        pMat->volMin = 0;
        pMat->volMax = 230;
        pMat->volMul = 130;
        break;

    case 1:
        XGSfxMaterialLanding(pMat);
        pMat->type = 45;
        pMat->loopVag = 45;
        pMat->pitchMin = 96;
        pMat->pitchMax = 296;
        pMat->pitchMul = 130;
        pMat->volMin = 170;
        pMat->volMax = 230;
        pMat->volMul = 30;
        break;

    case 2:
        XGSfxMaterialLanding(pMat);
        pMat->type = 46;
        pMat->loopVag = 46;
        pMat->pitchMin = 256;
        pMat->pitchMax = 296;
        pMat->pitchMul = 30;
        pMat->volMin = 0;
        pMat->volMax = 230;
        pMat->volMul = 120;
        break;

    case 3:
        XGSfxMaterialLanding(pMat);
        pMat->type = 46;
        pMat->loopVag = 46;
        pMat->pitchMin = 256;
        pMat->pitchMax = 296;
        pMat->pitchMul = 30;
        pMat->volMin = 0;
        pMat->volMax = 230;
        pMat->volMul = 120;
        break;

    default:
        pMat->airCount++;
        pMat->type = -1;
        pMat->loopVag = -1;
        break;
    }
}

/*
================
XGSfxMaterialLanding

Plays the sound of a landing after four frames or more in the air, the louder the longer it took
================
*/
void XGSfxMaterialLanding(sSfxMaterial *pMat)
{
    if (pMat->airCount >= 4) {
        s32 vol;

        vol = (pMat->airCount * 128) / 40;
        if (vol > 128) {
            vol = 128;
        }

        vol += 127;

        XGSfxPlay3D(gXGSfxVar.vags[48], vol, 256, &gCycleVar.pCycles[pMat->owner]->pos,
                gCycleVar.pCycles[pMat->owner]->sfxScreen | 4, 10.0f);
        pMat->airCount = 0;
    }
}

/*
================
XGSfxMaterialUpdate

The work of each frame for the sound on the ground: only for the players and for a bike that the computer has taken over from one
================
*/
void XGSfxMaterialUpdate(sSfxMaterial *pMat)
{
    sCycle *pCycle = gCycleVar.pCycles[pMat->owner];

    if (gPauseMenuVar.mode == PAUSE_MENU_MODE_PAUSED) {
        XGSfxMaterialInit(pMat, pMat->owner, 1);
        return;
    }

    if (pCycle->type == CYCLE_TYPE_AI && !gAIClass.raceAIBikeDetails[pCycle->cycleNum].aiTakenControl) {
        return;
    }

    XGSfxMaterialGet(pMat, pCycle->control.material);

    pMat->vol = pMat->volMin + (pCycle->control.speed * pMat->volMul);
    if (pMat->vol > pMat->volMax) {
        pMat->vol = pMat->volMax;
    }

    if (pCycle->control.speed < 0.01f) {
        pMat->vol = 0;
    }

    pMat->pitch = pMat->pitchMin + (pCycle->control.speed * pMat->pitchMul);
    if (pMat->pitch > pMat->pitchMax) {
        pMat->pitch = pMat->pitchMax;
    }

    if (pMat->type == -1) {
        if (pMat->loopHandle != -1) {
            SfxStop(pMat->loopHandle);
            pMat->loopHandle = -1;
        }
    } else if (pMat->type != pMat->oldType) {
        if (pMat->loopHandle != -1) {
            SfxStop(pMat->loopHandle);
            pMat->loopHandle = -1;
        }

        pMat->loopHandle = XGSfxPlay3D(gXGSfxVar.vags[pMat->loopVag], pMat->vol, pMat->pitch, &pCycle->pos,
                pCycle->sfxScreen | 4, 10.0f);
    } else {
        if (pMat->loopHandle == -1) {
            pMat->loopHandle = XGSfxPlay3D(gXGSfxVar.vags[pMat->loopVag], pMat->vol, pMat->pitch, &pCycle->pos,
                    pCycle->sfxScreen | 4, 10.0f);
        } else {
            pMat->loopHandle = XGSfxPlay3D(pMat->loopHandle, pMat->vol, pMat->pitch, &pCycle->pos,
                    pCycle->sfxScreen | 8, 10.0f);
        }
    }

    pMat->oldType = pMat->type;
}

/*
================
XGSfxMaterialStop

Stops the sound that a cycle makes on the ground
================
*/
void XGSfxMaterialStop(sSfxMaterial *pSfxMat)
{
    if (pSfxMat->loopHandle != -1) {
        SfxStop(pSfxMat->loopHandle);
        pSfxMat->loopHandle = -1;
    }
}

/*
================
XGSfxMaterialStopAll

Stops the sounds that all cycles make on the ground
================
*/
void XGSfxMaterialStopAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->sfxMat.loopHandle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->sfxMat.loopHandle);
            gCycleVar.pCycles[ct]->sfxMat.loopHandle = -1;
        }
    }
}

/*
================
XGSfxScriptPlay

Lets the sound num of the level be heard; the sound itself is started by XGSfxTriggerPlay
================
*/
void XGSfxScriptPlay(s32 num)
{
    sSfxAmbient *pSfxAmbient = &gXGSfxVar.ambient[num];

    pSfxAmbient->scriptMode = 1;
}

/*
================
XGSfxScriptStop

Silences the sound num of the level
================
*/
void XGSfxScriptStop(s32 num)
{
    sSfxAmbient *pSfxAmbient = &gXGSfxVar.ambient[num];

    pSfxAmbient->scriptMode = 0;

    if (pSfxAmbient->active != -1) {
        SfxStop(pSfxAmbient->active);
        pSfxAmbient->active = -1;
    }
}

/*
================
XGSfxScriptPlayAt

As XGSfxScriptPlay, at a place given by the script
================
*/
void XGSfxScriptPlayAt(s32 num, f32 x, f32 y, f32 z)
{
    sSfxAmbient *pSfxAmbient = &gXGSfxVar.ambient[num];

    pSfxAmbient->scriptMode = 1;

    pSfxAmbient->pos.x = x;
    pSfxAmbient->pos.y = y;
    pSfxAmbient->pos.z = z;
}

/*
================
XGSfxScriptVol

Sets the volume of the sound num of the level
================
*/
void XGSfxScriptVol(s32 num, s32 vol)
{
    sSfxAmbient *pSfxAmbient = &gXGSfxVar.ambient[num];

    pSfxAmbient->sourceVol = vol;
}

/*
================
XGSfxScriptPitch

Sets the pitch of the sound num of the level
================
*/
void XGSfxScriptPitch(s32 num, s32 pitch)
{
    sSfxAmbient *pSfxAmbient = &gXGSfxVar.ambient[num];

    pSfxAmbient->sourcePitch = pitch;
}

/*
================
XGSfxScriptMasterVol

Sets the volume of all sounds
================
*/
void XGSfxScriptMasterVol(s32 vol)
{
    SfxSetVolume(vol);
}

/*
================
XGSfxScriptReverbVol

Lets the reverb go to reverbVol in small steps, which XGSfxReverbTask makes. Not with two players and not while the game starts
================
*/
void XGSfxScriptReverbVol(s32 reverbVol)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;

    if (gGameVar.numPlayers == 2) {
        return;
    }

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return;
    }

    pXGSfxVars->rvbLevel = reverbVol;
    if (pXGSfxVars->rvbCurLev == reverbVol) {
        return;
    }

    if (pXGSfxVars->rvbCurLev < reverbVol) {
        pXGSfxVars->rvbDir = 0;
    } else {
        pXGSfxVars->rvbDir = 1;
    }

    if (!(pXGSfxVars->rvbTask.flags & TASK_IN_LIST)) {
        pXGSfxVars->rvbTask.time = gGameVar.gameTimer.time + 50;
        TaskCachedInsert(&pXGSfxVars->rvbTask);
    }

    pXGSfxVars->rvbTaskValid = 1;
}

/*
================
XGSfxScriptReverbParams

Does nothing in this version
================
*/
void XGSfxScriptReverbParams(s32 type, s32 depth, s32 delay, s32 feedback)
{
}

/*
================
XGSfxScriptSetFade

Fades the volume of the sounds to vol. BUG: XGSfxFadeSet's last parameter is the present time, but it gets the duration once more
================
*/
void XGSfxScriptSetFade(s32 vol, s32 time)
{
    XGSfxFadeSet(time, vol, time);
}

/*
================
XGSfxSonicInit

Prepares the sonic boom of a cycle: the samples of the boom and of the wind behind it
================
*/
void XGSfxSonicInit(sSfxSonic *pSonic, s32 player)
{
    pSonic->boomVag = 51;
    pSonic->windVag = 52;
    pSonic->sonic = 0;
    pSonic->windHandle = -1;
    pSonic->windVol = 0;
    pSonic->timeToEnd = 0;
    pSonic->ended = 0;
    pSonic->parent = player;
}

/*
================
XGSfxSonicTerm

Ends the sonic boom of a cycle at once. If it was that of the only player, the other sounds and the music are back at full volume
================
*/
void XGSfxSonicTerm(sSfxSonic *pSonic)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;

    if (!pSonic->sonic) {
        return;
    }

    if (gGameVar.numPlayers == 1 && (gCycleVar.pCycles[pSonic->parent]->type == CYCLE_TYPE_PLAYER1
            || gAIClass.raceAIBikeDetails[pSonic->parent].aiTakenControl)) {
        gSfxVar.fade2MasterVol = 1024;
        pXGSfxVars->sonicFadeTarget = 1024;
        pXGSfxVars->sonicOldFadeTarget = 1024;
        pXGSfxVars->sonicFadeMasterVol = 1024;
        pXGSfxVars->sonicOldFadeMasterVol = 1024;
        pXGSfxVars->sonicFadeTime = 0;
        pXGSfxVars->sonicFadeMode = 0;
        pXGSfxVars->sonicFadeStep = 0;
        SfxSetVolume(gSfxVar.bMasterVolReal);

        if (pXGSfxVars->sonicFadeTask.flags & TASK_IN_LIST) {
            TaskDelete(&pXGSfxVars->sonicFadeTask);
        }

        pXGMusicVars->fade2MasterVol = 1024;
        pXGMusicVars->sonicFadeTarget = 1024;
        pXGMusicVars->sonicOldFadeTarget = 1024;
        pXGMusicVars->sonicFadeMasterVol = 1024;
        pXGMusicVars->sonicOldFadeMasterVol = 1024;
        pXGMusicVars->sonicFadeTime = 0;
        pXGMusicVars->sonicFadeMode = 0;
        pXGMusicVars->sonicFadeStep = 0;
        XGMusicSetVol(pXGMusicVars->userVol);
        XGMusicSetVolMix(gSfxVar.bMasterVolReal, 0);

        if (pXGMusicVars->sonicFadeTask.flags & TASK_IN_LIST) {
            TaskDelete(&pXGMusicVars->sonicFadeTask);
        }
    }

    if (pSonic->windHandle != -1) {
        SfxStop(pSonic->windHandle);
        pSonic->windHandle = -1;
    }

    pSonic->timeToEnd = 0;
    pSonic->ended = 0;
    pSonic->sonic = 0;
    pSonic->windVol = 0;
}

/*
================
XGSfxSonicTermAll

Ends the sonic booms of all cycles
================
*/
void XGSfxSonicTermAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        XGSfxSonicTerm(&gCycleVar.pCycles[ct]->sfxSonic);
    }
}

/*
================
XGSfxSonicStart

A cycle breaks the sound barrier, once in its life: plays the boom, turns down the other sounds and the music for the only player, or with two
players this one's engine, and shows the effect on the screen. For the computer's cycles it is only a sound in the distance. The wind comes 1.5
seconds later, and all ends after 5
================
*/
void XGSfxSonicStart(sSfxSonic *pSonic, tTime time)
{
    if (pSonic->ended) {
        return;
    }

    if (pSonic->sonic) {
        return;
    }

    if (gGameVar.numPlayers == 1 && gCycleVar.pCycles[pSonic->parent]->type == CYCLE_TYPE_PLAYER1) {
        pSonic->sonic = 1;
        SfxPlay(gXGSfxVar.vags[pSonic->boomVag], 255, 15, 15, 256, 0x8000, 1);
        XGSfxSonicFadeSet(1000, 0, time);
        XGMusicSonicFadeSet(1000, 0, time);
        pSonic->windStart = time + 1500;
        gXGSfxVar.sonic = 1;
        gXGSfxVar.sonicWindHandle = -1;
        VfxScreenFXInit(2, gCycleVar.pCycles[pSonic->parent]->type, 6.0f);
    } else if (gGameVar.numPlayers == 2 && gCycleVar.pCycles[pSonic->parent]->type < CYCLE_TYPE_AI) {
        pSonic->sonic = 1;
        SfxPlay(gXGSfxVar.vags[pSonic->boomVag], 255, 15, 15, 256, 0x8000, 1);
        pSonic->windStart = time + 1500;
        VfxScreenFXInit(2, gCycleVar.pCycles[pSonic->parent]->type, 6.0f);
        gCycleVar.pCycles[pSonic->parent]->sfxEngine.sonicFadeTarget = 0;
    } else {
        pSonic->sonic = 1;
        XGSfxPlay3D(gXGSfxVar.vags[pSonic->boomVag], 255, 256, &gCycleVar.pCycles[pSonic->parent]->pos, 4, 50.0f);
    }

    pSonic->timeToEnd = time + 5000;
}

/*
================
XGSfxSonicEnd

Lets the wind behind a sonic boom fade out, and what was turned down come back
================
*/
void XGSfxSonicEnd(sSfxSonic *pSonic, tTime time)
{
    if (pSonic->sonic != 1) {
        return;
    }

    if (gGameVar.numPlayers == 1 && (gCycleVar.pCycles[pSonic->parent]->type == CYCLE_TYPE_PLAYER1
            || gAIClass.raceAIBikeDetails[pSonic->parent].aiTakenControl)) {
        pSonic->sonic = 2;
        XGSfxSonicFadeSet(1000, 1024, time);
        XGMusicSonicFadeSet(1000, 1024, time);
        gXGSfxVar.sonic = 2;
    } else if (gGameVar.numPlayers == 2 && (gCycleVar.pCycles[pSonic->parent]->type < CYCLE_TYPE_AI
            || gAIClass.raceAIBikeDetails[pSonic->parent].aiTakenControl)) {
        pSonic->sonic = 2;
        gCycleVar.pCycles[pSonic->parent]->sfxEngine.sonicFadeTarget = 1024;
    } else {
        pSonic->sonic = 2;
    }
}

/*
================
XGSfxSonicUpdate

The work of each frame for a sonic boom: the wind grows, and at the end it fades out
================
*/
void XGSfxSonicUpdate(sSfxSonic *pSonic, tTime time)
{
    if (pSonic->sonic == 1) {
        if (time > pSonic->windStart) {
            if (pSonic->windHandle == -1) {
                pSonic->windHandle = SfxPlay(gXGSfxVar.vags[pSonic->windVag], pSonic->windVol, 15, 15, 256, 0x8000, 1);
            } else {
                SfxEffectVol(pSonic->windHandle, pSonic->windVol);
            }

            if (gCycleVar.pCycles[pSonic->parent]->type < CYCLE_TYPE_AI) {
                gXGSfxVar.sonicWindHandle = pSonic->windHandle;
            }

            if (pSonic->windVol < 210) {
                pSonic->windVol += 3;
                if (pSonic->windVol >= 210) {
                    pSonic->windVol = 210;
                }
            }
        }

        if (time > pSonic->timeToEnd) {
            XGSfxSonicEnd(pSonic, time);
            pSonic->ended = 1;
            return;
        }
    }

    if (pSonic->sonic == 2) {
        if (pSonic->windVol > 0) {
            pSonic->windVol -= 3;
            if (pSonic->windVol <= 0) {
                pSonic->windVol = 0;
            }

            if (pSonic->windHandle != -1) {
                SfxEffectVol(pSonic->windHandle, pSonic->windVol);
            }
        } else {
            if (pSonic->windHandle != -1) {
                SfxStop(pSonic->windHandle);
                pSonic->windHandle = -1;
            }

            pSonic->sonic = 0;

            if (gGameVar.numPlayers == 1 && gCycleVar.pCycles[pSonic->parent]->type < CYCLE_TYPE_AI) {
                gXGSfxVar.sonic = 0;
            }
        }
    }
}

/*
================
XGSfxSonicFadeSet

As XGSfxFadeSet, for the second volume, which the sonic boom turns down
================
*/
void XGSfxSonicFadeSet(s32 duration, s32 targetVol, tTime time)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    sSfxClass *pSfxVars = &gSfxVar;
    s32 steps;
    s32 diff;

    pXGSfxVars->sonicFadeTime = time + duration;
    pXGSfxVars->sonicFadeTarget = targetVol;

    diff = targetVol - pSfxVars->fade2MasterVol;
    if (diff < 0) {
        pXGSfxVars->sonicFadeMode = 1;
    } else if (diff > 0) {
        pXGSfxVars->sonicFadeMode = 2;
    } else {
        return;
    }

    steps = duration / 60;
    if (!steps) {
        steps = 1;
    }

    pXGSfxVars->sonicFadeStep = ABS(diff) / steps;

    if (pXGSfxVars->sonicOldFadeTarget != pSfxVars->fade2MasterVol) {
        s32 range;
        s32 percent;

        range = ABS(pXGSfxVars->sonicOldFadeMasterVol - pXGSfxVars->sonicOldFadeTarget);

        percent = (ABS(pXGSfxVars->sonicOldFadeTarget - pSfxVars->fade2MasterVol) * 100) / range;
        percent = 100 - percent;

        duration = (duration * percent) / 100;

        if (duration < 60) {
            return;
        }

        pXGSfxVars->sonicFadeTime = pXGSfxVars->sonicFadeTask.time + duration;
        pXGSfxVars->sonicFadeStep = pXGSfxVars->sonicOldFadeStep;
    } else {
        if (pXGSfxVars->sonicFadeTask.flags & TASK_IN_LIST) {
            pXGSfxVars->sonicFadeTime = pXGSfxVars->sonicFadeTask.time + duration;
        } else {
            pXGSfxVars->sonicFadeTask.time = time + 60;
            TaskCachedInsert(&pXGSfxVars->sonicFadeTask);
        }
    }

    pXGSfxVars->sonicOldFadeTarget = pXGSfxVars->sonicFadeTarget;
    pXGSfxVars->sonicOldFadeMasterVol = pSfxVars->fade2MasterVol;
    pXGSfxVars->sonicOldFadeStep = pXGSfxVars->sonicFadeStep;
    pXGSfxVars->sonicOldFadeTime = time;
}

/*
================
XGSfxSonicFadeTask

As XGSfxFadeTask, for the second volume, which the sonic boom turns down
================
*/
void XGSfxSonicFadeTask(s32 nothing, tTime time)
{
    sXGSfxClass *pXGSfxVars = &gXGSfxVar;
    sSfxClass *pSfxVars = &gSfxVar;

    if (time >= pXGSfxVars->sonicFadeTime) {
        pSfxVars->fade2MasterVol = pXGSfxVars->sonicFadeTarget;
        pXGSfxVars->sonicOldFadeTarget = pXGSfxVars->sonicFadeTarget;
        pXGSfxVars->sonicOldFadeMasterVol = pXGSfxVars->sonicFadeTarget;

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
        return;
    }

    if (pXGSfxVars->sonicFadeMode == 1) {
        pSfxVars->fade2MasterVol -= pXGSfxVars->sonicFadeStep;
        if (pSfxVars->fade2MasterVol < pXGSfxVars->sonicFadeTarget) {
            pSfxVars->fade2MasterVol = pXGSfxVars->sonicFadeTarget;
        }

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
    }

    if (pXGSfxVars->sonicFadeMode == 2) {
        pSfxVars->fade2MasterVol += pXGSfxVars->sonicFadeStep;
        if (pSfxVars->fade2MasterVol > pXGSfxVars->sonicFadeTarget) {
            pSfxVars->fade2MasterVol = pXGSfxVars->sonicFadeTarget;
        }

        SfxSetVolume(pSfxVars->bMasterVolReal);
        XGMusicSetVolMix(pSfxVars->bMasterVolReal, 0);
    }

    pXGSfxVars->sonicFadeTask.time = time + 60;
    TaskCachedInsert(&pXGSfxVars->sonicFadeTask);
}

/*
================
XGSfxShieldCallBack

Called when a sound has ended: if it was the voice that says that the shield is full, it may come again
================
*/
static void XGSfxShieldCallBack(s16 playId)
{
    if (playId == gXGSfxVar.shieldCallbackPlayId[0]) {
        gXGSfxVar.shieldHandle[0] = 0;
        gXGSfxVar.shieldCallbackPlayId[0] = -1;
    } else if (playId == gXGSfxVar.shieldCallbackPlayId[1]) {
        gXGSfxVar.shieldHandle[1] = 0;
        gXGSfxVar.shieldCallbackPlayId[1] = -1;
    }
}

/*
================
XGSfxAmmoCallBack

Called when a sound has ended: if it was the voice that says that the ammunition is full, it may come again
================
*/
static void XGSfxAmmoCallBack(s16 playId)
{
    if (playId == gXGSfxVar.ammoCallbackPlayId[0]) {
        gXGSfxVar.ammoHandle[0] = 0;
        gXGSfxVar.ammoCallbackPlayId[0] = -1;
    } else if (playId == gXGSfxVar.ammoCallbackPlayId[1]) {
        gXGSfxVar.ammoHandle[1] = 0;
        gXGSfxVar.ammoCallbackPlayId[1] = -1;
    }
}

/*
================
XGSfxBoostInit

Prepares the sound of a cycle's boost
================
*/
void XGSfxBoostInit(sSfxBoost *pBoost, s32 player)
{
    pBoost->parent = player;
    pBoost->handle = -1;
    pBoost->mode = 0;
    pBoost->pitch = 256;
}

/*
================
XGSfxBoost

The work of each frame for a player's boost: starts its sound, lets the pitch follow the speed, and plays another at its end
================
*/
void XGSfxBoost(sSfxBoost *pBoost)
{
    sCycle *pCycle = gCycleVar.pCycles[pBoost->parent];
    s32 oldBoostMode = pBoost->mode;

    if (pCycle->type == CYCLE_TYPE_AI) {
        if (pBoost->handle != -1) {
            SfxStop(pBoost->handle);
            pBoost->handle = -1;
        }
        return;
    }

    if (pCycle->control.boost != 0.0f) {
        pBoost->mode = 1;
    } else {
        pBoost->mode = 0;
    }

    if (pBoost->mode == 1 && oldBoostMode == 0) {
        pBoost->handle = XGSfxPlay3D(gXGSfxVar.vags[56], 255, 256, &pCycle->pos, pCycle->sfxScreen | 4, 14.0f);
    } else if (pBoost->mode == 0 && oldBoostMode == 1) {
        if (pBoost->handle != -1) {
            SfxStop(pBoost->handle);
            pBoost->handle = -1;
        }

        XGSfxPlay3D(gXGSfxVar.vags[57], 255, 256, &pCycle->pos, pCycle->sfxScreen | 4, 14.0f);
    } else if (pBoost->mode == 1) {
        pBoost->pitch = pCycle->control.speed * 30.0f + 192.0f;

        if (pBoost->handle == -1) {
            pBoost->handle = XGSfxPlay3D(gXGSfxVar.vags[56], 255, pBoost->pitch, &pCycle->pos,
                    pCycle->sfxScreen | 4, 14.0f);
        } else {
            pBoost->handle = XGSfxPlay3D(pBoost->handle, 255, pBoost->pitch, &pCycle->pos,
                    pCycle->sfxScreen | 8, 14.0f);
        }
    }
}

/*
================
XGSfxBoostStop

Stops the sound of a boost
================
*/
void XGSfxBoostStop(sSfxBoost *pBoost)
{
    if (pBoost->handle != -1) {
        SfxStop(pBoost->handle);
        pBoost->handle = -1;
    }
}

/*
================
XGSfxBoostTermAll

Stops the sounds of all boosts
================
*/
void XGSfxBoostTermAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->sfxBoost.handle != -1) {
            SfxStop(gCycleVar.pCycles[ct]->sfxBoost.handle);
            gCycleVar.pCycles[ct]->sfxBoost.handle = -1;
        }
    }
}

/*
================
XGSfxExplodeInit

Prepares the sound of a cycle's explosion, one for each player
================
*/
void XGSfxExplodeInit(sSfxExplode *pExplode, s32 player)
{
    s32 handles;

    for (handles = 0; handles < gGameVar.numPlayers; handles++) {
        pExplode->handle[handles] = -1;
    }

    pExplode->parent = player;
    pExplode->pitch = 256;
}

/*
================
XGSfxExplodeNow

Plays the explosion of a cycle, as each player hears it
================
*/
void XGSfxExplodeNow(sSfxExplode *pExplode)
{
    s32 ct;

    for (ct = 0; ct < gGameVar.numPlayers; ct++) {
        pExplode->handle[ct] = XGSfxPlay3D(gXGSfxVar.vags[22], 255, 256, &gCycleVar.pCycles[pExplode->parent]->pos,
                gCycleVar.pCycles[ct]->sfxScreen | 0x44, 180.0f);
    }
}

/*
================
XGSfxExplodeUpdate

The work of each frame for an explosion: its sound follows the cycle
================
*/
void XGSfxExplodeUpdate(sSfxExplode *pExplode)
{
    s32 ct;

    for (ct = 0; ct < gGameVar.numPlayers; ct++) {
        if (pExplode->handle[ct] >= 0) {
            pExplode->handle[ct] = XGSfxPlay3D(pExplode->handle[ct], 255, 256, &gCycleVar.pCycles[pExplode->parent]->pos,
                    gCycleVar.pCycles[ct]->sfxScreen | 0x48, 180.0f);
        }
    }
}

/*
================
XGSfxExplodeStop

Stops the sound of an explosion
================
*/
void XGSfxExplodeStop(sSfxExplode *pExplode)
{
    s32 ct;

    for (ct = 0; ct < gGameVar.numPlayers; ct++) {
        if (pExplode->handle[ct] >= 0) {
            SfxStop(pExplode->handle[ct]);
            pExplode->handle[ct] = -1;
        }
    }
}

/*
================
XGSfxExplodeTermAll

Stops the explosion sounds of all cycles
================
*/
void XGSfxExplodeTermAll(void)
{
    s32 ct;
    s32 handles;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        for (handles = 0; handles < gGameVar.numPlayers; handles++) {
            if (gCycleVar.pCycles[ct]->sfxExplode.handle[handles] != -1) {
                SfxStop(gCycleVar.pCycles[ct]->sfxExplode.handle[handles]);
                gCycleVar.pCycles[ct]->sfxExplode.handle[handles] = -1;
            }
        }
    }
}

/*
================
XGSfxSkidInit

Notes that no skid of a cycle is heard
================
*/
void XGSfxSkidInit(s32 player)
{
    gCycleVar.pCycles[player]->sfxSkid = -1;
}

/*
================
XGSfxSkid

The work of each frame for a player's skid: starts its sound, keeps it with the cycle, and stops it
================
*/
void XGSfxSkid(s32 player)
{
    sCycle *pCycle = gCycleVar.pCycles[player];

    if (pCycle->type == CYCLE_TYPE_AI) {
        return;
    }

    if (!pCycle->skidding) {
        if (pCycle->sfxSkid != -1) {
            SfxStop(pCycle->sfxSkid);
            pCycle->sfxSkid = -1;
        }
    } else {
        if (pCycle->sfxSkid == -1) {
            pCycle->sfxSkid = XGSfxPlay3D(gXGSfxVar.vags[58], 255, 256, &pCycle->pos, 0x2004, 14.0f);
        } else {
            pCycle->sfxSkid = XGSfxPlay3D(pCycle->sfxSkid, 255, 256, &pCycle->pos, 0x2008, 14.0f);
        }
    }
}

/*
================
XGSfxSkidStop

Stops the sound of a skid
================
*/
void XGSfxSkidStop(s32 *pHandle)
{
    if (*pHandle != -1) {
        SfxStop(*pHandle);
        *pHandle = -1;
    }
}

/*
================
XGSfxSkidTermAll

Stops the sounds of all skids
================
*/
void XGSfxSkidTermAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->sfxSkid != -1) {
            SfxStop(gCycleVar.pCycles[ct]->sfxSkid);
            gCycleVar.pCycles[ct]->sfxSkid = -1;
        }
    }
}

/*
================
XGSfxRecharge

The work of each frame while a player's cycle recharges its ammunition or shield: a sound that goes on, and a voice when one of them is full
================
*/
void XGSfxRecharge(void *pData)
{
    sCycle *pCycle = (sCycle *) pData;
    s32 status = 0;
    s32 LRPan = 15;

    if (pCycle->type == CYCLE_TYPE_AI) {
        return;
    }

    if (gAIClass.raceAIBikeDetails[pCycle->cycleNum].aiTakenControl == 2) {
        if (pCycle->rechargeHandle != -1) {
            SfxStop(pCycle->rechargeHandle);
            pCycle->rechargeHandle = -1;
        }
        return;
    }

    // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
    if (!gHudVar.bEnabled) {
        return;
    }

    if (gGameVar.numPlayers == 1) {
        LRPan = 15;
    } else {
        if (pCycle->sfxScreen) {
            LRPan = 22;
        } else {
            LRPan = 7;
        }
    }

    if (pCycle->rechargeAmmo > 0) {
        status = 1;
        if (pCycle->rechargeHandle == -1) {
            pCycle->rechargeHandle = SfxPlay(gXGSfxVar.vags[53], 255, LRPan, 15, 196, 0, 0);
        }

        if (pCycle->ammo == pCycle->ammoMax && gXGSfxVar.ammoHandle[pCycle->sfxScreen] == 1) {
            gXGSfxVar.ammoHandle[pCycle->sfxScreen] = 2;
            SfxSetCallBack(XGSfxAmmoCallBack);
            gXGSfxVar.ammoCallbackPlayId[pCycle->sfxScreen] = SfxPlay(gXGSfxVar.vags[40], 255, LRPan, 15, 256,
                    0x28800, 0);
        }
    }

    if (pCycle->rechargeShield > 0) {
        status = 1;
        if (pCycle->rechargeHandle == -1) {
            pCycle->rechargeHandle = SfxPlay(gXGSfxVar.vags[53], 255, LRPan, 15, 256, 0, 0);
        }

        if (pCycle->shield == pCycle->shieldMax && gXGSfxVar.shieldHandle[pCycle->sfxScreen] == 1) {
            gXGSfxVar.shieldHandle[pCycle->sfxScreen] = 2;
            SfxSetCallBack(XGSfxShieldCallBack);
            gXGSfxVar.shieldCallbackPlayId[pCycle->sfxScreen] = SfxPlay(gXGSfxVar.vags[34], 255, LRPan, 15, 256,
                    0x28800, 0);
        }
    }

    if (!status) {
        if (pCycle->rechargeHandle != -1) {
            SfxStop(pCycle->rechargeHandle);
            pCycle->rechargeHandle = -1;
        }
    }
}

/*
================
XGSfxRechargeStopAll

Stops the sounds of recharging of all players
================
*/
void XGSfxRechargeStopAll(void)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (gCycleVar.pCycles[ct]->type < CYCLE_TYPE_AI) {
            if (gCycleVar.pCycles[ct]->rechargeHandle != -1) {
                SfxStop(gCycleVar.pCycles[ct]->rechargeHandle);
                gCycleVar.pCycles[ct]->rechargeHandle = -1;
            }
        }
    }
}

/*
================
XGSfxAirbrakeSet

An airbrake comes on, with 1 or 2 for which, or goes off again, with 4 or 8. The engine is heard at three quarters of its volume with one, and at
half with both
================
*/
void XGSfxAirbrakeSet(sEngineParams *pEngine, s32 which)
{
    s32 destModify = 1024;

    if (which == 4) {
        pEngine->airVolMode &= ~1;
    } else if (which == 8) {
        pEngine->airVolMode &= ~2;
    } else {
        pEngine->airVolMode |= which;
    }

    if ((pEngine->airVolMode & 3) == 3) {
        destModify = 512;
    } else if (pEngine->airVolMode & 3) {
        destModify = 768;
    }

    pEngine->airVolFactor = destModify;
}

/*
================
XGSfxAmmoExhausted

The voice that says that the ammunition is gone, at most every 3 seconds for a screen
================
*/
void XGSfxAmmoExhausted(s32 owner, s32 time)
{
    s32 LRPan;

    // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
    if (gCycleVar.pCycles[owner]->type == CYCLE_TYPE_AI || !gHudVar.bEnabled) {
        return;
    }

    if (gGameVar.numPlayers == 1) {
        LRPan = 15;
    } else {
        if (gCycleVar.pCycles[owner]->sfxScreen) {
            LRPan = 22;
        } else {
            LRPan = 7;
        }
    }

    if (time > gXGSfxVar.ammoExhaustedTime[gCycleVar.pCycles[owner]->sfxScreen]) {
        gXGSfxVar.ammoExhaustedTime[gCycleVar.pCycles[owner]->sfxScreen] = time + 3000;
        SfxPlay(gXGSfxVar.vags[25], 255, LRPan, 15, 256, 0x28000, 0);
    }
}

/*
================
XGSfxLastLap

The voice that announces the last lap, once for a screen
================
*/
void XGSfxLastLap(s32 owner)
{
    // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
    if (gCycleVar.pCycles[owner]->type == CYCLE_TYPE_AI || !gHudVar.bEnabled) {
        return;
    }

    if (!gXGSfxVar.finalLapHandle[gCycleVar.pCycles[owner]->sfxScreen]) {
        s32 LRPan;

        if (gGameVar.numPlayers == 1) {
            LRPan = 15;
        } else {
            if (gCycleVar.pCycles[owner]->sfxScreen) {
                LRPan = 22;
            } else {
                LRPan = 7;
            }
        }

        gXGSfxVar.finalLapHandle[gCycleVar.pCycles[owner]->sfxScreen] = 1;
        SfxPlay(gXGSfxVar.vags[42], 255, LRPan, 15, 256, 0x28000, 0);
    }
}

/*
================
XGSfxIon

Plays sample 43 once for a screen, like the voice of XGSfxLastLap. The game calls it when it works out the turbo at the start
================
*/
void XGSfxIon(s32 owner)
{
    // BUG: bEnabled has a value for each screen; without an index this is its address, which is never 0
    if (gCycleVar.pCycles[owner]->type == CYCLE_TYPE_AI || !gHudVar.bEnabled) {
        return;
    }

    if (!gXGSfxVar.ionHandle[gCycleVar.pCycles[owner]->sfxScreen]) {
        s32 LRPan;

        if (gGameVar.numPlayers == 1) {
            LRPan = 15;
        } else {
            if (gCycleVar.pCycles[owner]->sfxScreen) {
                LRPan = 22;
            } else {
                LRPan = 7;
            }
        }

        gXGSfxVar.ionHandle[gCycleVar.pCycles[owner]->sfxScreen] = 1;
        SfxPlay(gXGSfxVar.vags[43], 255, LRPan, 15, 256, 0x28000, 0);
    }
}

/*
================
XGSfxDebug

Does nothing in this version
================
*/
void XGSfxDebug(s32 yPos)
{
}

/*
================
XGSfxDebugEngines

Does nothing in this version
================
*/
void XGSfxDebugEngines(void)
{
}

/*
================
XGSfxEditor

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditor(void)
{
}

/*
================
XGSfxEditorRender

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditorRender(void)
{
}

/*
================
XGSfxEditorCopyEngine

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditorCopyEngine(sEngineParams *pDst, sEngineParams *pSrc)
{
}

/*
================
XGSfxEditorLoadVags

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditorLoadVags(void)
{
}

/*
================
XGSfxEditorLoadEfx

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditorLoadEfx(void)
{
}

/*
================
XGSfxEditorFileSave

Does nothing in this version: the editor for sounds is not part of it
================
*/
void XGSfxEditorFileSave(void)
{
}

/*
================
XGSfxDrawLine2D

Does nothing in this version: the drawing of a line for the sound editor is not part of it
================
*/
void XGSfxDrawLine2D(s32 x1, s32 y1, s32 x2, s32 y2, u8 r, u8 g, u8 b, s32 otz)
{
}

/*
================
XGSfxTest

Does nothing in this version: the test of the sounds is not part of it
================
*/
void XGSfxTest(void)
{
}

/*
================
XGSfxReverbTest

Does nothing in this version: the test of the reverb is not part of it
================
*/
void XGSfxReverbTest(void)
{
}

/*
================
XGSfxDebugInfo

Does nothing in this version: the display of the state of the sounds is not part of it
================
*/
void XGSfxDebugInfo(void)
{
}
