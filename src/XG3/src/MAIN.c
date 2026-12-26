// MAIN.c -- start of the program, the loop around the menus, the races and the films

#include "common.h"
#include "x/inc/xrenderstate.inl"

static void MainInit(void);
static void MainTerm(void);
static void MainCheckMemoryCards(void);
static void MainLoop(eMainToDo toDo);

char *gpWinMovieList[18] = {
    "cdrom0:\\MPegRes\\Winners\\NTSC\\palus.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\terra.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\phase.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\vixen.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\talon.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\starcom.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\epsilon.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\leoss.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\sven.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\maxim.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\aculem.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\garuk.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\calista.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\magenta.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\jakar.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\neo.pss;1",
    "cdrom0:\\MPegRes\\Winners\\NTSC\\brother.pss;1", "cdrom0:\\MPegRes\\Winners\\NTSC\\culalem.pss;1"
};
char *pIRXList[] = {
    "+sio2man", "+usbd", "+padman", "+libsd", "+sdrdrv", "+mcman", "+mcserv", "+libsd", "+sdrdrv", "+MusicIRX"
};
sResConstructor gMainResConstructTable[] = {
    { "BCR", 0, BCRConstructDaemon },
    { "FNT", 0, FNTConstructDaemon },
    { "SFX", 0, SFXConstructDaemon },
    { "SHP", 5, SHPConstructDaemon },
    { "STX", 0, STXConstructDaemon },
    { "TEX", 0, TEXConstructDaemon },
    { "VAG", 0, VAGConstructDaemon },
    { "VFD", 0, VFDConstructDaemon },
    { "XMD", 4, XMDConstructDaemon },
    { "XTG", 0, XTGConstructDaemon }
};
sMainClass gMainVar;

/*
================
main
================
*/
int main(int argc, char **pArgv)
{
    DEBUGInit();

    MainInit();

    MainLoop(MAIN_TODO_FRONTEND);

    MainTerm();

    DEBUGTerm();

    return 0;
}

/*
================
MainInit

Starts everything: the memory, the I/O processor with its programs, the libraries. Then come the memory cards and the films at the start
================
*/
static void MainInit(void)
{
    gMainVar.pPool = malloc(28 * 1024 * 1024);
    MemBlockInit((u32) gMainVar.pPool, 28 * 1024 * 1024);

    sceSifInitRpc(0);
    sceCdInit(SCECdINIT);

    // the I/O processor starts again, with the game's own version of Sony's programs
    while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP214.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);
    sceCdInit(SCECdINIT);

    switch (sceCdGetDiskType()) {
    case SCECdPS2DVD:
        sceCdMmode(SCECdDVD);
        break;
    case SCECdPS2CD:
        sceCdMmode(SCECdCD);
        break;
    }

    sceFsReset();

    IRXInit("cdrom0:\\IRX\\", "cdrom0:\\IRX\\");
    IRXLoadList(pIRXList, 10, true);

    ScfGetSystemSettings();
    GameDataSetLanguageFromSCF();

    FMInit(FM_FILE_SYSTEM_CD, 32);

    ResInit(RES_PLATFORM_PS2, RES_FILE_SYSTEM_CD, "\\Res\\");
    ResRegisterConstructDaemons(gMainResConstructTable, 10);

    SysTimerInit();

    XInit();
    XVideoMode(X_NTSC_INTERLACED, X_32BIT, X_32BIT, 640, 256);
    XEnable(X_DITHER);
    XDisable(X_DYNAMIC_TEXTURES);

    OC_Init();
    ColX_Init();

    InputInit();
    InputSetPadMode(INPUT_PAD_1, 22);
    InputSetPadMode(INPUT_PAD_2, 22);

    CardInit();

    CameraInit();

    NowLoadingInit();

    FMPrepare(0x10000);
    FMUnPrepare();
    ConInit();

    GameDefaultsInit();
    FrontEndMainInit();

    FMPrepare(0x10000);
    MainCheckMemoryCards();
    FMUnPrepare();

    PlayVideo("cdrom0:\\MPegRes\\legNTSC.pss;1", 6, 2, 1);
    PlayVideo("cdrom0:\\MPegRes\\dlbyNTSC.pss;1", 1, 2, 0);
    PlayVideo("cdrom0:\\MPegRes\\aklmNTSC.pss;1", 1, 2, 0);
    PlayVideo("cdrom0:\\MPegRes\\intrNTSC.pss;1", 1, 2, 0);

    SfxInitFirst();
    SfxInit(1);
    XGSfxInit();

    XGMusicInit(23);

    XGSpeechInit();

    CheatInitSystem();
}

/*
================
MainTerm

Ends everything
================
*/
static void MainTerm(void)
{
    sMainClass *pMainVar = &gMainVar;    // our name

    CameraTerm();

    CardTerm();

    InputTerm();

    SysTimerTerm();

    XTerm();

    XGSfxTerm();

    ColX_Term();
    OC_Term();

    ResTerm();

    VfxTerm();

    MemBlockTerm();
    free(pMainVar->pPool);
    pMainVar->pPool = NULL;
}

/*
================
MainCheckMemoryCards

Loads the saved options and says so, and warns if there isn't enough space on the cards. Both messages wait for the cross button
================
*/
static void MainCheckMemoryCards(void)
{
    sMemCardWarnRes *pMemCardWarnRes = NULL;
    eLoadSaveFreeSpace loadSaveFreeSpace;
    bool bConfigLoaded = false;
    char resName[] = "MCARD.WRN";

    FontInit();

    ResLoad(resName, (void **) &pMemCardWarnRes);

    if (LoadSaveCheckIfCardInSlot1()) {
        LoadSaveInit(LOADSAVE_MODE_AUTOLOAD_GAME);

        bConfigLoaded = LoadSaveAutoLoadGameConfig();
    }

    LanguageFrontEndInit(pMemCardWarnRes->pLanguages, gGameDataVar.language);

    loadSaveFreeSpace = LoadSaveCheckFreeSpaceOnCards();

    if (loadSaveFreeSpace != LOADSAVE_FS_SPACE_OK) {
        bool bOk = false;
        u32 frameCnt = 0;

        InputResetAllHit(INPUT_PAD_1);

        XClearColor(0, 0, 128, 0);

        do {
            XClear(3);

            InputGet();

            loadSaveFreeSpace = LoadSaveKeepCheckingFreeSpaceOnCards(frameCnt);

            FontSetScissor(false);
            FontSetBox(-250, -128, 250, 128);
            FontSetKerning(true);
            FontSetJustify(FONT_JUSTIFY_CENTRE);

            FontSetFont(pMemCardWarnRes->pFont);
            FontSetColour(0x80808080);

            switch (loadSaveFreeSpace) {
            case LOADSAVE_FS_NOCARDS_FOUND:
                FontPrint(-250, -20, LanguageGetText(500));
                break;
            case LOADSAVE_FS_CARDFULL_1:
                FontPrint(-250, -20, LanguageGetText(501));
                break;
            case LOADSAVE_FS_CARDFULL_2:
                FontPrint(-250, -20, LanguageGetText(502));
                break;
            case LOADSAVE_FS_CARDFULL_BOTH:
                FontPrint(-250, -20, LanguageGetText(503));
                break;
            case LOADSAVE_FS_SPACE_OK:
                bOk = true;
                break;
            case LOADSAVE_FS_UNDEFINED:
                break;
            }

            if (InputHit(INPUT_PAD_1, INPUT_KEY_CROSS)) {
                bOk = true;
            }

            frameCnt++;

            XSwapBuffers();
        } while (!bOk);
    }

    if (bConfigLoaded) {
        bool bOk = false;

        InputResetAllHit(INPUT_PAD_1);

        XClearColor(0, 0, 128, 0);

        do {
            XClear(3);

            InputGet();

            FontSetScissor(false);
            FontSetBox(-250, -128, 250, 128);
            FontSetKerning(true);
            FontSetJustify(FONT_JUSTIFY_CENTRE);

            FontSetFont(pMemCardWarnRes->pFont);
            FontSetColour(0x80808080);

            FontPrint(-250, -20, LanguageGetText(414));

            if (InputHit(INPUT_PAD_1, INPUT_KEY_CROSS)) {
                bOk = true;
            }

            XSwapBuffers();
        } while (!bOk);
    }

    ResFree((void **) &pMemCardWarnRes);

    TexMgrReset();

    FontTerm();

    LanguageFrontEndTerm();
}

/*
================
MainPlayWinnerMovie

Plays the film for the one who has won the championship: one of each team for two players, one of each rider for a single one.
The sound library starts again after it
================
*/
void MainPlayWinnerMovie(void)
{
    s32 movieNum;

    XGMusicStop(0);

    if (gGameVar.gameType == GAME_TYPE_COOP) {
        movieNum = gGameDataVar.players[0].team;
    } else {
        movieNum = 6 + gGameDataVar.players[0].team * 2 + gGameDataVar.players[0].rider;
    }

    PlayVideo(gpWinMovieList[movieNum], 1, 2, 0);

    XGifClearVram();
    sceGsSyncV(0);

    SfxInitFirst();
    if (gGameDataVar.audio.musicChannels == 4) {
        SfxInit(2);
    } else {
        SfxInit(1);
    }
    XGSfxInit();
    MusicInit();

    XGMusicPlay(11);
}

/*
================
MainLoop

Goes from the menus to the races and back until something says that the program should end.
A race that is started again keeps what GameInit loaded
================
*/
static void MainLoop(eMainToDo toDo)
{
    sMainClass *pMainVar = &gMainVar;

    while (toDo != MAIN_TODO_QUIT) {
        switch (toDo) {
        case MAIN_TODO_DEBUG_FRONTEND:
            FrontEndInit(FE_TODO_DEBUGFRONT);
            toDo = FrontEndLoop();
            FrontEndTerm();
            break;
        case MAIN_TODO_FRONTEND:
            NowLoadingStart(0);
            FrontEndInit(FE_TODO_FRONTEND);
            NowLoadingEnd();

            XEnable(X_AUTO_STATIC_TEXTURES);
            toDo = FrontEndLoop();
            XDisable(X_AUTO_STATIC_TEXTURES);
            FrontEndTerm();
            break;
        case MAIN_TODO_PAUSEMENU:
            FrontEndInit(FE_TODO_PAUSE);
            toDo = FrontEndLoop();
            FrontEndTerm();
            break;
        case MAIN_TODO_WINNER_MOVIE:
            MainPlayWinnerMovie();
            toDo = MAIN_TODO_FRONTEND;
            break;
        case MAIN_TODO_GAME:
            do {
                if (gGameVar.numPlayers < 2) {
                    XEnable(X_DYNAMIC_TEXTURES);
                } else {
                    XClear(15);
                    XSwapBuffers();
                    XClear(15);
                    XSwapBuffers();

                    XVideoMode(X_NTSC_NON_INTERLACED, X_16BIT, X_32BIT, 640, 512);
                }

                NowLoadingStart(gGameVar.level);
                GameInit();
                NowLoadingEnd();

                do {
                    bool bSpecial = pMainVar->status == MAIN_STATUS_SPECIAL;    // our name

                    pMainVar->status = MAIN_STATUS_RUNNING;

                    RandomSetSeed(0);
                    GameLevelInit();

                    if (bSpecial || gGameVar.gameMode == GAME_MODE_REPLAY_ACTIVE) {
                        u32 p;

                        for (p = 0; p < 2; p++) {
                            HudEnable(p);
                        }

                        PauseMenuEnable();

                        if (gGameVar.raceType == RACE_TYPE_PRACTICE_RACE || gGameVar.raceType == RACE_TYPE_CHAMPIONSHIP
                                || gGameVar.raceType == RACE_TYPE_SECRETLAPCHALLENGE) {
                            if (gGameVar.gameMode != GAME_MODE_REPLAY_ACTIVE) {
                                ReplaySetMode(REPLAY_RECORDING);
                            }
                        }

                        gCountDownTime = 5;
                        TaskSet(&gGameCountDownTask, GameCountDownTask, NULL, 0);
                        TaskCachedInsert(&gGameCountDownTask);
                    }

                    toDo = GameLoop();

                    GameLevelTerm();
                } while (pMainVar->status == MAIN_STATUS_RESTART || pMainVar->status == MAIN_STATUS_SPECIAL);

                GameTerm();

                if (gGameVar.numPlayers < 2) {
                    XDisable(X_DYNAMIC_TEXTURES);
                } else {
                    XGifClearVram();

                    XVideoMode(X_NTSC_INTERLACED, X_32BIT, X_32BIT, 640, 256);
                }
            } while (pMainVar->status == MAIN_STATUS_RELOAD);
            break;
        case MAIN_TODO_DEMO_GAME:
            break;
        }

        DMAHouseKeeping();

        sceGsSyncV(0);
        XGifClearVram();
    }
}
