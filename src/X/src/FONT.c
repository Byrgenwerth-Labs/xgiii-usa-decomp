// FONT.c -- text

#include "common.h"
#include "x/inc/font.h"

static void FontRenderChar(sFontStr *pFontStr, s32 centerX, s32 centerY, f32 scale, unsigned char *pString);
static u32 FontCountPrimsApprox(unsigned char *pString);
static u32 FontCountPrimsExact(unsigned char *pString);
static void FontRender(sFontStr *pFontStr, unsigned char *pString);
static void FontRenderLine(sFontClass *pFontVar, sFont *pFont, sFontStr *pFontStr,
        unsigned char *pString, s32 y, u32 lower, u32 upper, u32 lineLength, u32 tPage);
static void FontRenderLineFull(sFontClass *pFontVar, sFont *pFont, sFontStr *pFontStr, unsigned char *pString,
        s32 y, u32 lower, u32 upper, u32 lineLength, u32 numSpaces, u32 tPage);

/*
================
FontInit

Sets the defaults, with one font at a time and no codes for more
================
*/
void FontInit(void)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->colour = 0x80808080;
    pFontVar->bError = false;
    pFontVar->bScissor = true;
    pFontVar->bFrontEndActive = false;

    pFontVar->numFontsMulti = 0;
    pFontVar->ppFontCodes = NULL;
    pFontVar->ppFontArray = NULL;
    pFontVar->currentMultiFont = 0;

    memset(pFontVar->englishFontCodes, 0xFF, sizeof(pFontVar->englishFontCodes));
    pFontVar->pEnglishFontCodes = pFontVar->englishFontCodes;
}

/*
================
FontTerm

Does nothing
================
*/
void FontTerm(void)
{
}

/*
================
FontSetGroupFont

Chooses one of the fonts of a group
================
*/
void FontSetGroupFont(sFontGroup *pFontGroup, u32 fontIdx)
{
    FontSetFont(pFontGroup->ppFontList[fontIdx]);
}

/*
================
FontPrint

Draws a text once, in the box, starting at x, y. FONT_JUSTIFY_CENTRE_BOTH also moves it to the middle of the box's height
================
*/
void FontPrint(s32 x, s32 y, unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontStr *pFontStr;
    u32 numPrims;    // our name

    numPrims = FontCountPrimsApprox(pString);
    pFontStr = (sFontStr *) DMAOpen(numPrims, 0);

    pFontVar->x = x;
    pFontVar->y = y;

    FontRender(pFontStr, pString);

    if (pFontVar->bError) {
        pFontVar->bError = false;
        return;
    }

    if (pFontVar->justify == FONT_JUSTIFY_CENTRE_BOTH) {
        s32 height = pFontVar->boxBottom - pFontVar->boxTop;

        if (pFontVar->yExtent < height) {
            pFontStr->y += ((f32) height - (f32) pFontVar->yExtent) * 0.5f;
        }
    }

    FontStrRender(pFontStr);
}

/*
================
FontRenderChar

Fills the list for one character with its middle at centerX, centerY
================
*/
static void FontRenderChar(sFontStr *pFontStr, s32 centerX, s32 centerY, f32 scale, unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFont *pFont;
    sFontChar *pFontChar;
    sFontBitmap *pFontBitmap;
    u32 tPage;
    u32 bitmap;
    f32 x;
    f32 y;
    f32 x2;
    f32 y2;
    f32 w;
    f32 h;
    s32 ch;

    pFont = pFontVar->pFont;

    pFontVar->x = 0;
    pFontVar->y = 0;

    if (pFontVar->bFrontEndActive) {
        DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 214);
    } else {
        DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 240);
    }

    DMAFontSetPosition((sDMAblock *) pFontStr, pFontVar->x, pFontVar->y, 1.0f);

    DMAFontSetColour((sDMAblock *) pFontStr, (s32) ((pFontVar->colour >> 16) & 0xFF), (s32) ((pFontVar->colour >> 8) & 0xFF),
            (s32) (pFontVar->colour & 0xFF), (s32) (pFontVar->colour >> 24));

    DMAFontSetTestMode((sDMAblock *) pFontStr, 0x3000F);
    DMAFontSetTexture1((sDMAblock *) pFontStr, pFont->ppTextures[0]);
    DMAFontSetBlendMode((sDMAblock *) pFontStr, 0, 1, 0, 1, 128);

    for (tPage = 0; tPage < pFont->numTextures; tPage++) {
        DMAFontSetTexture((sDMAblock *) pFontStr, pFont->ppTextures[tPage]);

        ch = *pString;
        ch -= pFont->firstChar;

        pFontChar = &pFont->pCharacters[pFont->pASCIITable[ch]];

        for (bitmap = 0; bitmap < pFontChar->numBitmaps; bitmap++) {
            pFontBitmap = &pFont->pBitmaps[bitmap][pFontChar->bitmapIdx[bitmap]];

            w = pFontBitmap->width;
            h = pFontBitmap->height * 0.5f;

            w *= scale;
            h *= scale;

            x = centerX - pFontChar->width * scale * 0.5f;
            y = centerY - pFont->height * scale * 0.5f;
            x2 = x + w;
            y2 = y + h;

            if (pFontBitmap->textureIdx == tPage) {
                DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x * scale, y + pFontChar->offset[bitmap].y * scale,
                        pFontBitmap->u, pFontBitmap->v);
                DMAFontSetVertex((sDMAblock *) pFontStr, x2 + pFontChar->offset[bitmap].x * scale, y2 + pFontChar->offset[bitmap].y * scale,
                        pFontBitmap->u + pFontBitmap->width, pFontBitmap->v + pFontBitmap->height);
            }
        }
    }

    DMAFontCloseString((sDMAblock *) pFontStr);
    DMAFontSetTestMode((sDMAblock *) pFontStr, 0x70000);
    DMAClose((sDMAblock *) pFontStr);
}

/*
================
FontPrintChar

Draws one character of any size, with its middle at x, y
================
*/
void FontPrintChar(s32 x, s32 y, f32 scale, unsigned char ch)
{
    sFontStr *pFontStr;
    unsigned char pString[2];
    u32 numPrims;    // our name

    pString[0] = ch;
    pString[1] = 0;

    numPrims = FontCountPrimsApprox(pString);
    pFontStr = (sFontStr *) DMAOpen(numPrims, 0);
    FontRenderChar(pFontStr, x, y, scale, pString);
    FontStrRender(pFontStr);
}

/*
================
FontPrintf

The same with values put into the text, which can have 1024 characters then
================
*/
void FontPrintf(s32 x, s32 y, unsigned char *pString, ...)
{
    va_list args;    // our name
    unsigned char stringBuffer[1025];

    va_start(args, pString);
    vsprintf((char *) stringBuffer, (const char *) pString, args);
    va_end(args);

    FontPrint(x, y, stringBuffer);
}

/*
================
FontSetFont

Chooses the font, the only one from now on. One without the table for it turns kerning off
================
*/
void FontSetFont(sFont *pFont)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->pFont = pFont;
    pFontVar->numFontsMulti = 0;

    if (!pFont->pKerning) {
        FontSetKerning(false);
    }
}

/*
================
FontGetFont

The font that was chosen
================
*/
sFont *FontGetFont(void)
{
    sFontClass *pFontVar = &gFontVar;

    return pFontVar->pFont;
}

/*
================
FontSetColour

Sets the colour
================
*/
void FontSetColour(u32 colour)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->colour = colour;
}

/*
================
FontSetScissor

Sets whether text is cut off at the box
================
*/
void FontSetScissor(bool bScissor)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->bScissor = bScissor;
}

/*
================
FontSetBox

Sets the box that the text is placed in
================
*/
void FontSetBox(s32 left, s32 top, s32 right, s32 bottom)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->boxLeft = left;
    pFontVar->boxRight = right;

    pFontVar->boxTop = top;
    pFontVar->boxBottom = bottom;
}

/*
================
FontSetKerning

Sets whether some pairs of characters stand closer together
================
*/
void FontSetKerning(bool bKerning)
{
    sFontClass *pFontVar = &gFontVar;

    if (bKerning) {
        pFontVar->flags |= 1;
    } else {
        pFontVar->flags &= ~1;
    }
}

/*
================
FontSetJustify

Sets on which side the lines are even
================
*/
void FontSetJustify(eFontJustify justify)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->justify = justify;
}

/*
================
FontSetNonPropWidth

Sets the width that every character has with FONT_JUSTIFY_NON_PROP
================
*/
void FontSetNonPropWidth(s32 charWidth)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->nonPropWidth = charWidth;
}

/*
================
FontLength

The width of a text in pixels, without kerning, and as if it were one line
================
*/
u32 FontLength(unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFont *pFont;
    sFontChar *pFontChar;
    u32 i;
    u32 length;
    s32 chIdx;

    pFont = pFontVar->pFont;
    length = 0;

    if (pFontVar->justify == FONT_JUSTIFY_NON_PROP) {
        length = strlen((const char *) pString) * pFontVar->nonPropWidth;
    } else {
        for (i = 0; i < strlen((const char *) pString); i++) {
            chIdx = pString[i];

            if (chIdx != '\n' && chIdx != '\r') {
                chIdx -= pFont->firstChar;
                pFontChar = &pFont->pCharacters[pFont->pASCIITable[chIdx]];
                length += pFontChar->width;
            }
        }
    }

    return length;
}

/*
================
FontStrCreate

Makes a text that can be drawn again and again with FontStrRender
================
*/
sFontStr *FontStrCreate(s32 x, s32 y, unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontStr *pFontStr;
    u32 numPrims;

    if (pFontVar->numFontsMulti) {
        numPrims = FontCountPrimsApprox(pString);
    } else {
        numPrims = FontCountPrimsExact(pString);
    }

    pFontStr = (sFontStr *) DMAOpen(numPrims + 16, 1);

    pFontVar->x = x;
    pFontVar->y = y;

    FontRender(pFontStr, pString);

    return pFontStr;
}

/*
================
FontStrCreatef

The same with values put into the text, which can have 1024 characters then
================
*/
sFontStr *FontStrCreatef(s32 x, s32 y, unsigned char *pString, ...)
{
    va_list args;    // our name
    unsigned char stringBuffer[1025];

    va_start(args, pString);
    vsprintf((char *) stringBuffer, (const char *) pString, args);
    va_end(args);

    return FontStrCreate(x, y, stringBuffer);
}

/*
================
FontStrDelete

Frees such a text
================
*/
void FontStrDelete(sFontStr **ppFontStr)
{
    DMAFreeBlock((sDMAblock **) ppFontStr);
}

/*
================
FontStrUpdateCol

Changes its colour
================
*/
void FontStrUpdateCol(sFontStr *pFontStr, u32 colour)
{
    u32 data;
    s32 value;
    f32 a;    // our name

    value = (colour >> 16) & 0xFF;
    pFontStr->r = value;
    value = (colour >> 8) & 0xFF;
    pFontStr->g = value;
    value = colour & 0xFF;
    pFontStr->b = value;

    value = colour >> 24;
    a = value;
    data = *(u32 *) &a;
    data &= 0xFFFF0000;
    data |= XCMD_LOADLIGHTDATA;
    *(u32 *) &pFontStr->a = data;
}

/*
================
FontStrUpdatePos

Moves it
================
*/
void FontStrUpdatePos(sFontStr *pFontStr, f32 x, f32 y)
{
    sXClass *pXClass = &gXClass;

    pFontStr->x = x;
    if (pXClass->interlace) {
        pFontStr->y = y;
    } else {
        pFontStr->y = y * 2.0f;
    }
}

/*
================
FontStrRender

Draws it
================
*/
void FontStrRender(sFontStr *pFontStr)
{
    XChangeToPipeLine(&gFontPipe);
    DMASendBlock((sDMAblock *) pFontStr);
}

/*
================
FNTConstructDaemon

Runs when a font has been loaded, and makes it ready: a line is as high as two of the picture, so all heights are halved, a character's width
becomes that of its picture, and spaces, digits and signs don't move closer to the others
================
*/
void *FNTConstructDaemon(void *pResource)
{
    sFont *pFont;
    sFontChar *pFontChar;
    sFontBitmap *pFontBitmap;
    u32 i;
    u32 bitmap;
    u8 maxAscent;

    pFont = pResource;
    maxAscent = 0;

    pFont->height = (pFont->height + 0.5f) * 0.5f;

    pFontChar = pFont->pCharacters;

    for (i = 0; i < pFont->numChars; i++, pFontChar++) {
        if (pFontChar->width > maxAscent) {
            maxAscent = pFontChar->width;
        }

        if (pFontChar->numBitmaps & 0x10) {
            pFontChar->width = pFont->pBitmaps[0][pFontChar->bitmapIdx[0]].width + 1;
        } else {
            pFontChar->width = pFont->pBitmaps[1][pFontChar->bitmapIdx[1]].width + 1;
        }

        pFontChar->numBitmaps &= 3;

        for (bitmap = 0; bitmap < 2; bitmap++) {
            pFontChar->offset[bitmap].y = (pFontChar->offset[bitmap].y + 0.5f) * 0.5f;
        }
    }

    for (bitmap = 0; bitmap < 2; bitmap++) {
        for (i = 0; i < pFont->numBitmaps[bitmap]; i++) {
            pFontBitmap = &pFont->pBitmaps[bitmap][i];

            pFontBitmap->u++;
            pFontBitmap->v++;
        }
    }

    if (pFont->pKerning) {
        for (i = 0; i < pFont->numChars; i++) {
            if (pFont->pASCIITable[' ' - pFont->firstChar] != 0xFF) {
                pFont->pKerning[pFont->pASCIITable[' ' - pFont->firstChar] * pFont->numChars + i] = 0;
                pFont->pKerning[i * pFont->numChars + pFont->pASCIITable[' ' - pFont->firstChar]] = 0;
            }

            if (pFont->pASCIITable['\'' - pFont->firstChar] != 0xFF) {
                pFont->pKerning[pFont->pASCIITable['\'' - pFont->firstChar] * pFont->numChars + i] = 0;
                pFont->pKerning[i * pFont->numChars + pFont->pASCIITable['\'' - pFont->firstChar]] = 0;
            }

            if (pFont->firstChar <= '0' && pFont->lastChar >= '9') {
                unsigned char ch;

                for (ch = '0'; ch <= '9'; ch++) {
                    if (pFont->pASCIITable[ch - pFont->firstChar] != 0xFF) {
                        pFont->pKerning[pFont->pASCIITable[ch - pFont->firstChar] * pFont->numChars + i] = 0;
                        pFont->pKerning[i * pFont->numChars + pFont->pASCIITable[ch - pFont->firstChar]] = 0;
                    }
                }
            }

            if (pFont->pASCIITable['.' - pFont->firstChar] != 0xFF) {
                pFont->pKerning[pFont->pASCIITable['.' - pFont->firstChar] * pFont->numChars + i] = 0;
                pFont->pKerning[i * pFont->numChars + pFont->pASCIITable['.' - pFont->firstChar]] = 0;
            }

            if (pFont->pASCIITable['-' - pFont->firstChar] != 0xFF) {
                pFont->pKerning[pFont->pASCIITable['-' - pFont->firstChar] * pFont->numChars + i] = 0;
                pFont->pKerning[i * pFont->numChars + pFont->pASCIITable['-' - pFont->firstChar]] = 0;
            }

            if (pFont->pASCIITable['+' - pFont->firstChar] != 0xFF) {
                pFont->pKerning[pFont->pASCIITable['+' - pFont->firstChar] * pFont->numChars + i] = 0;
                pFont->pKerning[i * pFont->numChars + pFont->pASCIITable['+' - pFont->firstChar]] = 0;
            }
        }
    }

    if (pFont->firstChar == ' ' && pFont->pASCIITable[0] != 0xFF) {
        pFont->pCharacters[pFont->pASCIITable[0]].width = pFont->height - 3;
    }

    maxAscent = (maxAscent + 0.5f) * 0.5f;

    for (i = 0; i < pFont->numChars; i++) {
        pFont->pCharacters[i].offset[0].y += maxAscent;
        pFont->pCharacters[i].offset[1].y += maxAscent;
    }

    return pFont;
}

/*
================
FontCountPrimsApprox

At least as many quadwords as a text needs in the DMA list, from its number of characters
================
*/
static u32 FontCountPrimsApprox(unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;

    if (pFontVar->numFontsMulti) {
        return strlen((const char *) pString) * 4 + 9 + pFontVar->numFontsMulti * 10;
    }
    return strlen((const char *) pString) * 4 + 9 + pFontVar->pFont->numTextures;
}

/*
================
FontCountPrimsExact

As many as it needs, from its characters
================
*/
static u32 FontCountPrimsExact(unsigned char *pString)
{
    sFont *pFont;
    sFontChar *pFontChar;
    s32 ch;
    u32 i;
    u32 textPrims;
    u32 stringLength;

    pFont = gFontVar.pFont;
    textPrims = 0;
    stringLength = strlen((const char *) pString);
    for (i = 0; i < stringLength; i++) {
        ch = pString[i];

        if (ch != '\n' && ch != '\r') {
            ch -= pFont->firstChar;
            pFontChar = &pFont->pCharacters[pFont->pASCIITable[ch]];
            textPrims += pFontChar->numBitmaps;
        }
    }

    return textPrims * 2 + 9 + pFont->numTextures;
}

/*
================
FontRender

Fills the list for a text. With FONT_JUSTIFY_NONE and FONT_JUSTIFY_NON_PROP the characters just follow each other, otherwise the text is broken into
lines that fit into the box. All that happens once for each picture that the characters are on, and with several fonts for each of them, as the
picture is changed as seldom as possible
================
*/
static void FontRender(sFontStr *pFontStr, unsigned char *pString)
{
    sFontClass *pFontVar = &gFontVar;    // our name
    sFont *pFont;
    sFontChar *pFontChar;
    sFontBitmap *pFontBitmap;
    s32 chWidth;
    s32 chHeight;
    u32 i;
    u32 tPage;
    u32 bitmap;
    u32 stringLength;
    s32 x;
    s32 y;
    s32 ch;
    s32 prevCh;
    s32 multiFont;
    s32 codeStringLen;
    u8 fontCode;
    bool bJap;

    pFont = pFontVar->pFont;

    y = 0;
    bJap = false;
    codeStringLen = 0;

    if (pFontVar->justify == FONT_JUSTIFY_RIGHT) {
        DMAFontSetPosition((sDMAblock *) pFontStr, 0.0f, pFontVar->y, 1.0f);
    } else {
        DMAFontSetPosition((sDMAblock *) pFontStr, pFontVar->x, pFontVar->y, 1.0f);
    }

    DMAFontSetColour((sDMAblock *) pFontStr, (s32) ((pFontVar->colour >> 16) & 0xFF), (s32) ((pFontVar->colour >> 8) & 0xFF),
            (s32) (pFontVar->colour & 0xFF), (s32) (pFontVar->colour >> 24));

    if (pFontVar->bScissor) {
        DMAFontSetScissor((sDMAblock *) pFontStr, pFontVar->boxLeft + 320, pFontVar->boxTop + 128,
                pFontVar->boxRight + 320, pFontVar->boxBottom + 128);
    } else {
        if (pFontVar->bFrontEndActive) {
            DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 214);
        } else {
            DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 240);
        }
    }

    DMAFontSetTestMode((sDMAblock *) pFontStr, 0x3000F);
    DMAFontSetTexture1((sDMAblock *) pFontStr, pFont->ppTextures[0]);
    DMAFontSetBlendMode((sDMAblock *) pFontStr, 0, 1, 0, 1, 128);

    chHeight = pFont->height;

    if (pFontVar->numFontsMulti) {
        if (pString > gLanguageVar.pLanguage->ppStringTable[0]
                && pString < gLanguageVar.pLanguage->ppStringTable[gLanguageVar.pLanguage->numStrings - 1]) {
            gLanguageVar.pFontCodes = gLanguageVar.pLanguage->ppFontCodes[0] + (u32) pString - (u32) gLanguageVar.pLanguage->ppStringTable[0];
            pFontVar->ppFontCodes = &gLanguageVar.pFontCodes;
        } else {
            pFontVar->ppFontCodes = &pFontVar->pEnglishFontCodes;
        }
    }

    if (pFontVar->numFontsMulti) {
        s32 englishCharHeight;
        s32 japCharHeight;
        s32 i;
        u8 *pCodes;

        englishCharHeight = FontGetCodeFont('b' - '0')->height;
        japCharHeight = FontGetCodeFont('0' - '0')->height;

        pCodes = *pFontVar->ppFontCodes;

        codeStringLen = strlen((const char *) pCodes);
        for (i = 0; i < codeStringLen; i++) {
            if (pCodes[i] < '0' + pFontVar->numFontsMulti - pFontVar->numFontsEnglish) {
                bJap = true;
                break;
            }
        }
        chHeight = bJap ? japCharHeight : englishCharHeight;
    }

    if (pFontVar->justify == FONT_JUSTIFY_NONE || pFontVar->justify == FONT_JUSTIFY_NON_PROP) {
        stringLength = strlen((const char *) pString);
        multiFont = 0;
        do {
            u8 numTexPages;
            sFont *pRenderFont;

            if (pFontVar->numFontsMulti) {
                pFont = pFontVar->ppFontArray[multiFont];
            }
            pRenderFont = pFont;
            numTexPages = pFont->numTextures;

            for (tPage = 0; tPage < numTexPages; tPage++) {
                bool bTextureSet;

                bTextureSet = false;
                x = 0;
                y = 0;
                prevCh = -1;

                for (i = 0; i < stringLength; i++) {
                    ch = pString[i];
                    if (pFontVar->numFontsMulti) {
                        if (i < codeStringLen) {
                            fontCode = (*pFontVar->ppFontCodes)[i] - '0';
                        } else {
                            fontCode = 255;
                        }
                        pFont = FontGetCodeFont(fontCode);
                    }

                    if (ch == '\n' || ch == '\r') {
                        x = 0;
                        y += chHeight;
                        continue;
                    }

                    ch -= pFont->firstChar;
                    pFontChar = &pFont->pCharacters[pFont->pASCIITable[ch]];

                    if (pFontVar->justify == FONT_JUSTIFY_NON_PROP) {
                        chWidth = pFontVar->nonPropWidth;
                        if (pFontChar->width < chWidth) {
                            s32 adjust;

                            adjust = (chWidth - pFontChar->width) * 0.5f;
                            x += adjust;
                            chWidth -= adjust;
                        }
                    } else {
                        chWidth = pFontChar->width;
                        if (pFontVar->flags & 1) {
                            if (prevCh >= 0) {
                                x -= pFont->pKerning[prevCh * pFont->numChars + ch];
                            }
                            prevCh = ch;
                        }
                    }

                    if (pFontVar->numFontsMulti) {
                        if (pFont != pRenderFont) {
                            x += chWidth;
                            continue;
                        }
                    }

                    for (bitmap = 0; bitmap < pFontChar->numBitmaps; bitmap++) {
                        pFontBitmap = &pFont->pBitmaps[bitmap][pFontChar->bitmapIdx[bitmap]];
                        if (pFontBitmap->textureIdx == tPage) {
                            if (!bTextureSet) {
                                DMAFontSetTexture((sDMAblock *) pFontStr, pFont->ppTextures[tPage]);
                                bTextureSet = true;
                            }
                            DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x, y + pFontChar->offset[bitmap].y,
                                    pFontBitmap->u, pFontBitmap->v);
                            DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x + pFontBitmap->width,
                                    y + pFontChar->offset[bitmap].y + pFontBitmap->height / 2,
                                    pFontBitmap->u + pFontBitmap->width, pFontBitmap->v + pFontBitmap->height);
                        }
                    }
                    x += chWidth;
                }
            }
            multiFont++;
        } while (multiFont < pFontVar->numFontsMulti);
    } else {
        unsigned char ch;
        s32 chIdx;
        u32 idx;
        u32 chWidth;
        u32 numSpaces;
        u32 wordLength;
        u32 lineLength;
        u32 wordStartIdx;
        u32 lineStartIdx;
        u32 maxLineLength;

        maxLineLength = pFontVar->boxRight - pFontVar->boxLeft;
        stringLength = strlen((const char *) pString);
        multiFont = 0;
        do {
            u8 numTexPages;
            sFont *pRenderFont;

            if (pFontVar->numFontsMulti) {
                pFont = pFontVar->ppFontArray[multiFont];
            }
            pRenderFont = pFont;
            numTexPages = pRenderFont->numTextures;

            for (tPage = 0; tPage < numTexPages; tPage++) {
                DMAFontSetTexture((sDMAblock *) pFontStr, pRenderFont->ppTextures[tPage]);

                y = 0;
                numSpaces = 0;
                wordLength = 0;
                lineLength = 0;
                wordStartIdx = 0;
                lineStartIdx = 0;

                for (idx = 0; idx < stringLength; idx++) {
                    ch = pString[idx];
                    if (pFontVar->numFontsMulti) {
                        if (idx < codeStringLen) {
                            fontCode = (*pFontVar->ppFontCodes)[idx] - '0';
                        } else {
                            fontCode = 255;
                        }
                        pFont = FontGetCodeFont(fontCode);
                    }

                    if (ch == '\n' || ch == '\r') {
                        lineLength += wordLength;
                        if (lineLength) {
                            FontRenderLine(pFontVar, pRenderFont, pFontStr, pString, y, lineStartIdx, idx, lineLength, tPage);
                        }
                        y += chHeight;
                        numSpaces = 0;
                        lineLength = 0;
                        wordLength = 0;
                        lineStartIdx = idx + 1;
                        wordStartIdx = lineStartIdx;
                        continue;
                    }

                    chIdx = ch - pFont->firstChar;
                    pFontChar = &pFont->pCharacters[pFont->pASCIITable[chIdx]];
                    chWidth = pFontChar->width;

                    if (ch == ' ') {
                        lineLength += wordLength;
                        wordLength = chWidth;
                        wordStartIdx = idx;
                        numSpaces++;
                    } else {
                        wordLength += chWidth;
                    }

                    if (lineLength + wordLength > maxLineLength) {
                        if (numSpaces == 0) {
                            // one word is wider than the box
                            DMAFreeBlock((sDMAblock **) &pFontStr);
                            pFontVar->bError = true;
                            return;
                        }

                        if (pFontVar->justify == FONT_JUSTIFY_FULL) {
                            FontRenderLineFull(pFontVar, pRenderFont, pFontStr, pString, y, lineStartIdx, wordStartIdx, lineLength, numSpaces, tPage);
                        } else {
                            FontRenderLine(pFontVar, pRenderFont, pFontStr, pString, y, lineStartIdx, wordStartIdx, lineLength, tPage);
                        }

                        chIdx = pString[wordStartIdx] - pFont->firstChar;
                        pFontChar = &pFont->pCharacters[pFont->pASCIITable[chIdx]];
                        chWidth = pFontChar->width;

                        y += chHeight;
                        numSpaces = 0;
                        lineLength = wordLength - chWidth;
                        wordLength = 0;
                        lineStartIdx = wordStartIdx + 1;
                        wordStartIdx = lineStartIdx;
                    }
                }

                lineLength += wordLength;
                FontRenderLine(pFontVar, pRenderFont, pFontStr, pString, y, lineStartIdx, idx, lineLength, tPage);
            }
            multiFont++;
        } while (multiFont < pFontVar->numFontsMulti);
    }

    pFontVar->yExtent = y + chHeight;

    DMAFontCloseString((sDMAblock *) pFontStr);
    DMAFontSetTestMode((sDMAblock *) pFontStr, 0x70000);

    if (pFontVar->bFrontEndActive) {
        DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 214);
    } else {
        DMAFontSetScissor((sDMAblock *) pFontStr, 0, 0, 640, 240);
    }

    DMAClose((sDMAblock *) pFontStr);
}

sFontClass gFontVar = { 0 };

/*
================
FontRenderLine

Adds the characters of one line that are on this picture of the font. Those from other fonts only take their room
================
*/
static void FontRenderLine(sFontClass *pFontVar, sFont *pFont, sFontStr *pFontStr,
        unsigned char *pString, s32 y, u32 lower, u32 upper, u32 lineLength, u32 tPage)
{
    sFontChar *pFontChar;
    sFontBitmap *pFontBitmap;
    u32 idx;
    u32 bitmap;
    s32 x;
    s32 chIdx;
    s32 prevChIdx;
    sFont *pRenderFont;

    x = 0;
    pRenderFont = pFont;

    switch (pFontVar->justify) {
    case FONT_JUSTIFY_LEFT:
    case FONT_JUSTIFY_FULL:
        x = 0;
        break;

    case FONT_JUSTIFY_CENTRE:
    case FONT_JUSTIFY_CENTRE_BOTH:
        x = (pFontVar->boxRight - pFontVar->boxLeft - lineLength) >> 1;
        break;

    case FONT_JUSTIFY_RIGHT:
        x = pFontVar->boxRight - lineLength;
        break;

    default:
        break;
    }

    prevChIdx = -1;

    for (idx = lower; idx < upper; idx++) {
        if (pFontVar->numFontsMulti) {
            u8 fontCode = (*pFontVar->ppFontCodes)[idx] - '0';    // our name

            pFont = FontGetCodeFont(fontCode);
        }

        chIdx = pString[idx] - pFont->firstChar;
        pFontChar = &pFont->pCharacters[pFont->pASCIITable[chIdx]];

        if (pFont->pKerning) {
            if (pFontVar->flags & 1) {
                if (prevChIdx >= 0) {
                    x -= pFont->pKerning[chIdx * pFont->numChars + prevChIdx];
                }
                prevChIdx = chIdx;
            }
        }

        if (pFontVar->numFontsMulti) {
            if (pRenderFont != pFont) {
                x += pFontChar->width;
                continue;
            }
        }

        for (bitmap = 0; bitmap < pFontChar->numBitmaps; bitmap++) {
            pFontBitmap = &pFont->pBitmaps[bitmap][pFontChar->bitmapIdx[bitmap]];

            if (pFontBitmap->textureIdx == tPage) {
                DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x, y + pFontChar->offset[bitmap].y,
                        pFontBitmap->u, pFontBitmap->v);

                DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x + pFontBitmap->width,
                        y + pFontChar->offset[bitmap].y + pFontBitmap->height / 2,
                        pFontBitmap->u + pFontBitmap->width, pFontBitmap->v + pFontBitmap->height);
            }
        }

        x += pFontChar->width;
    }
}

/*
================
FontRenderLineFull

The same for a line that fills the box: the spaces become wider, or, where they would become too wide, all characters stand further apart
================
*/
static void FontRenderLineFull(sFontClass *pFontVar, sFont *pFont, sFontStr *pFontStr,
        unsigned char *pString, s32 y, u32 lower, u32 upper, u32 lineLength, u32 numSpaces, u32 tPage)
{
    sFontChar *pFontChar;
    sFontBitmap *pFontBitmap;
    u32 idx;
    u32 width;
    u32 bitmap;
    u32 numChar;
    s32 ch;
    s32 chIdx;
    s32 prevChIdx;
    f32 x;
    f32 xChar = 0.0f;
    f32 xSpace = 1.0f;

    x = 0.0f;
    width = (pFontVar->boxRight - pFontVar->boxLeft - lineLength) >> 1;
    numChar = upper - lower;
    numSpaces--;

    if (numSpaces) {
        xSpace = (f32) width / (f32) numSpaces;
        if (xSpace > 10.0f) {
            xChar = (f32) width / (f32) numChar;
            xSpace = xChar;
        }
    } else {
        xChar = (f32) width / (f32) numChar;
    }

    prevChIdx = -1;

    for (idx = lower; idx < upper; idx++) {
        ch = pString[idx];
        chIdx = ch - pFont->firstChar;
        pFontChar = &pFont->pCharacters[pFont->pASCIITable[chIdx]];

        if (pFontVar->flags & 1) {
            if (prevChIdx >= 0) {
                x -= pFont->pKerning[chIdx * pFont->numChars + prevChIdx];
            }
            prevChIdx = chIdx;
        }

        for (bitmap = 0; bitmap < pFontChar->numBitmaps; bitmap++) {
            pFontBitmap = &pFont->pBitmaps[bitmap][pFontChar->bitmapIdx[bitmap]];

            if (pFontBitmap->textureIdx == tPage) {
                DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x + 0.5f, y + pFontChar->offset[bitmap].y,
                        pFontBitmap->u, pFontBitmap->v);

                DMAFontSetVertex((sDMAblock *) pFontStr, x + pFontChar->offset[bitmap].x + pFontBitmap->width + 0.5f,
                        y + pFontChar->offset[bitmap].y + pFontBitmap->height / 2,
                        pFontBitmap->u + pFontBitmap->width, pFontBitmap->v + pFontBitmap->height);
            }
        }

        if (ch == ' ') {
            x += pFontChar->width + xSpace;
        } else {
            x += pFontChar->width + xChar;
        }
    }
}
