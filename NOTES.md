# What is known about this game

XGIII - Extreme G Racing (USA), PlayStation 2, SLUS-20302, 2001-08-03. The files stand in `X:/Dev/` in its records; `XG3` is the game's own folder.

## State (2026-12-25)

- **1,937 of 1,948 functions match,** 642,428 of 652,708 bytes (98.43%): 1,067 of the 1,073 functions of the game (`XG3`, `control`; 398,416 of 402,512 bytes) and 870 of the 875 in the studio's libraries (244,012 of 250,196 bytes).
- 91 of the 97 files with functions are complete, constants included. The other six are those of the eleven open functions, whose best versions stand in `notes/open/`.
- zlib (29 functions, 13,052 bytes) is in `named/`, the programs of the vector units in `vu/`. Left out: everything without debug info (Sony's libraries, the C library, the compiler's), and two files without functions or variables, whose names aren't recorded
  (their places are 0x131384, probably TEAM.c, and 0x15C624). QTN.c has only data; its name is ours, as no record has it.
- `build.py --types`: 4,824 of 4,824 size and offset checks pass. `rules`: no [match] finding.
- **Nothing calls the renderer Rdr** (RDR.c, RDRSTATE.c, RDR_SHAPE.c), most of GFX_P2.c, or the second half of VECMAT.c, which takes a matrix apart and is published code (Graphics Gems IV, "Polar Matrix Decomposition").

## The compiler

SN's GCC "2.9-ee-991111b/r4" (`cc1.exe`) with the assembler of Sony's 2.9-ee-991111, `-O2 -g -G8 -ffast-math -fno-common`.

- **The debug info** has the range of `int` with 44 octal digits, and as the name of each source file that of a temporary `.i` file, with the real name in the first line record. SN's 991111b writes both like that. SN's 2.95.2 and 2.95.3 write the source
  file's name, and Sony's 2.9-991111, -01 and a write 24 digits.
- **The code:** XGRA's functions of the American version without any change, 210 that compile here:

| compiler, flags | match |
|---|---|
| **SN 2.9-991111b, -O2 -G8 -ffast-math** | **134** (12,360 bytes) |
| the same with -O1 / -O3 / -G0 | 33 / 123 / 127 |
| Sony 2.9-991111, 991111-01, 991111a | 134 each |
| Sony 2.9-990721 | 114 |
| SN 2.95.2-273a / 2.95.3-114 / 2.95.3-136 | 50 / 50 / 56 |
| 2.96 | 42 |

  So the code alone doesn't tell SN's 991111b from Sony's 991111; the debug info does. In a later state of `src/` with 178 functions Sony's 991111 gave all of them, 991111-01 two less, `-fno-gcse` 156, `-fno-strict-aliasing` 163, `-fno-rerun-loop-opt` 177.
- **The assembler:** each of the 493 conversions from int to float is `mtc1; nop; cvt.s.w`. Only the assembler of Sony's 2.9-991111 writes that `nop` and matches everything else (231 of 231 functions at that time). SN's `as.exe`, 991111-01 and 991111a leave it out
  (230, without MemListUsed), 990721 writes it and loses six others, and `Ps2EeAs.exe` can't read the output for MEM.c.
- **-ffast-math:** AINormaliseLink matches only with it. **-fno-common:** 151 of the 152 variables without a value stand in .data and .sdata, among those with one; it changes no function.

## What this game has in common with XGRA

- 385 functions (96,792 bytes) have a namesake in one of XGRA's two versions: 327 in the American one, 283 in the prototype.
- **163 match with XGRA's source as it is.** When all were counted before anything was changed, the American version's gave 134 (12,360 bytes) and the prototype's 83 (8,084 bytes), 161 together (15,660 bytes); ResFixup and ColX_PointInPoly came later, with the headers.
- **Older than XGRA:** no critical sections in the memory manager; Math_Sqrt without a test for 0; scripts with variables of 8, 16 and 32 bits and float in tables of their own; FM.c reads by sector and keeps the disc's directory itself; three matrix stacks, not seven;
  no assert left anything here.
- XDrawOffset (xrenderstate.inl), XDepthRange (the same) and Mat33_Det (vecmat.h) have copies of their own in several files: they are inline functions that the compiler found too long. A copy appears in each file that calls one.
- **[Dakar 2](https://github.com/lemiur/dakar-2-europe-decomp),** the studio's game of November 2002, is a relative of both; TASK.c and SCF.c, for example, have the same code there.

## Accepted forms

The rules of AGENTS.md forbid these forms, because a match of optimised code doesn't prove them by itself. At the places listed here, and only there, the original's code or its debug info shows that something of the kind stood there. Every function named here matches
with the form, and stands in `src/`.

| # | what | functions | evidence in this executable |
|---|---|---|---|
| 1 | `volatile` for VoBuf.write and VoBuf.count | voBufCreate, voBufReset, voBufIncCount, voBufGetTag, voBufDecCount, videoDecMain | videoDecMain waits in a loop that loads `count` each time (1A1448 to 1A1460); voBufDecCount loads it for the test and again for the `--` (1A1A30, 1A1A3C). Without it 5 of 18, 3 of 4, 23 of 32, 2 of 25, 2 of 8 and 3 of 28 instructions differ |
| 2 | `volatile` for isCountVblank, vblankCount, oddeven, handler_error (DISP.c) | vblankHandler, startDisplay | handler_error is stored at 1A0700 and loaded by the next instruction; oddeven is loaded for each test (1A073C, 1A0774, 1A0790, 1A07E4). Without it 27 of 115 and 2 of 15 differ |
| 3 | assembly for vector unit 0 as (nearly) the whole body | VfxVu0RenderBill, VfxVu0DistortBill, VfxVu0_random_init, VfxVu0Blur (VFXVU0.c) and the other eight functions of that file, as far as they are nothing but such instructions; in xlibvu0.inl XVu0MulMatrix, XVu0Normalize, XVu0TransposeMatrix, XVu0ScaleVector, XVu0UnitMatrix | instructions that C can't give, on one line of the original for each function (VFXVU0.c: 146888 to 146DEB; XRenderObject: 17EB3C to 17EB5F, 17FB94 to 17FCBF) |
| 4 | functions that were assembly although C could give their instructions | XVu0CopyVector, XVu0CopyMatrix (xlibvu0.inl) | `config/original_asm.csv`: four `lq` in a row, then four `sq`, always with the same registers and on one line (17EB80 to 17EB9F, 17EBB4 to 17EBD3; the vector 17FCD4 to 17FCFF) |
| 5 | DISABLE_INTERRUPTS() and ENABLE_INTERRUPTS() (library.h; the names are ours) | setD3_CHCR, setD4_CHCR, voBufIncCount | `di; sync.p; mfc0; nop` in a loop with a block and a recorded variable `stat` (1A1A98, 1A1B08), and `ei` (1A1AF4, 1A1B64). XGRA calls functions of Sony's library here |
| 6 | ExitHandler() (library.h, Sony's name), `sync.l; ei` | handler_endimage, vblankHandler (DISP.c), handler (MPEG.c), SysTimerHandler, NowLoadingHandler | the two instructions at the end of each interrupt handler (1A0888, 1A072C and 1A0840, 19A634, 17C278, 195BD8) |
| 7 | our macros MIN, MAX, ABS, MINF, MAXF (library.h) | 25 files | no evidence but the repetition: the functions match with them. MINF and MAXF, which are assembly, stand where the records list `__a` and `__b` |
| 8 | `__asm__("break 1")` | UAssert, UAssertText | the instruction stands behind printf (132D20, 132D58), and C has no word for it. Nothing calls the two functions |
| 9 | POINTER_FIXUP, a macro in COLX.c | ColX_PointersFixup | the same three statements stand here eight times, each time on one line of the original (180 to 184, 189, 190, 195), without the block of an inline function. Each access goes through a pointer of another type than the member's; with plain ones 53 to 100 of 180 differ. XGRA has a macro of this name in the same file |
| 10 | an empty macro, LOST_MACRO (library.h), once in each | OC_InterObjectDetect, SfxPlay | OC_InterObjectDetect: six lines without code (2028 to 2034), and nothing moves across them. Without it 12 of 141 differ. SfxPlay: line 2154 has a record without code (178AD0), and the constant 1 on both sides of it is loaded anew each time. Without it 69 of 300 differ |
| 11 | a value that nothing reads | SfxStopVoice (wPlayId) | the address of the member is worked out in front of the tests (17A008), which nothing else needs so early. Without it 20 of 25 differ |
| | | FEProcessEntryPointsOnceBuilt (racesLeft) | from line 10445 on the address of gGameDataVar is in a second register, a copy of the first (118E80), which the compiler makes only behind the end of a block, and there is no jump. Without it 148 of 782 differ |
| | | SfxBatchPreProcess: `wVol = wRightVolume * tempMasterVol / 255;` | one division is left, but two checks for a divisor of 0: line 1450 has a record of its own (177F88). Without it 7 of 621 differ |
| | | WorldRender: `pWorldShape = pWorld->pLayeredShapes;` | 191CD4 to 191CDC have a record for line 695, and only this one of five loops loads the array's address in front of it and again at its end. Without it 235 of 9,450 differ |
| | | VfxHandler_Particle: `pPart = pVfx->pParticles;` | the member is loaded in front of the loop (1376B4) and again at its end (137918). The two functions beside it have the statement there. Without it 13 of 177 differ |
| | | VfxRenderLightList: a random number, twice | the 1.0 that is subtracted from each random number is loaded behind a call whose result nothing uses (13E680, 13E820). The rest of the expression is that of the file's other random numbers. Without the first 54 of 766 differ, without the second 14, without both 70 |
| | | PlayerWepControl: `pTarget = ...` in front of the loop | lockedOnToHim is loaded there (12CAC4) and again at the loop's end (12CDCC). **Which bike it was isn't certain:** pPlWep->target gives the same code. Without it 48 of 436 differ |
| | | WeaponAffectPods: a first roll of the dice | nothing uses the first RandomGetRange (14EE74), but `li s3,1` stands on its line (5288). Without the assignment, or with one that always happens, 35 of 141 differ |
| | | AINodeDetect: `targetNodeFound = 1;` and `eNodeDetectType = NODE_DETECT_NONE;` in the players' half | left over from the half for computer riders, of which this one is a copy; the lines of both agree. Without either one 29 of 459 differ, without both 73 |
| | | setLoadImageTagsGeneral: `p += 4;` as its last statement | the same two statements, a tag and `p += 4`, stand together for each of the ten tags before it, and the last call is a call where the compiler would jump: something without code follows it. Its relative in Dakar 2 and in XGRA's prototype, setLoadImageTagsYX, ends with the same two statements, and the prototype isn't optimised. Without it 109 of 175 differ |
| | | XGSfxTriggerStop: `handle2 = -1;` | behind the second call the original goes on with a jump of its own (154648, 154650), so a statement without code follows it; the other two places of the function set the handle to -1 there. Without it 6 of 46 differ. Behind the first call there may have been the same, but no instruction shows it, so it isn't written |
| | | CameraDrawMode: `char buff[255];` | the debug info lists it, and the function has room for it on the stack and does nothing else (103E78) |
| | | FEPreProcessSpecials: `cheat` | the debug info lists it, and it is loaded, compared with 3 and raised by 1 without an effect (lines 7008 to 7010). **The two values that it gets at the end are a guess.** Without it 12 of 1,149 differ |
| 12 | an `if` without effect | XGSfxPlay3D | line 788 compares three numbers with 0 (151F80 to 151FA0), and nothing follows from it. **That it set bLRPan is a guess,** after the case above it: bFBPan gives the same code. Without it 54 of 409 differ |
| 13 | a flag that is never set | readMpeg: `while (isPaused \|\| (writerest > 4 && ...))` | the compiler doesn't work out `writerest > 4` ahead, which it does whenever each way leads to that test. WarJetz, another game whose player is Sony's too, records isPaused in the same loop. Without it 41 of 171 differ |
| 14 | a jump into another case, `goto addOnTop` | FEPreProcessSpecials | the original jumps from two cases to the first copy of the statements of a third. With a copy in each case the compiler keeps the last one |
| 15 | a `switch` whose cases do nothing | CardInit: `switch (sceMcInit())` with sceMcIniSucceed and sceMcIniErrKernel | the original calls sceMcInit and returns behind it (16F274 to 16F284), where the compiler would jump to it. The function's relative in XGRA and in Dakar 2, MemCardInit, has this switch with a message for each result, and line 102 has about twelve lines behind it that no other function of the file has. With the plain call 5 of 10 differ. **Which cases it had can't be seen:** the second one alone or four of them match as well |

`config/accepted.csv` has the places of 8 to 15. For 10 and 11 `rules` compiles each with and without the form: an entry counts only while the function matches with it and has other instructions without it. For the others, and for the locals of CameraDrawMode and
FEPreProcessSpecials, it only looks whether the words stand there; the numbers in the table were measured once. For 1 and 2 the declaration needs a `// volatile:` note.

Each statement of these forms was taken out alone as well: but for the first case of CardInit's switch, the function doesn't match without any one of them.

Two more functions set something that nothing reads, but the original shows it directly: HudRenderLapRecordBrokenTime (HUD.c) works out a time twice, and the first calculation has instructions of its own (lines 1418 to 1420); in CheckTriggerScriptInterest (TRIGGER.c)
the debug info lists pTriggerScript, and without its assignment 14 of 142 instructions differ.

## The open functions

The numbers are the instructions that differ from the original with the version in `notes/open/`, which says what was tried.

| function | differ | why it is open |
|---|---|---|
| FETaskVolumeBGM (FRONTEND.c) | 3 of 157 | it matches when gXGMusicVar.cdState is `volatile`, and so do all other functions that use it. But nothing in the game shows why it should be: no interrupt handler and no callback changes it, only functions of XGMUSIC.c that the game's loop calls |
| FECurrentCupMovie (FRONTEND.c) | 0 of 14 | it matches only with an `if` whose arms nobody can know, so they would be invented. Without it all 14 differ |
| XGSfxTriggerPlay (XGSFX.c) | 1 of 455 | the two operands of one sum. With the right order ten other instructions get another register |
| ScriptSet (SCRIPT.c) | 14 of 189 | two registers change places. In all four functions of SCRIPT.c one variable must have had one more use that left no code |
| ScriptCopybackParameters (SCRIPT.c) | 31 of 213 | the same |
| ScriptEvalIntegerExpression (SCRIPT.c) | 75 of 420 | the same with three registers |
| ScriptEvalFloatExpression (SCRIPT.c) | 78 of 384 | the same with three registers |
| AICycleAntiBlocking (AI.c) | 28 of 240 | two registers change places |
| FESetFont (FRONTEND.c) | 12 of 14 | the address of gFrontEndVar was used a second time in the original, and that use is gone |
| NowLoadingStart (NOWLOADING.c) | 41 of 340 | the same for a local that is 0, at the corners of the picture |
| PlayerWepFreeAll (PLAYERWEP.c) | 58 of 144 | the original loads several values again that the compiler keeps in registers here |

## Mistakes of the original

`// BUG:` marks them in `src/` (`grep -rn "BUG:" src`). They are read from the code, not seen in the running game.

- **AI.c:** two searches for a node that nothing calls don't get further than one step (AINodeLocate) or never end (AINodeLocateNextBranch).
- **CAMERA.c** starts a change of a value from the wrong place when another one is on its way (CameraAddLerp), gives up both the bike and the view when it gets both (CameraSetMode), and turns the shaking on where it should turn it off (CameraStopShakeyFollowSpline).
- **CHEAT.c** gives a cheat's message to the first player always, but its time to the one who typed it, and reads one entry behind a buffer.
- **COLX.c, OC.c, plane.h:** functions that find the closest point of a line and the place of a collision return something else than their names say (ColX_ClosestPointOnLine, ColX_SphereCollideWithPolyList, and ColX_RaySphereCollide2, which nothing calls); PlaneTransform is right only for planes through the origin.
- **CONSOLE.c** lets a long line run into the next one.
- **CONTROL.c** limits the speed of the front wheel twice and never that of the back wheel (UpdateVelocity).
- **CYCLE.c** takes most of the shield from a bike that only brushes along a wall, and nothing from one that hits it straight on (BikeWorldCollisionHandler).
- **FM.c** closes only one of its open files, makes its buffer too small and can take the end of a file from a sector that it hasn't read.
- **FRONTEND.c** has two texts of the settings the wrong way round, tests the wrong value when it looks for buttons without a function, takes the value in front of a list for the first place, lets a number behind the last language through and only looks at the film of the
  first item in the shop.
- **GAMEDATA.c, GAMEFLOW.c, GMTIMER.c:** the tracks and speed classes that a cheat unlocks are set back a few lines below; the bikes that are alive count as finished; a timer without room for it writes over the number of timers.
- **HUD.c** draws the weapons' pictures with a value that isn't set while a leech takes energy.
- **LOADSAVE.c** asks the first pad twice and never the second. **PAUSEM.c** has the wrong list in the championship's menu. **PLAYER.c** clears one player too many.
- **MEM.c, MEMFRAG.c, RES.c:** the memory manager loses up to 48 bytes and miscounts after a failed change of size, a pool's limit limits nothing, a block is freed through a wrong pointer, and a file that was closed is read again.
- **MPEG.c** waits in a loop for a value that it loads once (MpegFreeMovie).
- **PLAYERWEP.c, WEAPON.c, XGSFX.c** ask whether an array has an address instead of whether the display is on, six times.
- **REPLAY.c** saves a replay with a function that reads, and loads one with a limit ten times too high.
- **SCF.c** leaves its file open when there is no memory. **SYSTIMER.c** removes the timers in front of the one it was asked for.
- **SCRIPTFN.c** compares with the record of the next track and the time of the next lap, forbids the camera's shaking where it should allow it, and takes a kind of shaking that the table doesn't have.
- **SFX.c, XGSFX.c, XGMUSIC.c:** the surround mode mixes up the two voices of a sound, one voice is spared by the wrong number, a panning is always in the middle, and two fades get their length as the present time.
- **SPLIT.c** uses the depth range of the call before. **XCAMERA.c** loses the angle of the space in which it clips. **X.c, TEXMGR.c, SKELANIM.c, XDMA.c, RDR_SHAPE.c, GFX_P2.c:** loops that never move on, a table taken for pixels, memory that isn't freed or freed in the wrong way.
  Four of these eight places are in functions that nothing calls.
- **TRIGGER.c** adds the start of the memory for a trigger's variables twice, so its scripts use other memory (TriggerInitScript).
- **VFX.c** keeps effects at weapons that are gone, warps both players' views from the first one's place, puts vertical coordinates over horizontal ones, reads eight bytes too much for each light and allows more lights than there is room for.
- **WEAPON.c, WEAPONAI.c:** a weapon is read after it was freed, one test ends the walk through the list, the last weapon of a list is never rated, and only one of two angles counts when a rider chooses a target.

## Not checked

- **The game was never run.** Comments that say what something is for, the names of ours and the mistakes of the original come from reading the code; part of them were written for XGRA and read again here.
- **What the records show and `src/` lacks.** `python tools/records.py` compares the recorded variables and blocks: 1,842 of the 1,937 functions agree, and it lists the other 95. In 83 of them only blocks differ, mostly one empty block that ours lacks: a local that the
  compiler removed, or an inline function without effect (33 are in SCRIPTFN.c). In 12 a variable differs, so their source isn't quite the original's, although the code is the same. Ours has a local that isn't recorded in ColX_SphereCollideWithPolyList and
  ColX_SphereCollideWithNodePolys (s), OC_Trigger_Box_Camera_Collide (pMat), MemGetLargestFree (pFooter), GetFreeVoice (wLRPan, wFBPan), SetDolbyVolume (wFBPan), viBufAddDMA (back), STXConstructDaemon (paletteMap), GameCalcPlayerStartGridTurbos (startGridBoost) and
  BikeWorldCollisionHandler (vibration). A recorded one leaves no record in ours in BikeWorldCollisionHandler (obliqueness), ScriptProcess (dist) and WeaponControlRockets (pDst, pV1, i).
- The `structure:` and `layout:` notes of `match` on matching functions were not settled one by one.
- `rules` has 77 advisories: 33 about assembly (R18) and 15 about accepted values and macros (R17), 19 where the debug info writes a parameter's type in another way (R25), and 10 inline functions whose lines in the original's header can't be told (R7).
- The prototypes of Sony's functions in `include/library.h` are from general knowledge and XGRA. The calls confirm how many parameters there are and which are floats, nothing more.
- **XTimeBarStart and XTimeBarEnd** do nothing in this version. That they are called is recorded; the numbers of the bars are ours.
- `match` compares a text only up to its first zero byte. `compare.py` sees the rest (its CONSTANTS lines), once all functions of a file are there.

## Tests of the tools (2026-12-25)

- **The self-test** (its examples aren't in this repository): both comparison programs accept the 23 right answers and report all planted mistakes (53 and 54); the rule checker gives the 248 findings of its examples; 43 cases planted in a copy of this project, all as expected.
- **Addresses** (with a test script that isn't in this repository): each of the 15,619 addresses in the matching functions was changed in the original, one at a time. `compare.py` noticed all but 92, and in each of these the same four bytes stand at the other address: 0.1f beside another 0.1f, FLT_MAX beside another, an
  empty text on zeros.
- **Planted mistakes** (`build/bin/mutate -s src -n 1 -r 7`): of 1,311 changes 1,203 compile, and `match` noticed all but 5, which change no instruction: `while (2)` for `while (1)` (ColX_FoolProofRayCast), arrays that grow within their padding (FontPrintf, FontStrCreatef,
  CameraDrawMode; the debug info has their sizes), and the shift of a value's upper half where only a lower bit is tested (Trigger_LoadTypeCheck). A change that doesn't compile takes the other functions of its file with it, so each round covers other ones.
- **A clean copy** without `build/`, with only this game's executable in `orig/`, followed the steps of README.md: `extract.py` wrote the same generated files, 4,824 of 4,824 layout checks passed, `compare.py` gave 1,937 of 1,948 with exit code 0 and the same
  functions, and `rules` 0 [match] findings and 77 advisories.
