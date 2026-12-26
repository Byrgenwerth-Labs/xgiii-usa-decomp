// XGSfxTriggerPlay (XG3/src/XGSFX.c, 0x00153DD8, 1820 bytes): 1 of 455 instructions differs
//
// OPEN: only the order of the two operands at 154044, original line 2476: addu v1,s2,v1 there (time first), addu v1,v1,s2 here.
// With `time + rand() % pSfxTrig->randInterval + pSfxTrig->randInterval`, which gives that instruction, 10 others differ: the timer's value in cases 1 and 2 is then in $a0 instead of $v1, because the compiler hands the wish of `time`
// for $v1 on to the comparisons `pSfxTrig->timer < time` there, which it doesn't in the original.
// Tried for the sum: 31 orders and splits (the interval first, in the middle and last, in one statement, two and three, with a local of the block or of the function, with casts): 1 to 77 differ. For the comparisons: turned round, as a difference, with `break` first.
// Why (from the compiler's dumps): the sum's result has $v1, so `time` wishes for it; `time` dies in the two comparisons, whose results take the wish over, and the timer's value, which is live there, then keeps away from $v1.
// It doesn't happen if the sum's result is a variable that lives in more than one block (`range`: 7 differ, `script`: 9, `type`: 20, each through other registers), but none of the recorded locals has $v1.
// About 70 more versions with the sum in the right order: unread assignments in cases 1 and 2, the timer or the sum through each of the function's locals, the other statements of cases 1 and 2 in 14 forms, `gGameVar.gameTimer.time` in place of
// `time` in each case, `time` as u32 and int. The best are `X + (time + rand() % X)` with 5 and `time + (rand() % X + X)` with 7.
// `& 0xFFFF` for handle1 is seen in the code: it leaves the constant -1 in $v0 at 154098, line 2488, in front of the test of line 2492.

#include "common.h"

/*
================
XGSfxTriggerPlay

Plays the sound of a trigger that a camera, pData, is in: a point, or a line whose nearest place is taken. Type 0 plays on and is moved, with a sound for
each camera with two players; types 1 and 2 are started again and again, after fixed and after random pauses. A sourceVol of 512 marks a sound that gets
louder and higher with the speed of the camera. A sound that belongs to a script is only heard after XGSfxScriptPlay.
================
*/
void XGSfxTriggerPlay(sSfxTrigger *pSfxTrig, sObjObjColRep *pRep, void *pData)
{
    sVec3 *pPos = NULL;
    sVec3 pos;
    s32 type;
    s32 script;
    s32 volModSpeed = 0;
    s32 vol;
    s32 range;
    s32 dopplerFlag = 0;
    tTime time;

    time = gGameVar.gameTimer.time;

    if (gGameVar.gameSubMode == GAME_SUBMODE_STARTUP || gMainVar.status == MAIN_STATUS_QUIT || gXGSfxVar.triggerStop) {
        return;
    }

    if (pSfxTrig->pointOrLine == 0) {
        pPos = &pSfxTrig->pos;

        if (pSfxTrig->sourceVol == 512) {
            volModSpeed = 1;
        }
    } else if (pSfxTrig->pointOrLine == 1) {
        pos = XGSfxRadiusParams(&pSfxTrig->radStart, &pSfxTrig->radEnd, &((sCamera *) pData)->pos);
        pPos = &pos;
        dopplerFlag = 0x2000;

        if (pSfxTrig->sourceVol == 512) {
            volModSpeed = 0;
            pSfxTrig->sourceVol = 256;
        }
    }

    type = pSfxTrig->type & 3;
    script = pSfxTrig->type & 4;

    if (pSfxTrig->sourceVol == 512) {
        volModSpeed = 1;
    }

    switch (type) {
    case 0:
        if (!script || pSfxTrig->scriptMode) {
            s32 pitch;

            pitch = pSfxTrig->sourcePitch;
            if (volModSpeed) {
                sVec3 delta;
                f32 speed;
                s32 tempVol;

                tempVol = pSfxTrig->sourceVol - 256;

                Vec3_Sub(&delta, &((sCamera *) pData)->pos, &((sCamera *) pData)->oldPos);
                speed = Vec3_Len(&delta);

                range = pSfxTrig->range + (s32) (speed * (pSfxTrig->range / 2));
                if (range > pSfxTrig->range * 2) {
                    range = pSfxTrig->range * 2;
                }

                pitch = pitch + speed * 12.0f;
                if (pitch > 296) {
                    pitch = 296;
                }

                speed = tempVol * speed / 1.5f;
                vol = speed;
                if (vol > tempVol) {
                    vol = tempVol;
                }
            } else {
                vol = pSfxTrig->sourceVol;
                range = pSfxTrig->range;
            }

            if (pSfxTrig->randInterval) {
                if (pSfxTrig->timer < time) {
                    pSfxTrig->timer = rand() % pSfxTrig->randInterval + time + pSfxTrig->randInterval;
                    if (pSfxTrig->pitchVariance) {
                        pitch = pSfxTrig->sourcePitch - pSfxTrig->pitchVariance + rand() % (pSfxTrig->pitchVariance * 2);
                    }
                }
            }

            if (gGameVar.numPlayers == 2) {
                s16 handle1;
                s16 handle2;

                handle1 = pSfxTrig->handle & 0xFFFF;
                handle2 = pSfxTrig->handle >> 16;

                if (((sCamera *) pData)->num == 0) {
                    if (handle1 == -1) {
                        handle1 = XGSfxPlay3D(pSfxTrig->vag >> 2, vol, pitch, pPos, dopplerFlag | 4, range);
                    } else {
                        handle1 = XGSfxPlay3D(handle1, vol, pitch, pPos, dopplerFlag | 8, range);
                    }
                }

                if (((sCamera *) pData)->num == 1) {
                    if (handle2 == -1) {
                        handle2 = XGSfxPlay3D(pSfxTrig->vag >> 2, vol, pitch, pPos, dopplerFlag | 5, range);
                    } else {
                        handle2 = XGSfxPlay3D(handle2, vol, pitch, pPos, dopplerFlag | 9, range);
                    }
                }

                if (pRep->eventType & 4) {
                    if (((sCamera *) pData)->num == 0) {
                        if (handle1 != -1) {
                            SfxStop(handle1);
                            handle1 = -1;
                        }
                    } else {
                        if (handle2 != -1) {
                            SfxStop(handle2);
                            handle2 = -1;
                        }
                    }
                }

                if (pSfxTrig->pointOrLine == 1) {
                    if (pSfxTrig->vag >> 2 == gXGSfxVar.crowdVag1) {
                        gXGSfxVar.pCrowdTrig1 = pSfxTrig;
                        if (((sCamera *) pData)->num == 0) {
                            gXGSfxVar.crowd1[0] = handle1;
                        } else {
                            gXGSfxVar.crowd1[1] = handle2;
                        }
                    }
                    if (pSfxTrig->vag >> 2 == gXGSfxVar.crowdVag2) {
                        gXGSfxVar.pCrowdTrig2 = pSfxTrig;
                        if (((sCamera *) pData)->num == 0) {
                            gXGSfxVar.crowd2[0] = handle1;
                        } else {
                            gXGSfxVar.crowd2[1] = handle2;
                        }
                    }
                }

                pSfxTrig->handle = (handle2 << 16) + (handle1 & 0xFFFF);
            } else {
                if (pSfxTrig->handle == -1) {
                    pSfxTrig->handle = XGSfxPlay3D(pSfxTrig->vag >> 2, vol, pitch, pPos, dopplerFlag | 0x44, range);
                } else {
                    pSfxTrig->handle = XGSfxPlay3D(pSfxTrig->handle, vol, pitch, pPos, dopplerFlag | 0x48, range);
                }

                if (pRep->eventType & 4) {
                    if (pSfxTrig->handle != -1) {
                        SfxStop(pSfxTrig->handle);
                        pSfxTrig->handle = -1;
                    }
                }

                if (pSfxTrig->pointOrLine == 1) {
                    if (pSfxTrig->vag >> 2 == gXGSfxVar.crowdVag1) {
                        gXGSfxVar.pCrowdTrig1 = pSfxTrig;
                        gXGSfxVar.crowd1[0] = pSfxTrig->handle;
                    }
                    if (pSfxTrig->vag >> 2 == gXGSfxVar.crowdVag2) {
                        gXGSfxVar.pCrowdTrig2 = pSfxTrig;
                        gXGSfxVar.crowd2[0] = pSfxTrig->handle;
                    }
                }
            }
        }
        break;

    case 1:
        if (!script || pSfxTrig->scriptMode) {
            int pitch;

            pitch = pSfxTrig->sourcePitch;
            if (pSfxTrig->pitchVariance) {
                pitch = pSfxTrig->sourcePitch - pSfxTrig->pitchVariance + rand() % (pSfxTrig->pitchVariance * 2);
            }

            if (pSfxTrig->timer < time) {
                if (pSfxTrig->timer != 0) {
                    XGSfxPlay3D(pSfxTrig->vag >> 2, pSfxTrig->sourceVol, pitch, pPos, 4, pSfxTrig->range);
                }
                pSfxTrig->timer = pSfxTrig->timer + pSfxTrig->randInterval;
            }
        }
        break;

    case 2:
        if (!script || pSfxTrig->scriptMode) {
            int pitch;
            int tempTime;

            pitch = pSfxTrig->sourcePitch;
            if (pSfxTrig->pitchVariance) {
                pitch = pSfxTrig->sourcePitch - pSfxTrig->pitchVariance + rand() % (pSfxTrig->pitchVariance * 2);
            }

            if (pSfxTrig->timer < time) {
                if (pSfxTrig->timer != 0) {
                    XGSfxPlay3D(pSfxTrig->vag >> 2, pSfxTrig->sourceVol, pitch, pPos, 4, pSfxTrig->range);
                }

                tempTime = pSfxTrig->timer + pSfxTrig->randInterval / 2;
                pSfxTrig->timer = tempTime + rand() % pSfxTrig->randInterval;
            }
        }
        break;
    }
}
