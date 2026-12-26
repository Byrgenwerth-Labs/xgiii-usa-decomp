// vfx.h -- short functions of the effects

#ifndef VFX_H
#define VFX_H

/*
================
VfxSin

The sine of an angle, from the table of the effects. 4096 is a full turn
================
*/
static inline f32 VfxSin(s32 ang) // our name
{
    return gVfxVar.sineTable[ang & 4095];
}

/*
================
VfxCos
================
*/
static inline f32 VfxCos(s32 ang) // our name
{
    return gVfxVar.sineTable[(ang + 1024) & 4095];
}

#endif
