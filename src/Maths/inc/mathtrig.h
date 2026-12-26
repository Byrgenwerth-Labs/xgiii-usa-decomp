// mathtrig.h -- sine, cosine and tangent for angles of 65536 units a turn

#ifndef MATHTRIG_H
#define MATHTRIG_H

/*
================
Math_Sin

The sine
================
*/
static inline float Math_Sin(tAngle ang)
{
    return sinf((ang & 0xFFFF) * 9.58738e-05f);
}

/*
================
Math_Cos

The cosine
================
*/
static inline float Math_Cos(tAngle ang)
{
    return cosf((ang & 0xFFFF) * 9.58738e-05f);
}

/*
================
Math_Tan

The tangent
================
*/
static inline float Math_Tan(tAngle ang) // our name
{
    return Math_Sin(ang) / Math_Cos(ang);
}

/*
================
Math_ArcSin

The angle of a sine
================
*/
static inline tAngle Math_ArcSin(float i) // our name
{
    return asinf(i) / DEG2RAD(360.0f) * 65536.0f;
}

/*
================
Math_ArcCos

The angle of a cosine
================
*/
static inline tAngle Math_ArcCos(float i) // our name
{
    return acosf(i) / DEG2RAD(360.0f) * 65536.0f;
}

/*
================
Math_ArcTan

The angle of a tangent
================
*/
static inline tAngle Math_ArcTan(float i)
{
    return atanf(i) / DEG2RAD(360.0f) * 65536.0f;
}

#endif
