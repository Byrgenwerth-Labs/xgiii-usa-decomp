// XGMUSIC.c -- the music of the game: which track plays, its volume, fades, the mix of its channels, and what scripts do with it

#include "common.h"

char *fileList[23] = {
    "\\MUSIC\\VERDE.XA2;1", "\\MUSIC\\MEGALO.XA2;1", "\\MUSIC\\SIRIS.XA2;1", "\\MUSIC\\PASIPH.XA2;1",
    "\\MUSIC\\SPEEDO.XA2;1", "\\MUSIC\\OCEAN.XA2;1", "\\MUSIC\\CRYSTAL.XA2;1", "\\MUSIC\\ATRADA.XA2;1",
    "\\MUSIC\\PION.XA2;1", "\\MUSIC\\TUNDAR.XA2;1", "\\MUSIC\\LOADLOOP.XA2;1", "\\MUSIC\\FRONTEND.XA2;1",
    "\\MUSIC\\REPLAY.XA2;1", "\\MUSIC\\FLYVERDE.XA2;1", "\\MUSIC\\FLYMEGA.XA2;1", "\\MUSIC\\FLYSIRIS.XA2;1",
    "\\MUSIC\\FLYPASIP.XA2;1", "\\MUSIC\\FLYMUON.XA2;1", "\\MUSIC\\FLYOCEAN.XA2;1", "\\MUSIC\\FLYCRYST.XA2;1",
    "\\MUSIC\\FLYATRAD.XA2;1", "\\MUSIC\\FLYPION.XA2;1", "\\MUSIC\\FLYTUND.XA2;1"
};
int xgmusic_retG = 0;
sXGMusicClass gXGMusicVar;
static int xgmusic_rpc_argG[16];
sceSifQueueData qd;
unsigned char secondStack[2048];

/*
================
XGMusicInit

Starts the music: the thread that hears from the I/O processor, the music library, the state of volumes and fades and their tasks. Then looks up
where on the disc the first numFiles tracks of fileList are. Returns 0 if one is missing there, else 1
================
*/
s32 XGMusicInit(s32 numFiles)
{
    s32 fileNum;
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    XGMusicRPC();
    MusicInit();
    XGMusicInitLists();

    pXGMusicVar->vol = gGameDataVar.audio.volumeBGM * 64;
    pXGMusicVar->fadeVol = 1024;

    pXGMusicVar->userVol = gGameDataVar.audio.volumeBGM;

    pXGMusicVar->fade = 0;
    pXGMusicVar->preStart = 0;
    pXGMusicVar->alternate = 0;

    pXGMusicVar->originalVol = 256;
    pXGMusicVar->mixVol = 0;
    pXGMusicVar->volMixTracks = 0;

    pXGMusicVar->mixMode = 0;
    pXGMusicVar->mixRate = 0;
    pXGMusicVar->mixTrack = 0;

    pXGMusicVar->loading = 0;
    pXGMusicVar->bufferLow = 0;

    pXGMusicVar->fadeTarget = 1024;
    pXGMusicVar->oldFadeTarget = 1024;
    pXGMusicVar->oldFadeVol = 1024;
    pXGMusicVar->oldFadeStep = 0;

    pXGMusicVar->sonicFadeTarget = 1024;
    pXGMusicVar->sonicOldFadeTarget = 1024;
    pXGMusicVar->sonicFadeMasterVol = 1024;
    pXGMusicVar->sonicOldFadeMasterVol = 1024;
    pXGMusicVar->sonicFadeTime = 0;
    pXGMusicVar->sonicFadeMode = 0;
    pXGMusicVar->sonicFadeStep = 0;
    pXGMusicVar->fade2MasterVol = 1024;
    pXGMusicVar->sonicPauseStore = 1024;

    pXGMusicVar->mixStartTime = 0;

    TaskRTSet(&pXGMusicVar->fadeTask, XGMusicFadeTask, NULL, gGameVar.gameTimer.time);
    TaskSet(&pXGMusicVar->sonicFadeTask, XGMusicSonicFadeTask, NULL, gGameVar.gameTimer.time);

    for (fileNum = 0; fileNum < numFiles; fileNum++) {
        sFMFileCache *pCacheFile;
        bool bFileInCache;

        bFileInCache = false;
        for (pCacheFile = gFMVar.pFileCacheList; pCacheFile != NULL; pCacheFile = pCacheFile->pNext) {
            if (strcmp(pCacheFile->filename, pXGMusicVar->fileList[fileNum]) == 0) {
                pXGMusicVar->fileListCD[fileNum] = pCacheFile->start;
                pXGMusicVar->fileSizes[fileNum] = pCacheFile->length;
                bFileInCache = true;
                break;
            }
        }
        if (!bFileInCache) {
            return 0;
        }
    }

    pXGMusicVar->totalTracks = numFiles;
    return 1;
}

/*
================
XGMusicTerm

Ends the two tasks for fades
================
*/
void XGMusicTerm(void)
{
    TaskRTDelete(&gXGMusicVar.fadeTask);
    TaskDelete(&gXGMusicVar.sonicFadeTask);
}

/*
================
XGMusicInitLists

Copies the names of the tracks and gives each the usual ratio of 512
================
*/
void XGMusicInitLists(void)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;
    s32 levelCt;
    s32 ct;

    for (ct = 0; ct < 23; ct++) {
        pXGMusicVar->fileList[ct] = fileList[ct];
    }
    for (levelCt = 0; levelCt < 23; levelCt++) {
        pXGMusicVar->specialSizeRatio[levelCt] = 512;
    }
}

/*
================
XGMusicRPC

Starts the thread that takes the calls of the I/O processor's sound program
================
*/
void XGMusicRPC(void)
{
    struct ThreadParam params;
    int thread;    // our name

    params.entry = XGMusicThread;
    params.stack = secondStack;
    params.stackSize = sizeof(secondStack);
    params.initPriority = 32;
    params.gpReg = &_gp;
    thread = CreateThread(&params);
    StartThread(thread, NULL);
}

/*
================
XGMusicDispatch

Takes one call of the I/O processor: 0x8300 says that the buffer of the stream runs low, 0x8310 that it is filled again. The lowest four bits of the
command don't matter. The answer is always a 0
================
*/
static void *XGMusicDispatch(u32 command, void *data_, s32 size)
{
    s32 data = *(s32 *) data_;

    switch (command & 0xFFF0) {
    case 0x8300:
        XGMusicRPCBufferLow(data);
        break;
    case 0x8310:
        XGMusicRPCBufferOk(data);
        break;
    }
    return &xgmusic_retG;
}

/*
================
XGMusicThread

The thread for calls of the I/O processor: registers XGMusicDispatch for them and waits. It never comes back
================
*/
s32 XGMusicThread(void)
{
    sceSifServeData sd;
    sceSifQueueData qd;

    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifRegisterRpc(&sd, 0x54321, XGMusicDispatch, xgmusic_rpc_argG, NULL, NULL, &qd);
    sceSifRpcLoop(&qd);
    return 0;
}

/*
================
XGMusicRPCBufferLow

Notes that the I/O processor runs out of music
================
*/
void XGMusicRPCBufferLow(s32 data)
{
    gXGMusicVar.bufferLow = 1;
}

/*
================
XGMusicRPCBufferOk

Notes that the I/O processor has enough music again
================
*/
void XGMusicRPCBufferOk(s32 data)
{
    gXGMusicVar.bufferLow = 0;
}

/*
================
XGMusicPlay

Plays a track of fileList at the volume that the player has chosen
================
*/
void XGMusicPlay(s32 track)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->file = track;
    pXGMusicVar->channel = 0;
    pXGMusicVar->alternate = 0;

    MusicPlay((char *) pXGMusicVar->fileListCD[track], 0, 0);
    XGMusicSetVol(pXGMusicVar->userVol);

    pXGMusicVar->cdState = 1;
}

/*
================
XGMusicPlayLevel

Plays the track of a level, which counts from 1
================
*/
void XGMusicPlayLevel(s32 level)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;
    s32 file;

    file = level - 1;
    pXGMusicVar->file = file;
    pXGMusicVar->channel = 0;
    pXGMusicVar->alternate = 0;

    MusicPlay((char *) pXGMusicVar->fileListCD[file], 0, 0);
    XGMusicSetVol(pXGMusicVar->userVol);

    pXGMusicVar->cdState = 1;
}

/*
================
XGMusicPlayTrackEdit

Does nothing in this version
================
*/
void XGMusicPlayTrackEdit(s32 which)
{
}

/*
================
XGMusicPause

Pauses the music if some plays. The parameter isn't used: the music stops at once
================
*/
void XGMusicPause(s32 fade)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;    // our name

    if (pXGMusicVar->cdState != 0) {
        MusicPause(0);
        pXGMusicVar->cdState = 2;
    }
}

/*
================
XGMusicResume

Goes on with music that was paused. The parameter isn't used
================
*/
void XGMusicResume(s32 fade)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;    // our name

    if (pXGMusicVar->cdState != 0) {
        MusicPause(1);
        pXGMusicVar->cdState = 1;
    }
}

/*
================
XGMusicChain

Fades the music out within rate milliseconds; then track secondXA follows
================
*/
void XGMusicChain(s32 secondXA, s32 rate, tTime time)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->chainTo = secondXA;
    XGMusicFadeSet(rate, 0, 3, time);
}

/*
================
XGMusicFadeControl

Does nothing: XGMusicFadeTask does the fades
================
*/
void XGMusicFadeControl(void)
{
}

/*
================
XGMusicFadeInit

Ends a fade: full volume, and nothing left of the one before
================
*/
void XGMusicFadeInit(void)
{
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;

    pXGMusicVars->fadeVol = 1024;
    XGMusicSetVol(gXGMusicVar.userVol);

    pXGMusicVars->fadeTarget = 1024;
    pXGMusicVars->oldFadeTarget = 1024;
    pXGMusicVars->oldFadeVol = 1024;
    pXGMusicVars->oldFadeStep = 0;
}

/*
================
XGMusicFadeSetVol

Sets the volume of the fade, 1024 for full, and applies it
================
*/
void XGMusicFadeSetVol(s32 val)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->fadeVol = val;
    XGMusicSetVol(pXGMusicVar->userVol);
}

/*
================
XGMusicSonicFadeSetVol

Sets the volume of the second fade, for the sonic boom, 1024 for full, and applies it
================
*/
void XGMusicSonicFadeSetVol(s32 val)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->fade2MasterVol = val;
    pXGMusicVar->sonicPauseStore = val;
    XGMusicSetVol(pXGMusicVar->userVol);
}

/*
================
XGMusicFadeSet

Starts a fade to targetVol, 1024 for full, that takes duration, in milliseconds. A fade that is still under way is taken into account: the new one
gets only the part of the time that the rest of the way needs. stop says what happens at the end of a fade to silence: 0 nothing, 1 pause, 2 stop, 3
stop and fade in again. With 4 the track of chainTo starts when the volume begins to rise
================
*/
void XGMusicFadeSet(s32 duration, s32 targetVol, s32 stop, tTime time)
{
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;
    s32 steps;
    s32 diff;

    pXGMusicVars->fadeTime = time + duration;
    pXGMusicVars->fadeTarget = targetVol;

    diff = targetVol - pXGMusicVars->fadeVol;

    if (diff < 0) {
        pXGMusicVars->fadeMode = 1;
    } else if (diff > 0) {
        XGMusicResume(0);
        pXGMusicVars->fadeMode = 2;
    } else {
        pXGMusicVars->fadeVol = targetVol;
        pXGMusicVars->oldFadeTarget = targetVol;
        pXGMusicVars->oldFadeVol = targetVol;
        XGMusicFadeSetVol(targetVol);
    }

    steps = duration / 60;
    if (steps == 0) {
        steps = 1;
    }
    pXGMusicVars->fadeStep = ABS(diff) / steps;

    if (pXGMusicVars->oldFadeTarget != pXGMusicVars->fadeVol) {
        s32 range;
        s32 percent;

        range = ABS(pXGMusicVars->oldFadeVol - pXGMusicVars->oldFadeTarget);
        if (range == 0) {
            percent = 100;
        } else {
            percent = ABS(pXGMusicVars->oldFadeTarget - pXGMusicVars->fadeVol) * 100 / range;
            percent = 100 - percent;
        }

        duration = duration * percent / 100;
        if (duration == 0) {
            return;
        }

        pXGMusicVars->fadeTime = pXGMusicVars->fadeTask.time + duration;
        pXGMusicVars->fadeStep = pXGMusicVars->oldFadeStep;
    } else if (pXGMusicVars->fadeTask.flags & TASK_IN_LIST) {
        pXGMusicVars->fadeTime = pXGMusicVars->fadeTask.time + duration;
    } else {
        pXGMusicVars->fadeTask.time = time + 60;
        TaskRTCachedInsert(&pXGMusicVars->fadeTask);
    }

    pXGMusicVars->oldFadeTarget = pXGMusicVars->fadeTarget;
    pXGMusicVars->oldFadeVol = pXGMusicVars->fadeVol;
    pXGMusicVars->oldFadeStep = pXGMusicVars->fadeStep;

    pXGMusicVars->fadeStopAtEnd = stop;
}

/*
================
XGMusicFadeTask

The task of a fade: one step every 60 milliseconds, until the time is over; then what fadeStopAtEnd asks for
================
*/
void XGMusicFadeTask(s32 pause, tTime time)
{
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;

    if (time > pXGMusicVars->fadeTime) {
        pXGMusicVars->fadeVol = pXGMusicVars->fadeTarget;
        pXGMusicVars->oldFadeTarget = pXGMusicVars->fadeTarget;
        pXGMusicVars->oldFadeVol = pXGMusicVars->fadeTarget;
        XGMusicFadeSetVol(pXGMusicVars->fadeTarget);

        if (pXGMusicVars->fadeMode == 1 && pXGMusicVars->fadeTarget == 0) {
            if (pXGMusicVars->fadeStopAtEnd == 2) {
                XGMusicStop(0);
                XGMusicFadeInit();
            }
            if (pXGMusicVars->fadeStopAtEnd == 1) {
                XGMusicPause(0);
            }
            if (pXGMusicVars->fadeStopAtEnd == 3) {
                XGMusicStop(1);
                XGMusicFadeSet(500, 1024, 4, time);
            }
        }
        return;
    }

    if (pXGMusicVars->fadeMode == 1) {
        pXGMusicVars->fadeVol -= pXGMusicVars->fadeStep;
        if (pXGMusicVars->fadeVol < pXGMusicVars->fadeTarget) {
            pXGMusicVars->fadeVol = pXGMusicVars->fadeTarget;
        }
        XGMusicFadeSetVol(pXGMusicVars->fadeVol);
    }
    if (pXGMusicVars->fadeMode == 2) {
        if (pXGMusicVars->fadeStopAtEnd == 4) {
            XGMusicPlay(pXGMusicVars->chainTo);
            pXGMusicVars->fadeStopAtEnd = 3;
        }
        pXGMusicVars->fadeVol += pXGMusicVars->fadeStep;
        if (pXGMusicVars->fadeVol > pXGMusicVars->fadeTarget) {
            pXGMusicVars->fadeVol = pXGMusicVars->fadeTarget;
        }
        XGMusicFadeSetVol(pXGMusicVars->fadeVol);
    }

    pXGMusicVars->fadeTask.time = time + 60;
    TaskRTCachedInsert(&pXGMusicVars->fadeTask);
}

/*
================
XGMusicSonicFadeSet

Starts the second fade, for the sonic boom, to targetVol, 1024 for full. It works like XGMusicFadeSet, but its task runs on the game's time, and
nothing follows at its end
================
*/
void XGMusicSonicFadeSet(s32 duration, s32 targetVol, tTime time)
{
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;
    s32 steps;
    s32 diff;

    pXGMusicVars->sonicFadeTime = time + duration;
    pXGMusicVars->sonicFadeTarget = targetVol;

    diff = targetVol - pXGMusicVars->fade2MasterVol;

    if (diff < 0) {
        pXGMusicVars->sonicFadeMode = 1;
    } else if (diff > 0) {
        XGMusicResume(0);
        pXGMusicVars->sonicFadeMode = 2;
    } else {
        return;
    }

    steps = duration / 60;
    if (steps == 0) {
        steps = 1;
    }
    pXGMusicVars->sonicFadeStep = ABS(diff) / steps;

    if (pXGMusicVars->sonicOldFadeTarget != pXGMusicVars->fade2MasterVol) {
        s32 range;
        s32 percent;

        range = ABS(pXGMusicVars->sonicOldFadeMasterVol - pXGMusicVars->sonicOldFadeTarget);
        if (range == 0) {
            percent = 100;
        } else {
            percent = ABS(pXGMusicVars->sonicOldFadeTarget - pXGMusicVars->fade2MasterVol) * 100 / range;
            percent = 100 - percent;
        }

        duration = duration * percent / 100;
        if (duration == 0) {
            return;
        }

        pXGMusicVars->sonicFadeTime = pXGMusicVars->sonicFadeTask.time + duration;
        pXGMusicVars->sonicFadeStep = pXGMusicVars->sonicOldFadeStep;
    } else if (pXGMusicVars->sonicFadeTask.flags & TASK_IN_LIST) {
        pXGMusicVars->sonicFadeTime = pXGMusicVars->sonicFadeTask.time + duration;
    } else {
        pXGMusicVars->sonicFadeTask.time = time + 60;
        TaskCachedInsert(&pXGMusicVars->sonicFadeTask);
    }

    pXGMusicVars->sonicOldFadeTarget = pXGMusicVars->sonicFadeTarget;
    pXGMusicVars->sonicOldFadeMasterVol = pXGMusicVars->fade2MasterVol;
    pXGMusicVars->sonicOldFadeStep = pXGMusicVars->sonicFadeStep;
}

/*
================
XGMusicSonicFadeTask

The task of the second fade: one step every 60 milliseconds, until the time is over
================
*/
void XGMusicSonicFadeTask(s32 pause, tTime time)
{
    sXGMusicClass *pXGMusicVars = &gXGMusicVar;

    if (time > pXGMusicVars->sonicFadeTime) {
        pXGMusicVars->fade2MasterVol = pXGMusicVars->sonicFadeTarget;
        pXGMusicVars->sonicOldFadeTarget = pXGMusicVars->sonicFadeTarget;
        pXGMusicVars->sonicOldFadeMasterVol = pXGMusicVars->sonicFadeTarget;
        XGMusicSonicFadeSetVol(pXGMusicVars->sonicFadeTarget);
        return;
    }

    if (pXGMusicVars->sonicFadeMode == 1) {
        pXGMusicVars->fade2MasterVol -= pXGMusicVars->sonicFadeStep;
        if (pXGMusicVars->fade2MasterVol < pXGMusicVars->sonicFadeTarget) {
            pXGMusicVars->fade2MasterVol = pXGMusicVars->sonicFadeTarget;
        }
        XGMusicSonicFadeSetVol(pXGMusicVars->fade2MasterVol);
    }
    if (pXGMusicVars->sonicFadeMode == 2) {
        pXGMusicVars->fade2MasterVol += pXGMusicVars->sonicFadeStep;
        if (pXGMusicVars->fade2MasterVol > pXGMusicVars->sonicFadeTarget) {
            pXGMusicVars->fade2MasterVol = pXGMusicVars->sonicFadeTarget;
        }
        XGMusicSonicFadeSetVol(pXGMusicVars->fade2MasterVol);
    }

    pXGMusicVars->sonicFadeTask.time = time + 60;
    TaskCachedInsert(&pXGMusicVars->sonicFadeTask);
}

/*
================
XGMusicModifyVolume

Does nothing in this version
================
*/
void XGMusicModifyVolume(s32 fade, s32 flag)
{
}

/*
================
XGMusicSetVol

Sets the volume of the music, 0 to 256, and sends it, lowered by both fades, to the I/O processor
================
*/
void XGMusicSetVol(s32 vol)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;
    s32 actualVol;

    vol = vol * 64;
    pXGMusicVar->vol = vol;

    if (vol == 0x4000) {
        actualVol = 0x3FFF * pXGMusicVar->fadeVol / 1024;
        actualVol = actualVol * pXGMusicVar->fade2MasterVol / 1024;
        MusicRPC(0xB0, actualVol);
    } else {
        actualVol = vol * pXGMusicVar->fadeVol / 1024;
        actualVol = actualVol * pXGMusicVar->fade2MasterVol / 1024;
        MusicRPC(0xB0, actualVol);
    }
}

/*
================
XGMusicSetVolMix

Sets the volume of the additional channels of the music, 0 to 256, and sends it, scaled by that of the effects, to the I/O processor. Does nothing
when no such channel plays, unless override is set
================
*/
void XGMusicSetVolMix(s32 vol, s32 override)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;
    sSfxClass *pSfxVar = &gSfxVar;
    s32 actualVol;    // our name

    if (pXGMusicVar->mixTrack != 0 || override != 0) {
        vol = vol * 64;
        pXGMusicVar->volMixTracks = vol;
        if (vol == 0x4000) {
            actualVol = 0x3FFF * pSfxVar->bMasterVol / 255;
            MusicRPC(0x8200, actualVol);
        } else {
            actualVol = vol * pSfxVar->bMasterVol / 255;
            MusicRPC(0x8200, actualVol);
        }
    }
}

/*
================
XGMusicMix

Sets how loud the main channels and the additional one are, 0 to 256, if that differs from before
================
*/
void XGMusicMix(s16 original, s16 mix)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    if (original != pXGMusicVar->originalVol || mix != pXGMusicVar->mixVol) {
        MusicMix(original, mix);
    }
    pXGMusicVar->originalVol = original;
    pXGMusicVar->mixVol = mix;
}

/*
================
XGMusicStop

Stops the music. mixKill goes to MusicStop: 1 where another track follows or the level ends
================
*/
void XGMusicStop(s32 mixKill)
{
    MusicStop(mixKill);
    gXGMusicVar.cdState = 0;
}

/*
================
XGMusicInitStream

Prepares the stream for music
================
*/
void XGMusicInitStream(void)
{
    MusicInitStream(0);
}

/*
================
XGMusicMixADSR

Sets how fast a channel comes in and goes out
================
*/
void XGMusicMixADSR(s32 rampUp, s32 rampDown)
{
    MusicMixADSR(rampUp, rampDown);
}

/*
================
XGMusicMixInitLevel

Sets the volume of the additional channel 3 of the music: full in the levels 2, 4, 6, 7 and 10, silent in the others
================
*/
void XGMusicMixInitLevel(s32 level)
{
    s32 mixLevel;

    switch (level) {
    case 2:
    case 4:
    case 6:
    case 7:
    case 10:
        mixLevel = 256;
        break;
    default:
        mixLevel = 0;
        break;
    }

    XGMusicSetVolMix(gXGSfxVar.userVol, 1);
    XGMusicScriptMix(3, mixLevel);
}

/*
================
XGMusicControl

The music's work for each tick: the library's own, and the start of the level's mix when its time has come
================
*/
void XGMusicControl(tTime time)
{
    MusicPoll();

    if (gXGMusicVar.mixStartTime != 0 && gXGMusicVar.mixStartTime < time) {
        XGMusicMixInitLevel(gGameVar.level);
        gXGMusicVar.mixStartTime = 0;
    }
}

/*
================
XGMusicLvlTerm

Stops the music at the end of a level, resets volumes and fades, and ends those tasks for fades that would still run
================
*/
void XGMusicLvlTerm(void)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    MusicMix(256, 0);
    XGMusicStop(1);

    pXGMusicVar->sonicFadeTarget = 1024;
    pXGMusicVar->sonicOldFadeTarget = 1024;
    pXGMusicVar->sonicFadeMasterVol = 1024;
    pXGMusicVar->sonicOldFadeMasterVol = 1024;
    pXGMusicVar->sonicFadeTime = 0;
    pXGMusicVar->sonicFadeMode = 0;
    pXGMusicVar->sonicFadeStep = 0;
    pXGMusicVar->fade2MasterVol = 1024;
    pXGMusicVar->sonicPauseStore = 1024;

    pXGMusicVar->fadeVol = 1024;
    pXGMusicVar->fade = 0;
    pXGMusicVar->fadeTarget = 1024;
    pXGMusicVar->oldFadeTarget = 1024;
    pXGMusicVar->oldFadeVol = 1024;
    pXGMusicVar->oldFadeStep = 0;
    pXGMusicVar->vol = pXGMusicVar->userVol * 64;

    if (gGameVar.pauseTimer.time < pXGMusicVar->fadeTask.time) {
        TaskRTDelete(&pXGMusicVar->fadeTask);
    }
    if (gGameVar.gameTimer.time < pXGMusicVar->sonicFadeTask.time) {
        TaskDelete(&pXGMusicVar->sonicFadeTask);
    }
}

/*
================
XGMusicLvlInit

Prepares the tasks for fades for a new level
================
*/
void XGMusicLvlInit(void)
{
    gXGMusicVar.play321 = 0;
    TaskRTSet(&gXGMusicVar.fadeTask, XGMusicFadeTask, NULL, gGameVar.gameTimer.time);
    TaskSet(&gXGMusicVar.sonicFadeTask, XGMusicSonicFadeTask, NULL, gGameVar.gameTimer.time);
}

/*
================
XGMusicMixFadeUp

Lets an additional channel come in: XGMusicMixControl adds rate to its volume each time
================
*/
void XGMusicMixFadeUp(s32 rate, s32 mixTrack)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->mixMode = 2;
    pXGMusicVar->mixRate = rate;
    pXGMusicVar->mixTrack = mixTrack;
    MusicMixTrack(mixTrack);
}

/*
================
XGMusicMixFadeDown

Lets an additional channel go out: XGMusicMixControl takes rate from its volume each time
================
*/
void XGMusicMixFadeDown(s32 rate, s32 mixTrack)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    pXGMusicVar->mixMode = 3;
    pXGMusicVar->mixRate = rate;
    pXGMusicVar->mixTrack = mixTrack;
}

/*
================
XGMusicMixControl

Takes the fade of the additional channel one step further. mixMode is 2 on the way up and 3 on the way down; at the end it is 1 or 0
================
*/
void XGMusicMixControl(void)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    if (pXGMusicVar->mixMode < 2) {
        return;
    }

    if (pXGMusicVar->mixMode == 2) {
        pXGMusicVar->mixVol += pXGMusicVar->mixRate;
        if (pXGMusicVar->mixVol > 256) {
            pXGMusicVar->mixVol = 256;
            pXGMusicVar->mixMode = 1;
        }
    }
    if (pXGMusicVar->mixMode == 3) {
        pXGMusicVar->mixVol -= pXGMusicVar->mixRate;
        if (pXGMusicVar->mixVol < 0) {
            pXGMusicVar->mixVol = 0;
            pXGMusicVar->mixMode = 0;
        }
    }
    MusicMix(pXGMusicVar->originalVol, pXGMusicVar->mixVol);
}

/*
================
XGMusicScriptPlay

For scripts: plays a track
================
*/
void XGMusicScriptPlay(s32 track)
{
    XGMusicPlay(track);
}

/*
================
XGMusicScriptVol

For scripts: sets the volume of the fade, 1024 for full
================
*/
void XGMusicScriptVol(s32 vol)
{
    XGMusicFadeSetVol(vol);
}

/*
================
XGMusicScriptMasterVol

For scripts: sets the volume of the music, 0 to 256
================
*/
void XGMusicScriptMasterVol(s32 vol)
{
    XGMusicSetVol(vol);
}

/*
================
XGMusicScriptSetFade

For scripts: fades to a volume; the music pauses at the end if that is 0. BUG: XGMusicFadeSet's last parameter is the present time, but it gets the
duration once more
================
*/
void XGMusicScriptSetFade(s32 vol, s32 time)
{
    XGMusicFadeSet(time, vol, 1, time);
}

/*
================
XGMusicScriptPause

For scripts: pauses the music
================
*/
void XGMusicScriptPause(void)
{
    XGMusicPause(0);
}

/*
================
XGMusicScriptResume

For scripts: goes on with the music
================
*/
void XGMusicScriptResume(void)
{
    XGMusicResume(0);
}

/*
================
XGMusicScriptMix

For scripts: sets the volume of an additional channel, 0 to 256, scaled by that of the effects. Not during a replay, nor while a race starts up
================
*/
void XGMusicScriptMix(s32 track, s32 destVol)
{
    sXGMusicClass *pXGMusicVar = &gXGMusicVar;

    if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE || gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        return;
    }

    pXGMusicVar->mixTrack = track;
    pXGMusicVar->mixVol = destVol * gSfxVar.bMasterVol / 255;
    XGMusicMixADSR(55, 55);
    MusicMix(pXGMusicVar->originalVol, pXGMusicVar->mixVol);
}

/*
================
XGMusicLoadingStart

Plays a track while a level is loaded
================
*/
void XGMusicLoadingStart(s32 track)
{
    gXGMusicVar.loading = 1;
    MusicPlayLoading((char *) gXGMusicVar.fileListCD[track]);
    XGMusicSetVol(gXGMusicVar.userVol);
}

/*
================
XGMusicLoadingStop

Stops the track that plays while a level is loaded
================
*/
void XGMusicLoadingStop(void)
{
    if (gXGMusicVar.loading) {
        MusicStop(0);
        gXGMusicVar.loading = 0;
    }
}

/*
================
XGMusicFlybyStart

Plays the track for the flight over a level, which counts from 1. The ten of them begin at 13 in fileList
================
*/
void XGMusicFlybyStart(s32 level)
{
    s32 track;

    track = level + 12;
    MusicPlay((char *) gXGMusicVar.fileListCD[track], 0, 0);
    gXGMusicVar.cdState = 1;
    XGMusicSetVol(gXGMusicVar.userVol);
}

/*
================
XGMusicFlybyStop

Stops the track for the flight over a level
================
*/
void XGMusicFlybyStop(void)
{
    XGMusicStop(0);
}

/*
================
XGMusicTest

For testing the mix: right and left on the second pad change the volume of the main channels, up and down that of the additional one. Both are
printed. Nothing calls it
================
*/
void XGMusicTest(s32 track)
{
    static s16 originalVol = 256;
    static s16 mixVol = 0;

    if (InputHeld(INPUT_PAD_2, INPUT_KEY_RIGHT)) {
        originalVol += 4;
        if (originalVol > 256) {
            originalVol = 256;
        }
        XGMusicMix(originalVol, mixVol);
    }
    if (InputHeld(INPUT_PAD_2, INPUT_KEY_LEFT)) {
        originalVol -= 4;
        if (originalVol < 0) {
            originalVol = 0;
        }
        XGMusicMix(originalVol, mixVol);
    }
    if (InputHeld(INPUT_PAD_2, INPUT_KEY_UP)) {
        mixVol += 4;
        if (mixVol > 256) {
            mixVol = 256;
        }
        XGMusicMix(originalVol, mixVol);
    }
    if (InputHeld(INPUT_PAD_2, INPUT_KEY_DOWN)) {
        mixVol -= 4;
        if (mixVol < 0) {
            mixVol = 0;
        }
        XGMusicMix(originalVol, mixVol);
    }

    printf("Original %d,   Mix %d \n", gXGMusicVar.originalVol, gXGMusicVar.mixVol);
}
