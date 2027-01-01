<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Reveal Fantasia. Japan. One colour is still out of order. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Reveal Fantasia - Mariel to Yousei Monogatari*<br>
*(PlayStation 2, Japan): C that the original compiler turns back*<br>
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

A byte-matching decompilation of **Reveal Fantasia - Mariel to Yousei Monogatari** for the PlayStation 2, SLPS-25094. The game's executable still has the debug info, so types, names, source files and lines are the originals. It is C, and optimised.

**2,025 of the 2,026 functions of the game's own code** compile to the original's bytes: 504,724 of 506,092 bytes (99.73 %). Fourteen more, such as clip_with_frustum and PerlinNoise_noise3d, are assembly from end to end in the original, or all but the `return`, so they are counted apart. All fourteen are written and identical.

The one that is open is MRCLS_draw (`src/src/miracles.c`), which draws the ring of the miracle fairies: 3 of its 342 instructions differ, the order in which a colour is put together. Its best version stands in `notes/open/`.

NOTES.md says how the compiler was found, what the executable holds, which odd forms the source has and why, and which mistakes the original has.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the game's executable, `SLPS_250.94`, in `orig/` (3,534,841 bytes). SHA-1: `7ff4d4995cc9d9662a13acf2a2a7e70716231323`
2. Unpack Sony's compiler `ee-gcc2.9-991111-01` into a folder of its name in WSL, and enter the folder above it as "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. It is a 32-bit Linux program, so WSL has to be able to run those:

   | File | SHA-1 |
   |---|---|
   | `ee-gcc2.9-991111-01/lib/gcc-lib/ee/2.9-ee-991111-01/cc1` | `4af299f2cebfa6043e876b34af7f8173d99c43c7` |
   | `ee-gcc2.9-991111-01/ee/bin/as` | `51e0893fd2076a4d92cd12056de85f043244377c` |
   | `ee-gcc2.9-991111-01/bin/ee-gcc` | `a7f31a6191c3da5cc15bf44c5d08061be1d55e19` |

   The scripts are written for Windows; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 3,535 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` must say `2025 of 2026 functions match (504,724 of 506,092 bytes, 99.73%); 14 more have a body of assembly and are counted apart, 14 of them are written and identical; 1 files count without their lost texts` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py PICT_draw              # instructions with source lines, variables with registers
python tools/show.py picture.c              # a file's functions, in order
python tools/texts.py STES_updatetext       # the texts that a function, or a file, uses
python tools/compare.py --todo 20           # the smallest functions still to do
python tools/compare.py                     # the gate: build what changed and compare everything
python tools/records.py picture.c           # variables and blocks in the debug info, ours against the original's (no file: all of src/)
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match PICT_draw                   # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match picture.c                   # one line for each function in the file
build/bin/draft picture.c                   # the variables at the top of a file, with their values
build/bin/near PICT_ctrl                    # near-twins in this game
build/bin/rules                             # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- A name that several files have is written with its file: `match book.c _position`.
- Below a MATCH, `structure:` means that the bytes are right but the records of the lines suggest another form of source.
- `CONSTANTS`, `ORDER`, `VALUE` and `DECLARE` lines are about the constants and variables of a file as a whole. They count.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->2,025 of 2,026 functions matched (99.95%), 504,724 of 506,092 bytes (99.73%).

<!-- whole:figures -->With the libraries that the program contains: 2,560 of 2,729 functions (93.81%), 599,976 of 628,880 bytes (95.40%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/reveal-fantasia-japan-decomp) shows these.

<!-- linked:figures -->Linked: 139 of 143 files, 472,884 of 508,012 bytes (93.09%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 506,092 of the 642,424 bytes of code in the executable (79%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| **The game's own:** assembly files for angles, vectors and matrices, one of them `trig.s` | 52 | 3,108 | **not decompiled** |
| Functions of the game that are assembly in the original | 14 | 1,920 | listed in `config/original_asm.csv` |
| Libraries that come with the tools: Sony's, the C library, GCC's | 83 | 12,168 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 4,788 |  |

The programs for the vector units, 6,480 bytes, are here: 1 file in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLPS_250.94 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 568 functions 535 match (95,252 bytes), with everything they refer to; 33 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>What counts</b></summary>

2,040 functions, 508,012 bytes, in 143 C files, and five files with only variables: all of the game's own code that was written in C. zlib 1.1.3 (13 KB), which the game contains, is in `named/`. Its assembler files (3 KB) are listed in `config/left_out.csv`. GCC's library, newlib and Sony's libraries are not among them; `named/` has a part of these.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler and preprocessor | Sony's `ee-gcc` 2.9-ee-991111-01, C |
| Assembler | its own `as` |
| Flags | `-O1 -g -G0` for `src/src/`, `-O2 -g -G0` for `src/math/`, `src/noise/` and `src/procedurals/`; assembler `-g -G0 -al=/dev/null` |

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C, in the original's folders: `src/` stands for its folder `fairy/`, so the game's `src/book.c` is `src/src/book.c` |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | what the game uses of other people's libraries: functions, registers and values. Written by hand |
| `include/names.h` | names of ours for numbers that several files use |
| `include/vector.h` | our macros for the short vector calculations that the original has as assembly |
| `config/functions.csv`, `files.csv`, `headers.csv`, `header_lines.csv`, `variables.csv`, `symbols.csv` | generated by `extract.py`. The headers of this game gave no code, so two of them are empty |
| `config/inlines.csv` | which inline function stands on which lines of a header: none in this game |
| `config/original_asm.csv` | the functions that are assembly from end to end and are counted apart |
| `config/accepted.csv`, `proposed.csv` | places with odd forms: those that are accepted, function by function, and those that wait for a decision |
| `config/lost_texts.csv` | texts of the original whose code is lost, so that `src/` can't have them |
| `config/toolchain.json` | compiler, flags, the original's folder, the encoding |
| `docs/idioms.md` | which C gives which instructions. The first section is about this game |
| `notes/open/` | the best version of each function that isn't in `src/`, `NAME.c` |
| `NOTES.md` | what is known about the game and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

There are two comparers, `tools/compare.py` and `build/bin/match`, written apart from each other. `tools/tests/pairtest.py` changes the addresses in the matching functions of the original, one at a time, and `build/bin/mutate -s src` plants mistakes in the source. NOTES.md, "Tests of the tools", says what came out: every change that makes a difference was noticed.

The tools have tests of their own: `bash tools/selftest.sh FOLDER`, in WSL, where FOLDER is that of Hard Hitter Tennis's decompilation, the project they come from. They need that game's executable in its `orig/`, and its compiler, `ee-gcc2.96`, beside this game's.

</details>
<details>
<summary><b>Credits</b></summary>

The tools come from the earlier projects of the same series, [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp) first.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts and tables that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publisher.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
