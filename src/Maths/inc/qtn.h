// qtn.h -- quaternions

#ifndef QTN_H
#define QTN_H

#include "maths.h"
#include "mathtrig.h"

/*
================
Qtn_Set

Sets a quaternion
================
*/
static inline void Qtn_Set(sQtn *q, f32 w, f32 x, f32 y, f32 z)
{
    q->w = w;
    q->x = x;
    q->y = y;
    q->z = z;
}

/*
================
Qtn_SetIdentity

A quaternion that doesn't turn
================
*/
static inline void Qtn_SetIdentity(sQtn *q) // our name
{
    q->w = 1.0f;
    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.0f;
}

/*
================
Qtn_Copy

Copies a quaternion
================
*/
static inline void Qtn_Copy(sQtn *pQ1, sQtn *pQ2) // our name
{
    pQ1->w = pQ2->w;
    pQ1->x = pQ2->x;
    pQ1->y = pQ2->y;
    pQ1->z = pQ2->z;
}

/*
================
Qtn_Dot

The dot product
================
*/
static inline f32 Qtn_Dot(sQtn *q1, sQtn *q2)
{
    return q1->x * q2->x + q1->y * q2->y + q1->z * q2->z + q1->w * q2->w;
}

/*
================
Qtn_FromMat

The quaternion of a matrix
================
*/
static inline void Qtn_FromMat(sQtn *q, sMat33 *mat_p)
{
    f32 tr, s;
    int i, j, k;
    register f32 (*mat)[3];
    register f32 *qtn;

    mat = (f32 (*)[3]) mat_p;

    // the trace of the matrix
    tr = mat[0][0] + mat[1][1] + mat[2][2];

    if (tr > 0.0f) {
        s = Math_Sqrt(tr + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;

        q->x = (mat[1][2] - mat[2][1]) * s;
        q->y = (mat[2][0] - mat[0][2]) * s;
        q->z = (mat[0][1] - mat[1][0]) * s;
    } else {
        // start from the largest element of the diagonal
        qtn = (f32 *) q;
        i = 0;

        if (mat[1][1] > mat[0][0]) {
            i = 1;
        }
        if (mat[2][2] > mat[i][i]) {
            i = 2;
        }

        j = gaQtnNxt[i];
        k = gaQtnNxt[j];

        s = Math_Sqrt(mat[i][i] - (mat[j][j] + mat[k][k]) + 1.0f);

        qtn[i + 1] = s * 0.5f;
        s = 0.5f / s;

        qtn[0] = (mat[j][k] - mat[k][j]) * s;
        qtn[j + 1] = (mat[i][j] + mat[j][i]) * s;
        qtn[k + 1] = (mat[i][k] + mat[k][i]) * s;
    }
}

/*
================
Qtn_ToMat

The matrix of a quaternion
================
*/
static inline void Qtn_ToMat(sMat33 *mat_p, sQtn *q)
{
    register f32 (*mat)[3];
    f32 x2, y2, z2;
    f32 xx, yy, zz;
    f32 wx, wy, wz;
    f32 xy, yz, xz;

    mat = (f32 (*)[3]) mat_p;

    x2 = q->x + q->x;
    y2 = q->y + q->y;
    z2 = q->z + q->z;

    xx = q->x * x2;
    yy = q->y * y2;
    zz = q->z * z2;
    wx = q->w * x2;
    wy = q->w * y2;
    wz = q->w * z2;
    xy = q->x * y2;
    yz = q->y * z2;
    xz = q->x * z2;

    mat[0][0] = 1.0f - (yy + zz);
    mat[1][1] = 1.0f - (xx + zz);
    mat[2][2] = 1.0f - (xx + yy);

    mat[0][1] = xy + wz;
    mat[1][0] = xy - wz;

    mat[0][2] = xz - wy;
    mat[2][0] = xz + wy;

    mat[1][2] = yz + wx;
    mat[2][1] = yz - wx;
}

/*
================
Qtn_Slerp

A quaternion between two, the shorter way round. t is 0 for q1 and 1 for q2
================
*/
static inline void Qtn_Slerp(sQtn *q, sQtn *q1, sQtn *q2, f32 t)
{
    sQtn q2near;
    f32 theta;
    f32 costheta;
    f32 sintheta;
    f32 alpha;
    f32 beta;

    costheta = Qtn_Dot(q1, q2);

    if (costheta < 0.0f) {
        costheta = -costheta;

        q2near.x = -q2->x;
        q2near.y = -q2->y;
        q2near.z = -q2->z;
        q2near.w = -q2->w;
    } else {
        q2near = *q2;
    }

    if (1.0f - costheta > 1e-05f) {
        theta = acosf(costheta);
        sintheta = 1.0f / sinf(theta);

        alpha = sintheta * sinf((1.0f - t) * theta);
        beta = sintheta * sinf(t * theta);
    } else {
        alpha = 1.0f - t;
        beta = t;
    }

    q->x = alpha * q1->x + beta * q2near.x;
    q->y = alpha * q1->y + beta * q2near.y;
    q->z = alpha * q1->z + beta * q2near.z;
    q->w = alpha * q1->w + beta * q2near.w;
}

#endif
