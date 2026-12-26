// LIGHT.c -- the lights that shine on an object: which of a level's lights they are, and what they give it

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "x/inc/xrenderstate.inl"

sLightClass gLightVar;

/*
================
LightInit

Sets the lights of the level
================
*/
void LightInit(sLightRes *pLightRes)
{
    sLightClass *pLightVar = &gLightVar;    // our name

    pLightVar->pLightRes = pLightRes;
}

/*
================
LightTerm

The level has no lights any more
================
*/
void LightTerm(void)
{
    sLightClass *pLightVar = &gLightVar;    // our name

    pLightVar->pLightRes = NULL;
}

/*
================
LightSort

For qsort: the light with the smaller influence comes first. Influences that differ by less than 1 count as equal
================
*/
static s32 LightSort(void *p1, void *p2)
{
    sLight *pLight1 = *(sLight **) p1;
    sLight *pLight2 = *(sLight **) p2;

    return pLight1->calcInfluence - pLight2->calcInfluence;
}

/*
================
LightCullLighting

Finds the lights that reach a position, three at most: first those of the sun, then those near it, by the grid of the level. Only lights with a bit
of the mask count. Returns false when the level has no lights at all
================
*/
bool LightCullLighting(sLightCache *pCache, sVec3 *pPos, u32 mask)
{
    sLightRes *pLightRes = gLightVar.pLightRes;
    sLightRef *pLightRef;
    sLight *pLight;
    u32 i;
    s32 x;
    s32 z;
    s32 numLights;

    if (pLightRes) {
        numLights = 0;

        for (i = 0; i < pLightRes->numSunLights; i++) {
            pLight = &pLightRes->pSunLights[i];

            if (pLight->mask & mask) {
                pCache->lightInst[numLights].pLight = pLight;
                numLights++;

                if (numLights == 3) {
                    pCache->numLights = numLights;
                    return true;
                }
            }
        }

        if (pPos->x >= pLightRes->minX && pPos->x <= pLightRes->maxX && pPos->z >= pLightRes->minZ && pPos->z <= pLightRes->maxZ) {
            x = pPos->x - pLightRes->minX;
            z = pPos->z - pLightRes->minZ;

            x /= pLightRes->cellSize;
            z /= pLightRes->cellSize;

            pLightRef = pLightRes->ppGrid[z * pLightRes->xCells + x];
            if (pLightRef) {
                for (i = 0; i < pLightRef->numLights; i++) {
                    pLight = pLightRef->pLights[i];

                    if (pLight->mask & mask) {
                        f32 squaredDistance;    // our name

                        if (pLight->type == LIGHT_TYPE_VECTOR) {
                            pLight->calcInfluence = 1000000.0f;
                        } else {
                            Vec3_Sub(&pLight->calcVector, pPos, &pLight->pos);
                            squaredDistance = Vec3_LenSquared(&pLight->calcVector);

                            if (squaredDistance < pLight->squaredRadius) {
                                pLight->calcDistance = Math_Sqrt(squaredDistance);
                                pLight->calcInfluence = 1.0f / pLight->calcDistance * pLight->intensity;

                                if (pLight->type == LIGHT_TYPE_SPOT) {
                                    pLight->calcDot = Vec3_Dot(&pLight->calcVector, &pLight->vector);

                                    if (pLight->calcDot <= pLight->fallOffSize) {
                                        pLight->calcInfluence = -1000000.0f;
                                    }
                                }
                            } else {
                                pLight->calcInfluence = -1000000.0f;
                            }
                        }
                    }
                }

                if (numLights + pLightRef->numLights > 3) {
                    qsort(pLightRef->pLights, pLightRef->numLights, sizeof(sLight *), LightSort);
                }

                for (i = 0; i < pLightRef->numLights; i++) {
                    pLight = pLightRef->pLights[i];

                    if (pLight->mask & mask) {
                        if (pLight->calcInfluence > 0.0f) {
                            pCache->lightInst[numLights].pLight = pLight;
                            numLights++;

                            if (numLights == 3) {
                                pCache->numLights = numLights;
                                return true;
                            }
                        }
                    }
                }
            }
        }

        pCache->numLights = numLights;

        return true;
    }

    pCache->numLights = 0;

    return false;
}

/*
================
LightCalcLighting

Works out the direction and the colour of each light that LightCullLighting found. A spot light is weaker outside its hot spot
================
*/
void LightCalcLighting(sLightCache *pCache, sVec3 *pPos)
{
    sLightInst *pLightInst;
    sLight *pLight;
    f32 length;
    f32 modulation;
    u32 i;

    for (i = 0; i < pCache->numLights; i++) {
        pLightInst = &pCache->lightInst[i];
        pLight = pLightInst->pLight;

        if (pLight->type == LIGHT_TYPE_VECTOR) {
            Vec3_Copy(&pLightInst->vector, &pLight->vector);

            pLightInst->r = MINF(pLight->r, 255.0f);
            pLightInst->g = MINF(pLight->g, 255.0f);
            pLightInst->b = MINF(pLight->b, 255.0f);
        } else if (pLight->type == LIGHT_TYPE_POINT) {
            length = Vec3_Norm(&pLight->calcVector);
            Vec3_Copy(&pLightInst->vector, &pLight->calcVector);

            if (length > pLight->attenRangeStart) {
                modulation = 1.0f - (length - pLight->attenRangeStart) / (pLight->attenRangeEnd - pLight->attenRangeStart);

                pLightInst->r = MINF(pLight->r * modulation, 255.0f);
                pLightInst->g = MINF(pLight->g * modulation, 255.0f);
                pLightInst->b = MINF(pLight->b * modulation, 255.0f);
            } else {
                pLightInst->r = MINF(pLight->r, 255.0f);
                pLightInst->g = MINF(pLight->g, 255.0f);
                pLightInst->b = MINF(pLight->b, 255.0f);
            }
        } else {
            Vec3_Copy(&pLightInst->vector, &pLight->calcVector);

            if (pLight->calcDot < pLight->hotSpotSize) {
                modulation = (pLight->calcDot - pLight->fallOffSize) * pLight->fallOffModulation * pLight->intensity;

                length = Vec3_Norm(&pLight->calcVector);

                if (length > pLight->attenRangeStart) {
                    modulation *= (length - pLight->attenRangeStart) * pLight->attenModulation;
                }

                pLightInst->r = MINF(pLight->r * modulation, 255.0f);
                pLightInst->g = MINF(pLight->g * modulation, 255.0f);
                pLightInst->b = MINF(pLight->b * modulation, 255.0f);
            } else {
                length = Vec3_Norm(&pLight->calcVector);

                if (length > pLight->attenRangeStart) {
                    modulation = (length - pLight->attenRangeStart) * pLight->attenModulation;

                    pLightInst->r = MINF(pLight->r * modulation, 255.0f);
                    pLightInst->g = MINF(pLight->g * modulation, 255.0f);
                    pLightInst->b = MINF(pLight->b * modulation, 255.0f);
                } else {
                    pLightInst->r = MINF(pLight->r, 255.0f);
                    pLightInst->g = MINF(pLight->g, 255.0f);
                    pLightInst->b = MINF(pLight->b, 255.0f);
                }
            }
        }
    }
}

/*
================
LightSetLighting

Gives the lights that LightCalcLighting has worked out to the library, those that aren't used without a colour
================
*/
void LightSetLighting(sLightCache *pCache)
{
    sLightRes *pLightRes = gLightVar.pLightRes;
    sLightInst *pLightInst;
    u32 i;

    XLight(X_LIGHT_AMBIENT, 0.0f, 0.0f, 0.0f, pLightRes->ambientR, pLightRes->ambientG, pLightRes->ambientB);

    for (i = 0; i < pCache->numLights; i++) {
        pLightInst = &pCache->lightInst[i];

        XLight(i + 1, pLightInst->vector.x, pLightInst->vector.y, pLightInst->vector.z, pLightInst->r >> 1, pLightInst->g >> 1, pLightInst->b >> 1);
    }

    for (i = pCache->numLights; i < 3; i++) {
        XLight(i + 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
}
