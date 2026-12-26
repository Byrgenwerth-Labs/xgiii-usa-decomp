// vecmat.h -- vectors and matrices of 3 floats

#ifndef VECMAT_H
#define VECMAT_H

#include "maths.h"
#include "mathtrig.h"

static inline f32 Mat33_Det(sMat33 *pMat);

/*
================
Vec3_Set

Sets a vector
================
*/
static inline void Vec3_Set(sVec3 *pV, f32 x, f32 y, f32 z)
{
    pV->x = x;
    pV->y = y;
    pV->z = z;
}

/*
================
Vec3_Copy

Copies a vector
================
*/
static inline void Vec3_Copy(sVec3 *pDst, sVec3 *pSrc)
{
    *pDst = *pSrc;
}

/*
================
Vec3_Dot

The dot product
================
*/
static inline f32 Vec3_Dot(sVec3 *pV1, sVec3 *pV2)
{
    return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}

/*
================
Vec3_Cross

The cross product of pV2 and pV1, in this order
================
*/
static inline void Vec3_Cross(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    sVec3 dst;

    dst.x = pV1->z * pV2->y - pV1->y * pV2->z;
    dst.y = pV1->x * pV2->z - pV1->z * pV2->x;
    dst.z = pV1->y * pV2->x - pV1->x * pV2->y;
    *pDst = dst;
}

/*
================
Vec3_Add

pDst = pV1 + pV2
================
*/
static inline void Vec3_Add(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->x + pV2->x;
    pDst->y = pV1->y + pV2->y;
    pDst->z = pV1->z + pV2->z;
}

/*
================
Vec3_Sub

pDst = pV1 - pV2
================
*/
static inline void Vec3_Sub(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
    pDst->z = pV1->z - pV2->z;
}

/*
================
Vec3_AddEq

pDst += pV1
================
*/
static inline void Vec3_AddEq(sVec3 *pDst, sVec3 *pV1)
{
    pDst->x += pV1->x;
    pDst->y += pV1->y;
    pDst->z += pV1->z;
}

/*
================
Vec3_SubEq

pDst -= pV1
================
*/
static inline void Vec3_SubEq(sVec3 *pDst, sVec3 *pV1)
{
    pDst->x -= pV1->x;
    pDst->y -= pV1->y;
    pDst->z -= pV1->z;
}

/*
================
Vec3_Scale

pDst *= s
================
*/
static inline void Vec3_Scale(sVec3 *pDst, f32 s)
{
    pDst->x *= s;
    pDst->y *= s;
    pDst->z *= s;
}

/*
================
Vec3_ScaleAdd

pDst += pSrc * s
================
*/
static inline void Vec3_ScaleAdd(sVec3 *pDst, sVec3 *pSrc, f32 s)
{
    pDst->x += pSrc->x * s;
    pDst->y += pSrc->y * s;
    pDst->z += pSrc->z * s;
}

/*
================
Vec3_ScaleCopy

pDst = pV1 * s
================
*/
static inline void Vec3_ScaleCopy(sVec3 *pDst, sVec3 *pV1, f32 s)
{
    pDst->x = pV1->x * s;
    pDst->y = pV1->y * s;
    pDst->z = pV1->z * s;
}

/*
================
Vec3_Norm

Gives a vector the length 1, and returns the length it had
================
*/
static inline f32 Vec3_Norm(sVec3 *pVec)
{
    f32 len = Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);

    if (len > 0.0f) {
        Vec3_Scale(pVec, Math_Inv(len));
    }

    return len;
}

/*
================
Vec3_Len

The length of a vector
================
*/
static inline f32 Vec3_Len(sVec3 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

/*
================
Vec3_LenSquared

The square of the length
================
*/
static inline f32 Vec3_LenSquared(sVec3 *pVec)
{
    return pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z;
}

/*
================
Vec3_InvLen

1 divided by the length
================
*/
static inline f32 Vec3_InvLen(sVec3 *pVec) // our name
{
    return Math_Inv(Vec3_Len(pVec));
}

/*
================
Vec3_Neg

Turns a vector round
================
*/
static inline void Vec3_Neg(sVec3 *pV)
{
    pV->x = -pV->x;
    pV->y = -pV->y;
    pV->z = -pV->z;
}

/*
================
Vec3_Normalise

Gives a vector the length 1
================
*/
static inline void Vec3_Normalise(sVec3 *pV)
{
    f32 len;

    len = Vec3_Len(pV);

    if (len > 0.0f) {
        Vec3_Scale(pV, Math_Inv(len));
    }
}

/*
================
Vec3_NormCopy

The same for a copy, which isn't set for a vector without a length
================
*/
static inline void Vec3_NormCopy(sVec3 *pDst, sVec3 *pV1)
{
    f32 len;

    len = Vec3_Len(pV1);

    if (len > 0.0f) {
        Vec3_ScaleCopy(pDst, pV1, Math_Inv(len));
    }
}

/*
================
Vec3_MulMat

Multiplies a vector by a matrix
================
*/
static inline void Vec3_MulMat(sVec3 *pDst, sVec3 *pV1, sMat33 *pMat)
{
    sVec3 vec;

    vec.x = pV1->x * pMat->Xx + pV1->y * pMat->Yx + pV1->z * pMat->Zx;
    vec.y = pV1->x * pMat->Xy + pV1->y * pMat->Yy + pV1->z * pMat->Zy;
    vec.z = pV1->x * pMat->Xz + pV1->y * pMat->Yz + pV1->z * pMat->Zz;

    *pDst = vec;
}

/*
================
Vec3_MulMatTransp

Multiplies a vector by the transposed matrix, which turns it back
================
*/
static inline void Vec3_MulMatTransp(sVec3 *pDst, sVec3 *pV1, sMat33 *pMat)
{
    sVec3 vec;

    vec.x = pV1->x * pMat->Xx + pV1->y * pMat->Xy + pV1->z * pMat->Xz;
    vec.y = pV1->x * pMat->Yx + pV1->y * pMat->Yy + pV1->z * pMat->Yz;
    vec.z = pV1->x * pMat->Zx + pV1->y * pMat->Zy + pV1->z * pMat->Zz;

    *pDst = vec;
}

/*
================
Vec3_RotZ

Turns a vector around the Z axis. A whole turn is 65536
================
*/
static inline void Vec3_RotZ(sVec3 *pV, tAngle ang) // our name
{
    if (ang != 0) {
        f32 tempX = pV->x;
        f32 tempY = pV->y;
        f32 cosAngle = Math_Cos(ang);
        f32 sinAngle = Math_Sin(ang);

        pV->x = tempX * cosAngle - tempY * sinAngle;
        pV->y = tempY * cosAngle + tempX * sinAngle;
    }
}

/*
================
Mat33_Set

Sets a matrix from its nine numbers
================
*/
static inline void Mat33_Set(sMat33 *pMat, f32 Xx, f32 Xy, f32 Xz, f32 Yx, f32 Yy, f32 Yz, f32 Zx, f32 Zy, f32 Zz) // our name
{
    pMat->Xx = Xx;
    pMat->Xy = Xy;
    pMat->Xz = Xz;
    pMat->Yx = Yx;
    pMat->Yy = Yy;
    pMat->Yz = Yz;
    pMat->Zx = Zx;
    pMat->Zy = Zy;
    pMat->Zz = Zz;
}

/*
================
Mat33_SetIdentity

Sets a matrix to the identity
================
*/
static inline void Mat33_SetIdentity(sMat33 *pMat)
{
    pMat->Xx = 1.0f;
    pMat->Xy = 0.0f;
    pMat->Xz = 0.0f;
    pMat->Yx = 0.0f;
    pMat->Yy = 1.0f;
    pMat->Yz = 0.0f;
    pMat->Zx = 0.0f;
    pMat->Zy = 0.0f;
    pMat->Zz = 1.0f;
}

/*
================
Mat33_Copy

Copies a matrix
================
*/
static inline void Mat33_Copy(sMat33 *pDst, sMat33 *pSrc)
{
    pDst->Xx = pSrc->Xx;
    pDst->Xy = pSrc->Xy;
    pDst->Xz = pSrc->Xz;
    pDst->Yx = pSrc->Yx;
    pDst->Yy = pSrc->Yy;
    pDst->Yz = pSrc->Yz;
    pDst->Zx = pSrc->Zx;
    pDst->Zy = pSrc->Zy;
    pDst->Zz = pSrc->Zz;
}

/*
================
Mat33_CopyTransp

Copies a matrix, transposed
================
*/
static inline void Mat33_CopyTransp(sMat33 *pDst, sMat33 *pSrc)
{
    pDst->Xx = pSrc->Xx;
    pDst->Xy = pSrc->Yx;
    pDst->Xz = pSrc->Zx;
    pDst->Yx = pSrc->Xy;
    pDst->Yy = pSrc->Yy;
    pDst->Yz = pSrc->Zy;
    pDst->Zx = pSrc->Xz;
    pDst->Zy = pSrc->Yz;
    pDst->Zz = pSrc->Zz;
}

/*
================
Mat33_CopyInverse

The inverse of a matrix that only turns, or mirrors: the transposed one divided by the determinant
================
*/
static inline void Mat33_CopyInverse(sMat33 *pDst, sMat33 *pSrc)
{
    f32 invDet = 1.0f / Mat33_Det(pSrc);

    pDst->Xx = pSrc->Xx * invDet;
    pDst->Xy = pSrc->Yx * invDet;
    pDst->Xz = pSrc->Zx * invDet;
    pDst->Yx = pSrc->Xy * invDet;
    pDst->Yy = pSrc->Yy * invDet;
    pDst->Yz = pSrc->Zy * invDet;
    pDst->Zx = pSrc->Xz * invDet;
    pDst->Zy = pSrc->Yz * invDet;
    pDst->Zz = pSrc->Zz * invDet;
}

/*
================
Mat33_Det

The determinant
================
*/
static inline f32 Mat33_Det(sMat33 *pMat)
{
    return pMat->Xx * (pMat->Yy * pMat->Zz - pMat->Yz * pMat->Zy) - pMat->Xy
            * (pMat->Yx * pMat->Zz - pMat->Yz * pMat->Zx) + pMat->Xz * (pMat->Yx * pMat->Zy - pMat->Yy * pMat->Zx);
}

/*
================
Mat33_Transpose

Transposes a matrix
================
*/
static inline void Mat33_Transpose(sMat33 *pDst)
{
    f32 temp;

    temp = pDst->Xy;
    pDst->Xy = pDst->Yx;
    pDst->Yx = temp;

    temp = pDst->Xz;
    pDst->Xz = pDst->Zx;
    pDst->Zx = temp;

    temp = pDst->Yz;
    pDst->Yz = pDst->Zy;
    pDst->Zy = temp;
}

/*
================
Mat33_SetRotX

A matrix that turns around the X axis. A whole turn is 65536
================
*/
static inline void Mat33_SetRotX(sMat33 *pMat, tAngle ang)
{
    f32 sinAngle = Math_Sin(ang);
    f32 cosAngle = Math_Cos(ang);

    pMat->Xx = 1.0f;
    pMat->Xy = 0.0f;
    pMat->Xz = 0.0f;

    pMat->Yx = 0.0f;
    pMat->Yy = cosAngle;
    pMat->Yz = sinAngle;

    pMat->Zx = 0.0f;
    pMat->Zy = -sinAngle;
    pMat->Zz = cosAngle;
}

/*
================
Mat33_SetRotXFloat

The same with an angle in radians
================
*/
static inline void Mat33_SetRotXFloat(sMat33 *pMat, f32 ang)
{
    f32 sinAngle = sinf(ang);
    f32 cosAngle = cosf(ang);

    pMat->Xx = 1.0f;
    pMat->Xy = 0.0f;
    pMat->Xz = 0.0f;

    pMat->Yx = 0.0f;
    pMat->Yy = cosAngle;
    pMat->Yz = sinAngle;

    pMat->Zx = 0.0f;
    pMat->Zy = -sinAngle;
    pMat->Zz = cosAngle;
}

/*
================
Mat33_SetRotY

A matrix that turns around the Y axis
================
*/
static inline void Mat33_SetRotY(sMat33 *pMat, tAngle ang)
{
    f32 sinAngle = Math_Sin(ang);
    f32 cosAngle;

    cosAngle = Math_Cos(ang);

    pMat->Xx = cosAngle;
    pMat->Xy = 0.0f;
    pMat->Xz = -sinAngle;

    pMat->Yx = 0.0f;
    pMat->Yy = 1.0f;
    pMat->Yz = 0.0f;

    pMat->Zx = sinAngle;
    pMat->Zy = 0.0f;
    pMat->Zz = cosAngle;
}

/*
================
Mat33_SetRotYFloat

The same with an angle in radians
================
*/
static inline void Mat33_SetRotYFloat(sMat33 *pMat, f32 ang)
{
    f32 sinAngle = sinf(ang);
    f32 cosAngle = cosf(ang);

    pMat->Xx = cosAngle;
    pMat->Xy = 0.0f;
    pMat->Xz = -sinAngle;

    pMat->Yx = 0.0f;
    pMat->Yy = 1.0f;
    pMat->Yz = 0.0f;

    pMat->Zx = sinAngle;
    pMat->Zy = 0.0f;
    pMat->Zz = cosAngle;
}

/*
================
Mat33_SetRotZFloat

A matrix that turns around the Z axis, by an angle in radians
================
*/
static inline void Mat33_SetRotZFloat(sMat33 *pMat, f32 ang)
{
    f32 sinAngle = sinf(ang);
    f32 cosAngle;

    cosAngle = cosf(ang);

    pMat->Xx = cosAngle;
    pMat->Xy = sinAngle;
    pMat->Xz = 0.0f;

    pMat->Yx = -sinAngle;
    pMat->Yy = cosAngle;

    pMat->Yz = 0.0f;

    pMat->Zx = 0.0f;
    pMat->Zy = 0.0f;
    pMat->Zz = 1.0f;
}

/*
================
Mat33_SetRotYXZ

A matrix that turns around Y, then X and then Z
================
*/
static inline void Mat33_SetRotYXZ(sMat33 *pMat, tAngle x, tAngle y, tAngle z)
{
    f32 cx = Math_Cos(x);
    f32 sx = Math_Sin(x);
    f32 cy;
    f32 sy;
    f32 cz;
    f32 sz;

    cy = Math_Cos(y);
    sy = Math_Sin(y);

    cz = Math_Cos(z);
    sz = Math_Sin(z);

    pMat->Xx = cz * cy - sz * sx * sy;
    pMat->Xy = cy * sz + sy * sx * cz;
    pMat->Xz = -(sy * cx);

    pMat->Yx = -(cx * sz);
    pMat->Yy = cz * cx;
    pMat->Yz = sx;

    pMat->Zx = sy * cz + sx * cy * sz;
    pMat->Zy = sy * sz - cy * sx * cz;
    pMat->Zz = cy * cx;
}

/*
================
Mat33_SetRotXYZ

A matrix that turns around X, then Y and then Z
================
*/
static inline void Mat33_SetRotXYZ(sMat33 *pMat, tAngle x, tAngle y, tAngle z)
{
    f32 cx = Math_Cos(x);
    f32 sx = Math_Sin(x);
    f32 cy;
    f32 sy;
    f32 cz;
    f32 sz;

    cy = Math_Cos(y);
    sy = Math_Sin(y);

    cz = Math_Cos(z);
    sz = Math_Sin(z);

    pMat->Xx = cy * cz;
    pMat->Xy = cy * sz;
    pMat->Xz = -sy;

    pMat->Yx = -sz * cx + sx * sy * cz;
    pMat->Yy = cx * cz + sx * sy * sz;
    pMat->Yz = sx * cy;

    pMat->Zx = sx * sz + cx * sy * cz;
    pMat->Zy = -sx * cz + cx * sy * sz;
    pMat->Zz = cx * cy;
}

/*
================
Mat33_Rot

A matrix that turns around v, which has the length 1
================
*/
static inline void Mat33_Rot(sMat33 *pMat, sVec3 *v, tAngle ang)
{
    f32 s;
    f32 c;
    f32 t;
    f32 txy;
    f32 tyz;
    f32 txz;
    f32 xs;
    f32 ys;
    f32 zs;

    s = Math_Sin(ang);
    c = Math_Cos(ang);
    t = 1.0f - c;

    txy = t * (v->x * v->y);
    tyz = t * (v->y * v->z);
    txz = t * (v->x * v->z);

    xs = v->x * s;
    ys = v->y * s;
    zs = v->z * s;

    pMat->Xx = t * (v->x * v->x) + c;
    pMat->Yy = t * (v->y * v->y) + c;
    pMat->Zz = t * (v->z * v->z) + c;

    pMat->Xy = txy + zs;
    pMat->Xz = txz - ys;
    pMat->Yx = txy - zs;
    pMat->Yz = tyz + xs;
    pMat->Zx = txz + ys;
    pMat->Zy = tyz - xs;
}

/*
================
Mat33_Mul

pDst = pMat1 * pMat2. pDst may be one of them
================
*/
static inline void Mat33_Mul(sMat33 *pDst, sMat33 *pMat1, sMat33 *pMat2)
{
    sMat33 mat;

    mat.Xx = pMat1->Xx * pMat2->Xx + pMat1->Xy * pMat2->Yx + pMat1->Xz * pMat2->Zx;
    mat.Xy = pMat1->Xx * pMat2->Xy + pMat1->Xy * pMat2->Yy + pMat1->Xz * pMat2->Zy;
    mat.Xz = pMat1->Xx * pMat2->Xz + pMat1->Xy * pMat2->Yz + pMat1->Xz * pMat2->Zz;

    mat.Yx = pMat1->Yx * pMat2->Xx + pMat1->Yy * pMat2->Yx + pMat1->Yz * pMat2->Zx;
    mat.Yy = pMat1->Yx * pMat2->Xy + pMat1->Yy * pMat2->Yy + pMat1->Yz * pMat2->Zy;
    mat.Yz = pMat1->Yx * pMat2->Xz + pMat1->Yy * pMat2->Yz + pMat1->Yz * pMat2->Zz;

    mat.Zx = pMat1->Zx * pMat2->Xx + pMat1->Zy * pMat2->Yx + pMat1->Zz * pMat2->Zx;
    mat.Zy = pMat1->Zx * pMat2->Xy + pMat1->Zy * pMat2->Yy + pMat1->Zz * pMat2->Zy;
    mat.Zz = pMat1->Zx * pMat2->Xz + pMat1->Zy * pMat2->Yz + pMat1->Zz * pMat2->Zz;

    *pDst = mat;
}

/*
================
Mat33_MulTranspRight

pDst = pMat1 * the transposed pMat2. pDst must be neither of them
================
*/
static inline void Mat33_MulTranspRight(sMat33 *pDst, sMat33 *pMat1, sMat33 *pMat2)
{
    pDst->Xx = pMat1->Xx * pMat2->Xx + pMat1->Xy * pMat2->Xy + pMat1->Xz * pMat2->Xz;
    pDst->Xy = pMat1->Xx * pMat2->Yx + pMat1->Xy * pMat2->Yy + pMat1->Xz * pMat2->Yz;
    pDst->Xz = pMat1->Xx * pMat2->Zx + pMat1->Xy * pMat2->Zy + pMat1->Xz * pMat2->Zz;

    pDst->Yx = pMat1->Yx * pMat2->Xx + pMat1->Yy * pMat2->Xy + pMat1->Yz * pMat2->Xz;
    pDst->Yy = pMat1->Yx * pMat2->Yx + pMat1->Yy * pMat2->Yy + pMat1->Yz * pMat2->Yz;
    pDst->Yz = pMat1->Yx * pMat2->Zx + pMat1->Yy * pMat2->Zy + pMat1->Yz * pMat2->Zz;

    pDst->Zx = pMat1->Zx * pMat2->Xx + pMat1->Zy * pMat2->Xy + pMat1->Zz * pMat2->Xz;
    pDst->Zy = pMat1->Zx * pMat2->Yx + pMat1->Zy * pMat2->Yy + pMat1->Zz * pMat2->Yz;
    pDst->Zz = pMat1->Zx * pMat2->Zx + pMat1->Zy * pMat2->Zy + pMat1->Zz * pMat2->Zz;
}

/*
================
Mat33_SetWithBasisVectors

Sets the three rows of a matrix
================
*/
static inline void Mat33_SetWithBasisVectors(sMat33 *pMat, sVec3 *pBasisX, sVec3 *pBasisY, sVec3 *pBasisZ)
{
    pMat->Xx = pBasisX->x;
    pMat->Xy = pBasisX->y;
    pMat->Xz = pBasisX->z;

    pMat->Yx = pBasisY->x;
    pMat->Yy = pBasisY->y;
    pMat->Yz = pBasisY->z;

    pMat->Zx = pBasisZ->x;
    pMat->Zy = pBasisZ->y;
    pMat->Zz = pBasisZ->z;
}

#endif
