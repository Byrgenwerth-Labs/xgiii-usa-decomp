// GMTIMER.c -- timers that run with the time of the race and can call a function

#include "common.h"

struct gmTimerClass gGmTimerVar;

/*
================
GmTimerInit
================
*/
void GmTimerInit(void)
{
    s32 i;
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;

    MemFragPoolCreate(&pGmTimerVars->pPool, 10, 20, sizeof(struct gmTimer), 0);

    for (i = 0; i < 20; i++) {
        pGmTimerVars->pTimers[i] = NULL;
    }

    pGmTimerVars->numTimers = 0;
}

/*
================
GmTimerTerm
================
*/
void GmTimerTerm(void)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;    // our name

    MemFragPoolDelete(&pGmTimerVars->pPool);
}

/*
================
GmTimerCreate

Makes a timer and returns its number for the other functions. There are 20 at most
================
*/
u8 GmTimerCreate(void)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    s32 index = -1;
    s32 count = 0;
    struct gmTimer *pTimer;

    pTimer = (struct gmTimer *) MemFragCreate(pGmTimerVars->pPool);

    for (count = 0; count < 20; count++) {
        if (!pGmTimerVars->pTimers[count]) {
            index = count;
            break;
        }
    }

    pGmTimerVars->pTimers[index] = pTimer;    // BUG: overwrites numTimers if none was free
    pGmTimerVars->numTimers++;

    TaskSet(&pTimer->task, NULL, NULL, 0);

    return index;
}

/*
================
GmTimerDelete
================
*/
void GmTimerDelete(u8 index)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer **ppTimer;

    ppTimer = &pGmTimerVars->pTimers[index];

    if ((*ppTimer)->task.flags & TASK_IN_LIST) {
        TaskDelete(&(*ppTimer)->task);
    }

    MemFragDelete(pGmTimerVars->pPool, *ppTimer);

    *ppTimer = NULL;
    pGmTimerVars->numTimers--;
}

/*
================
GmTimerSetMode

Sets the flags, TIMER_PAUSED and TIMER_COUNTS_DOWN
================
*/
void GmTimerSetMode(u8 index, u32 flags)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    pTimer->flags = flags;
}

/*
================
GmTimerSet
================
*/
void GmTimerSet(u8 index, s32 time)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    pTimer->time = time;
    pTimer->gameTime = taskVarG.time;
}

/*
================
GmTimerGet

Returns the time of a timer, brought up to date if it runs
================
*/
s32 GmTimerGet(u8 index)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    if (!(pTimer->flags & TIMER_PAUSED)) {
        tTime gameTime;

        gameTime = taskVarG.time;

        if (!(pTimer->flags & TIMER_COUNTS_DOWN)) {
            pTimer->time += gameTime - pTimer->gameTime;
            pTimer->gameTime = gameTime;
        } else {
            pTimer->time -= gameTime - pTimer->gameTime;
            pTimer->gameTime = gameTime;
        }
    }

    return pTimer->time;
}

/*
================
GmTimerPause
================
*/
void GmTimerPause(u8 index)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    if (!(pTimer->flags & TIMER_PAUSED)) {
        tTime gameTime;

        gameTime = taskVarG.time;

        if (!(pTimer->flags & TIMER_COUNTS_DOWN)) {
            pTimer->time += gameTime - pTimer->gameTime;
            pTimer->gameTime = gameTime;
        } else {
            pTimer->time -= gameTime - pTimer->gameTime;
            pTimer->gameTime = gameTime;
        }

        pTimer->flags |= TIMER_PAUSED;
    }
}

/*
================
GmTimerResume
================
*/
void GmTimerResume(u8 index)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    pTimer->flags &= ~TIMER_PAUSED;
    pTimer->gameTime = taskVarG.time;
}

/*
================
GmTimerReset
================
*/
void GmTimerReset(u8 index)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    pTimer->time = 0;
    pTimer->gameTime = taskVarG.time;
}

/*
================
GmTimerSetCallback

Has a function called when a timer that counts down reaches 0
================
*/
void GmTimerSetCallback(u8 index, void (*pCallback)(), void *pData)
{
    struct gmTimerClass *pGmTimerVars = &gGmTimerVar;
    struct gmTimer *pTimer;

    pTimer = pGmTimerVars->pTimers[index];

    {
        tTime gameTime;

        gameTime = taskVarG.time;

        pTimer->time -= gameTime - pTimer->gameTime;
        pTimer->gameTime = gameTime;

        TaskSet(&pTimer->task, pCallback, pData, gameTime + pTimer->time);
        TaskCachedInsert(&pTimer->task);
    }
}
