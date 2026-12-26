// cycle.h -- short functions of the bikes

#ifndef CYCLE_H
#define CYCLE_H

/*
================
CycleApplyVibration

Lets the pad of a player's bike vibrate. Computer riders have none
================
*/
static inline void CycleApplyVibration(sCycle *pCycle, u8 left, u8 right)
{
    if (pCycle->type != CYCLE_TYPE_AI) {
        PlayerSetVibrate(left, right, pCycle->type != CYCLE_TYPE_PLAYER1);
    }
}

#endif
