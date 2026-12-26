// maths.h -- float functions

#ifndef MATHS_H
#define MATHS_H

/*
================
Math_Fabs

The value without its sign
================
*/
static inline f32 Math_Fabs(f32 param)
{
    return fabsf(param);
}

/*
================
Math_Sqrt

The square root
================
*/
static inline f32 Math_Sqrt(f32 f)
{
    return sqrtf(f);
}

/*
================
Math_Inv

1 divided by the number
================
*/
static inline f32 Math_Inv(f32 f)
{
    return 1.0f / f;
}

#endif
