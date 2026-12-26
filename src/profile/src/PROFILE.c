// PROFILE.c -- a profiler: the system timer's interrupt samples where the program is, and the samples go to a file

#include "common.h"

static void ProfileHandler(void);

struct profileClass profileVarG;

/*
================
ProfileInit

Samples so many times a second into a new file, for so many seconds. Returns false if there is no file
================
*/
bool ProfileInit(char *pFilename, s32 frequency, f32 time)
{
    struct profileClass *pProfileVars = &profileVarG;

    pProfileVars->flags = 0;
    pProfileVars->handle = sceOpen(pFilename, SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
    pProfileVars->bInitialised = true;
    pProfileVars->countDown = frequency * time;

    if (pProfileVars->handle == -1) {
        return false;
    }

    SysTimerAdd(&pProfileVars->timer, ProfileHandler, frequency);
    pProfileVars->bEnabled = true;

    return true;
}

/*
================
ProfileTerm

Ends the samples and closes the file
================
*/
void ProfileTerm(void)
{
    struct profileClass *pProfileVars = &profileVarG;

    if (pProfileVars->bInitialised) {
        pProfileVars->bInitialised = false;
        pProfileVars->bEnabled = false;
        sceClose(pProfileVars->handle);
        SysTimerRemove(&pProfileVars->timer);
    }
}

/*
================
ProfileDump

Writes the samples that wait to the file, and ends the profiler when its time is over
================
*/
void ProfileDump(void)
{
    struct profileClass *pProfileVars = &profileVarG;
    bool enableStatus;

    enableStatus = pProfileVars->bEnabled;

    if (pProfileVars->bInitialised) {
        if (pProfileVars->entriesInQueue != 0) {
            pProfileVars->bEnabled = false;

            if (pProfileVars->readIndex + pProfileVars->entriesInQueue > 2048) {
                sceWrite(pProfileVars->handle, &pProfileVars->queue[pProfileVars->readIndex], (2048 - pProfileVars->readIndex) * sizeof(u32));

                pProfileVars->entriesInQueue -= 2048 - pProfileVars->readIndex;
                sceWrite(pProfileVars->handle, &pProfileVars->queue[0], pProfileVars->entriesInQueue * sizeof(u32));

                pProfileVars->readIndex = pProfileVars->entriesInQueue;
                pProfileVars->entriesInQueue = 0;
            } else {
                sceWrite(pProfileVars->handle, &pProfileVars->queue[pProfileVars->readIndex], pProfileVars->entriesInQueue * sizeof(u32));

                pProfileVars->readIndex += pProfileVars->entriesInQueue;
                pProfileVars->entriesInQueue = 0;
            }

            pProfileVars->readIndex &= 2047;
            pProfileVars->bEnabled = enableStatus;
        }

        if (pProfileVars->countDown <= 0) {
            ProfileTerm();
        }
    }
}

/*
================
ProfileHandler

The interrupt's part: puts the place that it came from and the flags into the queue. When the queue is full the sample is lost
================
*/
static void ProfileHandler(void)
{
    u32 pc;
    struct profileClass *pProfileVars = &profileVarG;
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    if (!pProfileVars->bEnabled) {
        return;
    }

    pc = pSysTimerVars->programCounter;
    pProfileVars->lastAddr = pc;

    if (pProfileVars->entriesInQueue < 2048) {
        pProfileVars->queue[pProfileVars->writeIndex] = pc;
        pProfileVars->writeIndex = (pProfileVars->writeIndex + 1) & 2047;
        pProfileVars->entriesInQueue++;

        pProfileVars->queue[pProfileVars->writeIndex] = pProfileVars->flags;
        pProfileVars->writeIndex = (pProfileVars->writeIndex + 1) & 2047;
        pProfileVars->entriesInQueue++;
    }

    pProfileVars->countDown--;
    if (pProfileVars->countDown <= 0) {
        pProfileVars->bEnabled = false;
    }
}
