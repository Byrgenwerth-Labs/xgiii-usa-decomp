// COLX.c -- octree world collision: node and polygon lists, ray tests and sphere tests

#include "common.h"
#include "maths/inc/vecmat.h"
#include "colx/inc/colx.h"

int gOTLeafCode = -1;
s32 (*gpFnColX_RayBox[8])() = {
    ColX_RayBoxCP_NNN, ColX_RayBoxCP_NNP, ColX_RayBoxCP_NPN, ColX_RayBoxCP_NPP, ColX_RayBoxCP_PNN,
    ColX_RayBoxCP_PNP, ColX_RayBoxCP_PPN, ColX_RayBoxCP_PPP
};
sPolyList gPolyList2;
sOctree *gpOctTree;
sOTNodeList gNodeList;
sPolyList gPolyList;
sOTNode gDummyNode;

/*
================
ColX_Init

Allocates the lists of nodes and polygons that the tests against the world use
================
*/
void ColX_Init(void)
{
    ColX_AllocNodeList(&gNodeList, 128);
    ColX_ResetNodeList(&gNodeList);

    ColX_AllocPolyList(&gPolyList, 1024);
    ColX_ResetPolyList(&gPolyList);

    ColX_AllocPolyList(&gPolyList2, 1024);
    ColX_ResetPolyList(&gPolyList2);
}

/*
================
ColX_Term

Frees the lists of ColX_Init
================
*/
void ColX_Term(void)
{
    ColX_FreeNodeList(&gNodeList);
    ColX_ResetNodeList(&gNodeList);

    ColX_FreePolyList(&gPolyList);
    ColX_ResetPolyList(&gPolyList);

    ColX_FreePolyList(&gPolyList2);
    ColX_ResetPolyList(&gPolyList2);
}

/*
================
ColX_LvlInit

Empties the list of nodes before a level
================
*/
void ColX_LvlInit(void)
{
    ColX_ResetNodeList(&gNodeList);
}

/*
================
ColX_LvlTerm

Empties the list of nodes after a level
================
*/
void ColX_LvlTerm(void)
{
    ColX_ResetNodeList(&gNodeList);
}

/*
================
BCRConstructDaemon

Called when an octree has been loaded: makes it the current one and turns the offsets in it into pointers
================
*/
void *BCRConstructDaemon(void *pData)
{
    gpOctTree = pData;
    ColX_PointersFixup(pData, (s32) pData + sizeof(sOctree));
    return pData;
}

// a pointer that is a distance from the start of the data in the file: NULL is 0xFFFFFFFF there
#define POINTER_FIXUP(p, delta) \
    if (*(u8 **) &(p) == NULL && (delta) < 0) { \
            *(u8 **) &(p) = (u8 *) 0xFFFFFFFF; \
        } else if (*(u8 **) &(p) == (u8 *) 0xFFFFFFFF && (delta) > 0) { \
            *(u8 **) &(p) = NULL; \
        } else { \
            *(u8 **) &(p) += (delta); \
        }

/*
================
ColX_PointersFixup

Adds delta to every pointer of octree pOT: the file has distances from its start in their place. A NULL
becomes 0xFFFFFFFF if delta is negative, and such a one becomes NULL again if delta is positive
================
*/
void ColX_PointersFixup(sOctree *pOT, s32 delta)
{
    int i;

    POINTER_FIXUP(pOT->pIds, delta);
    POINTER_FIXUP(pOT->pNodes, delta);
    POINTER_FIXUP(pOT->ppNodePointers, delta);
    POINTER_FIXUP(pOT->pPoly, delta);
    POINTER_FIXUP(pOT->pVerts, delta);

    for (i = 0; i < pOT->numNodes; i++) {
        POINTER_FIXUP(pOT->pNodes[i].pParent, delta);
        POINTER_FIXUP(pOT->pNodes[i].ppNode, delta);
    }

    for (i = 0; i < pOT->numPointerNodes; i++) {
        POINTER_FIXUP(pOT->ppNodePointers[i], delta);
    }
}

/*
================
ColX_CandidatePlaneCode

Which three sides of a box a ray can come in through: 1 is added if it runs towards -z, 2 towards -y and 4 towards -x. It is the index into
gpFnColX_RayBox
================
*/
int ColX_CandidatePlaneCode(sP2Ray *pRay)
{
    sVec3 dir;

    Vec3_Sub(&dir, &pRay->e, &pRay->s);

    return (dir.z < 0.0f ? 1 : 0) | (dir.y < 0.0f ? 2 : 0) | (dir.x < 0.0f ? 4 : 0);
}

/*
================
ColX_RayBoxCP_PPP

Tests pRay against the +x, +y and +z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (1 for +x, 5 for +y, 3 for +z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_PPP(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_PX(pRay, pMin, pMax, pPoi)) {
        return 1;
    }
    if (ColX_RayBox_PY(pRay, pMin, pMax, pPoi)) {
        return 5;
    }
    if (ColX_RayBox_PZ(pRay, pMin, pMax, pPoi)) {
        return 3;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_PPN

Tests pRay against the +x, +y and -z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (1 for +x, 5 for +y, 2 for -z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_PPN(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_PX(pRay, pMin, pMax, pPoi)) {
        return 1;
    }
    if (ColX_RayBox_PY(pRay, pMin, pMax, pPoi)) {
        return 5;
    }
    if (ColX_RayBox_NZ(pRay, pMin, pMax, pPoi)) {
        return 2;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_PNP

Tests pRay against the +x, -y and +z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (1 for +x, 4 for -y, 3 for +z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_PNP(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_PX(pRay, pMin, pMax, pPoi)) {
        return 1;
    }
    if (ColX_RayBox_NY(pRay, pMin, pMax, pPoi)) {
        return 4;
    }
    if (ColX_RayBox_PZ(pRay, pMin, pMax, pPoi)) {
        return 3;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_PNN

Tests pRay against the +x, -y and -z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (1 for +x, 4 for -y, 2 for -z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_PNN(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_PX(pRay, pMin, pMax, pPoi)) {
        return 1;
    }
    if (ColX_RayBox_NY(pRay, pMin, pMax, pPoi)) {
        return 4;
    }
    if (ColX_RayBox_NZ(pRay, pMin, pMax, pPoi)) {
        return 2;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_NPP

Tests pRay against the -x, +y and +z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (0 for -x, 5 for +y, 3 for +z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_NPP(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_NX(pRay, pMin, pMax, pPoi)) {
        return 0;
    }
    if (ColX_RayBox_PY(pRay, pMin, pMax, pPoi)) {
        return 5;
    }
    if (ColX_RayBox_PZ(pRay, pMin, pMax, pPoi)) {
        return 3;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_NPN

Tests pRay against the -x, +y and -z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (0 for -x, 5 for +y, 2 for -z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_NPN(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_NX(pRay, pMin, pMax, pPoi)) {
        return 0;
    }
    if (ColX_RayBox_PY(pRay, pMin, pMax, pPoi)) {
        return 5;
    }
    if (ColX_RayBox_NZ(pRay, pMin, pMax, pPoi)) {
        return 2;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_NNP

Tests pRay against the -x, -y and +z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (0 for -x, 4 for -y, 3 for +z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_NNP(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_NX(pRay, pMin, pMax, pPoi)) {
        return 0;
    }
    if (ColX_RayBox_NY(pRay, pMin, pMax, pPoi)) {
        return 4;
    }
    if (ColX_RayBox_PZ(pRay, pMin, pMax, pPoi)) {
        return 3;
    }
    return -1;
}

/*
================
ColX_RayBoxCP_NNN

Tests pRay against the -x, -y and -z candidate faces of [pMin, pMax], writing the intersection to pPoi.
Returns the hit face code (0 for -x, 4 for -y, 2 for -z), or -1 if none is hit
================
*/
s32 ColX_RayBoxCP_NNN(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    if (ColX_RayBox_NX(pRay, pMin, pMax, pPoi)) {
        return 0;
    }
    if (ColX_RayBox_NY(pRay, pMin, pMax, pPoi)) {
        return 4;
    }
    if (ColX_RayBox_NZ(pRay, pMin, pMax, pPoi)) {
        return 2;
    }
    return -1;
}

/*
================
ColX_RayBox_NX

Tests whether pRay intersects the -x face (x = pMin->x) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_NX(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMin->x - pRay->s.x;
    e = pMin->x - pRay->e.x;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.x == 0.0f) {
        return false;
    }

    s /= pRay->dir.x;

    pPoi->y = pRay->s.y + pRay->dir.y * s;
    pPoi->z = pRay->s.z + pRay->dir.z * s;

    if (pPoi->y > pMax->y || pPoi->y < pMin->y || pPoi->z > pMax->z || pPoi->z < pMin->z) {
        return false;
    }

    pPoi->x = pMin->x;
    return true;
}

/*
================
ColX_RayBox_NY

Tests whether pRay intersects the -y face (y = pMin->y) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_NY(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMin->y - pRay->s.y;
    e = pMin->y - pRay->e.y;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.y == 0.0f) {
        return false;
    }

    s /= pRay->dir.y;

    pPoi->x = pRay->s.x + pRay->dir.x * s;
    pPoi->z = pRay->s.z + pRay->dir.z * s;

    if (pPoi->x > pMax->x || pPoi->x < pMin->x || pPoi->z > pMax->z || pPoi->z < pMin->z) {
        return false;
    }

    pPoi->y = pMin->y;
    return true;
}

/*
================
ColX_RayBox_NZ

Tests whether pRay intersects the -z face (z = pMin->z) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_NZ(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMin->z - pRay->s.z;
    e = pMin->z - pRay->e.z;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.z == 0.0f) {
        return false;
    }

    s /= pRay->dir.z;

    pPoi->y = pRay->s.y + pRay->dir.y * s;
    pPoi->x = pRay->s.x + pRay->dir.x * s;

    if (pPoi->y > pMax->y || pPoi->y < pMin->y || pPoi->x > pMax->x || pPoi->x < pMin->x) {
        return false;
    }

    pPoi->z = pMin->z;
    return true;
}

/*
================
ColX_RayBox_PX

Tests whether pRay intersects the +x face (x = pMax->x) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_PX(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMax->x - pRay->s.x;
    e = pMax->x - pRay->e.x;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.x == 0.0f) {
        return false;
    }

    s /= pRay->dir.x;

    pPoi->y = pRay->s.y + pRay->dir.y * s;
    pPoi->z = pRay->s.z + pRay->dir.z * s;

    if (pPoi->y > pMax->y || pPoi->y < pMin->y || pPoi->z > pMax->z || pPoi->z < pMin->z) {
        return false;
    }

    pPoi->x = pMax->x;
    return true;
}

/*
================
ColX_RayBox_PY

Tests whether pRay intersects the +y face (y = pMax->y) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_PY(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMax->y - pRay->s.y;
    e = pMax->y - pRay->e.y;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.y == 0.0f) {
        return false;
    }

    s /= pRay->dir.y;

    pPoi->z = pRay->s.z + pRay->dir.z * s;
    pPoi->x = pRay->s.x + pRay->dir.x * s;

    if (pPoi->z > pMax->z || pPoi->z < pMin->z || pPoi->x > pMax->x || pPoi->x < pMin->x) {
        return false;
    }

    pPoi->y = pMax->y;
    return true;
}

/*
================
ColX_RayBox_PZ

Tests whether pRay intersects the +z face (z = pMax->z) of the box [pMin, pMax], writing the hit point to pPoi and returning true on a hit
================
*/
bool ColX_RayBox_PZ(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    f32 s;
    f32 e;

    s = pMax->z - pRay->s.z;
    e = pMax->z - pRay->e.z;

    if ((s <= 0.0f) != (e > 0.0f)) {
        return false;
    }

    if (pRay->dir.z == 0.0f) {
        return false;
    }

    s /= pRay->dir.z;

    pPoi->y = pRay->s.y + pRay->dir.y * s;
    pPoi->x = pRay->s.x + pRay->dir.x * s;

    if (pPoi->y > pMax->y || pPoi->y < pMin->y || pPoi->x > pMax->x || pPoi->x < pMin->x) {
        return false;
    }

    pPoi->z = pMax->z;
    return true;
}

/*
================
ColX_RayBox

Tests pRay against the candidate faces of the box [pMin, pMax] chosen from the ray's direction, writing the hit point to pPoi.
Returns the face hit (0 and 1 are -x and +x, 2 and 3 -z and +z, 4 and 5 -y and +y), or -1 if it misses
================
*/
s32 ColX_RayBox(sP2Ray *pRay, sVec3 *pMin, sVec3 *pMax, sVec3 *pPoi)
{
    return gpFnColX_RayBox[ColX_CandidatePlaneCode(pRay)](pRay, pMin, pMax, pPoi);
}

/*
================
ColX_CollideAndClipRayToNode

Intersects pRay with the candidate entry faces of pNode and, on a hit, moves pRay->s to the entry point nudged 0.01 units inside the node.
Returns the hit face code (0/1 for -x/+x, 2/3 for -z/+z, 4/5 for -y/+y), or -1 if the ray misses pNode
================
*/
s32 ColX_CollideAndClipRayToNode(sP2Ray *pRay, sOTNode *pNode)
{
    sVec3 poi;
    s32 planeId;

    Vec3_Sub(&pRay->dir, &pRay->e, &pRay->s);

    planeId = ColX_CandidatePlaneCode(pRay);
    planeId = gpFnColX_RayBox[planeId](pRay, &pNode->min, &pNode->max, &poi);

    switch (planeId) {
    case -1:                                                // no face
        break;
    case 0:
        pRay->s.x = pNode->min.x + 0.01f;
        pRay->s.y = poi.y;
        pRay->s.z = poi.z;
        break;
    case 1:
        pRay->s.x = pNode->max.x - 0.01f;
        pRay->s.y = poi.y;
        pRay->s.z = poi.z;
        break;
    case 4:
        pRay->s.x = poi.x;
        pRay->s.y = pNode->min.y + 0.01f;
        pRay->s.z = poi.z;
        break;
    case 5:
        pRay->s.x = poi.x;
        pRay->s.y = pNode->max.y - 0.01f;
        pRay->s.z = poi.z;
        break;
    case 2:
        pRay->s.x = poi.x;
        pRay->s.y = poi.y;
        pRay->s.z = pNode->min.z + 0.01f;
        break;
    case 3:
        pRay->s.x = poi.x;
        pRay->s.y = poi.y;
        pRay->s.z = pNode->max.z - 0.01f;
        break;
    }

    return planeId;
}

/*
================
ColX_AllocNodeList

Allocates space for up to num octree node pointers in pList and resets its count to zero
================
*/
void ColX_AllocNodeList(sOTNodeList *pList, u32 num)
{
    pList->num = 0;
    pList->maxNum = num;
    MemBlockAllocLo((memHandle *) &pList->ppNode, num * sizeof(sOTNode *));
}

/*
================
ColX_FreeNodeList

Frees a list of nodes. num becomes -1
================
*/
void ColX_FreeNodeList(sOTNodeList *pList)
{
    pList->num = -1;
    pList->maxNum = 0;

    if (pList->ppNode) {
        MemBlockFree((memHandle *) &pList->ppNode);
    }
}

/*
================
ColX_ResetNodeList

Resets the count of resident nodes in pList to zero without freeing its buffer
================
*/
void ColX_ResetNodeList(sOTNodeList *pList)
{
    pList->num = 0;
}

/*
================
ColX_AllocPolyList

Allocates space for up to num polygon pointers in pList and resets its count to zero
================
*/
void ColX_AllocPolyList(sPolyList *pList, u32 num)
{
    pList->num = 0;
    pList->maxNum = num;
    MemBlockAllocLo((memHandle *) &pList->ppPoly, num * sizeof(sP2Poly *));
}

/*
================
ColX_FreePolyList

Frees a list of polygons. num becomes -1
================
*/
void ColX_FreePolyList(sPolyList *pList)
{
    pList->num = -1;
    pList->maxNum = 0;

    if (pList->ppPoly) {
        MemBlockFree((memHandle *) &pList->ppPoly);
    }
}

/*
================
ColX_ResetPolyList

Resets the count of polygons in pList to zero without freeing its buffer
================
*/
void ColX_ResetPolyList(sPolyList *pList)
{
    pList->num = 0;
}

/*
================
ColX_AddToResidentNodes

Appends octree node pN to pList
================
*/
void ColX_AddToResidentNodes(sOTNode *pN, sOTNodeList *pList)
{
    pList->ppNode[pList->num++] = pN;
}

/*
================
ColX_BuildApproxResidentPolys

Puts the polygons under pNode whose boxes overlap the box from pMin to pMax into pPolyList, by way of the leaf nodes that overlap it, which go into
pNodeList. A polygon that is in two of them comes twice. Returns their number
================
*/
s32 ColX_BuildApproxResidentPolys(sPolyList *pPolyList, sOTNodeList *pNodeList, sVec3 *pMin, sVec3 *pMax,
        sOTNode *pNode)
{
    sOctree *pOT = gpOctTree;
    sP2Poly *pPolys = pOT->pPoly;
    s32 *pIdsRoot = pOT->pIds;
    sOTNode **ppNode = gNodeList.ppNode;    // that list's, whatever pNodeList is
    sVec3 min = *pMin;
    sVec3 max = *pMax;
    s32 i;
    sVec3 v1;
    sVec3 v2;
    sOTNode *pNode2;
    s32 *pIds;
    s32 j;
    sP2Poly *pP;

    ColX_ResetNodeList(pNodeList);
    ColX_BuildResidentNodes(pNode, pMin, pMax, pNodeList);

    ColX_ResetPolyList(pPolyList);

    i = pNodeList->num;

    while (i--) {
        pNode2 = ppNode[i];
        pIds = &pIdsRoot[pNode2->data.offset];
        j = pNode2->data.numIds;

        while (j--) {
            pP = &pPolys[*pIds++];

            v1.x = pP->min.x - max.x;
            v1.y = pP->min.y - max.y;
            v1.z = pP->min.z - max.z;
            v2.x = min.x - pP->max.x;
            v2.z = min.z - pP->max.z;

            if (min.y > pP->max.y) {
                break;
            }

            if (*(s32 *) &v1.x & 0x80000000 & *(s32 *) &v1.y & *(s32 *) &v1.z & *(s32 *) &v2.x & *(s32 *) &v2.z) {
                pPolyList->ppPoly[pPolyList->num++] = pP;
            }
        }
    }

    return pPolyList->num;
}

/*
================
ColX_BuildApproxResidentPolysFilterBike

The same without the polygons of the kinds 0 and 1, which a bike's hull doesn't collide with
================
*/
s32 ColX_BuildApproxResidentPolysFilterBike(sPolyList *pPolyList, sOTNodeList *pNodeList, sVec3 *pMin, sVec3 *pMax,
        sOTNode *pNode)
{
    sOctree *pOT = gpOctTree;
    sP2Poly *pPolys = pOT->pPoly;
    s32 *pIdsRoot = pOT->pIds;
    sOTNode **ppNode = gNodeList.ppNode;    // that list's, whatever pNodeList is
    sVec3 min = *pMin;
    sVec3 max = *pMax;
    s32 i;
    sP2Poly *pP;
    sOTNode *pNode2;
    s32 *pIds;
    s32 j;
    s32 iv1x;
    s32 iv1y;
    s32 iv1z;
    s32 iv2x;
    s32 iv2z;
    f32 v1x;    // our name
    f32 v1y;    // our name
    f32 v1z;    // our name
    f32 v2x;    // our name
    f32 v2z;    // our name

    ColX_ResetNodeList(pNodeList);
    ColX_BuildResidentNodes(pNode, pMin, pMax, pNodeList);

    ColX_ResetPolyList(pPolyList);

    i = pNodeList->num;

    while (i--) {
        pNode2 = ppNode[i];
        pIds = &pIdsRoot[pNode2->data.offset];
        j = pNode2->data.numIds;

        while (j--) {
            pP = &pPolys[*pIds++];

            if (pP->mat < 2) {
                continue;
            }

            v1x = pP->min.x - max.x;
            v1y = pP->min.y - max.y;
            v1z = pP->min.z - max.z;
            v2x = min.x - pP->max.x;
            v2z = min.z - pP->max.z;

            if (min.y > pP->max.y) {
                break;
            }

            iv1x = *(s32 *) &v1x;
            iv1y = *(s32 *) &v1y;
            iv1z = *(s32 *) &v1z;
            iv2x = *(s32 *) &v2x;
            iv2z = *(s32 *) &v2z;

            if (iv1x & 0x80000000 & iv1y & iv1z & iv2x & iv2z) {
                pPolyList->ppPoly[pPolyList->num++] = pP;
            }
        }
    }

    return pPolyList->num;
}

/*
================
ColX_BuildApproxResidentPolysFromList

Puts those polygons of pPolyListSrc whose boxes overlap the box from pMin to pMax into pPolyListDst. Returns their number
================
*/
s32 ColX_BuildApproxResidentPolysFromList(sPolyList *pPolyListSrc, sPolyList *pPolyListDst, sVec3 *pMin, sVec3 *pMax)
{
    s32 numPolysSrc = pPolyListSrc->num;
    sP2Poly **ppPolyPoolSrc = pPolyListSrc->ppPoly;
    sP2Poly **ppPolyPoolDst = pPolyListDst->ppPoly;
    sP2Poly *pP;

    ColX_ResetPolyList(pPolyListDst);

    while (numPolysSrc--) {
        pP = ppPolyPoolSrc[numPolysSrc];

        if (ColX_ExtentsOverlap(&pP->min, &pP->max, pMin, pMax)) {
            ppPolyPoolDst[pPolyListDst->num++] = pP;
        }
    }

    return pPolyListDst->num;
}

/*
================
ColX_RayBuildExtents

The box around a ray, from its two ends
================
*/
void ColX_RayBuildExtents(sP2Ray *pRay)
{
    if (pRay->s.x < pRay->e.x) {
        pRay->min.x = pRay->s.x;
        pRay->max.x = pRay->e.x;
    } else {
        pRay->min.x = pRay->e.x;
        pRay->max.x = pRay->s.x;
    }

    if (pRay->s.y < pRay->e.y) {
        pRay->min.y = pRay->s.y;
        pRay->max.y = pRay->e.y;
    } else {
        pRay->min.y = pRay->e.y;
        pRay->max.y = pRay->s.y;
    }

    if (pRay->s.z < pRay->e.z) {
        pRay->min.z = pRay->s.z;
        pRay->max.z = pRay->e.z;
    } else {
        pRay->min.z = pRay->e.z;
        pRay->max.z = pRay->s.z;
    }
}

/*
================
ColX_GetSphereVelocityExtents

The box around a sphere on its way in one step, by its velocity
================
*/
void ColX_GetSphereVelocityExtents(sP2Sphere *pS, sVec3 *pMin, sVec3 *pMax)
{
    pMin->x = MIN(pS->p.x + pS->v.x, pS->p.x) - pS->r;
    pMin->y = MIN(pS->p.y + pS->v.y, pS->p.y) - pS->r;
    pMin->z = MIN(pS->p.z + pS->v.z, pS->p.z) - pS->r;

    pMax->x = MAX(pS->p.x + pS->v.x, pS->p.x) + pS->r;
    pMax->y = MAX(pS->p.y + pS->v.y, pS->p.y) + pS->r;
    pMax->z = MAX(pS->p.z + pS->v.z, pS->p.z) + pS->r;
}

/*
================
ColX_GetSphereExtents

The box around a sphere of radius r on its way from pS to pE
================
*/
void ColX_GetSphereExtents(sVec3 *pS, sVec3 *pE, f32 r, sVec3 *pMin, sVec3 *pMax)
{
    pMin->x = MIN(pE->x, pS->x) - r;
    pMin->y = MIN(pE->y, pS->y) - r;
    pMin->z = MIN(pE->z, pS->z) - r;

    pMax->x = MAX(pE->x, pS->x) + r;
    pMax->y = MAX(pE->y, pS->y) + r;
    pMax->z = MAX(pE->z, pS->z) + r;
}

/*
================
ColX_SphereDetectWorld

Whether a moving sphere hits one of the polygons under pNode, with the share of its way in *t and the polygon in *pPoly. Nothing calls it
================
*/
bool ColX_SphereDetectWorld(sP2Sphere *pS, sOTNode *pNode, f32 *t, sP2Poly **pPoly)
{
    sVec3 min;
    sVec3 max;
    sPolyList *pPolyList = &gPolyList2;

    ColX_GetSphereVelocityExtents(pS, &min, &max);
    ColX_BuildApproxResidentPolys(pPolyList, &gNodeList, &min, &max, pNode);
    return ColX_SphereCollideWithPolyList(pS, pPolyList, t, pPoly);
}

/*
================
ColX_SphereCollideWithNodePolys

The same as ColX_SphereCollideWithPolyList for the polygons of one leaf node. Nothing calls it
================
*/
bool ColX_SphereCollideWithNodePolys(sP2Sphere *pS, sOTNode *pNode, f32 *t, sP2Poly **pPoly)
{
    int i = pNode->data.numIds;
    bool bCollided = false;
    sP2Sphere origSphere = *pS;
    sOctree *pOT = gpOctTree;
    s32 *pId = &pOT->pIds[pNode->data.offset];
    sP2Poly *pPolyPool = pOT->pPoly;

    while (i--) {
        sP2Poly *pP = &pPolyPool[*pId++];

        if (ColX_SpherePolyCollide(pS, pP, t)) {
            *pPoly = pP;
            bCollided = true;
            Vec3_Scale(&pS->v, *t);
        }
    }

    pS->v = origSphere.v;
    return bCollided;
}

/*
================
ColX_SphereCollideWithPolyList

Tests moving sphere pS against every polygon in pList. Each hit shortens its way, so that the last one counted is the first on the way.
Returns true with *t and *pPoly set if any polygon was hit. pList->num is -1 afterwards.
BUG: after a second hit *t is the share of the shortened way, and not of the whole
================
*/
bool ColX_SphereCollideWithPolyList(sP2Sphere *pS, sPolyList *pList, f32 *t, sP2Poly **pPoly)
{
    bool bCollided = false;
    sVec3 origV;

    origV = pS->v;

    while (pList->num--) {
        sP2Poly *pP = pList->ppPoly[pList->num];

        if (ColX_SpherePolyCollide(pS, pP, t)) {
            *pPoly = pP;
            bCollided = true;
            Vec3_Scale(&pS->v, *t);
        }
    }

    pS->v = origV;
    return bCollided;
}

/*
================
ColX_BuildResidentNodes

Adds all leaf nodes under pNode that overlap the box from pMin to pMax to pList
================
*/
void ColX_BuildResidentNodes(sOTNode *pNode, sVec3 *pMin, sVec3 *pMax, sOTNodeList *pList)
{
    s32 code;
    s32 numCodes;
    s32 codes[8];

    if (pMin->x > pNode->max.x) {
        return;
    }
    if (pMin->y > pNode->max.y) {
        return;
    }
    if (pMin->z > pNode->max.z) {
        return;
    }
    if (pMax->x < pNode->min.x) {
        return;
    }
    if (pMax->y < pNode->min.y) {
        return;
    }
    if (pMax->z < pNode->min.z) {
        return;
    }

    if (!pNode->ppNode) {
        ColX_AddToResidentNodes(pNode, pList);
        return;
    }

    if (pNode->centre.x >= pMax->x) {
        code = 2;
        numCodes = 4;
    } else if (pNode->centre.x <= pMin->x) {
        code = 1;
        numCodes = 4;
    } else {
        code = 0;
        numCodes = 8;
    }
    if (pNode->centre.y >= pMax->y) {
        code |= 8;
        numCodes >>= 1;
    } else if (pNode->centre.y <= pMin->y) {
        code |= 4;
        numCodes >>= 1;
    }
    if (pNode->centre.z >= pMax->z) {
        code |= 0x20;
        numCodes >>= 1;
    } else if (pNode->centre.z <= pMin->z) {
        code |= 0x10;
        numCodes >>= 1;
    }
    ColX_EquateOutCodeToNodeCode(code, codes);

    do {
        sOTNode *pN = pNode->ppNode[codes[--numCodes]];

        if (pN) {
            ColX_BuildResidentNodesDefinatelyInside(pN, pMin, pMax, pList);
        }
    } while (numCodes);
}

/*
================
ColX_EquateOutCodeToNodeCode

Which of a node's eight children a box can overlap. code has 1 if the box is only on the greater side of the node's centre in x and 2 if it is only
on the lesser one, 4 and 8 the same for y, and 0x10 and 0x20 for z
================
*/
void ColX_EquateOutCodeToNodeCode(s32 code, s32 *codes)
{
    switch (code) {
    case 0:
        codes[0] = 0;
        codes[1] = 1;
        codes[2] = 2;
        codes[3] = 3;
        codes[4] = 4;
        codes[5] = 5;
        codes[6] = 6;
        codes[7] = 7;
        break;
    case 2:
        codes[0] = 4;
        codes[1] = 5;
        codes[2] = 6;
        codes[3] = 7;
        break;
    case 1:
        codes[0] = 0;
        codes[1] = 1;
        codes[2] = 2;
        codes[3] = 3;
        break;
    case 8:
        codes[0] = 2;
        codes[1] = 3;
        codes[2] = 6;
        codes[3] = 7;
        break;
    case 4:
        codes[0] = 0;
        codes[1] = 1;
        codes[2] = 4;
        codes[3] = 5;
        break;
    case 0x20:
        codes[0] = 1;
        codes[1] = 3;
        codes[2] = 5;
        codes[3] = 7;
        break;
    case 0x10:
        codes[0] = 0;
        codes[1] = 2;
        codes[2] = 4;
        codes[3] = 6;
        break;
    case 0x21:
        codes[0] = 1;
        codes[1] = 3;
        break;
    case 0x28:
        codes[0] = 3;
        codes[1] = 7;
        break;
    case 0x11:
        codes[0] = 0;
        codes[1] = 2;
        break;
    case 0x12:
        codes[0] = 4;
        codes[1] = 6;
        break;
    case 0x14:
        codes[0] = 0;
        codes[1] = 4;
        break;
    case 0x18:
        codes[0] = 2;
        codes[1] = 6;
        break;
    case 6:
        codes[0] = 4;
        codes[1] = 5;
        break;
    case 10:
        codes[0] = 6;
        codes[1] = 7;
        break;
    case 5:
        codes[0] = 0;
        codes[1] = 1;
        break;
    case 0x24:
        codes[0] = 1;
        codes[1] = 5;
        break;
    case 0x22:
        codes[0] = 5;
        codes[1] = 7;
        break;
    case 9:
        codes[0] = 2;
        codes[1] = 3;
        break;
    case 0x2A:
        codes[0] = 7;
        break;
    case 0x1A:
        codes[0] = 6;
        break;
    case 0x26:
        codes[0] = 5;
        break;
    case 0x16:
        codes[0] = 4;
        break;
    case 0x29:
        codes[0] = 3;
        break;
    case 0x19:
        codes[0] = 2;
        break;
    case 0x25:
        codes[0] = 1;
        break;
    case 0x15:
        codes[0] = 0;
        break;
    default:
        break;
    }
}

/*
================
ColX_ClipRayToNode

Shortens the ray to where it leaves the node. Returns the side: 0 and 1 are -x and +x, 2 and 3 -z and +z, 4 and 5 -y and +y, and -1 is none
================
*/
int ColX_ClipRayToNode(sP2Ray *pRay, sOTNode *pNode)
{
    int clipCode = -1;
    f32 scale;

    if (pRay->e.x < pNode->min.x && pRay->s.x > pNode->min.x) {
        scale = (pRay->s.x - pNode->min.x) / fabsf(pRay->dir.x);
        Vec3_Scale(&pRay->dir, scale);

        pRay->e.x = pNode->min.x;
        pRay->e.y = pRay->s.y + pRay->dir.y;
        pRay->e.z = pRay->s.z + pRay->dir.z;

        clipCode = 0;
    } else {
        if (pRay->e.x > pNode->max.x && pRay->s.x < pNode->max.x) {
            scale = (pNode->max.x - pRay->s.x) / fabsf(pRay->dir.x);
            Vec3_Scale(&pRay->dir, scale);

            pRay->e.x = pNode->max.x;
            pRay->e.y = pRay->s.y + pRay->dir.y;
            pRay->e.z = pRay->s.z + pRay->dir.z;

            clipCode = 1;
        }
    }

    if (pRay->e.z < pNode->min.z && pRay->s.z > pNode->min.z) {
        scale = (pRay->s.z - pNode->min.z) / fabsf(pRay->dir.z);
        Vec3_Scale(&pRay->dir, scale);

        pRay->e.z = pNode->min.z;
        pRay->e.y = pRay->s.y + pRay->dir.y;
        pRay->e.x = pRay->s.x + pRay->dir.x;

        clipCode = 2;
    } else {
        if (pRay->e.z > pNode->max.z && pRay->s.z < pNode->max.z) {
            scale = (pNode->max.z - pRay->s.z) / fabsf(pRay->dir.z);
            Vec3_Scale(&pRay->dir, scale);

            pRay->e.z = pNode->max.z;
            pRay->e.y = pRay->s.y + pRay->dir.y;
            pRay->e.x = pRay->s.x + pRay->dir.x;

            clipCode = 3;
        }
    }

    if (pRay->e.y < pNode->min.y && pRay->s.y > pNode->min.y) {
        scale = (pRay->s.y - pNode->min.y) / fabsf(pRay->dir.y);
        Vec3_Scale(&pRay->dir, scale);

        pRay->e.y = pNode->min.y;
        pRay->e.z = pRay->s.z + pRay->dir.z;
        pRay->e.x = pRay->s.x + pRay->dir.x;

        clipCode = 4;
    } else {
        if (pRay->e.y > pNode->max.y && pRay->s.y < pNode->max.y) {
            scale = (pNode->max.y - pRay->s.y) / fabsf(pRay->dir.y);
            Vec3_Scale(&pRay->dir, scale);

            pRay->e.y = pNode->max.y;
            pRay->e.z = pRay->s.z + pRay->dir.z;
            pRay->e.x = pRay->s.x + pRay->dir.x;

            clipCode = 5;
        }
    }

    ColX_RayBuildExtents(pRay);

    return clipCode;
}

/*
================
ColX_BuildDummyNode

Fills pDummyNode as an empty leaf node covering the child octant given by code inside pNode
================
*/
void ColX_BuildDummyNode(sOTNode *pDummyNode, sOTNode *pNode, s32 code)
{
    sVec3 nodeDim;

    pDummyNode->ppNode = NULL;
    pDummyNode->data.numIds = 0;

    pDummyNode->pParent = pNode;

    pDummyNode->min = pNode->min;

    switch (code) {
    case 7:
        break;
    case 6:
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 5:
        pDummyNode->min.y = pNode->centre.y;
        break;
    case 4:
        pDummyNode->min.y = pNode->centre.y;
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 3:
        pDummyNode->min.x = pNode->centre.x;
        break;
    case 2:
        pDummyNode->min.x = pNode->centre.x;
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 1:
        pDummyNode->min.x = pNode->centre.x;
        pDummyNode->min.y = pNode->centre.y;
        break;
    case 0:
        pDummyNode->min = pNode->centre;
        break;
    default:
        break;
    }
    Vec3_Sub(&nodeDim, &pNode->max, &pNode->min);
    Vec3_Scale(&nodeDim, 0.5f);
    Vec3_Add(&pDummyNode->max, &pDummyNode->min, &nodeDim);
    Vec3_Scale(&nodeDim, 0.5f);
    Vec3_Add(&pDummyNode->centre, &pDummyNode->min, &nodeDim);
}

/*
================
ColX_FoolProofRayCast

Casts pRay through the octree starting at pNode, stepping across leaf boundaries until a polygon is hit or the ray ends.
Returns the hit polygon with pRay->e clipped to the hit point, or NULL if nothing is hit
================
*/
sP2Poly *ColX_FoolProofRayCast(sP2Ray *pRay, sOTNode *pNode)
{
    sVec3 rayRealEnd = pRay->e;
    s32 clipPlaneCode;
    sP2Poly *pPolyCollided = NULL;
    sOctree *pOT = gpOctTree;
    s32 *pId = pOT->pIds;
    sP2Poly *pPolyPool = pOT->pPoly;

    do {
        pNode = ColX_FindLeaf(&pRay->s, pNode);

        Vec3_Sub(&pRay->dir, &pRay->e, &pRay->s);

        clipPlaneCode = ColX_ClipRayToNode(pRay, pNode);

        pPolyCollided = ColX_RayCollideWithNodePolys(pRay, pNode, pId, pPolyPool);
        if (pPolyCollided) {
            return pPolyCollided;
        } else {
            if (clipPlaneCode >= 0) {
                if (ColX_IsPositionInWorld(&pRay->e)) {
                    pRay->s = pRay->e;
                    pRay->e = rayRealEnd;
                    pNode = ColX_RayTraverseToNextOTNode(pRay, pNode, clipPlaneCode);
                } else {
                    return NULL;
                }
            } else {
                return NULL;
            }
        }
    } while (1);
}

/*
================
ColX_FoolProofRayCastNoRespawn

Casts pRay through the octree starting at pNode, stepping across leaf boundaries until a polygon is hit or the ray ends.
Polygons of kind 4, which destroy a bike that touches them, don't count.
Returns the hit polygon with pRay->e clipped to the hit point, or NULL if nothing is hit
================
*/
sP2Poly *ColX_FoolProofRayCastNoRespawn(sP2Ray *pRay, sOTNode *pNode)
{
    sVec3 rayRealEnd = pRay->e;
    s32 clipPlaneCode;
    sP2Poly *pPolyCollided = NULL;
    sOctree *pOT = gpOctTree;
    s32 *pId = pOT->pIds;
    sP2Poly *pPolyPool = pOT->pPoly;

    do {
        pNode = ColX_FindLeaf(&pRay->s, pNode);

        Vec3_Sub(&pRay->dir, &pRay->e, &pRay->s);

        clipPlaneCode = ColX_ClipRayToNode(pRay, pNode);

        pPolyCollided = ColX_RayCollideWithNodePolysNoRespawn(pRay, pNode, pId, pPolyPool);
        if (pPolyCollided) {
            return pPolyCollided;
        } else {
            if (clipPlaneCode >= 0) {
                if (ColX_IsPositionInWorld(&pRay->e)) {
                    pRay->s = pRay->e;
                    pRay->e = rayRealEnd;
                    pNode = ColX_RayTraverseToNextOTNode(pRay, pNode, clipPlaneCode);
                } else {
                    return NULL;
                }
            } else {
                return NULL;
            }
        }
    } while (1);
}

/*
================
ColX_FoolProofRayCastHandlesOW

Casts pRay through the octree starting at pNode, first clipping its start point into pNode if it begins outside the world bounds.
Returns the hit polygon with pRay->e clipped to the hit point, or NULL if the ray misses the world or hits nothing
================
*/
sP2Poly *ColX_FoolProofRayCastHandlesOW(sP2Ray *pRay, sOTNode *pNode)
{
    Vec3_Sub(&pRay->dir, &pRay->e, &pRay->s);

    if (!ColX_IsPositionInWorld(&pRay->s)) {
        if (ColX_CollideAndClipRayToNode(pRay, pNode) == -1) {
            return NULL;
        }
    }

    return ColX_FoolProofRayCast(pRay, pNode);
}

/*
================
ColX_FoolProofRayCastHandlesOWNoRespawn

Casts pRay through the octree ignoring respawn polygons, first clipping its start point into pNode if it begins outside the world bounds.
Returns the hit polygon with pRay->e clipped to the hit point, or NULL if the ray misses the world or hits nothing
================
*/
sP2Poly *ColX_FoolProofRayCastHandlesOWNoRespawn(sP2Ray *pRay, sOTNode *pNode)
{
    Vec3_Sub(&pRay->dir, &pRay->e, &pRay->s);

    if (!ColX_IsPositionInWorld(&pRay->s)) {
        if (ColX_CollideAndClipRayToNode(pRay, pNode) == -1) {
            return NULL;
        }
    }

    return ColX_FoolProofRayCastNoRespawn(pRay, pNode);
}

/*
================
ColX_RayTraverseToNextOTNode

Steps from pNode across the clipped face given by clipPlaneCode to the neighbouring octree node, building gDummyNode if that octant is empty.
Returns the neighbour node, or the root node if the face lies on the outer world boundary
================
*/
sOTNode *ColX_RayTraverseToNextOTNode(sP2Ray *pRay, sOTNode *pNode, s32 clipPlaneCode)
{
    f32 neg = -1.0f;
    f32 pos = 1.0f;
    s32 code;
    sOTNode *pNewNode;

    do {
        if (pNode->pParent) {
            pNode = pNode->pParent;

            switch (clipPlaneCode) {
            case 0:
                if (fabsf(pNode->centre.x - pRay->s.x) < 0.1f) {
                    f32 y;
                    f32 z;

                    y = pRay->s.y - pNode->centre.y;
                    z = pRay->s.z - pNode->centre.z;
                    code = (z < 0.0f ? 1 : 0) | (y < 0.0f ? 2 : 0) | (neg < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 1:
                if (fabsf(pNode->centre.x - pRay->s.x) < 0.1f) {
                    f32 y;
                    f32 z;

                    y = pRay->s.y - pNode->centre.y;
                    z = pRay->s.z - pNode->centre.z;
                    code = (z < 0.0f ? 1 : 0) | (y < 0.0f ? 2 : 0) | (pos < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 4:
                if (fabsf(pNode->centre.y - pRay->s.y) < 0.1f) {
                    f32 x;
                    f32 z;

                    x = pRay->s.x - pNode->centre.x;
                    z = pRay->s.z - pNode->centre.z;
                    code = (z < 0.0f ? 1 : 0) | (neg < 0.0f ? 2 : 0) | (x < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 5:
                if (fabsf(pNode->centre.y - pRay->s.y) < 0.1f) {
                    f32 x;
                    f32 z;

                    x = pRay->s.x - pNode->centre.x;
                    z = pRay->s.z - pNode->centre.z;
                    code = (z < 0.0f ? 1 : 0) | (pos < 0.0f ? 2 : 0) | (x < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 2:
                if (fabsf(pNode->centre.z - pRay->s.z) < 0.1f) {
                    f32 x;
                    f32 y;

                    x = pRay->s.x - pNode->centre.x;
                    y = pRay->s.y - pNode->centre.y;
                    code = (neg < 0.0f ? 1 : 0) | (y < 0.0f ? 2 : 0) | (x < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 3:
                if (fabsf(pNode->centre.z - pRay->s.z) < 0.1f) {
                    f32 x;
                    f32 y;

                    x = pRay->s.x - pNode->centre.x;
                    y = pRay->s.y - pNode->centre.y;
                    code = (pos < 0.0f ? 1 : 0) | (y < 0.0f ? 2 : 0) | (x < 0.0f ? 4 : 0);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            default:
                break;
            }
        } else {
            return pNode;
        }
    } while (1);
}

/*
================
ColX_InitNode

Clears a node but for pParent. Nothing calls it
================
*/
void ColX_InitNode(sOTNode *pNode)
{
    pNode->ppNode = NULL;
    pNode->data.numIds = 0;
    pNode->data.offset = 0;
    Vec3_Set(&pNode->centre, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pNode->min, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pNode->max, 0.0f, 0.0f, 0.0f);
}

/*
================
ColX_PointInPoly

Whether a point in the plane of a polygon is within its corners. ma is the pair of axes to look along, and the side that the polygon faces
================
*/
bool ColX_PointInPoly(sVec3 *pP, sP2Poly *pPoly)
{
    sVec3 *pVerts = gpOctTree->pVerts;
    sVec3 *pV[4] = {
        &pVerts[pPoly->vId[0]], &pVerts[pPoly->vId[1]], &pVerts[pPoly->vId[2]], &pVerts[pPoly->vId[3]]
    };

    switch (pPoly->ma) {
    case 0:
        if ((pP->x - pV[0]->x) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->x - pV[0]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->x - pV[1]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->x - pV[2]->x) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->x - pV[3]->x) < 0.0f;
        }
        break;
    case 1:
        if ((pP->x - pV[0]->x) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->x - pV[0]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->x - pV[1]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->x - pV[2]->x) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->x - pV[3]->x) > 0.0f;
        }
        break;
    case 2:
        if ((pP->y - pV[0]->y) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->y - pV[0]->y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[1]->y) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->y - pV[1]->y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[2]->y) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->y - pV[2]->y) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->y - pV[3]->y) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->y - pV[3]->y) > 0.0f;
        }
        break;
    case 3:
        if ((pP->y - pV[0]->y) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->y - pV[0]->y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[1]->y) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->y - pV[1]->y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[2]->y) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->y - pV[2]->y) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->y - pV[3]->y) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->y - pV[3]->y) < 0.0f;
        }
        break;
    case 4:
        if ((pP->x - pV[0]->x) * (pV[1]->y - pV[0]->y) - (pP->y - pV[0]->y) * (pV[1]->x - pV[0]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->y - pV[1]->y) - (pP->y - pV[1]->y) * (pV[2]->x - pV[1]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->y - pV[2]->y) - (pP->y - pV[2]->y) * (pV[3]->x - pV[2]->x) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->y - pV[3]->y) - (pP->y - pV[3]->y) * (pV[0]->x - pV[3]->x) > 0.0f;
        }
        break;
    case 5:
        if ((pP->x - pV[0]->x) * (pV[1]->y - pV[0]->y) - (pP->y - pV[0]->y) * (pV[1]->x - pV[0]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->y - pV[1]->y) - (pP->y - pV[1]->y) * (pV[2]->x - pV[1]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->y - pV[2]->y) - (pP->y - pV[2]->y) * (pV[3]->x - pV[2]->x) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->y - pV[3]->y) - (pP->y - pV[3]->y) * (pV[0]->x - pV[3]->x) < 0.0f;
        }
        break;
    default:
        break;
    }
    return true;
}

/*
================
ColX_PointInPolyOld

Tests whether point pP in the plane of legacy polygon pPoly lies inside its edges, projecting onto the axis pair chosen by pPoly->ma
================
*/
bool ColX_PointInPolyOld(sVec3 *pP, sP2PolyOld *pPoly)
{
    sVec3 *pV = pPoly->v;

    switch (pPoly->ma) {
    case 0:
        if ((pP->x - pV[0].x) * (pV[1].z - pV[0].z) - (pP->z - pV[0].z) * (pV[1].x - pV[0].x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1].x) * (pV[2].z - pV[1].z) - (pP->z - pV[1].z) * (pV[2].x - pV[1].x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2].x) * (pV[3].z - pV[2].z) - (pP->z - pV[2].z) * (pV[3].x - pV[2].x) > 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->x - pV[3].x) * (pV[0].z - pV[3].z) - (pP->z - pV[3].z) * (pV[0].x - pV[3].x) < 0.0f;
        }
        break;
    case 1:
        if ((pP->x - pV[0].x) * (pV[1].z - pV[0].z) - (pP->z - pV[0].z) * (pV[1].x - pV[0].x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1].x) * (pV[2].z - pV[1].z) - (pP->z - pV[1].z) * (pV[2].x - pV[1].x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2].x) * (pV[3].z - pV[2].z) - (pP->z - pV[2].z) * (pV[3].x - pV[2].x) < 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->x - pV[3].x) * (pV[0].z - pV[3].z) - (pP->z - pV[3].z) * (pV[0].x - pV[3].x) > 0.0f;
        }
        break;
    case 2:
        if ((pP->y - pV[0].y) * (pV[1].z - pV[0].z) - (pP->z - pV[0].z) * (pV[1].y - pV[0].y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[1].y) * (pV[2].z - pV[1].z) - (pP->z - pV[1].z) * (pV[2].y - pV[1].y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[2].y) * (pV[3].z - pV[2].z) - (pP->z - pV[2].z) * (pV[3].y - pV[2].y) < 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->y - pV[3].y) * (pV[0].z - pV[3].z) - (pP->z - pV[3].z) * (pV[0].y - pV[3].y) > 0.0f;
        }
        break;
    case 3:
        if ((pP->y - pV[0].y) * (pV[1].z - pV[0].z) - (pP->z - pV[0].z) * (pV[1].y - pV[0].y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[1].y) * (pV[2].z - pV[1].z) - (pP->z - pV[1].z) * (pV[2].y - pV[1].y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[2].y) * (pV[3].z - pV[2].z) - (pP->z - pV[2].z) * (pV[3].y - pV[2].y) > 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->y - pV[3].y) * (pV[0].z - pV[3].z) - (pP->z - pV[3].z) * (pV[0].y - pV[3].y) < 0.0f;
        }
        break;
    case 4:
        if ((pP->x - pV[0].x) * (pV[1].y - pV[0].y) - (pP->y - pV[0].y) * (pV[1].x - pV[0].x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1].x) * (pV[2].y - pV[1].y) - (pP->y - pV[1].y) * (pV[2].x - pV[1].x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2].x) * (pV[3].y - pV[2].y) - (pP->y - pV[2].y) * (pV[3].x - pV[2].x) < 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->x - pV[3].x) * (pV[0].y - pV[3].y) - (pP->y - pV[3].y) * (pV[0].x - pV[3].x) > 0.0f;
        }
        break;
    case 5:
        if ((pP->x - pV[0].x) * (pV[1].y - pV[0].y) - (pP->y - pV[0].y) * (pV[1].x - pV[0].x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1].x) * (pV[2].y - pV[1].y) - (pP->y - pV[1].y) * (pV[2].x - pV[1].x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2].x) * (pV[3].y - pV[2].y) - (pP->y - pV[2].y) * (pV[3].x - pV[2].x) > 0.0f) {
            return false;
        }
        if (pPoly->numVerts == 4) {
            return (pP->x - pV[3].x) * (pV[0].y - pV[3].y) - (pP->y - pV[3].y) * (pV[0].x - pV[3].x) < 0.0f;
        }
        break;
    }

    return true;
}

/*
================
ColX_SphereSphereCollide

Tests two moving spheres for overlap or collision during the tick and stores the impact time in *t.
Returns 1 if already overlapping, 2 if they collide in (0, 1], or 0 otherwise
================
*/
bool ColX_SphereSphereCollide(sP2Sphere *pA, sP2Sphere *pB, f32 *t)
{
    sVec3 d;
    f32 rS = pA->r + pB->r;
    sVec3 velA;
    f32 rDiff;
    f32 rA;
    f32 rB;
    f32 t2;

    rS *= rS;

    Vec3_Sub(&d, &pA->p, &pB->p);

    rDiff = Vec3_Dot(&d, &d) - rS;

    if (rDiff < 0.0f) {
        *t = 0.0f;
        return true;
    }

    Vec3_Sub(&velA, &pA->v, &pB->v);

    if (velA.x == 0.0f && velA.y == 0.0f && velA.z == 0.0f) {
        return false;
    }

    rA = Vec3_Dot(&velA, &velA);
    rB = Vec3_Dot(&velA, &d) * -2.0f;

    d.x = rB * rB - rA * 4.0f * rDiff;
    if (d.x < 0.0f) {
        return false;
    }
    d.x = Math_Sqrt(d.x);

    rA = 0.5f / rA;
    t2 = (rB + d.x) * rA;
    rA *= rB - d.x;

    if (t2 > 0.0f && t2 <= 1.0f) {
        if (rA > 0.0f && rA <= t2) {
            *t = rA;
            return 2;
        } else {
            *t = t2;
            return 2;
        }
    } else {
        if (rA > 0.0f && rA <= 1.0f) {
            *t = rA;
            return 2;
        }
    }

    return false;
}

/*
================
ColX_PointDistanceToPlane

Returns the signed distance from pPoint to the plane of pPoly
================
*/
f32 ColX_PointDistanceToPlane(sVec3 *pPoint, sP2Poly *pPoly)
{
    return Vec3_Dot(&pPoly->n, pPoint) + pPoly->d;
}

/*
================
ColX_RayPolyPOP

Where a ray goes through the plane of a polygon. Returns 0 if it doesn't, or if it comes from behind, 1 if the point is in the polygon, with the
share of the way in *t, and 2 if it isn't
================
*/
s32 ColX_RayPolyPOP(sP2Ray *pR, sP2Poly *pP, sVec3 *pPoi, f32 *t)
{
    sVec3 *pV = &gpOctTree->pVerts[pP->vId[0]];
    f32 s = Vec3_Dot(&pR->dir, &pP->n);
    f32 t2;

    if (s >= 0.0f) {
        return 0;
    }

    t2 = (pV->x - pR->s.x) * pP->n.x + (pV->y - pR->s.y) * pP->n.y + (pV->z - pR->s.z) * pP->n.z;

    if (t2 > 0.0f || t2 <= s) {
        return 0;
    }

    t2 /= s;
    pPoi->x = pR->dir.x * t2 + pR->s.x;
    pPoi->y = pR->dir.y * t2 + pR->s.y;
    pPoi->z = pR->dir.z * t2 + pR->s.z;

    if (ColX_PointInPoly(pPoi, pP)) {
        *t = t2;
        return 1;
    }

    return 2;
}

/*
================
ColX_SpherePolyCollideIfInside

Whether a sphere that stands still touches a polygon with its centre above or below it. Nothing calls it
================
*/
bool ColX_SpherePolyCollideIfInside(sP2Sphere *pS, sP2Poly *pP)
{
    f32 pdtp = ColX_PointDistanceToPlane(&pS->p, pP);    // our name

    if (fabsf(pdtp) > pS->r) {
        return false;
    }
    if (ColX_PointInPoly(&pS->p, pP)) {
        return true;
    }
    return false;
}

/*
================
ColX_SpherePolyCollide

Tests moving sphere pS against polygon pP and writes the impact parameter to *t.
Returns true on collision and false otherwise
================
*/
bool ColX_SpherePolyCollide(sP2Sphere *pS, sP2Poly *pP, f32 *t)
{
    sVec3 poi;
    sP2Ray r;
    s32 c;
    f32 pdtp = ColX_PointDistanceToPlane(&pS->p, pP);

    if (-pS->r < pdtp && pdtp < pS->r) {
        r.s.x = pS->p.x - pP->n.x * pdtp;
        r.s.y = pS->p.y - pP->n.y * pdtp;
        r.s.z = pS->p.z - pP->n.z * pdtp;
    } else {
        r.s.x = pS->p.x - pP->n.x * pS->r;
        r.s.y = pS->p.y - pP->n.y * pS->r;
        r.s.z = pS->p.z - pP->n.z * pS->r;
    }

    Vec3_Add(&r.e, &r.s, &pS->v);
    r.dir = pS->v;

    c = ColX_RayPolyPOP(&r, pP, &poi, t);

    if (c == 0) {
        return false;
    } else {
        if (c == 1) {
            return true;
        } else {
            ColX_ClosestPointOnPoly(pP, &r.s, &poi);
            Vec3_Sub(&r.e, &r.s, &pS->v);
            if (ColX_RaySphereCollide(&r, pS, t)) {
                return true;
            } else {
                return false;
            }
        }
    }
}

/*
================
ColX_ClosestPointOnLine

The point of the way from pS to pE that is closest to pP. BUG: between the ends it is always the point one unit from pS, as d has the length 1 and
isn't multiplied by t
================
*/
void ColX_ClosestPointOnLine(sVec3 *pP, sVec3 *pS, sVec3 *pE, sVec3 *pClosest)
{
    sVec3 c;
    sVec3 d;
    f32 t;
    f32 l;

    Vec3_Sub(&c, pP, pS);
    Vec3_Sub(&d, pE, pS);
    l = Math_Sqrt(Vec3_Dot(&d, &d));
    Vec3_Scale(&d, 1.0f / l);

    t = Vec3_Dot(&d, &c);

    if (t < 0.0f) {
        *pClosest = *pS;
    } else {
        if (t > l) {
            *pClosest = *pE;
        } else {
            Vec3_Add(pClosest, pS, &d);
        }
    }
}

/*
================
ColX_ClosestPointOnPoly

Finds the closest point on the edges of pP to pSource and writes it to pClosest
================
*/
void ColX_ClosestPointOnPoly(sP2Poly *pP, sVec3 *pClosest, sVec3 *pSource)
{
    sVec3 p[4];
    sVec3 *pVerts = gpOctTree->pVerts;
    sVec3 *pV[4] = {
        &pVerts[pP->vId[0]], &pVerts[pP->vId[1]], &pVerts[pP->vId[2]], &pVerts[pP->vId[3]]
    };

    ColX_ClosestPointOnLine(pSource, pV[1], pV[0], &p[0]);
    ColX_ClosestPointOnLine(pSource, pV[2], pV[1], &p[1]);

    if (ColX_PolyIsQuad(pP)) {
        ColX_ClosestPointOnLine(pSource, pV[3], pV[2], &p[2]);
        ColX_ClosestPointOnLine(pSource, pV[0], pV[3], &p[3]);

        ColX_Closest4(p, pSource, pClosest);
    } else {
        ColX_ClosestPointOnLine(pSource, pV[0], pV[2], &p[2]);

        ColX_Closest3(p, pSource, pClosest);
    }
}

/*
================
ColX_Closest3

Copies whichever of the three points in pP is closest to pSource into pClosest
================
*/
void ColX_Closest3(sVec3 *pP, sVec3 *pSource, sVec3 *pClosest)
{
    sVec3 t;
    f32 len;
    f32 cLen;
    s32 closest = 0;

    Vec3_Sub(&t, pSource, &pP[0]);
    cLen = Vec3_LenSquared(&t);

    Vec3_Sub(&t, pSource, &pP[1]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 1;
    }

    Vec3_Sub(&t, pSource, &pP[2]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        closest = 2;
    }

    *pClosest = pP[closest];
}

/*
================
ColX_Closest4

Copies whichever of the four points in pP is closest to pSource into pClosest
================
*/
void ColX_Closest4(sVec3 *pP, sVec3 *pSource, sVec3 *pClosest)
{
    sVec3 t;
    f32 len;
    f32 cLen;
    s32 closest = 0;

    Vec3_Sub(&t, pSource, &pP[0]);
    cLen = Vec3_LenSquared(&t);

    Vec3_Sub(&t, pSource, &pP[1]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 1;
    }

    Vec3_Sub(&t, pSource, &pP[2]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 2;
    }

    Vec3_Sub(&t, pSource, &pP[3]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        closest = 3;
    }

    *pClosest = pP[closest];
}

/*
================
ColX_RaySphereCollide

Where a ray first meets a sphere: 2, and the share of its way in *t, or 0 if it doesn't
================
*/
bool ColX_RaySphereCollide(sP2Ray *pR, sP2Sphere *pS, f32 *t)
{
    sVec3 d;
    f32 rA;
    f32 rB;
    f32 t2;

    Vec3_Sub(&d, &pR->s, &pS->p);

    rA = Vec3_Dot(&pR->dir, &pR->dir);
    rB = Vec3_Dot(&pR->dir, &d) * -2.0f;

    d.x = rB * rB - rA * 4.0f * (Vec3_Dot(&d, &d) - pS->r * pS->r);
    if (d.x < 0.0f) {
        return false;
    }
    d.x = Math_Sqrt(d.x);

    rA = 0.5f / rA;
    t2 = (rB + d.x) * rA;
    rA *= rB - d.x;

    if (t2 >= 0.0f && t2 <= 1.0f) {
        if (rA >= 0.0f && rA <= t2) {
            *t = rA;
            return 2;
        } else {
            *t = t2;
            return 2;
        }
    } else {
        if (rA >= 0.0f && rA <= 1.0f) {
            *t = rA;
            return 2;
        }
    }

    return false;
}

/*
================
ColX_RaySphereCollide2

Another test of a ray and a sphere, which nothing calls. BUG: it subtracts v * v where it should add it, and returns the distance as an integer,
while *t isn't set
================
*/
bool ColX_RaySphereCollide2(sP2Ray *pR, sP2Sphere *pS, f32 *t)
{
    sVec3 d;
    sVec3 nd;
    f32 c;    // our name
    f32 val;
    f32 v;

    Vec3_Sub(&d, &pS->p, &pR->s);
    c = Vec3_Len(&d);

    nd = pR->dir;
    Vec3_Normalise(&nd);

    v = Vec3_Dot(&d, &nd);
    val = pS->r * pS->r - c * c - v * v;

    if (val < 0.0f) {
        return false;
    }

    return v - Math_Sqrt(val);
}

/*
================
ColX_PointInSphere

Returns true if pPos lies within or on the surface of the sphere at pSpherePos with radius rad
================
*/
bool ColX_PointInSphere(sVec3 *pPos, sVec3 *pSpherePos, f32 rad)
{
    sVec3 d;

    Vec3_Sub(&d, pPos, pSpherePos);

    return Vec3_LenSquared(&d) <= rad * rad;
}

/*
================
ColX_RayPoly

Tests whether pRay hits pPoly from the front side, writing the plane intersection to pPoi and returning true if inside
================
*/
bool ColX_RayPoly(sP2Ray *pRay, sP2Poly *pPoly, sVec3 *pPoi)
{
    sVec3 *pV = &gpOctTree->pVerts[pPoly->vId[0]];
    f32 s = Vec3_Dot(&pRay->dir, &pPoly->n);

    if (s >= 0.0f) {
        return false;
    }

    {
        f32 t = (pV->x - pRay->s.x) * pPoly->n.x + (pV->y - pRay->s.y) * pPoly->n.y + (pV->z - pRay->s.z) * pPoly->n.z;

        if (t > 0.0f || t <= s) {
            return false;
        }

        t /= s;
        pPoi->x = pRay->dir.x * t + pRay->s.x;
        pPoi->y = pRay->dir.y * t + pRay->s.y;
        pPoi->z = pRay->dir.z * t + pRay->s.z;

        return ColX_PointInPoly(pPoi, pPoly);
    }
}

/*
================
ColX_RayPolyOld

Tests whether pRay intersects the plane of pPoly within the ray's span, writing the hit point to pPoi.
Returns true if the hit point lies inside pPoly and false otherwise
================
*/
bool ColX_RayPolyOld(sP2Ray *pRay, sP2PolyOld *pPoly, sVec3 *pPoi)
{
    sVec3 *pV = &pPoly->v[0];
    f32 s = Vec3_Dot(&pRay->dir, &pPoly->n);

    {
        f32 t = (pV->x - pRay->s.x) * pPoly->n.x + (pV->y - pRay->s.y) * pPoly->n.y
                + (pV->z - pRay->s.z) * pPoly->n.z;

        if (t * s <= 0.0f) {
            return false;
        }

        if (fabsf(t) > fabsf(s)) {
            return false;
        }

        t /= s;
        pPoi->x = pRay->dir.x * t + pRay->s.x;
        pPoi->y = pRay->dir.y * t + pRay->s.y;
        pPoi->z = pRay->dir.z * t + pRay->s.z;

        return ColX_PointInPolyOld(pPoi, pPoly);
    }
}

/*
================
ColX_ReflectRayPoly

Reflects vector pV in place across the plane whose normal is pN
================
*/
void ColX_ReflectRayPoly(sVec3 *pV, sVec3 *pN)
{
    f32 ratio;
    sVec3 result;

    ratio = Vec3_Dot(pV, pN) / Vec3_Dot(pN, pN);
    result = *pN;
    Vec3_Scale(&result, ratio);
    Vec3_Scale(&result, 2.0f);
    Vec3_SubEq(pV, &result);
}

/*
================
ColX_PointWithinExtents

Whether a point is in a box or on its surface
================
*/
bool ColX_PointWithinExtents(sVec3 *pPos, sVec3 *pMin, sVec3 *pMax)
{
    return pPos->x >= pMin->x && pPos->x <= pMax->x && pPos->y >= pMin->y && pPos->y <= pMax->y
            && pPos->z >= pMin->z && pPos->z <= pMax->z;
}

/*
================
ColX_BuildRay

Makes a ray from two points: its direction and the box around it
================
*/
void ColX_BuildRay(sP2Ray *pRay, sVec3 *pStart, sVec3 *pEnd)
{
    pRay->s = *pStart;
    pRay->e = *pEnd;
    Vec3_Sub(&pRay->dir, pEnd, pStart);

    ColX_RayBuildExtents(pRay);
}

/*
================
ColX_StaticSpherePolyCollideAccurate

Whether a sphere that stands still touches a polygon: the sides of the triangle of its first three corners, a ray through the sphere along the
normal, and the first corner. Nothing calls it
================
*/
bool ColX_StaticSpherePolyCollideAccurate(sP2Sphere *pS, sP2Poly *pP)
{
    f32 pdtp = ColX_PointDistanceToPlane(&pS->p, pP);    // our name
    sVec3 *pVerts = gpOctTree->pVerts;

    if (fabsf(pdtp) > pS->r) {
        return false;
    }

    {
        s32 numEdges = 3;
        s32 e;

        for (e = 0; e < numEdges; e++) {
            sP2Ray r;
            f32 t = 1.0f;

            ColX_BuildRay(&r, &pVerts[pP->vId[e]], &pVerts[pP->vId[(e + 1) % numEdges]]);

            if (ColX_RaySphereCollide(&r, pS, &t)) {
                return true;
            }
        }
    }

    {
        sP2Ray r;
        sVec3 poi;

        r.s.x = pS->p.x + pP->n.x * pS->r;
        r.s.y = pS->p.y + pP->n.y * pS->r;
        r.s.z = pS->p.z + pP->n.z * pS->r;

        r.e.x = pS->p.x - pP->n.x * pS->r;
        r.e.y = pS->p.y - pP->n.y * pS->r;
        r.e.z = pS->p.z - pP->n.z * pS->r;

        ColX_BuildRay(&r, &r.s, &r.e);

        if (ColX_RayPoly(&r, pP, &poi)) {
            return true;
        }
    }

    if (ColX_PointInSphere(&pVerts[pP->vId[0]], &pS->p, pS->r)) {
        return true;
    } else {
        return false;
    }
}
