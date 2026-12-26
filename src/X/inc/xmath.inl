// xmath.inl -- the matrix stacks

#ifndef XMATH_INL
#define XMATH_INL

#include "xlibvu0.inl"

/*
================
XMatrixMode

Sets which stack the functions below work with
================
*/
static inline void XMatrixMode(eXMathStack stack)
{
    sXMathClass *pXMath = &gXMathClass;

    pXMath->currStack = stack;
    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
}

/*
================
XLoadIdentity

Sets the matrix on top to the identity
================
*/
static inline void XLoadIdentity(void)
{
    sXMathClass *pXMath = &gXMathClass;

    sceVu0UnitMatrix((float (*)[4]) pXMath->pCurrMatrix);

    pXMath->isCurrentIdentity = 1;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 1;
}

/*
================
XPushMatrix

Puts a copy of the matrix on top of the stack
================
*/
static inline void XPushMatrix(void)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX *pMat;

    if (pXMath->currDepth[pXMath->currStack] < 31) {
        pXMath->currDepth[pXMath->currStack]++;
        pMat = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
        sceVu0CopyMatrix((float (*)[4]) pMat, (float (*)[4]) pXMath->pCurrMatrix);
        pXMath->pCurrMatrix = pMat;
        pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = pXMath->isCurrentIdentity;
    }
}

/*
================
XPopMatrix

Goes back to the matrix below
================
*/
static inline void XPopMatrix(void)
{
    sXMathClass *pXMath = &gXMathClass;

    if (pXMath->currDepth[pXMath->currStack] == 0) {
        return;
    }

    pXMath->currDepth[pXMath->currStack]--;
    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
}

/*
================
XTranslate

Moves the matrix
================
*/
static inline void XTranslate(f32 x, f32 y, f32 z)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX transMat;

    transMat[0][0] = 1.0f;
    transMat[1][0] = 0.0f;
    transMat[2][0] = 0.0f;
    transMat[3][0] = x;
    transMat[0][1] = 0.0f;
    transMat[1][1] = 1.0f;
    transMat[2][1] = 0.0f;
    transMat[3][1] = y;
    transMat[0][2] = 0.0f;
    transMat[1][2] = 0.0f;
    transMat[2][2] = 1.0f;
    transMat[3][2] = z;
    transMat[0][3] = 0.0f;
    transMat[1][3] = 0.0f;
    transMat[2][3] = 0.0f;
    transMat[3][3] = 1.0f;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, transMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XLoadMatrix44

Sets the matrix
================
*/
static inline void XLoadMatrix44(sMat44 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX loadMat;

    loadMat[0][0] = pMat->Xx;
    loadMat[0][1] = pMat->Xy;
    loadMat[0][2] = pMat->Xz;
    loadMat[0][3] = pMat->Xw;
    loadMat[1][0] = pMat->Yx;
    loadMat[1][1] = pMat->Yy;
    loadMat[1][2] = pMat->Yz;
    loadMat[1][3] = pMat->Yw;
    loadMat[2][0] = pMat->Zx;
    loadMat[2][1] = pMat->Zy;
    loadMat[2][2] = pMat->Zz;
    loadMat[2][3] = pMat->Zw;
    loadMat[3][0] = pMat->Wx;
    loadMat[3][1] = pMat->Wy;
    loadMat[3][2] = pMat->Wz;
    loadMat[3][3] = pMat->Ww;

    sceVu0CopyMatrix((float (*)[4]) pXMath->pCurrMatrix, loadMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XGetMatrix44

Reads the matrix. It doesn't count as the identity any more after that
================
*/
static inline void XGetMatrix44(sMat44 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX loadMat;

    sceVu0CopyMatrix(loadMat, (float (*)[4]) pXMath->pCurrMatrix);

    pMat->Xx = loadMat[0][0];
    pMat->Xy = loadMat[0][1];
    pMat->Xz = loadMat[0][2];
    pMat->Xw = loadMat[0][3];
    pMat->Yx = loadMat[1][0];
    pMat->Yy = loadMat[1][1];
    pMat->Yz = loadMat[1][2];
    pMat->Yw = loadMat[1][3];
    pMat->Zx = loadMat[2][0];
    pMat->Zy = loadMat[2][1];
    pMat->Zz = loadMat[2][2];
    pMat->Zw = loadMat[2][3];
    pMat->Wx = loadMat[3][0];
    pMat->Wy = loadMat[3][1];
    pMat->Wz = loadMat[3][2];
    pMat->Ww = loadMat[3][3];

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XMultMatrix33

Multiplies the matrix by another
================
*/
static inline void XMultMatrix33(sMat33 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX mulMat;

    mulMat[0][0] = pMat->Xx;
    mulMat[0][1] = pMat->Xy;
    mulMat[0][2] = pMat->Xz;
    mulMat[0][3] = 0.0f;
    mulMat[1][0] = pMat->Yx;
    mulMat[1][1] = pMat->Yy;
    mulMat[1][2] = pMat->Yz;
    mulMat[1][3] = 0.0f;
    mulMat[2][0] = pMat->Zx;
    mulMat[2][1] = pMat->Zy;
    mulMat[2][2] = pMat->Zz;
    mulMat[2][3] = 0.0f;
    mulMat[3][0] = 0.0f;
    mulMat[3][1] = 0.0f;
    mulMat[3][2] = 0.0f;
    mulMat[3][3] = 1.0f;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, mulMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XGetModel

The matrix on top of the stack of the objects
================
*/
static inline sceVu0FMATRIX *XGetModel(void)
{
    sXMathClass *pXMath = &gXMathClass;

    return &pXMath->stack[X_MODEL][pXMath->currDepth[X_MODEL]];
}

/*
================
XGetView

The matrix on top of the stack of the camera
================
*/
static inline sceVu0FMATRIX *XGetView(void)
{
    sXMathClass *pXMath = &gXMathClass;

    return &pXMath->stack[X_VIEW][pXMath->currDepth[X_VIEW]];
}

#endif
