// names.h -- constants and macros that no debug record has
//
// Written by hand. This game has no texts of asserts. Its successor XGRA has the same libraries, and the asserts of that game's prototype name some
// constants: the first part has those, each only where this game uses the same value for the same thing. The second part has names of ours, for numbers
// whose meaning the functions that take them, a table or a text of the game shows; each group says which.

#ifndef HH_NAMES_H
#define HH_NAMES_H

// Names of the original, from XGRA's prototype
#define FALSE 0
#define MEM_SIZE_CONTEXT 32                                // sizeof(sMemContext)
#define MEM_POOL_MIN_SIZE 48                               // a header, and sizeof(sMemFreeBlock), 24, up to the next multiple of 16
#define RES_MAX_PATH 256
#define RES_INDEX_NOT_LOADED 1                             // two flags in the lowest bits of a resource's address
#define RES_INDEX_NOT_CONSTRUCTED 2
#define SCRIPT_MAX_STACK_SIZE 40

// Our names

// sXClass.dirtyRenderStates: which registers of the GS XRenderStateData has to send again, named after them
#define XDIRTY_CLAMP 1
#define XDIRTY_TEST 2
#define XDIRTY_SCISSOR 4
#define XDIRTY_FILTER 8                                    // TEX1
#define XDIRTY_ZBUF 0x10
#define XDIRTY_TEX0 0x20
#define XDIRTY_ALPHA 0x40
#define XDIRTY_TEXA 0x80
#define XDIRTY_DITHER 0x100                                // DIMX and DTHE
#define XDIRTY_ALL 0xFFFFFFFF

// A bit of sTask's flags: TaskInsert sets it, TaskPop and TaskDelete clear it, and TaskDelete tests it first (TASK.c)
#define TASK_IN_LIST 1u                                    // unsigned: ~ gives a mask of lui and ori

// sOC.type, the kinds of objects that collide: OC_Collide (OC.c) has a function for each two of them, which are named after them, and OC_InitObj calls
// OC_InitBike and so on
#define OC_BIKE 0
#define OC_WEAPON 1
#define OC_TRIGGER 2
#define OC_CAMERA 3
#define OC_SLIPSTREAM 4

// The same kinds as bits: sOC.interestType is the object's own, interestMask has those that it can collide with
#define OC_INTEREST_BIKE 1
#define OC_INTEREST_WEAPON 2
#define OC_INTEREST_TRIGGER 4
#define OC_INTEREST_CAMERA 8
#define OC_INTEREST_SLIPSTREAM 0x10

// sTrigger.type: OC_Trigger_Camera_Collide calls OC_Trigger_Sphere_Camera_Collide and so on for them
#define TRIGGER_SPHERE 0
#define TRIGGER_BOX 1
#define TRIGGER_POLYGON 2

// sObjObjColRep.eventType, bits: what an object does with a trigger, after the places before and after the frame that OC_Trigger_Box_Camera_Collide
// tests
#define TRIGGER_ENTER 1
#define TRIGGER_INSIDE 2
#define TRIGGER_LEAVE 4

// sAINode.flags: what a node of the track is for
#define AINODE_START 1
#define AINODE_END 2
#define AINODE_AMMO 4                                      // on a way where the ammunition is recharged
#define AINODE_SHIELD 8
#define AINODE_GRID 0x10                                   // a place at the start, not a part of the way
#define AINODE_TURBO 0x40                                  // from here on a computer rider may use its turbo
#define AINODE_SPREAD 0x80                                 // the bikes needn't pass it in the middle
#define AINODE_PREFERRED 0x100                             // on a way that a computer rider takes in most cases
// sCamera.target.type
#define CAMERA_TARGET_NONE -1
#define CAMERA_TARGET_CYCLE 0
#define CAMERA_TARGET_WEAPON 1
// sCamera.replayMode, after the functions CameraSetReplayMode...
#define CAMERA_REPLAY_FREE 0
#define CAMERA_REPLAY_CHASE 1
#define CAMERA_REPLAY_TRACK 2
#define CAMERA_REPLAY_BIKE_RELATIVE 3
#define CAMERA_REPLAY_BIKE_RELATIVE_ORBIT 4

// The numbers of a pad's buttons in sPadInput's arrays, and in sPlayerControls.key: InputHandler takes them from the bits that Sony's library reads, and
// their pressures from the places that Sony has for them. gPlayer1Controls gives 4 to PLAYER_INPUT_UP and so on
#define INPUT_KEY_SELECT 0
#define INPUT_KEY_L3 1
#define INPUT_KEY_R3 2
#define INPUT_KEY_START 3
#define INPUT_KEY_UP 4
#define INPUT_KEY_RIGHT 5
#define INPUT_KEY_DOWN 6
#define INPUT_KEY_LEFT 7
#define INPUT_KEY_L2 8
#define INPUT_KEY_R2 9
#define INPUT_KEY_L1 10
#define INPUT_KEY_R1 11
#define INPUT_KEY_TRIANGLE 12
#define INPUT_KEY_CIRCLE 13
#define INPUT_KEY_CROSS 14
#define INPUT_KEY_SQUARE 15

// The types of weapons (sWeapon.type, sPlayerWep.type, sWeaponDef.type, sWeaponAffect.affected): WeaponAllocateFunctions gives each number the functions
// that are named after it, and WeaponAI_Rules, too
#define WEAPON_VULCAN 1
#define WEAPON_ROCKETS 2
#define WEAPON_REARBLASTERS 3
#define WEAPON_HEATSEEKER 4
#define WEAPON_DISRUPTOR 5
#define WEAPON_LEECH 6
#define WEAPON_MICROMINES 7
#define WEAPON_EMP 8
#define WEAPON_FLASHMORTAR 9
#define WEAPON_REARTURRET 10
#define WEAPON_RAILGUN 11

// sPlayerWep.mode, how a weapon is fired: WeaponAI_Cycle sets the recorded states ONE_OFF_FIRE and so on for them
#define PLAYERWEP_MODE_ONE_OFF 0
#define PLAYERWEP_MODE_SUSTAIN 1
#define PLAYERWEP_MODE_HELD 2
#define PLAYERWEP_MODE_AUTOMATIC 3
#define PLAYERWEP_MODE_CHARGE 4

// sPlayerWep.taskValid, for the weapons that have a task for their sound (vulcan, rear turret) or for charging (railgun)
#define PLAYERWEP_TASK_NONE 0
#define PLAYERWEP_TASK_STOPPED 1
#define PLAYERWEP_TASK_RUNNING 2

// The four items of equipment, sCycle.itemList: CycleReset takes the largest ammunition and shield from the first and the last one, and the script functions
// for the recharge lanes add the other two at each step
#define PLAYERITEM_AMMO_MAX 0
#define PLAYERITEM_AMMO_CHARGE 1
#define PLAYERITEM_SHIELD_CHARGE 2
#define PLAYERITEM_SHIELD_MAX 3

// VfxRenderer_State's argument, which is also sVfx_Object.flags and the style of VfxScreenSprite: the way of blending, named after X's, or the depth test
#define VFX_STATE_ADDITIVE 1
#define VFX_STATE_SUBTRACTIVE 2
#define VFX_STATE_MODULATE 4
#define VFX_STATE_HALF 8
#define VFX_STATE_SMALL 16
#define VFX_STATE_ALPHACHANNEL 32
#define VFX_STATE_DEPTH_TEST_OFF 64
#define VFX_STATE_DEPTH_TEST_ON 128

// sGameCheats.playerCheats, a bit for each cheat: CheatReadKeys sets it together with the recorded message of that name (eCheatMessages)
#define CHEAT_INFINITE_AMMO 1
#define CHEAT_INFINITE_SHIELD 2
#define CHEAT_WIN_THIS_RACE 4
#define CHEAT_DOUBLE_PRIZEMONEY 8
#define CHEAT_UNLOCK_TRACKS 0x10
#define CHEAT_SUPER_RACE 0x20
#define CHEAT_LOADSAMONEY 0x40

// sLoadSaveInfo.input, what the player has chosen in the menu: LoadSaveProcess goes on with the first, back with the second, and to the other memory card
// with the last two
#define LOADSAVE_INPUT_ACCEPT 1
#define LOADSAVE_INPUT_BACK 2
#define LOADSAVE_INPUT_CARD_1 4
#define LOADSAVE_INPUT_CARD_2 8

// The bits of a file that is read in the background (the status that FMAddFileToReadQueue is given, sFEMovie.fileStatusFirstFrame and fileStatusAllFrames):
// FMProcessQueue sets the later ones
#define FM_READ_QUEUED 1
#define FM_READ_STARTED 2
#define FM_READ_DONE 4
#define FM_READ_FAILED 8

// sIdec_Movie.status and what MpegMovieStatus is told. A film that has ended is stopped, too
#define MPEG_MOVIE_START 1
#define MPEG_MOVIE_STOPPED 2
#define MPEG_MOVIE_REPEAT 4
#define MPEG_MOVIE_ONCE 8

// sFEMenu.flags: the menu to which others lead back, one that leads back to it with triangle, one that begins with its default option, and one that goes on
// by itself after a while (FEPreProcessMenuFlags, FEProcessMenuLink, FEProcessSpecialsOnceBuilt)
#define FE_MENU_PARENT 1
#define FE_MENU_BACK_TO_PARENT 2
#define FE_MENU_DEFAULT_OPTION 4
#define FE_MENU_TIMED 8

// sTimer.flags, gmTimer.flags: a timer that stands still, and one whose time runs backwards (TimerGet, GmTimerGet)
#define TIMER_PAUSED 1u                                    // unsigned: ~ gives a mask of lui and ori
#define TIMER_COUNTS_DOWN 2

// VideoDec.state, of Sony's sample code: decBs0 stops at 1, videoDecIsFlushed asks for 2, and videoDecMain ends with 3
#define VIDEODEC_RUNS 0
#define VIDEODEC_ABORTED 1
#define VIDEODEC_FLUSHED 2                                 // all of the film has been read
#define VIDEODEC_ENDED 3

// AudioDec.state, of the same code: the functions audioDecStart, audioDecPause and audioDecIsPreset set or ask for them
#define AUDIODEC_INIT 0                                    // waits for the header
#define AUDIODEC_PRESET 1                                  // fills the I/O processor's buffer
#define AUDIODEC_PLAY 2
#define AUDIODEC_PAUSE 3

#endif
