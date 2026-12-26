// FM.c -- files: from the PC through Sony's functions, from the disc by sector, with a list of all its files that is made at the start. And a queue
// of files that are read one after the other while the game goes on

#include "common.h"

static void FMReadConcurrentCallbackFunc(int reason);
static void FMReadDirectConcurrentCallbackFunc(int reason);
static char *FMFilename(char *pFilename);
static bool FMFileFetchSectors(u32 sectorNum, u8 *pBuffer, u32 count);
static bool FMFileFetchSectorsASync(u32 sectorNum, u8 *pBuffer, u32 count);
static bool FMCheckDiscISO(void);
static bool FMGetRootDirDetails(u32 *secNum, u32 *numSectors);
static bool FMBuildFileCacheList(u32 startSector, u32 numSectors);
static void FMDeleteCacheList(void);
static bool FMAddFileToCacheList(char *filename, u32 start, u32 length);
static void FMQueueStatistics(void);

sFMClass gFMVar;
static u8 gCallbackStack[8192];

/*
================
FMInit

Starts without files. For the disc it reads all directories first. Returns false if that fails. maxOpen is only kept
================
*/
bool FMInit(eFMFileSystem fileSystem, u32 maxOpen)
{
    sFMClass *pFMVar = &gFMVar;

    pFMVar->fileSystem = fileSystem;
    pFMVar->pFileCacheList = NULL;
    pFMVar->pFiles = NULL;
    pFMVar->maxOpen = maxOpen;
    pFMVar->numOpen = 0;
    pFMVar->pReadBuffer = NULL;
    pFMVar->readBufferSize = 0;

    pFMVar->concurReadQueue.queueLen = 0;
    pFMVar->concurReadQueue.bError = false;
    pFMVar->concurReadQueue.bFinished = false;
    pFMVar->concurReadQueue.bLoading = false;
    pFMVar->concurReadQueue.currentUsage = 0;
    pFMVar->concurReadQueue.ticksBusy = 0;
    pFMVar->concurReadQueue.ticksIdle = 0;
    pFMVar->concurReadQueue.ticksWatch = 150;

    pFMVar->concurReadInfo.cdError = 0;

    if (fileSystem == FM_FILE_SYSTEM_CD) {
        u32 startSector;
        u32 numSectors;
        s32 threadId;    // our name

        sceCdInitEeCB(0, gCallbackStack, sizeof(gCallbackStack));
        threadId = GetThreadId();    // our name
        ChangeThreadPriority(threadId, 1);

        if (!FMCheckDiscISO()) {
            return false;
        }

        if (!FMGetRootDirDetails(&startSector, &numSectors)) {
            return false;
        }

        if (!FMBuildFileCacheList(startSector, numSectors)) {
            return false;
        }
    }

    return true;
}

/*
================
FMTerm

Closes the files and forgets the disc's directories
================
*/
void FMTerm(void)
{
    sFMClass *pFMVar = &gFMVar;

    FMCloseAll();

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_CD) {
        FMDeleteCacheList();
    }
}

/*
================
FMPrepare

Gets the buffer that FMRead and FMReadConcurrent need for the disc, of whole sectors
================
*/
bool FMPrepare(u32 size)
{
    sFMClass *pFMVar = &gFMVar;
    u32 bufferSize;

    if (size & 2047) {
        bufferSize = (size - 2047) & ~2047;    // BUG: + was meant, so the buffer is one or two sectors too small
    } else {
        bufferSize = size;
    }

    if (!MemBlockAllocLo((memHandle *) &pFMVar->pReadBuffer, bufferSize)) {
        return false;
    }

    pFMVar->readBufferSize = bufferSize;

    return true;
}

/*
================
FMUnPrepare

Frees the buffer
================
*/
void FMUnPrepare(void)
{
    sFMClass *pFMVar = &gFMVar;

    MemBlockFree((memHandle *) &pFMVar->pReadBuffer);
    pFMVar->readBufferSize = 0;
}

/*
================
FMOpen

Opens a file. On the disc it is looked up in the list of all files, and perms doesn't matter. FM_PERMISSION_WRITE_ONLY empties it
================
*/
bool FMOpen(sFMFile **ppFile, char *pFilename, eFMPermissions perms)
{
    sFMClass *pFMVar = &gFMVar;
    sFMFile *pFile = NULL;
    s32 handle = 0;
    u32 startSector = 0;
    u32 length = 0;

    pFilename = FMFilename(pFilename);

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        switch (perms) {
        case FM_PERMISSION_READ_ONLY:
            handle = sceOpen(pFilename, SCE_RDONLY);
            break;
        case FM_PERMISSION_WRITE_ONLY:
            handle = sceOpen(pFilename, SCE_WRONLY | SCE_TRUNC);
            break;
        case FM_PERMISSION_READ_WRITE:
            handle = sceOpen(pFilename, SCE_RDWR);
            break;
        case FM_PERMISSION_CREATE:
            handle = sceOpen(pFilename, SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
            break;
        default:
            return false;
        }

        if (handle < 0) {
            return false;
        }
    } else {
        sFMFileCache *pCacheFile;
        bool bFileInCache = false;

        for (pCacheFile = pFMVar->pFileCacheList; pCacheFile != NULL; pCacheFile = pCacheFile->pNext) {
            if (strcmp(pCacheFile->filename, pFilename) == 0) {
                startSector = pCacheFile->start;
                length = pCacheFile->length;
                bFileInCache = true;
                break;
            }
        }

        if (!bFileInCache) {
            return false;
        }
    }

    if (!MemBlockAllocLo((memHandle *) &pFile, sizeof(sFMFile))) {
        return false;
    }

    pFile->pPrev = NULL;
    pFile->pNext = pFMVar->pFiles;
    if (pFMVar->pFiles != NULL) {
        pFMVar->pFiles->pPrev = pFile;
    }
    pFMVar->pFiles = pFile;

    pFile->perms = perms;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        pFile->handle = handle;
        pFile->start = 0;
        pFile->offset = 0;

        FMSeek(pFile, 0, FM_SEEK_MODE_FROM_END);
        pFile->length = FMOffset(pFile);
        FMSeek(pFile, 0, FM_SEEK_MODE_FROM_START);
    } else {
        pFile->handle = 0;
        pFile->start = startSector;
        pFile->length = length;
        pFile->offset = 0;

        FMSeek(pFile, 0, FM_SEEK_MODE_FROM_START);
    }

    *ppFile = pFile;
    pFMVar->numOpen++;

    return true;
}

/*
================
FMClose

Closes a file and takes it out of the list of open files. *ppFile is NULL afterwards
================
*/
void FMClose(sFMFile **ppFile)
{
    sFMClass *pFMVar = &gFMVar;
    sFMFile *pFile;
    sFMFile *pPrev;
    sFMFile *pNext;

    pFile = *ppFile;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        sceClose(pFile->handle);
    }

    pPrev = pFile->pPrev;
    pNext = pFile->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    }
    if (pNext != NULL) {
        pNext->pPrev = pPrev;
    }

    MemBlockFree((memHandle *) ppFile);

    if (pFMVar->pFiles == pFile) {
        pFMVar->pFiles = pNext;
    }

    pFMVar->numOpen--;
}

/*
================
FMCloseAll

Closes the last file that was opened
================
*/
void FMCloseAll(void)
{
    sFMClass *pFMVar = &gFMVar;

    // BUG: FMClose sets the start of the list to NULL here, so the loop ends after one file
    while (pFMVar->pFiles != NULL) {
        FMClose(&pFMVar->pFiles);
    }
}

/*
================
FMRead

Reads from the file's place onwards. From the disc the sectors go through the buffer that FMPrepare gets
================
*/
bool FMRead(sFMFile *pFile, void *pBuffer, u32 bytesToRead)
{
    sFMClass *pFMVar = &gFMVar;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        return sceRead(pFile->handle, pBuffer, bytesToRead) == bytesToRead;
    } else {
        u32 bytesLeft;
        u32 bytesToCopy;
        u32 startSector;
        u32 sectorsToRead;
        u32 offset;

        bytesLeft = bytesToRead;
        offset = pFile->offset & 2047;
        startSector = pFile->offset / 2048 + pFile->start;

        while (bytesLeft != 0) {
            sectorsToRead = (bytesLeft + 2047) & ~2047;
            sectorsToRead /= 2048;
            if (sectorsToRead > pFMVar->readBufferSize / 2048) {
                sectorsToRead = pFMVar->readBufferSize / 2048;
            }

            if (!FMFileFetchSectors(startSector, pFMVar->pReadBuffer, sectorsToRead)) {
                return false;
            }

            if (sectorsToRead * 2048 < bytesLeft) {
                bytesToCopy = sectorsToRead * 2048 - offset;
            } else {
                bytesToCopy = bytesLeft;    // BUG: without regard to offset, so the end can lie in a sector that wasn't read
            }

            MemBlockCopy32(pBuffer, &pFMVar->pReadBuffer[offset], bytesToCopy);

            pBuffer = (u8 *) pBuffer + bytesToCopy;
            bytesLeft -= bytesToCopy;
            startSector += sectorsToRead;
            offset = 0;
        }

        pFile->offset += bytesToRead;

        return true;
    }
}

/*
================
FMReadConcurrent

Starts to read through FMPrepare's buffer and returns at once. The function is called at the end. Only one such read can go on at a time.
Files on the PC are read before it returns
================
*/
bool FMReadConcurrent(sFMFile *pFile, void *pBuffer, u32 bytesToRead, pFnFMCallback pFnCallback)
{
    sFMClass *pFMVar = &gFMVar;
    sFMConcurReadInfo *pConcurReadInfo = &pFMVar->concurReadInfo;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        if (sceRead(pFile->handle, pBuffer, bytesToRead) == bytesToRead) {
            pFnCallback();
            return true;
        }

        return false;
    } else {
        u32 sectorsToRead;

        if (pConcurReadInfo->pFnCallback != NULL) {
            return false;
        }

        pConcurReadInfo->bytesLeft = bytesToRead;
        pConcurReadInfo->pBuffer = pBuffer;
        pConcurReadInfo->pFile = pFile;
        pConcurReadInfo->offset = pFile->offset & 2047;
        pConcurReadInfo->startSector = pFile->offset / 2048 + pFile->start;

        sectorsToRead = bytesToRead + 2047;
        sectorsToRead /= 2048;
        if (sectorsToRead > pFMVar->readBufferSize / 2048) {
            sectorsToRead = pFMVar->readBufferSize / 2048;
        }
        pConcurReadInfo->sectorsToRead = sectorsToRead;

        sceCdCallback(FMReadConcurrentCallbackFunc);

        if (!FMFileFetchSectorsASync(pConcurReadInfo->startSector, pFMVar->pReadBuffer, pConcurReadInfo->sectorsToRead)) {
            sceCdCallback(NULL);
            return false;
        }

        pConcurReadInfo->pFnCallback = pFnCallback;

        return true;
    }
}

/*
================
FMReadConcurrentCallbackFunc

The disc's drive calls this when a part of FMReadConcurrent's file is there: takes it out of the buffer and starts the next part. At the end,
or if that fails, it calls the function
================
*/
static void FMReadConcurrentCallbackFunc(int reason)
{
    sFMClass *pFMVar = &gFMVar;
    sFMConcurReadInfo *pConcurReadInfo = &pFMVar->concurReadInfo;
    u32 bytesToCopy;
    u32 sectorsToRead;

    if (pConcurReadInfo->sectorsToRead * 2048 < pConcurReadInfo->bytesLeft) {
        bytesToCopy = pConcurReadInfo->sectorsToRead * 2048 - pConcurReadInfo->offset;
    } else {
        bytesToCopy = pConcurReadInfo->bytesLeft;    // BUG: the same as in FMRead
    }

    MemBlockCopy32(pConcurReadInfo->pBuffer, &pFMVar->pReadBuffer[pConcurReadInfo->offset], bytesToCopy);

    pConcurReadInfo->pFile->offset += bytesToCopy;
    pConcurReadInfo->bytesLeft -= bytesToCopy;
    pConcurReadInfo->pBuffer = (u8 *) pConcurReadInfo->pBuffer + bytesToCopy;

    if (pConcurReadInfo->bytesLeft != 0) {
        pConcurReadInfo->startSector += pConcurReadInfo->sectorsToRead;
        pConcurReadInfo->offset = 0;

        sectorsToRead = pConcurReadInfo->bytesLeft + 2047;
        sectorsToRead /= 2048;
        if (sectorsToRead > pFMVar->readBufferSize / 2048) {
            sectorsToRead = pFMVar->readBufferSize / 2048;
        }
        pConcurReadInfo->sectorsToRead = sectorsToRead;

        if (FMFileFetchSectorsASync(pConcurReadInfo->startSector, pFMVar->pReadBuffer, pConcurReadInfo->sectorsToRead)) {
            return;
        }
    }

    sceCdCallback(NULL);
    pConcurReadInfo->pFnCallback();
    pConcurReadInfo->pFnCallback = NULL;
}

/*
================
FMReadDirect

Reads whole sectors straight into pBuffer, from the start of the sector that the file's place is in
================
*/
bool FMReadDirect(sFMFile *pFile, void *pBuffer, u32 bytesToRead)
{
    sFMClass *pFMVar = &gFMVar;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        return sceRead(pFile->handle, pBuffer, bytesToRead) == bytesToRead;
    } else {
        u32 startSector;
        u32 sectorsLeft;

        if ((bytesToRead & 2047) == 0) {
            sectorsLeft = bytesToRead / 2048;
        } else {
            sectorsLeft = (bytesToRead + 2047) / 2048;
        }

        startSector = pFile->offset / 2048 + pFile->start;

        while (sectorsLeft != 0) {
            if (!FMFileFetchSectors(startSector, pBuffer, sectorsLeft)) {
                return false;
            }
            sectorsLeft = 0;
        }

        pFile->offset += bytesToRead;

        return true;
    }
}

/*
================
FMReadDirectConcurrent

Starts to read whole sectors straight into pBuffer and returns at once. The function is called at the end. Only one such read can go on at a
time. Files on the PC are read before it returns
================
*/
bool FMReadDirectConcurrent(sFMFile *pFile, void *pBuffer, u32 bytesToRead, pFnFMCallback pFnCallback)
{
    sFMClass *pFMVar = &gFMVar;
    sFMConcurReadInfo *pConcurReadInfo = &pFMVar->concurReadInfo;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        if (sceRead(pFile->handle, pBuffer, bytesToRead) == bytesToRead) {
            pFnCallback();
            return true;
        }

        return false;
    } else {
        u32 sectorsToRead;

        if (pConcurReadInfo->pFnCallback != NULL) {
            return false;
        }

        if ((bytesToRead & 2047) == 0) {
            sectorsToRead = bytesToRead / 2048;
        } else {
            sectorsToRead = (bytesToRead + 2047) / 2048;
        }

        pConcurReadInfo->sectorsToRead = sectorsToRead;
        pConcurReadInfo->bytesLeft = bytesToRead;
        pConcurReadInfo->pFile = pFile;
        pConcurReadInfo->offset = pFile->offset & 2047;
        pConcurReadInfo->startSector = pFile->offset / 2048 + pFile->start;
        pConcurReadInfo->pFnCallback = pFnCallback;

        sceCdCallback(FMReadDirectConcurrentCallbackFunc);

        if (!FMFileFetchSectorsASync(pConcurReadInfo->startSector, pBuffer, pConcurReadInfo->sectorsToRead)) {
            pConcurReadInfo->pFnCallback = NULL;
            return false;
        }

        return true;
    }
}

/*
================
FMReadDirectConcurrentCallbackFunc

The disc's drive calls this when FMReadDirectConcurrent's file is there: keeps the error, if there was one, and calls the function
================
*/
static void FMReadDirectConcurrentCallbackFunc(int reason)
{
    sFMConcurReadInfo *pConcurReadInfo = &gFMVar.concurReadInfo;

    pConcurReadInfo->cdError = sceCdGetError();

    if (pConcurReadInfo->pFnCallback != NULL) {
        pConcurReadInfo->pFile->offset += pConcurReadInfo->sectorsToRead * 2048;
        pConcurReadInfo->pFnCallback();
        pConcurReadInfo->pFnCallback = NULL;
    }
}

/*
================
FMWrite

Writes to a file on the PC. The disc can't be written to
================
*/
bool FMWrite(sFMFile *pFile, void *pBuffer, u32 bytesToWrite)
{
    sFMClass *pFMVar = &gFMVar;    // our name

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        return sceWrite(pFile->handle, pBuffer, bytesToWrite) == bytesToWrite;
    } else {
        return false;
    }
}

/*
================
FMSeek

Moves the place where the next read or write begins. On the disc it returns false, and moves nothing, if that place lies behind the end
================
*/
bool FMSeek(sFMFile *pFile, s32 offset, eFMSeekMode seekMode)
{
    sFMClass *pFMVar = &gFMVar;

    if (pFMVar->fileSystem == FM_FILE_SYSTEM_HD) {
        switch (seekMode) {
        case FM_SEEK_MODE_FROM_START:
            pFile->offset = sceLseek(pFile->handle, offset, SCE_SEEK_SET);
            break;
        case FM_SEEK_MODE_FROM_CURRENT:
            pFile->offset = sceLseek(pFile->handle, offset, SCE_SEEK_CUR);
            break;
        case FM_SEEK_MODE_FROM_END:
            pFile->offset = sceLseek(pFile->handle, offset, SCE_SEEK_END);
            break;
        default:
            break;
        }

        if (pFile->offset == -1) {
            pFile->offset = sceLseek(pFile->handle, offset, SCE_SEEK_SET);
        }

        return pFile->offset != -1;
    } else {
        switch (seekMode) {
        case FM_SEEK_MODE_FROM_START:
            if (offset > pFile->length) {
                return false;
            }
            pFile->offset = offset;
            break;
        case FM_SEEK_MODE_FROM_CURRENT:
            if (pFile->offset + offset > pFile->length) {
                return false;
            }
            pFile->offset += offset;
            break;
        case FM_SEEK_MODE_FROM_END:
            if (offset > 0) {
                return false;
            }
            pFile->offset = pFile->length + offset;
            break;
        default:
            break;
        }

        return true;
    }
}

/*
================
FMLength

The length of a file
================
*/
u32 FMLength(sFMFile *pFile)
{
    return pFile->length;
}

/*
================
FMOffset

Where the next read or write begins
================
*/
u32 FMOffset(sFMFile *pFile)
{
    return pFile->offset;
}

/*
================
FMExists

Whether there is a file of this name
================
*/
bool FMExists(char *pFilename)
{
    sFMFile *pFile = NULL;

    if (FMOpen(&pFile, pFilename, FM_PERMISSION_READ_ONLY)) {
        FMClose(&pFile);
        return true;
    }

    return false;
}

/*
================
FMGetTime

Does nothing in this version
================
*/
bool FMGetTime(char *pFilename, u32 *pTime)
{
    return false;
}

/*
================
FMDelete

Does nothing in this version
================
*/
bool FMDelete(char *pFilename)
{
    return false;
}

/*
================
FMFilename

The name as Sony's functions want it, in memory that the next call uses again: with "host:" in front for the PC. For the disc it is in capitals, and
has the version behind it. pFilename itself is changed to capitals, too
================
*/
static char *FMFilename(char *pFilename)
{
    static char filename[256];
    sFMClass *pFMVar = &gFMVar;    // our name

    switch (pFMVar->fileSystem) {
    case FM_FILE_SYSTEM_HD:
        strcpy(filename, "host:");
        strcat(filename, pFilename);
        break;
    case FM_FILE_SYSTEM_CD:
        strupr(pFilename);
        strcpy(filename, pFilename);
        strcat(filename, ";1");
        break;
    default:
        break;
    }

    return filename;
}

/*
================
FMFileFetchSectors

Reads sectors from the disc and waits until they are there. Returns false if the drive doesn't take the command for half a second
================
*/
static bool FMFileFetchSectors(u32 sectorNum, u8 *pBuffer, u32 count)
{
    sceCdRMode mode;
    u32 retries;

    mode.trycount = 32;
    mode.spindlctrl = SCECdSpinNom;
    mode.datapattern = SCECdSecS2048;

    retries = 0;
    while (retries < 30) {
        if (sceCdRead(sectorNum, count, pBuffer, &mode) == 1) {
            break;
        }

        retries++;
        sceGsSyncV(0);
    }

    if (retries == 30) {
        return false;
    }

    while (sceCdSync(1)) {
        sceGsSyncV(0);
    }

    return true;
}

/*
================
FMFileFetchSectorsASync

Starts to read sectors from the disc. The function that sceCdCallback has set is called at the end
================
*/
static bool FMFileFetchSectorsASync(u32 sectorNum, u8 *pBuffer, u32 count)
{
    sceCdRMode mode;

    mode.trycount = 32;
    mode.spindlctrl = SCECdSpinNom;
    mode.datapattern = SCECdSecS2048;

    return sceCdRead(sectorNum, count, pBuffer, &mode) == 1;
}

/*
================
FMCheckDiscISO

Whether the disc has a file system after ISO 9660: sector 16 says so
================
*/
static bool FMCheckDiscISO(void)
{
    u8 *pBuffer = NULL;
    bool bRetVal = false;

    if (!MemBlockAllocLo((memHandle *) &pBuffer, 2048)) {
        return false;
    }

    if (!FMFileFetchSectors(16, pBuffer, 1)) {
        MemBlockFree((memHandle *) &pBuffer);
        return false;
    }

    if (strncmp(&pBuffer[1], "CD001", 5) == 0) {
        bRetVal = true;
    }

    MemBlockFree((memHandle *) &pBuffer);

    return bRetVal;
}

/*
================
FMGetRootDirDetails

Where the disc's main directory is, and how many sectors it has. Sector 16 has its entry
================
*/
static bool FMGetRootDirDetails(u32 *secNum, u32 *numSectors)
{
    u8 *pBuffer = NULL;

    if (!MemBlockAllocLo((memHandle *) &pBuffer, 2048)) {
        return false;
    }

    if (!FMFileFetchSectors(16, pBuffer, 1)) {
        MemBlockFree((memHandle *) &pBuffer);
        return false;
    }

    *secNum = pBuffer[158] + (pBuffer[159] << 8) + (pBuffer[160] << 16) + (pBuffer[161] << 24);
    *numSectors = pBuffer[166] + (pBuffer[167] << 8) + (pBuffer[168] << 16) + (pBuffer[169] << 24);
    *numSectors /= 2048;

    MemBlockFree((memHandle *) &pBuffer);

    return true;
}

/*
================
FMBuildFileCacheList

Puts all files of the disc into the list. It starts with the main directory and goes through the others as it finds them
================
*/
static bool FMBuildFileCacheList(u32 startSector, u32 numSectors)
{
    sFMDirInfo *pDirInfo = NULL;
    u32 i;
    u32 j;
    u32 first;
    u32 last;
    u32 startSec;
    u32 numSec;
    u32 pos;
    u32 length;
    u32 toDoNdx;
    u32 doNextNdx;
    u8 *pBuffer = NULL;
    char filename[256];

    if (!MemBlockAllocLo((memHandle *) &pDirInfo, 256 * sizeof(sFMDirInfo))) {
        return false;
    }

    if (!MemBlockAllocLo((memHandle *) &pBuffer, 2048)) {
        return false;    // BUG: pDirInfo stays
    }

    doNextNdx = 0;

    strcpy(pDirInfo[0].dirName, "\\");
    pDirInfo[0].startSector = startSector;
    pDirInfo[0].numSectors = numSectors;

    toDoNdx = 1;

    while (doNextNdx != toDoNdx) {
        startSec = pDirInfo[doNextNdx].startSector;
        numSec = pDirInfo[doNextNdx].numSectors;

        for (i = 0; i < numSec; i++) {
            j = 0;

            if (!FMFileFetchSectors(startSec + i, pBuffer, 1)) {
                MemBlockFree((memHandle *) &pBuffer);
                MemBlockFree((memHandle *) &pDirInfo);
                return false;
            }

            while (pBuffer[j] != 0) {
                pos = pBuffer[j + 2] + (pBuffer[j + 3] << 8) + (pBuffer[j + 4] << 16) + (pBuffer[j + 5] << 24);
                length = pBuffer[j + 10] + (pBuffer[j + 11] << 8) + (pBuffer[j + 12] << 16) + (pBuffer[j + 13] << 24);

                first = j + 33;
                last = j + 32 + pBuffer[j + 32];

                // the first two entries stand for the directory itself and the one above it
                if (pBuffer[j + 32] != 1 || pBuffer[j + 33] != 0) {
                    if (pBuffer[j + 32] != 1 || pBuffer[j + 33] != 1) {
                        if (pBuffer[j + 25] & 2) {
                            pDirInfo[toDoNdx].startSector = pos;
                            pDirInfo[toDoNdx].numSectors = length / 2048;
                            strcpy(pDirInfo[toDoNdx].dirName, pDirInfo[doNextNdx].dirName);
                            strncat(pDirInfo[toDoNdx].dirName, &pBuffer[first], last - first + 1);
                            strcat(pDirInfo[toDoNdx].dirName, "\\");
                            toDoNdx++;
                        } else {
                            strcpy(filename, pDirInfo[doNextNdx].dirName);
                            strncat(filename, &pBuffer[first], last - first + 1);
                            FMAddFileToCacheList(filename, pos, length);
                        }
                    }
                }

                j += pBuffer[j];
            }
        }

        doNextNdx++;
    }

    MemBlockFree((memHandle *) &pBuffer);
    MemBlockFree((memHandle *) &pDirInfo);

    return true;
}

/*
================
FMDeleteCacheList

Forgets all files of the disc
================
*/
static void FMDeleteCacheList(void)
{
    sFMClass *pFMVar = &gFMVar;
    sFMFileCache *pFile;
    sFMFileCache *pPrev;
    sFMFileCache *pNext;

    while (pFMVar->pFileCacheList != NULL) {
        pFile = pFMVar->pFileCacheList;

        pPrev = pFile->pPrev;
        pNext = pFile->pNext;
        if (pPrev != NULL) {
            pPrev->pNext = pNext;
        }
        if (pNext != NULL) {
            pNext->pPrev = pPrev;
        }

        MemBlockFree((memHandle *) &pFile);

        pFMVar->pFileCacheList = pNext;
    }
}

/*
================
FMAddFileToCacheList

Puts a file of the disc at the front of the list
================
*/
static bool FMAddFileToCacheList(char *filename, u32 start, u32 length)
{
    sFMClass *pFMVar = &gFMVar;
    sFMFileCache *pCacheFile = NULL;

    if (!MemBlockAllocLo((memHandle *) &pCacheFile, sizeof(sFMFileCache))) {
        return false;
    }

    pCacheFile->pPrev = NULL;
    pCacheFile->pNext = pFMVar->pFileCacheList;
    if (pFMVar->pFileCacheList != NULL) {
        pFMVar->pFileCacheList->pPrev = pCacheFile;
    }
    pFMVar->pFileCacheList = pCacheFile;

    strncpy(pCacheFile->filename, filename, 256);
    pCacheFile->start = start;
    pCacheFile->length = length;

    return true;
}

/*
================
FMQueueStatistics

Works out in how many of the last frames the queue was loading, in percent
================
*/
static void FMQueueStatistics(void)
{
    sFMClass *pFMVar = &gFMVar;
    sFMConcurReadQueue *pQ = &pFMVar->concurReadQueue;

    if (pQ->bLoading) {
        pQ->ticksBusy++;
    } else {
        pQ->ticksIdle++;
    }

    if (pQ->ticksBusy != 0) {
        if (pQ->ticksIdle == 0) {
            pQ->currentUsage = 100;
        } else {
            pQ->currentUsage = pQ->ticksBusy * 100 / (pQ->ticksBusy + pQ->ticksIdle);
        }
    } else {
        pQ->currentUsage = 0;
    }

    if (pQ->ticksBusy + pQ->ticksIdle > pQ->ticksWatch) {
        pQ->ticksBusy = pQ->ticksIdle = 0;
    }
}

/*
================
FMProcessQueue

The queue's step of each frame: starts to read the first file, or takes it out when it is there. The FM_READ_ bits of its *pStatus say how far it
is. A file with an error is read again. Returns how many are left
================
*/
u32 FMProcessQueue(void)
{
    sFMClass *pFMVar = &gFMVar;
    sFMConcurReadQueue *pQ = &pFMVar->concurReadQueue;

    FMQueueStatistics();

    if (pQ->queueLen == 0) {
        return 0;
    }

    if (pQ->bError) {
        FMClose(&pQ->Q[0].pFMFile);
        pQ->bLoading = false;
        pQ->bError = false;
    } else if (pQ->bLoading && !pQ->bFinished) {
        return pQ->queueLen;
    } else if (!pQ->bLoading && !pQ->bFinished) {
        s32 bytesToRead;

        pQ->bLoading = true;
        pQ->bFinished = false;
        MusicControlCd(1);

        if (!FMOpen(&pQ->Q[0].pFMFile, pQ->Q[0].pFilename, FM_PERMISSION_READ_ONLY)) {
            *pQ->Q[0].pStatus |= FM_READ_FAILED;
            pQ->bFinished = false;
            pQ->bLoading = false;
            memcpy(&pQ->Q[0], &pQ->Q[1], pQ->queueLen * sizeof(sFMQItem));
            pQ->queueLen--;
            return pQ->queueLen;
        }

        *pQ->Q[0].pStatus |= FM_READ_STARTED;
        if (pQ->Q[0].readBytes == 0) {
            bytesToRead = pQ->Q[0].pFMFile->length;
        } else {
            bytesToRead = pQ->Q[0].readBytes;
        }

        if (!FMReadDirectConcurrent(pQ->Q[0].pFMFile, pQ->Q[0].pDataBuffer, bytesToRead, FMReadQueueCallback)) {
            FMClose(&pQ->Q[0].pFMFile);
            pQ->bLoading = false;
        }
    } else if (pQ->bLoading && pQ->bFinished) {
        FMClose(&pQ->Q[0].pFMFile);
        *pQ->Q[0].pStatus |= FM_READ_DONE;
        pQ->bFinished = false;
        pQ->bLoading = false;
        memcpy(&pQ->Q[0], &pQ->Q[1], pQ->queueLen * sizeof(sFMQItem));
        pQ->queueLen--;
        if (pQ->queueLen == 0) {
            MusicControlCd(0);
        }
    }

    return pQ->queueLen;
}

/*
================
FMReadQueueCallback

Called when the queue's file is there: FMProcessQueue does the rest
================
*/
void FMReadQueueCallback(void)
{
    sFMClass *pFMVar = &gFMVar;

    if (pFMVar->concurReadInfo.cdError == 0) {
        pFMVar->concurReadQueue.bFinished = true;
    } else {
        pFMVar->concurReadQueue.bError = true;
    }
}

/*
================
FMAddFileToReadQueue

Puts a file into the queue. pFilename and pStatus must stay until it is read. readBytes 0 stands for all of it. Returns false when the queue is
full
================
*/
bool FMAddFileToReadQueue(char *pFilename, u8 *pData, u32 readBytes, s32 *pStatus)
{
    sFMClass *pFMVar = &gFMVar;
    s32 q;

    q = pFMVar->concurReadQueue.queueLen;
    pFMVar->concurReadQueue.queueLen++;
    if (pFMVar->concurReadQueue.queueLen > 16) {
        return false;    // BUG: the count stays one too high
    }

    pFMVar->concurReadQueue.Q[q].pFilename = pFilename;
    pFMVar->concurReadQueue.Q[q].pDataBuffer = pData;
    pFMVar->concurReadQueue.Q[q].pStatus = pStatus;
    pFMVar->concurReadQueue.Q[q].pFMFile = NULL;
    pFMVar->concurReadQueue.Q[q].readBytes = readBytes;

    *pStatus |= FM_READ_QUEUED;

    return true;
}
