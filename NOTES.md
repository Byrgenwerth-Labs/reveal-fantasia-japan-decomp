# What is known about this game

## State

2,025 of 2,026 functions match (504,724 of 506,092 bytes, 99.73 %); fourteen more are assembly throughout, or all but their `return`, and are counted apart (`config/original_asm.csv`). `tools/compare.py` and `build/bin/match` both say so, with exit code 0, and `rules` has no [match] finding.

**The open one is MRCLS_draw** (`src/src/miracles.c`, 1,368 bytes): 3 of its 342 instructions differ. It puts a colour together out of its halved parts. The original works out `r >> 1` behind `(g >> 1) << 8`, ours in front of it. `notes/open/MRCLS_draw.c` has the best version and what was tried.

What the files are about:

| file | what |
|---|---|
| `src/src/main_ps2.c` | the start |
| `src/src/picture.c` | a picture that is laid over the game: the simplest of the menus, and the model for the others |
| `src/src/caption.c` | a caption that fades out by itself, another small menu |
| `src/src/vibrate.c` | the controller's vibration |
| `src/src/whook.c`, `src/src/disctype.c` | four small functions |
| `src/src/init.c`, `mainloop.c`, `debug.c`, `debugsw.c` | the main loop and its first mode, helpers for the debugger |
| `src/src/zone.c`, `packet.c`, `dmaqueue.c` | memory, buffers for DMA packets, the queues of DMA transfers |
| `src/src/fs.c`, `iopctrl.c`, `memcard.c` | files of the disc, the I/O processor, the memory card |
| `src/src/pad.c`, `padut.c` | the controllers |
| `src/src/gamecnf.c` | the state of the game that is saved, and its tables |
| `src/src/movie.c`, `movtest.c` | films, and a menu to test them |
| `src/src/filer.c`, `nameent.c`, `optional.c` | the menus for saving, for names and for the options |
| `src/src/menu.c` | the tree of the menus, their commands and the way they move and fade |
| `src/src/sell0.c` to `sell3.c`, `repay.c`, `swin.c` | selling materials: the list, the price, how many and the sum; the amount of a repayment; the windows with the money and the number of fairies |
| `src/src/matwin1.c`, `matwin2.c`, `matmix0.c`, `matmix1.c`, `mixres.c`, `mixcard.c` | the materials that the player has, and how they are mixed |
| `src/src/evitem.c`, `randmat.c` | the event items, and the window with the materials of a dungeon on the map of the world |
| `src/src/miracles.c`, `miraclei.c`, `skill.c` | the choice of a miracle fairy and the window about it, and the skills of the fairies; `MRCLS_draw` is open |
| `src/src/sndctrl.c`, `sndtest.c`, `spulev.c` | music, voices and sound effects, also of objects in the world; a menu to test them; the meters of the 48 voices |
| `src/src/dbgmenu.c` | a menu that changes the flags, numbers and materials of the game |
| `src/src/dmapctrl.c`, `dunmaps.c`, `dunmapl.c`, `worldmap.c`, `wmapman.c` | the maps of the dungeons, small and large, and the map of the world |
| `src/src/r12bar.c`, `extmenu.c`, `retmenu.c` | the bars for R1 and R2, the extra menu, the question whether to go back to the Tree Hut |
| `src/src/titmenu.c`, `topmenu.c`, `comswin.c`, `statwin.c`, `goldcrns.c`, `nameplt.c` | the title screen, the menu inside the game, the windows for commissions, for the player's state and money, the name above a message |
| `src/src/book.c`, `bookc.c`, `bkfairy.c`, `bkmanual.c`, `illust.c` | the book of the fairies: pages, cover, index, the buttons that it uses, its pictures |
| `src/src/trfairy.c`, `trbook.c`, `trmanual.c`, `selfairy.c`, `eqfairy.c` | making a fairy out of materials, and which fairies lie on R1 and R2 |
| `src/src/prologue.c`, `stfrol.c` | the texts that run up the screen at the start and at the end |
| `src/src/hapbar.c`, `darkness.c`, `smoke.c` | the bars for HP and AP, a coloured layer and smoke over the picture |
| `src/src/font.c`, `window.c`, `console.c`, `strut.c` | fonts, the windows for dialogues and choices, a console, numbers and Japanese characters as text |
| `src/src/fade.c`, `fadeptn.c`, `fadetest.c`, `miscel.c` | fades and wipes, a menu to test them, colours |
| `src/src/script.c`, `scrfntab.c` | the scripts' interpreter and the 360 functions that a script can call |
| `src/src/gs.c`, `rendps2.c` | the graphics synthesizer: its buffers and registers, and the drawing engine: states, matrices, lights, materials, and the packets for vector unit 1 |
| `src/src/grbatch.c`, `txs.c`, `rfont.c` | the list of flat drawing commands that all menus use, pictures made of tiles, the font for messages of the debugger |
| `src/src/texture.c`, `tcache.c`, `material.c`, `light.c` | textures and the memory of the graphics synthesizer that they share, materials, lights |
| `src/src/renderlist.c`, `billbrd.c`, `clip.c` | the objects in the order of their depth, quads that turn to the camera, cutting polygons at a plane |
| `src/src/camera.c`, `camobj.c`, `warp.c` | the cameras, how they move, and the change to another map |
| `src/src/effector.c` | effects that move, turn, colour or morph an object over a time |
| `src/src/player.c`, `actor.c`, `objfunc.c`, `shoot.c` | the player: running, jumping, climbing, gliding, diving, lifting; moving and falling of the other figures; what the player shoots |
| `src/src/figure.c`, `bone.c`, `model.c`, `maxtcb.c`, `lwkey.c` | figures and their skeletons, containers of models, and the movements from 3D Studio MAX and LightWave |
| `src/src/collide.c`, `floor.c`, `cell.c` | collisions of boxes, spheres and lines, the floors below a point, the rooms of a world |
| `src/src/object.c`, `objmisc.c`, `thing.c`, `entity.c`, `database.c`, `world.c` | the objects of a world, how they fall and push each other, what a script puts there, the files that they come from |
| `src/src/poly.c`, `terrain.c`, `shadow.c`, `vu0.c`, `game.c` | drawing without vector unit 1, terrain, shadows, boxes and matrices on vector unit 0, and the mode in which one plays |
| `src/src/cloth.c`, `src/cloth/physenv.c`, `src/src/water.c`, `src/procedurals/water/water.c` | cloth and water |
| `src/src/particle.c`, `rain.c`, `fog.c`, `flare.c`, `skybox.c`, `rock.c` | particles, rain, fog, the sun's glare, the sky, a rock that breaks apart |
| `src/math/matrix_c.c`, `quat.c`, `spline.c`, `hsv.c`, `randmt.c`, `fmath_c.c`, `src/noise/*.c` | matrices, quaternions, curves, colours, random numbers, rounding, noise |
| `src/src/globals.c`, `data.c`, `modules.c`, `ps2const.c`, `src/math/fconst.c` | files that have only variables |

## What the executable holds

`SLPS_250.94` has debug info in the form that GCC writes (stabs within .mdebug): types, functions with parameters and locals, the source line of every instruction, and the names of the source files.

- **The game's own code** is 0x1000C8 to 0x17DC28: 2,040 functions, 508,012 bytes, in 143 C files, five more files with only variables, and `src/flagsym.c`, of which only the name is left. They were compiled in one folder named `fairy/`, for which `src/` stands. What the records name above it is a programmer's own folder and is left out here.

| folder | what | files with functions | functions | bytes |
|---|---|---|---|---|
| `src/` | the game | 132 | 1,946 | 484,784 |
| `src/cloth/` | how cloth moves | 1 | 24 | 5,652 |
| `math/` | matrices, quaternions, curves, colours, random numbers | 6 | 48 | 9,744 |
| `noise/` | noise functions | 3 | 15 | 4,172 |
| `procedurals/water/` | a surface of water | 1 | 7 | 3,660 |

- **The game's own assembler,** 0x178AA4 to 0x1796F8, 3,156 bytes: `trig.s`, `vec3d.s`, `vec2d.s`, `vec4d.s`, `matrix.s`. `ramfont.s` has only data. They were written in assembly, so there is no C to find. They aren't in the count, and their functions are declared in `include/library.h`.
- **zlib 1.1.3,** 0x17DC28 to 0x180F50, 29 functions in 9 files, 13,052 bytes. Its version stands in one of its texts. It has records like the rest, but it is public source of other authors, so it is left out of the count. **1.1.3 itself, in `named/zlib/`, gives all 29 functions,** compiled with SN's 991111b, `-O2 -G0`. Before that, only 1.1.4 had been compared: version 1.1.4, compiled with the game's compiler, `-O2 -G0` and every `long` as an `int`, matches in 24 of the 29 functions, 4,916 bytes. The other five are inflate_blocks, inflate_codes, inflate_fast and huft_build, and `zcalloc`, all 19 of whose instructions differ, so the game probably has its own. Version 1.1.3 itself wasn't at hand; that the first four differ because 1.1.4 changed them is a guess.
- **Left out as well:** Sony's libraries (2.3.0 to 2.3.4), newlib and GCC's library.
- **Texts are Japanese,** in Shift-JIS: 355 of 356 texts with such characters can be read as Shift-JIS, none as EUC. The files here are UTF-8, and the tools convert.
- **No header has code.** Every line record names the .c file itself. Yet the same few calculations for vector unit 0 come again and again, so they were macros (below).
- **Types:** 692, and 3,535 of 3,535 checks of sizes and offsets pass with the headers here. `vec4d`, `COLORVALUE`, `matrix` and `quaternion` lie on multiples of 16.
- **Five names of functions occur in several files:** `_position` (48), `_ctrl_comm` (18), `_reset` (7), `_v2map` and `test_point_in_plane` (2 each).
- **The menus:** 48 files have the same build. `src/src/picture.c` shows it, and `include/names.h` has our names for the numbers that they share.

## The compiler

Sony's `ee-gcc` 2.9-991111-01 with its own assembler, `-G0`. `src/` was compiled with `-O1`, `math/` and `noise/` with `-O2`.

The evidence is a count. 1,446 functions that a program wrote from the instructions were compiled with each compiler in turn; the more of them come out as in the original, the better it fits. All of them were written before the comparison, with the first compiler of the table as the measure, so small differences between others say little.

| compiler | matching functions of 1,446 |
|---|---|
| **2.9-991111-01** | **1,046** |
| 2.9-991111a, 2.9-991111, SN's 2.9-991111b | 1,015 each |
| 2.9-990721 | 1,000 |
| 2.95.2-273a | 412 |
| 2.96 | 187 |

2.95.3-114 and 2.95.3-136 were only counted in an earlier round with 1,024 functions: 320 and 339, where 2.9-991111-01 had 629.

| the same compiler with | matching functions |
|---|---|
| the assembler of 2.96 | 1,035 |
| the assembler of 2.9-990721 | 984 |
| `-O2` for `src/` | 300 |
| `-O3` for `src/` | 233 |
| `-O1` for `math/`, `noise/` and `procedurals/`, too | 1,024 |
| `-O3` for these three | 1,045 |
| `-ffast-math` | 1,029 |
| `-G8` | 872 |

- **-O1 also shows without a count:** the functions aren't scheduled. Each begins with its `sd` in a row, and the instructions follow the source's lines.
- **-G0:** no instruction of the game uses `$gp`.
- **The assembler writes a listing** (`-al=/dev/null`, which nobody keeps). Without one it puts three `nop` in front of x_copy_camera's jump back (0x121320) where the original has two, as soon as sel_win_common stands in front of it in the file: it takes the loop for a very short one of the R5900, depending on where a block of its memory ends. With a listing both functions match and no other function of the game changes. Why the original's build made a listing isn't known.
- **Can't be told from the instructions so far:** `-fno-common`, `-fno-strict-aliasing` and `-funsigned-char`. All three give the same 1,046.
- **zlib agrees:** 24 of its functions come out of the public source with this compiler and `-O2`; with `-O1` only the smallest do.
- **`procedurals/` has `-O2`, too:** with `-O1` six of its seven functions differ.
- The game's records write `long long int` with 24 octal digits, as Sony's compilers do. SN's writes 44.

## Accepted forms

These kinds are accepted. `config/accepted.csv` lists them function by function, with what the instructions show; `config/proposed.csv` is for those that wait for a decision, and is empty now.

1. **Vector macros,** 115 functions: short calculations for vector unit 0, always with the same instructions. Names of ours in `include/vector.h`:

   | macro | what | places | functions |
   |---|---|---|---|
   | `V3D_SUB(d, a, b)` | d = a - b | 76 | 53 |
   | `V3D_SCALE_ADD(d, a, b, t)` | d = a + b * t | 51 | 33 |
   | `V3D_ADD(d, a, b)` | d = a + b | 35 | 24 |
   | `V3D_SCALE(d, a, t)` | d = a * t | 27 | 19 |
   | `V3D_CROSS(d, a, b)` | d = a x b | 13 | 11 |
   | `V3D_MIDPOINT(d, a, b)` | d = (a + b) / 2 | 19 | 8 |
   | `V3D_NEGATE(d, a)` | d = -a | 3 | 3 |
   | `V3D_SCALE_ADD2(d, b, t)` | d += b * t | 30 | 22 |
   | `V3D_ADD2(d, b)` | d += b | 31 | 20 |
   | `V3D_SCALE2(d, t)` | d *= t | 19 | 17 |
   | `V2D_SCALE2(d, t)` | d *= t, for x and y alone | 2 | 2 |
   | `V3D_COPY(d, a)` | d = a, with w = 0 | 2 | 1 |

   EFF_ROCK_explode has d = d - b, and matches with `V3D_SUB`, so there is no short form for it.

   With ordinary float calculations in their place 25 instructions stand against 16 in CAM_move (V3D_SCALE_ADD2), 16 against 13 in ClothPhysEnv_ApplyUserForce (V3D_SCALE), and 125 of 219 differ in warp_loop (V3D_ADD2, V3D_SCALE_ADD2).

   **The short forms with a 2** have the same instructions, but one operand less, so the compiler gives the addresses other registers. Of 36 places where the result is the first operand, tested one by one, 12 match only with the short form (5 to 27 instructions differ with the long one: warp_loop, follow_camera, CMODE_fly_through, CAM_init_firstperson, player_jump, player_action ...), and 20 with either. We write the short form at all of them.
   Four match only with the long one, `V3D_SCALE_ADD(&obj->location, &obj->location, &obj->axis[2], -ap->offset_anim.y)` in player_climb_ladder, player_climbon, player_lift and player_push: 5 instructions differ with the short one.

   `V3D_MIDPOINT` loads `f_half` (`fconst.c`) into `$t0` inside the assembly, at all 19 places: with the number as an operand 6 of 90 instructions of EFF_fairy_tail differ.

   **Calculations with a number as their result,** 75 functions. At 124 of the 170 places the debug info has the locals of these macros, `__f`, or `__u` and `__v`, in a block of their own; at the others the value went straight into another variable. The names of these locals are recorded, those of the macros are ours.

   | macro | what | instructions | places | functions |
   |---|---|---|---|---|
   | `V3D_DOT(a, b)` | a . b | `mula.s $f0,$f1; madda.s $f2,$f3; madd.s x,$f4,$f5` | 72 | 39 |
   | `V3D_MAG_SQUARED(a)` | a . a | `mula.s $f0,$f0; madda.s $f1,$f1; madd.s x,$f2,$f2` | 16 | 9 |
   | `V4D_DOT(a, b)` | the same with w | the same with four products | 2 | 1 |
   | `V4D_MAG_SQUARED(a)` | a . a with w | the same with four products | 1 | 1 |
   | `FABS(x)` | the value without its sign | `abs.s` | 54 | 28 |
   | `FSQRT(x)` | the square root | `sqrt.s` | 16 | 15 |
   | `FRSQRT(x)` | 1 / the square root | `rsqrt.s x,$f1,y`, with 1 loaded into `$f1` inside the assembly | 9 | 6 |

   The dot products use the same registers at every place. With the ordinary calculation 52 of 65 instructions of CAM_calc_view_matrix differ. FSQRT has been tried with OBJ_in_cell, SND_updobjsfx_fake and SND_updobjvox_fake, FRSQRT with OBJ_bbox_collide.

   **Two macros without assembly,** `V3D_COPY3(d, a)` for x, y and z (39 places in 21 functions) and `V3D_SET(d, a, b, c)`, which also sets w to 0 (235 places in 110 functions). The original has these assignments on one source line each time. In render_skyplane it also works out the address of the target once, as with a pointer for an argument, and that address is the one of a member. The names are ours. Where the records show a line for each member, the source has a statement for each. At 15 places in eight functions, six of them in CAM_init_viewport, x, y and z stand on one line without a w; these are written as three statements.

2. **Hardware registers,** 13 functions: the instructions read and write the addresses of the DMA channels, of the graphics interface, of the GS and of the image processing unit. `include/library.h` has them with Sony's names.
3. **`ExitHandler()`,** the two interrupt handlers `_timeint` and `dmaEndHandler`: `sync.l; ei` at the end, Sony's macro for that place.
4. **`SYNC()`,** `add_dma_queue`, `PS2GS_SetDefDrawEnv` and `PS2GS_SetDefClear`: a lone `sync.l`. The name is ours.
5. **Assembly of a function's own,** 38 functions: calculations for vector unit 0 and with 128-bit registers that no macro above gives, for example in `poly.c`, `vu0.c`, `rendps2.c` and SPUL_draw. Only the instructions that C can't give are written as assembly. A function with no C but its `return` stands in `config/original_asm.csv` and isn't counted as matched: `clip_with_frustum` (`camera.c`), five of `vu0.c`, isvu0_busy, isvu1_busy and MakeupVertexNoShade (`rendps2.c`), OBJ_world2local_matrix (`object.c`), ClothPhysEnv_IntegrateSysOverTime (`physenv.c`) and PerlinNoise_noise1d, _noise2d and _noise3d (`perlin.c`). Noise1d has only ordinary instructions, but the addresses of both tables come in front of everything, a table of WORD is read with `lh`, and a number goes to a whole one and back without leaving `$f2`: written in C hardly an instruction stands where the original has it.

6. **Two casts that the menus need,** as macros of ours in `include/names.h`:
   - `FLD_RGBA(mt->m.nf)`, which is `*(UINT32 *) &mt->m.nf.r`: the four bytes of a colour are read as one number (0x15E504, one `lw`), as GRBAT_set_txs takes them. Without the cast 2 of 64 instructions of PICT_draw differ.
   - `MENU_TEXTURE(menu, 1)`, which is `((void **) ((MENU *) menu)->texd)[1]`: `texd` is recorded as `void *`. MENU_loadtex and MENU_loadtex1 leave a number there and behind it that many pointers to textures.
7. **The flags of the game,** `GCNF_FLAG(cnf, n)`, `GCNF_SETFLAG(cnf, n)` and `GCNF_CLRFLAG(cnf, n)`, macros of ours in `include/names.h`. `GAMECNF.f` is recorded as `UINT32 f[256]`, but the instructions take byte `n >> 3` and in it bit `n & 7`, with constant numbers and with calculated ones, in 23 files. One form of the macro gives the original's instructions in all functions where it was tried: as a condition (`_ctrl_comm` of `hapbar.c`, MENU_ctrl_root, BOOK_updatetext) and as a value (GCNF_nfairyreculc, GCNF_eqfairybeen, SKILL_proc). Without its `!= 0` these last three differ in 13 of 61, 13 of 16 and 5 of 112 instructions, and with `>> (n & 7) & 1` in its place `_ctrl_comm` of `hapbar.c` in 15 of 80.
8. **Two empty tests in set_projection_matrix** (`camera.c`): the original works out `|fFarPlane - fNearPlane|` (its line 312) and `|sin(fFOV / 2)|` (line 315) and uses neither. Behind each there is room for one line that gave no code. So there were two conditions whose bodies are empty in the release. guess: the limit, 0.01. Without the two tests 27 of 125 instructions differ, with a `return` under them 21, with them none.
9. **`volatile`,** which the debug info doesn't record, for what an interrupt handler, another processor or a debugger changes. `tools/extract.py` has the members, with the reason that `include/types.h` prints:
   - `enabled`, `index_current` and `index_tail` of `dmaqueue`: the interrupt handler dmaEndHandler and add_dma_queue share them. Without it 6 of 28 instructions differ in dmaEndHandler, 8 of 14 in reset_dma_queue, 12 of 86 in add_dma_queue and 11 of 15 in is_dma_busy. Each of the three is needed. `handler` must not have it: 7 of 31 instructions of close_dma_queue differ with it.
   - `sig` of `ISNDMGETSTA`: the I/O processor sets it, and MOV_kill waits for it. 5 of 52 instructions differ without.
   - `wait_flag` in `debug.c`: the loop of DEBUG_wait loads it on every pass. 5 of 13 differ without. Nothing in the game sets it.
   - Two locals, `v0` of test_on_plane2 and test_on_plane3 (`floor.c`), which nothing else can change: `v0 = v1` calls memcpy, as this compiler does for a structure only when it is `volatile`, and v0.x and v0.z are loaded twice (0x16E160, 0x16E1A4, 0x16E1B0). 73 of 83 instructions differ without. Also tried: memcpy() written out (73), memmove() (18), `volatile` for v1 alone (17). Why the original has it isn't known; V3D_ADD writes v1 without telling the compiler, which would be a reason.
10. **The wait for the next picture in mainloop** is assembly: `_customtick` is an `int`, but `lh` reads its lower half into `$t0` and again and again into `$t1` until the two differ (0x100764 to 0x100780). With an ordinary loop 13 of 142 instructions differ.
11. **`goto reset_ticks` in mainloop,** from one arm of an `if` back into the other. The label has the original's line 194 to itself and the jump line 202, and the instructions jump back, too (0x1006AC). With `||` 39 of 143 instructions differ, with the statements written twice 40 of 150.
12. **A value that nothing reads, in MTES_draw** (`movtest.c`): line 292 loads `fct` (0x15BE94), and nothing uses it. Without the statement 1 of 230 instructions differs, and an empty `if` doesn't help. guess: the expression, with which other menus let a colour pulse.
13. **A loop that only counts, in MTES_ctrl** (`movtest.c`, 0x15BB60 to 0x15BB78). It stands in the instructions.
14. **The steps of a stick,** `STICK_STEPS(n)`, a macro of ours in `include/names.h`. 24 files have the repeat counters `INT32 stick[12]`, which `PAD_dir_a2d` fills. The instructions read the upper half of a counter with `lhu` and clear it with `sh zero`. With `stick[0] >> 16` and `stick[0] &= 0xFFFF` 37 of 485 instructions of FTES_ctrl differ, with `& 0xFFFF0000` 43.
15. **A test that never holds, in the seven conversions of whole numbers** (`strut.c`, STR_udec2str to STR_dec2str_f): the loop over the digits has the two tests `n && cs`, and its body begins with `if (!n) { break; }`. In STR_udec2str line 23 tests `cs` on the way in and `n` and `cs` at the end, line 24 tests `n` once more (0x12206C) and leaves the loop, and line 24 is recorded again behind it. The other six are the same. Without it 44 to 63 instructions of each differ.
16. **Three small pieces of assembly in STR_float2str** (`strut.c`): the sign bit of a `float` with `mfc1`, and twice the whole part as an `int` and as a `float` in one, `cvt.w.s; mfc1; cvt.s.w`. The last instruction takes `$f0` although the `int` is already in `$v0` (0x122C28), and lines 301 to 305, 312 to 319 and 332 to 339 behind the three places are empty, as after a statement of several lines. In C at best 21 of 63 instructions differ, with only the first as assembly 9 of 59, with only the other two 17 of 60.
17. **The value that nothing reads and the loop that only counts** (12 and 13) are in FTES_draw and FTES_ctrl (`fadetest.c`), too: line 300 loads `fct` (0x14A768), and 0x14A094 to 0x14A0B4 is the loop. WS_close (`window.c`) has such a loop as well. STES_draw (`sndtest.c`) has the value: line 1357 loads `fct` (0x1471B4), and without it 1 of 75 instructions differs.
18. **`MIN(a, b)` and `MAX(a, b)`,** macros of ours in `include/names.h`, `((a) < (b) ? (a) : (b))` and `((a) < (b) ? (b) : (a))`. Wherever one limit stands inside another, the instructions work the inner one out twice, as a macro does. Of the four ways to write the pair only this one gives the original's instructions at all 107 places where they were compared; the others lose two to five functions of `console.c`, `fade.c`, `fadetest.c`, `font.c` and `hapbar.c` (118 to 209 of 481 instructions of FTES_ctrl, 6 to 14 of 76 of HAPBAR's `_ctrl_comm`, 17 of 99 of CON_ctrl). The order of the arguments counts: `MAX(ap->crh, h >> 3)` in `_setcell`, not the other way round.
19. **`*(INT32 *) &object->location.x`** in x_obj_get_x, x_obj_get_y and x_obj_get_z (`scrfntab.c`). A script's values are recorded as INT32, and many of them are floats, so the script functions read and write them as `*(float *) &args[-1]` and `*(float *) &s->reg`. These three copy the float as a whole number (`lw`, `sw`): with `*(float *) &s->reg` 4 of 8 instructions differ.
20. **A local that nothing reads,** at the top of six functions: `MENULIST *ml = &((MENULIST *) mlist)[ML_...];` in TITM_draw, TBOK_draw, TRMAN_draw, SELL1_draw and MRCLI_draw, and `GAMECNF *cnf = pWorld->cnf;` in SKILL_free_next. In the five menus the original first copies the parameter `menu` into a saved register and then that one into `mt` (0x177C4C). The compiler merges the two when `mt = menu` directly follows the parameters. As soon as the function uses `mlist` as well, that parameter stands between them, even if nothing is left of the use. Without the line 34 of 133, 2 of 192, 5 of 110 and twice 3 of 60 instructions differ. This proves that a parameter was used, not which one or for what: a line with `tick` does the same. `ml` is the line that nearly all sister functions have. It is written only where the instructions show it and a sister function has the same line. The records don't have the local, because it got no register.
21. **Copies of 16 bytes at a time** with `lq` and `sq`, as assembly inside a function. They always take the same registers, and the other variables keep away from these, although they are free:
    - clip_poly, 0x109DA4 to 0x109DB8: 32 bytes of a vertex by `$v0` and `$v1`. The address of the target is worked out in `$a0` between the two loads, so that belongs to the assembly, too. `out[ov] = *q0;` differs in 29 of 131 instructions, with locals of 128 bits 16 differ.
    - render_poly: two vertices at once by `$v0` to `$a1` (0x10D6A8), and in front and behind a single one, `VERTEX_COPY(d, a)` of `include/vector.h`, a name of ours. The lines 2221 to 2230 behind the first are empty. In C at best 3 of 131 differ, and that needs eight locals that the records don't have.
    - RenderEngine_set_material, 0x10BCD8 to 0x10BD04, all on line 1163: 72 bytes of a material by `$t0` to `$t3`. `lw` reads the 16 bits of `Flags` together with the member behind it. With an assignment for each member 107 of 313 differ.
22. **`VU_STAT()`,** PS2GS_SyncPath: `cfc2` of the register that says which vector units are running. The debug info has the macro's local, `__d`, in a block of its own at each of the four places. The name of the macro is ours. With a call of isvu1_busy 94 of 208 instructions differ.
23. **`goto` into another arm of an `if`,** in twelve more functions than mainloop (11). The jump of the original has a source line to itself, or goes back to code in front of it. Written twice, or with `||`, the compiler keeps the later copy, or keeps both. The names of the labels are ours; `config/accepted.csv` has the instructions that differ, from 5 of 216 (RenderPolySubModel) to 118 of 413 (render_animate_object).
24. **`dist` in BOX_find_near_edge** (`collide.c`): nothing reads it, and it gives no instruction. But its number, the largest `float`, stands among the constants of the file (0x1DD4FC), and calc_forward_object_distance has the same line at the same place.
25. **`ml` in WMAP_draw,** as in 20: 3 of 268 instructions differ without it.

## Mistakes of the original

They stay, and the source has `// BUG:` at each place.

- `reset_dma_queue`: the pointer isn't moved on in the loop, so only channel 0 is reset, three times.
- `DEBUG_vif_check_stall`: a format has `%02:` where the number of the quadword was meant.
- `FS_seek`: works out a position from the start of the archive and then hands on the caller's mode, so it is only right for SCE_SEEK_SET. The game calls it with nothing else.
- `_Z_Realloc`: a block that shrinks by less than 80 bytes is copied in its old length into the new, shorter one. When a block is split and the next one is in use, that one's `prev` still points at the first part.
- `FLR_ctrl_s2f_ok`: after loading, the entries 30 to 32 get the command that was meant for the bars, 1 to 3.
- `MTES_ctrl`: a changed colour value is marked with the bit of the width.
- `MENU_clrpost`: counts from entry 1, but begins with entry 0, so the last entry is never cleared.
- `MISC_CompareFLD`: a changed width or height copies `x`, not the size, and the depth is compared with `y`.
- `FNT_init`: adds the address of the file twice when it looks for the header of the texture. The table that it fills isn't right then.
- `CON_printf`, `FNT_printf`: a `#` behind `%` is never skipped, so the loop doesn't end.
- `STR_length`: a control character is never skipped, so the loop doesn't end.
- `DARK_ctrl_close`: waits until the overlay has moved to the right, but it only fades. So it stays, invisible, until the next one is created.
- `OPTNL_create`: sets `sy` of the first window twice and that of the second not at all.
- `x_npc_look_at`: takes the number of the figure from the argument that holds the point's Y.
- `x_set_object_id`, `x_get_obj_from_id`: the number 0 isn't kept out and stands for the place in front of `obj_array`.
- `CAM_look_at`: when the upward direction and the world's Y axis both lie along the line of sight, it tries the Z axis, but with the factor for Y.
- `_ctrl_comm` of `matmix0.c`: takes the first of a material's three chances in all three cases, so the flags 1346 and 1347 make no difference when materials are mixed.
- `MATW1_create`: scrolls the list by the number of materials, not by the place of the one that was chosen.
- `EQFY_create`: the same with the number of fairies.
- `STAW_ctrl_close`, `GLDC_ctrl_close`: wait until the window has moved to a point on its right, but ask whether it is on the left of it. So it vanishes at the first update and never shrinks or fades.
- `RMAT_updatetext`: empties the list by one counter and fills it by another, so an icon of the list before can stay in its place.
- `DMAPL_dispat`: when the large map is to be hidden and doesn't exist yet, it is created, but the flag is written through the old pointer, which is NULL.
- `SPUL_draw`: the bars of the right side are switched by `dl`, the voices that sound on the left, not by `dr`.
- `RenderEngine_set_state`: the table has RS_PRIMTYPE as a field without bits instead of a byte of `rs`. So the shape never changes, and the comparison reads far behind `GsRegs`.
- `RenderEngine_get_state`: uses the offsets of the table, which are in bytes, as the number of a word. So the distances of the fog and the ambient colour come from behind `rs`.
- `RenderList_render_leaf`: the loop over the parts of a jewel never moves on to the next part, so it draws the first one several times.
- `_txs4_size`: goes on by two vertices where a quadrilateral has four, so it looks at the wrong vertices for the flag that leaves one out.
- `GRBAT_set_txsclt`: gives the size of a palette as 16 and 16, but these are exponents. The number of pixels becomes 1 << 32, which is 0, and no colour is sent.
- `tc_alloc_leaf`: goes on to the next entry of a list after it has taken the entry out of that list.
- `tc_retrieve_block`: when a block of texture memory is cut in two, the first part keeps the address that its record had before.
- `add_rfont_char`: a space moves a coordinate that has no value yet, and one value of the colour is read behind the end of `rfont_color`.
- `PS2GS_SyncPath`: a message prints the state of the vector units under the name of the VIF's.
- `SKYBOX_colour`: green gets the value for blue, and the one for green is never used.
- `WATERSURF_CalculateWaterNormals`: its assembly adds to `u` without telling the compiler. So the last point of each row gets the place in the picture that belongs to the second one.
- `WORLD_load`: gives the figures their sounds under a number that is one too small. The first one's go to the player, each other one's to the figure before it.
- `render_animate_object`: puts the place of the shadow through the matrix of a point of the object, although it is a place in the world. Only the order of drawing depends on it.
- `ClothPhysEnv_AllocSpring`, `ClothPhysEnv_AllocCollisionPlane` and `ClothPhysEnv_AllocSphere`: give memory from Z_Alloc() back with free().
- `WATERSURF_interpolate`: takes `x` for the row and `z` for the column. The points stand the other way round, so what floats on the water moves with another place of it.
- `f_ceil`: compares with 0xF149F2CA, the bits of -1.0e30f, which C takes as an unsigned number. So two of its tests always fail.
- `m4_look_at`, `axis_look_at`: when the upward direction lies along the line of sight, they try the Z axis, but with the factor for Y, as CAM_look_at does.
- `test_on_floor_in_cell`: goes on to the next face by the number of corners, but each corner has two or more numbers. So it stops half way.
- `PredictCollision`: takes the destination and seven corners instead of the eight corners of the box.
- `collision_line_with_plane3`: takes the wrong corner for the first one, and mixes a place in the world with places in the space of the object.
- `CAM_line_bbox_collide`: compares the direction with the box where the place was meant, and uses `s`, which never got a value.
- `CAM_line_cylinder_collide`: mixes a place in the world with one in the space of the object.
- `test_point_near_plane`: compares a distance with the square of the radius.
- `CAM_sphere_collision`: hands on `cs` before its `target` has a value.
- `get_floor_pos_multi`: tests the first point for each of the points, in two of its cases.
- `find_first_climbable_object`, `find_next_climbable_object`: `result` never got a value, so its other bits are left to chance. The second one also has locals that hide `y1` and `y2`, and changes `BelowObj` even when the top of the object is lower than `y1`.
- `AseRotController_InitTCBData`: behind the loop it hands on the keys n - 3 and n - 2 instead of the last two, and with two keys it reads in front of the list.
- `fn_actor_moveto`: limits an angle in radians by the number of degrees in a radian, so it is never limited.
- `player_climbon`, `player_push`: compare the bits of a `float` with a limit, so every value but 0 is above it.

## Records that the source here doesn't have

- **An empty block** at the start of a function or of another block, in the ..._close(), ..._draw() and `_position()` of `picture.c` and `caption.c`, and in CAPT_kill. The original had a declaration there that leaves no variable, most likely `extern WORLD *pWorld;` or its like. No instruction depends on it, so it isn't in our source.
- **`ml` in PICT_kill** is a name of ours. The address of the menu's entry is loaded in front of everything else, so a local got it first. The records don't have one. Without it 3 of 11 instructions differ.
- **Own blocks around the later locals** of set_projection_matrix, CMODE_fix_lookat, CMODE_fix_lookat_to and x_start_event. Their locals stand at the top here; the instructions are the same.
- **`f_sincos(angle, s, c)`** comes from the assembler file `trig.s`, which has no records. The order of its parameters is derived from the callers, which load `$f12` before `$a0` and `$a1`: with the angle last 8 of 108 instructions of CAM_init_viewport and 4 of 83 of CAM_position_from_target differ.
- **The text "外す"** ("take off") in front of the first switch table of `eqfairy.c` (0x1E3280). No code reads it, so the source doesn't have it; it stands in `config/lost_texts.csv`. A local that nothing reads would leave such a text, but nothing shows in which function.

## Not checked

- Nothing here has been run. A source that compiles to the same bytes does what the game does, but what the banners say about it rests on reading.
- Plain Linux without Windows isn't tested.

## Tests of the tools

- **Two comparers:** `tools/compare.py` and `build/bin/match` gave the same verdict on each of 1,505 machine-made functions, of which 1,059 match.
- **Planted mistakes:** `tools/tests/planted.sh` changes one thing at a time in a copy of the project and looks for the right message: 69 cases, all as expected. They cover assembly, code that gives nothing, accepted conditions with a macro, halves of a number, registers, `volatile`, the order of functions and tables, addresses in two halves, texts, tables and variables.
- **Changed addresses:** `tools/tests/pairtest.py 100000` changed each of the 10,880 addresses in the matching functions of the original once, and `tools/compare.py` noticed all but 30. Each of these 30 leads from a constant to an equal one right behind it: the largest or the smallest `float`, or 0.
- **Random mistakes:** `build/bin/mutate -s src -n 1 -r 1` changes one number, name, operator, label or text in each function of the source, one at a time, and runs `match` on it. Of 1,682 changes 142 didn't compile, and 1,537 of the other 1,540 were noticed. The three others change nothing that counts: `case 0x0F` as `case 0xF`, `rdata[4] - 128` for `rdata[4] + 128` in a byte (PAD_button_read), and a register in the list of those that an `__asm__` changes (render_poly). Because of them it ends with exit code 1.
- **`tools/selftest.sh`:** the examples of the project that the tools come from. 248 planted findings of the rule checker and those of the comparer come out as expected (exit code 0).
- **The tables of instructions:** each of the 568 different instruction words of the game that `tools/ee.py` knows is assembled to the same word again. It doesn't know 22 others, all of them for 128-bit registers, and shows them as numbers.
