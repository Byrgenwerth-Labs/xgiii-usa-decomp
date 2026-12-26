// FECurrentCupMovie (XG3/src/FRONTEND.c, 0x00112E78, 56 bytes): matches, but only with an invented `if`
//
// OPEN: it matches with an `if` whose arms only set locals that are given other values right after it. The original loads gGameDataVar.currentCup into the register of cup ($a1, line 6265) and overwrites it at line 6289 without having read it.
// Such a load stays only if a test of cup stood there when the compiler looked for unused values, and was removed afterwards because its arms had become empty: lines 6266 to 6288 have room for it.
// It stays open, because what the arms did is a guess: here they step back to the previous cup, as the film after a race should be the one of the cup that has just been driven; the values that count come from gameInfo now.
// Without the `if` ours has 12 instructions, not 14: the load is missing and with it all registers change (14 of 14 differ). An `if` without else gives the same 12, and so does a plain assignment.

#include "common.h"

/*
================
FECurrentCupMovie

Returns the film of the cup that the last race belonged to
================
*/
sFEMovie *FECurrentCupMovie(void)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 cupSpeedClass = gGameDataVar.currentSpeedClass;
    s32 cup = gGameDataVar.currentCup;
    sFEMovie *pMovie; // our name

    if (cup > 0) {
        cup--;
    } else {
        cup = 3;
        cupSpeedClass--;
    }

    cup = pFEVar->gameInfo.lastRaceLeague;
    cupSpeedClass = pFEVar->gameInfo.lastRaceSpeedClass;

    pMovie = &pFEVar->cupMovies[cupSpeedClass][cup];

    return pMovie;
}
