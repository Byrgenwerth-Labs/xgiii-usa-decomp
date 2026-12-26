// SKELANIM.c -- animations of skeletons: channels that play key frames, one after another

#include "common.h"
#include "maths/inc/qtn.h"
#include "maths/inc/vecmat.h"

static void SkelAnimComplete(void *pData, tTime time);
static void SkelAnimEvent(void *pData, tTime time);

/*
================
SkelAnimSetup

Gives a skeleton its channels, all of them free. pOwner is whoever has the skeleton; the events with sounds take it for a bike
================
*/
void SkelAnimSetup(sSkeleton *pSkeleton, sSkelAnim *pSkelAnim, sSkelAnimChannel *pChannels, u32 numChannels, void *pOwner)
{
    u32 queue;
    u32 channel;

    pSkeleton->pSkelAnim = pSkelAnim;
    pSkelAnim->numChannels = numChannels;
    pSkelAnim->pChannels = pChannels;

    for (channel = 0; channel < numChannels; channel++) {
        for (queue = 0; queue < 3; queue++) {
            pChannels[channel].pQueue[queue] = NULL;
        }

        pChannels[channel].pSkeleton = pSkeleton;
        pChannels[channel].flags = SKELANIM_FLAGS_FREE;
        pChannels[channel].length = 0;
        pChannels[channel].startTime = 0;
        pChannels[channel].playSpeed = 0;
        pChannels[channel].timeGone = 0;
        pChannels[channel].animGone = 0;
        pChannels[channel].timeLeft = 0;
        pChannels[channel].currentEvent = 0;
        pChannels[channel].pOwner = pOwner;
        pChannels[channel].pFnCallback = NULL;
        pChannels[channel].pData = NULL;

        TaskSet(&pChannels[channel].task, NULL, NULL, 0);
    }
}

/*
================
SkelAnimPlay

Starts an animation on a channel. speed 0x10000 is the normal one; with 0 it stands on its first frame and nothing is set to happen. An animation
with events does the one that currentEvent counts at once, whatever its time is; one without gets the task for its end
================
*/
void SkelAnimPlay(sSkelAnimChannel *pChannel, sSkelAnimDef *pSkelDef, u32 speed, tTime time)
{
    pChannel->pQueue[0] = pSkelDef;
    pChannel->startTime = time;
    pChannel->playSpeed = speed;
    pChannel->length = pSkelDef->pKeyFrames[pSkelDef->numKeyFrames - 1].time;
    pChannel->animGone = 0;
    pChannel->timeGone = 0;

    if (speed != 0) {
        pChannel->timeLeft = (pChannel->length << 16) / speed;

        if (pSkelDef->numEvents != 0) {
            SkelAnimEvent(pChannel, time);
        } else {
            SkelAnimSetNextEvent(pChannel, time);
        }
    } else {
        pChannel->timeLeft = 0;
    }

    pChannel->flags |= SKELANIM_FLAGS_PLAYING;
}

/*
================
SkelAnimPlayDuration

Starts an animation at the speed at which it takes this long
================
*/
void SkelAnimPlayDuration(sSkelAnimChannel *pChannel, sSkelAnimDef *pSkelDef, u32 duration, tTime time)
{
    u32 length;

    length = pSkelDef->pKeyFrames[pSkelDef->numKeyFrames - 1].time;
    length = (length << 16) / duration;

    SkelAnimPlay(pChannel, pSkelDef, length, time);
}

/*
================
SkelAnimSetNextEvent

Sets the task of a channel for the next event of its animation, or for the end when there is none left. The times of the events are taken as they
are, also at another speed
================
*/
void SkelAnimSetNextEvent(sSkelAnimChannel *pChannel, tTime time)
{
    sSkelAnimDef *pAnim;
    sSkelAnimEvent *pEvent;
    tTime timeGone;
    tTime nextEventTime;
    u32 i;

    pAnim = pChannel->pQueue[0];
    pEvent = &pAnim->pEvents[pChannel->currentEvent];
    nextEventTime = pChannel->startTime + pChannel->timeLeft + pChannel->timeGone;
    timeGone = time - pChannel->startTime;

    for (i = pChannel->currentEvent; i < pAnim->numEvents; i++, pEvent++) {
        if (pEvent->time > timeGone) {
            nextEventTime = pChannel->startTime + pEvent->time;
            pChannel->currentEvent = i;
            break;
        }
    }

    if (i == pAnim->numEvents) {
        TaskSet(&pChannel->task, SkelAnimComplete, pChannel, nextEventTime);
    } else {
        TaskSet(&pChannel->task, SkelAnimEvent, pChannel, nextEventTime);
    }

    TaskCachedInsert(&pChannel->task);
}

/*
================
SkelAnimComplete

The task at the end of an animation: starts it again when it loops, or goes on with the next one of the queue, or stops. Then the callback is
called, and taken off when it returns true
================
*/
static void SkelAnimComplete(void *pData, tTime time)
{
    sSkelAnimChannel *pChannel = pData; // our name

    pChannel->currentEvent = 0;

    if (pChannel->flags & SKELANIM_FLAGS_LOOPING) {
        SkelAnimPlay(pChannel, pChannel->pQueue[0], pChannel->playSpeed, time);
    } else if (pChannel->pQueue[1] != NULL) {
        SkelAnimStop(pChannel, time);
        SkelAnimPlay(pChannel, pChannel->pQueue[1], pChannel->playSpeed, time);
        pChannel->pQueue[1] = NULL;
    } else {
        SkelAnimStop(pChannel, time);
    }

    if (pChannel->pFnCallback != NULL) {
        if (pChannel->pFnCallback(pChannel, pChannel->pData, time)) {
            SkelAnimChannelSetCallback(pChannel, NULL, NULL);
        }
    }
}

/*
================
SkelAnimEvent

The task of an event of an animation: does its actions, sounds of a bike and parts of the skeleton that appear or vanish, and sets the task for the
next event. A sound that repeats is only started when its place in the bike asks for it (-2 the first, -3 the second); its handle is kept there
================
*/
static void SkelAnimEvent(void *pData, tTime time)
{
    sSkelAnimChannel *pChannel = pData; // our name
    sSkelAnimEvent *pEvent = &pChannel->pQueue[0]->pEvents[pChannel->currentEvent];
    sSkelAnimAction *pActions = pEvent->pActions;
    u32 action;

    for (action = 0; action < pEvent->numActions; action++) {
        switch (pActions[action].type) {
        case SKELANIM_ACTION_SFX_PLAY: {
            sSkelAnimActionSFXPlay *pSFXPlay = pActions[action].pAction;
            sCycle *pOwner = pChannel->pOwner;
            s32 realVag;

            realVag = pSFXPlay->vagNum >> 2;

            if (pSFXPlay->pitch == 0xFFFF) {
                pSFXPlay->pitch = 0x100;
            }

            if (gSfxVar.effectList[realVag].dwLoop) {
                if (pOwner->skelAnimSfx1 == -2) {
                    pOwner->skelAnimSfx1 = XGSfxPlay3D(realVag, pSFXPlay->vol, pSFXPlay->pitch, &pOwner->pos, pOwner->sfxScreen | 0x2004, 14.0f);
                } else if (pOwner->skelAnimSfx2 == -3) {
                    pOwner->skelAnimSfx2 = XGSfxPlay3D(realVag, pSFXPlay->vol, pSFXPlay->pitch, &pOwner->pos, pOwner->sfxScreen | 0x2004, 14.0f);
                }
            } else {
                XGSfxPlay3D(realVag, pSFXPlay->vol, pSFXPlay->pitch, &pOwner->pos, pOwner->sfxScreen | 0x2004, 14.0f);
            }
            break;
        }
        case SKELANIM_ACTION_SFX_STOP:
            break;
        case SKELANIM_ACTION_VFX:
            break;
        case SKELANIM_ACTION_SHOW: {
            sSkelAnimActionShow *pShow = pActions[action].pAction;
            sSkeletonNode *pNodes = (sSkeletonNode *) (pChannel->pSkeleton + 1);

            pNodes[pShow->node].flags &= ~SKELETON_FLAGS_NO_RENDER;
            break;
        }
        case SKELANIM_ACTION_HIDE: {
            sSkelAnimActionHide *pHide = pActions[action].pAction;
            sSkeletonNode *pNodes = (sSkeletonNode *) (pChannel->pSkeleton + 1);

            pNodes[pHide->node].flags |= SKELETON_FLAGS_NO_RENDER;
            break;
        }
        }
    }

    SkelAnimSetNextEvent(pChannel, time);
}

/*
================
SkelAnimStop

Stops a channel. The skeleton is put on the last key frame, wherever the animation was
================
*/
void SkelAnimStop(sSkelAnimChannel *pChannel, tTime time)
{
    SkelAnimSetEndFrame(pChannel->pSkeleton, pChannel);

    if (pChannel->task.flags & TASK_IN_LIST) {
        TaskDelete(&pChannel->task);
    }

    pChannel->flags &= ~SKELANIM_FLAGS_PLAYING;
    pChannel->pQueue[0] = NULL;
}

/*
================
SkelAnimPause

Brings the skeleton up to date and stops there. The task of the channel stays in the list
================
*/
void SkelAnimPause(sSkelAnimChannel *pChannel, tTime time)
{
    SkelAnimUpdate(pChannel->pSkeleton, time);

    pChannel->flags |= SKELANIM_FLAGS_PAUSED;
    pChannel->flags &= ~SKELANIM_FLAGS_PLAYING;
}

/*
================
SkelAnimResume

Should go on after SkelAnimPause
================
*/
void SkelAnimResume(sSkelAnimChannel *pChannel, tTime time)
{
    // BUG: the same as in SkelAnimPause, not the reverse. Nothing calls this function
    pChannel->flags |= SKELANIM_FLAGS_PAUSED;
    pChannel->flags &= ~SKELANIM_FLAGS_PLAYING;
}

/*
================
SkelAnimUpdate

Moves a skeleton to where its animations are at this time
================
*/
void SkelAnimUpdate(sSkeleton *pSkeleton, tTime time)
{
    sSkelAnimChannel *pChannels;
    sSkelAnim *pSkelAnim;
    u32 channel;
    u32 numChannels;

    pSkelAnim = pSkeleton->pSkelAnim;

    pChannels = pSkelAnim->pChannels;
    numChannels = pSkelAnim->numChannels;

    for (channel = 0; channel < numChannels; channel++) {
        if (pChannels[channel].pQueue[0] != NULL) {
            if (pChannels[channel].flags & SKELANIM_FLAGS_PLAYING) {
                SkelAnimSetFrame(pSkeleton, &pChannels[channel], time);
            }
        }
    }
}

/*
================
SkelAnimSetFrame

Puts the nodes of a skeleton between the two key frames around this time. A channel with a negative speed plays its animation backwards
================
*/
void SkelAnimSetFrame(sSkeleton *pSkeleton, sSkelAnimChannel *pChannel, tTime time)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    sSkelAnimDef *pAnim = pChannel->pQueue[0];
    u16 timeDelta;
    u8 node;
    u8 keyFrame;

    timeDelta = pChannel->animGone + ((time - pChannel->startTime - pChannel->timeGone) * abs(pChannel->playSpeed) >> 16);

    if (pChannel->playSpeed < 0) {
        timeDelta = pChannel->length - 1 - timeDelta;
    }

    keyFrame = SkelAnimGetFrame(pChannel, timeDelta);

    for (node = 0; node < pAnim->numNodes; node++) {
        sSkelAnimData *pKFData0;
        sSkelAnimData *pKFData1;
        f32 t;
        tTime time0;
        tTime time1;
        tTime length;
        tTime elapsedTime;

        pKFData0 = &pAnim->pData[pAnim->pLookup[node * pAnim->numKeyFrames + keyFrame]];
        pKFData1 = pKFData0 + 1;

        time0 = pAnim->pKeyFrames[pKFData0->keyFrameIndex].time;
        time1 = pAnim->pKeyFrames[pKFData1->keyFrameIndex].time;

        elapsedTime = timeDelta - time0;
        length = time1 - time0;
        t = (f32) elapsedTime / (f32) length;

        {
            u16 nodeNum = pAnim->pNodes[node].nodeIndex;

            Qtn_Slerp(&pNodes[nodeNum].localQtn, &pKFData0->quaternion, &pKFData1->quaternion, t);

            pNodes[nodeNum].localPos.x = pKFData0->pos.x + (pKFData1->pos.x - pKFData0->pos.x) * t;
            pNodes[nodeNum].localPos.y = pKFData0->pos.y + (pKFData1->pos.y - pKFData0->pos.y) * t;
            pNodes[nodeNum].localPos.z = pKFData0->pos.z + (pKFData1->pos.z - pKFData0->pos.z) * t;
        }
    }
}

/*
================
SkelAnimSetEndFrame

Puts the nodes of a skeleton on the last key frame of the animation
================
*/
void SkelAnimSetEndFrame(sSkeleton *pSkeleton, sSkelAnimChannel *pChannel)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    sSkelAnimDef *pAnim = pChannel->pQueue[0];
    u8 node;
    u8 keyFrame;

    keyFrame = pAnim->numKeyFrames - 1;

    for (node = 0; node < pAnim->numNodes; node++) {
        sSkelAnimData *pKFData;

        pKFData = &pAnim->pData[pAnim->pLookup[node * pAnim->numKeyFrames + keyFrame]];

        {
            u16 nodeNum = pAnim->pNodes[node].nodeIndex;    // our name

            Qtn_Copy(&pNodes[nodeNum].localQtn, &pKFData->quaternion);
            Vec3_Copy(&pNodes[nodeNum].localPos, &pKFData->pos);
        }
    }
}

/*
================
SkelAnimGetFrame

The key frame that is current at a time of the animation. The first guess takes all of them as equally long
================
*/
u16 SkelAnimGetFrame(sSkelAnimChannel *pChannel, tTime timeDelta)
{
    sSkelAnimKeyFrame *pKeyFrame;
    sSkelAnimDef *pAnim;
    u16 keyFrame;

    pAnim = pChannel->pQueue[0];
    pKeyFrame = pAnim->pKeyFrames;

    keyFrame = pAnim->numKeyFrames * timeDelta / pChannel->length;

    for (;;) {
        if (timeDelta < pKeyFrame[keyFrame].time) {
            keyFrame--;
        } else if (timeDelta >= pKeyFrame[keyFrame + 1].time) {
            keyFrame++;
        } else {
            break;
        }
    }

    return keyFrame;
}

/*
================
SkelAnimChangeSpeed

Changes the speed while an animation plays (0x10000 is 1, 0 stands still, a negative speed plays backwards). What has been played so far is kept,
and the task is set for the new end. It keeps its function: an event that was next only comes then
================
*/
void SkelAnimChangeSpeed(sSkelAnimChannel *pChannel, s32 newSpeed, tTime time)
{
    if (pChannel->playSpeed != newSpeed) {
        u32 newAnimGone;
        u32 newTimeGone;

        newAnimGone = ((time - pChannel->startTime - pChannel->timeGone) * abs(pChannel->playSpeed) >> 16) + pChannel->animGone;
        newTimeGone = pChannel->timeGone + (time - pChannel->startTime - pChannel->timeGone);

        if (pChannel->playSpeed != 0) {
            TaskDelete(&pChannel->task);
        }

        if (newSpeed >= 0) {
            pChannel->animGone = newAnimGone;
        } else {
            pChannel->animGone = pChannel->length - newAnimGone;
        }

        pChannel->timeGone = newTimeGone;
        pChannel->playSpeed = newSpeed;

        if (newSpeed != 0) {
            pChannel->timeLeft = ((pChannel->length - pChannel->animGone) << 16) / abs(newSpeed);
            pChannel->task.time = time + pChannel->timeLeft;
            TaskCachedInsert(&pChannel->task);
        }
    }
}

/*
================
SkelAnimGetPlaybackTime

How far the animation is at this time, in its own time
================
*/
tTime SkelAnimGetPlaybackTime(sSkelAnimChannel *pChannel, tTime time)
{
    tTime timeDelta;

    timeDelta = ((time - pChannel->startTime - pChannel->timeGone) * abs(pChannel->playSpeed) >> 16) + pChannel->animGone;

    if (pChannel->playSpeed < 0) {
        timeDelta = pChannel->length - 1 - timeDelta;
    }

    return timeDelta;
}

/*
================
SkelAnimScale

Scales the positions of an animation, for a skeleton of another size
================
*/
void SkelAnimScale(sSkelAnimDef *pSkelAnimDef, f32 scale)
{
    u32 node;
    u32 data;
    u32 numData;
    sSkelAnimNode *pNodes = pSkelAnimDef->pNodes;
    sSkelAnimData *pData = pSkelAnimDef->pData;

    numData = 0;
    for (node = 0; node < pSkelAnimDef->numNodes; node++) {
        numData += pNodes[node].numData;
    }

    for (data = 0; data < numData; data++) {
        Vec3_Scale(&pData[data].pos, scale);
    }
}

/*
================
SkelAnimChannelGetFree

The first channel that plays nothing, NULL when there is none
================
*/
sSkelAnimChannel *SkelAnimChannelGetFree(sSkelAnim *pSkelAnim)
{
    sSkelAnimChannel *pChannels = pSkelAnim->pChannels;
    u32 channel;
    u32 numChannels = pSkelAnim->numChannels;

    for (channel = 0; channel < numChannels; channel++) {
        if (pChannels[channel].pQueue[0] == NULL) {
            return &pChannels[channel];
        }
    }

    return NULL;
}

/*
================
SkelAnimChannelGetStatus

What a channel is doing
================
*/
eSkelAnimFlags SkelAnimChannelGetStatus(sSkelAnimChannel *pChannel)
{
    return pChannel->flags;
}

/*
================
SkelAnimChannelIdxGetStatus

What the channel with this number is doing
================
*/
eSkelAnimFlags SkelAnimChannelIdxGetStatus(sSkelAnim *pSkelAnim, u32 channel)
{
    return pSkelAnim->pChannels[channel].flags;
}

/*
================
SkelAnimChannelSetCallback

Sets the function that is called at the end of an animation, with pData
================
*/
void SkelAnimChannelSetCallback(sSkelAnimChannel *pChannel, fnSkelAnimCallback *pCallback, void *pData)
{
    pChannel->pFnCallback = pCallback;
    pChannel->pData = pData;
}
