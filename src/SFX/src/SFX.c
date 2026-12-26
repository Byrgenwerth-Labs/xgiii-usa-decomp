// SFX.c -- the sound library: samples in the memory of the sound processor (SPU2), its 48 voices, volumes, reverb, and the commands sent to it

#include "common.h"

static void SetEffectVolume(s16 wPlayId);
static void SetMonoVolume(s16 wPlayId);
static void SetStereoVolume(s16 wPlayId);
static s32 Big2Little(s32 dwNum);
static s16 GetFreePlayId(void);
static s16 GetFreeVoice(s16 inputPlayId, s32 whichVoice);
static void SfxStopVoice(s16 wVoiceId);
static void SfxGetLoopAddress(s32 wSampleId, char *pMem);

u8 pbStereoLookup[] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 155, 143, 131, 119, 107,
    95, 83, 71, 60, 48, 35, 23, 12, 0
};
u8 pbRearLookup[] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 167, 155, 155, 143, 143,
    131, 131, 119, 119, 107, 107, 95, 95, 83
};
sSfxClass gSfxVar;
void (*DoCallBack)(s16 wPlayId);
void (*DoEOTCallBack)();
u32 gIOPBatchBuffer;
u32 gIOPBatchReturns;
u32 gIOPBatchFadeBuffer;
u32 gEEBatchReturnBuffer[768];

/*
================
SfxInit

Starts the sound library: reserves the memory of the I/O processor for the batches of commands and their results, and resets everything else.
Returns 0
================
*/
s32 SfxInit(s32 mode)
{
    sceSifInitIopHeap();

    gIOPBatchBuffer = (u32) sceSifAllocIopHeap(768);
    gIOPBatchReturns = (u32) sceSifAllocIopHeap(768);

    SfxReInit(mode);

    return 0;
}

/*
================
SfxReInit

Forgets all samples, voices and sounds, sets the full volume and how sounds are placed, see SfxSetMode, and sets up the reverb
================
*/
void SfxReInit(s32 mode)
{
    s32 wSampleId;
    sSfxClass *pSfxVar = &gSfxVar;

    for (wSampleId = 0; wSampleId < 140; wSampleId++) {
        pSfxVar->effectList[wSampleId].dwAddr = 0;
        pSfxVar->effectList[wSampleId].dwSize = 0;
        pSfxVar->effectList[wSampleId].dwImgAddr = 0;
        pSfxVar->effectList[wSampleId].dwImgSize = 0;
        pSfxVar->effectList[wSampleId].dwLoop = 0;
        pSfxVar->effectList[wSampleId].dwLoopAddr = 0;
    }

    for (wSampleId = 0; wSampleId < 48; wSampleId++) {
        pSfxVar->voiceList[wSampleId].wFlags = 0;
        pSfxVar->voiceList[wSampleId].wDelay = 0;
        pSfxVar->voiceList[wSampleId].bVolChanged = 0;
        pSfxVar->voiceList[wSampleId].bPitchChanged = 0;
        pSfxVar->voiceList[wSampleId].bStopNow = 0;
        pSfxVar->voiceList[wSampleId].dwADSRFadeWait = 0;

        pSfxVar->voiceList[wSampleId].dwStoreAddress = 0;
        pSfxVar->voiceList[wSampleId].dwStoreLoopAddress = 0;
        pSfxVar->voiceList[wSampleId].wPlayId = -1;
        pSfxVar->voiceList[wSampleId].dwSampleId = -1;

        pSfxVar->voiceList[wSampleId].dwDry = 0;

        pSfxVar->voiceList[wSampleId].dwNewLoopAddress = 0;
        pSfxVar->voiceList[wSampleId].dwNewLoopRange = 0;
        pSfxVar->voiceList[wSampleId].dwNewLoopMode = 0;

        pSfxVar->playList[wSampleId].wControlFlags = 0;
        pSfxVar->playList[wSampleId].bVoice1 = -1;
        pSfxVar->playList[wSampleId].bVoice2 = -1;
    }

    pSfxVar->bCallBackOn = 0;
    pSfxVar->bInitOk = 1;
    pSfxVar->mode = mode;
    pSfxVar->bReverbInit = 0;
    pSfxVar->bMasterVol = 255;
    pSfxVar->bMasterVolReal = 255;
    pSfxVar->fadeMasterVol = 1024;
    pSfxVar->fade2MasterVol = 1024;
    pSfxVar->bReverbOn = 0;

    pSfxVar->startOfGenericAddr = 0;
    pSfxVar->endOfGenericAddr = 0;
    pSfxVar->endOfAmbientAddr = 0;
    pSfxVar->firstAmbientIndex = 0;
    pSfxVar->lastAmbientIndex = 0;
    pSfxVar->dontStopSfxVoiceId = -1;

    pSfxVar->core0Dry = 0;
    pSfxVar->core1Dry = 0;

    pSfxVar->SPUCurrentAddr = 0x5010;

    SfxInitReverb();
}

/*
================
SfxInitFirst

Starts Sony's sound driver on the I/O processor, sets the volume of both cores to full, and prepares the memory of the I/O processor. Returns 0, or
-1 after an error
================
*/
s32 SfxInitFirst(void)
{
    if (sceSdRemoteInit() == -1) {
        return -1;
    }

    if (sceSdRemote(1, rSdInit, 0) == -1) {
        return -1;
    }

    sceSdRemote(1, rSdSetCoreAttr, SD_C_SPDIF_MODE, SD_SPDIF_MEDIA_DVD);

    sceSdRemote(1, rSdSetParam, SD_P_MVOLL | SD_CORE_0, 0x3FFF);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLR | SD_CORE_0, 0x3FFF);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLL | SD_CORE_1, 0x3FFF);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLR | SD_CORE_1, 0x3FFF);

    if (sceSifInitIopHeap() < 0) {
        return -1;
    }

    return 0;
}

/*
================
SfxInitReverb

Turns on the reverb of both cores, silent for now, and sends the voices 0 to 21 of each into it
================
*/
void SfxInitReverb(void)
{
    sSfxClass *pSfxVar = &gSfxVar;
    sceSdEffectAttr reverbAttr;
    s32 flags;

    sceSdRemote(1, rSdSetAddr, SD_A_EEA | SD_CORE_0, 0x1DFFFF);
    sceSdRemote(1, rSdSetAddr, SD_A_EEA | SD_CORE_1, 0x1FFFFF);

    pSfxVar->bReverbInit = 1;
    pSfxVar->bReverbOn = 1;
    pSfxVar->bReverbVol = 0;
    pSfxVar->bReverbVolChanged = 0;
    pSfxVar->reverbCall = 0;
    pSfxVar->reverbSecond = 0;
    pSfxVar->reverbNewMode = 1;

    reverbAttr.core = 0;
    reverbAttr.mode = 1;
    reverbAttr.depth_L = 0;
    reverbAttr.depth_R = 0;
    reverbAttr.delay = 0;
    reverbAttr.feedback = 0;

    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_0, &reverbAttr);
    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_1, &reverbAttr);

    sceSdRemote(1, rSdClearEffectWorkArea, SD_CORE_0, 0, reverbAttr.mode);
    sceSdRemote(1, rSdClearEffectWorkArea, SD_CORE_1, 0, reverbAttr.mode);

    sceSdRemote(1, rSdSetCoreAttr, SD_C_EFFECT_ENABLE | SD_CORE_0, 1);
    sceSdRemote(1, rSdSetCoreAttr, SD_C_EFFECT_ENABLE | SD_CORE_1, 1);

    sceSdRemote(1, rSdSetParam, SD_P_EVOLL | SD_CORE_0, 0);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLR | SD_CORE_0, 0);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLL | SD_CORE_1, 0);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLR | SD_CORE_1, 0);

    flags = 0x3FFFFF;

    pSfxVar->core0Dry = flags;
    pSfxVar->core1Dry = flags;

    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXEL | SD_CORE_0, flags);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXER | SD_CORE_0, flags);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXEL | SD_CORE_1, flags);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXER | SD_CORE_1, flags);
}

/*
================
SfxSetReverbVol

Sets the volume of the reverb, 127 at most. The next batch sends it
================
*/
void SfxSetReverbVol(u8 bVol)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (bVol > 127) {
        bVol = 127;
    }

    pSfxVar->bReverbVol = bVol;
    pSfxVar->bReverbVolChanged = 1;
}

/*
================
SfxSetReverbAttr

Sets the kind of reverb of both cores, and its volume. 0x100 in the mode has its memory cleared
================
*/
void SfxSetReverbAttr(sceSdEffectAttr *pAttr, s32 vol)
{
    sSfxClass *pSfxVar = &gSfxVar;

    pSfxVar->bReverbVol = vol;

    pSfxVar->reverbAttr.mode = pAttr->mode | 0x100;
    pSfxVar->reverbAttr.depth_L = pAttr->depth_L;
    pSfxVar->reverbAttr.depth_R = pAttr->depth_R;
    pSfxVar->reverbAttr.delay = pAttr->delay;
    pSfxVar->reverbAttr.feedback = pAttr->feedback;

    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_0, pSfxVar->reverbAttr);
    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_1, pSfxVar->reverbAttr);

    SfxSetReverbVol(pSfxVar->bReverbVol);
}

/*
================
SfxMuteCores

Mutes both cores of the sound processor when mode is 0, and sets them to full volume otherwise
================
*/
void SfxMuteCores(s32 mode)
{
    s32 vol;

    if (mode == 0) {
        vol = 0;
    } else {
        vol = 0x3FFF;
    }

    sceSdRemote(1, rSdSetParam, SD_P_MVOLL | SD_CORE_0, vol);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLR | SD_CORE_0, vol);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLL | SD_CORE_1, vol);
    sceSdRemote(1, rSdSetParam, SD_P_MVOLR | SD_CORE_1, vol);
}

/*
================
SfxSetVolume

Sets the volume of all effects, 0 to 255. What is heard is that times the two fades, for which 1024 is full. The next batch sends it
================
*/
void SfxSetVolume(u8 bVolume)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 tempVol;

    tempVol = bVolume * pSfxVar->fade2MasterVol / 1024;
    pSfxVar->bMasterVol = tempVol * pSfxVar->fadeMasterVol / 1024;

    pSfxVar->bMasterVolReal = bVolume;
    pSfxVar->masterVolChanged = 1;
}

/*
================
SfxSetCallBack

Sets the function that is called when a sound that asks for it has ended. Does nothing before SfxInit
================
*/
void SfxSetCallBack(void (*CallBack)(s16 wPlayId))
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (pSfxVar->bInitOk) {
        DoCallBack = CallBack;
        pSfxVar->bCallBackOn = 1;
    }
}

/*
================
SfxSetMode

Sets how sounds are placed: 0 mono, 1 stereo, 2 surround
================
*/
void SfxSetMode(s32 mode)
{
    sSfxClass *pSfxVar = &gSfxVar;

    pSfxVar->mode = mode;
}

/*
================
SfxOff

Ends the voices of the first core and forgets all sounds and voices
================
*/
void SfxOff(void)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wSampleId;

    if (pSfxVar->bInitOk) {
        sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_0, 0xFFFFFF);

        for (wSampleId = 0; wSampleId < 48; wSampleId++) {
            pSfxVar->voiceList[wSampleId].wFlags = 0;
            pSfxVar->voiceList[wSampleId].wDelay = 0;
            pSfxVar->voiceList[wSampleId].wPlayId = -1;

            pSfxVar->playList[wSampleId].wControlFlags = 0;
            pSfxVar->playList[wSampleId].bVoice1 = -1;
            pSfxVar->playList[wSampleId].bVoice2 = -1;
        }
    }
}

/*
================
SfxPause

Remembers the volumes of all voices, and with flags 1 silences them
================
*/
void SfxPause(s32 flags)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoice;
    s32 voiceCore;
    s32 coreUsed;

    for (wVoice = 0; wVoice < 48; wVoice++) {
        pSfxVar->pwVolumeStore[wVoice * 2] = pSfxVar->voiceList[wVoice].wLeftVol;
        pSfxVar->pwVolumeStore[wVoice * 2 + 1] = pSfxVar->voiceList[wVoice].wRightVol;

        if (flags == 1) {
            if (wVoice >= 24) {
                voiceCore = wVoice - 24;
                coreUsed = 1;
            } else {
                voiceCore = wVoice;
                coreUsed = 0;
            }

            sceSdRemote(1, rSdSetParam, coreUsed | voiceCore * 2 | SD_VP_VOLL, 0);
            sceSdRemote(1, rSdSetParam, coreUsed | voiceCore * 2 | SD_VP_VOLR, 0);
        }
    }
}

/*
================
SfxTransEffect

Copies a sound in Sony's VAG format into the memory of the sound processor, behind the sounds that are there, and returns its number. pImgPtr isn't
used. Returns 0 when the I/O processor has no memory for it, -1 after an error of the driver, and -3 when all 140 numbers are taken
================
*/
s32 SfxTransEffect(void *pVagPtr, void *pImgPtr, u32 resId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 dwSize;
    s32 dwAddr;
    s16 wSampleId;
    u32 IOPbuffer;
    s32 dwMulti;    // our name
    s32 dwResult;    // our name

    dwSize = Big2Little(((sVagHdr *) pVagPtr)->size);

    dwAddr = pSfxVar->SPUCurrentAddr;

    wSampleId = 0;
    while (pSfxVar->effectList[wSampleId].dwSize != 0) {
        wSampleId++;
        if (wSampleId == 140) {
            return -3;
        }
    }

    dwMulti = Big2Little(((sVagHdr *) pVagPtr)->srate);
    dwMulti = dwMulti * 4096 / 48000;

    pSfxVar->effectList[wSampleId].dwAddr = dwAddr;
    pSfxVar->effectList[wSampleId].dwSize = dwSize;
    pSfxVar->effectList[wSampleId].dwMulti = dwMulti;
    pSfxVar->effectList[wSampleId].dwLoop = SfxDetermineLoop(pVagPtr, dwSize);
    pSfxVar->effectList[wSampleId].dwResourceId = resId;
    pSfxVar->effectList[wSampleId].dwLoopParam = 0;

    SfxGetLoopAddress(wSampleId, pVagPtr);

    pSfxVar->SPUCurrentAddr += dwSize;

    FlushCache(WRITEBACK_DCACHE);
    IOPbuffer = (u32) sceSifAllocIopHeap(dwSize);
    if (IOPbuffer == 0) {
        return 0;
    }

    printf("Allocated IOP memory at : 0x%x\n", IOPbuffer);
    if (sceSdTransToIOP((char *) pVagPtr + sizeof(sVagHdr), IOPbuffer, dwSize, 1) == -1) {
        return 0;
    }

    printf("Sending 0x%x bytes to SPU RAM at 0x%x\n", dwSize, dwAddr);

    dwResult = sceSdRemote(1, rSdVoiceTrans, SD_CORE_1, SD_TRANS_MODE_WRITE, IOPbuffer, dwAddr, dwSize);
    if (dwResult == -1) {
        return -1;
    }
    sceSdRemote(1, rSdVoiceTransStatus, SD_CORE_1, 1);

    sceSifFreeIopHeap((void *) IOPbuffer);

    return wSampleId;
}

/*
================
SfxNoBatchProcess

Does nothing in this version
================
*/
void SfxNoBatchProcess(void)
{
}

/*
================
SfxBatchPreProcess

Goes through all voices once a frame and collects the commands for the sound processor: volumes, pitches, voices to start and to end, reverb. Voices
that have come to their end are given back, and the function of SfxSetCallBack is called where a sound asked for it. For a sound with dwNewLoopMode
set it moves the start of the loop now and then
================
*/
void SfxBatchPreProcess(void)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 wStatus;
    s16 wPlayId;
    s16 wId;
    s16 wLeftVolume;
    s16 wRightVolume;
    s32 voiceCore;
    s32 coreUsed;
    s32 core0Status;
    s32 core1Status;
    s32 core0Trigger;
    s32 core1Trigger;
    s32 core0KOFF;
    s32 core1KOFF;
    s32 core0Dry;
    s32 core1Dry;
    s32 dwMulti;
    s32 dwADSR;    // our name

    core0Status = sceSdRemote(1, rSdGetSwitch, SD_S_ENDX | SD_CORE_0);
    core1Status = sceSdRemote(1, rSdGetSwitch, SD_S_ENDX | SD_CORE_1);
    core0Trigger = 0;
    core1Trigger = 0;
    core0KOFF = 0;
    core1KOFF = 0;
    dwADSR = 36;

    core0Dry = 0x3FFFFF;
    core1Dry = 0x3FFFFF;

    pSfxVar->batchCountLoopGet = 0;
    pSfxVar->batchCountReverb = 0;
    pSfxVar->batchCountDry = 0;

    for (wId = 0; wId < 48; wId++) {
        if (wId != 23 && wId != 47 && wId != 22 && wId != 46) {
            if (wId >= 24) {
                wStatus = (1 << (wId - 24)) & core1Status;
                coreUsed = 1;
                voiceCore = wId - 24;

                if (pSfxVar->voiceList[wId].dwDry) {
                    core1Dry &= ~(1 << (wId - 24));
                }
            } else {
                wStatus = (1 << wId) & core0Status;
                coreUsed = 0;
                voiceCore = wId;

                if (pSfxVar->voiceList[wId].dwDry) {
                    core0Dry &= ~(1 << wId);
                }
            }

            if (pSfxVar->voiceList[wId].dwADSRFadeWait != 0) {
                pSfxVar->voiceList[wId].dwADSRFadeWait--;
            }

            if (pSfxVar->voiceList[wId].wDelay == 1) {
                if (wId >= 24) {
                    core1Trigger += 1 << (wId - 24);
                } else {
                    core0Trigger += 1 << wId;
                }

                pSfxVar->KONBatch[pSfxVar->batchCountKON].func = SD_BATCH_SETADDR;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].entry = coreUsed | voiceCore * 2 | SD_VA_SSA;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].value = pSfxVar->effectList[pSfxVar->voiceList[wId].dwSampleId].dwAddr;
                pSfxVar->batchCountKON++;

                pSfxVar->KONBatch[pSfxVar->batchCountKON].func = SD_BATCH_SETPARAM;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].entry = coreUsed | voiceCore * 2 | SD_VP_PITCH;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].value = pSfxVar->voiceList[wId].wPitch;
                pSfxVar->batchCountKON++;

                pSfxVar->KONBatch[pSfxVar->batchCountKON].func = SD_BATCH_SETPARAM;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].entry = coreUsed | voiceCore * 2 | SD_VP_ADSR2;
                pSfxVar->KONBatch[pSfxVar->batchCountKON].value = dwADSR;
                pSfxVar->batchCountKON++;
            }

            if ((pSfxVar->voiceList[wId].wFlags & 1) && pSfxVar->voiceList[wId].wDelay == 0) {
                if (wStatus) {
                    if (wId == pSfxVar->dontStopSfxVoiceId) {
                        pSfxVar->dontStopSfxVoiceId = -1;
                    }

                    wPlayId = pSfxVar->voiceList[wId].wPlayId;

                    if (pSfxVar->voiceList[wId].wFlags & 2) {
                        if (pSfxVar->voiceList[wId].dwNewLoopMode != 0) {
                            if (pSfxVar->voiceList[wId].dwCurAddress < pSfxVar->voiceList[wId].dwOldAddress) {
                                if (RandomGetNDRange(0, pSfxVar->voiceList[wId].dwNewLoopMode) == 0) {
                                    s32 newAddr;
                                    s32 offset;    // our name

                                    offset = RandomGetNDRange(0, pSfxVar->voiceList[wId].dwNewLoopRange);
                                    newAddr = pSfxVar->voiceList[wId].dwStoreLoopAddress + offset;
                                    newAddr &= 0xFFFFF0;
                                    pSfxVar->voiceList[wId].dwNewLoopAddress = newAddr;

                                    pSfxVar->LoopBatchPut[pSfxVar->batchCountLoopPut].func = SD_BATCH_SETADDR;
                                    pSfxVar->LoopBatchPut[pSfxVar->batchCountLoopPut].entry = coreUsed | voiceCore * 2 | SD_VA_LSAX;
                                    pSfxVar->LoopBatchPut[pSfxVar->batchCountLoopPut].value =
                                            pSfxVar->voiceList[wId].dwStoreLoopAddress + 4096;
                                    pSfxVar->batchCountLoopPut++;
                                }
                            }

                            pSfxVar->loopBatchIds[pSfxVar->batchCountLoopGet] = wId;

                            pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].func = SD_BATCH_GETADDR;
                            pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].entry = coreUsed | voiceCore * 2 | SD_VA_NAX;
                            pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].value = 0;
                            pSfxVar->batchCountLoopGet++;
                        }
                    } else {
                        pSfxVar->voiceList[wId].dwCurAddress = 0;
                        pSfxVar->voiceList[wId].dwOldAddress = 0;

                        pSfxVar->voiceList[wId].wFlags = 0;
                        pSfxVar->voiceList[wId].wPlayId = -1;

                        if (pSfxVar->playList[wPlayId].wControlFlags && !(pSfxVar->playList[wPlayId].wControlFlags & 2)) {
                            if (pSfxVar->playList[wPlayId].wEffectFlags & 0x800) {
                                DoCallBack(wPlayId);
                            }

                            if (pSfxVar->mode == 2) {
                                if (pSfxVar->playList[wPlayId].wEffectFlags & 0x40) {
                                    if (pSfxVar->playList[wPlayId].bVoice1 == wId) {
                                        pSfxVar->playList[wPlayId].bVoice1 = -1;
                                    }
                                    if (pSfxVar->playList[wPlayId].bVoice2 == wId) {
                                        pSfxVar->playList[wPlayId].bVoice2 = -1;
                                    }

                                    if (pSfxVar->playList[wPlayId].bVoice1 == -1 && pSfxVar->playList[wPlayId].bVoice2 == -1) {
                                        pSfxVar->playList[wPlayId].wControlFlags = 0;
                                    }
                                } else {
                                    pSfxVar->playList[wPlayId].wControlFlags = 0;
                                    pSfxVar->playList[wPlayId].bVoice1 = -1;
                                    pSfxVar->playList[wPlayId].bVoice2 = -1;
                                }
                            } else {
                                pSfxVar->playList[wPlayId].wControlFlags = 0;
                                pSfxVar->playList[wPlayId].bVoice1 = -1;
                            }
                        }
                    }
                }
            }

            if (pSfxVar->voiceList[wId].wDelay != 0 && !(pSfxVar->voiceList[wId].wFlags & 4)) {
                pSfxVar->voiceList[wId].wDelay--;
            }

            if (pSfxVar->voiceList[wId].bVolChanged || pSfxVar->masterVolChanged) {
                wLeftVolume = pSfxVar->voiceList[wId].wLeftVol;
                wRightVolume = pSfxVar->voiceList[wId].wRightVol;

                if (pSfxVar->voiceList[wId].bVolKeep < 3) {
                    s32 tempMasterVol;

                    tempMasterVol = pSfxVar->bMasterVol;
                    if (pSfxVar->voiceList[wId].bVolKeep == 1) {
                        tempMasterVol = pSfxVar->bMasterVolReal;
                    }
                    if (pSfxVar->voiceList[wId].bVolKeep == 2) {
                        tempMasterVol = pSfxVar->bMasterVolReal * pSfxVar->fadeMasterVol / 1024;
                    }

                    if (wRightVolume < 0) {
                        s16 wVol;    // our name

                        wVol = wRightVolume * tempMasterVol / 255;    // nothing reads it
                        wVol = wRightVolume * tempMasterVol / 255 + 0x7FFF;
                        pSfxVar->volBatch[pSfxVar->batchCountVol].func = SD_BATCH_SETPARAM;
                        pSfxVar->volBatch[pSfxVar->batchCountVol].entry = coreUsed | voiceCore * 2 | SD_VP_VOLR;
                        pSfxVar->volBatch[pSfxVar->batchCountVol].value = wVol;
                    } else {
                        pSfxVar->volBatch[pSfxVar->batchCountVol].func = SD_BATCH_SETPARAM;
                        pSfxVar->volBatch[pSfxVar->batchCountVol].entry = coreUsed | voiceCore * 2 | SD_VP_VOLR;
                        pSfxVar->volBatch[pSfxVar->batchCountVol].value = wRightVolume * tempMasterVol / 255;
                    }
                    pSfxVar->batchCountVol++;

                    pSfxVar->volBatch[pSfxVar->batchCountVol].func = SD_BATCH_SETPARAM;
                    pSfxVar->volBatch[pSfxVar->batchCountVol].entry = coreUsed | voiceCore * 2 | SD_VP_VOLL;
                    pSfxVar->volBatch[pSfxVar->batchCountVol].value = wLeftVolume * tempMasterVol / 255;
                    pSfxVar->batchCountVol++;
                }

                pSfxVar->voiceList[wId].bVolChanged = 0;
            }

            if (pSfxVar->voiceList[wId].bPitchChanged) {
                s16 wPlay = pSfxVar->voiceList[wId].wPlayId;    // our name

                dwMulti = pSfxVar->playList[wPlay].dwMulti;

                pSfxVar->pitchBatch[pSfxVar->batchCountPitch].func = SD_BATCH_SETPARAM;
                pSfxVar->pitchBatch[pSfxVar->batchCountPitch].entry = coreUsed | voiceCore * 2 | SD_VP_PITCH;
                pSfxVar->pitchBatch[pSfxVar->batchCountPitch].value = pSfxVar->voiceList[wId].wPitch * dwMulti / 256;
                pSfxVar->batchCountPitch++;

                pSfxVar->voiceList[wId].bPitchChanged = 0;
            }

            if (pSfxVar->voiceList[wId].bStopNow) {
                if (wId != pSfxVar->dontStopSfxVoiceId) {
                    if (wId >= 24) {
                        core1KOFF += 1 << (wId - 24);
                    } else {
                        core0KOFF += 1 << wId;
                    }
                    pSfxVar->voiceList[wId].bStopNow = 0;
                }
            }
        }
    }

    if (core0Trigger) {
        pSfxVar->KONBatch[pSfxVar->batchCountKON].func = SD_BATCH_SETSWITCH;
        pSfxVar->KONBatch[pSfxVar->batchCountKON].entry = SD_S_KON | SD_CORE_0;
        pSfxVar->KONBatch[pSfxVar->batchCountKON].value = core0Trigger;
        pSfxVar->batchCountKON++;
    }
    if (core1Trigger) {
        pSfxVar->KONBatch[pSfxVar->batchCountKON].func = SD_BATCH_SETSWITCH;
        pSfxVar->KONBatch[pSfxVar->batchCountKON].entry = SD_S_KON | SD_CORE_1;
        pSfxVar->KONBatch[pSfxVar->batchCountKON].value = core1Trigger;
        pSfxVar->batchCountKON++;
    }

    if (pSfxVar->bReverbVolChanged) {
        pSfxVar->reverbBatch[0].func = SD_BATCH_SETPARAM;
        pSfxVar->reverbBatch[0].entry = SD_P_EVOLL | SD_CORE_0;
        pSfxVar->reverbBatch[0].value = pSfxVar->bReverbVol * 256;

        pSfxVar->reverbBatch[1].func = SD_BATCH_SETPARAM;
        pSfxVar->reverbBatch[1].entry = SD_P_EVOLR | SD_CORE_0;
        pSfxVar->reverbBatch[1].value = pSfxVar->bReverbVol * 256;

        pSfxVar->reverbBatch[2].func = SD_BATCH_SETPARAM;
        pSfxVar->reverbBatch[2].entry = SD_P_EVOLL | SD_CORE_1;
        pSfxVar->reverbBatch[2].value = pSfxVar->bReverbVol * 256;

        pSfxVar->reverbBatch[3].func = SD_BATCH_SETPARAM;
        pSfxVar->reverbBatch[3].entry = SD_P_EVOLR | SD_CORE_1;
        pSfxVar->reverbBatch[3].value = pSfxVar->bReverbVol * 256;

        pSfxVar->batchCountReverb = 4;
    }

    if (core0KOFF) {
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].func = SD_BATCH_SETSWITCH;
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].entry = SD_S_KOFF | SD_CORE_0;
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].value = core0KOFF;
        pSfxVar->batchCountKOFF++;
    }
    if (core1KOFF) {
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].func = SD_BATCH_SETSWITCH;
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].entry = SD_S_KOFF | SD_CORE_1;
        pSfxVar->KOFFBatch[pSfxVar->batchCountKOFF].value = core1KOFF;
        pSfxVar->batchCountKOFF++;
    }

    if (core0Dry != pSfxVar->core0Dry) {
        pSfxVar->DryBatch[pSfxVar->batchCountDry].func = SD_BATCH_SETSWITCH;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].entry = SD_S_VMIXEL | SD_CORE_0;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].value = core0Dry;
        pSfxVar->batchCountDry++;

        pSfxVar->DryBatch[pSfxVar->batchCountDry].func = SD_BATCH_SETSWITCH;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].entry = SD_S_VMIXER | SD_CORE_0;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].value = core0Dry;
        pSfxVar->batchCountDry++;
    }
    if (core1Dry != pSfxVar->core1Dry) {
        pSfxVar->DryBatch[pSfxVar->batchCountDry].func = SD_BATCH_SETSWITCH;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].entry = SD_S_VMIXEL | SD_CORE_1;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].value = core1Dry;
        pSfxVar->batchCountDry++;

        pSfxVar->DryBatch[pSfxVar->batchCountDry].func = SD_BATCH_SETSWITCH;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].entry = SD_S_VMIXER | SD_CORE_1;
        pSfxVar->DryBatch[pSfxVar->batchCountDry].value = core1Dry;
        pSfxVar->batchCountDry++;
    }
    pSfxVar->core0Dry = core0Dry;
    pSfxVar->core1Dry = core1Dry;

    pSfxVar->masterVolChanged = 0;
    pSfxVar->bReverbVolChanged = 0;
    pSfxVar->bReverbAttrChanged = 0;
    pSfxVar->bReverbModeChanged = 0;

    pSfxVar->batchCountTotal = pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON + pSfxVar->batchCountLoopGet
            + pSfxVar->batchCountLoopPut + pSfxVar->batchCountReverb + pSfxVar->batchCountKOFF + pSfxVar->batchCountDry;
}

/*
================
SfxBatchPostProcess

Sends the commands that SfxBatchPreProcess has collected to the I/O processor as one batch and starts it. With them go questions for the places
where the voices with loops are at the moment; the answers of the last batch are taken over
================
*/
void SfxBatchPostProcess(void)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (pSfxVar->batchCountTotal == 0) {
        return;
    }

    if (pSfxVar->batchCountVol != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->volBatch, gIOPBatchBuffer, pSfxVar->batchCountVol * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountPitch != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->pitchBatch, gIOPBatchBuffer + pSfxVar->batchCountVol * sizeof(sceSdBatch),
                pSfxVar->batchCountPitch * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountKON != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->KONBatch, gIOPBatchBuffer + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch) * sizeof(sceSdBatch),
                pSfxVar->batchCountKON * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountLoopGet != 0) {
        pSfxVar->batchCountTotal++;

        pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].func = SD_BATCH_EERETURN;
        pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].entry = pSfxVar->batchCountTotal * 4;
        pSfxVar->LoopBatchGet[pSfxVar->batchCountLoopGet].value = (u_int) gEEBatchReturnBuffer;
        pSfxVar->batchCountLoopGet++;

        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->LoopBatchGet, gIOPBatchBuffer
                + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON) * sizeof(sceSdBatch),
                pSfxVar->batchCountLoopGet * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountLoopPut != 0) {
        FlushCache(WRITEBACK_DCACHE);
        // BUG: the number of the commands before is taken for the size, not batchCountLoopPut
        sceSdTransToIOP(pSfxVar->LoopBatchPut, gIOPBatchBuffer
                + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON + pSfxVar->batchCountLoopGet) * sizeof(sceSdBatch),
                pSfxVar->batchCountLoopGet * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountReverb != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->reverbBatch, gIOPBatchBuffer
                + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON + pSfxVar->batchCountLoopGet
                        + pSfxVar->batchCountLoopPut) * sizeof(sceSdBatch),
                pSfxVar->batchCountReverb * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountKOFF != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->KOFFBatch, gIOPBatchBuffer
                + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON + pSfxVar->batchCountLoopGet
                        + pSfxVar->batchCountLoopPut + pSfxVar->batchCountReverb) * sizeof(sceSdBatch),
                pSfxVar->batchCountKOFF * sizeof(sceSdBatch), 1);
    }

    if (pSfxVar->batchCountDry != 0) {
        FlushCache(WRITEBACK_DCACHE);
        sceSdTransToIOP(pSfxVar->DryBatch, gIOPBatchBuffer
                + (pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON + pSfxVar->batchCountLoopGet
                        + pSfxVar->batchCountLoopPut + pSfxVar->batchCountReverb + pSfxVar->batchCountKOFF) * sizeof(sceSdBatch),
                pSfxVar->batchCountDry * sizeof(sceSdBatch), 1);
    }

    sceSdRemote(1, rSdProcBatch, gIOPBatchBuffer, gIOPBatchReturns, pSfxVar->batchCountTotal);

    if (pSfxVar->batchCountLoopGet != 0) {
        s32 ct;
        s32 offset;

        offset = pSfxVar->batchCountVol + pSfxVar->batchCountPitch + pSfxVar->batchCountKON;
        for (ct = 0; ct < pSfxVar->batchCountLoopGet - 1; ct++) {
            pSfxVar->voiceList[pSfxVar->loopBatchIds[ct]].dwOldAddress = pSfxVar->voiceList[pSfxVar->loopBatchIds[ct]].dwCurAddress;
            pSfxVar->voiceList[pSfxVar->loopBatchIds[ct]].dwCurAddress = gEEBatchReturnBuffer[offset + ct];
        }
    }

    pSfxVar->batchCountVol = 0;
    pSfxVar->batchCountPitch = 0;
    pSfxVar->batchCountKON = 0;
    pSfxVar->batchCountLoopGet = 0;
    pSfxVar->batchCountLoopPut = 0;
    pSfxVar->batchCountReverb = 0;
    pSfxVar->batchCountKOFF = 0;
    pSfxVar->batchCountDry = 0;
    pSfxVar->batchCountTotal = 0;
}

/*
================
SfxDoSfx

The work of each frame: collects the commands for the sound processor and sends them. Does nothing before SfxInit
================
*/
void SfxDoSfx(void)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (pSfxVar->bInitOk) {
        SfxBatchPreProcess();
        SfxBatchPostProcess();
    }
}

/*
================
SfxPlay

Plays effect wSampleId with volume 0 to 255, its place from left to right and from front to back, each 0 to 30 with 15 for the middle, and a pitch
of 256 for the usual one. wFlags are kept for the sound: 0x40 gives it a second voice for the rear, 0x800 calls the function of SfxSetCallBack at
its end, 0x1000 and 0x8000 choose which master volume counts, 0x10000 saves it from SfxKillAllChannels, and 0x20000 keeps it out of the reverb. The
lowest 8 bits of misc are its priority; a voice with one isn't taken away. Returns the number of the sound, or -1 when none could be played
================
*/
s16 SfxPlay(s16 wSampleId, u8 bVolume, u8 bLRPan, u8 bFBPan, s16 wPitch, u32 wFlags, s16 misc)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 dwMulti;
    s16 wVoice;
    s16 wPlayId;

    if (!pSfxVar->bInitOk) {
        return -1;
    }

    wPlayId = GetFreePlayId();
    if (wPlayId == -1) {
        return -1;
    }

    dwMulti = pSfxVar->effectList[wSampleId].dwMulti;

    if (pSfxVar->effectList[wSampleId].dwLoop) {
        pSfxVar->playList[wPlayId].wControlFlags = 3;
    } else {
        pSfxVar->playList[wPlayId].wControlFlags = 1;
    }

    pSfxVar->playList[wPlayId].dwMulti = dwMulti;
    pSfxVar->playList[wPlayId].wEffectFlags = wFlags;

    pSfxVar->playList[wPlayId].bVol = bVolume * pSfxVar->bMasterVolReal / 255;

    pSfxVar->playList[wPlayId].bLRPan = bLRPan;
    pSfxVar->playList[wPlayId].bFBPan = bFBPan;
    pSfxVar->playList[wPlayId].wPitch = wPitch;

    pSfxVar->playList[wPlayId].doppler.pitch = 0;
    pSfxVar->playList[wPlayId].doppler.avg = 0;
    pSfxVar->playList[wPlayId].doppler.sign = 0;

    pSfxVar->playList[wPlayId].doppler.subAvgIndex = 0;
    pSfxVar->playList[wPlayId].doppler.subAvg[0] = 0;
    pSfxVar->playList[wPlayId].doppler.subAvg[1] = 0;
    pSfxVar->playList[wPlayId].doppler.subAvg[2] = 0;
    pSfxVar->playList[wPlayId].doppler.subAvg[3] = 0;

    pSfxVar->playList[wPlayId].dwStolen = 0;

    if (pSfxVar->mode == 2 && (wFlags & 0x40)) {
        wVoice = GetFreeVoice(wPlayId, 1);
    } else {
        wVoice = GetFreeVoice(wPlayId, 0);
    }
    if (wVoice == -1) {
        return -1;
    }

    pSfxVar->playList[wPlayId].bVoice1 = wVoice;
    pSfxVar->voiceList[wVoice].wFlags = pSfxVar->playList[wPlayId].wControlFlags;
    pSfxVar->voiceList[wVoice].wDelay = 1;
    pSfxVar->voiceList[wVoice].wPitch = wPitch * dwMulti / 256;
    pSfxVar->voiceList[wVoice].wPlayId = wPlayId;
    pSfxVar->voiceList[wVoice].bStopNow = 0;

    pSfxVar->voiceList[wVoice].dwStoreAddress = pSfxVar->effectList[wSampleId].dwAddr;

    pSfxVar->voiceList[wVoice].dwStoreLoopAddress = pSfxVar->effectList[wSampleId].dwLoopAddr;

    pSfxVar->voiceList[wVoice].dwNewLoopAddress = 0;
    pSfxVar->voiceList[wVoice].dwNewLoopRange = (pSfxVar->effectList[wSampleId].dwAddr + pSfxVar->effectList[wSampleId].dwSize
            - pSfxVar->effectList[wSampleId].dwLoopAddr) / 2;
    pSfxVar->voiceList[wVoice].dwNewLoopMode = pSfxVar->effectList[wSampleId].dwLoopParam;
    pSfxVar->voiceList[wVoice].dwCurAddress = 0;
    pSfxVar->voiceList[wVoice].dwOldAddress = 0;

    pSfxVar->voiceList[wVoice].bVolKeep = 0;
    pSfxVar->voiceList[wVoice].dwDry = 0;

    pSfxVar->voiceList[wVoice].dwEverlasting = wFlags;

    if (wFlags & 0x8000) {
        pSfxVar->voiceList[wVoice].bVolKeep = 2;
    }
    if (wFlags & 0x1000) {
        pSfxVar->voiceList[wVoice].bVolKeep = 1;
    }
    if (wFlags & 0x20000) {
        pSfxVar->voiceList[wVoice].dwDry = 1;
    }

    LOST_MACRO();    // something stood here that left no code

    pSfxVar->voiceList[wVoice].dwSampleId = wSampleId;

    pSfxVar->voiceList[wVoice].dwPriority = misc & 0xFF;

    if (pSfxVar->mode == 2) {
        if (wFlags & 0x40) {
            pSfxVar->voiceList[wVoice].wDelay = 1;

            wVoice = GetFreeVoice(wPlayId, 2);
            if (wVoice != -1) {
                pSfxVar->playList[wPlayId].bVoice2 = wVoice;
                pSfxVar->voiceList[wVoice].wFlags = pSfxVar->playList[wPlayId].wControlFlags;
                pSfxVar->voiceList[wVoice].wDelay = 2;
                pSfxVar->voiceList[wVoice].wPitch = wPitch * dwMulti / 256;
                pSfxVar->voiceList[wVoice].wPlayId = wPlayId;
                pSfxVar->voiceList[wVoice].bStopNow = 0;

                pSfxVar->voiceList[wVoice].dwStoreAddress = pSfxVar->effectList[wSampleId].dwAddr;

                pSfxVar->voiceList[wVoice].dwStoreLoopAddress = pSfxVar->effectList[wSampleId].dwLoopAddr;

                pSfxVar->voiceList[wVoice].dwNewLoopAddress = 0;
                pSfxVar->voiceList[wVoice].dwNewLoopRange = (pSfxVar->effectList[wSampleId].dwAddr + pSfxVar->effectList[wSampleId].dwSize
                        - pSfxVar->effectList[wSampleId].dwLoopAddr) / 2;
                pSfxVar->voiceList[wVoice].dwNewLoopMode = 0;

                pSfxVar->voiceList[wVoice].bVolKeep = 0;
                pSfxVar->voiceList[wVoice].dwDry = 0;
                pSfxVar->voiceList[wVoice].dwEverlasting = wFlags;

                if (wFlags & 0x8000) {
                    pSfxVar->voiceList[wVoice].bVolKeep = 2;
                }
                if (wFlags & 0x1000) {
                    pSfxVar->voiceList[wVoice].bVolKeep = 1;
                }
                if (wFlags & 0x20000) {
                    pSfxVar->voiceList[wVoice].dwDry = 1;
                }

                pSfxVar->voiceList[wVoice].dwSampleId = wSampleId;

                pSfxVar->voiceList[wVoice].dwPriority = misc & 0xFF;
            } else {
                pSfxVar->playList[wPlayId].bVoice2 = wVoice;
            }
        } else {
            pSfxVar->playList[wPlayId].bVoice2 = -1;
        }
    } else {
        pSfxVar->playList[wPlayId].bVoice2 = -1;
    }

    SetEffectVolume(wPlayId);

    return wPlayId;
}

/*
================
SfxStop

Ends a sound, with its release: its voices fade out within the next frames. If a voice was given to another sound in the meantime, that one goes on
================
*/
void SfxStop(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoiceId;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }
    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }

    wVoiceId = pSfxVar->playList[wPlayId].bVoice1;
    if (!(pSfxVar->playList[wPlayId].wEffectFlags & 0x40) || wVoiceId != -1) {
        if (pSfxVar->playList[wPlayId].dwStolen && pSfxVar->voiceList[wVoiceId].wPlayId != wPlayId) {
            pSfxVar->playList[wPlayId].bVoice1 = -1;
            pSfxVar->playList[wPlayId].dwStolen = 0;
        }
        if (pSfxVar->voiceList[wVoiceId].wPlayId == wPlayId) {
            SfxStopVoice(wVoiceId);
            pSfxVar->playList[wPlayId].bVoice1 = -1;
            pSfxVar->voiceList[wVoiceId].wPlayId = -1;
        }
    }

    wVoiceId = pSfxVar->playList[wPlayId].bVoice2;
    if (!(pSfxVar->playList[wPlayId].wEffectFlags & 0x40) || wVoiceId != -1) {
        if (wVoiceId >= 0) {
            if (pSfxVar->playList[wPlayId].dwStolen && pSfxVar->voiceList[wVoiceId].wPlayId != wPlayId) {
                pSfxVar->playList[wPlayId].bVoice2 = -1;
                pSfxVar->playList[wPlayId].dwStolen = 0;
            }
            if (pSfxVar->voiceList[wVoiceId].wPlayId == wPlayId) {
                SfxStopVoice(wVoiceId);
                pSfxVar->playList[wPlayId].bVoice2 = -1;
                pSfxVar->voiceList[wVoiceId].wPlayId = -1;
            }
        }
    }

    if (pSfxVar->mode == 2) {
        if (pSfxVar->playList[wPlayId].wEffectFlags & 0x40) {
            if (pSfxVar->playList[wPlayId].bVoice1 == -1 && pSfxVar->playList[wPlayId].bVoice2 == -1) {
                pSfxVar->playList[wPlayId].wControlFlags = 0;
            }
        } else {
            pSfxVar->playList[wPlayId].wControlFlags = 0;
        }
    } else {
        pSfxVar->playList[wPlayId].wControlFlags = 0;
    }
}

/*
================
SfxEffectLRPan

Moves a sound that loops between left, 0, and right, 30
================
*/
void SfxEffectLRPan(s16 wPlayId, u8 bLRPan)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }
    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }
    if (pSfxVar->playList[wPlayId].wControlFlags & 2) {
        if (bLRPan == pSfxVar->playList[wPlayId].bLRPan) {
            return;
        }
        pSfxVar->playList[wPlayId].bLRPan = bLRPan;
        SetEffectVolume(wPlayId);
    }
}

/*
================
SfxEffectFBPan

Moves a sound that loops between the front, 0, and the back, 30
================
*/
void SfxEffectFBPan(s16 wPlayId, u8 bFBPan)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }
    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }
    if (pSfxVar->playList[wPlayId].wControlFlags & 2) {
        if (bFBPan == pSfxVar->playList[wPlayId].bFBPan) {
            return;
        }
        pSfxVar->playList[wPlayId].bFBPan = bFBPan;
        SetEffectVolume(wPlayId);
    }
}

/*
================
SfxEffectVol

Sets the volume of a sound that loops, 0 to 255
================
*/
void SfxEffectVol(s16 wPlayId, u8 bVolume)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }
    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }
    if (pSfxVar->playList[wPlayId].wControlFlags & 2) {
        if (bVolume == pSfxVar->playList[wPlayId].bVol) {
            return;
        }
        pSfxVar->playList[wPlayId].bVol = bVolume;
        SetEffectVolume(wPlayId);
    }
}

/*
================
SfxEffectPitch

Sets the pitch of a sound that loops, 256 for the usual one
================
*/
void SfxEffectPitch(s16 wPlayId, s16 wPitch)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoice;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }
    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }
    if (pSfxVar->playList[wPlayId].wControlFlags & 2) {
        if (wPitch != pSfxVar->playList[wPlayId].wPitch) {
            pSfxVar->playList[wPlayId].wPitch = wPitch;

            wVoice = pSfxVar->playList[wPlayId].bVoice1;
            if (wVoice != -1) {
                if (pSfxVar->voiceList[wVoice].wPlayId == wPlayId) {
                    pSfxVar->voiceList[wVoice].wPitch = wPitch;
                    pSfxVar->voiceList[wVoice].bPitchChanged = 1;
                }
            }

            wVoice = pSfxVar->playList[wPlayId].bVoice2;
            if (wVoice != -1) {
                if (pSfxVar->voiceList[wVoice].wPlayId == wPlayId) {
                    pSfxVar->voiceList[wVoice].wPitch = wPitch;
                    pSfxVar->voiceList[wVoice].bPitchChanged = 1;
                }
            }
        }
    }
}

/*
================
SetEffectVolume

Works out the volumes of a sound's voices for the way in which sounds are placed
================
*/
static void SetEffectVolume(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;

    switch (pSfxVar->mode) {
    case 0:
        SetMonoVolume(wPlayId);
        break;
    case 1:
        SetStereoVolume(wPlayId);
        break;
    case 2:
        SetDolbyVolume(wPlayId);
        break;
    }
}

/*
================
SetMonoVolume

Gives both sides of a sound's voice the same volume
================
*/
static void SetMonoVolume(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoice;    // our name
    s16 wVolume;    // our name

    wVolume = pSfxVar->playList[wPlayId].bVol * 64;
    wVoice = pSfxVar->playList[wPlayId].bVoice1;

    if (pSfxVar->voiceList[wVoice].wPlayId == wPlayId) {
        pSfxVar->voiceList[wVoice].wLeftVol = wVolume;
        pSfxVar->voiceList[wVoice].wRightVol = wVolume;
        pSfxVar->voiceList[wVoice].bVolChanged = 1;
    }
}

/*
================
SetStereoVolume

Shares the volume of a sound between left and right
================
*/
static void SetStereoVolume(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoice;    // our name
    s16 wVolume;    // our name
    s16 wLeftVol;    // our name
    s16 wRightVol;    // our name

    wVolume = pSfxVar->playList[wPlayId].bVol * 64;

    wLeftVol = wVolume * pbStereoLookup[pSfxVar->playList[wPlayId].bLRPan] >> 8;
    wRightVol = wVolume * pbStereoLookup[30 - pSfxVar->playList[wPlayId].bLRPan] >> 8;

    wVoice = pSfxVar->playList[wPlayId].bVoice1;
    if (pSfxVar->voiceList[wVoice].wPlayId == wPlayId) {
        pSfxVar->voiceList[wVoice].wLeftVol = wLeftVol;
        pSfxVar->voiceList[wVoice].wRightVol = wRightVol;
        pSfxVar->voiceList[wVoice].bVolChanged = 1;
    }
}

/*
================
SetDolbyVolume

Shares the volume of a sound between left, right and the rear speakers, for surround sound. A sound that is placed between front and rear is played
by two voices: bVoice1 is the front one and bVoice2 the rear one, which has the opposite phase left and right. A voice is given back when its part
becomes silent, and when it is needed again a new one goes on where the other voice is
================
*/
void SetDolbyVolume(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVolume;
    s16 wLeftVol;
    s16 wRightVol;
    s16 wRearVol;
    s16 wRearLeftVol;
    s16 wRearRightVol;
    s16 wVoice;
    s16 wFlags;
    s16 wLRPan;
    s16 wFBPan;    // our name
    s16 wVoiceR;
    s32 voiceCore;
    s32 coreUsed;

    wFlags = pSfxVar->playList[wPlayId].wEffectFlags;
    wVolume = pSfxVar->playList[wPlayId].bVol * 64;
    wRearVol = wVolume;
    wLRPan = pSfxVar->playList[wPlayId].bLRPan;
    wFBPan = pSfxVar->playList[wPlayId].bFBPan;

    if (wFlags & 0x40) {
        if (wFBPan < 15) {
            wVolume = wVolume * wFBPan / 15;
        } else if (wFBPan > 15) {
            wRearVol = wRearVol * (31 - wFBPan) / 15;
        }
    }

    wLeftVol = wVolume * pbStereoLookup[wLRPan] >> 8;
    wRightVol = wVolume * pbStereoLookup[30 - wLRPan] >> 8;
    wRearLeftVol = wRearVol * pbRearLookup[wLRPan] >> 8;
    wRearRightVol = wRearVol * pbRearLookup[30 - wLRPan] >> 8;

    wVoice = pSfxVar->playList[wPlayId].bVoice1;

    if (wVoice == -1) {
        wVoiceR = pSfxVar->playList[wPlayId].bVoice2;
    } else {
        wVoiceR = wVoice;
    }

    if (pSfxVar->voiceList[wVoiceR].wPlayId == wPlayId) {
        if ((wFlags & 0x40) && wFBPan <= 0) {
            if (wVoice >= 0) {
                if (!pSfxVar->voiceList[wVoice].bStopNow) {
                    pSfxVar->voiceList[wVoice].wFlags = 0;
                    pSfxVar->voiceList[wVoice].wDelay = 0;
                    pSfxVar->voiceList[wVoice].bVolChanged = 0;
                    pSfxVar->voiceList[wVoice].wPlayId = -1;

                    pSfxVar->playList[wPlayId].bVoice1 = -1;
                }
                pSfxVar->voiceList[wVoice].dwADSRFadeWait = 4;
                pSfxVar->voiceList[wVoice].bStopNow = 1;
            }
        } else if ((wFlags & 0x40) && pSfxVar->playList[wPlayId].bVoice1 == -1) {
            wVoice = GetFreeVoice(wPlayId, 1);
            if (wVoice != -1) {
                s32 newStoreAddr;

                pSfxVar->playList[wPlayId].bVoice1 = wVoice;
                pSfxVar->voiceList[wVoice].wFlags = pSfxVar->playList[wPlayId].wControlFlags;
                pSfxVar->voiceList[wVoice].wDelay = 0;
                pSfxVar->voiceList[wVoice].wPitch = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].wPitch;
                pSfxVar->voiceList[wVoice].wPlayId = wPlayId;

                pSfxVar->voiceList[wVoice].dwStoreAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].dwStoreAddress;
                pSfxVar->voiceList[wVoice].dwStoreLoopAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].dwStoreLoopAddress;

                pSfxVar->voiceList[wVoice].dwNewLoopAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].dwNewLoopAddress;
                pSfxVar->voiceList[wVoice].dwNewLoopRange = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].dwNewLoopRange;
                pSfxVar->voiceList[wVoice].dwNewLoopMode = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice2].dwNewLoopMode;
                pSfxVar->voiceList[wVoice].dwCurAddress = 0;
                pSfxVar->voiceList[wVoice].dwOldAddress = 0;

                pSfxVar->voiceList[wVoice].bStopNow = 0;

                if (wVoice >= 24) {
                    voiceCore = wVoice - 24;
                    coreUsed = 1;
                } else {
                    voiceCore = wVoice;
                    coreUsed = 0;
                }

                {
                    sceSdBatch dolbyVoiceBatch[6];

                    // BUG: the core is that of the new voice, and bVoice2 isn't made the number of a voice within its core, 0 to 23
                    newStoreAddr = sceSdRemote(1, rSdGetAddr, coreUsed | pSfxVar->playList[wPlayId].bVoice2 * 2 | SD_VA_NAX) + 54;

                    dolbyVoiceBatch[0].func = SD_BATCH_SETADDR;
                    dolbyVoiceBatch[0].entry = coreUsed | voiceCore * 2 | SD_VA_SSA;
                    dolbyVoiceBatch[0].value = newStoreAddr;

                    dolbyVoiceBatch[1].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[1].entry = coreUsed | voiceCore * 2 | SD_VP_VOLL;
                    dolbyVoiceBatch[1].value = 0;
                    dolbyVoiceBatch[2].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[2].entry = coreUsed | voiceCore * 2 | SD_VP_VOLR;
                    dolbyVoiceBatch[2].value = 0;

                    dolbyVoiceBatch[3].func = SD_BATCH_SETSWITCH;
                    dolbyVoiceBatch[3].entry = coreUsed | SD_S_KON;
                    dolbyVoiceBatch[3].value = 1 << voiceCore;

                    dolbyVoiceBatch[4].func = SD_BATCH_SETADDR;
                    dolbyVoiceBatch[4].entry = coreUsed | voiceCore * 2 | SD_VA_LSAX;
                    dolbyVoiceBatch[4].value = pSfxVar->voiceList[wVoice].dwStoreLoopAddress;

                    dolbyVoiceBatch[5].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[5].entry = coreUsed | voiceCore * 2 | SD_VP_PITCH;
                    dolbyVoiceBatch[5].value = pSfxVar->voiceList[wVoice].wPitch;

                    FlushCache(WRITEBACK_DCACHE);
                    sceSdTransToIOP(dolbyVoiceBatch, gIOPBatchBuffer, sizeof(dolbyVoiceBatch), 1);
                    sceSdRemote(1, rSdProcBatch, gIOPBatchBuffer, gIOPBatchReturns, 6);
                }
            }
        } else {
            pSfxVar->voiceList[wVoice].wLeftVol = wLeftVol;
            pSfxVar->voiceList[wVoice].wRightVol = wRightVol;
            pSfxVar->voiceList[wVoice].bVolChanged = 1;
        }
    }

    if (wFlags & 0x40) {
        if (wFBPan >= 30) {
            wVoice = pSfxVar->playList[wPlayId].bVoice2;
            if (wVoice >= 0) {
                if (!pSfxVar->voiceList[wVoice].bStopNow) {
                    pSfxVar->voiceList[wVoice].wFlags = 0;
                    pSfxVar->voiceList[wVoice].wDelay = 0;
                    pSfxVar->voiceList[wVoice].bVolChanged = 0;
                    pSfxVar->voiceList[wVoice].wPlayId = -1;

                    pSfxVar->playList[wPlayId].bVoice2 = -1;
                }
                pSfxVar->voiceList[wVoice].dwADSRFadeWait = 4;
                pSfxVar->voiceList[wVoice].bStopNow = 1;
            }
        } else if (pSfxVar->playList[wPlayId].bVoice2 == -1) {
            wVoice = GetFreeVoice(wPlayId, 2);
            if (wVoice != -1) {
                s32 newStoreAddr;

                pSfxVar->playList[wPlayId].bVoice2 = wVoice;
                pSfxVar->voiceList[wVoice].wFlags = pSfxVar->playList[wPlayId].wControlFlags;
                pSfxVar->voiceList[wVoice].wDelay = 0;
                pSfxVar->voiceList[wVoice].wPitch = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].wPitch;
                pSfxVar->voiceList[wVoice].wPlayId = wPlayId;

                pSfxVar->voiceList[wVoice].dwStoreAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].dwStoreAddress;
                pSfxVar->voiceList[wVoice].dwStoreLoopAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].dwStoreLoopAddress;
                pSfxVar->voiceList[wVoice].bStopNow = 0;

                pSfxVar->voiceList[wVoice].dwNewLoopAddress = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].dwNewLoopAddress;
                pSfxVar->voiceList[wVoice].dwNewLoopRange = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].dwNewLoopRange;
                pSfxVar->voiceList[wVoice].dwNewLoopMode = pSfxVar->voiceList[pSfxVar->playList[wPlayId].bVoice1].dwNewLoopMode;
                pSfxVar->voiceList[wVoice].dwCurAddress = 0;
                pSfxVar->voiceList[wVoice].dwOldAddress = 0;

                if (wVoice >= 24) {
                    voiceCore = wVoice - 24;
                    coreUsed = 1;
                } else {
                    voiceCore = wVoice;
                    coreUsed = 0;
                }

                {
                    sceSdBatch dolbyVoiceBatch[6];

                    // BUG: this asks for the place of the new voice, bVoice2, not for that of bVoice1, which is playing
                    newStoreAddr = sceSdRemote(1, rSdGetAddr, coreUsed | pSfxVar->playList[wPlayId].bVoice2 * 2 | SD_VA_NAX) + 54;

                    if (newStoreAddr < pSfxVar->voiceList[wVoice].dwStoreAddress) {
                        newStoreAddr = pSfxVar->voiceList[wVoice].dwStoreAddress;
                    }

                    dolbyVoiceBatch[0].func = SD_BATCH_SETADDR;
                    dolbyVoiceBatch[0].entry = coreUsed | voiceCore * 2 | SD_VA_SSA;
                    dolbyVoiceBatch[0].value = newStoreAddr;

                    dolbyVoiceBatch[1].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[1].entry = coreUsed | voiceCore * 2 | SD_VP_VOLL;
                    dolbyVoiceBatch[1].value = 0;
                    dolbyVoiceBatch[2].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[2].entry = coreUsed | voiceCore * 2 | SD_VP_VOLR;
                    dolbyVoiceBatch[2].value = 0;

                    dolbyVoiceBatch[3].func = SD_BATCH_SETSWITCH;
                    dolbyVoiceBatch[3].entry = coreUsed | SD_S_KON;
                    dolbyVoiceBatch[3].value = 1 << voiceCore;

                    dolbyVoiceBatch[4].func = SD_BATCH_SETADDR;
                    dolbyVoiceBatch[4].entry = coreUsed | voiceCore * 2 | SD_VA_LSAX;
                    dolbyVoiceBatch[4].value = pSfxVar->voiceList[wVoice].dwStoreLoopAddress;

                    dolbyVoiceBatch[5].func = SD_BATCH_SETPARAM;
                    dolbyVoiceBatch[5].entry = coreUsed | voiceCore * 2 | SD_VP_PITCH;
                    dolbyVoiceBatch[5].value = pSfxVar->voiceList[wVoice].wPitch;

                    FlushCache(WRITEBACK_DCACHE);
                    sceSdTransToIOP(dolbyVoiceBatch, gIOPBatchBuffer, sizeof(dolbyVoiceBatch), 1);
                    sceSdRemote(1, rSdProcBatch, gIOPBatchBuffer, gIOPBatchReturns, 6);
                }
            }
        } else {
            s32 avgVol;

            avgVol = (wRearLeftVol + wRearRightVol) / 2;

            wLeftVol = avgVol;
            wRightVol = -avgVol;

            wVoice = pSfxVar->playList[wPlayId].bVoice2;
            if (pSfxVar->voiceList[wVoice].wPlayId == wPlayId) {
                pSfxVar->voiceList[wVoice].wLeftVol = wLeftVol;
                pSfxVar->voiceList[wVoice].wRightVol = wRightVol;
                pSfxVar->voiceList[wVoice].bVolChanged = 1;
            }
        }
    }
}

/*
================
Big2Little

Turns the bytes of a number round: the header of a VAG file has its highest byte first
================
*/
static s32 Big2Little(s32 dwNum)
{
    return (((u32) dwNum & 0xFF000000) >> 24) | ((dwNum & 0xFF0000) >> 8) | ((dwNum & 0xFF00) << 8) | ((dwNum & 0xFF) << 24);
}

/*
================
GetFreePlayId

Returns the first number that no sound has, or -1 when all 48 are taken
================
*/
static s16 GetFreePlayId(void)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wPlayId = 0;

    while (pSfxVar->playList[wPlayId].wControlFlags & 1) {
        wPlayId++;
        if (wPlayId == 48) {
            return -1;
        }
    }
    return wPlayId;
}

/*
================
GetFreeVoice

Returns a voice for sound inputPlayId; voices 22, 23, 46 and 47 are never given out. When all are busy the quietest one without a priority is taken
from its sound, if it is quieter than the new one would be. whichVoice is 1 or 2 for the front or rear voice of a sound in surround, and 0 for the
only one. Returns -1 when the new sound is the quietest itself
================
*/
static s16 GetFreeVoice(s16 inputPlayId, s32 whichVoice)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoice = 0;
    s16 wFound = 1;

    while (pSfxVar->voiceList[wVoice].wFlags & 1) {
        wVoice++;

        if (wVoice == 23 || wVoice == 47 || wVoice == 22 || wVoice == 46) {
            wVoice++;
        }

        if (wVoice == 48) {
            wFound = 0;
            break;
        }
    }

    if (!wFound) {
        s16 wPlay;
        s32 voiceCore;
        s32 coreUsed;
        s32 ct;
        s32 leastVol;
        s32 stealId;
        s16 wInputLVol;
        s16 wInputRVol;
        s16 wInputVol;
        s32 highestVol;
        s16 wLRPan;    // our name
        s16 wFBPan;    // our name

        leastVol = 0x3FFF;
        stealId = -1;

        wInputLVol = 0;
        wInputRVol = 0;

        wVoice = 0;

        for (ct = 0; ct < 48; ct++) {
            if (pSfxVar->voiceList[ct].wPlayId != -1) {
                if (pSfxVar->voiceList[ct].dwPriority == 0) {
                    if (pSfxVar->voiceList[ct].wLeftVol > pSfxVar->voiceList[ct].wRightVol) {
                        highestVol = pSfxVar->voiceList[ct].wLeftVol;
                    } else {
                        highestVol = pSfxVar->voiceList[ct].wRightVol;
                    }

                    if (highestVol < leastVol) {
                        leastVol = highestVol;
                        stealId = ct;
                    }
                }
            }
        }

        wInputVol = pSfxVar->playList[inputPlayId].bVol * 64;
        wLRPan = pSfxVar->playList[inputPlayId].bLRPan;
        wFBPan = pSfxVar->playList[inputPlayId].bFBPan;

        if (whichVoice == 0) {
            wInputLVol = wInputVol * pbStereoLookup[wLRPan] >> 8;
            wInputRVol = wInputVol * pbStereoLookup[30 - wLRPan] >> 8;
        } else if (whichVoice == 1) {
            if (wFBPan < 15) {
                wInputVol = wInputVol * wFBPan / 15;
            }
            wInputLVol = wInputVol * pbStereoLookup[wLRPan] >> 8;
            wInputRVol = wInputVol * pbStereoLookup[30 - wLRPan] >> 8;
        }

        if (wInputLVol > wInputRVol) {
            highestVol = wInputLVol;
        } else {
            highestVol = wInputRVol;
        }

        if (highestVol < leastVol) {
            wVoice = -1;
            stealId = -1;

            if (whichVoice == 0) {
                pSfxVar->playList[inputPlayId].bVoice1 = -1;
                pSfxVar->playList[inputPlayId].dwStolen = 0;
                pSfxVar->playList[inputPlayId].wControlFlags = 0;
            }
        }

        if (stealId != -1) {
            wVoice = stealId;
            wPlay = pSfxVar->voiceList[wVoice].wPlayId;

            if (pSfxVar->playList[wPlay].bVoice1 == wVoice) {
                pSfxVar->playList[wPlay].dwStolen = 1;
            }
            if (pSfxVar->playList[wPlay].bVoice2 == wVoice) {
                pSfxVar->playList[wPlay].dwStolen = 2;
            }

            if (!(pSfxVar->playList[wPlay].wControlFlags & 2)) {
                pSfxVar->playList[wPlay].wControlFlags = 0;
                pSfxVar->playList[wPlay].bVoice1 = -1;
                pSfxVar->playList[wPlay].bVoice2 = -1;
                pSfxVar->playList[wPlay].dwStolen = 0;
            }

            if (wVoice >= 24) {
                voiceCore = wVoice - 24;
                coreUsed = 1;
            } else {
                voiceCore = wVoice;
                coreUsed = 0;
            }

            sceSdRemote(1, rSdSetSwitch, coreUsed | SD_S_KOFF, 1 << voiceCore);

            pSfxVar->voiceList[wVoice].wFlags = 0;
            pSfxVar->voiceList[wVoice].wDelay = 0;
            pSfxVar->voiceList[wVoice].bVolChanged = 0;
            pSfxVar->voiceList[wVoice].bVolKeep = 0;
            pSfxVar->voiceList[wVoice].dwEverlasting = 0;
            pSfxVar->voiceList[wVoice].wPlayId = -1;
            pSfxVar->voiceList[wVoice].dwPriority = 0;
        }
    }

    return wVoice;
}

/*
================
SfxStealVoice

For a sound that has lost a voice to another one: returns playId when it can go on, else forgets it and returns -1
================
*/
s32 SfxStealVoice(s32 playId)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (pSfxVar->playList[playId].dwStolen) {
        if (pSfxVar->mode == 2 && (pSfxVar->playList[playId].wEffectFlags & 0x40)) {
            pSfxVar->playList[playId].dwStolen = 0;
            return playId;
        }
        pSfxVar->playList[playId].bVoice1 = -1;
        pSfxVar->playList[playId].bVoice2 = -1;
        pSfxVar->playList[playId].dwStolen = 0;
        pSfxVar->playList[playId].wControlFlags = 0;
        return -1;
    }
    return playId;
}

/*
================
SfxDetermineLoop

Returns whether a VAG file loops: it doesn't if it ends with one of the two blocks that mark a plain end
================
*/
s32 SfxDetermineLoop(void *pVagPtr, s32 dwSize)
{
    s32 loopct = 0;
    s32 loopct2 = 0;
    char noloopEndType1[16];
    char noloopEndType2[16];
    char tempBuf[16];
    char *temp1;

    for (loopct = 0; loopct < 16; loopct++) {
        if (loopct == 0) {
            noloopEndType1[loopct] = 7;
            noloopEndType2[loopct] = 0;
        } else {
            noloopEndType1[loopct] = 0;
            noloopEndType2[loopct] = 0x77;
        }
    }

    temp1 = (char *) pVagPtr + (dwSize + 33);

    for (loopct = 0; loopct < 15; loopct++) {
        tempBuf[loopct] = temp1[loopct];
    }

    for (loopct = 0; loopct < 15; loopct++) {
        if (tempBuf[loopct] != noloopEndType1[loopct]) {
            for (loopct2 = 0; loopct2 < 15; loopct2++) {
                if (tempBuf[loopct2] != noloopEndType2[loopct2]) {
                    break;
                }
            }
            break;
        }
    }

    if (loopct == 15 || loopct2 == 15) {
        return 0;
    }
    return 1;
}

/*
================
SfxInitDynamicLoop

Keeps the parameter for the changing loop of a sample, if it loops
================
*/
void SfxInitDynamicLoop(s32 effectId, s32 loopParam)
{
    sSfxClass *pSfxVar = &gSfxVar;

    if (pSfxVar->effectList[effectId].dwLoop) {
        pSfxVar->effectList[effectId].dwLoopParam = loopParam;
    } else {
        pSfxVar->effectList[effectId].dwLoopParam = 0;
    }
}

/*
================
SfxStoreAddress

Notes where the samples that have been loaded end: with type 0 those that stay, else those of the level. noVags is the number of all of them
================
*/
void SfxStoreAddress(s32 noVags, s32 type)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 address;
    s32 size;

    if (type == 0) {
        address = pSfxVar->effectList[noVags - 1].dwAddr;
        size = pSfxVar->effectList[noVags - 1].dwSize;

        address += size;

        pSfxVar->endOfGenericAddr = (address + 3) & 0xFFFFFFFC;
        pSfxVar->startOfGenericAddr = pSfxVar->effectList[0].dwAddr;
        pSfxVar->endOfAmbientAddr = address;
        pSfxVar->firstAmbientIndex = noVags - 1;
        pSfxVar->lastAmbientIndex = noVags - 1;
    } else {
        address = pSfxVar->effectList[noVags - 1].dwAddr;
        size = pSfxVar->effectList[noVags - 1].dwSize;

        pSfxVar->endOfAmbientAddr = address + size;
        pSfxVar->lastAmbientIndex = noVags - 1;
    }
}

/*
================
SfxClearSram

Forgets the samples from no on, and gives the memory behind those that stay free again
================
*/
void SfxClearSram(s32 no)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 i;

    pSfxVar->firstAmbientIndex = no;

    for (i = pSfxVar->lastAmbientIndex; i >= pSfxVar->firstAmbientIndex; i--) {
        pSfxVar->effectList[i].dwSize = 0;
        pSfxVar->effectList[i].dwImgAddr = 0;
        pSfxVar->effectList[i].dwImgSize = 0;
        pSfxVar->effectList[i].dwLoop = 0;
    }

    pSfxVar->endOfAmbientAddr = pSfxVar->endOfGenericAddr;
    pSfxVar->SPUCurrentAddr = pSfxVar->endOfGenericAddr;
}

/*
================
SfxStopNow

Ends a sound at once, without its release
================
*/
void SfxStopNow(s16 wPlayId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wVoiceId;

    if (!pSfxVar->bInitOk || wPlayId == -1) {
        return;
    }

    if (wPlayId < 0 || wPlayId >= 48) {
        return;
    }

    wVoiceId = pSfxVar->playList[wPlayId].bVoice1;

    if (wVoiceId >= 0) {
        if (pSfxVar->voiceList[wVoiceId].dwEverlasting & 0x10000) {
            pSfxVar->dontStopSfxVoiceId = wVoiceId;
        }

        if (pSfxVar->voiceList[wVoiceId].wPlayId == wPlayId) {
            pSfxVar->voiceList[wVoiceId].wFlags = 0;
            pSfxVar->voiceList[wVoiceId].wDelay = 0;
            pSfxVar->voiceList[wVoiceId].bVolChanged = 0;
            pSfxVar->voiceList[wVoiceId].bStopNow = 1;
            pSfxVar->voiceList[wVoiceId].dwADSRFadeWait = 0;
            pSfxVar->voiceList[wVoiceId].wPlayId = -1;
        }
    }

    wVoiceId = pSfxVar->playList[wPlayId].bVoice2;

    if (wVoiceId >= 0) {
        if (pSfxVar->voiceList[wVoiceId].wPlayId == wPlayId) {
            pSfxVar->voiceList[wVoiceId].wFlags = 0;
            pSfxVar->voiceList[wVoiceId].wDelay = 0;
            pSfxVar->voiceList[wVoiceId].bVolChanged = 0;
            pSfxVar->voiceList[wVoiceId].bStopNow = 1;
            pSfxVar->voiceList[wVoiceId].dwADSRFadeWait = 0;
            pSfxVar->voiceList[wVoiceId].wPlayId = -1;
        }
    }

    pSfxVar->playList[wPlayId].bVoice1 = -1;
    pSfxVar->playList[wPlayId].bVoice2 = -1;
    pSfxVar->playList[wPlayId].wControlFlags = 0;
}

/*
================
SfxStopVoice

Ends a voice within the next four frames: the sound on it can be heard fading out
================
*/
static void SfxStopVoice(s16 wVoiceId)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s16 wPlayId = pSfxVar->voiceList[wVoiceId].wPlayId;    // our name, and nothing reads it

    if (!pSfxVar->bInitOk || wVoiceId < 0 || wVoiceId >= 48) {
        return;
    }

    pSfxVar->voiceList[wVoiceId].wFlags = 0;
    pSfxVar->voiceList[wVoiceId].wDelay = 0;
    pSfxVar->voiceList[wVoiceId].bVolChanged = 0;
    pSfxVar->voiceList[wVoiceId].bStopNow = 1;
    pSfxVar->voiceList[wVoiceId].dwADSRFadeWait = 4;
    pSfxVar->voiceList[wVoiceId].wPlayId = -1;
    pSfxVar->voiceList[wVoiceId].dwDry = 0;
}

/*
================
SfxKillAllChannels

Ends the voices 0 to 22 of both cores, but for dontStopSfxVoiceId if there is one
================
*/
void SfxKillAllChannels(void)
{
    s32 channels = 0x7FFFFF;

    if (gSfxVar.dontStopSfxVoiceId == -1) {
        sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_0, channels);
        sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_1, channels);
    } else {
        s32 flags = 0x7FFFFF;

        if (gSfxVar.dontStopSfxVoiceId >= 24) {
            sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_0, channels);
            // BUG: 24 isn't taken off, so another voice or none is spared
            channels = flags & ~(1 << gSfxVar.dontStopSfxVoiceId);
            sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_1, channels);
        } else {
            sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_1, channels);
            flags = channels & ~(1 << gSfxVar.dontStopSfxVoiceId);
            sceSdRemote(1, rSdSetSwitch, SD_S_KOFF | SD_CORE_0, flags);
        }
    }
}

/*
================
SfxReInitReverb

The same as SfxInitReverb with the kind of reverb that SfxSetReverbAttr has set
================
*/
void SfxReInitReverb(void)
{
    sceSdEffectAttr reverbAttr;

    reverbAttr.core = 0;
    reverbAttr.mode = gSfxVar.reverbAttr.mode;
    reverbAttr.depth_L = 0;
    reverbAttr.depth_R = 0;
    reverbAttr.delay = 0;
    reverbAttr.feedback = 0;

    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_0, &reverbAttr);
    sceSdRemote(1, rSdSetEffectAttr, SD_CORE_1, &reverbAttr);

    sceSdRemote(1, rSdClearEffectWorkArea, SD_CORE_0, 0, reverbAttr.mode);
    sceSdRemote(1, rSdClearEffectWorkArea, SD_CORE_1, 0, reverbAttr.mode);

    sceSdRemote(1, rSdSetCoreAttr, SD_C_EFFECT_ENABLE | SD_CORE_0, 1);
    sceSdRemote(1, rSdSetCoreAttr, SD_C_EFFECT_ENABLE | SD_CORE_1, 1);

    sceSdRemote(1, rSdSetParam, SD_P_EVOLL | SD_CORE_0, reverbAttr.depth_L);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLR | SD_CORE_0, reverbAttr.depth_R);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLL | SD_CORE_1, reverbAttr.depth_L);
    sceSdRemote(1, rSdSetParam, SD_P_EVOLR | SD_CORE_1, reverbAttr.depth_R);

    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXEL | SD_CORE_0, 0x3FFFFF);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXER | SD_CORE_0, 0x3FFFFF);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXEL | SD_CORE_1, 0x3FFFFF);
    sceSdRemote(1, rSdSetSwitch, SD_S_VMIXER | SD_CORE_1, 0x3FFFFF);
}

/*
================
SfxGetLoopAddress

Looks in a VAG file for the block where its loop starts, and keeps its place in the sound processor's memory. A sound without such a block
gets 0
================
*/
static void SfxGetLoopAddress(s32 wSampleId, char *pMem)
{
    sSfxClass *pSfxVar = &gSfxVar;
    s32 ct;
    s32 loopFound = 0;
    char *pMemOld;

    pMem += sizeof(sVagHdr);
    pMemOld = pMem;

    for (ct = 0; ct < pSfxVar->effectList[wSampleId].dwSize; ct += 16) {
        pMem = pMemOld + ct;
        if (pMem[1] & 4) {
            loopFound = 1;
            break;
        }
    }

    if (!loopFound) {
        pSfxVar->effectList[wSampleId].dwLoopAddr = 0;
    } else if (pSfxVar->effectList[wSampleId].dwLoop == 0) {
        pSfxVar->effectList[wSampleId].dwLoopAddr = 0;
    } else {
        pSfxVar->effectList[wSampleId].dwLoopAddr = pSfxVar->effectList[wSampleId].dwAddr + ct;
    }
}

/*
================
SfxTransferEditor

Copies a VAG file of size bytes into the sound processor's memory as effect effectNum, for an editor of sounds
================
*/
void SfxTransferEditor(void *pVagPtr, s32 effectNum, s32 size)
{
    u32 IOPbuffer;

    gSfxVar.effectList[effectNum].dwAddr = gSfxVar.SPUCurrentAddr;
    gSfxVar.effectList[effectNum].dwSize = size;

    FlushCache(WRITEBACK_DCACHE);
    IOPbuffer = (u32) sceSifAllocIopHeap(size);
    printf("Allocated IOP memory at : 0x%x\n", IOPbuffer);
    sceSdTransToIOP((char *) pVagPtr + sizeof(sVagHdr), IOPbuffer, size, 1);

    printf("Sending 0x%x bytes to SPU RAM at 0x%x\n", size, gSfxVar.SPUCurrentAddr);

    sceSdRemote(1, rSdVoiceTrans, SD_CORE_1, SD_TRANS_MODE_WRITE, IOPbuffer, gSfxVar.SPUCurrentAddr, size);
    sceSdRemote(1, rSdVoiceTransStatus, SD_CORE_1, 1);

    sceSifFreeIopHeap((void *) IOPbuffer);

    gSfxVar.SPUCurrentAddr += size;
}

/*
================
SFX_TVAG

Does nothing in this version
================
*/
void SFX_TVAG(void)
{
}
