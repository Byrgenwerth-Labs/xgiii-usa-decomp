// CARD.c -- the memory cards: status, files and directories, each call with a version that waits and one that does not

#include "common.h"

sCardClass gCardVar;

/*
================
CardInit

Marks both cards for reading their directories again, selects card 1, and starts the memory card library
================
*/
void CardInit(void)
{
    sCardClass *pCardVar = &gCardVar;    // our name

    CardMarkAllRefreshNeeded();
    pCardVar->cardSelected = CARD_1;

    // nothing is left of what the cases did
    switch (sceMcInit()) {
    case sceMcIniSucceed:
        break;
    case sceMcIniErrKernel:
        break;
    }
}

/*
================
CardTerm

Does nothing in this version
================
*/
void CardTerm(void)
{
}

/*
================
CardGetStatus

Asks what is in a card slot and waits for the answer. Notes the status and the free clusters of the card, and that its directory has
to be read again when the card was changed. Returns the status: only a formatted card for the PlayStation 2 is okay
================
*/
eCardStatus CardGetStatus(eCard card)
{
    sCardClass *pCardVar = &gCardVar;
    s32 type;
    s32 free;
    s32 formatted;
    s32 result;

    if (sceMcGetInfo(card, 0, &type, &free, &formatted)) {
        return CARD_LIBRARY_BUG;
    }

    sceMcSync(0, NULL, &result);

    switch (result) {
    case sceMcResSucceed:
        break;

    case sceMcResChangedCard:
        pCardVar->cardDirectory[card].bRefreshNeeded = true;
        break;

    case sceMcResNoFormat:
        pCardVar->cardDirectory[card].bRefreshNeeded = true;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        return CARD_NOT_PRESENT;
    }

    switch (type) {
    case sceMcTypePS2:
        if (formatted) {
            pCardVar->cardDirectory[card].status = CARD_OKAY;
        } else {
            pCardVar->cardDirectory[card].status = CARD_UNFORMATTED;
        }

        pCardVar->cardDirectory[card].freeClusters = free;
        break;

    case sceMcTypePS1:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    case sceMcTypePDA:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;
    }

    return pCardVar->cardDirectory[card].status;
}

/*
================
CardCheckStatusASync

Starts an asynchronous query of a memory card's type, free space and format state,
writing into gCardVar. Returns true if the request is accepted
================
*/
bool CardCheckStatusASync(eCard card)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcGetInfo(card, 0, &pCardVar->type, &pCardVar->free, &pCardVar->formatted) == 0;
}

/*
================
CardGetStatusASync

Looks whether the question CardCheckStatusASync asked is answered. Returns false while it isn't. Then it notes the same things
as CardGetStatus, stores the status in *cardStatus and returns true
================
*/
bool CardGetStatusASync(eCard card, eCardStatus *cardStatus)
{
    sCardClass *pCardVar = &gCardVar;
    s32 result;

    if (!sceMcSync(1, NULL, &result)) {
        return false;
    }

    switch (result) {
    case sceMcResSucceed:
        break;

    case sceMcResChangedCard:
        pCardVar->cardDirectory[card].bRefreshNeeded = true;
        break;

    case sceMcResNoFormat:
        pCardVar->cardDirectory[card].bRefreshNeeded = true;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        *cardStatus = CARD_NOT_PRESENT;
        return true;
    }

    switch (pCardVar->type) {
    case sceMcTypePS2:
        if (pCardVar->formatted) {
            pCardVar->cardDirectory[card].status = CARD_OKAY;
        } else {
            pCardVar->cardDirectory[card].status = CARD_UNFORMATTED;
        }

        pCardVar->cardDirectory[card].freeClusters = pCardVar->free;
        break;

    case sceMcTypePS1:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    case sceMcTypePDA:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;
    }

    *cardStatus = pCardVar->cardDirectory[card].status;

    return true;
}

/*
================
CardWaitASyncFuncTerm

Blocks until the current asynchronous memory card operation finishes, discarding its result
================
*/
void CardWaitASyncFuncTerm(void)
{
    s32 result;

    sceMcSync(0, NULL, &result);
}

/*
================
CardWaitASyncFuncResult

Polls the current asynchronous memory card operation without blocking. Returns true
when it has finished and stores whether it succeeded in *result
================
*/
bool CardWaitASyncFuncResult(bool *result)
{
    s32 result1;

    if (sceMcSync(1, NULL, &result1) == 0) {
        return false;
    }

    *result = result1 == sceMcResSucceed;

    return true;
}

/*
================
CardWaitASyncWriteResult

Polls an asynchronous write without blocking. When finished, returns true, stores
the byte count in gCardVar.bytesWritten on success, and sets *result
================
*/
bool CardWaitASyncWriteResult(bool *result)
{
    sCardClass *pCardVar = &gCardVar;
    s32 bytesWritten;

    if (sceMcSync(1, NULL, &bytesWritten) == 0) {
        return false;
    }

    if (bytesWritten < 0) {
        *result = false;
    } else {
        pCardVar->bytesWritten = bytesWritten;
        *result = true;
    }

    return true;
}

/*
================
CardWaitASyncOpenResult

Polls an asynchronous file open without blocking. When finished, returns true, stores
the handle in gCardVar.fileHandle on success, and sets *result
================
*/
bool CardWaitASyncOpenResult(bool *result)
{
    sCardClass *pCardVar = &gCardVar;
    s32 fileHandle;

    if (sceMcSync(1, NULL, &fileHandle) == 0) {
        return false;
    }

    if (fileHandle < 0) {
        *result = false;
    } else {
        pCardVar->fileHandle = fileHandle;
        *result = true;
    }

    return true;
}

/*
================
CardWaitASyncExistResult

Polls an asynchronous file existence check without blocking. When finished, returns
true, stores the open handle in gCardVar.fileHandle on success, and sets *result
================
*/
bool CardWaitASyncExistResult(bool *result)
{
    sCardClass *pCardVar = &gCardVar;
    s32 fileHandle;

    if (sceMcSync(1, NULL, &fileHandle) == 0) {
        return false;
    }

    if (fileHandle < 0) {
        *result = false;
    } else {
        pCardVar->fileHandle = fileHandle;
        *result = true;
    }

    return true;
}

/*
================
CardFileRenameASync

Starts an asynchronous rename of a file on the given memory card. Returns true if the request is accepted
================
*/
bool CardFileRenameASync(eCard card, char *oldName, char *newName)
{
    return sceMcRename(card, 0, oldName, newName) == 0;
}

/*
================
CardFormatASync

Starts an asynchronous format of the given memory card. Returns true if the request is accepted
================
*/
bool CardFormatASync(eCard card)
{
    return sceMcFormat(card, 0) == 0;
}

/*
================
CardUnFormat

Unformats the given memory card synchronously. Returns true if both the request and the unformat operation succeed
================
*/
bool CardUnFormat(eCard card)
{
    s32 result;

    if (sceMcUnformat(card, 0) != 0) {
        return false;
    }

    sceMcSync(0, NULL, &result);

    return result == sceMcResSucceed;
}

/*
================
CardGetDirectory

Reads up to maxEnt directory entries matching name on the given memory card synchronously
into dirTable. Stores the number of entries found (or 0 on failure) in gCardVar and returns
whether the read succeeded
================
*/
bool CardGetDirectory(eCard card, char *name, s32 maxEnt, sceMcTblGetDir *dirTable)
{
    sCardClass *pCardVar = &gCardVar;
    s32 entriesFound;

    if (sceMcGetDir(card, 0, name, 0, maxEnt, dirTable) == 0) {
        sceMcSync(0, NULL, &entriesFound);

        if (entriesFound >= 0) {
            pCardVar->cardDirectory[card].entriesFound = entriesFound;
            return true;
        }
    }

    pCardVar->cardDirectory[card].entriesFound = 0;
    return false;
}

/*
================
CardGetDirectoryASync

Starts an asynchronous directory read of up to maxEnt entries matching name on the given
memory card into dirTable. Resets entriesFound to 0 and returns false if the request fails
================
*/
bool CardGetDirectoryASync(eCard card, char *name, s32 maxEnt, sceMcTblGetDir *dirTable)
{
    sCardClass *pCardVar = &gCardVar;

    if (sceMcGetDir(card, 0, name, 0, maxEnt, dirTable) != 0) {
        pCardVar->cardDirectory[card].entriesFound = 0;
        return false;
    }

    return true;
}

/*
================
CardWaitASyncGetDirResult

Polls an asynchronous directory read without blocking. Returns true when it has
finished and stores the raw library result in *result
================
*/
bool CardWaitASyncGetDirResult(s32 *result)
{
    s32 result1;

    if (sceMcSync(1, NULL, &result1) == 0) {
        return false;
    }

    *result = result1;

    return true;
}

/*
================
CardCreateIconHeader

Fills in the icon.sys of a save: the title in Shift JIS with the position of its line break, the four colours of the background and
how far they shine through, the three lights, the ambient light and the names of the icon files for viewing, copying and deleting
================
*/
void CardCreateIconHeader(sceMcIconSys *pIcon, sceVu0IVECTOR *pBgColor, sceVu0FVECTOR *pLightDir, sceVu0FVECTOR *pLightCol, sceVu0FVECTOR *pAmbient,
                          char *title, char **iconName, u32 bgTrans, u16 lineBreakPos)
{
    memset(pIcon, 0, sizeof(*pIcon));

    strcpy(pIcon->Head, "PS2D");
    strncpy(pIcon->TitleName, title, 32);

    ASCIIStringToJIS(title, (u16 *) pIcon->TitleName, 32);

    pIcon->OffsLF = lineBreakPos;
    pIcon->TransRate = bgTrans;

    memcpy(pIcon->BgColor, pBgColor, sizeof(pIcon->BgColor));
    memcpy(pIcon->LightDir, pLightDir, sizeof(pIcon->LightDir));
    memcpy(pIcon->LightColor, pLightCol, sizeof(pIcon->LightColor));
    memcpy(pIcon->Ambient, pAmbient, sizeof(pIcon->Ambient));

    strcpy(pIcon->FnameView, iconName[0]);
    strcpy(pIcon->FnameCopy, iconName[1]);
    strcpy(pIcon->FnameDel, iconName[2]);
}

/*
================
CardOpenFileASync

Starts an asynchronous open of fileName on the given memory card with the given library flags.
Returns true if the request is accepted
================
*/
bool CardOpenFileASync(eCard card, char *fileName, u32 flags)
{
    return sceMcOpen(card, 0, fileName, flags) == 0;
}

/*
================
CardCloseFileASync

Starts an asynchronous close of the currently open memory card file handle in gCardVar.
Returns true if the request is accepted
================
*/
bool CardCloseFileASync(void)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcClose(pCardVar->fileHandle) == 0;
}

/*
================
CardWriteDataASync

Starts an asynchronous write of numBytes from pData to the currently open file handle in gCardVar.
card and fileName are ignored. Returns true if the request is accepted
================
*/
bool CardWriteDataASync(eCard card, char *fileName, u32 numBytes, u8 *pData)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcWrite(pCardVar->fileHandle, pData, numBytes) == 0;
}

/*
================
CardFileExistsASync

Starts an asynchronous check for whether fileName exists on the given memory card by opening it
for writing. Returns true if the request is accepted
================
*/
bool CardFileExistsASync(eCard card, char *fileName)
{
    return sceMcOpen(card, 0, fileName, SCE_WRONLY) == 0;
}

/*
================
CardFileExists

Checks synchronously whether fileName exists on the given memory card by opening it for writing
and closing it again. Returns true if the file is opened and closed without error
================
*/
bool CardFileExists(eCard card, char *fileName)
{
    s32 descriptor;
    u32 result;

    if (sceMcOpen(card, 0, fileName, SCE_WRONLY) != 0) {
        return false;
    }

    sceMcSync(0, NULL, &descriptor);

    if (descriptor < 0) {
        return false;
    }

    sceMcClose(descriptor);

    sceMcSync(0, NULL, (s32 *) &result);

    return result == sceMcResSucceed;
}

/*
================
CardFileEraseASync

Starts an asynchronous deletion of fileName from the given memory card.
Returns true if the request is accepted
================
*/
bool CardFileEraseASync(eCard card, char *fileName)
{
    return sceMcDelete(card, 0, fileName) == 0;
}

/*
================
CardReadData

Reads numBytes from fileName on the given memory card synchronously into pData after checking
that the file exists. Returns true if the file is read completely and closed without error
================
*/
bool CardReadData(eCard card, char *fileName, u32 numBytes, u8 *pData)
{
    s32 descriptor;
    u32 len;
    u32 result;

    if (!CardFileExists(card, fileName)) {
        return false;
    }

    if (sceMcOpen(card, 0, fileName, SCE_RDONLY) != 0) {
        return false;
    }

    sceMcSync(0, NULL, &descriptor);

    if (descriptor < 0) {
        return false;
    }

    if (sceMcRead(descriptor, pData, numBytes) != 0) {
        sceMcClose(descriptor);
        return false;
    }

    sceMcSync(0, NULL, (s32 *) &len);

    sceMcClose(descriptor);

    sceMcSync(0, NULL, (s32 *) &result);

    if (result != sceMcResSucceed || numBytes != len) {
        return false;
    }

    return true;
}

/*
================
CardMarkAllRefreshNeeded

Marks both memory card directories in gCardVar as needing a refresh
================
*/
void CardMarkAllRefreshNeeded(void)
{
    sCardClass *pCardVar = &gCardVar;
    u32 i;

    for (i = 0; i < CARD_MAX; i++) {
        pCardVar->cardDirectory[i].bRefreshNeeded = true;
    }
}

/*
================
CardCreateDirectoryASync

Starts an asynchronous creation of dirName on the given memory card.
Returns true if the request is accepted
================
*/
bool CardCreateDirectoryASync(eCard card, char *dirName)
{
    return sceMcMkdir(card, 0, dirName) == 0;
}

/*
================
CardChangeDirectoryASync

Starts an asynchronous change of the current directory on the given memory card to path,
writing the resulting path into pwd if provided. Returns true if the request is accepted
================
*/
bool CardChangeDirectoryASync(eCard card, char *path, char *pwd)
{
    return sceMcChdir(card, 0, path, pwd) == 0;
}

/*
================
CardChangeDirectory

Changes the current directory on the given memory card synchronously to path, writing the
resulting path into pwd if provided. Returns true if both the request and operation succeed
================
*/
bool CardChangeDirectory(eCard card, char *path, char *pwd)
{
    s32 result;

    if (sceMcChdir(card, 0, path, pwd) != 0) {
        return false;
    }

    sceMcSync(0, NULL, &result);

    return result == sceMcResSucceed;
}
