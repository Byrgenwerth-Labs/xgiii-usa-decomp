// FETaskVolumeBGM (XG3/src/FRONTEND.c, 0x00111340, 628 bytes): 3 of 157 instructions differ, and none with a `volatile` that nothing in the game explains
//
// OPEN: it matches in full as soon as `cdState`, the first member of sXGMusicClass, is `volatile`; the header then says `volatile s32 cdState;` and nothing changes here.
// The original (line 5271) jumps with `bnez v0,0x11141c` over the first block and leaves the slot of the jump empty, though the load at the target (`lw v0,gXGMusicVar`, line 5281) could go there and does so in ours.
// FETaskPressStart, which reads cdState too, matches with and without `volatile`. The other places that use it, in XGMUSIC.c, say nothing against it: each of them loads or stores it once.
// All functions of FRONTEND.c, XGMUSIC.c, XGSFX.c and MAIN.c that match without `volatile` match with it, too. But nothing asynchronous changes cdState: only functions of XGMUSIC.c write it,
// from the game's loop, the menus and XGMusicFadeTask, which TaskRTProcess calls in the loop as well; no interrupt handler and no callback does.
// Tried without `volatile`, all with the same 3 instructions: `!` for `== 0`, an unsigned comparison, `switch`, a `break` for the other case, the two stores of 1024 in one statement, the statements of the second block in the other order.
// Worse: a pointer to gXGMusicVar (56), the pause test turned round with a `break` (89), the stores of the first block in the other order (5), the end of the loop through the counter (83).

#include "common.h"

/*
================
FETaskVolumeBGM

Changes the volume of the music with left and right while its option is chosen, and shows it in percent. In the pause menu the music plays only as
long as that option is chosen
================
*/
void FETaskVolumeBGM(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    bool bActive = false;
    s32 i;
    s32 pieces;

    pieces = pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].numPieces;
    for (i = 0; i < pieces; i++) {
        if (pFEVar->pCurrentMenu->pOptions->options[pFEVar->pCurrentMenu->currOption].pItem[i]->special == FE_SPECIAL_CONTROL_BGM) {
            bActive = true;
            if (pFEVar->isDoing == FE_TODO_PAUSE || pFEVar->isDoing == FE_TODO_PAUSENOR) {
                if (gXGMusicVar.fadeVol == 0) {
                    gXGMusicVar.fadeVol = 1024;
                    gXGMusicVar.fade2MasterVol = 1024;
                    XGMusicSetVol(pFEVar->VolumeMusic);
                    XGMusicResume(0);
                }
                if (gXGMusicVar.cdState == 0) {
                    gXGMusicVar.play321 = 1;
                    gXGMusicVar.fadeVol = 1024;
                    XGMusicPlayLevel(gGameVar.level);
                }
            }
            break;
        }
    }

    if (!bActive) {
        if (pFEVar->isDoing == FE_TODO_PAUSE || pFEVar->isDoing == FE_TODO_PAUSENOR) {
            gXGMusicVar.fadeVol = 0;
            XGMusicPause(0);
        }
        return;
    }

    InputHit(INPUT_PAD_1, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_1, INPUT_KEY_RIGHT);
    InputHit(INPUT_PAD_2, INPUT_KEY_LEFT);
    InputHit(INPUT_PAD_2, INPUT_KEY_RIGHT);

    if (InputHeld(pFEVar->activePad, INPUT_KEY_LEFT)) {
        pFEVar->VolumeMusic -= 4;
        pFEVar->VolumeMusic = MAX(pFEVar->VolumeMusic, 0);
        XGMusicSetVol(pFEVar->VolumeMusic);
    }

    if (InputHeld(pFEVar->activePad, INPUT_KEY_RIGHT)) {
        pFEVar->VolumeMusic += 4;
        pFEVar->VolumeMusic = MIN(pFEVar->VolumeMusic, 255);
        XGMusicSetVol(pFEVar->VolumeMusic);
    }

    FontSetColour(0x80000030);
    if (pFEVar->VolumeMusic == 0) {
        FEFontPrintItemNoColour(&pItem->state[0], 1, FONT_JUSTIFY_CENTRE_BOTH, 0, (char *) LanguageGetText(292));
    } else {
        char stringBuf[8];

        sprintf(stringBuf, "%d", (s32) (pFEVar->VolumeMusic / 2.55f));
        FEFontPrintItemNoColour(&pItem->state[0], 1, FONT_JUSTIFY_CENTRE_BOTH, 0, stringBuf);
    }
}
