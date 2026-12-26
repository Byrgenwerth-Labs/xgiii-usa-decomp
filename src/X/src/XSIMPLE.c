// XSIMPLE.c -- drawing point by point

#include "common.h"

static sXSimpleClass gXSimpleClass = { 0 };

static void XSimpleFlush(void);

/*
================
XBegin

Starts to draw such primitives
================
*/
void XBegin(eXPrimitive prim)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.colour = 0x80808080;
    pXSimple->VertexData.normal.x = 0.0f;
    pXSimple->VertexData.normal.y = 1.0f;
    pXSimple->VertexData.normal.z = 0.0f;
    pXSimple->VertexData.pos.x = 0.0f;
    pXSimple->VertexData.pos.y = 0.0f;
    pXSimple->VertexData.pos.z = 0.0f;
    pXSimple->VertexData.texcoord.x = 0.0f;
    pXSimple->VertexData.texcoord.y = 0.0f;
    pXSimple->VertexData.edgeFlag = 0;

    pXSimple->mode = 1;
    pXSimple->prim = prim;
    pXSimple->index = 0;
}

/*
================
XSimpleFlush

Draws the points that were collected, with arrays that point into the list. The arrays of the caller are put back
================
*/
static void XSimpleFlush(void)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;
    sXClass *pXClass = &gXClass;
    f32 *pOldVertexPtr;
    f32 *pOldNormalPtr;
    u8 *pOldColorPtr;
    s8 *pOldEdgeFlagPtr;
    f32 *pOldTexCoordPtr;
    u32 oldVertexStride;
    u32 oldNormalStride;
    u32 oldColorStride;
    u32 oldEdgeFlagStride;
    u32 oldTexCoordStride;

    pOldVertexPtr = pXClass->pVertexArray;
    pOldNormalPtr = pXClass->pNormalArray;
    pOldColorPtr = pXClass->pColorArray;
    pOldEdgeFlagPtr = pXClass->pEdgeFlagArray;
    pOldTexCoordPtr = pXClass->pTexCoordArray;

    oldVertexStride = pXClass->vertexArrayStride;
    oldNormalStride = pXClass->normalArrayStride;
    oldColorStride = pXClass->colorArrayStride;
    oldEdgeFlagStride = pXClass->edgeFlagArrayStride;
    oldTexCoordStride = pXClass->texCoordArrayStride;

    pXClass->pVertexArray = &pXSimple->VertexList[0].pos.x;
    pXClass->pNormalArray = &pXSimple->VertexList[0].normal.x;
    pXClass->pColorArray = (u8 *) &pXSimple->VertexList[0].colour;
    pXClass->pEdgeFlagArray = &pXSimple->VertexList[0].edgeFlag;
    pXClass->pTexCoordArray = &pXSimple->VertexList[0].texcoord.x;

    pXClass->vertexArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->normalArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->colorArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->edgeFlagArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->texCoordArrayStride = sizeof(pXSimple->VertexList[0]);

    XDrawArrays(pXSimple->prim, 0, pXSimple->index);

    pXClass->pVertexArray = pOldVertexPtr;
    pXClass->pNormalArray = pOldNormalPtr;
    pXClass->pColorArray = pOldColorPtr;
    pXClass->pEdgeFlagArray = pOldEdgeFlagPtr;
    pXClass->pTexCoordArray = pOldTexCoordPtr;

    pXClass->vertexArrayStride = oldVertexStride;
    pXClass->normalArrayStride = oldNormalStride;
    pXClass->colorArrayStride = oldColorStride;
    pXClass->edgeFlagArrayStride = oldEdgeFlagStride;
    pXClass->texCoordArrayStride = oldTexCoordStride;

    pXSimple->index = 0;
}

/*
================
XColor

The colour of the points that follow
================
*/
void XColor(u8 r, u8 g, u8 b, u8 a)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.colour = r | (g << 8) | (b << 16) | (a << 24);
}

/*
================
XTexCoord

The texture coordinates of the points that follow
================
*/
void XTexCoord(f32 u, f32 v)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.texcoord.x = u;
    pXSimple->VertexData.texcoord.y = v;
}

/*
================
XNormal

The normal of the points that follow
================
*/
void XNormal(f32 nx, f32 ny, f32 nz)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.normal.x = nx;
    pXSimple->VertexData.normal.y = ny;
    pXSimple->VertexData.normal.z = nz;
}

/*
================
XEdgeFlag

The flag for the edges of the points that follow
================
*/
void XEdgeFlag(s32 flag)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.edgeFlag = flag;
}

/*
================
XVertex

Adds a point, with the colour, the normal and the rest that were set last. What is there is drawn when the list is full
================
*/
void XVertex(f32 x, f32 y, f32 z)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    if (pXSimple->index >= 64) {
        XSimpleFlush();
    }

    pXSimple->VertexData.pos.x = x;
    pXSimple->VertexData.pos.y = y;
    pXSimple->VertexData.pos.z = z;

    memcpy(&pXSimple->VertexList[pXSimple->index], &pXSimple->VertexData, sizeof(pXSimple->VertexData));
    pXSimple->index++;
}

/*
================
XEnd

Draws what is left. The test is always true, as index is never negative
================
*/
void XEnd(void)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    if (pXSimple->index >= 0) {
        XSimpleFlush();
    }

    pXSimple->mode = 0;
}
