// TASK.c -- functions that are called at a given time, in a list sorted by it

#include "common.h"

static void TaskPop(void);

struct taskClass taskVarG;

/*
================
TaskInit

Starts with an empty list: a header in front of every task, and a footer behind them
================
*/
void TaskInit(void)
{
    struct taskClass *pTaskVars = &taskVarG;

    pTaskVars->bInitialised = true;
    pTaskVars->time = -1;
    pTaskVars->pInsert = &pTaskVars->header;

    pTaskVars->header.flags = TASK_IN_LIST;
    pTaskVars->header.time = -1;
    pTaskVars->header.pFnCallback = NULL;
    pTaskVars->header.pData = NULL;
    pTaskVars->header.pPrev = &pTaskVars->footer;
    pTaskVars->header.pNext = &pTaskVars->footer;

    pTaskVars->footer.flags = TASK_IN_LIST;
    pTaskVars->footer.time = 0x7FFFFFFF;
    pTaskVars->footer.pFnCallback = NULL;
    pTaskVars->footer.pData = NULL;
    pTaskVars->footer.pPrev = &pTaskVars->header;
    pTaskVars->footer.pNext = &pTaskVars->header;
}

/*
================
TaskTerm

Ends the tasks
================
*/
void TaskTerm(void)
{
    struct taskClass *pTaskVars = &taskVarG;

    pTaskVars->bInitialised = false;
    pTaskVars->pInsert = NULL;
}

/*
================
TaskProcess

Takes each task whose time has come out of the list and calls its function, which may put it in again
================
*/
void TaskProcess(tTime currentTime)
{
    struct taskClass *pTaskVars = &taskVarG;
    sTask *pTask;

    pTask = pTaskVars->header.pNext;
    while (pTask->time <= currentTime) {
        TaskPop();
        pTaskVars->time = pTask->time;
        pTask->pFnCallback(pTask->pData, pTask->time);
        pTask = pTaskVars->header.pNext;
    }
}

/*
================
TaskPop

Takes the first task out of the list
================
*/
static void TaskPop(void)
{
    struct taskClass *pTaskVars = &taskVarG;
    sTask *pTask;
    sTask *pNext;

    pTask = pTaskVars->header.pNext;
    pNext = pTask->pNext;

    pNext->pPrev = &pTaskVars->header;

    if (pTaskVars->pInsert == pTask) {
        pTaskVars->pInsert = pNext;
    }

    pTask->flags &= ~TASK_IN_LIST;
    pTaskVars->header.pNext = pNext;
}

/*
================
TaskSet

Fills in a task
================
*/
void TaskSet(sTask *pTask, void (*pFnCallback)(), void *pData, tTime time)
{
    pTask->flags = 0;
    pTask->pFnCallback = pFnCallback;
    pTask->time = time;
    pTask->pData = pData;
}

/*
================
TaskDelete

Takes a task out of the list, if it is there
================
*/
void TaskDelete(sTask *pTask)
{
    struct taskClass *pTaskVars = &taskVarG;

    if (pTask->flags & TASK_IN_LIST) {
        pTask->flags &= ~TASK_IN_LIST;
        pTask->pPrev->pNext = pTask->pNext;
        pTask->pNext->pPrev = pTask->pPrev;
        pTaskVars->pInsert = pTask->pNext;
    }
}

/*
================
TaskInsert

Puts a task into the list. The search starts at the first one
================
*/
void TaskInsert(sTask *pTask)
{
    struct taskClass *pTaskVars = &taskVarG;
    sTask *pCurrentTask;

    pCurrentTask = &pTaskVars->header;
    while (pCurrentTask->pNext->time < pTask->time) {
        pCurrentTask = pCurrentTask->pNext;
    }

    pTask->pPrev = pCurrentTask;
    pTask->pNext = pCurrentTask->pNext;
    pCurrentTask->pNext->pPrev = pTask;
    pCurrentTask->pNext = pTask;

    pTaskVars->pInsert = pTask;
    pTask->flags |= TASK_IN_LIST;
}

/*
================
TaskCachedInsert

Puts a task into the list. The search starts where the last one was put in
================
*/
void TaskCachedInsert(sTask *pTask)
{
    struct taskClass *pTaskVars = &taskVarG;
    sTask *pCurrentTask = pTaskVars->pInsert;

    if (pTask->time >= pCurrentTask->time) {
        while (pCurrentTask->pNext->time < pTask->time) {
            pCurrentTask = pCurrentTask->pNext;
        }
        pTask->pPrev = pCurrentTask;
        pTask->pNext = pCurrentTask->pNext;
        pCurrentTask->pNext->pPrev = pTask;
        pCurrentTask->pNext = pTask;
    } else {
        while (pCurrentTask->pPrev->time > pTask->time) {
            pCurrentTask = pCurrentTask->pPrev;
        }
        pTask->pPrev = pCurrentTask->pPrev;
        pTask->pNext = pCurrentTask;
        pCurrentTask->pPrev->pNext = pTask;
        pCurrentTask->pPrev = pTask;
    }

    pTaskVars->pInsert = pTask;
    pTask->flags |= TASK_IN_LIST;
}
