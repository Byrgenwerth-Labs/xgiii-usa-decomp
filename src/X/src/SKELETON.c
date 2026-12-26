// SKELETON.c -- figures of nodes that hang on each other, each with its shapes: where the nodes are, and the drawing

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "x/inc/xmd.h"
#include "x/inc/xrenderstate.inl"
#include "x/inc/alpha.h"

/*
================
SkeletonCreate

Makes a figure from its definition, with all nodes as they are at rest. Returns NULL when the memory isn't enough
================
*/
sSkeleton *SkeletonCreate(sSkeletonDef *pSkeletonDef)
{
    sSkeleton *pSkeleton = NULL;
    sSkeletonNode *pNodes;
    u32 i;
    sSkeletonNodeDef *pDefNodes; // our name

    if (!MemBlockAllocLo((memHandle *) &pSkeleton, sizeof(sSkeleton) + pSkeletonDef->numNodes * sizeof(sSkeletonNode))) {
        return NULL;
    }

    pSkeleton->flags = pSkeletonDef->flags;
    pSkeleton->numNodes = pSkeletonDef->numNodes;
    pSkeleton->radius = pSkeletonDef->radius;

    for (i = 0; i < 4; i++) {
        pSkeleton->detailDist[i] = pSkeletonDef->detailDist[i];
    }

    pDefNodes = (sSkeletonNodeDef *) (pSkeletonDef + 1);
    pNodes = (sSkeletonNode *) (pSkeleton + 1);
    pSkeleton->pSkelNodes = pNodes;

    for (i = 0; i < pSkeleton->numNodes; i++) {
        pNodes[i].tag = pDefNodes[i].tag;
        pNodes[i].flags = pDefNodes[i].flags;
        pNodes[i].parentIndex = pDefNodes[i].parentIndex;
        pNodes[i].pShapes = pDefNodes[i].pShapes;

        Qtn_SetIdentity(&pNodes[i].localQtn);
        Vec3_Copy(&pNodes[i].localPos, &pDefNodes[i].pos);
        pNodes[i].pLocalMat = NULL;

        Mat33_SetIdentity(&pNodes[i].mat);
        Vec3_Copy(&pNodes[i].pos, &pDefNodes[i].pos);
        Mat33_Copy(&pNodes[i].OriginalMatrix, &pNodes[i].mat);

        pNodes[i].lastUpdated = -1;
    }

    return pSkeleton;
}

/*
================
SkeletonDelete

Frees a figure
================
*/
void SkeletonDelete(sSkeleton **ppSkeleton)
{
    MemBlockFree((memHandle *) ppSkeleton);
}

/*
================
SkeletonFindNodeByTag

The first node with a tag, or NULL
================
*/
sSkeletonNode *SkeletonFindNodeByTag(sSkeleton *pSkeleton, u32 tag)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    u32 i;

    for (i = 0; i < pSkeleton->numNodes; i++) {
        if (pNodes[i].tag == tag) {
            return &pNodes[i];
        }
    }

    return NULL;
}

/*
================
SkeletonNodeLock

Takes a node away from the animation: from now on its matrix comes from pLocalMat, which the caller keeps
================
*/
void SkeletonNodeLock(sSkeletonNode *pNode, sMat33 *pLocalMat)
{
    pNode->flags |= SKELETON_FLAGS_MANUAL_UPDATE;
    pNode->pLocalMat = pLocalMat;
}

/*
================
SkeletonNodeUnlock

Gives a node back to the animation
================
*/
void SkeletonNodeUnlock(sSkeletonNode *pNode)
{
    pNode->flags &= ~SKELETON_FLAGS_MANUAL_UPDATE;
}

/*
================
SkeletonUpdate

Works out where the nodes are, from their own turns and places and those of their parents. A parent stands in front of its children, and node 0, the
root, is moved by the owner. Nodes that are up to date are left alone
================
*/
void SkeletonUpdate(sSkeleton *pSkeleton, tTime time)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    u32 i;

    for (i = 1; i < pSkeleton->numNodes; i++) {
        // the flag is read from the root, so it holds for all nodes
        if (pNodes[i].lastUpdated < time && !(pNodes->flags & SKELETON_FLAGS_NO_AUTO_UPDATE)) {
            s16 parent;

            parent = pNodes[i].parentIndex;

            if (!(pNodes[i].flags & SKELETON_FLAGS_MANUAL_UPDATE)) {
                Qtn_ToMat(&pNodes[i].mat, &pNodes[i].localQtn);
                Mat33_Mul(&pNodes[i].mat, &pNodes[i].mat, &pNodes[parent].mat);
            } else {
                Mat33_Mul(&pNodes[i].mat, pNodes[i].pLocalMat, &pNodes[parent].mat);
            }

            Vec3_MulMat(&pNodes[i].pos, &pNodes[i].localPos, &pNodes[parent].mat);
            Vec3_AddEq(&pNodes[i].pos, &pNodes[parent].pos);

            pNodes[i].lastUpdated = time;
        }
    }
}

/*
================
SkeletonUpdateNode

Works out where one node is, and before that its parents as far up as they need it
================
*/
void SkeletonUpdateNode(sSkeleton *pSkeleton, sSkeletonNode *pNode, tTime time)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    s16 parent = pNode->parentIndex;

    if (pNode->lastUpdated < time) {
        if (parent > 0) {
            SkeletonUpdateNode(pSkeleton, &pNodes[parent], time);
        }

        if (!(pNode->flags & SKELETON_FLAGS_MANUAL_UPDATE)) {
            Qtn_ToMat(&pNode->mat, &pNode->localQtn);
            Mat33_Mul(&pNode->mat, &pNode->mat, &pNodes[parent].mat);
        } else {
            Mat33_Mul(&pNode->mat, pNode->pLocalMat, &pNodes[parent].mat);
        }

        Vec3_MulMat(&pNode->pos, &pNode->localPos, &pNodes[parent].mat);
        Vec3_AddEq(&pNode->pos, &pNodes[parent].pos);

        pNode->lastUpdated = time;
    }
}

/*
================
SkeletonRender

Draws a figure as pCameraMat and pCameraPos see it, after its animations have been brought up to date. How much detail its shapes have depends on
the distance, of which only a quarter counts in replays, demos and the start-up, but it is never more than minLod allows. Behind the last distance
nothing is drawn. Transparent parts go to the alpha list
================
*/
void SkeletonRender(sSkeleton *pSkeleton, sMat33 *pCameraMat, sVec3 *pCameraPos, tTime time, s32 minLod)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    f32 dist;

    if (XMDIsVisible(&pNodes->pos, pSkeleton->radius, pCameraMat, pCameraPos, &dist)) {
        sSkeletonShape *pShapes;
        sXMD *pXMD;
        u32 i;
        u32 node;
        u32 flags;
        u32 detailLevel;

        if (!(pSkeleton->flags & SKELETON_FLAGS_NO_UPDATE)) {
            SkelAnimUpdate(pSkeleton, time);
            SkeletonUpdate(pSkeleton, time);
        }

        dist *= XGetFloat(X_FLOAT_FOV_Z_SCALE);
        if (gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE || gGameVar.gameMode == GAME_MODE_DEMO_ACTIVE
                || gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
            dist *= 0.25f;
        }

        for (detailLevel = 0; detailLevel < 4; detailLevel++) {
            if (dist <= pSkeleton->detailDist[detailLevel]) {
                break;
            }
        }

        if (detailLevel < minLod) {
            detailLevel = minLod;
        }

        if (detailLevel == 4) {
            return;
        }

        for (node = 0; node < pSkeleton->numNodes; node++) {
            pShapes = pNodes[node].pShapes;
            if (pShapes) {
                for (i = 0; i < pShapes->numShapes; i++) {
                    pXMD = pShapes->pDetail[i]->pShape[detailLevel];
                    if (pXMD && !(pNodes[node].flags & SKELETON_FLAGS_NO_RENDER)) {
                        f32 dummyDist;

                        flags = XMDGetVisibility(&pNodes[node].pos, pXMD->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dummyDist);
                        if (flags) {
                            if (pXMD->pDMAStreamSolid) {
                                if (flags & 2) {
                                    XEnable(X_CLIPPING);
                                } else {
                                    XDisable(X_CLIPPING);
                                }

                                if (pXMD->flags & 0x14) {
                                    XEnable(X_LIGHTING);
                                } else {
                                    XDisable(X_LIGHTING);
                                }

                                XMDUploadTextures(pXMD);
                                XMDRenderStream(&pNodes[node].mat, &pNodes[node].pos, pXMD->pDMAStreamSolid, pXMD->numSolidPolygons);
                            }

                            if (pXMD->pDMAStreamAlpha) {
                                if (XIsEnabled(X_IGNORE_NORMALS)) {
                                    AlphaAddShape(pXMD, NULL, &pNodes[node].mat, &pNodes[node].pos, flags | 4, dummyDist);
                                } else {
                                    AlphaAddShape(pXMD, NULL, &pNodes[node].mat, &pNodes[node].pos, flags, dummyDist);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
SkeletonRenderEnv

Draws the shiny shapes of a figure (flag 8) once more, with an environment map. It comes after SkeletonRender, which has put the nodes in their
places. The detail follows from the plain distance here, without what SkeletonRender does to it
================
*/
void SkeletonRenderEnv(sSkeleton *pSkeleton, sSTX *pEnvMap, sMat33 *pCameraMat, sVec3 *pCameraPos, tTime time, s32 minLod)
{
    sSkeletonNode *pNodes = pSkeleton->pSkelNodes;
    f32 dist;

    if (XMDIsVisible(&pNodes->pos, pSkeleton->radius, pCameraMat, pCameraPos, &dist)) {
        sSkeletonShape *pShapes;
        sXMD *pXMD;
        u32 i;
        u32 node;
        u32 flags;
        u32 detailLevel;

        for (detailLevel = 0; detailLevel < 4; detailLevel++) {
            if (dist <= pSkeleton->detailDist[detailLevel]) {
                break;
            }
        }

        if (detailLevel < minLod) {
            detailLevel = minLod;
        }

        if (detailLevel == 4) {
            return;
        }

        for (node = 0; node < pSkeleton->numNodes; node++) {
            pShapes = pNodes[node].pShapes;
            if (pShapes) {
                for (i = 0; i < pShapes->numShapes; i++) {
                    pXMD = pShapes->pDetail[i]->pShape[detailLevel];
                    if (pXMD && !(pNodes[node].flags & SKELETON_FLAGS_NO_RENDER)) {
                        if (pXMD->flags & 8) {
                            f32 dummyDist;

                            flags = XMDGetVisibility(&pNodes[node].pos, pXMD->boundingVolume.data.sphere.radius, pCameraMat, pCameraPos, &dummyDist);
                            if (flags) {
                                if (pXMD->pDMAStreamSolid) {
                                    if (flags & 2) {
                                        XEnable(X_CLIPPING);
                                    } else {
                                        XDisable(X_CLIPPING);
                                    }

                                    XDisable(X_LIGHTING);

                                    XMDRenderStream(&pNodes[node].mat, &pNodes[node].pos, pXMD->pDMAStreamSolid, pXMD->numSolidPolygons);
                                }

                                if (pXMD->pDMAStreamAlpha) {
                                    AlphaAddShape(pXMD, pEnvMap, &pNodes[node].mat, &pNodes[node].pos, flags, dummyDist);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
SkeletonScale

Scales the positions of the nodes in the definition of a figure
================
*/
void SkeletonScale(sSkeletonDef *pSkeletonDef, f32 scale)
{
    sSkeletonNodeDef *pDefNodes = (sSkeletonNodeDef *) (pSkeletonDef + 1); // our name
    u32 i;

    for (i = 0; i < pSkeletonDef->numNodes; i++) {
        Vec3_Scale(&pDefNodes[i].pos, scale);
    }
}

/*
================
SkeletonLookAt

Turns a node towards a point of the world. It stays level: the x axis has no height
================
*/
void SkeletonLookAt(sSkeletonNode *pNode, sVec3 *pPos)
{
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;
    sMat33 result;

    Vec3_Sub(&basisZ, pPos, &pNode->pos);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(&result, &basisX, &basisY, &basisZ);
    Mat33_Mul(&pNode->mat, &pNode->OriginalMatrix, &result);
}
