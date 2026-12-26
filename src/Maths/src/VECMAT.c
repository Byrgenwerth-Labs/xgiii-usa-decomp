// VECMAT.c -- constant matrices, and taking a matrix apart into its position, turn and scale

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"

sMat22 gIdentity22 = { 1.0f, 0.0f, 0.0f, 1.0f };
sMat33 gIdentity33 = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
sMat44 gIdentity44 = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
sMat43 gIdentity43 = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
sMat33 gNull33 = { 0.0f };
sVec3 gNullVec3 = { 0.0f };

/*
================
Mat43_Decomp

Takes a matrix with a position apart: position, turn, scale and the turn of the axes that it scales along. Nothing in this game calls it, so the
rest of this file isn't used either
================
*/
void Mat43_Decomp(sMatAffineParts *pParts, sMat43 *pMat)
{
    HMatrix hm;
    AffineParts tempParts;

    // the matrix that decomp_affine takes is for column vectors, so this is the transposed one
    hm[0][0] = pMat->Xx;
    hm[1][1] = pMat->Yy;
    hm[2][2] = pMat->Zz;

    hm[3][0] = 0.0f;
    hm[3][1] = 0.0f;
    hm[3][2] = 0.0f;
    hm[3][3] = 1.0f;

    hm[0][1] = pMat->Yx;
    hm[0][2] = pMat->Zx;
    hm[0][3] = pMat->Wx;

    hm[1][0] = pMat->Xy;
    hm[1][2] = pMat->Zy;
    hm[1][3] = pMat->Wy;

    hm[2][0] = pMat->Xz;
    hm[2][1] = pMat->Yz;
    hm[2][3] = pMat->Wz;

    decomp_affine(hm, &tempParts);

    pParts->detSign = tempParts.f;
    Vec3_Set(&pParts->transVec, tempParts.t.x, tempParts.t.y, tempParts.t.z);
    Qtn_Set(&pParts->rotQtn, tempParts.q.w, tempParts.q.x, tempParts.q.y, tempParts.q.z);
    Qtn_Set(&pParts->scaleQtn, tempParts.u.w, tempParts.u.x, tempParts.u.y, tempParts.u.z);
    Vec3_Set(&pParts->scale, tempParts.k.x, tempParts.k.y, tempParts.k.z);
}

/*
================
Mat44_Decomp

The same for a matrix of four rows and four columns, whose last column isn't used
================
*/
void Mat44_Decomp(sMatAffineParts *pParts, sMat44 *pMat)
{
    HMatrix hm;
    AffineParts tempParts;

    hm[0][0] = pMat->Xx;
    hm[1][1] = pMat->Yy;
    hm[2][2] = pMat->Zz;

    hm[3][0] = 0.0f;
    hm[3][1] = 0.0f;
    hm[3][2] = 0.0f;
    hm[3][3] = 1.0f;

    hm[0][1] = pMat->Yx;
    hm[0][2] = pMat->Zx;
    hm[0][3] = pMat->Wx;

    hm[1][0] = pMat->Xy;
    hm[1][2] = pMat->Zy;
    hm[1][3] = pMat->Wy;

    hm[2][0] = pMat->Xz;
    hm[2][1] = pMat->Yz;
    hm[2][3] = pMat->Wz;

    decomp_affine(hm, &tempParts);

    pParts->detSign = tempParts.f;
    Vec3_Set(&pParts->transVec, tempParts.t.x, tempParts.t.y, tempParts.t.z);
    Qtn_Set(&pParts->rotQtn, tempParts.q.w, tempParts.q.x, tempParts.q.y, tempParts.q.z);
    Qtn_Set(&pParts->scaleQtn, tempParts.u.w, tempParts.u.x, tempParts.u.y, tempParts.u.z);
    Vec3_Set(&pParts->scale, tempParts.k.x, tempParts.k.y, tempParts.k.z);
}

// From here on this is "Polar Matrix Decomposition" by Ken Shoemake, from the book Graphics Gems IV, with its names. Its matrices are for column
// vectors, and have the position in the last column. An affine matrix is taken apart into T F R U K U', where ' is the transposed one:
// T moves, F is 1 or -1, R turns, K scales along the axes, and U turns these axes.

#define SQRTHALF 0.7071067811865475244

/*
================
mat_mult

AB = A * B, only the upper left 3 by 3 of each
================
*/
void mat_mult(HMatrix A, HMatrix B, HMatrix AB)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            AB[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j] + A[i][2] * B[2][j];
        }
    }
}

/*
================
vdot

The dot product of two vectors of length 3
================
*/
f32 vdot(f32 *va, f32 *vb)
{
    return va[0] * vb[0] + va[1] * vb[1] + va[2] * vb[2];
}

/*
================
vcross

v is the cross product of va and vb. It must be neither of them
================
*/
void vcross(f32 *va, f32 *vb, f32 *v)
{
    v[0] = va[1] * vb[2] - va[2] * vb[1];
    v[1] = va[2] * vb[0] - va[0] * vb[2];
    v[2] = va[0] * vb[1] - va[1] * vb[0];
}

/*
================
adjoint_transpose

The transposed inverse of M, times M's determinant
================
*/
void adjoint_transpose(HMatrix M, HMatrix MadjT)
{
    vcross(M[1], M[2], MadjT[0]);
    vcross(M[2], M[0], MadjT[1]);
    vcross(M[0], M[1], MadjT[2]);
}

/*
================
Qt_

A quaternion from its four numbers
================
*/
Quat Qt_(f32 x, f32 y, f32 z, f32 w)
{
    Quat qq;

    qq.x = x;
    qq.y = y;
    qq.z = z;
    qq.w = w;
    return qq;
}

/*
================
Qt_Conj

The conjugate, which turns back
================
*/
Quat Qt_Conj(Quat q)
{
    Quat qq;

    qq.x = -q.x;
    qq.y = -q.y;
    qq.z = -q.z;
    qq.w = q.w;
    return qq;
}

/*
================
Qt_Mul

qL * qR: turns by qR first, then by qL
================
*/
Quat Qt_Mul(Quat qL, Quat qR)
{
    Quat qq;

    qq.w = qL.w * qR.w - qL.x * qR.x - qL.y * qR.y - qL.z * qR.z;
    qq.x = qL.w * qR.x + qL.x * qR.w + qL.y * qR.z - qL.z * qR.y;
    qq.y = qL.w * qR.y + qL.y * qR.w + qL.z * qR.x - qL.x * qR.z;
    qq.z = qL.w * qR.z + qL.z * qR.w + qL.x * qR.y - qL.y * qR.x;
    return qq;
}

/*
================
Qt_Scale

All four numbers times w
================
*/
Quat Qt_Scale(Quat q, f32 w)
{
    Quat qq;

    qq.w = q.w * w;
    qq.x = q.x * w;
    qq.y = q.y * w;
    qq.z = q.z * w;
    return qq;
}

/*
================
Qt_FromMatrix

The quaternion of a matrix that only turns. It starts from w or, if the trace is negative, from the one of x, y and z that is largest, so that it
never divides by something near 0
================
*/
Quat Qt_FromMatrix(HMatrix mat)
{
    Quat qu;
    double tr, s;

    tr = mat[X][X] + mat[Y][Y] + mat[Z][Z];
    if (tr >= 0.0) {
        s = sqrt(tr + mat[W][W]);
        qu.w = s * 0.5;
        s = 0.5 / s;
        qu.x = (mat[Z][Y] - mat[Y][Z]) * s;
        qu.y = (mat[X][Z] - mat[Z][X]) * s;
        qu.z = (mat[Y][X] - mat[X][Y]) * s;
    } else {
        int h = X;

        if (mat[Y][Y] > mat[X][X]) {
            h = Y;
        }
        if (mat[Z][Z] > mat[h][h]) {
            h = Z;
        }

        switch (h) {
        case X:
            s = sqrt((mat[X][X] - (mat[Y][Y] + mat[Z][Z])) + mat[W][W]);
            qu.x = s * 0.5;
            s = 0.5 / s;
            qu.y = (mat[X][Y] + mat[Y][X]) * s;
            qu.z = (mat[Z][X] + mat[X][Z]) * s;
            qu.w = (mat[Z][Y] - mat[Y][Z]) * s;
            break;
        case Y:
            s = sqrt((mat[Y][Y] - (mat[Z][Z] + mat[X][X])) + mat[W][W]);
            qu.y = s * 0.5;
            s = 0.5 / s;
            qu.z = (mat[Y][Z] + mat[Z][Y]) * s;
            qu.x = (mat[X][Y] + mat[Y][X]) * s;
            qu.w = (mat[X][Z] - mat[Z][X]) * s;
            break;
        case Z:
            s = sqrt((mat[Z][Z] - (mat[X][X] + mat[Y][Y])) + mat[W][W]);
            qu.z = s * 0.5;
            s = 0.5 / s;
            qu.x = (mat[Z][X] + mat[X][Z]) * s;
            qu.y = (mat[Y][Z] + mat[Z][Y]) * s;
            qu.w = (mat[Y][X] - mat[X][Y]) * s;
            break;
        }
    }
    if (mat[W][W] != 1.0) {
        qu = Qt_Scale(qu, 1.0 / sqrt(mat[W][W]));
    }
    return qu;
}

static HMatrix mat_id = {
    { 1.0f },
    { 0.0f, 1.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};

/*
================
mat_norm

The largest sum of a row's absolute values, or with tpose of a column's
================
*/
f32 mat_norm(HMatrix M, int tpose)
{
    int i;
    f32 sum, max;

    max = 0.0;
    for (i = 0; i < 3; i++) {
        if (tpose) {
            sum = fabs(M[0][i]) + fabs(M[1][i]) + fabs(M[2][i]);
        } else {
            sum = fabs(M[i][0]) + fabs(M[i][1]) + fabs(M[i][2]);
        }
        if (max < sum) {
            max = sum;
        }
    }
    return max;
}

/*
================
norm_inf

The largest sum of a row's absolute values
================
*/
f32 norm_inf(HMatrix M)
{
    return mat_norm(M, 0);
}

/*
================
norm_one

The largest sum of a column's absolute values
================
*/
f32 norm_one(HMatrix M)
{
    return mat_norm(M, 1);
}

/*
================
find_max_col

The column that has the element with the largest absolute value, or -1 if all are 0
================
*/
int find_max_col(HMatrix M)
{
    f32 abs, max;
    int i, j, col;

    max = 0.0;
    col = -1;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            abs = M[i][j];
            if (abs < 0.0) {
                abs = -abs;
            }
            if (abs > max) {
                max = abs;
                col = j;
            }
        }
    }
    return col;
}

/*
================
make_reflector

u for a reflection (Householder's) that turns v into a vector along z
================
*/
void make_reflector(f32 *v, f32 *u)
{
    f32 s = sqrt(vdot(v, v));

    u[0] = v[0];
    u[1] = v[1];
    u[2] = v[2] + ((v[2] < 0.0) ? -s : s);
    s = sqrt(2.0 / vdot(u, u));
    u[0] = u[0] * s;
    u[1] = u[1] * s;
    u[2] = u[2] * s;
}

/*
================
reflect_cols

Reflects the columns of M with a u of make_reflector
================
*/
void reflect_cols(HMatrix M, f32 *u)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        f32 s = u[0] * M[0][i] + u[1] * M[1][i] + u[2] * M[2][i];

        for (j = 0; j < 3; j++) {
            M[j][i] -= u[j] * s;
        }
    }
}

/*
================
reflect_rows

The same for the rows
================
*/
void reflect_rows(HMatrix M, f32 *u)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        f32 s = vdot(u, M[i]);

        for (j = 0; j < 3; j++) {
            M[i][j] -= u[j] * s;
        }
    }
}

/*
================
do_rank1

Q is the turn in a matrix M that has rank 1 or 0. M changes
================
*/
void do_rank1(HMatrix M, HMatrix Q)
{
    f32 v1[3], v2[3];
    int col;

    {
        int i, j;

        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                Q[i][j] = mat_id[i][j];
            }
        }
    }

    // a matrix of rank 1 has a column that isn't 0
    col = find_max_col(M);
    if (col < 0) {
        return;
    }

    v1[0] = M[0][col];
    v1[1] = M[1][col];
    v1[2] = M[2][col];
    make_reflector(v1, v1);
    reflect_cols(M, v1);

    v2[0] = M[2][0];
    v2[1] = M[2][1];
    v2[2] = M[2][2];
    make_reflector(v2, v2);
    reflect_rows(M, v2);

    if (M[2][2] < 0.0) {
        Q[2][2] = -1.0;
    }
    reflect_cols(Q, v1);
    reflect_rows(Q, v2);
}

/*
================
do_rank2

Q is the turn in a matrix M whose determinant is 0. MadjT is M's adjoint_transpose. M changes
================
*/
void do_rank2(HMatrix M, HMatrix MadjT, HMatrix Q)
{
    f32 v1[3], v2[3];
    f32 w, x, y, z, c, s, d;
    int col;

    // if M has rank 2, MadjT has a column that isn't 0
    col = find_max_col(MadjT);
    if (col < 0) {
        do_rank1(M, Q);
        return;
    }

    v1[0] = MadjT[0][col];
    v1[1] = MadjT[1][col];
    v1[2] = MadjT[2][col];
    make_reflector(v1, v1);
    reflect_cols(M, v1);
    vcross(M[0], M[1], v2);
    make_reflector(v2, v2);
    reflect_rows(M, v2);

    w = M[0][0];
    x = M[0][1];
    y = M[1][0];
    z = M[1][1];
    if (w * z > x * y) {
        c = z + w;
        s = y - x;
        d = sqrt(c * c + s * s);
        c = c / d;
        s = s / d;
        Q[0][0] = Q[1][1] = c;
        Q[0][1] = -(Q[1][0] = s);
    } else {
        c = z - w;
        s = y + x;
        d = sqrt(c * c + s * s);
        c = c / d;
        s = s / d;
        Q[0][0] = -(Q[1][1] = c);
        Q[0][1] = Q[1][0] = s;
    }
    Q[0][2] = Q[2][0] = Q[1][2] = Q[2][1] = 0.0;
    Q[2][2] = 1.0;
    reflect_cols(Q, v1);
    reflect_rows(Q, v2);
}

/*
================
polar_decomp

M = Q S: Q turns, or turns and mirrors, and S is symmetric. Higham's method, which comes nearer to Q in each step. Returns the sign of M's
determinant
================
*/
f32 polar_decomp(HMatrix M, HMatrix Q, HMatrix S)
{
    HMatrix Mk, MadjTk, Ek;
    f32 det, M_one, M_inf, MadjT_one, MadjT_inf, E_one, gamma, g1, g2;    // named as in Graphics Gems IV
    int i, j;

    {
        int i, j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                Mk[i][j] = M[j][i];
            }
        }
    }
    M_one = norm_one(Mk);
    M_inf = norm_inf(Mk);
    do {
        adjoint_transpose(Mk, MadjTk);
        det = vdot(Mk[0], MadjTk[0]);
        if (det == 0.0) {
            do_rank2(Mk, MadjTk, Mk);
            break;
        }

        MadjT_one = norm_one(MadjTk);
        MadjT_inf = norm_inf(MadjTk);
        gamma = sqrt(sqrt((MadjT_one * MadjT_inf) / (M_one * M_inf)) / fabs(det));
        g1 = gamma * 0.5;
        g2 = 0.5 / (gamma * det);

        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Ek[i][j] = Mk[i][j];
                }
            }
        }
        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Mk[i][j] = g1 * Mk[i][j] + g2 * MadjTk[i][j];
                }
            }
        }
        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Ek[i][j] -= Mk[i][j];
                }
            }
        }
        E_one = norm_one(Ek);
        M_one = norm_one(Mk);
        M_inf = norm_inf(Mk);
    } while (E_one > (M_one * 1.0e-6));

    {
        int i, j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                Q[i][j] = Mk[j][i];
            }
        }
    }
    Q[W][X] = Q[X][W] = Q[W][Y] = Q[Y][W] = Q[W][Z] = Q[Z][W] = 0;
    Q[W][W] = 1;

    mat_mult(Mk, M, S);
    S[W][X] = S[X][W] = S[W][Y] = S[Y][W] = S[W][Z] = S[Z][W] = 0;
    S[W][W] = 1;

    // away with the rounding errors that make S unsymmetric
    for (i = 0; i < 3; i++) {
        for (j = i; j < 3; j++) {
            S[i][j] = S[j][i] = 0.5 * (S[i][j] + S[j][i]);
        }
    }
    return det;
}

/*
================
spect_decomp

S = U K U' for a symmetric S. U turns, and the result is the diagonal of K, the scale along each axis. Jacobi's method, at most 20 rounds
================
*/
HVect spect_decomp(HMatrix S, HMatrix U)
{
    HVect kv;
    double Diag[3], OffD[3];
    double g, h, fabsh, fabsOffDi, t, theta, c, s, tau, ta, OffDq, a, b;    // named as in Graphics Gems IV
    static char nxt[] = { Y, Z, X };
    int sweep, i, j;

    {
        int i, j;

        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                U[i][j] = mat_id[i][j];
            }
        }
    }
    Diag[X] = S[X][X];
    Diag[Y] = S[Y][Y];
    Diag[Z] = S[Z][Z];
    OffD[X] = S[Y][Z];                                      // each stands at the index of the axis that isn't in it
    OffD[Y] = S[Z][X];
    OffD[Z] = S[X][Y];

    for (sweep = 20; sweep > 0; sweep--) {
        f32 sm = fabs(OffD[X]) + fabs(OffD[Y]) + fabs(OffD[Z]);    // named as in Graphics Gems IV

        if (sm == 0.0) {
            break;
        }
        for (i = Z; i >= X; i--) {
            int p = nxt[i];
            int q = nxt[p];

            fabsOffDi = fabs(OffD[i]);
            g = 100.0 * fabsOffDi;
            if (fabsOffDi > 0.0) {
                h = Diag[q] - Diag[p];
                fabsh = fabs(h);
                if (fabsh + g == fabsh) {
                    t = OffD[i] / h;
                } else {
                    theta = 0.5 * h / OffD[i];
                    t = 1.0 / (fabs(theta) + sqrt(theta * theta + 1.0));
                    if (theta < 0.0) {
                        t = -t;
                    }
                }
                c = 1.0 / sqrt(t * t + 1.0);
                s = t * c;
                tau = s / (c + 1.0);
                ta = t * OffD[i];
                OffD[i] = 0.0;
                Diag[p] -= ta;
                Diag[q] += ta;
                OffDq = OffD[q];
                OffD[q] -= s * (OffD[p] + tau * OffD[q]);
                OffD[p] += s * (OffDq - tau * OffD[p]);
                for (j = Z; j >= X; j--) {
                    a = U[j][p];
                    b = U[j][q];
                    U[j][p] -= s * (b + tau * a);
                    U[j][q] += s * (a - tau * b);
                }
            }
        }
    }
    kv.x = Diag[X];
    kv.y = Diag[Y];
    kv.z = Diag[Z];
    kv.w = 1.0;
    return kv;
}

/*
================
snuggle

Of all quaternions that turn the scaled axes the same way, as the axes may change places and those with equal scale may turn freely, finds the one
for which the whole turns least. Returns what q is to be multiplied by, and puts the scales of k into the new order
================
*/
Quat snuggle(Quat q, HVect *k)
{
    Quat p;
    f32 ka[4];                                              // the last one is for changing places
    int i, turn = -1;

    ka[X] = k->x;
    ka[Y] = k->y;
    ka[Z] = k->z;
    if (ka[X] == ka[Y]) {
        if (ka[X] == ka[Z]) {
            turn = W;
        } else {
            turn = Z;
        }
    } else {
        if (ka[X] == ka[Z]) {
            turn = Y;
        } else if (ka[Y] == ka[Z]) {
            turn = X;
        }
    }

    if (turn >= 0) {
        // two scales are equal, or all of them
        Quat qtoz, qp;
        unsigned neg[3], win;
        double mag[3], t;    // named as in Graphics Gems IV
        static Quat qxtoz = { 0.0f, SQRTHALF, 0.0f, SQRTHALF };
        static Quat qytoz = { SQRTHALF, 0.0f, 0.0f, SQRTHALF };
        static Quat qppmm = { 0.5f, 0.5f, -0.5f, -0.5f };
        static Quat qpppp = { 0.5f, 0.5f, 0.5f, 0.5f };
        static Quat qmpmm = { -0.5f, 0.5f, -0.5f, -0.5f };
        static Quat qpppm = { 0.5f, 0.5f, 0.5f, -0.5f };
        static Quat q0001 = { 0.0f, 0.0f, 0.0f, 1.0f };
        static Quat q1000 = { 1.0f, 0.0f, 0.0f, 0.0f };

        switch (turn) {
        default:
            return Qt_Conj(q);
        case X:
            q = Qt_Mul(q, qtoz = qxtoz);
            ka[3] = ka[X];
            ka[X] = ka[Z];
            ka[Z] = ka[3];
            break;
        case Y:
            q = Qt_Mul(q, qtoz = qytoz);
            ka[3] = ka[Y];
            ka[Y] = ka[Z];
            ka[Z] = ka[3];
            break;
        case Z:
            qtoz = q0001;
            break;
        }

        q = Qt_Conj(q);
        mag[0] = (double) q.z * q.z + (double) q.w * q.w - 0.5;
        mag[1] = (double) q.x * q.z - (double) q.y * q.w;
        mag[2] = (double) q.y * q.z + (double) q.x * q.w;
        for (i = 0; i < 3; i++) {
            if (neg[i] = (mag[i] < 0.0)) {
                mag[i] = -mag[i];
            }
        }
        if (mag[0] > mag[1]) {
            if (mag[0] > mag[2]) {
                win = 0;
            } else {
                win = 2;
            }
        } else {
            if (mag[1] > mag[2]) {
                win = 1;
            } else {
                win = 2;
            }
        }

        switch (win) {
        case 0:
            if (neg[0]) {
                p = q1000;
            } else {
                p = q0001;
            }
            break;
        case 1:
            if (neg[1]) {
                p = qppmm;
            } else {
                p = qpppp;
            }
            ka[3] = ka[2];
            ka[2] = ka[1];
            ka[1] = ka[0];
            ka[0] = ka[3];
            break;
        case 2:
            if (neg[2]) {
                p = qmpmm;
            } else {
                p = qpppm;
            }
            ka[3] = ka[0];
            ka[0] = ka[1];
            ka[1] = ka[2];
            ka[2] = ka[3];
            break;
        }
        qp = Qt_Mul(q, p);
        t = sqrt(mag[win] + 0.5);
        p = Qt_Mul(p, Qt_(0.0, 0.0, -qp.z / t, qp.w / t));
        p = Qt_Mul(qtoz, Qt_Conj(p));
    } else {
        f32 qa[4], pa[4];
        unsigned lo, hi, neg[4], par = 0;
        double all, big, two;    // named as in Graphics Gems IV

        qa[0] = q.x;
        qa[1] = q.y;
        qa[2] = q.z;
        qa[3] = q.w;
        for (i = 0; i < 4; i++) {
            pa[i] = 0.0;
            if (neg[i] = (qa[i] < 0.0)) {
                qa[i] = -qa[i];
            }
            par ^= neg[i];
        }

        // hi and lo are the places of the two largest
        if (qa[0] > qa[1]) {
            lo = 0;
        } else {
            lo = 1;
        }
        if (qa[2] > qa[3]) {
            hi = 2;
        } else {
            hi = 3;
        }
        if (qa[lo] > qa[hi]) {
            if (qa[lo ^ 1] > qa[hi]) {
                hi = lo;
                lo ^= 1;
            } else {
                hi ^= lo;
                lo ^= hi;
                hi ^= lo;
            }
        } else {
            if (qa[hi ^ 1] > qa[lo]) {
                lo = hi ^ 1;
            }
        }

        all = (qa[0] + qa[1] + qa[2] + qa[3]) * 0.5;
        two = (qa[hi] + qa[lo]) * SQRTHALF;
        big = qa[hi];
        if (all > two) {
            if (all > big) {
                {
                    int i;

                    for (i = 0; i < 4; i++) {
                        pa[i] = neg[i] ? -0.5 : 0.5;
                    }
                }
                if (par) {
                    ka[3] = ka[0];
                    ka[0] = ka[1];
                    ka[1] = ka[2];
                    ka[2] = ka[3];
                } else {
                    ka[3] = ka[2];
                    ka[2] = ka[1];
                    ka[1] = ka[0];
                    ka[0] = ka[3];
                }
            } else {
                pa[hi] = neg[hi] ? -1.0 : 1.0;
            }
        } else {
            if (two > big) {
                pa[hi] = neg[hi] ? -SQRTHALF : SQRTHALF;
                pa[lo] = neg[lo] ? -SQRTHALF : SQRTHALF;
                if (lo > hi) {
                    hi ^= lo;
                    lo ^= hi;
                    hi ^= lo;
                }
                if (hi == W) {
                    hi = "\001\002\000"[lo];                // the axis after lo
                    lo = 3 - hi - lo;
                }
                ka[3] = ka[hi];
                ka[hi] = ka[lo];
                ka[lo] = ka[3];
            } else {
                pa[hi] = neg[hi] ? -1.0 : 1.0;
            }
        }
        p.x = -pa[0];
        p.y = -pa[1];
        p.z = -pa[2];
        p.w = pa[3];
    }
    k->x = ka[X];
    k->y = ka[Y];
    k->z = ka[Z];
    return p;
}

/*
================
decomp_affine

Takes an affine matrix apart, as the comment in front of mat_mult says
================
*/
void decomp_affine(HMatrix A, AffineParts *parts)
{
    HMatrix Q, S, U;
    Quat p;
    f32 det;    // named as in Graphics Gems IV

    parts->t = Qt_(A[X][W], A[Y][W], A[Z][W], 0);
    det = polar_decomp(A, Q, S);
    if (det < 0.0) {
        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Q[i][j] = -Q[i][j];
                }
            }
        }
        parts->f = -1;
    } else {
        parts->f = 1;
    }
    parts->q = Qt_FromMatrix(Q);
    parts->k = spect_decomp(S, U);
    parts->u = Qt_FromMatrix(U);
    p = snuggle(parts->u, &parts->k);
    parts->u = Qt_Mul(parts->u, p);
}

/*
================
invert_affine

The parts of the inverse matrix. Nothing calls it
================
*/
void invert_affine(AffineParts *parts, AffineParts *inverse)
{
    Quat t, p;

    inverse->f = parts->f;
    inverse->q = Qt_Conj(parts->q);
    inverse->u = Qt_Mul(parts->q, parts->u);
    inverse->k.x = (parts->k.x == 0.0) ? 0.0 : 1.0 / parts->k.x;
    inverse->k.y = (parts->k.y == 0.0) ? 0.0 : 1.0 / parts->k.y;
    inverse->k.z = (parts->k.z == 0.0) ? 0.0 : 1.0 / parts->k.z;
    inverse->k.w = parts->k.w;
    t = Qt_(-parts->t.x, -parts->t.y, -parts->t.z, 0);
    t = Qt_Mul(Qt_Conj(inverse->u), Qt_Mul(t, inverse->u));
    t = Qt_(inverse->k.x * t.x, inverse->k.y * t.y, inverse->k.z * t.z, 0);
    p = Qt_Mul(inverse->q, inverse->u);
    t = Qt_Mul(p, Qt_Mul(t, Qt_Conj(p)));
    inverse->t = (inverse->f > 0.0) ? t : Qt_(-t.x, -t.y, -t.z, 0);
}
