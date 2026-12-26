// NOWLOADING.c -- the picture that is shown while a level is loaded

#include "common.h"
#include "texture/inc/texture.h"
#include "x/inc/xrenderstate.inl"

char *gLoadingScreens[10] = {
    "\\LOADING\\HILLLOAD.IPU", "\\LOADING\\CITYLOAD.IPU", "\\LOADING\\CANYLOAD.IPU", "\\LOADING\\DAMLOAD.IPU",
    "\\LOADING\\OVALLOAD.IPU", "\\LOADING\\SEALOAD.IPU", "\\LOADING\\SNOWLOAD.IPU", "\\LOADING\\CLOULOAD.IPU",
    "\\LOADING\\DESTLOAD.IPU", "\\LOADING\\FARMLOAD.IPU"
};
sNowLoading gNowLoading;

/*
================
NowLoadingInit

Does nothing
================
*/
void NowLoadingInit(void)
{
}

/*
================
NowLoadingHandler

Runs at every start of the vertical blank meanwhile, and shows the two fields in turns
================
*/
int NowLoadingHandler(s32 ca)
{
    sNowLoading *pNowLoading = &gNowLoading;
    u64 csr;

    csr = *GS_CSR;
    pNowLoading->displayField = (csr >> 13) & 1;
    sceGsSwapDBuff(&pNowLoading->doubleBufferParam, pNowLoading->displayField ^ pNowLoading->fixed);

    ExitHandler();
    return 0;
}

/*
================
NowLoadingEnd

Stops the handler, and clears the video memory
================
*/
void NowLoadingEnd(void)
{
    sNowLoading *pNowLoading = &gNowLoading;

    if (!XGetInteger(X_INTEGER_HIGHRES)) {
        if (pNowLoading->disableInterrupt) {
            DisableIntc(INTC_VBLANK_S);
        }
        RemoveIntcHandler(INTC_VBLANK_S, pNowLoading->interruptHandler);
    }

    sceGsResetPath();
    sceGsSyncV(0);
    XGifClearVram();
}
