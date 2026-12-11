# Engine breakdown: Ultima VII: The Black Gate (MS-DOS, 1992)

This is how the *Ultima VII* engine works as a piece of software: how the program is built and
laid out, how it starts, how its main loop and timer run, how it uses memory beyond 640 KB, how
the world is stored and drawn, how it reads input, plays music and speech, loads and saves files,
runs usecode scripts and moves NPCs. A later part says what the *Serpent Isle* engine (1993)
changes, another part how the launcher, menu, intro and endgame programs hand control to each
other, a part how the ports in this repository descend from the decompilation, and a part how
the engine differs from Martian Dreams', the last game before it (section 19). The rules
of the game itself (combat formulas, spells, schedules as gameplay, crime, the clock as the player
sees it) are in [MECHANICS.md](MECHANICS.md) and are linked rather than repeated.

The decompilation is upstream's work: the C, C++ and assembly under `decompiled/` were recovered
by the repository's original authors, with AI help, and recompile byte for byte under Borland
C++ 2.0. This document only reads it. As the top [README](../README.md) says, original names were
kept where they were available, but **the majority of function and variable names are inferred**,
so a name like `RunGameStep` describes what the code does, not what Origin called it.

**Nothing in this document was checked in the running game.** Every statement is read from the
source in this repository. No program was built or run.

**Conventions**

- **Citations.** `BG:U7/main/file.c:Function` is Black Gate engine code (paths below
  `decompiled/Black Gate/`); `BG:mainmenu/...`, `BG:ultima7/...`, `BG:intro/...`,
  `BG:endgame/...` and `BG:u7strax/...` are the other Black Gate programs. `SI:si/...` and
  `SI:serpent/...` are Serpent Isle (paths below `decompiled/Serpent Isle/`). A citation with no
  function names the whole file. This is the same style as [MECHANICS.md](MECHANICS.md).
- **Marks.** **(inferred)** marks a conclusion drawn from how pieces of code fit together, or from
  names and comments, rather than read from one routine. **(outside knowledge)** marks anything
  not found in this repository; there is very little.
- **Numbers.** Hex is written `0x..`. A "tick" is one count of the game clock unless it says
  "timer tick" (the 60 Hz hardware timer).
- **Names in the code.** Several source comments (written during the decompilation, not by
  Origin) were used as hints, but every claim was checked against the code beside them.

---

## 1. Program structure and build

### 1.1 Toolchain and output

`BG:U7/BUILD.md` gives the toolchain and the target:

| item | value |
| --- | --- |
| compiler | Borland C++ 2.0 (`BCC`), medium memory model `-mm` |
| assembler | Turbo Assembler 2.51 |
| linker | TLINK 4.0, with overlays |
| make | Borland MAKE 3.5 |
| output | `U7.EXE`, 689,248 bytes, link date 06/02/1992 (SHA-256 given in the file) |
| build | `cd main` then `make` (or `make -DBC=<Borland folder>`) |

The source of truth for flags is `BG:U7/main/MAKEFILE`. It writes a `U7.CFG` holding
`-c -mm -y` and the include path, then compiles each module in a group named by its folder and
its flags (`MAIN_OGP`, `COMBAT_OGPY`, `COMMON_OGPZ`, `XMM_ASM` and so on). Most C++ modules use
`-O -G -P`; some add `-Y`, `-Z`, `-d`, `-b-` or `-vi-`. Two XMS modules
(`freexmm`, `xmmhand`) are compiled from inside their own folder so that their `__FILE__` strings
come out as bare names, and two assembly blitters (`drawline`, `fillrect`) are assembled with
`/mx /m2`. The final step is `tlink /m /s /c /d /L$(BC)\lib @U7.LNK`.

`BG:U7/main/U7.LNK` is the linker response file. It lists `c0m`, then the game's modules in link
order, then `overlay`, and ends with `u7.exe,objfile.map,overlay emu mathm cm`: the executable,
the map file and four Borland libraries (the overlay library, the floating-point emulator, the
maths library and the medium-model C library **(outside knowledge)** for what each library is).
Runs of modules are marked `/o +` (overlaid) or `/o- +` (resident); by count of the response
file, 191 modules are resident and 143 are overlaid.

### 1.2 Source layout

`BG:U7/README.md` explains the folders. Five top-level folders (`common/`, `inter/`, `sound/`,
`zevent/`, `usecode/`) are the ones Black Gate's own path strings name; for example
`BG:U7/inter/inter.c` carries the original path `..\inter\inter.c` from an assertion message.
`main/` is the build folder and holds most modules. `include/` holds shared type headers, and
`runtime/` holds identified library code. The README says plainly that the sub-folders
`main/combat/`, `main/schedule/`, `main/palette/`, `main/overlay/`, `main/xmm/`, `main/dos/`,
`main/mem/`, `main/video/` and `sound/drv/` are **inferred groupings**: the shipped paths name no
sub-folder. Each source file's header says which segment it came from, its file offset and size,
the flags that rebuild it, and how its folder was chosen ("BG path", "Serpent Isle's link
groups", "compiler flags and link order", "chosen by subsystem" or "unknown").

| folder | what is in it |
| --- | --- |
| `main/` | startup, main loop, camera, gumps, NPC records, items, saving, cheats |
| `main/combat/` | attack, damage, missiles, combat AI, target choice, crime and guards |
| `main/schedule/` | one file per NPC activity (`schebake.c`, `scheslep.c`, ...) |
| `main/xmm/`, `main/mem/` | XMS access, flat-mode stubs, blitters, far heap |
| `main/palette/`, `main/video/` | palettes, fades, red screen, BIOS video modes |
| `main/overlay/`, `main/dos/` | overlay debugging and profiling; DOS file calls in assembly |
| `common/` | map, chunks, regions, item buffer, render order, occlusion, caches, Flex files, RNG |
| `inter/` | the usecode interpreter and its engine calls |
| `zevent/` | keyboard, mouse, system timer |
| `sound/`, `sound/drv/` | music, sound effects, speech, the driver loader and AdLib code |
| `usecode/` | the 688 decompiled usecode routines (`*.use`), `usecode.uh`, a project file |
| `include/`, `runtime/` | shared headers; Borland library code (`overlay.asm`, one C routine) |

### 1.3 How "byte exact" is recorded

The README's table has 334 rows: 271 marked RELOC and 63 marked EXACT. Its own definitions:
RELOC means "every relocated operand was also checked by name"; EXACT "requires separate evidence
for bindings the gate cannot resolve". Almost every row is a whole segment. Segment numbers run
from 0 to 348 with gaps. Some gaps are empty placeholder segments that an assembly header names
(for example `BG:U7/common/depthbuf.asm` says the next module sits in "its own empty segment
85"), and segment 27 is one segment shared by about 25 small assembly modules. The README does
not say what fills the remaining gaps (segments 192 to 205 among them); see section 20.

The README also refers to tooling (`agents/tools/land.py`, `agents/tools/verify_corpus.py`, a
"layout registry" and a `staging/` folder) that is not in this repository.

---

## 2. From ULTIMA7.COM to U7.EXE: the launch chain

The game is not one program. A tiny launcher runs the others one at a time with DOS EXEC
(`int 21h` function 4Bh) and decides what to run next from the exit code each one returns
(`int 21h` function 4Dh). The launcher is `BG:ultima7/ULTIMA7.ASM` (label `Dispatch`); the same
source builds Serpent Isle's `SERPENT.COM` with `/dSERPENT` (`BG:ultima7/MAKEFILE`).

At start it shrinks its own memory block, saves the video mode, sets mode 13h and dispatches code
10 ("menu, check"). After each child exits, its exit code is the next dispatch code:

| code | launcher runs | arguments | where the code comes from |
| --- | --- | --- | --- |
| 1 | stop (no message) | | a fatal error in U7.EXE (`BG:U7/main/init.c:FatalError` exits 1); menu check failed |
| 2 | `mainmenu.exe` | `v` | the intro finishes (`BG:intro/intro.c:QuitToDos`) |
| 3 | `u7.exe` | the launcher's own command line plus ` p` | menu "journey onward" or new game; U7.EXE restart (`BG:U7/main/init.c:QuitToDos`) |
| 4 | `endgame.exe` | a password | the end of the game (`BG:U7/main/init.c:EndGame`); menu's endgame choice |
| 5 | `mainmenu.exe` | `n`, then print "Thank you for playing" | Alt-X in U7.EXE (`BG:U7/main/u7.c:main` exits 5); credits or "the end" screens |
| 6 | `intro.exe` | a password | menu check passed, or the intro chosen from the menu |
| 7 | `mainmenu.exe` | `c` (credits) | the endgame finishes (`BG:endgame/endgame.c`, `EXIT_CREDITS`) |
| 8 | `surprise.exe` | `u1` | nothing in the repository returns 8 |
| 9 | `mainmenu.exe` | `l` (the loss screen) | `BG:U7/main/init.c:ExitForEndgame` |
| 10 | `mainmenu.exe` | `m` (system check) | the launcher's first dispatch |

Any other code, including 0, prints the thanks message and stops. If a program cannot be loaded
the launcher prints "An error had occurred loading a program." The password given to the intro
and endgame is the same string in Black Gate and a different one in Serpent Isle; the endgame
refuses to run without it (`BG:endgame/endgame.c`).

The ` p` the launcher adds is what U7.EXE checks: without a `P` option on its command line,
`BG:U7/main/preload.c:ParseCommandLine` stops with "Run ULTIMA7 to play Ultima VII." The menu
writes the chosen name and sex to `gameargs.dat` before exiting 3
(`BG:mainmenu/mainmenu.c:WriteGameArgs`), and the game picks it up when it builds a new game.

**Flat mode is entered by the menu, not the game (inferred).** The menu enters "flat real mode"
before it exits to start the game (`BG:mainmenu/mainmenu.c:StartGame` calls `EnterFlatMode`;
the switch itself is in `BG:mainmenu/flatmode.asm`, which briefly enters protected mode to give
the segment registers 4 GB limits). U7.EXE's own `EnterFlatMode`, `LeaveFlatMode` and
`IsFlatModeBlocked` are stubs that return 0 (`BG:U7/main/xmm/xmsnull.asm`), and
`BG:U7/main/u7.c:main` sets `FlatModeFlags = 0`, so the blitters that would call
`EnterFlatMode` (`BG:U7/main/xmm/drawfram.asm`, `linear.asm`) skip it. When the game exits 5,
the launcher runs the menu with `n`, which only leaves flat mode and exits 0
(`BG:mainmenu/mainmenu.c`, `CleanUpOnly`). So the game relies on the menu to set the mode up and
tear it down. Section 17 describes the other programs.

---

## 3. Startup inside U7.EXE

`BG:U7/main/u7.c:main` is short:

1. `FlatModeFlags = 0`; `SetDataDirectories()` builds `STATIC` and `GAMEDAT` paths under the
   current folder (`BG:U7/main/u7manage.c:SetDataDirectories`).
2. `ConfigureSound("u7.cfg", ".\\gamedat\\options.cfg")` reads the sound card setup and the
   player's MUSIC, SPEECH and SFX on/off settings (`BG:U7/main/preload.c:ConfigureSound`).
3. `ParseCommandLine` (`BG:U7/main/preload.c`).
4. `InitEnvironment` (`BG:U7/main/init.c`).
5. `InitGameSystems` (`BG:U7/main/preload.c`).
6. `MainGameLoop` (`BG:U7/main/main.c`), then `ShutDown` and `exit(5)`.

### 3.1 Command line

`BG:U7/main/preload.c:ParseCommandLine` treats any argument equal to the cheat password as
"cheats on"; every other argument is a run of option letters:

| option | effect |
| --- | --- |
| `?` | print the title and version and stop |
| `V` | speech on |
| `C<n>` | shape cache size in KB (`ShapePoolSize`) |
| `B` | print the overlay buffer size and stop |
| `A[port]`, `R[n]` | AdLib or Roland music, with an optional port or argument |
| `P` | "launched by ULTIMA7"; required |
| `S` | with cheats only: start with cheats, the "hack mover", a powerful Avatar and debug output |

### 3.2 InitEnvironment

`BG:U7/main/init.c:InitEnvironment` sets up the machine:

- `OpenExtendedMemory` claims one large XMS block, the "Voodoo" block; if it fails the game stops
  with "No Voodoo!" (section 5).
- starts the far heap, installs a fatal-error hook, sets the display mode.
- allocates a 300-byte `WorkString` and then fills 4000 bytes from it with 0xFF. The decompiler's
  comment says this "runs well past the 300 bytes"; Serpent Isle fills 300 (section 16).
- allocates the off-screen draw buffer in XMS, loads the palettes
  (`BG:U7/main/palette/creeper.c:Creeper_loadPalettes`), draws 100 random numbers to stir the
  generator (section 14), indexes the usecode file, installs the system timer and input, starts
  sound (an error 0xE201 is reported if it fails), and sets up the text cache.

Two Borland globals are also set in this file: `_ovrbuffer` = 6400 paragraphs (100 KB of
conventional memory for overlays) and `_stklen` = 6000 bytes.

### 3.3 InitGameSystems

`BG:U7/main/preload.c:InitGameSystems` builds the game in this order, logging free memory after
each step with `LogMemoryUsage` (section 15):

NPC sets; the speech player (`Speech(3072, 10667, 0x220, 7, 3)`: buffer size, sample rate, port,
IRQ and a format value; `BG:U7/sound/voice.c:Speech::Speech`); the four IFIX caches; world physics (`BG:U7/main/initwp.c:InitWorldPhysics`); the IREG
and map path formats; the sprite manager; the shape manager (`OpenShapeManager`); hiding of editor
marker shapes unless debugging; the red title screen; the action queue; the collision buffer; the
game flags; the map and world mask; `shpdims.dat`; the occlusion table; the chunk file
`U7CHUNKS` and its cache; the item data tables; then either a fresh game from the menu's
arguments or `SaveGameFiles.restoreGame(-1)`; schedules; and the camera (`InitCamera(1598)`).

---

## 4. Main loop and timing

### 4.1 The loop

`BG:U7/main/main.c:MainGameLoop` centres the camera on the Avatar, draws once, then calls
`RunGameStep` until something asks it to stop. When it stops it checks three requests: a restart
(write the game arguments, delete the `GAMEDAT` folder and exit 3, so the launcher runs U7.EXE
again), the endgame (`EndGame`, exit 4) and the loss sequence (`ExitForEndgame`, exit 9). Alt-X
just ends the loop and `main` exits 5.

`BG:U7/main/main.c:RunGameStep` is one pass of the game:

1. flush the keyboard, move the pointer's height to the Avatar's, keep speech playing;
2. continue any autoroute (click-to-walk) and the party's following;
3. update NPC status if this is the top of a game hour or no steps are pending;
4. run the action queue (scripted actions with delays);
5. `UpdateNPCs`: every 15 game minutes refresh schedules, and, unless the Avatar is mid-step,
   run combat and NPC actions (`BG:U7/main/combat/attack.c:UpdateNPCs`, `UpdateCombatNPCs`);
6. if no steps are pending and time is not being fast-forwarded, draw the world (and measure the
   frame rate if a cheat key turned that on);
7. advance the game clock by one tick;
8. read and act on one key or mouse event (`BG:U7/main/mainctrl.c:PollAndProcessKey`), or, if a
   rest or wait set a fast-forward rate, call `AdvanceTime`.

`BG:U7/main/main.c:AdvanceTime` jumps the clock by the fast-forward rate, refreshes schedules,
then runs 30 rounds of NPC update, clock tick, action queue and speech, and waits for speech to
finish.

### 4.2 Two clocks

There are two separate clocks:

- **The hardware timer.** `BG:U7/zevent/systimer.c` reprograms the PIT to run at 60 Hz
  (`TICKS_PER_SECOND` 60; `SetTimerRate` divides 1,193,182 by the rate) and counts `TickCount`.
  Timers and stopwatches for delays, fades and the frame-rate meter are built on it.
- **The game clock.** `GameTime` (`BG:U7/main/gtimer.c`) advances once per `RunGameStep`, not
  per timer tick. Its rules (25 ticks to the game minute, the rate, what freezes it) are in
  [MECHANICS.md section 1.3](MECHANICS.md).

So in Black Gate the world runs as fast as the machine can draw and process steps; there is no
frame limiter in the loop. `BG:U7/main/speed.c:MeasureFrameRate` works out a rate but never shows
it. Serpent Isle adds a limiter (section 16).

### 4.3 Nested loops

While a container or inventory gump is open, control sits in
`BG:U7/main/gumpmgr.c:ItemDialogInputLoop`, which cycles the palette, keeps speech and ambient
sounds going and handles mouse and keys, but does not call `RunGameStep`. So the world does not
advance while that gump is open **(inferred** from the loop body; other modal loops were not all
read).

---

## 5. Memory

A 16-bit medium-model program has at most 640 KB of conventional memory, and the game's code
alone is about 690 KB. The engine copes in three ways.

### 5.1 Overlays

The 143 overlaid modules (section 1.1) are loaded on demand into a 100 KB buffer by the overlay
manager. Black Gate links Origin's own copy of Borland's manager, `BG:U7/runtime/overlay.asm`,
ahead of OVERLAY.LIB; the MAKEFILE comment says it replaces OVRMAN, and the file's header says it
differs from Borland C++ 2.0 to 3.1 in opening the executable with a plain read mode (`3D00h`)
rather than deny-write (`3D20h`). Which modules are overlaid follows the code's use: combat, every
schedule file, saving and loading, most gumps, usecode loading and most of the interpreter's
support code, start-up code (`init.c`, `preload.c`). The always-needed core (main loop, camera,
blitters, item buffer, timer, input, sound driver) is resident.

There is overlay debugging code too: `BG:U7/main/overlay/ovrdump.c` logs overlay activity to
`overlay.dat`, and `BG:U7/main/overlay/ovrprof.asm` profiles overlay loads by hooking the
interrupt that Borland's manager uses and timing them with the real-time clock (`_HookOverlayLoads`, `_StartOverlayClock`). No caller of
either file's routines was found in the recovered source.

### 5.2 XMS and the "Voodoo" block

`BG:U7/main/xmm/xmminit.c:OpenExtendedMemory` refuses to run if an EMS driver is present (it
looks for the `EMMXXXX0` device in `BG:U7/main/xmm/emscheck.asm`) or if flat mode is blocked.
Otherwise it checks for an XMS driver (`int 2Fh`, AX=4300h, in `BG:U7/main/xmm/xmmcheck.c`),
asks it for the largest free block, allocates and
locks it and turns on the A20 line (`BG:U7/main/mem/a20gate.asm`); without an XMS driver it falls
back to claiming extended memory through `int 15h`. It stores the XMS handle in `xmmhand.dat` so
that a later run can free a block a crashed run left behind (`BG:U7/main/xmm/xmmhand.c`).

Inside that block, `BG:U7/main/xmm/vooalloc.c:AllocateVoodooMemory` is a bump allocator: it hands
out 4-byte aligned pieces and never frees them. Because flat real mode gives 32-bit offsets in
real mode, the assembly routines read and write this memory directly with linear addresses
(`BG:U7/main/xmm/linear.asm` and the blitters).

### 5.3 Managers built on top

| manager | file | what it holds |
| --- | --- | --- |
| far heap | `BG:U7/main/mem/memmgr.c`, `memapi.c` | conventional memory above the program |
| record cache | `BG:U7/common/rescache.c` (`Cache_initialize` and the other `Cache_` functions) | a least-recently-used cache of variable-size records in XMS |
| shape manager | `BG:U7/main/u7manage.c` (`OpenShapeManager`) | shapes, sprites, fonts, faces, gumps and temporary blocks, through the record cache |
| chunk cache | `BG:U7/common/chunk.c` (`ChunkCache::getChunk`) | 128 map chunks of 512 bytes in XMS |
| data cache | `BG:U7/common/dcache.c` | game text strings in conventional memory |
| resource manager | `BG:U7/common/manager.c` | slot bookkeeping shared by the caches |

The shape manager's cache is 583,680 bytes by default (`ShapePoolSize`, changed by the `C`
option) with room for 250 records. It numbers its handles in ranges
(`BG:U7/main/u7manage.h`):

| handles | content | file |
| --- | --- | --- |
| 0 to 1023 | world shapes (types below 150 are ground tiles) | `SHAPES.VGA` |
| 1024 to 1048 | sprites (effects) | `SPRITES.VGA` |
| 1049 to 1058 | fonts | `FONTS.VGA` |
| 1059 to 1358 | faces for conversations | `FACES.VGA` |
| 1359 to 1433 | gumps | `GUMPS.VGA` |
| 1434 to 1441 | whole-file blocks | |
| 1442 to 1481 | temporary blocks (written to `TEMP%04x` files when evicted) | |

The same cache also holds loaded usecode functions (section 11), files being packed into a saved
game, and speech buffers; `BG:U7/sound/cspeech.c` shrinks the cache to make room for speech.
When conventional memory runs short, `BG:U7/inter/usehook.c:RunUsable` refuses to start a usecode
event if fewer than 3000 bytes of near memory are free.

---

## 6. World representation

### 6.1 Map, regions and chunks

`BG:U7/common/maps.c` describes the world as a grid of regions, 12 by 12 for Britannia
(`BG:U7/main/initwp.c:InitWorldPhysics` calls `AddMap(12)`). A region number is
`(x >> 8) + (y >> 8) * width`, so a region is 256 tiles on a side. Each region is 16 by 16
chunks and each chunk 16 by 16 tiles. `BG:U7/common/loadreg.c:LoadRegionMap` reads 512 bytes per region from `STATIC\U7MAP`:
256 chunk numbers of two bytes each **(inferred** from the size). A chunk (`BG:U7/common/chunk.c`)
is 512 bytes in `STATIC\U7CHUNKS`: 256 two-byte shape-and-frame cells, row by row, as
`BG:U7/main/vitem.c:LoadChunkItems` walks them.

Four regions are loaded at a time (`LoadedRegions[4]`, `ChunkItemLists[4][16][16]` in
`BG:U7/common/item.h`), around the camera.

### 6.2 Items

Every object in the world, NPCs included, is an 8-byte record in one item buffer
(`BG:U7/include/itemrec.h`): a next pointer, a position (tile x and y in the chunk, or the parent
container), a type-and-frame word (type in the low 10 bits, frame in the next 5) and a word that
is either the height and quality or an offset to extra data. An "objref" is just the record's
offset in the buffer's segment. `BG:U7/main/initwp.c:InitWorldPhysics` sizes the buffer with
`AllocItemBuffer(6668, 256, 100)`, and `BG:U7/common/itembuf.c` reserves the first 7 records.
Per-type data comes from `STATIC\TFA.DAT` (3 bytes per type for 1024 types, plus animation
nibbles; `BG:U7/common/type.c:LoadTfa`), `WGTVOL.DAT` and `WIHH.DAT`.

Objects come from three places:

- **Fixed objects.** `STATIC\U7IFIXnn`, one file per region, 4-byte entries, read into four IFIX
  caches when a region loads (`BG:U7/main/vitem.c:LoadChunkItems`). Chunk cells whose shape is
  type 150 or more and has no type class are made into items there too.
- **Movable objects (IREG).** `GAMEDAT\U7IREGnn`, one per region, read by
  `BG:U7/common/loadreg.c:LoadRegion` and written back by `SaveRegion` (through a temporary
  `.$$$` file) when the region leaves memory. Records are 6, 12 or 18 bytes with a length byte,
  and containers nest (`BG:U7/common/itemovr1.c:WriteItemRecord`, `WriteItemTree`,
  `ReadItemTree`: 0 ends a list, 1 closes a container).
- **NPCs.** Loaded and saved as a block (`BG:U7/common/itemovr2.c:LoadNpcs`, `SaveNpcs`).

`BG:U7/main/verify.c:VerifyItemBuffer` walks the buffer to check its links (Black Gate only).

### 6.3 Eggs

An egg is an invisible item that fires when the Avatar comes near or when its chunk loads. When
`BG:U7/main/vitem.c:LoadChunkItems` loads an egg, `BG:U7/common/egg.c:Egg_rollChance` rolls its
percentage and `BG:U7/main/trigger.c:Egg_activate` runs it. The egg kinds in
`BG:U7/main/trigger.c` are monsters (`Egg_hatch`), music, sound effect, speech, usecode, missile,
teleport, weather and button, plus "wait near" and "wait away". Moving items also trip eggs
through `BG:U7/common/sortitem.c` (`ActivateEgg`). The same loader resets hostile NPCs found in
combat mode.

### 6.4 The window around the camera

`BG:U7/main/vitem.c:LoadWindowChunks` keeps an 80 by 80 cell window around the
camera for drawing and a 96 by 96 window for collision; the window moves in 16-cell steps
(`BG:U7/common/mapview.c:WorldView::updateCells`; `CELL_WINDOW` 80 in `mapview.h`).

---

## 7. Rendering

### 7.1 The frame

The screen is VGA mode 13h, 320 by 200 with 256 colours, seen as 40 by 25 cells of 8 pixels
**(inferred** from the camera code). `BG:U7/main/video/vidmode.c` keeps a table of BIOS modes
(0x13, 0x0D, 0x04, 0x09, 0x07); `GameDisplayMode` defaults to entry 0, mode 13h **(inferred)**.

A frame is `BG:U7/main/camera.c:DrawWorld` -> `Camera_drawAt` -> `Camera::render`:

1. `Camera::beginFrame` paints the world into the off-screen buffer
   (`BG:U7/common/mapview.c:WorldView::paint`), masks out ceilings in dungeons
   (`DrawCeilingMask`) and applies any palette remap overlay;
2. `FinishFrame` draws weather, sprites (effects), the earthquake shake and the gumps, and hides
   the red title screen after the first frame;
3. `CopyFrameBuffer` waits for vertical retrace, copies the buffer to the screen and sets the
   cycling part of the palette (31 colours from 224).

The off-screen buffer lives in XMS (`AllocateDrawBuffer(&Viewport, 0, DRAW_IN_XMS)` in
`BG:U7/main/init.c:InitEnvironment`).

### 7.2 Painting the world

`WorldView::paint` draws the ground from chunk cells, then the items in back-to-front order.
`BG:U7/common/sortitem.c` keeps a render order for up to 1024 items, `BG:U7/common/depthbuf.asm`
a depth buffer, and `BG:U7/common/cullmask.c` an occlusion mask so that roofs and upper floors are
hidden when the Avatar is under them (`LoadShpDims` reads `shpdims.dat`; `BG:U7/common/occlude.c`
reads `OCCLUDE.DAT`). The view's light level is summed from the drawn light sources while painting
(`mapview.c`; the rules are in [MECHANICS.md section 1.7](MECHANICS.md)).

Shapes are drawn by `BG:U7/main/bltshape.c` (the shape manager's draw calls) and a family of
assembly blitters in `main/xmm/`: plain (`drawfram.asm`), mirrored (`drawmirr.asm`), colour
translated (`drawxlat.asm`), blended for translucency (`drawblnd.asm`), the mirrored variants of
both, run-length encoding (`encframe.asm`), and save and restore of screen rectangles
(`savefram.asm`, `restfram.asm`).

### 7.3 Palettes

`BG:U7/main/palette/crgbpal.c:LoadPalette` reads palettes from `STATIC\PALETTES.FLX`.
`BG:U7/main/palette/creeper.c:Creeper_loadPalettes` loads the time-of-day palettes (day, dusk
and others) and the special ones (candle, one light, many lights, red, dark, lightning, light
spell, overcast, fog). The world is lit by swapping whole palettes
(`BG:U7/main/palette/worldpal.c:ScreenPalette::update`).
`BG:U7/main/palette/palfade.c:CyclePalette` rotates the animated colours when more than 15 timer ticks (a quarter second) have
passed, and not while the clock is held. `BG:U7/main/palette/redscrn.c` shows the red title
picture (shape 19 of `static\endshape.flx`) while the game loads.

### 7.4 Gumps

Gumps are the game's windows. `BG:U7/main/gumpmgr.c` keeps the list of open gumps, brings one to
the front, routes clicks between gumps and the world (`HandleWorldClick`, `ProcessDialogInput`),
handles dragging, and saves the open set in `GUMPMGR.DAT`. The kinds have their own files:
containers (`contgump.c`), conversation with faces (`convgump.c`, `convmgr.c`), save and load
(`lsgump.c`), the spellbook (`spellbk.c`), sliders, signs, item dragging, the inventory and
status screens and the controls.

---

## 8. Input

`BG:U7/zevent/u7event.c` is the input layer. `PollKeyAndTranslateWithMouse` merges keyboard and
mouse into one stream; mouse events become codes 0x201 to 0x206 (left and right press or hold,
double-clicks). `BG:U7/zevent/msclick.c` classifies clicks and supports a left-handed mouse;
`BG:U7/zevent/mouseint.asm` is the mouse driver callback; keys come from the BIOS
(`BG:U7/main/keybios.asm`).

The program installs several interrupt hooks: Ctrl-Break, Ctrl-C and a BIOS hook are trapped,
and a divide-by-zero trap shows "Divide by Zero!" (`BG:U7/main/colbuf.c`, the `InterruptHook`
classes), while `BG:U7/zevent/syskey.asm` intercepts Ctrl-C through `int 15h`.

`BG:U7/main/mainctrl.c:ProcessKey` maps keys to commands. The ordinary ones are Alt-X (quit), C
(combat), S (save), A (audio), I (inventory), Z (status), V (version), H (mouse hand), the keypad
to step and the digits for three steps. F1 to F9, Alt-1 to Alt-4 and the letters F, O and W are
cheat keys (section 15). Alt-5 (`SaveShapeFrameTable`) is not behind the cheat check.

---

## 9. Sound and speech

### 9.1 Music and effects

`BG:U7/main/initwp.c:InitSound` loads the music tables (`adlibmus.dat` or `mt32mus.dat`), starts
the sound driver from `U7STRAX.DRV` with the timbres in `U7VOICE.FLX`, hooks the timer interrupt
(`int 8`) for the music player, and for a Roland uploads patches and sets up 32 voices.
`BG:U7/sound/gsound.c` reads the card from `u7.cfg` (`SoundConfig`: Sound Blaster, AdLib, Roland
or none).

`BG:U7/sound/drv/midiplay.c` is the music player: an XMIDI-style reader (`ReadVarLength`,
`MatchChunkId`) that plays due events from the timer interrupt, with up to 32 tracks, and borrows
channels from the song to play effects (`StartMidiSfx`, `ReturnChannelToSong`).
`BG:U7/sound/drv/adlib.asm` drives the AdLib, 16 logical voices on the 9 OPL2 channels.
`BG:U7/sound/sounds.c` and `multisnd.c` manage looping ambient sounds and up to 20 simultaneous
effects. `U7STRAX.DRV` itself is described in section 17.

### 9.2 Speech

Speech is digitised sound for the Sound Blaster only. `BG:U7/sound/voice.c` (`Speech`) plays it,
`BG:U7/sound/drv/specard.c` talks to the DSP, `BG:U7/sound/specache.c` handles Creative VOC data,
`BG:U7/sound/cflxcach.c` caches the Flex file of speech (`u7speech.spc`), and
`BG:U7/sound/drv/vocirq.asm` is the DMA interrupt handler. The main loop keeps speech going by
calling `continuePlaying` every step (section 4).

---

## 10. Files, data formats and saved games

### 10.1 Flex archives and paths

Most data files are Flex archives: an indexed file of records. `BG:U7/common/flex.c` reads a
record (into XMS with `readEntryToVoodoo`), `flxcach.c` caches records, and `flxwrite.c` writes
them. DOS file calls are in assembly (`main/dos/`). Paths are built from `STATIC` and `GAMEDAT`
under the current folder (`BG:U7/main/u7manage.c:SetDataDirectories`), but a few are written in
as relative strings (`static\schedule.dat` in `BG:U7/common/sche.c`, `static\endshape.flx` in
`redscrn.c`).

### 10.2 What is read from STATIC

| file | read by | content |
| --- | --- | --- |
| `SHAPES.VGA`, `SPRITES.VGA`, `FONTS.VGA`, `FACES.VGA`, `GUMPS.VGA` | `BG:U7/main/u7manage.c` | graphics (section 5.3) |
| `PALETTES.FLX` | `BG:U7/main/palette/crgbpal.c` | palettes |
| `U7MAP`, `U7CHUNKS`, `U7IFIXnn` | `BG:U7/common/loadreg.c`, `chunk.c`, `BG:U7/main/vitem.c` | the map |
| `TFA.DAT`, `WGTVOL.DAT`, `WIHH.DAT` | `BG:U7/main/initwp.c`, `BG:U7/common/type.c` | per-type data |
| `shpdims.dat`, `OCCLUDE.DAT` | `BG:U7/common/cullmask.c`, `occlude.c` | shape sizes, occlusion |
| `WEAPONS`, `ARMOR`, `MONSTERS`, `AMMO`, `READY`, `EQUIP` (`.DAT`) | `BG:U7/main/voolook.c:LoadItemDataFiles` | item and monster tables |
| `TEXT.FLX`, `DESCRIPT.FLX` | `BG:U7/main/text.c`, `look.c` | names and messages |
| `USECODE`, `LINKDEP1`, `LINKDEP2` | `BG:U7/inter/routine.c` | usecode (section 11) |
| `INITGAME.DAT` | `BG:U7/main/savegame.c` | the starting world, unpacked for a new game |
| `SCHEDULE.DAT` | `BG:U7/common/sche.c` | NPC schedules |
| `U7VOICE.FLX`, `U7STRAX.DRV`, music tables, `u7speech.spc` | sound code (section 9) | sound |
| `WORLDMAP.VGA` | `BG:U7/main/tools.c` | the map shown by a cheat key |

The game also writes into `STATIC`: `BG:U7/main/init.c:EndGame` stores the date in
`ENDSTATS.DAT`, and the endgame program writes `endgame.flg` (section 17). How the item tables
are laid out is described from the reading code in [MECHANICS.md](MECHANICS.md).

### 10.3 Saved games

The live game is a folder, `GAMEDAT`, of many small files. Each subsystem that has state to keep
registers a `DataNode` (`BG:U7/common/datanode.c`) with a file name and save and load methods;
`BG:U7/main/savegame.c:GameFiles::saveAll` and `loadAll` walk that list. Some of the files:
`FLAGINIT.` (usecode flags), `ACTION.DAT` (the action queue), `GAMETIM_.DAT` (the clock),
`GUMPMGR.DAT`, `ITEMNODE.DAT`, `U7IBUF.DAT`, `U7_OSTIA.DAT`, `FRAMES.FLG`, `MAPCOORD.DAT`,
`U7NBUF.DAT` (NPCs), `av_flags.dat` (combat), `WEATHER.DAT`, `MISSTRAC.DAT` (missiles) and
`RANDSEED.DAT`, besides the `U7IREGnn` region files.

A save slot is one archive, `GAMEnn.U7`, of everything in `GAMEDAT`
(`BG:U7/main/dirpack.c:SaveGameFile::save` and `extract`), stamped with version 300; a file of
another version is refused (`GameFiles::restoreGame`). `getFreeSaveSpace` checks the disk before
saving. A new game unpacks `STATIC\INITGAME.DAT` into `GAMEDAT` instead.

---

## 11. The usecode virtual machine

Usecode is the game's script language: conversations, item use, spells and the plot. Its sources
are decompiled too (`BG:U7/usecode/`, 688 routines, with a project file that records the shipped
file's checksum). This section is about the engine side, in `inter/`.

### 11.1 Loading

`USECODE` holds the compiled functions. `BG:U7/inter/routine.c:LoadLinkdep` reads `LINKDEP1`
(for each function, the first entry and an offset) and `LINKDEP2` (lists of offsets) into XMS;
together they list which functions each function calls **(inferred** from how `load` uses them).
`UsecodeRoutine::load` then loads a function and all its callees into one shape-manager block, so
a whole call tree is in memory before it runs.

### 11.2 The interpreter

`BG:U7/inter/inter.c:UC_Interpret` is a stack machine with a value stack (`ucstack.c`), a call
stack of saved positions, and list values (`uclist.c`, `ucvalue.c`). `BG:U7/inter/inter.h`
defines 52 opcodes between 0x02 and 0x4B: arithmetic and comparison, jumps, `CALL` and `RETURN`
variants, list building and `FOREACH`, pushing and popping locals, globals and flags, a
conversation `CONVERSE` and `CASE` on the player's answer, `SAY` text, and two opcodes that call
the engine (`CFUNCTION` returns a value, `CROUTINE` does not). Division by zero in a list
operation gives 0x7FFF (`BG:U7/inter/uclist.c`).

A function runs for an event; `inter.h` names seven: bark (0), action (double-click, 1), posted
(2), egg trigger (3), combat (4), equip (5) and unequip (6).

### 11.3 Engine calls

`BG:U7/inter/ucintrin.c` holds `EngineCalls[]`, 151 function pointers from 0x00 (`UC_Random`) to
0x96 (`UC_AOrAn`). They are spread over `uccomm1.c` to `uccomm14.c`. `UC_CallIntrinsic` checks
`num > ENGINE_CALL_COUNT`, which lets `num` equal 151 through, one past the table; the
decompiler's comment points this out (section 20).

### 11.4 How events reach usecode

`BG:U7/inter/usehook.c:RunUsable` is the gate. An NPC runs function 0x400 plus its number;
other items run the function for their type. Books with quality 100 or more run 0x638. In "Oink
mode" (the copy-protection penalty, section 15) every item except NPC 26 runs 0x63D. Only one
usable runs at a time, and none starts with under 3000 bytes of near memory. Text lookups also
answer "Oink" in that mode (`BG:U7/main/text.c:GetGameText`).

---

## 12. NPC AI, schedules and paths

### 12.1 Activities

Each NPC has a work type (activity), listed in `BG:U7/include/activity.h`.
`BG:U7/main/actitem.c` holds `WorkTypeHandlers[53]`, one handler per activity; most live in
`main/schedule/` (bake, sleep, eat, farm, patrol, shop, tend, wander and so on, one file each).
Combat (0) and "follow the Avatar" (31) have null handlers because they are run elsewhere.
`BG:U7/main/u7npc.c:Npc_runSchedule` calls the handler; `pushSchedule` and `popSchedule` keep a
small stack (under 5 deep) so an NPC can be pulled away and return.

### 12.2 Schedules

`BG:U7/common/sche.c` reads `SCHEDULE.DAT`; `Schedule_getWorkType` picks the activity for one of
8 periods of the day. `BG:U7/main/appts.c:UpdateNpcSchedules` applies them, called every 15 game
minutes (section 4.1). What NPCs do in each activity is in
[MECHANICS.md section 9](MECHANICS.md).

### 12.3 Who acts, and when

`BG:U7/main/combat/attack.c:UpdateCombatNPCs` gives each NPC move points
(`BG:U7/main/combat/combstat.c:Combat::addMovePoints`, from dexterity, capped at 56) and loops,
letting each NPC with enough points act, until no one acted in a pass. NPCs not in combat run
their schedule handler in the same loop. The rules are in [MECHANICS.md section 4](MECHANICS.md).

### 12.4 Paths

`BG:U7/main/npcpath.c` plans routes (`Route::plan`, wall following, straightening; `StartPath`,
`CanFindPath`). `BG:U7/main/movepath.c` walks them (`Walker`), steps the Avatar
(`StepAvatar`), opens doors on the way and runs click-to-walk (`StartAutoroute`,
`ContinueAutoroute`). `BG:U7/main/partymov.c` keeps the party behind the Avatar.

---

## 13. Combat as code

The combat rules (hit rolls, damage, ranges, AI choices) are in
[MECHANICS.md section 4](MECHANICS.md). As code, `main/combat/` splits into:

| file | job |
| --- | --- |
| `attack.c` | the per-step NPC update (`UpdateCombatNPCs`, `UpdateNPCs`) |
| `combatai.c` | choosing a weapon and range, approaching, calling for help |
| `combpick.c` | target choice (nearest, weakest, strongest, random, protecting a leader) |
| `cbattack.c` | resolving one attack or strike, and posting the attack's usecode |
| `damage.c` | the to-hit roll (`RollToWin`), ammunition, `DealDamage`, `ReduceHealth` |
| `missile.c`, `misstrac.c` | missile flight and line of fire; saved in `MISSTRAC.DAT` |
| `combmode.c`, `combstat.c` | attack modes; move points and marks |
| `crime.c` | guards, reporting crimes, combat groups; saved in `av_flags.dat` |
| `weapons.c`, `armor.c`, `ammo.c`, `monsters.c`, `ready.c`, `equipdat.c` | the STATIC tables |

---

## 14. Random numbers

`BG:U7/common/random.asm` is a linear congruential generator: the 32-bit seed starts at
0x0BAD0BAD, each draw is `seed = seed * 65539 + 1` and returns the high word, and `SetRandomSeed`
forces the seed odd. The seed is saved in `RANDSEED.DAT` (`BG:U7/common/randseed.c`).
`RollRandom` in the same file uses Borland's library `random()` instead. Start-up draws 100
numbers (section 3.2). Details are in [MECHANICS.md section 12](MECHANICS.md).

---

## 15. Copy protection, debugging and cheats

**Copy protection** is in usecode, not in the engine: the Fellowship quiz and "Oink mode"
([MECHANICS.md section 9.5](MECHANICS.md)). The engine's part is the Oink flag (bit 25 of the
item flags, `BG:U7/inter/uccomm10.c`) that `RunUsable` and `GetGameText` check (section 11.4).
The menu also checks its own file size against a constant before running
(`BG:mainmenu/mainmenu.c:CheckForVirus`).

**Cheats** are switched on by passing the cheat password as a command-line argument
(`BG:U7/main/preload.c:ParseCommandLine`; the launcher passes its own command line through, so it
can be typed after `ULTIMA7` **(inferred)**). This document does not repeat the password. With cheats on, `BG:U7/main/mainctrl.c:ProcessKey` accepts:

| key | action |
| --- | --- |
| F1 | list the cheat keys |
| F2 | the debug menu (`BG:U7/main/cheat.c:ShowDebugMenu`; editors, time rate 1 to 25) |
| F3 | teleport by map (`BG:U7/main/tools.c:TeleportByMap`) |
| F4 | single-step mode |
| F5 | cast any spell |
| F7 | toggle debug output |
| F8 | show readable texts |
| F9 | show the type, frame and quality of a picked item (or path data) |
| Alt-1 to Alt-4 | play a sound; show the frame rate; play a sprite; empty a container |
| F, O, W, ... | toggles, among them occlusion (`O`) |

**Debug output.** `BG:U7/main/debug.c:DebugPrintf` prints only when `DebugOutputEnabled`;
`BG:U7/main/sysusage.c:LogMemoryUsage` reports near, far and Voodoo memory through it after each
start-up step. `BG:U7/main/verify.c` checks the item buffer. Fatal errors go through
`BG:U7/main/init.c:FatalError` (its message reads "Sorry, an error has occured", with the typo),
`AssertFail` and `HaltWithMessage`, which restore the machine and exit 1.

---

## 16. What the Serpent Isle engine changes

Serpent Isle's engine (`SI:si/`) is the same program grown on: same folders (but no `runtime/`),
same managers, same world format (`AddMap(12)`, `AllocItemBuffer(6668, 256, 100)`), same
interpreter. The game rules it changes are in [MECHANICS.md section 16](MECHANICS.md).

### 16.1 Build

`SI:si/main/BUILD.md`: `SI.EXE`, 754,240 bytes, link date 07/14/1993, the map file
`mapfile.map`, and the stock Borland OVERLAY.LIB (no Origin overlay manager). `SI:si/README.md`
lists 346 rows (329 RELOC, 17 EXACT). BUILD.md says the MAKEFILE and `SI.LNK` were generated by a
script under `.agents/tools/` and mentions other scripts; none of them is in the repository.

### 16.2 Timing: a frame limiter

`SI:si/main/main.c` calls `WaitForFrame` before drawing. `SI:si/main/speed.c:WaitForFrame`
busy-waits until 6 timer ticks (a tenth of a second) have passed since the last frame, so the
world runs at most 10 steps a second when the limiter is on. Alt-8 toggles it
(`SI:si/main/mainctrl.c`, `ToggleFrameTiming`), and start-up resets it (`ResetFrameTiming` in
`SI:si/main/init.c`). The portable Black Gate port copies this speed (section 18).

### 16.3 Memory

`SI:si/main/xmm/xmminit.c:OpenExtendedMemory` caps the Voodoo block at 1024 KB and keeps the
rest as `OverlayMemoryKb`; `SI:si/main/init.c:InitEnvironment` then gives that memory to the
overlay manager with `_OvrInitExt`, so overlays are cached in XMS.

### 16.4 Fixes and small changes at start-up

`SI:si/main/init.c` fills only the 300 bytes it allocated for `WorkString`, spells "occurred"
correctly, and starts a debug console (`SI:si/main/console.c:InitDebugConsole`).
`SI:si/main/preload.c` has a different cheat password and says "Run SERPENT to play Serpent
Isle."; the configuration file is `serpent.cfg` (`SI:si/main/u7.c`). The main loop no longer
keeps speech going in `RunGameStep` and `AdvanceTime`, and adds a music change check.

### 16.5 New and removed modules

Files only in Black Gate include the Origin overlay manager, the AdLib and MIDI player code
(`adlib.asm`, `midiplay.c`, `multisnd.c`), the speech card and VOC code (`specard.c`,
`specache.c`, `vocirq.asm`), `verify.c` and `deallocateNearMemory.c`. Serpent Isle uses the Miles
AIL sound library instead (`SI:si/main/sound/ail.asm`, version 2.14 by its header), with drivers
listed in `static\snddrvrs.dat` (`SI:si/main/initwp.c`, `SI:si/sound/voice.c`).

Files only in Serpent Isle include:

| file | what it adds |
| --- | --- |
| `SI:si/main/philbert.c` | `PHILBERT.DAT` in the save: the keyring, infravision, a saved Avatar position |
| `SI:si/main/keyring.c` | the keyring |
| `SI:si/main/warmth.c` | warmth of worn clothing |
| `SI:si/main/polymorp.c` | polymorph |
| `SI:si/main/chngsche.c`, `SI:si/common/schedit.c` | schedules changed in play, saved |
| `SI:si/main/combgump.c`, `jawgump.c`, `scrlgump.c` | combat stats, jawbone and spell scroll gumps |
| `SI:si/main/inv_ov2.c` | paper-doll inventory; the shapes come from `PAPERDOL.VGA`, handles from 1523 (`SI:si/main/u7manage.c`) |
| `SI:si/main/console.c`, `cheat_ov.c`, `lookat.c` | debug console, more cheat code, look-at |

### 16.6 Engine calls

`SI:si/inter/inter.h` sets `ENGINE_CALL_COUNT` to 197, but `SI:si/inter/ucintrin.c` has 198
entries (0x00 to 0xC5), the last being `UC_SetInfravision`. With the same `num > ENGINE_CALL_COUNT`
check (`SI:si/inter/inter.c:UC_CallIntrinsic`), call 0xC5 (197) passes only because of the
off-by-one **(inferred)**; see section 20.

---

## 17. The other programs

| program | source | job |
| --- | --- | --- |
| `ULTIMA7.COM` | `BG:ultima7/ULTIMA7.ASM` | the launcher (section 2); 690 bytes, Serpent Isle's 694 |
| `MAINMENU.EXE` | `BG:mainmenu/mainmenu.c` | system check, menu, character creation, credits, loss screen, leaving flat mode |
| `INTRO.EXE` | `BG:intro/intro.c` | the introduction |
| `ENDGAME.EXE` | `BG:endgame/endgame.c` | the ending |
| `U7STRAX.DRV` | `BG:u7strax/` | music drivers, loaded by the other programs |

**MAINMENU.EXE.** Its argument picks a mode (`BG:mainmenu/mainmenu.c`): `m` runs the system
check and exits 6 (go to the intro) or 1 (stop); `v` is the menu; `c` shows only the credits and
`l` only the loss screen ("the end"), both exiting 5; `n` only leaves flat mode and exits 0. From
the menu, a new game writes `gameargs.dat` and exits 3, "journey onward" exits 3, the intro exits
6, and the endgame choice (offered only when `STATIC\endgame.flg` exists) exits 4. The intro plays
by itself after 900 idle ticks (`IDLE_TICKS`). Its graphics come from `mainshp.flx`, its music through
`U7STRAX.DRV` with `u7intro.tim`. `BG:mainmenu/xmsflat.asm` wraps the flat-mode switch.

**INTRO.EXE** needs the password, plays, and exits 2 so the launcher shows the menu
(`BG:intro/intro.c:QuitToDos`). A `ReturnToMenu` that would run the menu directly is never
called.

**ENDGAME.EXE** checks that its first argument is the password; a comment notes that the same
argument is later reused as a fade speed. It uses the Miles AIL library (`BG:endgame/AIL.ASM`)
with drivers from `static\` (`sbdig.adv`, `mt32mpu.adv`, `adlib.adv`), plays `static\endgame.dat`,
writes `static\endgame.flg` ("Congratulations!") and exits 7 so the menu shows the credits.

**U7STRAX.DRV** (`BG:u7strax/README.md`) is a Flex file of music drivers, one record per device:
record 0 is an MT-32 driver through an MPU-401 in UART mode, record 1 an AdLib (OPL2) driver.
Each driver starts with a 26-byte table of entry offsets (describe, init, shutdown, timer, note,
control, pitch, program, port, sysex, release voice, claim voice). The game's timbres are in
`U7VOICE.FLX`, the menu and intro's in `U7INTRO.TIM`. The README says Serpent Isle's
`MAINMENU.DRV` is identical. The loader is in `BG:U7/sound/drv/midiplay.c` (with copies in the
menu and intro).

Serpent Isle's set (`SI:serpent/serpent.asm`, `mainmenu/`, `intro/`, `endgame/`) has the same
shape; its launcher runs `SI.exe`.

---

## 18. Ports and lineage

Three folders beside `decompiled/` build on the decompilation. This is what their READMEs say;
none of it was built or tested here.

| folder | what its README says |
| --- | --- |
| `ultima7-portable/Black Gate/` | the Black Gate source ported to modern systems behind a small platform layer (`platform/plat.h`); libmatoya for window, input, video, audio and files, Munt for the MT-32 and Nuked OPL3 for the AdLib; the menu, intro and endgame are in `game/` beside the game; game speed "follows the community frame-limiter patch: about 10 world updates a second" |
| `ultima7-portable/Serpent Isle/` | "Status: in progress. The program does not link yet." |
| `ultima7-modern/` | one program for both games, "built on the Serpent Isle port in `ultima7-portable/`", not held to exact behaviour: bug fixes, Serpent Isle's conveniences in Black Gate, wide views, a start menu, its own save folder |
| `ultima7-usecode/` | usecode tools: project extraction, decompiler, compiler, linker, disassembler, verifier, round trip, flow and symbol tools; per the top README, "haven't really been tested on anything but a mac" |

The top README describes the lineage as: decompiled DOS source, then a portable port that keeps
the logic and merges the separate programs into one, then a modern port based on the Serpent Isle
engine with Black Gate support restored. The READMEs do not fully agree on the current state
(section 20).

---

## 19. Changes since Martian Dreams

*Martian Dreams* (1991; "MD" below) is the game Origin released before Ultima VII. It runs on the
Ultima VI engine, by way of *The Savage Empire*: nearly every MD module header names its Ultima VI
and Savage Empire ancestor (MD ENGINE section 17). So this compares Ultima VII with that engine
family; where Ultima VI ("U6") differs from MD on a point, the row says so. The rules a player
notices are compared in [MECHANICS.md section 17](MECHANICS.md). Nothing in this repository
compared the two engines before.

**Citations.** `MD: SRC/main.c:main` is a function of the Martian Dreams decompilation (the
`u6md-decompiled` repository) and "MD ENGINE section n" a section of its `docs/ENGINE.md`;
`U6: ...` is the Ultima VI decompilation (`u6-decompiled`). Section numbers and `BG:` citations
are this document's. "(from MD ENGINE)" marks a point taken from that document and not checked in
MD's code here.

### 19.1 Side by side

| Subject | Martian Dreams (U6 engine) | Ultima VII: The Black Gate |
| --- | --- | --- |
| Language and tools | C, Turbo C++ 1.00 (1.01 for some library files), MASM 3.0, TLINK 3.0; medium model, pascal calls (MD ENGINE section 1; MD `SRC/DECOMP.md`) | C++ (classes such as `Camera`, `GameFiles`, `Speech`) under Borland C++ 2.0, Turbo Assembler 2.51, TLINK 4.0; medium model (1.1, `BG:U7/BUILD.md`) |
| Programs | two, `MARTIAN.EXE` (title, introduction, character creation, endgame) and `GAME.EXE`, which start each other with `execl` (MD: `SRC_M/main.c:main`, `SRC/cutscene.c:GameEnd`) | a 690-byte launcher, `ULTIMA7.COM`, runs `MAINMENU.EXE`, `INTRO.EXE`, `U7.EXE` and `ENDGAME.EXE` one at a time and picks the next from each exit code (2, `BG:ultima7/ULTIMA7.ASM`) |
| Size | `GAME.EXE` 341,712 bytes, 77 modules (from MD ENGINE section 1; MD `SRC/modules.txt`) | `U7.EXE` 689,248 bytes, 334 modules: about twice the size (1.1, `BG:U7/BUILD.md`, `BG:U7/main/U7.LNK`) |
| Overlays | 17 overlaid modules under Borland's VROOMM from `OVERLAY.LIB`, buffer size left to the library: the dream, cut scenes, machinery, rest, talk and Use actions (MD ENGINE section 14); U6 had no overlays (from MD ENGINE section 18) | 143 overlaid modules under Origin's own copy of Borland's manager (`BG:U7/runtime/overlay.asm`), with a fixed 100 KB buffer (`_ovrbuffer` in `BG:U7/main/init.c`): combat, every schedule, save and load, most gumps (5.1) |
| Memory | a conventional heap and an optional EMS heap behind `MEM_alloc`; EMS holds the songs, and the graphics driver gets what is left (MD: `SRC/LIB/MEMORY.C:MEM_alloc`; MD ENGINE section 14) | refuses to run with an EMS driver; takes one large XMS block, the "Voodoo" block, reached with 32-bit offsets in flat real mode, which the menu sets up (section 2, inferred there); shapes, chunks, the frame buffer and loaded usecode live there (5.2, 5.3, `BG:U7/main/xmm/xmminit.c:OpenExtendedMemory`) |
| Data files | Origin `.lzc` libraries, entries stored or LZW-compressed, and plain files (`map`, `chunks`) in the game folder (MD: `SRC/LIB/LZCTYPE.C:LZC_loadType`; MD ENGINE section 9) | Flex archives read into XMS (`BG:U7/common/flex.c`), split between `STATIC` (shipped data) and `GAMEDAT` (the live game) (10.1, `BG:U7/main/u7manage.c:SetDataDirectories`) |
| The ground | 8 x 8-tile chunks; a 1024 x 1024 surface in superchunks of 16 x 16 chunks, of which a 2 x 2 window is loaded, plus five 256 x 256 levels loaded whole (MD: `SRC/map.c:MAP_LoadChunkIndexes`; MD ENGINE section 5) | 16 x 16-tile chunks of two-byte cells; a 12 x 12 grid of 256-tile regions, four loaded at a time; one map, height carried by the items (6.1, `BG:U7/common/maps.c`, `BG:U7/common/loadreg.c:LoadRegionMap`) |
| The window around the party | the 40 x 40 tiles around the party, built from a cache of 16 chunks (MD: `SRC/map.c:MAP_BuildArea`) | 80 x 80 cells for drawing and 96 x 96 for collision, with a cache of 128 chunks in XMS (6.4, 5.3, `BG:U7/common/chunk.c`) |
| Objects | parallel arrays indexed by object number (status, position, shape, amount, link), objects 0x000-0xBFF; one area file `objblkXY` per map area (MD ENGINE section 4, MD: `SRC/object.c:OBJ_WriteBlockFile`) | 8-byte records in one linked item buffer, an object being its offset; fixed objects in `U7IFIXnn` and movable ones in `U7IREGnn`, both per region, with nested containers (6.2, `BG:U7/include/itemrec.h`, `BG:U7/common/itemovr1.c:WriteItemTree`) |
| Drawing | a graphics driver loaded from `system.lzc` draws tiles for VGA, EGA or Tandy into an 11 x 11 map window (MD: `SRC/gfx.c:InitGraphicsDriver`, `SRC/gameloop.c:DrawMapWindow`) | the engine draws everything itself, with assembly blitters into an off-screen buffer in XMS, in VGA mode 13h; items sorted back to front with a depth buffer, roofs hidden by an occlusion mask, translucent and colour-translated shapes (7.1, 7.2, `BG:U7/main/camera.c`, `BG:U7/common/sortitem.c`) |
| Light and sight | a flood fill from the party and the lights decides which squares are seen and lit; others are drawn black (MD: `SRC/visible.c:VIS_FloodFill`) | whole palettes swapped by time of day and light sources; no per-square sight (7.3, `BG:U7/main/palette/worldpal.c:ScreenPalette::update`; MECHANICS.md 1.7) |
| Input | BIOS keyboard; the mouse polled through int 33h inside loops, with no handler (MD ENGINE section 7) | keyboard and mouse merged into one event stream with double-clicks; a mouse driver callback (8, `BG:U7/zevent/u7event.c`, `BG:U7/zevent/mouseint.asm`) |
| Timing | turn based: the clock moves when every actor has spent its points; the 60 Hz timer serves the music (MD: `SRC/npctrack.c:RunNPCTurns`; MD ENGINE section 3) | real time: one clock tick per pass of the main loop, with no limiter; the timer still runs at 60 Hz, for delays and fades (4.1, 4.2, `BG:U7/zevent/systimer.c`) |
| Sound | Origin's MIDI player `music.c` and `strax.drv`, timbres in `md.tim`, 16 songs in EMS, effects as notes on borrowed channels (MD: `SRC/sound.c:MUS_LoadSongs`; MD ENGINE section 8) | the same kind of player (`BG:U7/sound/drv/midiplay.c`) and driver file (`U7STRAX.DRV`, timbres in `U7VOICE.FLX`); new: digitised speech on the Sound Blaster from `u7speech.spc` (9, `BG:U7/sound/voice.c`) |
| Saved game | one folder, `savegame\`: `objlist` (the arrays and a 64h-byte state block) and the `objblkXY` area files; Ctrl-S writes it (MD: `SRC/console.c:GAME_Save`; MD ENGINE section 9) | the live game is the `GAMEDAT` folder, one file per subsystem (`DataNode`), packed into a slot archive `GAME%02d.U7` stamped version 300 (10.3, `BG:U7/main/savegame.c`, `BG:U7/main/dirpack.c`) |
| Scripting | only conversations are scripts: a bytecode interpreter over `talk.lzc`, 16 talk flags per NPC; item use, combat and the machinery are C keyed by object type (MD: `SRC/talkdr.c:TalkDriver`, `SRC/use.c:BestAction`; MD ENGINE sections 10, 12) | the usecode machine runs conversations, item use, spells, shops and the plot: 52 opcodes, 151 engine calls, a function per NPC and per item type, seven event kinds (11, `BG:U7/inter/inter.c:UC_Interpret`, `BG:U7/inter/ucintrin.c`) |
| A.I. and schedules | a mode byte per NPC dispatched in one function; schedules switch on the hour from entries with an hour and a weekday; paths searched inside the 40 x 40 area, 8 at a time (MD: `SRC/npctrack.c:NPC_TakeTurn`, `UpdateSchedules`; MD ENGINE section 11) | 53 activities with one handler each, mostly one file each; eight 3-hour periods from `SCHEDULE.DAT`, applied every 15 game minutes; a route planner (12, `BG:U7/main/actitem.c`, `BG:U7/main/appts.c:UpdateNpcSchedules`, `BG:U7/main/npcpath.c`) |
| Eggs | an invisible egg object hatches creatures when its area is built (MD: `SRC/egg.c:EGG_hatchArea`) | kept, with more kinds: music, sound, speech, usecode, missile, teleport, weather, button (6.3, `BG:U7/main/trigger.c:Egg_activate`) |
| Random numbers | multiplier 10003h, high word returned, seeded from the clock at every start (MD: `SRC/OSILIB/RAND.ASM:RandNext`, `SRC/main.c:main`); U6 used the same generator (from MD ENGINE section 18) | the same multiplier (65539 = 10003h) plus 1, starting seed 0BAD0BADh, saved with the game, never seeded from the clock (14, `BG:U7/common/random.asm:_NextRandom`, `BG:U7/common/randseed.c`) |
| Copy protection | none in the sources (MD ENGINE section 16) | none in the engine, but two quizzes in usecode (MECHANICS.md 9.5, 13.2), and the engine's "Oink" flag that changes every NPC and text (15, 11.4, `BG:U7/inter/usehook.c:RunUsable`) |
| Cheats | debug keys open when talk flag `TalkFlags[1] & 0x40` is set (MD ENGINE section 3) | a password on the command line (15, `BG:U7/main/preload.c:ParseCommandLine`) |

### 19.2 What carried over

The program was rewritten. Its source names no earlier game (a search of `decompiled/Black Gate/U7/`
for Ultima VI, Savage Empire and Martian Dreams finds nothing), and its language, memory model,
world format, object records, drawing, save format and scripting all differ from the table's left
column. Two pieces of code, however, match closely, and so look carried over and amended
**(inferred)**:

- **The random number generator.** `_NextRandom` runs the same instructions as MD's `RandNext`
  (seed x 3 plus the low word shifted up 16, the high word returned) and adds `inc cx` / `adc ax, 0`
  for the + 1; `_RandomFromRange` is MD's `OSI_rand` instruction for instruction (swap reversed
  bounds, divide by the range, add the low bound) (`BG:U7/common/random.asm`; MD:
  `SRC/OSILIB/RAND.ASM`). Section 14 above did not say this.
- **The MIDI player.** `BG:U7/sound/drv/midiplay.c` has the routines of MD's `music.c` in the same
  order under new names: MD's `ChanInsert`, `ChanTake`, `ChanFree`, `ChanFind`, `PlaySound`,
  `MidiVarLen`, `IsChunk`, `ChunkLength`, `MidiMetaEvent`, `TrackAddDelta`, `NextTrack`,
  `PlayMidiEvents`, `RewindTracks`, `FadeOutMusic` and `LoadSoundDriver` are U7's
  `LinkMidiChannel`, `ClaimMidiChannel`, `FreeMidiChannel`, `AllocateMidiChannel`, `StartMidiSfx`,
  `ReadVarLength`, `MatchChunkId`, `GetChunkLength`, `HandleMetaEvent`, `AddTrackDelta`,
  `NextDueTrack`, `PlayDueEvents`, `RewindSong`, `FadeOutSong` and `LoadSoundDriver`. Both play a
  Standard MIDI song from the timer interrupt with up to 32 tracks, both treat event 0FEh as
  Origin's own loop event, and both look for an `MThd` chunk when a song starts (MD:
  `SRC/music.c:StartSong`; `midiplay.c:OpenSong`). Section 9.1 calls the reader "XMIDI-style",
  but the code it cites reads Standard MIDI chunks.

Ideas rather than code also carried over: an egg is an invisible object that hatches by a
percentage when its area loads; schedules are read from a `SCHEDULE` file and move NPCs by
path finding; a 60 Hz timer drives the music (MD ENGINE sections 13, 11, 8; sections 6.3, 12 and 9
here). What is new has no ancestor in the MD engine: the
XMS and flat-mode memory scheme, the item buffer, the self-drawn sorted view, digitised speech and
usecode as the home of nearly all game rules.

---

## 20. Open questions and contradictions

Each item is something the repository states two ways, or does not state.

1. **Missing tooling.** `BG:U7/README.md` and both BUILD.md files refer to scripts
   (`agents/tools/land.py`, `verify_corpus.py`, `build_exe.py`, `golden_check.py`, a SI makefile
   generator), a "layout registry" and a `staging/` folder. None is in the repository, so the
   RELOC and EXACT marks cannot be re-checked from here.
2. **Map file name.** `BG:U7/BUILD.md` says the map file is `objfile.map` (which matches
   `U7.LNK`) but also that "U7.MAP" lands in `main`.
3. **A listed file that is not built.** `BG:U7/README.md` lists `runtime/deallocateNearMemory.c`
   (segment 0, flags `-O`), but neither `main/MAKEFILE` nor `main/U7.LNK` builds it; its header
   says it is library code. Probably it comes from the Borland C library at link time
   **(inferred)**. Every other row's flags match the MAKEFILE.
4. **SI README and `runtime/`.** `SI:si/README.md` names a `runtime/` folder that `si/` does not
   have.
5. **Segment gaps.** The README's segment numbers skip 26, 85, and many from 146 to 205. Some are
   empty segments that assembly headers name; the README does not say what the rest (192 to 205,
   for example) are. Perhaps library or data segments **(inferred)**.
6. **Engine call bounds.** `UC_CallIntrinsic` uses `num > ENGINE_CALL_COUNT` in both games. In
   Black Gate that admits index 151, past the 151-entry table (a wild call if usecode ever used
   it). In Serpent Isle the table has 198 entries but the count is 197, so the last call,
   `UC_SetInfravision`, works only through the same off-by-one. Whether any usecode calls 151 in
   Black Gate was not checked.
7. **Exit code 8.** The launcher runs `surprise.exe u1` on exit code 8, but no program in the
   repository returns 8, and `surprise.exe` is not here.
8. **Black Gate memory overrun.** `BG:U7/main/init.c:InitEnvironment` fills 4000 bytes into a
   300-byte buffer; Serpent Isle fixes it. What lies past the buffer was not traced.
9. **Writes into STATIC and fixed paths.** The game writes `ENDSTATS.DAT` and the endgame writes
   `endgame.flg` into the `STATIC` data folder, and `schedule.dat` and `endshape.flx` are opened
   by fixed relative paths rather than through `SetDataDirectories`, so they depend on the current
   folder.
10. **Flat mode ownership (inferred).** U7.EXE has stub flat-mode routines and depends on the menu
    to enter and leave flat real mode (section 2). Run directly (with `P` added by hand) it would
    find no flat mode; `OpenExtendedMemory` returns 0 when an EMS driver is present, which ends in
    "No Voodoo!". The exact failure without the menu was not traced.
11. **Exit codes in MECHANICS.md.** [MECHANICS.md section 1.1](MECHANICS.md) lists exit codes 3,
    4 and 9 for U7.EXE; the code also exits 5 (Alt-X, `BG:U7/main/u7.c:main`) and 1
    (`FatalError`). Not a contradiction, but the table here is the fuller one.
12. **The ports' READMEs disagree with each other.**
    - The top README says Black Gate and Serpent Isle "are both built as drop-in replacement
      binaries" that merge the menu, intro, endgame and game, but
      `ultima7-portable/Serpent Isle/README.md` says it "does not link yet".
    - `ultima7-portable/Black Gate/README.md` lists the menu, intro and endgame under `game/` in
      its layout, but its known limitations say they "are not ported" and that restart and the
      endgame "are not handled yet".
    - `ultima7-modern/README.md` says it is built on the Serpent Isle portable port, which by its
      own README does not link.
13. **Modal loops.** Only the container gump loop was read to see that it does not run the world
    (section 4.3); conversations, the save gump and other modal screens were not checked.
