// XRENDER.c -- drawing shapes and arrays of points with the vector unit

#include "common.h"
#include "x/inc/xlibvu0.inl"
#include "x/inc/xmath.inl"

sXRenderPathCount gXPathData = { 0 };
u32 gXRenderPolys = 0;

/*
================
XRenderForceStateChange

Sends the registers of the GS that have changed now, not with the next shape
================
*/
void XRenderForceStateChange(void)
{
    u32 *pStateData;

    pStateData = XRenderStateData();
    if (pStateData) {
        XDMAAddCall(pStateData);
    }
}

/*
================
XRenderGetPolyCount

How many triangles were drawn since the last call, in all ways of drawing
================
*/
u32 XRenderGetPolyCount(void)
{
    u32 polys;    // our name

    polys = gXPathData.Trans + gXPathData.TransClip + gXPathData.TransClip2 + gXPathData.TransClipBF + gXPathData.TransClipLight
            + gXPathData.TransClipEnvMapFast + gXPathData.TransClipEnvMapSpherical + gXPathData.TransClipOffset + gXPathData.TransClipNoFudge
            + gXPathData.TransOffset;

    gXPathData.Trans = 0;
    gXPathData.TransClip = 0;
    gXPathData.TransClip2 = 0;
    gXPathData.TransClipBF = 0;
    gXPathData.TransClipLight = 0;
    gXPathData.TransClipEnvMapFast = 0;
    gXPathData.TransClipEnvMapSpherical = 0;
    gXPathData.TransClipOffset = 0;
    gXPathData.TransClipNoFudge = 0;
    gXPathData.TransOffset = 0;

    return polys;
}

/*
================
XRenderObject

Draws an object, a list for the vector unit, with the matrices on top of the stacks. The states decide which of the programs there is started: the
list of its matrices and its address goes out first, then the object. gXPathData counts the triangles for each program. Such a list is a tag with
its length for the DMA, STCYCL, UNPACK for the matrices, MSCAL, which starts the program, and FLUSH
================
*/
void XRenderObject(void *pObject)
{
    sXClass *pXClass = &gXClass;
    sceVu0FMATRIX localWorld;
    sceVu0FMATRIX worldView;
    sceVu0FMATRIX localView;
    sceVu0FMATRIX localClip;
    sceVu0FMATRIX localScreen;
    sceVu0FMATRIX clipScreen;
    sceVu0FMATRIX localLight;
    sceVu0FMATRIX lightColor;
    sceVu0FMATRIX revYMat;
    u32 *pData;
    u32 *pDataStart;
    u32 *pStateData;
    u32 envMap;

    envMap = 0;

    if (!XDMAIsLoaded(gXVU_PathCode)) {
        XDMALoadProg(gXVU_PathCode);
    }

    // the vector unit has y upside down
    XVu0UnitMatrix(revYMat);
    revYMat[1][1] = -1.0f;

    XVu0CopyMatrix(localWorld, *XGetModel());
    XVu0CopyMatrix(worldView, *XGetView());
    XVu0MulMatrix(localView, worldView, localWorld);
    XVu0MulMatrix(localView, revYMat, localView);
    XVu0MulMatrix(localClip, pXClass->projViewClip, localView);
    XVu0MulMatrix(localScreen, pXClass->projViewScreen, localView);
    XVu0MulMatrix(localClip, revYMat, localClip);
    XVu0MulMatrix(clipScreen, revYMat, pXClass->projClipScreen);

    if (pXClass->renderState[X_RENDERER_OFF]) {
        return;
    }

    if (pXClass->renderState[X_IGNORE_NORMALS]) {
        if (pXClass->renderState[X_CLIPPING] || pXClass->renderState[X_CULL_FACE] || pXClass->renderState[X_LIGHTING]
                || pXClass->renderState[X_TEXTURE_GEN] || pXClass->offsetZ != 0.0f) {
            if (pXClass->renderState[X_TEXTURE_GEN]) {
                envMap = 1;

                pData = pDataStart = XMemAlloc(228);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip2 >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClip2 += gXRenderPolys;
            } else if (pXClass->renderState[X_LIGHTING]) {
                pData = pDataStart = XMemAlloc(228);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip2 >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClip2 += gXRenderPolys;
            } else if (pXClass->renderState[X_CULL_FACE]) {
                pData = pDataStart = XMemAlloc(224);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_BF >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClipBF += gXRenderPolys;
            } else if (pXClass->offsetZ != 0.0f) {
                pData = pDataStart = XMemAlloc(240);

                *pData++ = 0x6000000E;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0D8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                memcpy(pData, &pXClass->offsetZ, sizeof(f32));
                pData += 4;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_Offset >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClipOffset += gXRenderPolys;
            } else {
                pData = pDataStart = XMemAlloc(228);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                if (pXClass->renderState[X_CLIPPING_FUDGE]) {
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip >> 3);

                    gXPathData.TransClip += gXRenderPolys;
                } else {
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_No_Fudge >> 3);

                    gXPathData.TransClipNoFudge += gXRenderPolys;
                }
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;
            }
        } else {
            pData = pDataStart = XMemAlloc(96);

            *pData++ = 0x60000005;
            *pData++ = 0;

            *pData++ = 0x01000404;
            *pData++ = 0x6C048000;

            memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
            pData += 16;

            *pData++ = 0x14000000 | ((u32) gXVUPath_Trans >> 3);
            *pData++ = 0x11000000;
            *pData++ = 0;
            *pData++ = 0;

            gXPathData.Trans += gXRenderPolys;
        }
    } else {
        if (pXClass->renderState[X_CLIPPING] || pXClass->renderState[X_CULL_FACE] || pXClass->renderState[X_LIGHTING]
                || pXClass->renderState[X_TEXTURE_GEN]) {
            if (pXClass->renderState[X_TEXTURE_GEN]) {
                pData = pDataStart = XMemAlloc(224);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localView, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                switch (pXClass->texGen) {
                case X_FAST_MAP:
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_EnvMap_Fast >> 3);

                    gXPathData.TransClipEnvMapFast += gXRenderPolys;
                    break;
                case X_SPHERE_MAP:
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_EnvMap_Spherical >> 3);

                    gXPathData.TransClipEnvMapSpherical += gXRenderPolys;
                    break;
                }
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                envMap = 1;
            } else if (pXClass->renderState[X_LIGHTING]) {
                XVu0NormalLightMatrix(localLight, pXClass->lights[1].direction, pXClass->lights[2].direction, pXClass->lights[3].direction);
                XVu0LightColorMatrix(lightColor, pXClass->lights[1].color, pXClass->lights[2].color, pXClass->lights[3].color,
                        pXClass->lights[0].color);
                XVu0MulMatrix(localLight, localLight, localWorld);

                pData = pDataStart = XMemAlloc(288);

                *pData++ = 0x60000011;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C108000;

                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localLight, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, lightColor, sizeof(sceVu0FMATRIX));
                pData += 16;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_Light >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClipLight += gXRenderPolys;
            } else if (pXClass->renderState[X_CULL_FACE]) {
                pData = pDataStart = XMemAlloc(224);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_BF >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClipBF += gXRenderPolys;
            } else if (pXClass->offsetZ != 0.0f) {
                pData = pDataStart = XMemAlloc(240);

                *pData++ = 0x6000000E;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0D8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                memcpy(pData, &pXClass->offsetZ, sizeof(f32));
                pData += 4;

                *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_Offset >> 3);
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;

                gXPathData.TransClipOffset += gXRenderPolys;
            } else {
                pData = pDataStart = XMemAlloc(228);

                *pData++ = 0x6000000D;
                *pData++ = 0;

                *pData++ = 0x01000404;
                *pData++ = 0x6C0C8000;

                memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
                pData += 16;
                memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
                pData += 16;

                if (pXClass->renderState[X_CLIPPING_FUDGE]) {
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip >> 3);

                    gXPathData.TransClip += gXRenderPolys;
                } else {
                    *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_No_Fudge >> 3);

                    gXPathData.TransClipNoFudge += gXRenderPolys;
                }
                *pData++ = 0x11000000;
                *pData++ = 0;
                *pData++ = 0;
            }
        } else if (pXClass->offsetZ != 0.0f) {
            pData = pDataStart = XMemAlloc(240);

            *pData++ = 0x6000000E;
            *pData++ = 0;

            *pData++ = 0x01000404;
            *pData++ = 0x6C0D8000;

            memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
            pData += 16;
            memcpy(pData, localClip, sizeof(sceVu0FMATRIX));
            pData += 16;
            memcpy(pData, clipScreen, sizeof(sceVu0FMATRIX));
            pData += 16;

            memcpy(pData, &pXClass->offsetZ, sizeof(f32));
            pData += 4;

            *pData++ = 0x14000000 | ((u32) gXVUPath_Trans_Clip_Offset >> 3);
            *pData++ = 0x11000000;
            *pData++ = 0;
            *pData++ = 0;

            gXPathData.TransOffset += gXRenderPolys;
        } else {
            pData = pDataStart = XMemAlloc(96);

            *pData++ = 0x60000005;
            *pData++ = 0;

            *pData++ = 0x01000404;
            *pData++ = 0x6C048000;

            memcpy(pData, localScreen, sizeof(sceVu0FMATRIX));
            pData += 16;

            *pData++ = 0x14000000 | ((u32) gXVUPath_Trans >> 3);
            *pData++ = 0x11000000;
            *pData++ = 0;
            *pData++ = 0;

            gXPathData.Trans += gXRenderPolys;
        }
    }

    pStateData = XRenderStateData();
    if (pStateData) {
        XDMAAddCall(pStateData);
    }

    // with a reflection on it, the shape is drawn as the register PRMODE says
    if (envMap) {
        if (!pXClass->primOverride) {
            XDMAAddFlush();
            XRenderStateEnvMappingStart();
            pXClass->primOverride = 1;
        }
    } else if (pXClass->primOverride) {
        XDMAAddFlush();
        XRenderStateEnvMappingFinish();
        pXClass->primOverride = 0;
    }

    XDMAAddCall(pDataStart);
    XDMAAddCall(pObject);

    if (!envMap && pXClass->primOverride) {
        XDMAAddFlush();
        XRenderStateEnvMappingFinish();
        pXClass->primOverride = 0;
    }
}

/*
================
XRenderLinePath

Does nothing
================
*/
void XRenderLinePath(void)
{
}
