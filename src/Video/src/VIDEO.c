// VIDEO.c -- the film player: plays an MPEG film with its sound (from Sony's sample code)

#include "common.h"
#include "viddefs.h"

static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file, int canTime);
static int isAudioOK(void);
static void VidInitAll(char *bsfilename);
static void VidTermAll(void);
static void defMain(void);

int isWithAudio = 1;
char *commandname = NULL;
char *VERSION = "1.2";
int gAborting = 0;
int gVidChange = 1;
VoBuf voBuf;
VoData *voBufData;
VoTag *voBufTag;
u_long128 *viBufTag;
u_char *mpegWork;
char *defStack;
ReadBuf readBuf;
u_char *audioBuff;
u_long128 *viBufData;
char *videoDecStack;
TimeStamp *timeStamp;
int videoDecTh;
int defaultTh;
StrFile infile;
VideoDec videoDec;
AudioDec audioDec;
int frd;
u_int controller_val;
sceGsDBuff db;
u_int d_ctrlStore;
u_int d_statStore;

/*
================
PlayVideo

Plays a film. mode is 2 for NTSC and 3 for PAL. A button ends the film once canTime seconds have passed. vidChange: set the video mode, and clear the
screen in the end
================
*/
int PlayVideo(char *name, int canTime, int mode, int vidChange)
{
    memHandle fakeBlock = NULL;

    gVidChange = vidChange;

    sceGsSyncPath(0, 0);
    sceGsSyncV(0);
    sceGsSyncV(0);

    printf("Playing video & audio PSS MPEG2 stream\n");

    MemBlockAllocLo(&fakeBlock, 32768);
    MemBlockAllocLoAlign((memHandle *) &mpegWork, 720 * 576 * 9 / 2 + 2048, 64);
    MemBlockAllocLoAlign((memHandle *) &defStack, 2048, 64);
    MemBlockAllocLoAlign((memHandle *) &audioBuff, 49152, 64);
    MemBlockAllocLoAlign((memHandle *) &viBufTag, 257 * sizeof(u_long128), 64);
    MemBlockAllocLoAlign((memHandle *) &viBufData, 256 * 2048, 64);
    MemBlockAllocLoAlign((memHandle *) &voBufData, 2 * sizeof(VoData), 64);
    MemBlockAllocLoAlign((memHandle *) &voBufTag, 2 * sizeof(VoTag), 64);
    MemBlockAllocLoAlign((memHandle *) &readBuf, 5 * 65536, 64);
    MemBlockAllocLoAlign((memHandle *) &videoDecStack, 16384, 64);
    MemBlockAllocLoAlign((memHandle *) &timeStamp, 512 * sizeof(TimeStamp), 64);

    ChangeThreadPriority(GetThreadId(), 1);

    if (mode == SCE_GS_PAL) {
        canTime *= 25;
    } else {
        canTime *= 30;
    }

    sceSifInitRpc(0);
    sceSifInitIopHeap();

    sceGsResetPath();
    sceDmaReset(1);

    if (vidChange) {
        sceGsResetGraph(0, SCE_GS_INTERLACE, mode, SCE_GS_FRAME);

        clearGsMem(0, 0, 0, 640, 480);
    }

    sceGsSetDefDBuff(&db, SCE_GS_PSMCT32, 640, 240, 0, 0, SCE_GS_CLEAR);

    VfxVideoAdjust(&db, mode);

    FlushCache(WRITEBACK_DCACHE);

    VidInitAll(name);

    readMpeg(&videoDec, &readBuf, &infile, canTime);

    VidTermAll();

    MemBlockFree((memHandle *) &mpegWork);
    MemBlockFree((memHandle *) &defStack);
    MemBlockFree((memHandle *) &audioBuff);
    MemBlockFree((memHandle *) &viBufTag);
    MemBlockFree((memHandle *) &viBufData);
    MemBlockFree((memHandle *) &voBufData);
    MemBlockFree((memHandle *) &voBufTag);
    MemBlockFree((memHandle *) &readBuf);
    MemBlockFree((memHandle *) &videoDecStack);
    MemBlockFree((memHandle *) &timeStamp);
    MemBlockFree(&fakeBlock);

    sceGsSyncPath(0, 0);
    sceGsSyncV(0);
    sceGsSyncV(0);

    return 0;
}

/*
================
readMpeg

Plays a film to its end. canTime is the number of pictures after which a button may end it
================
*/
static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file, int canTime)
{
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int readrest = file->size;
    int writerest = file->size;
    int count;
    int proceed;
    int isStarted = 0;
    int isPaused = 0;    // our name, and nothing sets it to anything else

    gAborting = 0;

    while (isPaused || (writerest > 4 && videoDecGetState(vd) != VIDEODEC_ENDED)) {
        InputGet();
        if ((InputHit(INPUT_PAD_1, INPUT_KEY_CROSS) || InputHit(INPUT_PAD_1, INPUT_KEY_SQUARE) || InputHit(INPUT_PAD_1, INPUT_KEY_TRIANGLE)
                || InputHit(INPUT_PAD_1, INPUT_KEY_CIRCLE))
                && vd->mpeg.frameCount > canTime) {
            gAborting = 1;
        }

        if (gAborting && isStarted) {
            clearGsMem(0, 0, 0, 640, 480);
            videoDecAbort(&videoDec);
        }

        putsize = readBufBeginPut(rb, &put_ptr);
        if (readrest > 0 && putsize >= 65536) {
            count = strFileRead(file, put_ptr, 65536);
            readBufEndPut(rb, count);
            readrest -= count;
        }

        switchThread();

        getsize = readBufBeginGet(rb, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&vd->mpeg, get_ptr, getsize, rb->data, rb->size);
            readBufEndGet(rb, proceed);
            writerest -= proceed;
        }

        proceedAudio();

        // wait until the pictures' ring is full and the I/O processor has enough sound
        if (!isStarted && voBufIsFull(&voBuf) && isAudioOK()) {
            startDisplay(1);
            if (isWithAudio) {
                audioDecStart(&audioDec);
            }
            isStarted = 1;
        }
    }

    while (!videoDecFlush(vd)) {
        switchThread();
    }

    while (!videoDecIsFlushed(vd) && videoDecGetState(vd) != VIDEODEC_ENDED) {
        switchThread();
    }

    endDisplay();
    if (isWithAudio) {
        audioDecReset(&audioDec);
    }
    if (gVidChange) {
        clearGsMem(0, 0, 0, 640, 480);
    }

    return 1;
}

/*
================
switchThread

Lets the other threads run
================
*/
void switchThread(void)
{
    RotateThreadReadyQueue(1);
}

/*
================
isAudioOK

Whether there is enough sound to start
================
*/
static int isAudioOK(void)
{
    return isWithAudio ? audioDecIsPreset(&audioDec) : 1;
}

/*
================
VidInitAll

Prepares the decoders, starts the threads and opens the file
================
*/
static void VidInitAll(char *bsfilename)
{
    struct ThreadParam th_param;

    *D_STAT = 0x4;

    readBufCreate(&readBuf);

    sceMpegInit();
    videoDecCreate(&videoDec, mpegWork, 720 * 576 * 9 / 2 + 2048, viBufData, viBufTag, 256, timeStamp, 512);

    sceSdRemoteInit();
    sceSdRemote(1, rSdInit, 0);
    audioDecCreate(&audioDec, audioBuff, 49152, 0x6000);

    videoDecSetStream(&videoDec, sceMpegStrM2V, 0, videoCallback, &readBuf);
    if (isWithAudio) {
        videoDecSetStream(&videoDec, sceMpegStrPCM, 0, pcmCallback, &readBuf);
    }

    voBufCreate(&voBuf, UncAddr(voBufData), voBufTag, 2);

    // a thread that runs when the others wait
    th_param.entry = defMain;
    th_param.stack = defStack;
    th_param.stackSize = 2048;
    th_param.initPriority = 1;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    defaultTh = CreateThread(&th_param);
    StartThread(defaultTh, NULL);

    // and one for the decoder
    th_param.entry = videoDecMain;
    th_param.stack = videoDecStack;
    th_param.stackSize = 16384;
    th_param.initPriority = 1;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    videoDecTh = CreateThread(&th_param);
    StartThread(videoDecTh, &videoDec);

    while (!strFileOpen(&infile, bsfilename)) {
        printf("Can't Open file %s\n", bsfilename);
    }

    videoDec.hid_vblank = AddIntcHandler(INTC_VBLANK_S, vblankHandler, 0);
    EnableIntc(INTC_VBLANK_S);

    videoDec.hid_endimage = AddDmacHandler(DMAC_GIF, handler_endimage, 0);
    EnableDmac(DMAC_GIF);
}

/*
================
VidTermAll

Ends all that
================
*/
static void VidTermAll(void)
{
    readBufDelete(&readBuf);
    voBufDelete(&voBuf);

    TerminateThread(videoDecTh);
    DeleteThread(videoDecTh);

    TerminateThread(defaultTh);
    DeleteThread(defaultTh);

    DisableDmac(DMAC_GIF);
    RemoveDmacHandler(DMAC_GIF, videoDec.hid_endimage);

    DisableIntc(INTC_VBLANK_S);
    RemoveIntcHandler(INTC_VBLANK_S, videoDec.hid_vblank);

    videoDecDelete(&videoDec);

    audioDecDelete(&audioDec);

    strFileClose(&infile);
}

/*
================
defMain

The thread that runs when the others wait
================
*/
static void defMain(void)
{
    while (1) {
        switchThread();
    }
}

/*
================
ErrMessage

Prints an error
================
*/
void ErrMessage(char *message)
{
    printf("[ Error ] %s\n", message);
}

/*
================
proceedAudio

Sends sound to the I/O processor
================
*/
void proceedAudio(void)
{
    audioDecSendToIOP(&audioDec);
}
