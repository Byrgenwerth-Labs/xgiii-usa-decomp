// XRENDERSTATE.c -- the render states: their defaults, and the registers of the GS that go with them

#include "common.h"
#include "x/inc/xrenderstate.inl"

/*
================
XRenderStateInit

Sets all states to their defaults
================
*/
void XRenderStateInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->alphaCompFunc = X_COMP_ALWAYS;
    pXClass->alphaCompRef = 63;
    pXClass->depthCompFunc = X_COMP_GEQUAL;
    pXClass->depthMask = 1;
    pXClass->scissorX = 3;
    pXClass->scissorY = 3;
    pXClass->scissorW = 634;
    pXClass->scissorH = 250;
    pXClass->minFilter = X_FILTER_BILINEAR;
    pXClass->maxFilter = X_FILTER_BILINEAR;
    pXClass->clampMode = X_CLAMP_REPEAT;
    pXClass->offsetX = 2048;
    pXClass->offsetY = 2048;
    pXClass->offsetZ = 0.0f;
    pXClass->minZValue = 0;
    pXClass->maxZValue = 0xFFFF;
    pXClass->blendReg = 0x2000000029L;
    pXClass->texGen = X_FAST_MAP;
    pXClass->primOverride = 1;

    pXClass->renderState[X_DEPTH_TEST] = 1;
    pXClass->renderState[X_ALPHA_TEST] = 0;
    pXClass->renderState[X_CULL_FACE] = 0;
    pXClass->renderState[X_TEXTURE_GEN] = 0;
    pXClass->renderState[X_CLIPPING_FUDGE] = 1;
    pXClass->renderState[X_RENDERER_OFF] = 0;
    pXClass->renderState[X_IGNORE_NORMALS] = 0;
    pXClass->renderState[X_DYNAMIC_TEXTURES] = 1;
    pXClass->renderState[X_AUTO_STATIC_TEXTURES] = 0;

    XLight(X_LIGHT_AMBIENT, 0.0f, 1.0f, 0.0f, 128, 128, 128);
    XLight(X_LIGHT0, 0.0f, 1.0f, 0.0f, 128, 128, 128);
    XLight(X_LIGHT1, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    XLight(X_LIGHT2, 0.0f, 1.0f, 0.0f, 0, 0, 0);

    pXClass->dirtyRenderStates = XDIRTY_ALL;
}

/*
================
XRenderStateData

A piece of a DMA list with the registers of the GS that have changed, or NULL
================
*/
u32 *XRenderStateData(void)
{
    sXClass *pXClass = &gXClass;
    s32 size;
    s32 regs;
    u32 *pDmaData;
    u32 *pDmaPtr;
    u64 regdata;

    if (pXClass->dirtyRenderStates == 0) {
        return NULL;
    }

    regs = 0;
    if (pXClass->dirtyRenderStates & XDIRTY_CLAMP) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_TEST) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_SCISSOR) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_FILTER) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_ZBUF) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_TEX0) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_ALPHA) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_TEXA) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & XDIRTY_DITHER) {
        regs += 2;
    }
    size = regs + 2;

    pDmaPtr = pDmaData = XMemAlloc(size * 16);

    *pDmaPtr++ = (size - 1) | 0x60000000;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x11000000;
    *pDmaPtr++ = (size - 1) | 0x50000000;

    *pDmaPtr++ = regs | 0x8000;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    if (pXClass->dirtyRenderStates & XDIRTY_CLAMP) {
        if (pXClass->clampMode == X_CLAMP_CLAMP) {
            regdata = 5;
        } else {
            regdata = 0;
        }
        *pDmaPtr++ = regdata;
        *pDmaPtr++ = 0;
        *pDmaPtr++ = SCE_GS_CLAMP_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_TEST) {
        regdata = 0x10001 | (pXClass->alphaCompRef << 4);
        if (pXClass->renderState[X_ALPHA_TEST]) {
            switch (pXClass->alphaCompFunc) {
            case X_COMP_LESS:
                regdata |= 4;
                break;
            case X_COMP_LEQUAL:
                regdata |= 6;
                break;
            case X_COMP_EQUAL:
                regdata |= 8;
                break;
            case X_COMP_GEQUAL:
                regdata |= 0xA;
                break;
            case X_COMP_GREATER:
                regdata |= 0xC;
                break;
            case X_COMP_NOTEQUAL:
                regdata |= 0xE;
                break;
            case X_COMP_ALWAYS:
                regdata |= 2;
                break;
            }
        } else {
            regdata |= 2;
        }
        if (pXClass->renderState[X_DEPTH_TEST]) {
            switch (pXClass->depthCompFunc) {
            case X_COMP_ALWAYS:
                regdata |= 0x20000;
                break;
            case X_COMP_GEQUAL:
                regdata |= 0x40000;
                break;
            case X_COMP_GREATER:
                regdata |= 0x60000;
                break;
            }
        } else {
            regdata |= 0x20000;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = regdata >> 32;
        *pDmaPtr++ = SCE_GS_TEST_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_SCISSOR) {
        *pDmaPtr++ = pXClass->scissorX | ((pXClass->scissorX + pXClass->scissorW) << 16);
        *pDmaPtr++ = pXClass->scissorY | ((pXClass->scissorY + pXClass->scissorH) << 16);
        *pDmaPtr++ = SCE_GS_SCISSOR_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_ALPHA) {
        *pDmaPtr++ = pXClass->blendReg;
        *pDmaPtr++ = pXClass->blendReg >> 32;
        *pDmaPtr++ = SCE_GS_ALPHA_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_TEXA) {
        *pDmaPtr++ = pXClass->texaReg;
        *pDmaPtr++ = pXClass->texaReg >> 32;
        *pDmaPtr++ = SCE_GS_TEXA;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_TEX0) {
        *pDmaPtr++ = pXClass->tex0ToUse;
        *pDmaPtr++ = pXClass->tex0ToUse >> 32;
        *pDmaPtr++ = SCE_GS_TEX0_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_FILTER) {
        regdata = 0;
        switch (pXClass->maxFilter) {
        case X_FILTER_BILINEAR:
        case X_FILTER_TRILINEAR:
            regdata |= 4;
            break;
        }
        switch (pXClass->minFilter) {
        case X_FILTER_BILINEAR:
            regdata |= 0x40;
            break;
        case X_FILTER_TRILINEAR:
            regdata |= 0x140;
            break;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = regdata >> 32;
        *pDmaPtr++ = SCE_GS_TEX1_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_ZBUF) {
        switch (pXClass->depthBufferFormat) {
        default:
        case X_32BIT:
            regdata = 0;
            break;
        case X_24BIT:
            regdata = 0x1000000;
            break;
        case X_16BIT:
            if (pXClass->frameBufferFormat == X_16BIT) {
                regdata = 0xA000000;
            } else {
                regdata = 0x2000000;
            }
            break;
        }
        regdata |= pXClass->currDepthPointer >> 5;

        *pDmaPtr++ = regdata;
        *pDmaPtr++ = pXClass->depthMask ? 0 : 1;
        *pDmaPtr++ = SCE_GS_ZBUF_1;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & XDIRTY_DITHER) {
        *pDmaPtr++ = 0x71603524;
        *pDmaPtr++ = 0x60712435;
        *pDmaPtr++ = SCE_GS_DIMX;
        *pDmaPtr++ = 0;

        if (pXClass->ps2FrameFormat != SCE_GS_PSMCT16S) {
            *pDmaPtr++ = 0;
        } else {
            *pDmaPtr++ = pXClass->renderState[X_DITHER];
        }
        *pDmaPtr++ = 0;
        *pDmaPtr++ = SCE_GS_DTHE;
        *pDmaPtr++ = 0;
    }

    pXClass->dirtyRenderStates = 0;

    return pDmaData;
}

/*
================
XRenderStateSetupForPipeline

Adds the registers that the vector unit's program for pipelines expects, which draws without the rest of the states
================
*/
void XRenderStateSetupForPipeline(void)
{
    sXClass *pXClass = &gXClass;
    s32 size; // our name
    s32 regs; // our name
    u32 *pDmaData;
    u32 *pDmaPtr;
    u64 regdata;

    regs = 7;
    size = regs + 2;

    pDmaPtr = pDmaData = XMemAlloc(size * 16);

    *pDmaPtr++ = (size - 1) | 0x60000000;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x11000000;
    *pDmaPtr++ = (size - 1) | 0x50000000;

    *pDmaPtr++ = regs | 0x8000;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 5;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_CLAMP_1;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x70403;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_TEST_1;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = (pXClass->videoWidth - 1) << 16;
    *pDmaPtr++ = (pXClass->videoHeight - 1) << 16;
    *pDmaPtr++ = SCE_GS_SCISSOR_1;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 41;
    *pDmaPtr++ = 32;
    *pDmaPtr++ = SCE_GS_ALPHA_1;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x44;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_TEX1_1;
    *pDmaPtr++ = 0;

    switch (pXClass->depthBufferFormat) {
    default:
    case X_32BIT:
        regdata = 0;
        break;
    case X_24BIT:
        regdata = 0x1000000;
        break;
    case X_16BIT:
        if (pXClass->frameBufferFormat == X_16BIT) {
            regdata = 0xA000000;
        } else {
            regdata = 0x2000000;
        }
        break;
    }
    regdata |= pXClass->currDepthPointer >> 5;

    *pDmaPtr++ = regdata;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_ZBUF_1;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 1;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_PRMODECONT;
    *pDmaPtr++ = 0;

    pXClass->dirtyRenderStates = XDIRTY_ALL;

    XDMAAddCall(pDmaData);
}

/*
================
XRenderStateEnvMappingStart

From here on triangles are drawn with what the register PRMODE says, whatever their own list says: with a texture that is added
================
*/
void XRenderStateEnvMappingStart(void)
{
    u32 *pDmaPtr;
    u32 *pDmaData;    // our name

    pDmaData = pDmaPtr = XMemAlloc(4 * 16);

    *pDmaPtr++ = 0x8003;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_PRMODECONT;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x58;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_PRMODE;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 41;
    *pDmaPtr++ = 128;
    *pDmaPtr++ = SCE_GS_ALPHA_1;
    *pDmaPtr++ = 0;

    XDMAAddRefDirect(pDmaData, 4);
}

/*
================
XRenderStateSetFrameBuffer

Sets the picture that is drawn to, with a value for the GS's register FRAME_1
================
*/
void XRenderStateSetFrameBuffer(u64 l)
{
    u32 *pDmaPtr;
    u32 *pDmaData;    // our name

    pDmaData = pDmaPtr = XMemAlloc(2 * 16);

    *pDmaPtr++ = 0x8001;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = l;
    *pDmaPtr++ = l >> 32;
    *pDmaPtr++ = SCE_GS_FRAME_1;
    *pDmaPtr++ = 0;

    XDMAAddRefDirect(pDmaData, 2);
}

/*
================
XRenderStateSetXYOffset

Moves what is drawn, with a value for the GS's register XYOFFSET_1
================
*/
void XRenderStateSetXYOffset(u64 l)
{
    u32 *pDmaPtr;
    u32 *pDmaData;    // our name

    pDmaData = pDmaPtr = XMemAlloc(2 * 16);

    *pDmaPtr++ = 0x8001;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = l;
    *pDmaPtr++ = l >> 32;
    *pDmaPtr++ = SCE_GS_XYOFFSET_1;
    *pDmaPtr++ = 0;

    XDMAAddRefDirect(pDmaData, 2);
}

/*
================
XRenderStateEnvMappingFinish

Ends what XRenderStateEnvMappingStart began: the lists count again, and pixels are blended as XBlendFunc has set it
================
*/
void XRenderStateEnvMappingFinish(void)
{
    sXClass *pXClass = &gXClass;
    u32 *pDmaPtr;
    u32 *pDmaData;    // our name

    pDmaData = pDmaPtr = XMemAlloc(3 * 16);

    *pDmaPtr++ = 0x8002;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 1;
    *pDmaPtr++ = 0;
    *pDmaPtr++ = SCE_GS_PRMODECONT;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = pXClass->blendReg;
    *pDmaPtr++ = pXClass->blendReg >> 32;
    *pDmaPtr++ = SCE_GS_ALPHA_1;
    *pDmaPtr++ = 0;

    XDMAAddRefDirect(pDmaData, 3);
}

/*
================
XCullFace

Does nothing on the PS2
================
*/
void XCullFace(eXCullFace cullFace)
{
}

/*
================
XFrontFace

Does nothing on the PS2
================
*/
void XFrontFace(eXFrontFace frontFace)
{
}

/*
================
XSetRenderTarget

Does nothing
================
*/
void XSetRenderTarget(u32 frameVram, u32 zbufVram, u32 pageWidth)
{
}
