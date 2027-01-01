<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="XGIII. USA, 2001. Eleven days later, and repaired. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of XGIII - Extreme G Racing*<br>
*(PlayStation 2, USA): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **XGIII - Extreme G Racing**, PlayStation 2, the American release SLUS-20302 of 2001-08-03.
Its executable still has the debug info, so types, names, source files and lines are the originals. It is optimised. The studio's next game, XGRA, shares part of its code and has two decompilations of its own,
[the American release](https://github.com/Byrgenwerth-Labs/xgra-usa-decomp) and [a prototype](https://github.com/Byrgenwerth-Labs/xgra-prototype-decomp). Where this game has the same functions, their source was the start.
[Dakar 2](https://github.com/Byrgenwerth-Labs/dakar-2-europe-decomp), the studio's game between the two, is a relative as well. The European release of this game has [a decompilation of its own](https://github.com/Byrgenwerth-Labs/xgiii-europe-decomp), which started from this one.

**Progress: 1,937 of 1,948 functions** of the studio's own code compile to the original's bytes, 98.43% of 652,708 bytes: 1,067 of the game's 1,073 functions and 870 of the 875 in the studio's libraries. 91 of the 97 files with functions are
complete, constants included. Eleven functions are open: `notes/open/` has the best version of each, and "Not done yet" below lists them.

NOTES.md says how the compiler was found, what this game has in common with XGRA, which odd forms the source has and why, which mistakes the original has, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the game's executable in `orig/` as `SLUS_203.02.elf` (7,330,564 bytes; on the disc it is `SLUS_203.02`). SHA-1: `50b32c2b9f4242f7d52e6adc034797688ab9357e`
2. Get two compilers from the release "compilers" of [decompme/compilers](https://github.com/decompme/compilers) and unpack each into a folder of its own under `~/ps2-compilers` in WSL:

   | Archive | Folder | |
   |---|---|---|
   | `ee-gcc2.9-991111.tar.gz` | `ee-gcc2.9-991111b` | SN Systems' GCC, for Windows: the compiler |
   | `ee-gcc2.9-991111.tar.xz` | `ee-gcc2.9-991111` | Sony's GCC, for Linux: its preprocessor and its assembler |

   **Mind the names.** The names of the two archives differ only at the end, and SN's (`.tar.gz`, SHA-1 `bff7bd39ecec9d9c80f608461fc87e5757a3907c`) doesn't have the `b`. Both unpack their folders `bin`, `ee` and `lib` without a folder around them. For example:
   `cd ~/ps2-compilers && mkdir ee-gcc2.9-991111b ee-gcc2.9-991111 && tar xf ee-gcc2.9-991111.tar.gz -C ee-gcc2.9-991111b && tar xf ee-gcc2.9-991111.tar.xz -C ee-gcc2.9-991111`, with the archives in `~/ps2-compilers`.
   Afterwards there must be `~/ps2-compilers/ee-gcc2.9-991111b/lib/gcc-lib/ee/2.9-ee-991111/cc1.exe`, `~/ps2-compilers/ee-gcc2.9-991111/bin/ee-gcc` and `~/ps2-compilers/ee-gcc2.9-991111/ee/bin/as`.
   For another place, change "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run the compilers in WSL, which starts SN's Windows programs as they are; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 4,824 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` (about a minute) must say `1937 of 1948 functions match` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

Three tools use XGRA as well, if you have it. None of the steps above needs it:

- `tools/xgra.py` prints XGRA's version of a function. Clone its two repositories and set `HH_XGRA` and `HH_XGRA_PROTOTYPE` to their folders, or put them beside this one.
- `near` also looks for near-twins in the American executable, `orig/XGRA_SLUS_206.32.elf` (SHA-1 `e442b3063ad9dd5515d1071204e0ba4ff14ab7d4`).
- With that file and the prototype's, `orig/XGRA_SLES_000.00` (SHA-1 `d3f700c5545f447dacd966306c179b3d34e660fc`), in place, `extract.py` writes `config/relatives_locals.csv` anew.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py XSwapBuffers               # instructions with source lines, inlined functions, variables with registers
python tools/show.py XG3/src/HUD.c              # a file's functions, in order
python tools/xgra.py HudInit                    # XGRA's version (-p: the prototype's too, without its asserts; -a: with them)
python tools/texts.py LOADSAVE.c                # the texts that a file's functions, or one function, use
python tools/compare.py --todo 20               # the smallest functions still to do
python tools/compare.py                         # the gate: build what changed and compare everything
python tools/records.py HUD.c                   # variables and blocks in the debug info, ours against the original's (no file: all of src/)
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match ResLoadBlock                    # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match Mem/src/MEM.c                   # one line for each function in the file
build/bin/draft XG3/src/HUD.c                   # the variables at the top of a file, with their values
build/bin/near ColX_RayPoly                     # near-twins in this game and in XGRA
build/bin/rules                                 # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the records of the lines suggest another form of source.
- `CONSTANTS`, `ORDER` and `DECLARE` lines are about the constants and variables of a file as a whole. `ABSENT` is a static function that nothing calls yet, so that the compiler drops it.
- To try an open function, copy its code from `notes/open/NAME.c` into its file, in the order of `python tools/show.py FILE.c`.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->1,937 of 1,948 functions matched (99.44%), 642,428 of 652,708 bytes (98.43%).

<!-- whole:figures -->With the libraries that the program contains: 2,645 of 2,860 functions (92.48%), 773,728 of 827,436 bytes (93.51%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/xgiii-usa-decomp) shows these.

<!-- linked:figures -->Linked: 70 of 97 files, 245,220 of 652,708 bytes (37.57%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 652,708 of the 904,420 bytes of code in the executable (72%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 148 | 23,436 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 5,420 |  |

The programs for the vector units, 70,864 bytes, are here: 7 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_203.02.elf vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 764 functions 708 match (131,300 bytes), with everything they refer to; 56 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which files</b></summary>

`src/` is the original's `X:/Dev/`: `XG3/src/CAMERA.c`, `Maths/inc/vecmat.h`. `XG3` is the game's own folder; the others are the studio's libraries, but for `control`, the bikes' physics. The files keep the spelling of the debug info. An inline function of a
header stands once, in its header; the debug info tells which instructions came from which of its lines, and `config/inlines.csv` has the result.

**In `named/`:** zlib. Sony's libraries and the C library have no debug info; a part of them is in `named/`. `tools/game.h` and the top of `tools/stabs.py` decide this.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems' `ee-gcc2.9-991111b` (`cc1.exe`, "2.9-ee-991111b/r4"), C |
| Assembler | Sony's, of the release `2.9-ee-991111` |
| Preprocessor | Sony's `2.9-ee-991111` |
| Flags | `-O2 -g -G8 -ffast-math -fno-common`. Assembler `-g -G8` |

NOTES.md has the evidence. There are no workarounds in the compiler.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C and the headers with inline functions, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | our macros, and what the game uses of other people's libraries: functions, registers and values. Written by hand |
| `include/names.h` | constants that no debug record has, each group with its proof. Written by hand |
| `config/functions.csv`, `headers.csv`, `header_lines.csv`, `variables.csv`, `symbols.csv`, `relatives_locals.csv` | generated by `extract.py`: functions, lines of headers, variables and symbols, and the locals of XGRA's functions |
| `config/inlines.csv` | generated by `tools/inlines.py` from the functions that match: which inline function stands on which lines of a header or a .c file |
| `config/original_asm.csv`, `accepted.csv`, `lost_texts.csv` | functions that were assembly in the original; single places with a form that a rule forbids, each with its evidence; texts that no code reads (none). `rules` and `compare.py` check them. AGENTS.md says when |
| `config/toolchain.json` | compiler, flags, and the include folders of each project |
| `docs/idioms.md` | which C gives which instructions. The first section is about this game |
| `notes/open/` | the best version of each function that isn't in `src/`, `NAME.c` |
| `NOTES.md` | what is known about the game's source and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again. A round on the finished source (`mutate -s src -n 1 -r 7`) planted 1,311 mistakes. 1,203 of them compiled, and 5 of these still matched. All were read, and none is a hole: they
compile to the same code, or change the size of a local array within its padding. In another test each of the 15,619 addresses in the matching functions was changed in the original, one at a time. All but 92 were noticed, and in those the other address holds the
same value. NOTES.md, "Tests of the tools", has the details.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- Eleven functions are open. NOTES.md, "The open functions", says what is known about each.

  | function | file | instructions that differ | why it is open |
  |---|---|---|---|
  | FETaskVolumeBGM | FRONTEND.c | 3 of 157 | it matches only if a member is `volatile`, and nothing in the game shows why it should be |
  | FECurrentCupMovie | FRONTEND.c | 0 of 14 | it matches only with an `if` whose contents nobody can know |
  | XGSfxTriggerPlay | XGSFX.c | 1 of 455 | the two operands of one sum are swapped |
  | ScriptSet | SCRIPT.c | 14 of 189 | two registers are swapped |
  | ScriptCopybackParameters | SCRIPT.c | 31 of 213 | two registers are swapped |
  | ScriptEvalIntegerExpression | SCRIPT.c | 75 of 420 | three registers are swapped |
  | ScriptEvalFloatExpression | SCRIPT.c | 78 of 384 | three registers are swapped |
  | AICycleAntiBlocking | AI.c | 28 of 240 | two registers are swapped |
  | FESetFont | FRONTEND.c | 12 of 14 | the address of a variable is loaded in another way |
  | NowLoadingStart | NOWLOADING.c | 41 of 340 | something without code stood where the corners of the picture are set |
  | PlayerWepFreeAll | PLAYERWEP.c | 58 of 144 | the original loads values again that ours keeps in registers |

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The names of over 300 locals and inline functions and of many constants are ours, because the debug info doesn't have them. They say `// our name`, or stand in `include/names.h`. Others come from XGRA.
- Several forms of source can give the same optimised code. In 12 matching functions the debug info lists another variable than ours has, and in 83 other blocks. NOTES.md, "Not checked", names the 12, and `python tools/records.py` lists all.

</details>
<details>
<summary><b>Credits</b></summary>

The tools come from the decompilations of [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), Go Go Golf and XGRA. The compilers are kept by [decompme](https://github.com/decompme/compilers).

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
