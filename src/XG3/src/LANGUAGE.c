// LANGUAGE.c -- the texts of the chosen language

#include "common.h"

static sLanguage *LanguageLoad(eLanguage language);

sLanguageClass gLanguageVar;

/*
================
LanguageLvlInit

Loads the texts for a race
================
*/
void LanguageLvlInit(eLanguage language)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;

    pLanguageVar->pLanguage = LanguageLoad(language);

    pLanguageVar->bUseFontCodes = false;
}

/*
================
LanguageFrontEndInit

Takes over the texts of the menus, which are there in all languages, and chooses one
================
*/
void LanguageFrontEndInit(sLanguage **pLanguages, eLanguage language)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;
    s32 i;

    for (i = 0; i < LANGUAGE_MAX; i++) {
        pLanguageVar->pLanguages[i] = pLanguages[i];
    }

    pLanguageVar->pLanguage = pLanguageVar->pLanguages[language];

    pLanguageVar->bUseFontCodes = false;
}

/*
================
LanguageFrontEndTerm

Forgets the texts of the menus. Their memory belongs to the menus' resource file
================
*/
void LanguageFrontEndTerm(void)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;
    s32 i;

    for (i = 0; i < LANGUAGE_MAX; i++) {
        pLanguageVar->pLanguages[i] = NULL;
    }

    pLanguageVar->pLanguage = NULL;
}

/*
================
LanguageLvlTerm
================
*/
void LanguageLvlTerm(void)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;

    ResFree((void **) &pLanguageVar->pLanguage);
}

/*
================
LanguageGetText

Returns a text in the chosen language. If the texts have font codes, pFontCodes gets those of this one
================
*/
u8 *LanguageGetText(u32 textId)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;

    if (pLanguageVar->bUseFontCodes) {
        pLanguageVar->pFontCodes = pLanguageVar->pLanguage->ppFontCodes[textId];
    } else {
        pLanguageVar->pFontCodes = NULL;
    }

    return pLanguageVar->pLanguage->ppStringTable[textId];
}

/*
================
LanguageLoad

Loads the texts of a language and returns them, or NULL for a language without a file
================
*/
static sLanguage *LanguageLoad(eLanguage language)
{
    sLanguage *pLanguage = NULL;
    char *pResName;

    switch (language) {
    case LANGUAGE_ENGLISH:
        pResName = "English.LNG";
        break;
    case LANGUAGE_FRENCH:
        pResName = "French.LNG";
        break;
    case LANGUAGE_GERMAN:
        pResName = "German.LNG";
        break;
    case LANGUAGE_ITALIAN:
        pResName = "Italian.LNG";
        break;
    case LANGUAGE_SPANISH:
        pResName = "Spanish.LNG";
        break;
    default:
        return NULL;
    }

    ResLoad(pResName, (void **) &pLanguage);

    return pLanguage;
}

/*
================
LanguageFrontEndSet

Changes the language of the menus, if there are texts in it
================
*/
void LanguageFrontEndSet(eLanguage language)
{
    sLanguageClass *pLanguageVar = &gLanguageVar;

    if (pLanguageVar->pLanguages[language]) {
        pLanguageVar->pLanguage = pLanguageVar->pLanguages[language];
    }

    pLanguageVar->bUseFontCodes = false;
}
