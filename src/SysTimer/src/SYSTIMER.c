// SYSTIMER.c -- the system timer: timer 0 counts the lines of the picture, taken as 15,750 a second, and its interrupt calls functions at intervals

#include "common.h"

static int SysTimerHandler(int cause, void *pStore, void *pEPC);

struct sysTimerClass sysTimerVarG;
int interruptPC;

/*
================
SysTimerInit

Starts the timer. Its interrupt comes once a second as long as no function waits for it
================
*/
void SysTimerInit(void)
{
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    pSysTimerVars->handlerCount = 0;
    pSysTimerVars->handlerLast = -1;

    pSysTimerVars->lastTicks = 15750;
    pSysTimerVars->tickTime = 0;
    pSysTimerVars->tickTimeCarry = 0;
    pSysTimerVars->pSysTimerList = NULL;

    pSysTimerVars->eventHandle = AddIntcHandler2(INTC_TIM0, SysTimerHandler, 0, &pSysTimerVars->programCounter);

    *T0_COMP = 15750;
    *T0_COUNT = 0;
    *T0_MODE = 0x183; // count lines, start, interrupt at T0_COMP

    EnableIntc(INTC_TIM0);
}

/*
================
SysTimerTerm

Ends the timer
================
*/
void SysTimerTerm(void)
{
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    RemoveIntcHandler(INTC_TIM0, pSysTimerVars->eventHandle);
    DisableIntc(INTC_TIM0);
}

/*
================
SysTimerHandler

The timer's interrupt: keeps the place in the program that it came from in *pStore, for the profiler, brings the time up to date,
calls each function that is due, and sets the timer to the next one
================
*/
static int SysTimerHandler(int cause, void *pStore, void *pEPC)
{
    s32 nextInterruptTick;
    sSysTimer *pSysTimer;
    sSysTimer *pNextSysTimer;
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    *(int *) pStore = (int) pEPC;

    pSysTimerVars->tickTime += pSysTimerVars->lastTicks;
    if (pSysTimerVars->tickTime > 0x200000) {
        pSysTimerVars->tickTime -= 0x200000;
        pSysTimerVars->tickTimeCarry++;
    }

    nextInterruptTick = 15750;
    pSysTimer = pSysTimerVars->pSysTimerList;
    while (pSysTimer != NULL) {
        pNextSysTimer = pSysTimer->pNext;

        pSysTimer->dueTick -= pSysTimerVars->lastTicks;
        if (pSysTimer->dueTick <= 0) {
            pSysTimer->dueTick += pSysTimer->frequency;
            pSysTimer->pFnCallback();
        }

        if (pSysTimer->dueTick < nextInterruptTick) {
            nextInterruptTick = pSysTimer->dueTick;
        }

        pSysTimer = pNextSysTimer;
    }

    pSysTimerVars->lastTicks = nextInterruptTick;

    *T0_COMP = nextInterruptTick;
    *T0_MODE = 0;
    *T0_COUNT = 0;
    *T0_MODE = 0x583; // the same, and forget the interrupt that was

    pSysTimerVars->handlerCount++;
    if (pSysTimerVars->handlerCount >= 1024) {
        pSysTimerVars->handlerCount = 0;
    }
    pSysTimerVars->handlerStored[pSysTimerVars->handlerCount] = nextInterruptTick;

    ExitHandler();
    return 0;
}

/*
================
SysTimerAdd

Lets the interrupt call a function so many times a second. pNewTimer belongs to the timer until SysTimerRemove
================
*/
void SysTimerAdd(sSysTimer *pNewTimer, void (*pFnCallback)(), u32 frequency)
{
    s32 nextInterruptTick;
    tTime tickTime;
    sSysTimer *pSysTimer;
    sSysTimer *pNextSysTimer;
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    pNewTimer->pNext = pSysTimerVars->pSysTimerList;
    pNewTimer->frequency = 15750 / frequency;
    pNewTimer->dueTick = pSysTimerVars->lastTicks;
    pNewTimer->pFnCallback = pFnCallback;

    DisableIntc(INTC_TIM0);

    pSysTimerVars->pSysTimerList = pNewTimer;

    tickTime = *T0_COUNT;
    pSysTimerVars->tickTime += tickTime;

    pSysTimer = pNewTimer;
    nextInterruptTick = 0xFFFF;

    pSysTimerVars->lastTicks = tickTime;

    while (pSysTimer != NULL) {
        pNextSysTimer = pSysTimer->pNext;

        pSysTimer->dueTick -= pSysTimerVars->lastTicks;
        if (pSysTimer->dueTick <= 0) {
            pSysTimer->dueTick += pSysTimer->frequency;
            pSysTimer->pFnCallback();
        }

        if (pSysTimer->dueTick < nextInterruptTick) {
            nextInterruptTick = pSysTimer->dueTick;
        }

        pSysTimer = pNextSysTimer;
    }

    pSysTimerVars->lastTicks = nextInterruptTick;

    *T0_COMP = nextInterruptTick;
    *T0_COUNT = 0;

    EnableIntc(INTC_TIM0);
}

/*
================
SysTimerRemove

The interrupt doesn't call this one's function any longer
================
*/
void SysTimerRemove(sSysTimer *pSysTimer)
{
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;
    sSysTimer **ppSysTimer;

    ppSysTimer = &pSysTimerVars->pSysTimerList;
    while (*ppSysTimer == NULL) {    // BUG: the wrong way round, it stops at the first timer of the list: those in front of this one go, too
        if (*ppSysTimer == pSysTimer) {
            break;
        }
        ppSysTimer = &(*ppSysTimer)->pNext;
    }

    DisableIntc(INTC_TIM0);
    *ppSysTimer = pSysTimer->pNext;
    EnableIntc(INTC_TIM0);
}

/*
================
SysTimerGet

The time since the start in milliseconds
================
*/
tTime SysTimerGet(void)
{
    s64 time64;
    s32 time32;
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    time32 = *T0_COUNT;

    time64 = time32;
    time64 += pSysTimerVars->tickTime;
    time64 += pSysTimerVars->tickTimeCarry << 21;

    time64 *= 1000;
    time64 /= 15750;

    return time64;
}

/*
================
SysTimerGetTicks

The time since the start in ticks of the timer
================
*/
s64 SysTimerGetTicks(void)
{
    s64 time64;
    s32 time32;
    struct sysTimerClass *pSysTimerVars = &sysTimerVarG;

    time32 = *T0_COUNT;

    time64 = time32;
    time64 += pSysTimerVars->tickTime;
    time64 += pSysTimerVars->tickTimeCarry << 21;

    return time64;
}
