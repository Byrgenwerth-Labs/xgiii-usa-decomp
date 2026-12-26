// control.h -- short functions of the bikes' physics

#ifndef CONTROL_H
#define CONTROL_H

#include "maths/inc/vecmat.h"

/*
================
ControlAddDirectForce

Gives a bike a push, which UpdateVelocity takes into its speed
================
*/
static inline void ControlAddDirectForce(sControl *pControl, sVec3 *pForce) // our name
{
    Vec3_AddEq(&pControl->directForce, pForce);
}

/*
================
ControlSubDirectForce

Gives a bike a push the opposite way
================
*/
static inline void ControlSubDirectForce(sControl *pControl, sVec3 *pForce) // our name
{
    Vec3_SubEq(&pControl->directForce, pForce);
}

/*
================
ControlAddDampedForce

Gives a bike a push that wears off over the next frames
================
*/
static inline void ControlAddDampedForce(sControl *pControl, sVec3 *pForce) // our name
{
    Vec3_AddEq(&pControl->directDampedForce, pForce);
}

/*
================
PolynomialEvaluate

The value of a polynomial for this input: the sum of its powers of it, each with its own scale
================
*/
static inline f32 PolynomialEvaluate(sPolynomial *pFormula, f32 input) // our name
{
    s32 count = pFormula->powers;
    sPowerScale *pData = pFormula->itemArray;
    f32 result = 0.0f;

    while (count--) {
        result += powf(input, pData->power) * pData->scale;
        pData++;
    }

    return result;
}

#endif
