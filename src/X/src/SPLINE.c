// SPLINE.c -- closed and open curves through knots, and points that travel along them

#include "common.h"
#include "maths/inc/vecmat.h"

/*
================
SplineInterpolate

The point of a spline at t: the whole part is the knot, the rest the way to the next one. The curve between two knots is a cubic
Bezier curve with the first knot's out point and the second one's in point. Beyond the last knot a closed spline (flag 1) starts again, an open one
stays at its end
================
*/
void SplineInterpolate(sSpline *pSpline, f32 t, sVec3 *pOutPos)
{
    sSplineKnot *pKnots = (sSplineKnot *) (pSpline + 1);
    sSplineKnot *pStKnot;
    sSplineKnot *pEnKnot;
    f32 a;
    f32 b;
    f32 c;
    f32 f0;
    f32 f1;
    f32 f2;
    f32 f3;
    f32 tRel;
    u32 section;
    u32 numKnots;

    numKnots = pSpline->numKnots;
    if (pSpline->flags & 1) {
        if (t >= numKnots) {
            t = 0.0f;
        }
    } else {
        if (t > numKnots - 1) {
            t = numKnots - 1;
        }
    }

    section = t;
    tRel = t - section;

    pStKnot = &pKnots[section];
    section++;
    if (section == numKnots) {
        section = 0;
    }
    pEnKnot = &pKnots[section];

    if (tRel == 0.0f) {
        Vec3_Copy(pOutPos, &pStKnot->pos);
        return;
    }

    if (tRel == 1.0f) {
        Vec3_Copy(pOutPos, &pEnKnot->pos);
        return;
    }

    f0 = pStKnot->pos.x;
    f1 = pStKnot->out.x;
    f2 = pEnKnot->in.x;
    f3 = pEnKnot->pos.x;
    a = 3.0f * f1 - f0 - 3.0f * f2 + f3;
    b = 3.0f * f0 - 6.0f * f1 + 3.0f * f2;
    c = -3.0f * f0 + 3.0f * f1;
    pOutPos->x = ((a * tRel + b) * tRel + c) * tRel + f0;

    f0 = pStKnot->pos.y;
    f1 = pStKnot->out.y;
    f2 = pEnKnot->in.y;
    f3 = pEnKnot->pos.y;
    a = 3.0f * f1 - f0 - 3.0f * f2 + f3;
    b = 3.0f * f0 - 6.0f * f1 + 3.0f * f2;
    c = -3.0f * f0 + 3.0f * f1;
    pOutPos->y = ((a * tRel + b) * tRel + c) * tRel + f0;

    f0 = pStKnot->pos.z;
    f1 = pStKnot->out.z;
    f2 = pEnKnot->in.z;
    f3 = pEnKnot->pos.z;
    a = 3.0f * f1 - f0 - 3.0f * f2 + f3;
    b = 3.0f * f0 - 6.0f * f1 + 3.0f * f2;
    c = -3.0f * f0 + 3.0f * f1;
    pOutPos->z = ((a * tRel + b) * tRel + c) * tRel + f0;
}

/*
================
SplineInterpolatePercent

The point of a spline at a part of its length, 0 to 1. The part is counted in knots, not in distance
================
*/
void SplineInterpolatePercent(sSpline *pSpline, f32 percent, sVec3 *pOutPos)
{
    f32 t; // our name

    if (percent < 0.0f) {
        percent = 0.0f;
    } else if (percent > 1.0f) {
        percent = 1.0f;
    }

    t = percent * pSpline->numKnots;
    SplineInterpolate(pSpline, t, pOutPos);
}

/*
================
SplineAnimSetup

Clears an animation along a spline, so that it is free
================
*/
void SplineAnimSetup(sSplineAnim *pSplineAnim)
{
    memset(pSplineAnim, 0, sizeof(sSplineAnim));
}

/*
================
SplineAnimPlay

Starts to travel along a spline, at percent (0 to 1) of its length
================
*/
void SplineAnimPlay(sSplineAnim *pSplineAnim, sSpline *pSpline, f32 percent, f32 speed, tTime time)
{
    pSplineAnim->flags = SKELANIM_FLAGS_PLAYING;
    pSplineAnim->pSpline = pSpline;
    pSplineAnim->percent = percent;
    pSplineAnim->speed = speed;
    pSplineAnim->startTime = time;
    pSplineAnim->pauseTime = 0;
}

/*
================
SplineAnimStop

Brings the position up to date a last time and frees the animation
================
*/
void SplineAnimStop(sSplineAnim *pSplineAnim, tTime time)
{
    SplineAnimUpdate(pSplineAnim, time);

    pSplineAnim->flags = SKELANIM_FLAGS_FREE;
    pSplineAnim->pSpline = NULL;
    pSplineAnim->percent = 0.0f;
    pSplineAnim->speed = 0.0f;
    pSplineAnim->startTime = 0;
    pSplineAnim->pauseTime = 0;
}

/*
================
SplineAnimPause

Brings the position up to date and stops there, until SplineAnimResume
================
*/
void SplineAnimPause(sSplineAnim *pSplineAnim, tTime time)
{
    SplineAnimUpdate(pSplineAnim, time);

    pSplineAnim->flags |= SKELANIM_FLAGS_PAUSED;
    pSplineAnim->flags &= ~SKELANIM_FLAGS_PLAYING;
    pSplineAnim->pauseTime = time;
}

/*
================
SplineAnimResume

Goes on after a pause. The start is moved by the length of the pause
================
*/
void SplineAnimResume(sSplineAnim *pSplineAnim, tTime time)
{
    pSplineAnim->startTime += time - pSplineAnim->pauseTime;
    pSplineAnim->flags |= SKELANIM_FLAGS_PLAYING;
    pSplineAnim->flags &= ~SKELANIM_FLAGS_PAUSED;
}

/*
================
SplineAnimUpdate

Works out the position at this time. The way starts again after the duration of the spline. Returns false when nothing plays
================
*/
bool SplineAnimUpdate(sSplineAnim *pSplineAnim, tTime time)
{
    sSpline *pSpline = pSplineAnim->pSpline;

    if (pSpline == NULL) {
        return false;
    }

    if (pSplineAnim->flags & SKELANIM_FLAGS_PLAYING) {
        tTime timeDelta;
        u32 numKnots;
        f32 t; // our name

        timeDelta = time - pSplineAnim->startTime;
        timeDelta = timeDelta + pSplineAnim->percent * pSpline->duration;
        timeDelta = timeDelta % pSpline->duration;

        if (pSpline->flags & 1) {
            numKnots = pSpline->numKnots;
        } else {
            numKnots = pSpline->numKnots - 1;
        }

        t = (f32) numKnots * timeDelta / pSpline->duration;

        SplineInterpolate(pSpline, t, &pSplineAnim->pos);
        return true;
    }

    return false;
}
