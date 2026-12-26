// FESetFont (XG3/src/FRONTEND.c, 0x00108E58, 56 bytes): 12 of 14 instructions differ, by one thing
//
// OPEN: ours loads gFrontEndVar.pCurrFrontEnd with `lui; lw %lo(gFrontEndVar+16)`, the original with `lui; addiu %lo(gFrontEndVar); lw 16(...)`; the registers of the rest follow from that (fontNum in $v1, not $a0).
// The compiler's dumps (-da) say why: `combine` folds the address when its upper half has one computation and one use. The original has `lui v0` on both ways in front of the label (0x108E64 and 0x108E70), so its upper half was
// computed on each way and used behind them: one of the ways had another use of gFrontEndVar when the common expressions were shared, and it vanished later. The lines point to it as well: the function begins at 434, its first
// statement with code is at 461, and `if` and subtraction stand on that one line.
// Tried: a class pointer at the top (14 differ), set behind the `if` or in a block of its own (12), a local for pCurrFrontEnd, for the font or for the number (12), `?:` (16), the call in both arms (18 to 20), the font chosen in both arms (18),
// `while` for `if` (21), pointer arithmetic instead of the index (12). Probes with a use of gFrontEndVar that vanishes, in either arm or in front of the `if`: 12 to 17; the nearest sets the class pointer in both arms (11 of 15).

#include "common.h"

/*
================
FESetFont

Chooses one of the menus' fonts. A number from 50 on means the same as the one 50 lower
================
*/
void FESetFont(u8 fontNum)
{
    if (fontNum >= 50) {
        fontNum -= 50;
    }

    FontSetFont(gFrontEndVar.pCurrFrontEnd->ppFonts[fontNum]);
}
