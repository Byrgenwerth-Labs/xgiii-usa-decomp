// RDRSTATE.c -- the drawing settings for the renderer of RDR.c, in blocks, and the packets that send them to the graphics synthesizer (GS)

#include "common.h"

static sRdrStateDmaBlock *g_RdrStateDmaBlocks = NULL;
static int g_RdrStateCurrBlock = 0;
static sRdrStateBlock g_RdrStateOfHardware;
static sRdrStateBlock g_RdrDefaultRenderState;
u64 gRdrStateScissorOverride;

/*
================
RdrState_Init

Makes the ring of 256 packets, with all in them that stays the same, and the settings that are the default. What the hardware has is unknown at this
time
================
*/
void RdrState_Init(void)
{
    int i;

    MemBlockAllocLo((memHandle *) &g_RdrStateDmaBlocks, 256 * sizeof(sRdrStateDmaBlock));

    g_RdrStateOfHardware.alpha = -1;
    g_RdrStateOfHardware.clamp = -1;
    g_RdrStateOfHardware.scissor = -1;
    g_RdrStateOfHardware.test = -1;
    g_RdrStateOfHardware.zbuf = -1;
    g_RdrStateOfHardware.pabe = -1;

    for (i = 0; i < 256; i++) {
        g_RdrStateDmaBlocks[i].dmaHeader = 0x60000008; // return, 8 quadwords
        g_RdrStateDmaBlocks[i].vifStcol = 0x01000404;
        g_RdrStateDmaBlocks[i].vifUnpack = 0x6C078000;
        g_RdrStateDmaBlocks[i].gifHeaderL = SCE_GIF_SET_TAG(6, 1, 0, 0, 0, 1);
        g_RdrStateDmaBlocks[i].gifHeaderH = 0xE; // pairs of a value and the number of its register
        g_RdrStateDmaBlocks[i].vifMscal = ((u32) gRdrUpdateDirect >> 3) | 0x14000000;
        g_RdrStateDmaBlocks[i].vifFlusha = 0x13000000;
        g_RdrStateDmaBlocks[i].zeroPadding1 = 0;
    }

    RdrState_SetStateBlockToDefaults(&g_RdrDefaultRenderState);
    gRdrStateScissorOverride = (u64) 3 | ((u64) 637 << 16) | ((u64) 3 << 32) | ((u64) 253 << 48);
}

/*
================
RdrState_SetAlphaBlending

How a transparent pixel is mixed: (A - B) * C + D. A, B, C and D are the GS's numbers for the sources, fixedAlpha a factor that C can choose
================
*/
void RdrState_SetAlphaBlending(sRdrStateBlock *block, u32 A, u32 B, u32 C, u32 D, u8 fixedAlpha)
{
    block->alpha = (A | (B << 2) | (C << 4) | (D << 6)) | ((u64) fixedAlpha << 32);
}

/*
================
RdrState_SetAlphaTestEnable

Turns the test of a pixel's alpha on or off: func compares it with ref, fail says what is still written when the test fails
================
*/
void RdrState_SetAlphaTestEnable(sRdrStateBlock *block, u32 enable, u32 func, u32 fail, u8 ref)
{
    block->test &= ~0x3FFFUL;

    if (enable) {
        block->test |= 1;
        block->test |= func << 1;
        block->test |= fail << 12;
        block->test |= (u64) ref << 4;
    }
}

/*
================
RdrState_SetZTestEnable

Turns the test of the depth on or off. The GS doesn't allow it to be off, so then each pixel passes
================
*/
void RdrState_SetZTestEnable(sRdrStateBlock *block, u32 enable, u32 func)
{
    block->test &= ~0x70000UL;

    if (enable) {
        block->test |= 1 << 16;
        block->test |= func << 17;
    } else {
        block->test |= 1 << 16;
        block->test |= 1 << 17;
    }
}

/*
================
RdrState_SetTextureClamp

Whether a texture repeats, in both directions
================
*/
void RdrState_SetTextureClamp(sRdrStateBlock *block, u32 clampMode)
{
    block->clamp = clampMode;
}

/*
================
RdrState_SetScissor

Sets the part of the picture that is drawn to. Without a block it sets the one that all packets take, whatever their block says
================
*/
void RdrState_SetScissor(sRdrStateBlock *block, u32 x1, u32 y1, u32 x2, u32 y2)
{
    if (block) {
        block->scissor = (x1 | (x2 << 16)) | ((u64) y1 << 32) | ((u64) y2 << 48);
    } else {
        gRdrStateScissorOverride = (x1 | (x2 << 16)) | ((u64) y1 << 32) | ((u64) y2 << 48);
    }
}

/*
================
RdrState_SetZBufferWriteEnable

Whether the depth of a pixel is written
================
*/
void RdrState_SetZBufferWriteEnable(sRdrStateBlock *block, u32 enable)
{
    block->zbuf &= ~(1UL << 32);

    if (!enable) {
        block->zbuf |= 1UL << 32;
    }
}

/*
================
RdrState_SetPixelAlphaBlendControlEnable

Whether each pixel says with the top bit of its alpha if it is mixed
================
*/
void RdrState_SetPixelAlphaBlendControlEnable(sRdrStateBlock *block, u32 enable)
{
    block->pabe = enable;
}

/*
================
RdrState_SetStateBlockToDefaults

The settings for solid shapes: mixed by the alpha of the source, no alpha test, only what is nearer is drawn, in all of the picture but its edge
================
*/
void RdrState_SetStateBlockToDefaults(sRdrStateBlock *block)
{
    block->alpha = 0 | (1 << 2) | (0 << 4) | (1 << 6);
    block->clamp = 0;
    block->scissor = (u64) 3 | ((u64) 637 << 16) | ((u64) 3 << 32) | ((u64) 253 << 48);
    block->test = 0x702F6;
    block->zbuf = 0x10000A0; // 24 bits, written
    block->pabe = 0;
}

/*
================
RdrState_ApplyDefaultStateBlock

Sends the default settings
================
*/
void RdrState_ApplyDefaultStateBlock(void)
{
    RdrState_ForceApplyStateBlock(&g_RdrDefaultRenderState);
}

/*
================
RdrState_ApplyStateBlock

Sends settings, also when the hardware has them already
================
*/
void RdrState_ApplyStateBlock(sRdrStateBlock *block)
{
    RdrState_ForceApplyStateBlock(block);
}

/*
================
RdrState_ForceApplyStateBlock

Puts settings into the next packet of the ring and adds it to the list of this frame. The program that vector unit 1 has passes them on; if it has
neither of the two that can, the one for shapes is loaded
================
*/
void RdrState_ForceApplyStateBlock(sRdrStateBlock *block)
{
    sRdrStateDmaBlock *pDmaBlock;

    pDmaBlock = &g_RdrStateDmaBlocks[g_RdrStateCurrBlock++];
    if (g_RdrStateCurrBlock >= 256) {
        g_RdrStateCurrBlock = 0;
    }

    pDmaBlock->reg1_value = block->alpha;
    pDmaBlock->reg1_register = SCE_GS_ALPHA_1;

    pDmaBlock->reg2_value = block->clamp;
    pDmaBlock->reg2_register = SCE_GS_CLAMP_1;

    pDmaBlock->reg3_value = gRdrStateScissorOverride;
    pDmaBlock->reg3_register = SCE_GS_SCISSOR_1;

    pDmaBlock->reg4_value = block->test;
    pDmaBlock->reg4_register = SCE_GS_TEST_1;

    pDmaBlock->reg5_value = block->zbuf;
    pDmaBlock->reg5_register = SCE_GS_ZBUF_1;

    pDmaBlock->reg6_value = block->pabe;
    pDmaBlock->reg6_register = SCE_GS_PABE_1;

    if (Rdr_WhichProg() == (u32) TRdr_VUShapeProg) {
        pDmaBlock->vifMscal = ((u32) gRdrUpdateDirect >> 3) | 0x14000000;
    } else if (Rdr_WhichProg() == (u32) EnvRdr_VUShapeProg) {
        pDmaBlock->vifMscal = ((u32) gEnvRdrUpdateDirect >> 3) | 0x14000000;
    } else {
        Rdr_UploadProg(TRdr_VUShapeProg);
        pDmaBlock->vifMscal = ((u32) gRdrUpdateDirect >> 3) | 0x14000000;
    }

    Rdr_AddDmaCall(pDmaBlock);
}

/*
================
RdrState_PkForceApplyStateBlock

Adds settings to the data of a packet that the caller builds, with the scissor that holds for all
================
*/
void RdrState_PkForceApplyStateBlock(sRdrStateBlock *block, sceVif1Packet *packet)
{
    sceVif1PkAddUpkData64(packet, 0);
    sceVif1PkAddUpkData64(packet, -7);

    sceVif1PkAddUpkData64(packet, SCE_GIF_SET_TAG(6, 1, 0, 0, 0, 1));
    sceVif1PkAddUpkData64(packet, 0xE);

    sceVif1PkAddUpkData64(packet, gRdrStateScissorOverride);
    sceVif1PkAddUpkData64(packet, SCE_GS_SCISSOR_1);

    sceVif1PkAddUpkData64(packet, block->alpha);
    sceVif1PkAddUpkData64(packet, SCE_GS_ALPHA_1);

    sceVif1PkAddUpkData64(packet, block->clamp);
    sceVif1PkAddUpkData64(packet, SCE_GS_CLAMP_1);

    sceVif1PkAddUpkData64(packet, block->test);
    sceVif1PkAddUpkData64(packet, SCE_GS_TEST_1);

    sceVif1PkAddUpkData64(packet, block->zbuf);
    sceVif1PkAddUpkData64(packet, SCE_GS_ZBUF_1);

    sceVif1PkAddUpkData64(packet, block->pabe);
    sceVif1PkAddUpkData64(packet, SCE_GS_PABE_1);
}
