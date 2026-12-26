// SCF.c -- the settings of the console: language, shape of the screen and the like, and a file that stands for them on Sony's T10000

#include "common.h"

const struct Index Index[7] = {
    { 0, "[SPDIF]" },
    { 1, "[ASPECT]" },
    { 2, "[LANGUAGE]" },
    { 3, "[TIMEZONE]" },
    { 4, "[SUMMERTIME]" },
    { 5, "[TIMENOTATION]" },
    { 6, "[DATENOTATION]" }
};
const struct Index Language[9] = {
    { SCF_JAPANESE_LANGUAGE, "Japanese" },
    { SCF_ENGLISH_LANGUAGE, "English" },
    { SCF_FRENCH_LANGUAGE, "French" },
    { SCF_SPANISH_LANGUAGE, "Spanish" },
    { SCF_GERMAN_LANGUAGE, "German" },
    { SCF_ITALIAN_LANGUAGE, "Italian" },
    { SCF_DUTCH_LANGUAGE, "Dutch" },
    { SCF_PORTUGUESE_LANGUAGE, "Portuguese" },
    { 8, "" }
};
const struct Index Aspect[4] = {
    { SCF_ASPECT_43, "4:3" },
    { SCF_ASPECT_FULL, "FULL" },
    { SCF_ASPECT_169, "16:9" },
    { 3, "" }
};
const struct Index Spdif[3] = {
    { SCF_SPDIF_ON, "ON" },
    { SCF_SPDIF_OFF, "OFF" },
    { 2, "" }
};
const struct Index DateNotation[4] = {
    { SCF_DATE_YYYYMMDD, "YYYY/MM/DD" },
    { SCF_DATE_MMDDYYYY, "MM/DD/YYYY" },
    { SCF_DATE_DDMMYYYY, "DD/MM/YYYY" },
    { 3, "" }
};
const struct Index SummerTime[3] = {
    { SCF_SUMMERTIME_OFF, "OFF" },
    { SCF_SUMMERTIME_ON, "ON" },
    { 2, "" }
};
const struct Index TimeNotation[3] = {
    { SCF_TIME_24HOUR, "24HOUR" },
    { SCF_TIME_12HOUR, "12HOUR" },
    { 2, "" }
};
sScfSettingsClass gScfSettingsVar;

/*
================
ScfGetSystemSettings

Asks the console for its settings and keeps them in gScfSettingsVar
================
*/
void ScfGetSystemSettings(void)
{
    sScfSettingsClass *pScfSettings = &gScfSettingsVar;

    pScfSettings->language = Language[sceScfGetLanguage()].index;
    pScfSettings->aspect = Aspect[sceScfGetAspect()].index;
    pScfSettings->spdif = Spdif[sceScfGetSpdif()].index;
    pScfSettings->dateNotation = DateNotation[sceScfGetDateNotation()].index;
    pScfSettings->summerTime = SummerTime[sceScfGetSummerTime()].index;
    pScfSettings->timeNotation = TimeNotation[sceScfGetTimeNotation()].index;
}

/*
================
ScfSetConfigFromT10KConfigFile

Sets the console to what the file T10000.scf on the host computer says. Returns whether that worked
================
*/
bool ScfSetConfigFromT10KConfigFile(void)
{
    sceScfT10kConfig config;
    char *pData = NULL;
    bool retVal = false;

    if (ScfReadT10KConfigFile("host0:X:/Dev/XG3/T10000.scf", &pData)) {
        if (ScfCopySettingsFromT10KConfigFile(pData, &config)) {
            sceScfSetT10kConfig(&config);
            retVal = true;
        }

        MemBlockFree((memHandle *) &pData);
    }

    return retVal;
}

/*
================
ScfGetT10KConfigFileSize

The size of an open file, or 0 after an error. The place in the file stays the same
================
*/
u32 ScfGetT10KConfigFileSize(s32 fd)
{
    s32 curpos;
    s32 filesize;

    curpos = sceLseek(fd, 0, SCE_SEEK_CUR);
    if (curpos < 0) {
        return 0;
    }

    filesize = sceLseek(fd, 0, SCE_SEEK_END);
    if (filesize < 0) {
        return 0;
    }

    if (sceLseek(fd, curpos, SCE_SEEK_SET) < 0) {
        return 0;
    }

    return filesize;
}

/*
================
ScfReadT10KConfigFile

Reads the whole file into new memory, with a 0 behind it. Returns false if it isn't there or there is no memory
================
*/
bool ScfReadT10KConfigFile(char *pFilename, char **ppData)
{
    s32 fileSize;
    s32 fd;

    fd = sceOpen(pFilename, SCE_RDONLY);
    if (fd < 0) {
        return false;
    }

    fileSize = ScfGetT10KConfigFileSize(fd);

    if (!MemBlockAllocLo((memHandle *) ppData, fileSize + 1)) {
        return false;    // BUG: the file stays open
    }

    if (*ppData != NULL) {
        sceLseek(fd, 0, SCE_SEEK_SET);

        sceRead(fd, *ppData, fileSize);

        (*ppData)[fileSize] = '\0';
    }

    if (fd >= 0) {
        sceClose(fd);
    }

    return true;
}

/*
================
ScfSkipComment

Puts spaces in place of the comments, which go from a # to the end of the line
================
*/
void ScfSkipComment(char *pStr)
{
    while (*pStr != '\0') {
        if (*pStr == '#') {
            do {
                *pStr++ = ' ';
            } while (*pStr != '\0' && *pStr != '\n');
        } else {
            pStr++;
        }
    }
}

/*
================
ScfSetLanguage

The number of a language, or 8 if the name isn't known
================
*/
u32 ScfSetLanguage(char *token)
{
    u8 i;

    for (i = 0; i < 8; i++) {
        if (strcmp(token, Language[i].str) == 0) {
            break;
        }
    }

    return Language[i].index;
}

/*
================
ScfSetSpdif

The number of a setting of the digital sound output, or 2 if the name isn't known
================
*/
u32 ScfSetSpdif(char *token)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if (strcmp(token, Spdif[i].str) == 0) {
            break;
        }
    }

    return Spdif[i].index;
}

/*
================
ScfSetAspect

The number of a shape of the screen, or 3 if the name isn't known
================
*/
u32 ScfSetAspect(char *token)
{
    u8 i;

    for (i = 0; i < 3; i++) {
        if (strcmp(token, Aspect[i].str) == 0) {
            break;
        }
    }

    return Aspect[i].index;
}

/*
================
ScfSetSummerTime

The number of a setting of the summer time, or 2 if the name isn't known
================
*/
u32 ScfSetSummerTime(char *token)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if (strcmp(token, SummerTime[i].str) == 0) {
            break;
        }
    }

    return SummerTime[i].index;
}

/*
================
ScfSetDateNotation

The number of a way to write dates, or 3 if the name isn't known
================
*/
u32 ScfSetDateNotation(char *token)
{
    u8 i;

    for (i = 0; i < 3; i++) {
        if (strcmp(token, DateNotation[i].str) == 0) {
            break;
        }
    }

    return DateNotation[i].index;
}

/*
================
ScfSetTimeNotation

The number of a way to write the time, or 2 if the name isn't known
================
*/
u32 ScfSetTimeNotation(char *token)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if (strcmp(token, TimeNotation[i].str) == 0) {
            break;
        }
    }

    return TimeNotation[i].index;
}

/*
================
ScfSetTimeZone

The number that the text has
================
*/
u32 ScfSetTimeZone(char *token)
{
    return atoi(token);
}

/*
================
ScfCopySettingsFromT10KConfigFile

Reads the settings out of the text of the file. Each stands behind its name in square brackets. Returns false at a word that is
no such name and doesn't stand behind one
================
*/
bool ScfCopySettingsFromT10KConfigFile(char *pData, sceScfT10kConfig *pConfig)
{
    char sep[] = "\n\t ";
    char *token;
    u32 i;
    u32 PreIndex;

    PreIndex = 7;

    ScfSkipComment(pData);

    token = strtok(pData, sep);
    while (token != NULL) {
        for (i = 0; i < 7; i++) {
            if (strcmp(token, Index[i].str) == 0) {
                break;
            }
        }

        // the name in front of this word
        switch (PreIndex) {
        case 0:
            pConfig->Spdif = ScfSetSpdif(token);
            break;
        case 1:
            pConfig->Aspect = ScfSetAspect(token);
            break;
        case 2:
            pConfig->Language = ScfSetLanguage(token);
            break;
        case 3:
            pConfig->TimeZone = ScfSetTimeZone(token);
            break;
        case 4:
            pConfig->SummerTime = ScfSetSummerTime(token);
            break;
        case 5:
            pConfig->TimeNotation = ScfSetTimeNotation(token);
            break;
        case 6:
            pConfig->DateNotation = ScfSetDateNotation(token);
            break;
        default:
            if (PreIndex == 7 && i == 7) {
                return false;
            }
            break;
        }

        PreIndex = i;
        token = strtok(NULL, sep);
    }

    return true;
}
