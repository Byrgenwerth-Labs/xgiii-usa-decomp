// XARRAYS.c -- drawing from arrays of positions, colours, normals and texture coordinates

#include "common.h"

/*
================
XArrayInit

Forgets all arrays
================
*/
void XArrayInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->pColorArray = NULL;
    pXClass->colorArrayStride = 0;
    pXClass->pEdgeFlagArray = NULL;
    pXClass->edgeFlagArrayStride = 0;
    pXClass->pNormalArray = NULL;
    pXClass->normalArrayStride = 0;
    pXClass->pTexCoordArray = NULL;
    pXClass->texCoordArrayStride = 0;
    pXClass->pVertexArray = NULL;
    pXClass->vertexArrayStride = 0;
}

/*
================
XVertexPointer

Sets the array of the positions, and the distance in bytes from one to the next. NULL is none
================
*/
void XVertexPointer(f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pVertexArray = pPtr;
        pXClass->vertexArrayStride = stride;
    } else {
        pXClass->pVertexArray = NULL;
        pXClass->vertexArrayStride = 0;
    }
}

/*
================
XColorPointer

The same for the colours
================
*/
void XColorPointer(u8 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pColorArray = pPtr;
        pXClass->colorArrayStride = stride;
    } else {
        pXClass->pColorArray = NULL;
        pXClass->colorArrayStride = 0;
    }
}

/*
================
XTexCoordPointer

The same for the texture coordinates
================
*/
void XTexCoordPointer(f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pTexCoordArray = pPtr;
        pXClass->texCoordArrayStride = stride;
    } else {
        pXClass->pTexCoordArray = NULL;
        pXClass->texCoordArrayStride = 0;
    }
}

/*
================
XNormalPointer

The same for the normals
================
*/
void XNormalPointer(f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pNormalArray = pPtr;
        pXClass->normalArrayStride = stride;
    } else {
        pXClass->pNormalArray = NULL;
        pXClass->normalArrayStride = 0;
    }
}

/*
================
XEdgeFlagPointer

The same for the flags that start a new strip
================
*/
void XEdgeFlagPointer(s8 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pEdgeFlagArray = pPtr;
        pXClass->edgeFlagArrayStride = stride;
    } else {
        pXClass->pEdgeFlagArray = NULL;
        pXClass->edgeFlagArrayStride = 0;
    }
}

/*
================
XDrawArrays

Draws count points from the arrays, starting with first. They go to the vector unit in blocks, each of which begins with the last two points of the
one before, and XRenderObject sends the list
================
*/
void XDrawArrays(eXPrimitive prim, s32 first, s32 count)
{
    sXClass *pXClass = &gXClass;
    f32 *pVertex = pXClass->pVertexArray;
    u8 *pColor = pXClass->pColorArray;
    f32 *pNormal = pXClass->pNormalArray;
    s8 *pEdgeFlag = pXClass->pEdgeFlagArray;
    f32 *pTexCoord = pXClass->pTexCoordArray;
    u32 primInfo;
    u32 primVal;
    u32 vertsPerBlock;
    u32 vertsInBlock;
    u32 numBlocks;    // our name
    u32 currBlock;
    u32 dmaMemSize;
    u32 dmaQWC;
    u32 *pDmaStart;
    u32 *pDmaPtr;
    u32 i;
    s32 setAdc = 0;
    s32 adcCount;
    u32 texCoordVuMem;
    u32 rgbaVuMem;
    u32 normalVuMem;

    if (first) {
        if (pVertex) {
            pVertex = (f32 *) ((u8 *) pVertex + first * pXClass->vertexArrayStride);
        }
        if (pNormal) {
            pNormal = (f32 *) ((u8 *) pNormal + first * pXClass->normalArrayStride);
        }
        if (pTexCoord) {
            pTexCoord = (f32 *) ((u8 *) pTexCoord + first * pXClass->texCoordArrayStride);
        }
        if (pColor) {
            pColor += first * pXClass->colorArrayStride;
        }
        if (pEdgeFlag) {
            pEdgeFlag += first * pXClass->edgeFlagArrayStride;
        }
    }

    if (pXClass->renderState[X_LIGHTING]) {
        vertsPerBlock = 58;
        rgbaVuMem = 0x8040;
        texCoordVuMem = 0x807A;
        normalVuMem = 0x80B4;
    } else {
        vertsPerBlock = 78;
        rgbaVuMem = 0x8054;
        texCoordVuMem = 0x80A2;
        normalVuMem = 0x8000;
    }

    // all blocks but the first bring two points less, as they repeat two
    numBlocks = ((count - 2) + (vertsPerBlock - 3)) / (vertsPerBlock - 2);

    if (pXClass->renderState[X_LIGHTING]) {
        dmaMemSize = 32 + numBlocks * 68 + (count + (numBlocks - 1) * 2) * 44;
    } else {
        dmaMemSize = 32 + numBlocks * 64 + (count + (numBlocks - 1) * 2) * 32;
    }

    dmaMemSize = (dmaMemSize + 15) & 0xFFFFFFF0;
    dmaQWC = dmaMemSize >> 4;

    pDmaStart = XMemAlloc(dmaMemSize);
    pDmaPtr = pDmaStart;

    *pDmaPtr++ = (dmaQWC - 1) | 0x60000000;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x01000404;
    *pDmaPtr++ = 0x20000000;
    *pDmaPtr++ = 0x10101010;
    *pDmaPtr++ = 0x30000000;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = 0;
    *(f32 *) pDmaPtr++ = 1.0f;
    *pDmaPtr++ = 0;

    switch (prim) {
    case X_POINTS:
        adcCount = 1;
        primVal = 0;
        break;
    case X_LINES:
        adcCount = 1;
        primVal = 1;
        break;
    case X_LINELIST:
        adcCount = 1;
        primVal = 2;
        break;
    case X_TRIANGLES:
        adcCount = 2;
        primVal = 3;
        break;
    case X_TRIANGLE_STRIP:
        adcCount = 2;
        primVal = 4;
        break;
    case X_TRIANGLE_FAN:
        adcCount = 2;
        primVal = 5;
        break;
    default:
        adcCount = 0;
        primVal = 9999;
        break;
    }

    primVal |= 0x08;
    if (pXClass->textureSet) {
        primVal |= 0x10;
    }
    if (pXClass->renderState[X_BLEND]) {
        primVal |= 0x40;
    }
    primInfo = (primVal << 15) | 0x30004000;

    if (pXClass->renderState[X_LIGHTING]) {
        for (currBlock = 0; currBlock < numBlocks; currBlock++) {
            if (currBlock + 1 == numBlocks) {
                vertsInBlock = (count - 2) % (vertsPerBlock - 2);
                if (vertsInBlock == 0) {
                    vertsInBlock = vertsPerBlock - 2;
                }
                vertsInBlock += 2;
            } else {
                vertsInBlock = vertsPerBlock;
            }

            *pDmaPtr++ = 0x6C018000;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;

            *pDmaPtr++ = 0x6C018005;

            *pDmaPtr++ = vertsInBlock | 0x8000;
            *pDmaPtr++ = primInfo;
            *pDmaPtr++ = 0x512;
            *pDmaPtr++ = 0;

            // the positions
            *pDmaPtr++ = (vertsInBlock << 16) | 0x68008006;
            for (i = 0; i < vertsInBlock; i++) {
                *(f32 *) pDmaPtr++ = pVertex[0];
                *(f32 *) pDmaPtr++ = pVertex[1];
                *(f32 *) pDmaPtr++ = pVertex[2];
                pVertex = (f32 *) ((u8 *) pVertex + pXClass->vertexArrayStride);
            }

            // the colours
            *pDmaPtr++ = rgbaVuMem | (vertsInBlock << 16) | 0x6E000000;
            for (i = 0; i < vertsInBlock; i++) {
                if (pColor) {
                    *pDmaPtr++ = pColor[0] | (pColor[1] << 8) | (pColor[2] << 16) | (pColor[3] << 24);
                    pColor += pXClass->colorArrayStride;
                } else {
                    *pDmaPtr++ = 0x80808080;
                }
            }

            // the texture coordinates, and in the fourth word whether no triangle is drawn at this point
            *pDmaPtr++ = texCoordVuMem | (vertsInBlock << 16) | 0x6C000000;
            for (i = 0; i < vertsInBlock; i++) {
                if (pEdgeFlag) {
                    if (*pEdgeFlag) {
                        setAdc = adcCount;
                    }
                    pEdgeFlag += pXClass->edgeFlagArrayStride;
                }

                if (pTexCoord) {
                    *(f32 *) pDmaPtr++ = pTexCoord[0];
                    *(f32 *) pDmaPtr++ = pTexCoord[1];
                    *(f32 *) pDmaPtr++ = 1.0f;
                    if (setAdc) {
                        *pDmaPtr++ = 0x3F808000;
                    } else {
                        *pDmaPtr++ = 0;
                    }
                    pTexCoord = (f32 *) ((u8 *) pTexCoord + pXClass->texCoordArrayStride);
                } else {
                    *(f32 *) pDmaPtr++ = 0.0f;
                    *(f32 *) pDmaPtr++ = 0.0f;
                    *(f32 *) pDmaPtr++ = 1.0f;
                    if (setAdc) {
                        *pDmaPtr++ = 0x3F808000;
                    } else {
                        *pDmaPtr++ = 0;
                    }
                }

                if (setAdc) {
                    setAdc--;
                }
            }

            // the normals
            *pDmaPtr++ = normalVuMem | (vertsInBlock << 16) | 0x68000000;
            for (i = 0; i < vertsInBlock; i++) {
                if (pNormal) {
                    *(f32 *) pDmaPtr++ = pNormal[0];
                    *(f32 *) pDmaPtr++ = pNormal[1];
                    *(f32 *) pDmaPtr++ = pNormal[2];
                    pNormal = (f32 *) ((u8 *) pNormal + pXClass->normalArrayStride);
                } else {
                    *pDmaPtr++ = 0;
                    *pDmaPtr++ = 0x3F808000;
                    *pDmaPtr++ = 0;
                }
            }

            *pDmaPtr++ = 0x17000000;

            // back to the two points that the next block repeats
            if (pVertex) {
                pVertex = (f32 *) ((u8 *) pVertex - pXClass->vertexArrayStride * 2);
            }
            if (pNormal) {
                pNormal = (f32 *) ((u8 *) pNormal - pXClass->normalArrayStride * 2);
            }
            if (pTexCoord) {
                pTexCoord = (f32 *) ((u8 *) pTexCoord - pXClass->texCoordArrayStride * 2);
            }
            if (pColor) {
                pColor -= pXClass->colorArrayStride * 2;
            }
            if (pEdgeFlag) {
                pEdgeFlag -= pXClass->edgeFlagArrayStride * 2;
            }
        }
    } else {
        for (currBlock = 0; currBlock < numBlocks; currBlock++) {
            if (currBlock + 1 == numBlocks) {
                vertsInBlock = (count - 2) % (vertsPerBlock - 2);
                if (vertsInBlock == 0) {
                    vertsInBlock = vertsPerBlock - 2;
                }
                vertsInBlock += 2;
            } else {
                vertsInBlock = vertsPerBlock;
            }

            *pDmaPtr++ = 0x6C018000;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;
            *pDmaPtr++ = 0;

            *pDmaPtr++ = 0x6C018005;

            *pDmaPtr++ = vertsInBlock | 0x8000;
            *pDmaPtr++ = primInfo;
            *pDmaPtr++ = 0x512;
            *pDmaPtr++ = 0;

            // the positions
            *pDmaPtr++ = (vertsInBlock << 16) | 0x68008006;
            for (i = 0; i < vertsInBlock; i++) {
                *(f32 *) pDmaPtr++ = pVertex[0];
                *(f32 *) pDmaPtr++ = pVertex[1];
                *(f32 *) pDmaPtr++ = pVertex[2];
                pVertex = (f32 *) ((u8 *) pVertex + pXClass->vertexArrayStride);
            }

            // the colours
            *pDmaPtr++ = rgbaVuMem | (vertsInBlock << 16) | 0x6E000000;
            for (i = 0; i < vertsInBlock; i++) {
                if (pColor) {
                    *pDmaPtr++ = pColor[0] | (pColor[1] << 8) | (pColor[2] << 16) | (pColor[3] << 24);
                    pColor += pXClass->colorArrayStride;
                } else {
                    *pDmaPtr++ = 0x80808080;
                }
            }

            // the texture coordinates, and in the fourth word whether no triangle is drawn at this point
            *pDmaPtr++ = texCoordVuMem | (vertsInBlock << 16) | 0x6C000000;
            for (i = 0; i < vertsInBlock; i++) {
                if (pEdgeFlag) {
                    if (*pEdgeFlag) {
                        setAdc = adcCount;
                    }
                    pEdgeFlag += pXClass->edgeFlagArrayStride;
                }

                if (pTexCoord) {
                    *(f32 *) pDmaPtr++ = pTexCoord[0];
                    *(f32 *) pDmaPtr++ = pTexCoord[1];
                    *(f32 *) pDmaPtr++ = 1.0f;
                    if (setAdc) {
                        *pDmaPtr++ = 0x3F808000;
                    } else {
                        *pDmaPtr++ = 0;
                    }
                    pTexCoord = (f32 *) ((u8 *) pTexCoord + pXClass->texCoordArrayStride);
                } else {
                    *(f32 *) pDmaPtr++ = 0.0f;
                    *(f32 *) pDmaPtr++ = 0.0f;
                    *(f32 *) pDmaPtr++ = 1.0f;
                    if (setAdc) {
                        *pDmaPtr++ = 0x3F808000;
                    } else {
                        *pDmaPtr++ = 0;
                    }
                }

                if (setAdc) {
                    setAdc--;
                }
            }

            *pDmaPtr++ = 0x17000000;

            // back to the two points that the next block repeats
            if (pVertex) {
                pVertex = (f32 *) ((u8 *) pVertex - pXClass->vertexArrayStride * 2);
            }
            if (pNormal) {
                pNormal = (f32 *) ((u8 *) pNormal - pXClass->normalArrayStride * 2);
            }
            if (pTexCoord) {
                pTexCoord = (f32 *) ((u8 *) pTexCoord - pXClass->texCoordArrayStride * 2);
            }
            if (pColor) {
                pColor -= pXClass->colorArrayStride * 2;
            }
            if (pEdgeFlag) {
                pEdgeFlag -= pXClass->edgeFlagArrayStride * 2;
            }
        }
    }

    while (pDmaPtr < (u32 *) ((u8 *) pDmaStart + dmaMemSize)) {
        *pDmaPtr++ = 0;
    }

    XRenderObject(pDmaStart);
}
