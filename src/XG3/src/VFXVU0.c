// VFXVU0.c -- the parts of the effects that the vector unit VU0 works out

#include "common.h"

/*
================
VfxVu0ParticleMove

Moves a particle by one step: along its velocity, and towards the effect (temPos is where the effect is) as strongly as partPosPull says. The velocity
is damped and changed by the effect's partVelDelta, the size grows. tempRadius becomes the distance to the effect
================
*/
void VfxVu0ParticleMove(sVfx_Particle *pPart, sVfx_Object *pVfx, sVec3 *temPos)
{
    __asm__ __volatile__(
        "lqc2         vf1, 0x10(%0)\n"
        "lqc2         vf2, 0x00(%2)\n"
        "lqc2         vf3, 0x40(%1)\n"
        "lqc2         vf4, 0xc0(%1)\n"
        "lqc2         vf5, 0x20(%0)\n"
        "lqc2         vf6, 0x00(%0)\n"
        "lqc2         vf7, 0xd0(%1)\n"
        "vsub.xyz     vf15, vf1, vf2\n"
        "vmr32.xyzw   vf16, vf15\n"
        "vaddz.x      vf17, vf0, vf15z\n"
        "vmula.x      ACC, vf15, vf15\n"
        "vmadday.x    ACC, vf16, vf15y\n"
        "vmaddz.x     vf15, vf17, vf15z\n"
        "vsqrt        Q, vf15x\n"
        "vmulaw.xyz   ACC, vf1, vf3w\n"
        "vmsubaw.xyz  ACC, vf2, vf3w\n"
        "vmaddaw.xyz  ACC, vf5, vf0w\n"
        "vmaddw.xyz   vf1, vf2, vf0w\n"
        "vwaitq\n"
        "vmulq.w      vf1, vf0, Q\n"
        "vmulaw.xyz   ACC, vf5, vf4w\n"
        "vmaddw.xyz   vf5, vf4, vf0w\n"
        "vaddx.zw     vf6, vf6, vf7x\n"
        "sqc2         vf1, 0x10(%0)\n"
        "sqc2         vf5, 0x20(%0)\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(pPart), "r"(pVfx), "r"(temPos));
}

/*
================
VfxVu0dist

The distance between two points. Both have to be aligned to 16 bytes
================
*/
float VfxVu0dist(sVec3 *dst, sVec3 *src)
{
    float dist; // our name

    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         vf14, 0x00(%1)\n"
        "lqc2         vf15, 0x00(%2)\n"
        "vsub.xyz     vf15, vf15, vf14\n"
        "vmr32.xyzw   vf16, vf15\n"
        "vaddz.x      vf17, vf0, vf15z\n"
        "vmula.x      ACC, vf15, vf15\n"
        "vmadday.x    ACC, vf16, vf15y\n"
        "vmaddz.x     vf15, vf17, vf15z\n"
        "vsqrt        Q, vf15x\n"
        "vwaitq\n"
        "cfc2         %0, $vi22\n"
        ".set reorder\n"
        : "=r"(dist) : "r"(dst), "r"(src));

    return dist;
}

/*
================
VfxVu0FullAppMatAdd4

Turns the four points of pPos by a matrix and moves them by pPosAdd
================
*/
void VfxVu0FullAppMatAdd4(sVec4 *pPos, sMat44 *m0, sVec4 *pPosAdd)
{
    __asm__ __volatile__(
        "lqc2         vf1, 0x00(%1)\n"
        "lqc2         vf2, 0x10(%1)\n"
        "lqc2         vf3, 0x20(%1)\n"
        "lqc2         vf4, 0x30(%1)\n"
        "lqc2         vf5, 0x00(%0)\n"
        "lqc2         vf6, 0x10(%0)\n"
        "lqc2         vf7, 0x20(%0)\n"
        "lqc2         vf8, 0x30(%0)\n"
        "lqc2         vf9, 0x00(%2)\n"
        "vmulax.xyz   ACC, vf1, vf5x\n"
        "vmadday.xyz  ACC, vf2, vf5y\n"
        "vmaddz.xyz   vf5, vf3, vf5z\n"
        "vmulax.xyz   ACC, vf1, vf6x\n"
        "vmadday.xyz  ACC, vf2, vf6y\n"
        "vmaddz.xyz   vf6, vf3, vf6z\n"
        "vmulax.xyz   ACC, vf1, vf7x\n"
        "vmadday.xyz  ACC, vf2, vf7y\n"
        "vmaddz.xyz   vf7, vf3, vf7z\n"
        "vmulax.xyz   ACC, vf1, vf8x\n"
        "vmadday.xyz  ACC, vf2, vf8y\n"
        "vmaddz.xyz   vf8, vf3, vf8z\n"
        "vadd.xyz     vf5, vf5, vf9\n"
        "vadd.xyz     vf6, vf6, vf9\n"
        "vadd.xyz     vf7, vf7, vf9\n"
        "vadd.xyz     vf8, vf8, vf9\n"
        "sqc2         vf5, 0x00(%0)\n"
        "sqc2         vf6, 0x10(%0)\n"
        "sqc2         vf7, 0x20(%0)\n"
        "sqc2         vf8, 0x30(%0)\n"
        : : "r"(pPos), "r"(m0), "r"(pPosAdd));
}

/*
================
VfxVu0RenderBill

Writes the four corners of a sprite that faces the camera
================
*/
void VfxVu0RenderBill(sVfx_CommonSprite *pSpr, sVec4 *pVecs, sMat44 *pCamMat)
{
    __asm__ __volatile__(
        "lqc2         vf9, 0x00(%0)\n"
        "lqc2         vf10, 0x00(%2)\n"
        "lqc2         vf11, 0x10(%2)\n"
        "lqc2         vf12, 0x20(%2)\n"
        "lqc2         vf14, 0x10(%0)\n"
        "lqc2         vf15, 0x20(%0)\n"
        "lqc2         vf16, 0x30(%0)\n"
        "vadd.xy      vf1, vf0, vf15\n"
        "vadd.xy      vf2, vf0, vf16\n"
        "vmr32.xyzw   vf3, vf0\n"
        "vsub.xyz     vf5, vf5, vf5\n"
        "vsub.xyz     vf6, vf6, vf6\n"
        "vsub.xyz     vf7, vf7, vf7\n"
        "vsub.xyz     vf8, vf8, vf8\n"
        "vsub.z       vf1, vf1, vf1\n"
        "vsub.z       vf2, vf2, vf2\n"
        "vsubx.x      vf5, vf0, vf14x\n"
        "vaddx.x      vf6, vf0, vf14x\n"
        "vsubx.x      vf7, vf0, vf14x\n"
        "vaddx.x      vf8, vf0, vf14x\n"
        "vaddy.y      vf5, vf0, vf14y\n"
        "vaddy.y      vf6, vf0, vf14y\n"
        "vsuby.y      vf7, vf0, vf14y\n"
        "vsuby.y      vf8, vf0, vf14y\n"
        "vmulax.xyz   ACC, vf10, vf1x\n"
        "vmadday.xyz  ACC, vf11, vf1y\n"
        "vmaddz.xyz   vf28, vf12, vf1z\n"
        "vmulax.xyz   ACC, vf10, vf2x\n"
        "vmadday.xyz  ACC, vf11, vf2y\n"
        "vmaddz.xyz   vf29, vf12, vf2z\n"
        "vmulax.xyz   ACC, vf10, vf3x\n"
        "vmadday.xyz  ACC, vf11, vf3y\n"
        "vmaddz.xyz   vf30, vf12, vf3z\n"
        "vmulax.xyz   ACC, vf28, vf5x\n"
        "vmadday.xyz  ACC, vf29, vf5y\n"
        "vmaddz.xyz   vf5, vf30, vf5z\n"
        "vmulax.xyz   ACC, vf28, vf6x\n"
        "vmadday.xyz  ACC, vf29, vf6y\n"
        "vmaddz.xyz   vf6, vf30, vf6z\n"
        "vmulax.xyz   ACC, vf28, vf7x\n"
        "vmadday.xyz  ACC, vf29, vf7y\n"
        "vmaddz.xyz   vf7, vf30, vf7z\n"
        "vmulax.xyz   ACC, vf28, vf8x\n"
        "vmadday.xyz  ACC, vf29, vf8y\n"
        "vmaddz.xyz   vf8, vf30, vf8z\n"
        "vadd.xyz     vf5, vf5, vf9\n"
        "vadd.xyz     vf6, vf6, vf9\n"
        "vadd.xyz     vf7, vf7, vf9\n"
        "vadd.xyz     vf8, vf8, vf9\n"
        "sqc2         vf5, 0x00(%1)\n"
        "sqc2         vf6, 0x10(%1)\n"
        "sqc2         vf7, 0x20(%1)\n"
        "sqc2         vf8, 0x30(%1)\n"
        : : "r"(pSpr), "r"(pVecs), "r"(pCamMat));
}

/*
================
VfxVu0MatFaceVector

Builds a rotation whose z axis has the direction of pVec and whose x axis is level. Returns 1 / the length of pVec. The fourth row stays as it is
================
*/
float VfxVu0MatFaceVector(sMat44 *pMat, sVec4 *pVec)
{
    float invLen; // our name

    __asm__ __volatile__(
        "lqc2         vf1, 0x00(%2)\n"
        "vmr32.xyzw   vf30, vf1\n"
        "vaddz.x      vf31, vf0, vf1z\n"
        "vmula.x      ACC, vf1, vf1\n"
        "vmadday.x    ACC, vf30, vf1y\n"
        "vmaddz.x     vf31, vf31, vf1z\n"
        "vrsqrt       Q, vf0w, vf31x\n"
        "vmr32.xyzw   vf2, vf1\n"
        "vmr32.xyzw   vf2, vf2\n"
        "vsuby.y      vf2, vf0, vf0y\n"
        "vsubz.z      vf2, vf0, vf2z\n"
        "vwaitq\n"
        "cfc2         %0, $vi22\n"
        "vmulq.xyz    vf1, vf1, Q\n"
        "vmr32.xyzw   vf30, vf2\n"
        "vaddz.x      vf31, vf0, vf2z\n"
        "vmula.x      ACC, vf2, vf2\n"
        "vmadday.x    ACC, vf30, vf2y\n"
        "vmaddz.x     vf31, vf31, vf2z\n"
        "vrsqrt       Q, vf0w, vf31x\n"
        "vwaitq\n"
        "vmulq.xyz    vf2, vf2, Q\n"
        "vopmula.xyz  ACC, vf1, vf2\n"
        "vopmsub.xyz  vf3, vf2, vf1\n"
        "sqc2         vf1, 0x20(%1)\n"
        "sqc2         vf2, 0x00(%1)\n"
        "sqc2         vf3, 0x10(%1)\n"
        : "=r"(invLen) : "r"(pMat), "r"(pVec));

    return invLen;
}

/*
================
VfxVu0DistortBill

The same for a sprite that distorts the picture behind it. distPos gets its size and its place on the screen, the place moved a little at random
================
*/
void VfxVu0DistortBill(sVfx_Distort *pDist, sVec4 *pVecs, sVec4 *pCamPos, sVec4 *distPos)
{
    __asm__ __volatile__(
        "lqc2         vf9, 0x00(%0)\n"
        "lqc2         vf10, 0x10(%2)\n"
        "lqc2         vf11, 0x20(%2)\n"
        "lqc2         vf12, 0x30(%2)\n"
        "lqc2         vf1, 0x50(%2)\n"
        "lqc2         vf2, 0x60(%2)\n"
        "lqc2         vf3, 0x70(%2)\n"
        "lqc2         vf4, 0x00(%2)\n"
        "vsub.xyz     vf4, vf9, vf4\n"
        "lqc2         vf14, 0x10(%0)\n"
        "vsub.xyz     vf5, vf5, vf5\n"
        "vsub.xyz     vf6, vf6, vf6\n"
        "vsub.xyz     vf7, vf7, vf7\n"
        "vsub.xyz     vf8, vf8, vf8\n"
        "vsubx.x      vf5, vf0, vf14x\n"
        "vaddx.x      vf6, vf0, vf14x\n"
        "vsubx.x      vf7, vf0, vf14x\n"
        "vaddx.x      vf8, vf0, vf14x\n"
        "vaddy.y      vf5, vf0, vf14y\n"
        "vaddy.y      vf6, vf0, vf14y\n"
        "vsuby.y      vf7, vf0, vf14y\n"
        "vsuby.y      vf8, vf0, vf14y\n"
        "vmulax.xyz   ACC, vf10, vf5x\n"
        "vmadday.xyz  ACC, vf11, vf5y\n"
        "vmaddz.xyz   vf5, vf12, vf5z\n"
        "vmulax.xyz   ACC, vf10, vf6x\n"
        "vmadday.xyz  ACC, vf11, vf6y\n"
        "vmaddz.xyz   vf6, vf12, vf6z\n"
        "vmulax.xyz   ACC, vf10, vf7x\n"
        "vmadday.xyz  ACC, vf11, vf7y\n"
        "vmaddz.xyz   vf7, vf12, vf7z\n"
        "vmulax.xyz   ACC, vf10, vf8x\n"
        "vmadday.xyz  ACC, vf11, vf8y\n"
        "vmaddz.xyz   vf8, vf12, vf8z\n"
        "vadd.xyz     vf5, vf5, vf9\n"
        "vadd.xyz     vf6, vf6, vf9\n"
        "vadd.xyz     vf7, vf7, vf9\n"
        "vadd.xyz     vf8, vf8, vf9\n"
        "vmulax.xyz   ACC, vf1, vf4x\n"
        "vmadday.xyz  ACC, vf2, vf4y\n"
        "vmaddz.xyz   vf4, vf3, vf4z\n"
        "sqc2         vf5, 0x00(%1)\n"
        "sqc2         vf6, 0x10(%1)\n"
        "sqc2         vf7, 0x20(%1)\n"
        "sqc2         vf8, 0x30(%1)\n"
        "vrnext.z     vf30, R\n"
        "vrnext.w     vf30, R\n"
        "vdiv         Q, vf0w, vf4z\n"
        "lqc2         vf10, 0xa0(%2)\n"
        "lqc2         vf11, 0x90(%2)\n"
        "vmul.xyz     vf1, vf14, vf10\n"
        "vwaitq\n"
        "vmulq.xy     vf1, vf1, Q\n"
        "vmul.xyz     vf2, vf4, vf10\n"
        "lqc2         vf29, 0xb0(%2)\n"
        "vmulq.xy     vf2, vf2, Q\n"
        "vmul.zw      vf30, vf30, vf29\n"
        "vsub.xy      vf2, vf2, vf1\n"
        "vmr32.xyzw   vf29, vf29\n"
        "vmr32.xyzw   vf2, vf2\n"
        "vmr32.xyzw   vf29, vf29\n"
        "vmr32.xyzw   vf2, vf2\n"
        "vsub.zw      vf30, vf30, vf29\n"
        "vadd.zw      vf1, vf0, vf2\n"
        "vadd.zw      vf1, vf1, vf10\n"
        "vmul.xyzw    vf1, vf1, vf11\n"
        "vadd.zw      vf1, vf1, vf30\n"
        "vsub.w       vf1, vf0, vf1\n"
        "sqc2         vf1, 0x00(%3)\n"
        : : "r"(pDist), "r"(pVecs), "r"(pCamPos), "r"(distPos));
}

/*
================
VfxVu0ScreenBill

The same as VfxVu0DistortBill without the random movement: distPos gets the size of the sprite and its place on the screen
================
*/
void VfxVu0ScreenBill(sVfx_Distort *pDist, sVec4 *pVecs, sVec4 *pCamPos, sVec4 *distPos)
{
    __asm__ __volatile__(
        "lqc2         vf9, 0x00(%0)\n"
        "lqc2         vf10, 0x10(%2)\n"
        "lqc2         vf11, 0x20(%2)\n"
        "lqc2         vf12, 0x30(%2)\n"
        "lqc2         vf1, 0x50(%2)\n"
        "lqc2         vf2, 0x60(%2)\n"
        "lqc2         vf3, 0x70(%2)\n"
        "lqc2         vf4, 0x00(%2)\n"
        "vsub.xyz     vf4, vf9, vf4\n"
        "lqc2         vf14, 0x10(%0)\n"
        "vsub.xyz     vf5, vf5, vf5\n"
        "vsub.xyz     vf6, vf6, vf6\n"
        "vsub.xyz     vf7, vf7, vf7\n"
        "vsub.xyz     vf8, vf8, vf8\n"
        "vsubx.x      vf5, vf0, vf14x\n"
        "vaddx.x      vf6, vf0, vf14x\n"
        "vsubx.x      vf7, vf0, vf14x\n"
        "vaddx.x      vf8, vf0, vf14x\n"
        "vaddy.y      vf5, vf0, vf14y\n"
        "vaddy.y      vf6, vf0, vf14y\n"
        "vsuby.y      vf7, vf0, vf14y\n"
        "vsuby.y      vf8, vf0, vf14y\n"
        "vmulax.xyz   ACC, vf10, vf5x\n"
        "vmadday.xyz  ACC, vf11, vf5y\n"
        "vmaddz.xyz   vf5, vf12, vf5z\n"
        "vmulax.xyz   ACC, vf10, vf6x\n"
        "vmadday.xyz  ACC, vf11, vf6y\n"
        "vmaddz.xyz   vf6, vf12, vf6z\n"
        "vmulax.xyz   ACC, vf10, vf7x\n"
        "vmadday.xyz  ACC, vf11, vf7y\n"
        "vmaddz.xyz   vf7, vf12, vf7z\n"
        "vmulax.xyz   ACC, vf10, vf8x\n"
        "vmadday.xyz  ACC, vf11, vf8y\n"
        "vmaddz.xyz   vf8, vf12, vf8z\n"
        "vadd.xyz     vf5, vf5, vf9\n"
        "vadd.xyz     vf6, vf6, vf9\n"
        "vadd.xyz     vf7, vf7, vf9\n"
        "vadd.xyz     vf8, vf8, vf9\n"
        "vmulax.xyz   ACC, vf1, vf4x\n"
        "vmadday.xyz  ACC, vf2, vf4y\n"
        "vmaddz.xyz   vf4, vf3, vf4z\n"
        "sqc2         vf5, 0x00(%1)\n"
        "sqc2         vf6, 0x10(%1)\n"
        "sqc2         vf7, 0x20(%1)\n"
        "sqc2         vf8, 0x30(%1)\n"
        "vrnext.z     vf30, R\n"
        "vrnext.w     vf30, R\n"
        "vdiv         Q, vf0w, vf4z\n"
        "lqc2         vf10, 0xa0(%2)\n"
        "lqc2         vf11, 0x90(%2)\n"
        "vmul.xyz     vf1, vf14, vf10\n"
        "vwaitq\n"
        "vmulq.xy     vf1, vf1, Q\n"
        "vmul.xyz     vf2, vf4, vf10\n"
        "lqc2         vf29, 0xb0(%2)\n"
        "vmulq.xy     vf2, vf2, Q\n"
        "vsub.xy      vf2, vf2, vf1\n"
        "vmr32.xyzw   vf2, vf2\n"
        "vmr32.xyzw   vf2, vf2\n"
        "vadd.zw      vf1, vf0, vf2\n"
        "vadd.zw      vf1, vf1, vf10\n"
        "vmul.xyzw    vf1, vf1, vf11\n"
        "vsub.w       vf1, vf0, vf1\n"
        "sqc2         vf1, 0x00(%3)\n"
        : : "r"(pDist), "r"(pVecs), "r"(pCamPos), "r"(distPos));
}

/*
================
VfxVu0_random_init

Starts the random generator of vector unit 0 and drops its first three numbers
================
*/
void VfxVu0_random_init(float seed)
{
    __asm__ __volatile__(
        "lqc2         vf1, %0\n"
        "vrinit       R, vf1x\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        : : "m"(seed));
}

/*
================
VfxVu0_random

The next random number of vector unit 0, from 1 up to 2
================
*/
float VfxVu0_random(void)
{
    float num; // our name

    __asm__ __volatile__(
        "vrnext.x     vf2, R\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        "vrnext.x     vf1, R\n"
        "vrxor        R, vf2x\n"
        "vrnext.x     vf1, R\n"
        "qmfc2        %0, vf1\n"
        : "=r"(num) );

    return num;
}

/*
================
VfxVu0StripCalc

Writes the first two corners of a piece of a strip that faces the camera, from v, the point before, to the strip's next point. The other two aren't
stored
================
*/
void VfxVu0StripCalc(sVfx_FacingPoints *pStrip, sVec4 *pVecs, sVec4 *pCamPos, sVec4 *v)
{
    __asm__ __volatile__(
        "lqc2         vf10, 0x00(%3)\n"
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf14, 0x00(%2)\n"
        "lqc2         vf20, 0x00(%1)\n"
        "lqc2         vf21, 0x10(%1)\n"
        "lqc2         vf22, 0x20(%1)\n"
        "lqc2         vf23, 0x30(%1)\n"
        "vsub.xyz     vf1, vf10, vf11\n"
        "vsub.xyz     vf2, vf14, vf11\n"
        "vopmula.xyz  ACC, vf1, vf2\n"
        "vopmsub.xyz  vf3, vf2, vf1\n"
        "vmr32.xyzw   vf30, vf3\n"
        "vaddz.x      vf31, vf0, vf3z\n"
        "vmula.x      ACC, vf3, vf3\n"
        "vmadday.x    ACC, vf30, vf3y\n"
        "vmaddz.x     vf31, vf31, vf3z\n"
        "vrsqrt       Q, vf0w, vf31x\n"
        "vwaitq\n"
        "vmulq.xyz    vf3, vf3, Q\n"
        "vmulw.xyz    vf2, vf3, vf11w\n"
        "vsub.xyz     vf22, vf11, vf2\n"
        "vadd.xyz     vf23, vf11, vf2\n"
        "vadd.xyz     vf21, vf10, vf2\n"
        "vsub.xyz     vf20, vf10, vf2\n"
        "sqc2         vf20, 0x00(%1)\n"
        "sqc2         vf21, 0x10(%1)\n"
        : : "r"(pStrip), "r"(pVecs), "r"(pCamPos), "r"(v));
}

/*
================
VfxVu0StripCalc2

The same as VfxVu0StripCalc, but all four corners are written
================
*/
void VfxVu0StripCalc2(sVfx_FacingPoints *pStrip, sVec4 *pVecs, sVec4 *pCamPos, sVec4 *v)
{
    __asm__ __volatile__(
        "lqc2         vf10, 0x00(%3)\n"
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf14, 0x00(%2)\n"
        "lqc2         vf20, 0x00(%1)\n"
        "lqc2         vf21, 0x10(%1)\n"
        "lqc2         vf22, 0x20(%1)\n"
        "lqc2         vf23, 0x30(%1)\n"
        "vsub.xyz     vf1, vf10, vf11\n"
        "vsub.xyz     vf2, vf14, vf11\n"
        "vopmula.xyz  ACC, vf1, vf2\n"
        "vopmsub.xyz  vf3, vf2, vf1\n"
        "vmr32.xyzw   vf30, vf3\n"
        "vaddz.x      vf31, vf0, vf3z\n"
        "vmula.x      ACC, vf3, vf3\n"
        "vmadday.x    ACC, vf30, vf3y\n"
        "vmaddz.x     vf31, vf31, vf3z\n"
        "vrsqrt       Q, vf0w, vf31x\n"
        "vwaitq\n"
        "vmulq.xyz    vf3, vf3, Q\n"
        "vmulw.xyz    vf2, vf3, vf11w\n"
        "vsub.xyz     vf22, vf11, vf2\n"
        "vadd.xyz     vf23, vf11, vf2\n"
        "vadd.xyz     vf21, vf10, vf2\n"
        "vsub.xyz     vf20, vf10, vf2\n"
        "sqc2         vf20, 0x00(%1)\n"
        "sqc2         vf21, 0x10(%1)\n"
        "sqc2         vf22, 0x20(%1)\n"
        "sqc2         vf23, 0x30(%1)\n"
        : : "r"(pStrip), "r"(pVecs), "r"(pCamPos), "r"(v));
}

/*
================
VfxVu0Blur

Writes the four corners of a streak from the particle's position along its velocity, turned to the camera
================
*/
void VfxVu0Blur(sVfx_BlurParticle *pBlur, sVec4 *pVecs, sVec4 *pCamPos)
{
    __asm__ __volatile__(
        "lqc2         vf1, 0x00(%0)\n"
        "lqc2         vf2, 0x10(%0)\n"
        "lqc2         vf3, 0x20(%0)\n"
        "lqc2         vf4, 0x00(%2)\n"
        "vmr32.xyzw   vf30, vf2\n"
        "vaddz.x      vf31, vf0, vf2z\n"
        "vmula.x      ACC, vf2, vf2\n"
        "vmadday.x    ACC, vf30, vf2y\n"
        "vmaddz.x     vf31, vf31, vf2z\n"
        "vsqrt        Q, vf31x\n"
        "vwaitq\n"
        "vaddq.x      vf30, vf0, Q\n"
        "vdiv         Q, vf0w, vf30x\n"
        "vwaitq\n"
        "vmulq.xyz    vf2, vf2, Q\n"
        "vaddx.x      vf31, vf30, vf3x\n"
        "vmulx.xyz    vf2, vf2, vf31x\n"
        "vadd.xyz     vf2, vf2, vf1\n"
        "vsub.xyz     vf11, vf1, vf2\n"
        "vsub.xyz     vf12, vf4, vf2\n"
        "vopmula.xyz  ACC, vf11, vf12\n"
        "vopmsub.xyz  vf11, vf12, vf11\n"
        "vmr32.xyzw   vf30, vf11\n"
        "vaddz.x      vf31, vf0, vf11z\n"
        "vmula.x      ACC, vf11, vf11\n"
        "vmadday.x    ACC, vf30, vf11y\n"
        "vmaddz.x     vf31, vf31, vf11z\n"
        "vrsqrt       Q, vf0w, vf31x\n"
        "vwaitq\n"
        "vmulq.xyz    vf11, vf11, Q\n"
        "vmulx.xyz    vf12, vf11, vf3x\n"
        "vsub.xyz     vf22, vf2, vf12\n"
        "vadd.xyz     vf23, vf2, vf12\n"
        "vadd.xyz     vf21, vf1, vf12\n"
        "vsub.xyz     vf20, vf1, vf12\n"
        "sqc2         vf20, 0x00(%1)\n"
        "sqc2         vf21, 0x10(%1)\n"
        "sqc2         vf22, 0x20(%1)\n"
        "sqc2         vf23, 0x30(%1)\n"
        : : "r"(pBlur), "r"(pVecs), "r"(pCamPos));
}
