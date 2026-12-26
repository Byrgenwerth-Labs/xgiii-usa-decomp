// TIMER.c -- stopwatches that run on the system timer

#include "common.h"

/*
================
TimerSetup

Starts a timer at a time in milliseconds, with its flags
================
*/
void TimerSetup(sTimer *pTimer, tTime time, u32 flags)
{
    pTimer->flags = flags;
    pTimer->time = time;
    pTimer->sysTime = SysTimerGet();
}

/*
================
TimerPause

Brings a timer up to date and stops it
================
*/
void TimerPause(sTimer *pTimer)
{
    if (!(pTimer->flags & TIMER_PAUSED)) {
        tTime sysTime = SysTimerGet();

        if (!(pTimer->flags & TIMER_COUNTS_DOWN)) {
            pTimer->time += sysTime - pTimer->sysTime;
            pTimer->sysTime = sysTime;
        } else {
            pTimer->time -= sysTime - pTimer->sysTime;
            pTimer->sysTime = sysTime;
        }

        pTimer->flags |= TIMER_PAUSED;
    }
}

/*
================
TimerResume

Lets a timer go on that was stopped
================
*/
void TimerResume(sTimer *pTimer)
{
    pTimer->flags &= ~TIMER_PAUSED;
    pTimer->sysTime = SysTimerGet();
}

/*
================
TimerSet

Sets the time of a timer, which goes on from there
================
*/
void TimerSet(sTimer *pTimer, tTime time)
{
    pTimer->time = time;
    pTimer->sysTime = SysTimerGet();
}

/*
================
TimerReset

Sets a timer to 0
================
*/
void TimerReset(sTimer *pTimer)
{
    pTimer->time = 0;
    pTimer->sysTime = SysTimerGet();
}

/*
================
TimerGet

The time of a timer in milliseconds. One that runs is brought up to date first
================
*/
tTime TimerGet(sTimer *pTimer)
{
    if (!(pTimer->flags & TIMER_PAUSED)) {
        tTime sysTime = SysTimerGet();

        if (!(pTimer->flags & TIMER_COUNTS_DOWN)) {
            pTimer->time += sysTime - pTimer->sysTime;
            pTimer->sysTime = sysTime;
        } else {
            pTimer->time -= sysTime - pTimer->sysTime;
            pTimer->sysTime = sysTime;
        }
    }

    return pTimer->time;
}
