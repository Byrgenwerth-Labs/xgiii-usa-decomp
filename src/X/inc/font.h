// font.h -- short functions for text

#ifndef FONT_H
#define FONT_H

/*
================
FontGetCodeFont

The font that a font code stands for. The codes behind the fonts for this language stand for the font that is set
================
*/
static inline sFont *FontGetCodeFont(u8 fontCode) // our name
{
    sFontClass *pFontVar = &gFontVar;

    if (fontCode < pFontVar->numFontsMulti - pFontVar->numFontsEnglish) {
        return pFontVar->ppFontArray[fontCode];
    }

    return pFontVar->ppFontArray[pFontVar->currentMultiFont];
}

#endif
