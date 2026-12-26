// xlibvu0.inl -- vectors and matrices, with vector unit 0

#ifndef XLIBVU0_INL
#define XLIBVU0_INL

/*
================
XVu0MulMatrix

m0 = m1 * m2
================
*/
static inline void XVu0MulMatrix(float (*m0)[4], float (*m1)[4], float (*m2)[4])
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        "lqc2         vf8, 0x10(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x10(%0)\n"
        "lqc2         vf8, 0x20(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x20(%0)\n"
        "lqc2         vf8, 0x30(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1), "r"(m2));
}

/*
================
XVu0Normalize

Makes a vector one long; v0 = v1 / |v1|, and w is 0
================
*/
static inline void XVu0Normalize(float *v0, float *v1)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "vmul.xyz     vf5, vf4, vf4\n"
        "vaddy.x      vf5, vf5, vf5y\n"
        "vaddz.x      vf5, vf5, vf5z\n"
        "vsqrt        Q, vf5x\n"
        "vwaitq\n"
        "vaddq.x      vf5, vf0, Q\n"
        "vdiv         Q, vf0w, vf5x\n"
        "vsub.xyzw    vf6, vf0, vf0\n"
        "vwaitq\n"
        "vmulq.xyz    vf6, vf4, Q\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1));
}

/*
================
XVu0TransposeMatrix

Swaps the rows and the columns of a matrix
================
*/
static inline void XVu0TransposeMatrix(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lq           $8, 0x00(%1)\n"
        "lq           $9, 0x10(%1)\n"
        "lq           $10, 0x20(%1)\n"
        "lq           $11, 0x30(%1)\n"
        "pextlw       $12, $9, $8\n"
        "pextuw       $13, $9, $8\n"
        "pextlw       $14, $11, $10\n"
        "pextuw       $15, $11, $10\n"
        "pcpyld       $8, $14, $12\n"
        "pcpyud       $9, $12, $14\n"
        "pcpyld       $10, $15, $13\n"
        "pcpyud       $11, $13, $15\n"
        "sq           $8, 0x00(%0)\n"
        "sq           $9, 0x10(%0)\n"
        "sq           $10, 0x20(%0)\n"
        "sq           $11, 0x30(%0)\n"
        : : "r"(m0), "r"(m1) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15");
}

/*
================
XVu0ScaleVector

v0 = v1 * t
================
*/
static inline void XVu0ScaleVector(float *v0, float *v1, float t)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "mfc1         $8, %2\n"
        "qmtc2        $8, vf5\n"
        "vmulx.xyzw   vf6, vf4, vf5x\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1), "f"(t) : "$8");
}

/*
================
XVu0CopyVector

Copies a vector
================
*/
static inline void XVu0CopyVector(float *v0, float *v1)
{
    __asm__ __volatile__(
        "lq           $6, 0x00(%1)\n"
        "sq           $6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1) : "$6");
}

/*
================
XVu0CopyMatrix

Copies a matrix
================
*/
static inline void XVu0CopyMatrix(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lq           $6, 0x00(%1)\n"
        "lq           $7, 0x10(%1)\n"
        "lq           $8, 0x20(%1)\n"
        "lq           $9, 0x30(%1)\n"
        "sq           $6, 0x00(%0)\n"
        "sq           $7, 0x10(%0)\n"
        "sq           $8, 0x20(%0)\n"
        "sq           $9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1) : "$6", "$7", "$8", "$9");
}

/*
================
XVu0UnitMatrix

Sets a matrix to the identity
================
*/
static inline void XVu0UnitMatrix(float (*m0)[4])
{
    __asm__ __volatile__(
        "vsub.xyzw    vf4, vf0, vf0\n"
        "vadd.w       vf4, vf4, vf0\n"
        "vmr32.xyzw   vf5, vf4\n"
        "vmr32.xyzw   vf6, vf5\n"
        "vmr32.xyzw   vf7, vf6\n"
        "sqc2         vf4, 0x30(%0)\n"
        "sqc2         vf5, 0x20(%0)\n"
        "sqc2         vf6, 0x10(%0)\n"
        "sqc2         vf7, 0x00(%0)\n"
        : : "r"(m0));
}

/*
================
XVu0NormalLightMatrix

Makes the matrix that turns a normal into how much of each of three lights falls on it
================
*/
static inline void XVu0NormalLightMatrix(float (*m)[4], float *l0, float *l1, float *l2)
{
    sceVu0FVECTOR t;

    XVu0ScaleVector(t, l0, -1.0f);
    XVu0Normalize(m[0], t);
    XVu0ScaleVector(t, l1, -1.0f);
    XVu0Normalize(m[1], t);
    XVu0ScaleVector(t, l2, -1.0f);
    XVu0Normalize(m[2], t);
    m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;
    XVu0TransposeMatrix(m, m);
}

/*
================
XVu0LightColorMatrix

Puts the colours of three lights and the ambient light into a matrix
================
*/
static inline void XVu0LightColorMatrix(float (*m)[4], float *c0, float *c1, float *c2, float *a)
{
    XVu0CopyVector(m[0], c0);
    XVu0CopyVector(m[1], c1);
    XVu0CopyVector(m[2], c2);
    XVu0CopyVector(m[3], a);
}

#endif
