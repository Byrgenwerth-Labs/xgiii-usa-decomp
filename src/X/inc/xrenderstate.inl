// xrenderstate.inl -- the short functions that set a render state. What is set is sent with the next picture

#ifndef XRENDERSTATE_INL
#define XRENDERSTATE_INL

/*
================
XEnable

Turns a state on
================
*/
static inline void XEnable(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    pXClass->renderState[rs] = 1;

    switch (rs) {
    case X_ALPHA_TEST:
    case X_DEPTH_TEST:
        pXClass->dirtyRenderStates |= XDIRTY_TEST;
        break;
    case X_DITHER:
        pXClass->dirtyRenderStates |= XDIRTY_DITHER;
        break;
    default:
        break;
    }
}

/*
================
XDisable

Turns a state off
================
*/
static inline void XDisable(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    pXClass->renderState[rs] = 0;

    switch (rs) {
    case X_ALPHA_TEST:
    case X_DEPTH_TEST:
        pXClass->dirtyRenderStates |= XDIRTY_TEST;
        break;
    case X_DITHER:
        pXClass->dirtyRenderStates |= XDIRTY_DITHER;
        break;
    default:
        break;
    }
}

/*
================
XIsEnabled

Whether a state is on
================
*/
static inline s32 XIsEnabled(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    return pXClass->renderState[rs];
}

/*
================
XGetInteger

A value of the library that is a whole number
================
*/
static inline s32 XGetInteger(eXGetInteger gi)
{
    sXClass *pXClass = &gXClass;

    switch (gi) {
    case X_INTEGER_FIELD:
        return pXClass->field;
    case X_INTEGER_FRAME_NUMBER:
        return pXClass->frameNumber;
    case X_INTEGER_WIDTH:
        return pXClass->videoWidth;
    case X_INTEGER_HEIGHT:
        return pXClass->videoHeight;
    case X_INTEGER_PS2_FRAMEFORMAT:
        return pXClass->ps2FrameFormat;
    case X_INTEGER_PS2_DEPTHPOINTER:
        return pXClass->currDepthPointer;
    case X_INTEGER_PS2_FRAMEPOINTER0:
        return 0;
    case X_INTEGER_PS2_FRAMEPOINTER1:
        return pXClass->currDepthPointer / 2;
    case X_INTEGER_HIGHRES:
        return !pXClass->interlace;
    default:
        return 0;
    }
}

/*
================
XGetFloat

A value of the library that is a float
================
*/
static inline f32 XGetFloat(eXGetFloat gf)
{
    sXClass *pXClass = &gXClass;

    switch (gf) {
    case X_FLOAT_FOV:
        return pXClass->fov;
    case X_FLOAT_ASPECT_RATIO:
        return pXClass->aspect;
    case X_FLOAT_FOV_Z_SCALE:
        return pXClass->fovZScale;
    default:
        return 0.0f;
    }
}

/*
================
XAlphaFunc

Sets the alpha test: how the alpha of a pixel must compare with ref
================
*/
static inline void XAlphaFunc(eXCompFunc func, u32 ref)
{
    sXClass *pXClass = &gXClass;

    pXClass->alphaCompFunc = func;
    pXClass->alphaCompRef = ref;
    pXClass->dirtyRenderStates |= XDIRTY_TEST;
}

/*
================
XBlendFunc

Sets how a pixel is blended with the one that is there
================
*/
static inline void XBlendFunc(eXBlendFunc func)
{
    sXClass *pXClass = &gXClass;

    switch (func) {
    case X_BLEND_MODULATE:
        pXClass->blendReg = 5;
        break;
    case X_BLEND_ADDITIVE:
        pXClass->blendReg = 0x8000000029L;
        break;
    case X_BLEND_ADD_ALPHA:
        pXClass->blendReg = 0x48;
        break;
    case X_BLEND_SUBTRACTIVE:
        pXClass->blendReg = 0x80000000A1L;
        break;
    case X_BLEND_ALPHACHANNEL:
        pXClass->blendReg = 0x8000000044L;
        break;
    case X_BLEND_HALF:
        pXClass->blendReg = 0x4000000064L;
        break;
    case X_BLEND_SMALL:
        pXClass->blendReg = 0xC00000064L;
        break;
    default:
        break;
    }

    pXClass->dirtyRenderStates |= XDIRTY_ALPHA;
}

/*
================
XDepthMask

Sets whether the depth is written
================
*/
static inline void XDepthMask(s32 flag)
{
    sXClass *pXClass = &gXClass;

    pXClass->depthMask = flag;
    pXClass->dirtyRenderStates |= XDIRTY_ZBUF;
}

/*
================
XTexAlpha

Sets the alpha of texture colours that have only one bit for it, or none: 0 without the bit, 128 with it
================
*/
static inline void XTexAlpha(void) // our name
{
    sXClass *pXClass = &gXClass;

    pXClass->texaReg = 0x8000000000L;
    pXClass->dirtyRenderStates |= XDIRTY_TEXA;
}

/*
================
XSetTexture

Sets the texture and loads it to the video memory. NULL is none
================
*/
static inline void XSetTexture(sTexMgr *pTexture)
{
    sXClass *pXClass = &gXClass;

    if (!pTexture) {
        pXClass->textureSet = 0;
        return;
    }

    XTexEnsureResident((sSTX *) pTexture, NULL);
    XTexFlush();
    pXClass->textureSet = 1;
    pXClass->tex0ToUse = pTexture->tex0_1;
    pXClass->dirtyRenderStates |= XDIRTY_TEX0;
}

/*
================
XScissor

Sets the part of the picture that is drawn to. Between the fields of an interlaced picture it is half as high
================
*/
static inline void XScissor(s32 x, s32 y, s32 width, s32 height)
{
    sXClass *pXClass = &gXClass;

    pXClass->scissorX = x;
    pXClass->scissorY = y;
    pXClass->scissorW = width;
    if (pXClass->interlace) {
        pXClass->scissorH = height;
    } else {
        pXClass->scissorH = height * 2;
    }
    pXClass->dirtyRenderStates |= XDIRTY_SCISSOR;
}

/*
================
XDrawOffset

Moves all that is drawn
================
*/
static inline void XDrawOffset(s32 x, s32 y)
{
    sXClass *pXClass = &gXClass;

    pXClass->offsetX = x + 2048;
    if (pXClass->interlace) {
        pXClass->offsetY = y + 2048;
    } else {
        pXClass->offsetY = y * 2.0f + 2048.0f;
    }

    XReCalcProjMatrices();

    gScreenData.xOffset = pXClass->offsetX;
    gScreenData.yOffset = pXClass->offsetY;
    if (XDMAIsLoaded(gPipe_VUProg)) {
        XResetPipeline();
    }
}

/*
================
XDepthOffset

Moves the depth of all that is drawn, for things that lie on others
================
*/
static inline void XDepthOffset(f32 offset)
{
    sXClass *pXClass = &gXClass;

    pXClass->offsetZ = offset;
}

/*
================
XDepthRange

Sets which part of the depth buffer is used, from 0 to 1
================
*/
static inline void XDepthRange(f32 znear, f32 zfar)
{
    sXClass *pXClass = &gXClass;
    f32 zmax;

    switch (pXClass->depthBufferFormat) {
    case X_32BIT:
        zmax = 4294967295.0f;
        break;
    case X_24BIT:
        zmax = 16777215.0f;
        break;
    case X_16BIT:
        zmax = 65535.0f;
        break;
    default:
        zmax = 0.0f;
        break;
    }
    pXClass->minZValue = (znear * zmax);
    pXClass->maxZValue = (zfar * zmax);

    XReCalcProjMatrices();
}

/*
================
XLight

Sets a light: its direction and its colour, where 128 is the full brightness. The first one is the light from everywhere
================
*/
static inline void XLight(eXLight light, f32 nx, f32 ny, f32 nz, u8 r, u8 g, u8 b)
{
    sXClass *pXClass = &gXClass;

    pXClass->lights[light].direction[0] = nx;
    pXClass->lights[light].direction[1] = ny;
    pXClass->lights[light].direction[2] = nz;
    pXClass->lights[light].direction[3] = 0.0f;

    pXClass->lights[light].color[0] = r / 128.0f;
    pXClass->lights[light].color[1] = g / 128.0f;
    pXClass->lights[light].color[2] = b / 128.0f;
    if (light == X_LIGHT_AMBIENT) {
        pXClass->lights[light].color[3] = 0.0f;
    } else {
        pXClass->lights[light].color[3] = 1.0f;
    }
}

/*
================
XTexGen

Sets how the texture coordinates are made when X_TEXTURE_GEN is on
================
*/
static inline void XTexGen(eXTexGen mode)
{
    sXClass *pXClass = &gXClass;

    pXClass->texGen = mode;
}

/*
================
XTimeBarStart

Starts to measure the time of one part of the picture. Does nothing in this version. The calls stand where the original has them, but the numbers of
the bars are ours
================
*/
static inline void XTimeBarStart(u32 bar)
{
}

/*
================
XTimeBarEnd

Ends what XTimeBarStart started. Does nothing in this version
================
*/
static inline void XTimeBarEnd(u32 bar)
{
}

#endif
