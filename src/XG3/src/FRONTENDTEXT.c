// FRONTENDTEXT.c -- the texts of the menus that change: prices, bank balances, lap times and the results of a race

#include "common.h"

/*
================
FEFontPrintItem

Prints a text into the box of a menu item, in the item's own colour. border is the distance to the box's edges in pixels
================
*/
void FEFontPrintItem(sFEItemState *pIS, s32 fontNum, s32 fontJustify, s32 border, char *pString)
{
    sVec2 *pPosTL = &pIS->vert[0];
    sVec2 *pPosBR = &pIS->vert[2];
    s32 x;
    s32 y;

    x = pPosTL->x + border;
    y = pPosTL->y + border;
    x -= 320;
    y -= 128;

    FESetFont(fontNum);
    FontSetBox(pPosTL->x - 320.0f + border, pPosTL->y - 128.0f + border, pPosBR->x - border - 320.0f, pPosBR->y - border - 128.0f);
    FontSetColour((pIS->a << 24) + (pIS->r << 16) + (pIS->g << 8) + pIS->b);
    FontSetJustify(fontJustify);
    FontPrint(x, y, pString);
}

/*
================
FEFontPrintItemNoColour

Prints a text into the box of a menu item, in the colour that the font has already. The box ends two borders before the item does
================
*/
void FEFontPrintItemNoColour(sFEItemState *pIS, s32 fontNum, s32 fontJustify, s32 border, char *pString)
{
    sVec2 *pPosTL = &pIS->vert[0];
    sVec2 *pPosBR = &pIS->vert[2];
    s32 x;
    s32 y;

    x = pPosTL->x + border;
    y = pPosTL->y + border;
    x -= 320;
    y -= 128;

    FESetFont(fontNum);
    FontSetBox(pPosTL->x - 320.0f + border, pPosTL->y - 128.0f + border, pPosBR->x - border * 2 - 320.0f, pPosBR->y - border * 2 - 128.0f);
    FontSetJustify(fontJustify);
    FontPrint(x, y, pString);
}

/*
================
FETaskMemCardMsg

Shows the message of the memory card screens, if there is one
================
*/
void FETaskMemCardMsg(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (pFEVar->memCardInfo.pMessage) {
        FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
        FEFontPrintItemNoColour(&pItem->state[pItem->currState], pItem->fontNum, 6, 1, pFEVar->memCardInfo.pMessage);
    }
}

/*
================
FETaskRaceResultTop

Shows the list of the riders after a race of a cup, in the order in which they finished: the name, the prize and the place. The pad scrolls it
================
*/
void FETaskRaceResultTop(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEItemState *pIS = &pItem->state[pItem->currState];
    s32 rider;
    s32 position;
    s32 nl;
    char text[128];
    s32 maxPos = -100;
    s32 xBorder = 15;
    s32 yBorder = 13;
    f32 x;
    f32 y;
    sVec2 *pPosTL; // our name
    sVec2 *pPosBR; // our name

    if (InputHeld(pFEVar->activePad, INPUT_KEY_DOWN)) {
        f32 scrollLimit;

        scrollLimit = -53.0f;
        if (pFEVar->raceResYScroll > scrollLimit) {
            pFEVar->raceResYScroll -= 1.0f;
        }
    } else if (InputHeld(pFEVar->activePad, INPUT_KEY_UP)) {
        if (pFEVar->raceResYScroll < 0.0f) {
            pFEVar->raceResYScroll += 1.0f;
        }
    }

    for (rider = 0; rider < gGameVar.numBikes; rider++) {
        position = gRiderStatsVar.riderStats[rider].racePosition;
        if (position > maxPos) {
            maxPos = position;
        }
    }
    if (maxPos < 0) {
        maxPos = 0;
    }

    for (rider = 0; rider < gGameVar.numBikes; rider++) {
        position = gRiderStatsVar.riderStats[rider].racePosition;
        if (position <= 0) {
            maxPos++;
            gRiderStatsVar.riderStats[rider].racePosition = -maxPos;
        }
    }

    FontSetScissor(true);

    pPosTL = &pIS->vert[0];
    pPosBR = &pIS->vert[2];

    x = pPosTL->x - 320.0f + xBorder;
    y = pPosTL->y - 128.0f + yBorder + pFEVar->raceResYScroll;

    FESetEnglishFont(1);
    FontSetBox(pPosTL->x - 320.0f + xBorder, pPosTL->y - 128.0f + yBorder, pPosBR->x - xBorder - 320.0f, pPosBR->y - 128.0f - yBorder);

    for (rider = 0; rider < gGameVar.numBikes; rider++) {
        position = gRiderStatsVar.riderStats[rider].racePosition;
        for (nl = 0; nl < ABS(position) - 1; nl++) {
            text[nl] = '\r';
        }

        if (rider < gGameVar.numPlayers) {
            sprintf(&text[nl], "      %s", gGameDataVar.players[rider].name);
            FontSetColour((pFEVar->menuAlpha << 24) | 0x4080);
        } else {
            sprintf(&text[nl], "      %s", gpRiderNames[gRiderStatsVar.riderStats[rider].cycleRider]);
            FontSetColour(pFEVar->menuAlpha << 24);
        }

        FontSetJustify(FONT_JUSTIFY_NONE);
        FontPrint(x, y, text);

        if (position > 0) {
            sprintf(&text[nl], "%u", pFEVar->pCurrFrontEnd->pRacePrices->cupRacePrizes[pFEVar->gameInfo.lastRaceSpeedClass][position - 1]);
        } else {
            if (gGameDataVar.language != LANGUAGE_GERMAN) {
                strcpy(&text[nl], LanguageGetText(523));
            } else {
                strcpy(&text[nl], "0");
            }
        }

        FontSetJustify(FONT_JUSTIFY_RIGHT);
        FontPrint(x, y, text);

        if (position > 0) {
            sprintf(&text[nl], "%d", position);
        } else {
            strcpy(&text[nl], "-");
        }

        FontSetJustify(FONT_JUSTIFY_LEFT);
        FontPrint(x, y, text);
    }

    FontSetScissor(false);
}

/*
================
FETaskRaceResultBottom

Does nothing: FETaskRaceResultTop shows the whole list
================
*/
void FETaskRaceResultBottom(sFEItem *pItem)
{
}

/*
================
FETaskTimeTrialReward

Shows the money that the player won in a time trial
================
*/
void FETaskTimeTrialReward(sFEItem *pItem)
{
    static char pMsg[8];
    sFrontEndClass *pFEVar = &gFrontEndVar;

    sprintf(pMsg, "%d", pFEVar->gameInfo.timeTrialReward);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEFontPrintItemNoColour(&pItem->state[pItem->currState], 2, 3, 0, pMsg);
}

/*
================
FETextDisplayLapTime

Prints a heading at the left of a menu item and a time in milliseconds at its right, as minutes, seconds and hundredths
================
*/
void FETextDisplayLapTime(sFEItem *pItem, s32 fontNum, s32 time, char *heading)
{
    char stringBuf[128];
    s32 x;
    s32 y;
    f32 timeX;
    s32 minutes = time / 60000; // our name
    s32 seconds = time / 1000 % 60; // our name
    s32 hundredths = time / 10 % 100; // our name

    FontSetColour((gFrontEndVar.menuAlpha << 24) | 0x808080);
    FontSetJustify(FONT_JUSTIFY_NONE);
    FESetEnglishFont(fontNum);

    x = pItem->state[pItem->currState].vert[0].x - 320.0f;
    y = pItem->state[pItem->currState].vert[0].y - 128.0f;
    FontPrint(x, y, heading);

    FontSetNonPropWidth(15);
    FontSetJustify(FONT_JUSTIFY_NON_PROP);

    timeX = pItem->state[pItem->currState].vert[1].x - 320.0f;
    sprintf(stringBuf, "%02d", hundredths);
    timeX -= 30.0f;
    timeX -= 74.0f;

    x = timeX;
    FontPrintf(x, y, "%02d", minutes);
    x += 26;
    FontPrint(x, y, ":");
    x += 11;
    FontPrintf(x, y, "%02d", seconds);
    x += 26;
    FontPrint(x, y, ".");
    x += 11;
    FontPrint(x, y, stringBuf);
}

/*
================
FETaskDisplayPlayerBestLap

Shows the best lap of the player in the last time trial, or a text if there is no time
================
*/
void FETaskDisplayPlayerBestLap(sFEItem *pItem)
{
    if (gRiderStatsVar.newTimeTrialTime != 99 * 60 * 1000) {
        FETextDisplayLapTime(pItem, 1, gRiderStatsVar.newTimeTrialTime, LanguageGetText(469));
    } else {
        FEFontPrintItemNoColour(&pItem->state[pItem->currState], 1, 0, 0, LanguageGetText(459));
    }
}

/*
================
FETaskDisplayLapRecord

Shows the record of the current track
================
*/
void FETaskDisplayLapRecord(sFEItem *pItem)
{
    FETextDisplayLapTime(pItem, 1, gGameDataVar.timeTrialTimes[gGameVar.level - 1], LanguageGetText(470));
}

/*
================
FETaskDisplayOldLapRecord

Shows the record that the track had before the last time trial
================
*/
void FETaskDisplayOldLapRecord(sFEItem *pItem)
{
    FontSetColour((gFrontEndVar.menuAlpha << 24) | 0x808080);
    FETextDisplayLapTime(pItem, 1, gRiderStatsVar.oldTimeTrialTime, LanguageGetText(470));
}

/*
================
FETaskTimeTrialPrice

Shows what a time trial costs in the current speed class, takes the money when the player starts one, and opens the next menu. When the bank balance
is too small, a message stands in place of the price
================
*/
void FETaskTimeTrialPrice(sFEItem *pItem)
{
    static char pMsg[16];
    sFrontEndClass *pFEVar = &gFrontEndVar;
    s32 price = pFEVar->pCurrFrontEnd->pRacePrices->timeTrialEntryPrices[gGameDataVar.currentSpeedClass];

    if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN) {
        return;
    }

    if (pFEVar->bLinkXLocked) {
        if (gGameDataVar.players[0].bankBalance < price) {
            sFEItemState *pIS = &pItem->state[pItem->currState];

            strcpy(pMsg, LanguageGetText(464));
            pFEVar->bLinkXLocked = true;
            FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
            FEMoveSpriteX(pIS, pIS->vert[0].x + 20.0f);
            FEFontPrintItemNoColour(pIS, 1, 6, 0, pMsg);
            FEMoveSpriteX(pIS, pIS->vert[0].x - 20.0f);
        }
        return;
    }

    sprintf(pMsg, "%d", price);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEFontPrintItemNoColour(&pItem->state[pItem->currState], 2, 3, 0, pMsg);

    if (gGameDataVar.players[0].bankBalance >= price) {
        if (InputHit(pFEVar->activePad, INPUT_KEY_CROSS)) {
            gGameDataVar.players[0].bankBalance -= price;
            FESwitchMenu(pFEVar->pCurrFrontEnd->ppMenus[pFEVar->pCurrentMenu->links[0]]);
        }
    }
}

/*
================
FETaskMCDisplayClass

Shows the career earnings of the saved game that is about to be loaded, whatever the function's name says
================
*/
void FETaskMCDisplayClass(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char stringBuf[16];

    sprintf(stringBuf, "%u", pFEVar->memCardInfo.confirmLoadInfo.careerEarnings);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEFontPrintItemNoColour(&pItem->state[pItem->currState], 1, 2, 2, stringBuf);
}

/*
================
FETaskToWinLeague

Shows the career earnings that the player needs to win the current cup
================
*/
void FETaskToWinLeague(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char *pHeader;
    s32 earningsRequired;

    if (pFEVar->bLinkXLocked) {
        return;
    }

    if (gGameVar.gameType == GAME_TYPE_STD) {
        earningsRequired = pFEVar->pCurrFrontEnd->pRacePrices->earningRequired[gGameDataVar.currentSpeedClass][gGameDataVar.currentCup];
    } else {
        earningsRequired = pFEVar->pCurrFrontEnd->pRacePrices->coopEarningRequired[gGameDataVar.currentSpeedClass][gGameDataVar.currentCup];
    }
    earningsRequired += gGameDataVar.players[0].prevCupCareerEarnings;

    pHeader = LanguageGetText(445);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEDisplayNumber(&pItem->state[pItem->currState], pHeader, earningsRequired, 7, pItem->fontNum, 0);
}

/*
================
FETaskPosRequired

Shows the place that the player must reach in the next race to stay in the cup, if there is such a place
================
*/
void FETaskPosRequired(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    if (pFEVar->bLinkXLocked) {
        return;
    }

    if (pFEVar->gameInfo.positionRequired < 12) {
        FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
        FEDisplayNumber(&pItem->state[pItem->currState], LanguageGetText(446), pFEVar->gameInfo.positionRequired, 0, pItem->fontNum, 0);
    }
}

/*
================
FETaskShopDescription

Shows the description of the shop's current item, or why the player can't have it
================
*/
void FETaskShopDescription(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;
    char *pDescription;

    if (!pShop->items[pShop->currentItem + 1].pMovie) {
        return;
    }

    if (pShop->items[pShop->currentItem + 1].bAvail) {
        FontSetColour(0x80000040);
        pDescription = pShop->items[pShop->currentItem + 1].pDescription;
    } else {
        FontSetColour(0x80700000);
        if (pShop->bBuyMode) {
            if (pShop->items[pShop->currentItem + 1].level == 255) {
                pDescription = LanguageGetText(463);
            } else {
                pDescription = LanguageGetText(464);
            }
        } else {
            if (pShop->items[pShop->currentItem + 1].shopItem == 0) {
                pDescription = LanguageGetText(465);
            } else {
                pDescription = LanguageGetText(466);
            }
        }
    }

    FEFontPrintItem(&pItem->state[pItem->currState], pItem->fontNum, 2, 0, pDescription);
}

/*
================
FETaskShopItemName

Shows the name of the shop's current item, darker when the player can't have it
================
*/
void FETaskShopItemName(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    sFEShop *pShop = &pFEVar->shop;

    if (pFEVar->confirmBox == FE_CONFIRM_ON_SCREEN) {
        return;
    }

    if (pShop->bItemAvailable) {
        FontSetColour(0x80808000);
    } else {
        FontSetColour(0x50000000);
    }

    FEFontPrintItemNoColour(&pItem->state[pItem->currState], pItem->fontNum, 2, 0, pShop->items[pShop->currentItem + 1].pName);
}

/*
================
FEDisplayNumber

Prints a heading at the left of a menu item and a number at its right, filled up with underscores to numSpacers places. With 7 places all characters
are as wide as an 8
================
*/
void FEDisplayNumber(sFEItemState *pIS, char *header, s32 number, u8 numSpacers, u8 fontNum, u8 border)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char stringBuf[32];
    char balanceStr[24] = "_______________________";
    u8 idx;
    s32 x;
    s32 y;
    u8 firstChar; // our name
    u8 fontCode; // our name
    u8 charWidth; // our name

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    strcpy(stringBuf, header);
    FEFontPrintItemNoColour(pIS, fontNum, 1, border, stringBuf);

    sprintf(stringBuf, "%u", number);
    if (strlen(stringBuf) < numSpacers) {
        idx = numSpacers - strlen(stringBuf);
    } else {
        idx = 0;
    }
    strcpy(&balanceStr[idx], stringBuf);

    firstChar = pFEVar->pCurrFrontEnd->ppFonts[fontNum]->firstChar;
    fontCode = pFEVar->pCurrFrontEnd->ppFonts[fontNum]->pASCIITable['8' - firstChar];
    charWidth = FontGetFont()->pCharacters[fontCode].width;
    FontSetNonPropWidth(charWidth);

    x = pIS->vert[0].x + border;
    y = pIS->vert[0].y + border;
    x -= 320;
    y -= 128;

    if (numSpacers == 7) {
        x = pIS->vert[1].x - 320.0f + border - charWidth * strlen(balanceStr);
        FontSetJustify(FONT_JUSTIFY_NON_PROP);
    } else {
        FontSetJustify(FONT_JUSTIFY_RIGHT);
    }

    FontPrint(x, y, balanceStr);
}

/*
================
FETaskBankDisplayStd

Shows the bank balance of the player, or in a versus game that of the player who has the menu
================
*/
void FETaskBankDisplayStd(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 balance;

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        balance = gGameDataVar.players[pFEVar->activePad].bankBalance;
    } else {
        balance = gGameDataVar.players[0].bankBalance;
    }

    if (pItem->fontNum < 2) {
        FEDisplayNumber(&pItem->state[pItem->currState], LanguageGetText(72), balance, 7, pItem->fontNum, 0);
    } else {
        FEDisplayNumber(&pItem->state[pItem->currState], LanguageGetText(72), balance, 0, pItem->fontNum, 2);
    }
}

/*
================
FETaskBankDisplayVersus

Shows the bank balances of both players, one below the other
================
*/
void FETaskBankDisplayVersus(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 balance;
    char heading[256];

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);

    sprintf(heading, "%s %s", LanguageGetText(72), LanguageGetText(507));
    balance = gGameDataVar.players[0].bankBalance;
    FEDisplayNumber(&pItem->state[pItem->currState], heading, balance, 7, pItem->fontNum, 0);

    sprintf(heading, "%s %s", LanguageGetText(72), LanguageGetText(508));
    balance = gGameDataVar.players[1].bankBalance;
    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y + 10.0f);
    FEDisplayNumber(&pItem->state[pItem->currState], heading, balance, 7, pItem->fontNum, 0);
    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y - 10.0f);
}

/*
================
FETaskBankDisplay

Shows the bank balance, or both of them in the versus link modes
================
*/
void FETaskBankDisplay(sFEItem *pItem)
{
    if (pItem->fontNum >= 2 || gGameDataVar.linkMode == FE_LINKMODE_STD || gGameDataVar.linkMode == FE_LINKMODE_COOP) {
        FETaskBankDisplayStd(pItem);
    } else {
        FETaskBankDisplayVersus(pItem);
    }
}

/*
================
FETaskRaceRewardDisplayStd

Shows the money that the player won in the last race
================
*/
void FETaskRaceRewardDisplayStd(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEDisplayNumber(&pItem->state[pItem->currState], LanguageGetText(447), pFEVar->gameInfo.raceReward, 7, pItem->fontNum, 0);
}

/*
================
FETaskRaceRewardDisplayVersus

Shows the money that each of the two players won in the last race, one below the other
================
*/
void FETaskRaceRewardDisplayVersus(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char heading[256];

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);

    sprintf(heading, "%s %s", LanguageGetText(447), LanguageGetText(507));
    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y - 7.0f);
    FEDisplayNumber(&pItem->state[pItem->currState], heading, pFEVar->gameInfo.vsReward[0], 7, pItem->fontNum, 0);

    sprintf(heading, "%s %s", LanguageGetText(447), LanguageGetText(508));
    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y + 10.0f);
    FEDisplayNumber(&pItem->state[pItem->currState], heading, pFEVar->gameInfo.vsReward[1], 7, pItem->fontNum, 0);
    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y - 10.0f);

    FEMoveSpriteY(&pItem->state[pItem->currState], pItem->state[pItem->currState].vert[0].y + 7.0f);
}

/*
================
FETaskRaceRewardDisplay

Shows the money from the last race, for both players in the versus link modes
================
*/
void FETaskRaceRewardDisplay(sFEItem *pItem)
{
    if (pItem->fontNum >= 2 || gGameDataVar.linkMode == FE_LINKMODE_STD || gGameDataVar.linkMode == FE_LINKMODE_COOP) {
        FETaskRaceRewardDisplayStd(pItem);
    } else {
        FETaskRaceRewardDisplayVersus(pItem);
    }
}

/*
================
FETaskEarningsDisplay

Shows the career earnings of the player, or in a versus game those of the player who has the menu
================
*/
void FETaskEarningsDisplay(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    u32 earnings;

    if (pFEVar->bLinkXLocked) {
        return;
    }

    if (gGameVar.gameType == GAME_TYPE_VERSUS) {
        earnings = gGameDataVar.players[pFEVar->activePad].careerEarnings;
    } else {
        earnings = gGameDataVar.players[0].careerEarnings;
    }

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    FEDisplayNumber(&pItem->state[pItem->currState], LanguageGetText(444), earnings, 7, pItem->fontNum, 0);
}

/*
================
FETaskPriceDisplay

Shows the price of the shop's current item, with a heading for buying or for selling
================
*/
void FETaskPriceDisplay(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char *pHeader;

    FontSetColour((pFEVar->menuAlpha << 24) | 0x808080);
    if (pFEVar->shop.bBuyMode) {
        pHeader = LanguageGetText(106);
    } else {
        pHeader = LanguageGetText(511);
    }

    FEDisplayNumber(&pItem->state[pItem->currState], pHeader, pFEVar->shop.items[pFEVar->shop.currentItem + 1].value, 6, 2, 2);
}

/*
================
FETaskFakePosition

Lets the pad choose the player's place and gives it out as the result of a race: a help for testing the menus
================
*/
void FETaskFakePosition(sFEItem *pItem)
{
    sFrontEndClass *pFEVar = &gFrontEndVar;
    char cPos[4];
    s32 i;

    for (i = 1; i < gGameVar.numBikes; i++) {
        gRiderStatsVar.riderStats[i].racePosition = i + 1;
    }

    if (gRiderStatsVar.riderStats[0].racePosition <= 0) {
        gRiderStatsVar.riderStats[0].racePosition = 1;
    } else if (gRiderStatsVar.riderStats[0].racePosition > gGameVar.numBikes) {
        gRiderStatsVar.riderStats[0].racePosition = gGameVar.numBikes;
    }

    if (InputHit(pFEVar->activePad, INPUT_KEY_LEFT)) {
        if (gRiderStatsVar.riderStats[0].racePosition > 1) {
            gRiderStatsVar.riderStats[0].racePosition--;
        }
    } else if (InputHit(pFEVar->activePad, INPUT_KEY_RIGHT)) {
        if (gRiderStatsVar.riderStats[0].racePosition < gGameVar.numBikes) {
            gRiderStatsVar.riderStats[0].racePosition++;
        }
    }

    gRiderStatsVar.riderStats[gRiderStatsVar.riderStats[0].racePosition - 1].racePosition = 1;

    sprintf(cPos, "%d", gRiderStatsVar.riderStats[0].racePosition);
    FontSetColour((pFEVar->menuAlpha << 24) | 0x2080);
    FEFontPrintItemNoColour(&pItem->state[pItem->currState], 3, 6, 0, cPos);
}
