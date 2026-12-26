// VFXSCR.c -- effects that the scripts and triggers of the track start, and the counting down in front of a race

#include "common.h"
#include "x/inc/xrenderstate.inl"

s32 testLevVfx = 7;
sVfx_TrigPoint testPoi1;
sVfx_TrigPoint testPoi2;

/*
================
VfxTrgTest

A test: starts the effect with the number testLevVfx where the first bike is. Effects between two points get a second one near the bike
================
*/
void VfxTrgTest(void)
{
    testPoi1.pos.x = gCycleVar.pCycles[0]->pos.x;
    testPoi1.pos.y = gCycleVar.pCycles[0]->pos.y;
    testPoi1.pos.z = gCycleVar.pCycles[0]->pos.z;
    testPoi1.mat = gCycleVar.pCycles[0]->mat;
    testPoi2.pos.x = gCycleVar.pCycles[0]->pos.x + (VfxVu0_random() - 1.0f) * 40.0f - 20.0f;
    testPoi2.pos.y = gCycleVar.pCycles[0]->pos.y + (VfxVu0_random() - 1.0f) * 40.0f - 20.0f;
    testPoi2.pos.z = gCycleVar.pCycles[0]->pos.z + (VfxVu0_random() - 1.0f) * 40.0f - 20.0f;
    testPoi2.mat = gCycleVar.pCycles[0]->mat;

    switch (testLevVfx) {
    case 0:
        VfxTrgSnowFlurry(&testPoi1);
        break;
    case 1:
        VfxTrgSandStorm(&testPoi1);
        break;
    case 2:
        VfxTrgSandStormLight(&testPoi1);
        break;
    case 3:
        VfxTrgSandFalling(&testPoi1);
        break;
    case 4:
        VfxTrgBlueLightning(&testPoi1, &testPoi2);
        break;
    case 5:
        testPoi2.pos.x = gCycleVar.pCycles[0]->pos.x + gCycleVar.pCycles[0]->mat.Zx * 100.0f;
        testPoi2.pos.y = gCycleVar.pCycles[0]->pos.y + gCycleVar.pCycles[0]->mat.Zy * 100.0f;
        testPoi2.pos.z = gCycleVar.pCycles[0]->pos.z + gCycleVar.pCycles[0]->mat.Zz * 100.0f;
        VfxTrgFog(&testPoi1, &testPoi2);
        break;
    case 6:
        VfxTrgRedArcing(&testPoi1, &testPoi2);
        break;
    case 7:
        testPoi2.pos.x = gCycleVar.pCycles[0]->pos.x + 10.0f;
        testPoi2.pos.y = gCycleVar.pCycles[0]->pos.y + 100.0f;
        testPoi2.pos.z = gCycleVar.pCycles[0]->pos.z + 20.0f;
        VfxTrgShootingStar(&testPoi1, &testPoi2);
        break;
    }
}

/*
================
VfxTrgSnowFlurry

A flurry of snow at pPoint: a cloud, and single flakes
================
*/
void VfxTrgSnowFlurry(sVfx_TrigPoint *pPoint)
{
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Snow storm cloud");
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Snow storm bits");
}

/*
================
VfxTrgSandStorm

A sand storm at pPoint, the thick one of the canyon
================
*/
void VfxTrgSandStorm(sVfx_TrigPoint *pPoint)
{
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Sand storm canyon");
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Sand storm canyon grit");
}

/*
================
VfxTrgSandStormLight

A light sand storm at pPoint
================
*/
void VfxTrgSandStormLight(sVfx_TrigPoint *pPoint)
{
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Sand storm light");
    VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Sand storm light grit");
}

/*
================
VfxTrgSandFalling

Sand that falls at pPoint, scaled by the point's radius
================
*/
void VfxTrgSandFalling(sVfx_TrigPoint *pPoint)
{
    sVfx_Object *pObj;

    pObj = VfxAddNew(0x51, pPoint, 0, NULL, NULL, NULL, "Sand falling");
    pObj->wholeScale *= pPoint->radius;
}

/*
================
VfxTrgBlueLightning

Blue lightning from pPoint1 to pPoint2, with sparks at pPoint2
================
*/
void VfxTrgBlueLightning(sVfx_TrigPoint *pPoint1, sVfx_TrigPoint *pPoint2)
{
    VfxAddNew(0x51, pPoint1, 0x11, pPoint2, NULL, NULL, "Lightning blue");
    VfxAddNew(0x251, pPoint2, 0, NULL, NULL, NULL, "Lightning sparks");
}

/*
================
VfxTrgFog

Fog between the two points
================
*/
void VfxTrgFog(sVfx_TrigPoint *pPoint1, sVfx_TrigPoint *pPoint2)
{
    VfxAddNew(0x51, pPoint1, 0x11, pPoint2, NULL, NULL, "Fog");
}

/*
================
VfxTrgRedArcing

Red electric arcs between the two points
================
*/
void VfxTrgRedArcing(sVfx_TrigPoint *pPoint1, sVfx_TrigPoint *pPoint2)
{
    VfxAddNew(0x51, pPoint1, 0x11, pPoint2, NULL, NULL, "Red arcing");
}

/*
================
VfxTrgRainAmount

Sets how much it rains for a player's camera, 0 to 64. Only the first two cameras have rain
================
*/
void VfxTrgRainAmount(s32 rain, sCamera *pCam)
{
    if (pCam && pCam->num < 2) {
        if (rain > 64) {
            rain = 64;
        }

        if (rain < 0) {
            rain = 0;
        }

        gVfxVar.rain[pCam->num].raining = rain;
    }
}

/*
================
VfxTrgSnowAmount

Sets how much it snows for a player's camera, 0 to 64. Only the first two cameras have snow
================
*/
void VfxTrgSnowAmount(s32 snow, sCamera *pCam)
{
    if (pCam && pCam->num < 2) {
        if (snow > 64) {
            snow = 64;
        }

        if (snow < 0) {
            snow = 0;
        }

        gVfxVar.snow[pCam->num].snowing = snow;
    }
}

/*
================
VfxTrgShootingStar

A shooting star from pPoint1 to pPoint2
================
*/
void VfxTrgShootingStar(sVfx_TrigPoint *pPoint1, sVfx_TrigPoint *pPoint2)
{
    VfxAddNew(0xD1, pPoint1, 0x11, pPoint2, NULL, NULL, "Shooting star");
}

/*
================
VfxTrgGetRain

How much it rains for a player's camera, see VfxTrgRainAmount
================
*/
s32 VfxTrgGetRain(sCamera *pCam)
{
    if (pCam && pCam->num < 2) {
        return gVfxVar.rain[pCam->num].raining;
    }

    return 0;
}

/*
================
VfxTrgGetSnow

How much it snows for a player's camera, see VfxTrgSnowAmount
================
*/
s32 VfxTrgGetSnow(sCamera *pCam)
{
    if (pCam && pCam->num < 2) {
        return gVfxVar.snow[pCam->num].snowing;
    }

    return 0;
}

/*
================
VfxTrgTempleFireAdd

Lights one of the temple's fires at pPoint1, eight at most: the fire, its smoke and the shimmering air above it
================
*/
void VfxTrgTempleFireAdd(sVfx_TrigPoint *pPoint1)
{
    sVfxClass *pG = &gVfxVar;

    if (pG->gTempleFires < 8) {
        pG->pTempleFires[0][pG->gTempleFires] = VfxAddNewScaled(0x151, pPoint1, 0, NULL, NULL, NULL, "Temple fire", pPoint1->radius);
        pG->pTempleFires[1][pG->gTempleFires] = VfxAddNewScaled(0x151, pPoint1, 0, NULL, NULL, NULL, "Temple fire smoke", pPoint1->radius);
        pG->pTempleFires[2][pG->gTempleFires] = VfxAddNewScaled(0x151, pPoint1, 0, NULL, NULL, NULL, "Temple fire haze", pPoint1->radius);
        pG->gTempleFires++;
    }
}

/*
================
VfxTrgTempleFireKillAll

Does nothing: the fires that VfxTrgTempleFireAdd has lit go on burning
================
*/
void VfxTrgTempleFireKillAll(void)
{
}

/*
================
VfxTrgHeatHaze

Shimmering air above the track at pPoint1, as large as the point's radius says
================
*/
void VfxTrgHeatHaze(sVfx_TrigPoint *pPoint1)
{
    VfxAddNewScaled(0x51, pPoint1, 0, NULL, NULL, NULL, "Track heat haze", pPoint1->radius);
}

/*
================
VfxTrgDepthOfField

Does nothing: the blurred distance isn't in the game
================
*/
void VfxTrgDepthOfField(f32 firstBlur, sCamera *pCam)
{
}

/*
================
VfxTrgHeadlights

Switches the headlight of a bike on or off
================
*/
void VfxTrgHeadlights(sCycle *pCycle, s32 OnOff)
{
    if (pCycle) {
        pCycle->headlightOn = OnOff;
    }
}

/*
================
VfxTrg321GO

Draws the start of a race: the letters XG and three strokes of the III slide in together, XG goes out to the left, and the strokes that stay are the
count: III, II, I. After them the picture XGRACE grows and fades. gCountDownTicker has the seconds since the beginning
================
*/
void VfxTrg321GO(void)
{
    sVfxClass *pG = &gVfxVar;
    f32 x = 0.0f, xg = 0.0f, y, z = 0.3f, n, ex, cenX = 314.0f, cenY = 200.0f;
    s32 num = 0, col = 128, mod, couCol;
    sXSprite *pSprite = (sXSprite *) 0x70000000; // our name, in the scratchpad memory

    ex = gCountDownTicker;

    if (ex == 0.0f || gGameVar.gameTimer.flags & 1 || gCountDownTime == 5) {
        return;
    }

    n = ex * 256.0f;
    mod = (s32) n & 0xFF;

    switch ((u32) ex) {
    case 0:
        n = 1.0f - ex;
        x = n * n * 640.0f + 269.0f;
        xg = x - 253.0f;
        num = 3;
        break;
    case 1:
        n = ex - 1.0f;
        x = 269.0f;
        xg = 16.0f - n * n * 210.0f;
        col = 128 - (s32) (n * 128.0f);
        num = 3;
        break;
    case 2:
        xg = -1512.0f;
        x = 286.0f;
        num = 2;
        break;
    case 3:
        x = 303.0f;
        xg = -1512.0f;
        num = 1;
        break;
    case 4:
        x = 192.0f;
        num = 0;
        break;
    }

    VfxRenderer_State(VFX_STATE_ALPHACHANNEL);

    if ((u32) gCountDownTicker != 4) {
        if (gGameVar.gameSubMode == GAME_SUBMODE_COUNTDOWN || gGameVar.gameSubMode == GAME_SUBMODE_RACE) {
            y = cenY - 64.0f;
            pSprite->pos[0].x = xg;
            pSprite->pos[0].y = y;
            pSprite->pos[0].z = z;
            pSprite->texture[0].x = 0.0f;
            pSprite->texture[0].y = 128.0f;
            pSprite->pos[1].x = xg + 256.0f;
            pSprite->pos[1].y = y;
            pSprite->pos[1].z = z;
            pSprite->texture[1].x = 256.0f;
            pSprite->texture[1].y = 128.0f;
            pSprite->pos[2].x = xg + 256.0f;
            pSprite->pos[2].y = y + 128.0f;
            pSprite->pos[2].z = z;
            pSprite->texture[2].x = 256.0f;
            pSprite->texture[2].y = 0.0f;
            pSprite->pos[3].x = xg;
            pSprite->pos[3].y = y + 128.0f;
            pSprite->pos[3].z = z;
            pSprite->texture[3].x = 0.0f;
            pSprite->texture[3].y = 0.0f;
            *(u32 *) &pSprite->r = (col << 24) + 0x606060;
            XSetTexture(&pG->pVfxRes->XG301->header);
            XSprite(pSprite);

            xg += 256.0f;
            pSprite->pos[0].x = xg;
            pSprite->texture[0].x = 0.0f;
            pSprite->pos[1].x = xg + 64.0f;
            pSprite->texture[1].x = 64.0f;
            pSprite->pos[2].x = xg + 64.0f;
            pSprite->texture[2].x = 64.0f;
            pSprite->pos[3].x = xg;
            XSetTexture(&pG->pVfxRes->XG302->header);
            XSprite(pSprite);

            if (gCountDownTime >= 4) {
                *(u32 *) &pSprite->r = 0x80606060;
                ex = 1.0f;
            } else {
                couCol = ((255 - mod) >> 1) - 64;
                couCol = MAX(couCol, 0);
                *(u32 *) &pSprite->r = 0x80606060 + couCol + (couCol << 8) + (couCol << 16);
                ex = (255 - mod) / 255.0f;
                ex *= 1.65f;

                if (ex < 1.0f) {
                    ex = 1.0f;
                }
            }

            pSprite->texture[0].x = 64.0f;
            pSprite->texture[1].x = 128.0f;
            pSprite->texture[2].x = 128.0f;
            pSprite->texture[3].x = 64.0f;
            cenX += 24.0f;

            for (; num; num--) {
                pSprite->pos[0].x = (x - cenX) * ex + cenX;
                pSprite->pos[0].y = (y - cenY) * ex + cenY;
                pSprite->pos[1].x = (x - cenX + 64.0f) * ex + cenX;
                pSprite->pos[1].y = (y - cenY) * ex + cenY;
                pSprite->pos[2].x = (x - cenX + 64.0f) * ex + cenX;
                pSprite->pos[2].y = (y - cenY + 128.0f) * ex + cenY;
                pSprite->pos[3].x = (x - cenX) * ex + cenX;
                pSprite->pos[3].y = (y - cenY + 128.0f) * ex + cenY;
                XSprite(pSprite);
                x += 34.0f;
            }
        }

        return;
    }

    y = cenY - 40.0f;
    couCol = ((255 - mod) >> 1) - 64;
    couCol = MAX(couCol, 0);
    col = (240 - mod) * 2;
    col = MIN(col, 128);
    col = MAX(col, 0);
    *(u32 *) &pSprite->r = 0x606060 + couCol + (couCol << 8) + (couCol << 16) + (col << 24);
    ex = (255 - mod) / 255.0f;
    ex *= 1.5f;
    pSprite->pos[0].x = (x - cenX) * ex + cenX;
    pSprite->pos[0].y = (y - cenY) * ex + cenY;
    pSprite->pos[0].z = z;
    pSprite->texture[0].x = 0.0f;
    pSprite->texture[0].y = 64.0f;
    pSprite->pos[1].x = (x - cenX + 256.0f) * ex + cenX;
    pSprite->pos[1].y = (y - cenY) * ex + cenY;
    pSprite->pos[1].z = z;
    pSprite->texture[1].x = 256.0f;
    pSprite->texture[1].y = 64.0f;
    pSprite->pos[2].x = (x - cenX + 256.0f) * ex + cenX;
    pSprite->pos[2].y = (y - cenY + 80.0f) * ex + cenY;
    pSprite->pos[2].z = z;
    pSprite->texture[2].x = 256.0f;
    pSprite->texture[2].y = 0.0f;
    pSprite->pos[3].x = (x - cenX) * ex + cenX;
    pSprite->pos[3].y = (y - cenY + 80.0f) * ex + cenY;
    pSprite->pos[3].z = z;
    pSprite->texture[3].x = 0.0f;
    pSprite->texture[3].y = 0.0f;
    XSetTexture(&pG->pVfxRes->XGRACE->header);
    XSprite(pSprite);
}
