// TASKRT.c -- the same as TASK.c with a list of its own: functions that are called at a given time

#include "common.h"

static void TaskRTPop(void);

struct taskRTClass gTaskRTVar;

/*
================
TaskRTInit

Starts with an empty list: a header in front of every task, and a footer behind them
================
*/
void TaskRTInit(void)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;

    pTaskRTVars->bInitialised = true;
    pTaskRTVars->time = -1;
    pTaskRTVars->pInsert = &pTaskRTVars->header;

    pTaskRTVars->header.flags = TASK_IN_LIST;
    pTaskRTVars->header.time = -1;
    pTaskRTVars->header.pFnCallback = NULL;
    pTaskRTVars->header.pData = NULL;
    pTaskRTVars->header.pPrev = &pTaskRTVars->footer;
    pTaskRTVars->header.pNext = &pTaskRTVars->footer;

    pTaskRTVars->footer.flags = TASK_IN_LIST;
    pTaskRTVars->footer.time = 0x7FFFFFFF;
    pTaskRTVars->footer.pFnCallback = NULL;
    pTaskRTVars->footer.pData = NULL;
    pTaskRTVars->footer.pPrev = &pTaskRTVars->header;
    pTaskRTVars->footer.pNext = &pTaskRTVars->header;
}

/*
================
TaskRTTerm

Ends the tasks
================
*/
void TaskRTTerm(void)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;

    pTaskRTVars->bInitialised = false;
    pTaskRTVars->pInsert = NULL;
}

/*
================
TaskRTProcess

Takes each task whose time has come out of the list and calls its function, which may put it in again
================
*/
void TaskRTProcess(tTime currentTime)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;
    sTaskRT *pTaskRT;

    pTaskRT = pTaskRTVars->header.pNext;
    while (pTaskRT->time <= currentTime) {
        TaskRTPop();
        pTaskRTVars->time = pTaskRT->time;
        pTaskRT->pFnCallback(pTaskRT->pData, pTaskRT->time);
        pTaskRT = pTaskRTVars->header.pNext;
    }
}

/*
================
TaskRTPop

Takes the first task out of the list
================
*/
static void TaskRTPop(void)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;
    sTaskRT *pTaskRT;
    sTaskRT *pNext;

    pTaskRT = pTaskRTVars->header.pNext;
    pNext = pTaskRT->pNext;

    pNext->pPrev = &pTaskRTVars->header;

    if (pTaskRTVars->pInsert == pTaskRT) {
        pTaskRTVars->pInsert = pNext;
    }

    pTaskRT->flags &= ~TASK_IN_LIST;
    pTaskRTVars->header.pNext = pNext;
}

/*
================
TaskRTSet

Fills in a task
================
*/
void TaskRTSet(sTaskRT *pTaskRT, void (*pFnCallback)(), void *pData, tTime time)
{
    pTaskRT->flags = 0;
    pTaskRT->pFnCallback = pFnCallback;
    pTaskRT->time = time;
    pTaskRT->pData = pData;
}

/*
================
TaskRTDelete

Takes a task out of the list, if it is there
================
*/
void TaskRTDelete(sTaskRT *pTaskRT)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;

    if (pTaskRT->flags & TASK_IN_LIST) {
        pTaskRT->flags &= ~TASK_IN_LIST;
        pTaskRT->pPrev->pNext = pTaskRT->pNext;
        pTaskRT->pNext->pPrev = pTaskRT->pPrev;
        pTaskRTVars->pInsert = pTaskRT->pNext;
    }
}

/*
================
TaskRTInsert

Puts a task into the list. The search starts at the first one
================
*/
void TaskRTInsert(sTaskRT *pTaskRT)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;
    sTaskRT *pCurrenttaskRT;

    pCurrenttaskRT = &pTaskRTVars->header;
    while (pCurrenttaskRT->pNext->time < pTaskRT->time) {
        pCurrenttaskRT = pCurrenttaskRT->pNext;
    }

    pTaskRT->pPrev = pCurrenttaskRT;
    pTaskRT->pNext = pCurrenttaskRT->pNext;
    pCurrenttaskRT->pNext->pPrev = pTaskRT;
    pCurrenttaskRT->pNext = pTaskRT;

    pTaskRTVars->pInsert = pTaskRT;
    pTaskRT->flags |= TASK_IN_LIST;
}

/*
================
TaskRTCachedInsert

Puts a task into the list. The search starts where the last one was put in
================
*/
void TaskRTCachedInsert(sTaskRT *pTaskRT)
{
    struct taskRTClass *pTaskRTVars = &gTaskRTVar;
    sTaskRT *pCurrenttaskRT = pTaskRTVars->pInsert;

    if (pTaskRT->time >= pCurrenttaskRT->time) {
        while (pCurrenttaskRT->pNext->time < pTaskRT->time) {
            pCurrenttaskRT = pCurrenttaskRT->pNext;
        }
        pTaskRT->pPrev = pCurrenttaskRT;
        pTaskRT->pNext = pCurrenttaskRT->pNext;
        pCurrenttaskRT->pNext->pPrev = pTaskRT;
        pCurrenttaskRT->pNext = pTaskRT;
    } else {
        while (pCurrenttaskRT->pPrev->time > pTaskRT->time) {
            pCurrenttaskRT = pCurrenttaskRT->pPrev;
        }
        pTaskRT->pPrev = pCurrenttaskRT->pPrev;
        pTaskRT->pNext = pCurrenttaskRT;
        pCurrenttaskRT->pPrev->pNext = pTaskRT;
        pCurrenttaskRT->pPrev = pTaskRT;
    }

    pTaskRTVars->pInsert = pTaskRT;
    pTaskRT->flags |= TASK_IN_LIST;
}
