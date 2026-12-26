// WORLD.c -- the static world of a track: its shapes with what is visible, and its animated figures

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "x/inc/xmath.inl"
#include "x/inc/xlibvu0.inl"
#include "x/inc/xrender.inl"
#include "x/inc/xrenderstate.inl"
#include "x/inc/xmd.h"
#include "x/inc/detail.h"

sWorldClass gWorldVar;

/*
================
WorldInit

Takes a world that has been loaded, or NULL for none, turns all parts of the drawing on and makes the figures of the animations
================
*/
void WorldInit(sWorld *pWorld)
{
    sWorldClass *pWorldVar = &gWorldVar;

    pWorldVar->pWorld = pWorld;

    pWorldVar->bSolidShapes = true;
    pWorldVar->bAlphaTexShapes = true;
    pWorldVar->bAlphaVertShapes = true;
    pWorldVar->bAnimations = true;
    pWorldVar->bLayeredShapes = true;
    pWorldVar->bAlphaShapes = true;

    pWorldVar->bFreezeCamera = false;
    pWorldVar->bFreezeVisibility = false;

    if (pWorld) {
        if (pWorld->numAnimations) {
            u32 i;
            sWorldAnim *pWorldAnim;

            if (!MemBlockAllocLo((memHandle *) &pWorldVar->pAnimations, pWorld->numAnimations * sizeof(sWorldAnim))) {
                return;
            }

            for (i = 0; i < pWorld->numAnimations; i++) {
                pWorldAnim = &pWorldVar->pAnimations[i];

                pWorldAnim->pSkeleton = SkeletonCreate(pWorld->ppSkeletonDefs[i]);

                SkelAnimSetup(pWorldAnim->pSkeleton, &pWorldAnim->skelAnim, &pWorldAnim->channel, 1, pWorldAnim);

                SplineAnimSetup(&pWorldAnim->splineAnim);
            }
        }
    }
}

/*
================
WorldTerm

Frees the figures of the animations, with their tasks
================
*/
void WorldTerm(void)
{
    sWorldClass *pWorldVar = &gWorldVar;

    if (pWorldVar->pWorld) {
        if (pWorldVar->pAnimations) {
            u32 i;
            sWorldAnim *pWorldAnim;

            for (i = 0; i < pWorldVar->pWorld->numAnimations; i++) {
                pWorldAnim = &pWorldVar->pAnimations[i];

                SkeletonDelete(&pWorldAnim->pSkeleton);

                if (pWorldAnim->channel.task.flags & TASK_IN_LIST) {
                    TaskDelete(&pWorldAnim->channel.task);
                }
            }

            MemBlockFree((memHandle *) &pWorldVar->pAnimations);
        }
    }
}

/*
================
WorldRender

Draws the world from a camera: tests what is visible, then draws the solid shapes, those with holes in the texture, those with transparent corners,
the animated figures, the layered shapes and the transparent ones. Shapes that have one of occlussionflags aren't drawn, nor are those of the first
three kinds that are further away than popDistance
================
*/
void WorldRender(sMat33 *pCameraMat, sVec3 *pCameraPos, tTime time, f32 popDistance, u32 occlussionflags)
{
    sWorldShape *pWorldShape;
    sWorldAnim *pWorldAnim;
    sWorldVis *pWorldVis;
    sWorldVis *pWorldVisArray;
    sWorld *pWorld;
    sXMD *pShape;
    u32 i;
    f32 dist;
    s32 culled;
    sWorldClass *pWorldVar = &gWorldVar;    // our name

    pWorld = pWorldVar->pWorld;
    if (pWorld) {
        if (!pWorldVar->bFreezeCamera) {
            pWorldVar->worldCameraMat = *pCameraMat;
            pWorldVar->worldCameraPos = *pCameraPos;
        }

        XDepthOffset(0.0f);
        XTimeBarStart(0);
        XMDSetupPlanes(pCameraMat, pCameraPos);

        pWorldVisArray = pWorld->pVisibilityTests;
        if (!pWorldVar->bFreezeVisibility) {
            for (i = 0; i < pWorld->numVisibilityTests; i++) {
                pWorldVis = &pWorldVisArray[i];
                pWorldVis->flags = XMDGetVisibility(&pWorldVis->pos, pWorldVis->radius, pCameraMat, pCameraPos, &pWorldVis->distance);
            }
        }
        XTimeBarEnd(0);

        XAlphaFunc(X_COMP_NOTEQUAL, 0);
        XEnable(X_ALPHA_TEST);
        XBlendFunc(X_BLEND_ALPHACHANNEL);

        XTimeBarStart(1);
        if (pWorldVar->bSolidShapes) {
            for (i = 0; i < pWorld->numSolidShapes; i++) {
                pWorldShape = &pWorld->pSolidShapes[i];
                pWorldVis = &pWorldVisArray[pWorldShape->visIdx];

                if (pWorldVis->flags && pWorldVis->distance < popDistance * XGetFloat(X_FLOAT_FOV_Z_SCALE)) {
                    pShape = DetailGetShape(pWorldShape->pDetail, pWorldVis->distance);
                    if (pShape) {
                        // bit 31: never drawn, bit 5: is added to the picture
                        if (!(pShape->flags & (1 << 31)) && !(pShape->flags & occlussionflags)) {
                            if (pShape->flags & (1 << 5)) {
                                XBlendFunc(X_BLEND_ADD_ALPHA);
                            } else {
                                XBlendFunc(X_BLEND_ALPHACHANNEL);
                            }

                            if (pShape->pDMAStreamSolid) {
                                if (pShape->boundingVolume.type == XMD_BV_SPHERE) {
                                    if (!XMDIsVisible(&pShape->pos, pShape->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dist)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                } else {
                                    if (!XMDIsVisibleAABB(&pShape->boundingVolume.data.aabb.min, &pShape->boundingVolume.data.aabb.max, pCameraMat,
                                            pCameraPos)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                }

                                if (!culled) {
                                    // bit 1: is seen from one side only
                                    if (pShape->flags & (1 << 1)) {
                                        XEnable(X_CULL_FACE);
                                    } else {
                                        XDisable(X_CULL_FACE);
                                    }

                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamSolid, pShape->numSolidPolygons);
                                }
                            }
                        }
                    }
                }
            }
        }
        XTimeBarEnd(1);

        XTimeBarStart(2);
        if (pWorldVar->bAlphaTexShapes) {
            XDisable(X_CLIPPING_FUDGE);
            XDepthOffset(500000.0f);

            for (i = 0; i < pWorld->numAlphaTextureShapes; i++) {
                pWorldShape = &pWorld->pAlphaTextureShapes[i];
                pWorldVis = &pWorldVisArray[pWorldShape->visIdx];

                if (pWorldVis->flags && pWorldVis->distance < popDistance * XGetFloat(X_FLOAT_FOV_Z_SCALE)) {
                    pShape = DetailGetShape(pWorldShape->pDetail, pWorldVis->distance);
                    if (pShape) {
                        // bit 31: never drawn, bit 5: is added to the picture
                        if (!(pShape->flags & (1 << 31)) && !(pShape->flags & occlussionflags)) {
                            if (pShape->flags & (1 << 5)) {
                                XBlendFunc(X_BLEND_ADD_ALPHA);
                            } else {
                                XBlendFunc(X_BLEND_ALPHACHANNEL);
                            }

                            if (pShape->pDMAStreamSolid) {
                                if (pShape->boundingVolume.type == XMD_BV_SPHERE) {
                                    if (!XMDIsVisible(&pShape->pos, pShape->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dist)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                } else {
                                    if (!XMDIsVisibleAABB(&pShape->boundingVolume.data.aabb.min, &pShape->boundingVolume.data.aabb.max, pCameraMat,
                                            pCameraPos)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                }

                                if (!culled) {
                                    // bit 1: is seen from one side only
                                    if (pShape->flags & (1 << 1)) {
                                        XEnable(X_CULL_FACE);
                                    } else {
                                        XDisable(X_CULL_FACE);
                                    }

                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamSolid, pShape->numSolidPolygons);
                                }
                            }
                        }
                    }
                }
            }

            XDepthOffset(0.0f);
            XEnable(X_CLIPPING_FUDGE);
        }
        XTimeBarEnd(2);

        XTimeBarStart(3);
        if (pWorldVar->bAlphaVertShapes) {
            XDisable(X_CLIPPING_FUDGE);
            XDepthOffset(1000000.0f);
            XDepthMask(false);

            for (i = 0; i < pWorld->numAlphaVertexShapes; i++) {
                pWorldShape = &pWorld->pAlphaVertexShapes[i];
                pWorldVis = &pWorldVisArray[pWorldShape->visIdx];

                if (pWorldVis->flags && pWorldVis->distance < popDistance * XGetFloat(X_FLOAT_FOV_Z_SCALE)) {
                    pShape = DetailGetShape(pWorldShape->pDetail, pWorldVis->distance);
                    if (pShape) {
                        // bit 31: never drawn, bit 5: is added to the picture
                        if (!(pShape->flags & (1 << 31)) && !(pShape->flags & occlussionflags)) {
                            if (pShape->flags & (1 << 5)) {
                                XBlendFunc(X_BLEND_ADD_ALPHA);
                            } else {
                                XBlendFunc(X_BLEND_ALPHACHANNEL);
                            }

                            if (pShape->pDMAStreamSolid) {
                                if (pShape->boundingVolume.type == XMD_BV_SPHERE) {
                                    if (!XMDIsVisible(&pShape->pos, pShape->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dist)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                } else {
                                    if (!XMDIsVisibleAABB(&pShape->boundingVolume.data.aabb.min, &pShape->boundingVolume.data.aabb.max, pCameraMat,
                                            pCameraPos)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                }

                                if (!culled) {
                                    // bit 1: is seen from one side only
                                    if (pShape->flags & (1 << 1)) {
                                        XEnable(X_CULL_FACE);
                                    } else {
                                        XDisable(X_CULL_FACE);
                                    }

                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamSolid, pShape->numSolidPolygons);
                                }
                            }
                        }
                    }
                }
            }

            XDepthOffset(0.0f);
            XDepthMask(true);
            XEnable(X_CLIPPING_FUDGE);
        }
        XTimeBarEnd(3);

        XBlendFunc(X_BLEND_ALPHACHANNEL);
        XDisable(X_CULL_FACE);

        XTimeBarStart(4);
        if (pWorldVar->bAnimations) {
            f32 dummyDist;

            for (i = 0; i < pWorld->numAnimations; i++) {
                pWorldAnim = &pWorldVar->pAnimations[i];

                if (SplineAnimUpdate(&pWorldAnim->splineAnim, time)) {
                    SkeletonLookAt(pWorldAnim->pSkeleton->pSkelNodes, &pWorldAnim->splineAnim.pos);
                    Vec3_Copy(&pWorldAnim->pSkeleton->pSkelNodes->pos, &pWorldAnim->splineAnim.pos);
                }

                if (XMDIsVisible(&pWorldAnim->pSkeleton->pSkelNodes->pos, pWorldAnim->pSkeleton->radius, pCameraMat, pCameraPos, &dummyDist)) {
                    XEnable(X_IGNORE_NORMALS);
                    SkeletonRender(pWorldAnim->pSkeleton, pCameraMat, pCameraPos, time, 0);
                    XDisable(X_IGNORE_NORMALS);
                }
            }
            XDisable(X_LIGHTING);
        }
        XTimeBarEnd(4);

        XDisable(X_IGNORE_NORMALS);
        XDisable(X_TEXTURE_GEN);

        XTimeBarStart(5);
        if (pWorldVar->bLayeredShapes) {
            pWorldShape = pWorld->pLayeredShapes;    // nothing reads it

            XDisable(X_CLIPPING_FUDGE);

            for (i = 0; i < pWorld->numLayeredShapes; i++) {
                pWorldShape = &pWorld->pLayeredShapes[i];
                pWorldVis = &pWorldVisArray[pWorldShape->visIdx];

                if (pWorldVis->flags) {
                    pShape = DetailGetShape(pWorldShape->pDetail, pWorldVis->distance);
                    if (pShape) {
                        // bit 31: never drawn, bit 5: is added to the picture
                        if (!(pShape->flags & (1 << 31)) && !(pShape->flags & occlussionflags)) {
                            if (pShape->flags & (1 << 5)) {
                                XBlendFunc(X_BLEND_ADD_ALPHA);
                            } else {
                                XBlendFunc(X_BLEND_ALPHACHANNEL);
                            }

                            if (pShape->boundingVolume.type == XMD_BV_SPHERE) {
                                if (!XMDIsVisible(&pShape->pos, pShape->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dist)) {
                                    culled = true;
                                } else {
                                    culled = false;
                                }
                            } else {
                                if (!XMDIsVisibleAABB(&pShape->boundingVolume.data.aabb.min, &pShape->boundingVolume.data.aabb.max, pCameraMat,
                                        pCameraPos)) {
                                    culled = true;
                                } else {
                                    culled = false;
                                }
                            }

                            if (!culled) {
                                // bit 0: only its colours are written, not its depth
                                if (pShape->flags & (1 << 0)) {
                                    XDepthMask(false);
                                }

                                // bit 1: is seen from one side only
                                if (pShape->flags & (1 << 1)) {
                                    XEnable(X_CULL_FACE);
                                } else {
                                    XDisable(X_CULL_FACE);
                                }

                                if (pShape->pDMAStreamSolid) {
                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamSolid, pShape->numSolidPolygons);
                                }
                                if (pShape->pDMAStreamAlpha) {
                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamAlpha, pShape->numAlphaPolygons);
                                }

                                if (pShape->flags & (1 << 0)) {
                                    XDepthMask(true);
                                }
                            }
                        }
                    }
                }
            }

            XEnable(X_CLIPPING_FUDGE);
            XBlendFunc(X_BLEND_ALPHACHANNEL);
        }
        XTimeBarEnd(5);

        XTimeBarStart(6);
        if (pWorldVar->bAlphaShapes) {
            XDisable(X_CLIPPING_FUDGE);

            for (i = 0; i < pWorld->numAlphaShapes; i++) {
                pWorldShape = &pWorld->pAlphaShapes[i];
                pWorldVis = &pWorldVisArray[pWorldShape->visIdx];

                if (pWorldVis->flags) {
                    pShape = DetailGetShape(pWorldShape->pDetail, pWorldVis->distance);
                    if (pShape) {
                        // bit 31: never drawn, bit 5: is added to the picture
                        if (!(pShape->flags & (1 << 31)) && !(pShape->flags & occlussionflags)) {
                            if (pShape->flags & (1 << 5)) {
                                XBlendFunc(X_BLEND_ADD_ALPHA);
                            } else {
                                XBlendFunc(X_BLEND_ALPHACHANNEL);
                            }

                            if (pShape->pDMAStreamAlpha) {
                                if (pShape->boundingVolume.type == XMD_BV_SPHERE) {
                                    if (!XMDIsVisible(&pShape->pos, pShape->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dist)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                } else {
                                    if (!XMDIsVisibleAABB(&pShape->boundingVolume.data.aabb.min, &pShape->boundingVolume.data.aabb.max, pCameraMat,
                                            pCameraPos)) {
                                        culled = true;
                                    } else {
                                        culled = false;
                                    }
                                }

                                if (!culled) {
                                    // here the first test says whether it has to be clipped, not the shape's own
                                    if (pWorldVis->flags & (1 << 1)) {
                                        XEnable(X_CLIPPING);
                                    } else {
                                        XDisable(X_CLIPPING);
                                    }

                                    // bit 1: is seen from one side only
                                    if (pShape->flags & (1 << 1)) {
                                        XEnable(X_CULL_FACE);
                                    } else {
                                        XDisable(X_CULL_FACE);
                                    }

                                    XMDUploadTextures(pShape);
                                    XMDRenderStreamUnrotated(&pShape->pos, pShape->pDMAStreamAlpha, pShape->numAlphaPolygons);
                                }
                            }
                        }
                    }
                }
            }

            XEnable(X_CLIPPING_FUDGE);
        }
        XTimeBarEnd(6);

        XDisable(X_CULL_FACE);
    }
}
