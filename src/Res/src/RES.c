// RES.c -- loads resources: files with the data of a level, whose offsets become pointers

#include "common.h"

sResClass gResVar;

/*
================
ResInit

Sets the platform and the folder that all resources are loaded from. The names of the platforms are the same for both file systems
================
*/
void ResInit(eResPlatform platform, eResFileSystem fileSystem, char *pResDirectory)
{
    sResClass *pResVar = &gResVar;

    pResVar->platform = platform;
    pResVar->fileSystem = fileSystem;

    switch (fileSystem) {
    case RES_FILE_SYSTEM_HD:
        switch (platform) {
        case RES_PLATFORM_GB:
            pResVar->pPlatformName = "GB";
            break;
        case RES_PLATFORM_PC:
            pResVar->pPlatformName = "PC";
            break;
        case RES_PLATFORM_AGB:
            pResVar->pPlatformName = "AGB";
            break;
        case RES_PLATFORM_GBC:
            pResVar->pPlatformName = "GBC";
            break;
        case RES_PLATFORM_PS2:
            pResVar->pPlatformName = "PS2";
            break;
        case RES_PLATFORM_PSX:
            pResVar->pPlatformName = "PSX";
            break;
        case RES_PLATFORM_XBOX:
            pResVar->pPlatformName = "XBox";
            break;
        case RES_PLATFORM_GAMECUBE:
            pResVar->pPlatformName = "GameCube";
            break;
        default:
            break;
        }
        break;

    case RES_FILE_SYSTEM_CD:
        switch (platform) {
        case RES_PLATFORM_GB:
            pResVar->pPlatformName = "GB";
            break;
        case RES_PLATFORM_PC:
            pResVar->pPlatformName = "PC";
            break;
        case RES_PLATFORM_AGB:
            pResVar->pPlatformName = "AGB";
            break;
        case RES_PLATFORM_GBC:
            pResVar->pPlatformName = "GBC";
            break;
        case RES_PLATFORM_PS2:
            pResVar->pPlatformName = "PS2";
            break;
        case RES_PLATFORM_PSX:
            pResVar->pPlatformName = "PSX";
            break;
        case RES_PLATFORM_XBOX:
            pResVar->pPlatformName = "XBox";
            break;
        case RES_PLATFORM_GAMECUBE:
            pResVar->pPlatformName = "GameCube";
            break;
        default:
            break;
        }
        break;

    default:
        break;
    }

    strcpy(pResVar->resDirectory, pResDirectory);
}

/*
================
ResTerm

Does nothing
================
*/
void ResTerm(void)
{
}

/*
================
ResRegisterConstructDaemons

Sets the table of the functions that make resources ready, by their types
================
*/
void ResRegisterConstructDaemons(sResConstructor *constructorTable, u32 numConstructors)
{
    sResClass *pResVar = &gResVar;

    pResVar->pConstructors = constructorTable;
    pResVar->numConstructors = numConstructors;
}

/*
================
ResDispatchConstructDaemon

Makes a resource ready with the function for its type. Bit 1 of its address says that this is still to do
================
*/
void ResDispatchConstructDaemon(sResIndex *pIndex)
{
    sResClass *pResVar = &gResVar;
    u32 i;

    if (pResVar->numConstructors == 0) {
        pIndex->pResource = (u32 *) ((u32) pIndex->pResource & ~RES_INDEX_NOT_CONSTRUCTED);
    } else {
        for (i = 0; i < pResVar->numConstructors; i++) {
            if (*(int *) pIndex->type == *(int *) pResVar->pConstructors[i].type) {
                if (pResVar->pConstructors[i].pFnConstructDaemon) {
                    pIndex->pResource = pResVar->pConstructors[i].pFnConstructDaemon((u32 *) ((u32) pIndex->pResource
                            & ~(RES_INDEX_NOT_LOADED | RES_INDEX_NOT_CONSTRUCTED)));
                }

                return;
            }
        }

        pIndex->pResource = (u32 *) ((u32) pIndex->pResource & ~RES_INDEX_NOT_CONSTRUCTED);
        return;
    }
}

/*
================
ResProcessSection

Makes the pointers of a section out of its offsets, and its resources ready. False if the section is damaged
================
*/
bool ResProcessSection(sResIndex *pIndex, sResSection *pSection, u32 resId)
{
    sResClass *pResVar = &gResVar;
    sResFixup *pResFixups;
    sResFixup *pIntFixups;
    u32 i;
    u32 *pFixup;
    u32 resource;
    u32 checksum;
    u8 *pResource;

    pResource = pSection->pDataStart;

    checksum = ResCalcChecksum(0, (u32 *) pResource, pSection->length);
    if (checksum != pSection->checksum) {
        return false;
    }

    pResFixups = (sResFixup *) pResource;
    pIntFixups = &pResFixups[pSection->numResFixups];
    pResource = &pResource[pSection->headerLength];

    pResVar->pIndex = pIndex;

    if (pSection->flags & RES_FLAGS_DISCARDABLE) {
        for (i = resId + pSection->numResources; i > resId; i--) {
            ResDispatchConstructDaemon(&pIndex[i - 1]);
        }
    }

    for (i = 0; i < pSection->numIntFixups; i++) {
        pFixup = (u32 *) &pResource[pIntFixups[i].offset];

        *pFixup = (int) pFixup + *pFixup;
    }

    if (!(pSection->flags & RES_FLAGS_DISCARDABLE)) {
        for (i = resId + pSection->numResources; i > resId; i--) {
            if ((u32) pIndex[i - 1].pResource & RES_INDEX_NOT_CONSTRUCTED) {
                ResDispatchConstructDaemon(&pIndex[i - 1]);
            }
        }
    }

    for (i = 0; i < pSection->numResFixups; i++) {
        pFixup = (u32 *) &pResource[pResFixups[i].offset];

        resource = *pFixup;

        *pFixup = (u32) pIndex[resource].pResource;
    }

    return true;
}

/*
================
ResLoadRBF

Loads a file of the simpler kind RBF
================
*/
bool ResLoadRBF(char *pResName, void **ppResLoaded)
{
    sFMFile *pFile = NULL;
    u32 length;
    sResBlock *pResBlock;

    pResBlock = NULL;

    if (!FMOpen(&pFile, pResName, FM_PERMISSION_READ_ONLY)) {
        return false;
    }

    length = FMLength(pFile);
    if (length == 0) {
        FMClose(&pFile);
        return false;
    }

    if (!MemBlockAllocHi((memHandle *) &pResBlock, length)) {
        FMClose(&pFile);
        return false;
    }

    if (!FMRead(pFile, pResBlock, length)) {
        FMClose(&pFile);
        MemBlockFree((memHandle *) pResBlock);    // BUG: the block, not the handle &pResBlock; again below
        return false;
    }

    FMClose(&pFile);

    if (!ResFixupRBF(&pResBlock, ppResLoaded, length)) {
        MemBlockFree((memHandle *) pResBlock);
        return false;
    }

    return true;
}

/*
================
ResFixupRBF

Makes the pointers of a loaded file of this kind. False if it is damaged
================
*/
bool ResFixupRBF(sResBlock **ppResBlock, void **ppResLoaded, u32 length)
{
    sRBFHeader *pHeader;
    sResBlock *pResBlock;
    u32 i;
    u32 checksum;

    pResBlock = *ppResBlock;

    if (pResBlock->magic != 0x46425200) {    // "\0RBF"
        return false;
    }

    checksum = ResCalcChecksum(0, (u32 *) pResBlock, 8);
    if (checksum != pResBlock->checksum) {
        return false;
    }

    pHeader = (sRBFHeader *) (pResBlock + 1);

    checksum = ResCalcChecksum(0, (u32 *) pHeader, 20);
    if (checksum != pHeader->checksum) {
        return false;
    }

    checksum = ResCalcChecksum(0, (u32 *) pHeader, length - 16);
    if (checksum != pResBlock->resChecksum) {
        return false;
    }

    {
        sResFixup *pResFixups;
        sResFixup *pIntFixups;
        char *pString;
        char *pStringTable;
        u32 *pFixup;
        u32 numStrings;
        u8 *pResource;

        pResFixups = (sResFixup *) (pHeader + 1);
        pIntFixups = &pResFixups[pHeader->numResFixups];
        pStringTable = (char *) &pIntFixups[pHeader->numIntFixups];
        pResource = (u8 *) ((int) pResBlock + pHeader->offsetToResource);

        for (i = 0; i < pHeader->numIntFixups; i++) {
            pFixup = (u32 *) &pResource[pIntFixups[i].offset];

            *pFixup = (int) pFixup + *pFixup;
        }

        // these have the number of a string, and get its address
        for (i = 0; i < pHeader->numResFixups; i++) {
            pFixup = (u32 *) &pResource[pResFixups[i].offset];

            pString = pStringTable;

            numStrings = 0;

            while (numStrings != *pFixup && pResource > (u8 *) pString + 3) {
                pString = &pString[strlen(pString) + 1];

                numStrings++;
            }
            *pFixup = (u32) pString;
        }
    }

    MemBlockCompress((memHandle *) ppResBlock, pHeader->offsetToResource);

    *ppResLoaded = *ppResBlock;

    return true;
}

/*
================
ResLoadBlock

Loads a file, and makes it ready. It tries again until there is no error
================
*/
static bool ResLoadBlock(char *pResName, void **ppResLoaded)
{
    sResClass *pResVar = &gResVar;
    sResBlock *pResBlock;
    sResHeader *pResHeader;
    sResSection *pResSection;
    sResIndex *pResIndex;
    sFMFile *pFile;
    bool bCompressed;
    u32 i;
    u32 length;
    u32 checksum;
    u32 resource;
    u32 compress;
    u32 retryCount;
    u32 resProcessed;
    u8 *pRBB;

    pFile = NULL;
    compress = 0;
    retryCount = 0;
    pRBB = NULL;

    *ppResLoaded = NULL;

    if (!FMOpen(&pFile, pResName, FM_PERMISSION_READ_ONLY)) {
        return false;
    }

    length = FMLength(pFile);
    if (length == 0) {
        FMClose(&pFile);
        return false;
    }

tryAgain:
    if (!MemBlockAllocHiAlign((memHandle *) &pRBB, length, 2048)) {
        FMClose(&pFile);
        return false;
    }

    if (!FMSeek(pFile, 0, FM_SEEK_MODE_FROM_START)) {
        MemBlockFree((memHandle *) &pRBB);
        goto retry;
    }

    if (!FMReadDirect(pFile, pRBB, length)) {
        MemBlockFree((memHandle *) &pRBB);
        goto retry;
    }

    pResBlock = (sResBlock *) pRBB;

    if (pResBlock->magic != 0x42425200) {    // "\0RBB"
        MemBlockFree((memHandle *) &pRBB);
        goto retry;
    }

    checksum = ResCalcChecksum(0, (u32 *) pResBlock, 8);
    if (checksum != pResBlock->checksum) {
        MemBlockFree((memHandle *) &pRBB);
        goto retry;
    }

    bCompressed = pResBlock->size != length;

    if (bCompressed) {
        int error;
        u32 uncompSize;

        checksum = ResCalcChecksum(0, (u32 *) (pResBlock + 1), length - sizeof(sResBlock));
        if (checksum != pResBlock->resChecksum) {
            MemBlockFree((memHandle *) &pRBB);
            goto retry;
        }

        // the packed file stays at the end of the block, and is unpacked to its start
        if (!MemBlockExpand((memHandle *) &pRBB, (MAX(length, pResBlock->size) - length + 2048 + 15) & 0xFFFFFFF0)) {
            FMClose(&pFile);
            MemBlockFree((memHandle *) &pRBB);
            return false;
        }

        MemBlockMove32(pRBB, pResBlock, sizeof(sResBlock));
        uncompSize = pResBlock->size;

        error = uncompress(pRBB + sizeof(sResBlock), &uncompSize, (u8 *) (pResBlock + 1), length - sizeof(sResBlock));

        pResBlock = (sResBlock *) pRBB;

        if (error || uncompSize != pResBlock->size - sizeof(sResBlock)) {
            MemBlockFree((memHandle *) &pRBB);
            goto retry;
        }
    }

    // the pointers are still offsets from the start of the file
    pResHeader = (sResHeader *) (pResBlock + 1);
    pResSection = (sResSection *) (pResHeader + 1);
    pResIndex = (sResIndex *) &pResSection[pResHeader->numSections];

    if (!bCompressed) {
        checksum = ResCalcChecksum(0, (u32 *) pResHeader, (u32) pResSection->pDataStart - sizeof(sResBlock));
        if (checksum != pResBlock->resChecksum) {
            MemBlockFree((memHandle *) &pRBB);
            goto retry;
        }
    }

    checksum = ResCalcChecksum(0, (u32 *) pResHeader, 16);
    if (checksum != pResHeader->checksum) {
        FMClose(&pFile);    // BUG: the next try reads from the closed file; again below
        MemBlockFree((memHandle *) &pRBB);
        goto retry;
    }

    resProcessed = 0;

    for (i = 0; i < pResHeader->numSections; i++) {
        for (resource = resProcessed; resource < resProcessed + pResSection[i].numResources; resource++) {
            pResIndex[resource].pResource = (u32 *) ((u32) pResBlock
                    + (((u32) pResIndex[resource].pResource & ~(RES_INDEX_NOT_LOADED | RES_INDEX_NOT_CONSTRUCTED)) | RES_INDEX_NOT_CONSTRUCTED));
        }

        compress = (u32) pResSection[i].pDataStart + pResSection[i].headerLength;
        pResSection[i].pDataStart = (u8 *) pResBlock + (u32) pResSection[i].pDataStart;

        if (!ResProcessSection(pResIndex, &pResSection[i], resProcessed)) {
            FMClose(&pFile);
            MemBlockFree((memHandle *) &pRBB);
            goto retry;
        }

        resProcessed += pResSection[i].numResources;
    }

    // a last section that is only for the loading leaves nothing to keep
    if (pResSection[i - 1].flags == RES_FLAGS_DISCARDABLE) {
        compress = length;
    }

    FMClose(&pFile);
    goto loaded;

retry:
    retryCount++;

    if (retryCount % 6 == 0) {
        if (pResVar->pFnRetryCallback) {
            pResVar->pFnRetryCallback();
        }
    }

    goto tryAgain;

loaded:
    if (length == compress) {
        MemBlockFree((memHandle *) &pRBB);
    } else {
        MemBlockCompress((memHandle *) &pRBB, compress);
    }

    *ppResLoaded = pRBB;

    return true;
}

/*
================
ResLoad

Loads a resource by its name, from the folder of its platform
================
*/
bool ResLoad(char *pResName, void **ppResLoaded)
{
    sResClass *pResVar = &gResVar;
    char resPath[RES_MAX_PATH];

    strcpy(resPath, pResVar->resDirectory);
    strcat(resPath, pResName);
    strcat(resPath, "\\RBB\\");
    strcat(resPath, pResVar->pPlatformName);
    strcat(resPath, "\\");
    strcat(resPath, pResName);

    // in place of the three letters of its ending
    strcpy(&resPath[strlen(resPath) - 3], "RBB");

    return ResLoadBlock(resPath, ppResLoaded);
}

/*
================
ResFree

Frees a resource
================
*/
void ResFree(void **ppResBlock)
{
    MemBlockFree((memHandle *) ppResBlock);
}

/*
================
ResFixup

The address of a resource by its number. It is made ready first if need be
================
*/
void *ResFixup(u32 indexNum)
{
    sResClass *pResVar = &gResVar;
    sResIndex *pIndex;

    pIndex = &pResVar->pIndex[indexNum];

    if ((u32) pIndex->pResource & RES_INDEX_NOT_CONSTRUCTED) {
        ResDispatchConstructDaemon(pIndex);
    }

    return pIndex->pResource;
}

/*
================
ResCalcChecksum

The exclusive or of all words
================
*/
u32 ResCalcChecksum(u32 currentCheckSum, u32 *pData, u32 size)
{
    u32 i;
    u32 loop;

    loop = size >> 2;

    for (i = 0; i < loop; i++) {
        currentCheckSum ^= *pData;

        pData++;
    }

    return currentCheckSum;
}
