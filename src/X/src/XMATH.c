// XMATH.c -- the matrix stacks

#include "common.h"

sXMathClass gXMathClass;

/*
================
XMathInit

Clears the three stacks
================
*/
void XMathInit(void)
{
    sXMathClass *pXMath = &gXMathClass;
    s32 i;

    pXMath->currStack = 0;

    for (i = 0; i < X_MATH_NUM_STACKS; i++) {
        pXMath->currDepth[i] = 0;
        sceVu0UnitMatrix(pXMath->stack[i][0]);
        pXMath->isIdentity[i][0] = 1;
    }

    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = 1;
}
