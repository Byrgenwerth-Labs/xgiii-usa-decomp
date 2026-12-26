// SLIPSTREAM.c -- the slipstream behind a bike, of which only the shell is left: nothing here has an effect

#include "common.h"

sSlipStreamClass gSlipStreamVar;

/*
================
SlipStreamInit

Does nothing
================
*/
void SlipStreamInit(void)
{
}

/*
================
SlipStreamTerm

Does nothing
================
*/
void SlipStreamTerm(void)
{
}

/*
================
SlipStreamLvlInit

Does nothing
================
*/
void SlipStreamLvlInit(void)
{
}

/*
================
SlipStreamLvlTerm

Does nothing
================
*/
void SlipStreamLvlTerm(void)
{
}

/*
================
BikeSlipStreamCollisionHandler

A bike is in the slipstream of another: does nothing with it
================
*/
bool BikeSlipStreamCollisionHandler(sObjObjColRep *pRep)
{
    return true;
}

/*
================
BikeSlipStreamCollisionIsSoft

A slipstream never stops a bike
================
*/
bool BikeSlipStreamCollisionIsSoft(sOC *pA, sOC *pB)
{
    return true;
}

/*
================
BikeSlipStreamTriggerCollideInterest

Whether a bike may be tested against a slipstream: always
================
*/
bool BikeSlipStreamTriggerCollideInterest(sOC *pA, sOC *pB)
{
    return true;
}

/*
================
SlipStreamBikeCollisionHandler

The same with the slipstream as the first object
================
*/
bool SlipStreamBikeCollisionHandler(sObjObjColRep *pRep)
{
    return BikeSlipStreamCollisionHandler(pRep);
}

/*
================
SlipStreamBikeCollisionIsSoft

The same with the slipstream as the first object
================
*/
bool SlipStreamBikeCollisionIsSoft(sOC *pA, sOC *pB)
{
    return BikeSlipStreamCollisionIsSoft(pB, pA);
}

/*
================
SlipStreamBikeTriggerCollideInterest

The same with the slipstream as the first object
================
*/
bool SlipStreamBikeTriggerCollideInterest(sOC *pA, sOC *pB)
{
    return BikeSlipStreamTriggerCollideInterest(pB, pA);
}
