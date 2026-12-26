// CardInit (MCard/src/CARD.c, 0x0016F260, 40 bytes): 5 of 10 instructions differ
//
// OPEN: the original calls sceMcInit and returns behind it (jal; sw zero; ld ra; jr ra), this jumps to it (ld ra; j sceMcInit). The call must have stood in something that the compiler
// takes for a loop: it matches with "do { sceMcInit(); } while (0);", which nobody types here, so probably a macro of that form (one that checks a library call in a debug build?).
// Tried, all with the jump: the plain call; if (sceMcInit() < 0) { return; }; an empty if; a switch with empty cases; the result in a local of a block; "do { } while (0);" behind the call; the call in a
// block of its own. A macro that nothing else shows would be invented. The other functions of CARD.c have no trace of such a macro.

#include "common.h"

/*
================
CardInit

Marks both cards for a directory refresh, selects card 1, and initialises the memory card library.
================
*/
void CardInit(void)
{
    sCardClass *pCardVar = &gCardVar;

    CardMarkAllRefreshNeeded();
    pCardVar->cardSelected = CARD_1;
    sceMcInit();
}
