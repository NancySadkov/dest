# SDL3 port (`port/`)

The recovered C of `src` built as a native Windows program with SDL3: a window,
keyboard and mouse, the VGA picture, sampled sound and AdLib music (Nuked OPL3).  The game
sources are compiled unchanged; the port supplies what DOS, the BIOS, the drivers, the Turbo C
library and the original's assembly gave them.

## Building and running

    python port/build.py                  # -> tmp/port/StrongSDL.exe (needs tmp/buildsrc/REBUILT.EXE)
    tmp/port/StrongSDL.exe [--root DIR] [--nosound] [game arguments]

* Visual Studio 2022, 32-bit x86 (`$VCVARSALL` overrides the vcvarsall path); SDL3 static from
  `tools/sdl3-x86` (`$SDL3_DIR`).  32-bit on purpose: a far pointer stays 4 bytes and `long` 32
  bits, so every record keeps its DOS size.
* The game is compiled `/Od /Gh /Zp1 /FI port_pre.h`: unoptimised (it busy-waits on memory the
  clock and the drivers change), every routine entry calls `_penter` (the harness hook and the
  point where input arrives, as an interrupt would), structs packed as Turbo C packs them.
* `--root` is the directory with STRONG.EXE's data files (STRONG.DAT, STRONG.FLI, MIDPAK.AD, ...);
  without it the exe's own folder if it holds STRONG.DAT, else the first of `game`, `..\..\game`
  and `.` (from the working directory) that does.
* No sound set-up: both builds always have DIGPAK effects and AdLib music (emulated), so
  `port/game/port_setup.c` writes a Sound Blaster GAME.CFG and skips the original's questions and
  its "ENTER: use previous configuration" prompt.  Under the state harness the original set-up
  runs, since the scenarios answer its prompts as on DOS.
* `python port/build.py --release` also links `build/StrongSDL.exe`, a windowed build to drop into
  the game's folder.
* The DOS build must exist first (`python scripts/build_standalone.py`, then
  `WITH_OVERLAY=1 python scripts/link_standalone.py`): `scripts/port_genimage.py` turns
  REBUILT.EXE's load image into `tmp/port/gen/port_image.asm`, the port's DOS memory.

## Browser build (`port/build_web.py`, for itch.io)

    python port/build_web.py              # -> build/web/index.{html,js,data}, build/StrongholdWeb.zip
    python port/build_web.py --serve      # ... then serve build/web at http://localhost:8000/

The same sources compiled with Emscripten (the emsdk in `$EMSDK`, else `../emsdk`) to JavaScript
only (`-sWASM=0`: wasm2js, the asm.js-style output; no `.wasm` file), with Emscripten's SDL3.  The
zip has `index.html` at its top: upload it to itch.io as an HTML game, viewport 960x720 (4:3; the
page scales the picture to the frame and offers fullscreen through itch's own button).  The
game's files (STRONG.DAT, STRONG.FLI from `game/`, `--game DIR`) are packed into `index.data`; the
game plays from an IndexedDB volume (`port/web/pre.js`), so the configuration, saves and high
scores stay in the player's browser across visits.  The first click on the page gives it the
keyboard and sound.

What differs from the Windows build:

* One thread.  The game runs on the page's own thread under ASYNCIFY and gives the page a turn
  (`emscripten_sleep`) at most a frame apart at its poll points: the waits for a key, the mouse, a
  sound, the retrace (`port_sdl.c` `web_poll`, `port_wait_retrace`).  The BIOS clock and the input
  are updated there instead of by the window thread.  A few waits spin on the clock word with no
  call in the loop (`palette.c`'s fades); in this build `port_pre.h` turns the game's far pointer
  to the clock, `BDA_DailyTimeCounter`, into a call (`port_bda_ticks_ref`) that is a poll point
  too.  The game sources stay unchanged.
* Every load and store is byte-aligned (`-sBINARYEN_EXTRA_PASSES=--dealign`).  wasm2js believes
  the alignment the compiler assumed and reads a `uint32_t` global as `HEAP32[addr >> 2]`; the
  game's globals sit at their DOS addresses, many of them odd, so without it they read the wrong
  bytes (the first symptom: `TextBlitCycle` garbage, the menu waiting forever).
* The game is compiled `-O2 -fno-strict-aliasing -fwrapv` (`--gameopt` overrides): with one thread
  every change behind the game's back happens inside a call, so the optimiser cannot hoist it.
* `port/web/port_web.c` stands in for `port_harness.c` (the harness drives the Windows build);
  `port/web/include` gives the platform layer MSVC's `io.h`/`direct.h` names as POSIX calls; the
  memory image is LLVM wasm assembly (`port_genimage.py --wasm` -> `tmp/web/gen/port_image.s`).
* The game's `exit()` (Quit) goes to `port_exit`, which silences the
  sound, writes the drive back and reloads the page, back to the start.
* `--debug` keeps function names; `Module.portTrace = 1` in the console then records the call
  stack of the last page turn in `Module.portLastStack` (where the game is waiting).

Input, both builds: each mouse press and release goes to the driver on its own, and a change of
the buttons ends the batch drained at a poll point, so the game sees a click shorter than a frame
(the menus test the button state and want it released, then pressed).

## How it is put together

| file | what it is |
|---|---|
| `port/include/port_pre.h` | forced ahead of every game source: Turbo C keywords (`far`, `huge`, `cdecl`, ...) emptied, the library calls whose Turbo C behaviour differs routed to the port |
| `port/include/{dos,mem,alloc,dir}.h` | the Turbo C headers MSVC lacks |
| `port/src/port_dos.c` | the arena (DOS conventional memory with the PSP and the memory blocks), Borland's far heap transcribed (every block on its paragraph with its header), DOS file calls on a virtual drive, the Turbo C library differences (16-bit `printf` ints, `rand`, `_creat`) |
| `port/src/port_bios.c` | BIOS keyboard ring, INT 33h mouse driver with the game's event handler, VGA mode/DAC, the text console, the BIOS clock; all state where DOS keeps it (BDA, B800, A000) |
| `port/src/port_asm.c` | the original's assembly (gameasm.asm, drvasm.asm, mouseasm.asm) in C, instruction for instruction (16-bit loop counts, byte arithmetic, the same order of reads and writes) |
| `port/src/port_audio.c` | DIGPAK (sampled sound mixed from the game's buffers) and MIDPAK (an XMIDI sequencer driving Nuked OPL3 in OPL2 mode with the instruments of MIDPAK.AD's Global Timbre Library) |
| `port/src/port_sdl.c` | window, input, 18.2 Hz clock, presenting VGA mode 13h / the text screen |
| `port/src/port_harness.c` | the `_penter` hook and the state-harness monitor (below) |
| `port/game/port_setup.c` | `init_base` without the sound-card questions (below), compiled as game code; config.c's own is built as `game_init_base` |
| `scripts/port_genimage.py` | REBUILT.EXE's image as a MASM data file, with every far pointer of the data turned into a host pointer into the arena and the CRT labels the port needs |

The arena (`port_mem`, 1 MiB + 64 KiB) holds the DOS memory layout byte for byte: the rebuild's
image at load segment 088D, its globals at their DOS addresses, the far heap above it, the frame
buffer at A000:0000.  A far pointer is a 4-byte host pointer into it.  This is what lets the state
harness compare the port's memory with the DOS rebuild's directly.

## The state harness for the port (`scripts/portharn.py`)

    python scripts/portharn.py run --scenario scripts/scenarios/X.scn --out DIR [--ppt N]
    python scripts/portharn.py suite [NAME...] [--jobs 4]    # against tmp/sh/suite/NAME/B
    python scripts/portharn.py recompare [NAME...]           # compare the runs made again

`StrongSDL.exe --monitor` runs headless and speaks the modded DOSBox-X's control protocol on
stdin/stdout (`peek`, `poke*`, `bp`, `bpwritel`, `run`, `fbdump`, `wavstart`, ... see the header of
`port_harness.c`), so `PortRunner` runs every scenario with stateharn's own scenario runner and the
samples are compared by `stateharn.compare` against the DOS rebuild's goldens (`B` of the DOS
suite).  What differs from DOSBox:

* Time is virtual: the BIOS clock moves one tick every `ppt` routine entries (default 2000); a loop
  that waits on the clock without calling anything gets its tick from a watchdog.  Runs are
  deterministic: the same scenario gives the same memory every time.
* `call`/`count` of an overlaid routine count only entries from another module, as the DOS
  harness, which breaks on the routine's overlay entry stub, sees them (BP reports carry the
  caller's address).
* `invoke` calls the routine from the halted entry with the arguments grouped by its C
  prototype (a far pointer or a 32-bit value given as two numbers takes one argument);
  `load:LOADER` only calls LOADER first, there being no overlays.  The port is linked
  `/OPT:NOREF` so routines the game never calls are there to invoke.
* Pointers: `host.data` in run.json maps the port's own data (module statics) to DOS addresses,
  so the compare reads a host pointer as the DOS pointer to the same variable; heap blocks take
  over A's bytes where B holds the equivalent host pointer (`adopt_ptrs`).
* A crash halts the run with `CRASH code eip addr recent=<last routines> stack=...`, symbolised.
* A memory-write watch (`bpwritel`, `countwrite`, `onwrite`) is one byte, as DOSBox's: the
  watched page is made read-only and the write single-stepped.  A wider store that starts below
  the byte counts when it changed it.  `countwrite NAME OFS` follows the host pointer in NAME.
* A mouse move or button the harness makes while the game stands reaches the game's handler as
  soon as it runs again, as the driver's interrupt does; `mdown`/`mup` press where the pointer is
  now (the game may have moved it with function 4 since `mabs`).
* Waits on the stopped clock: a computation that takes more than `clock stall` ticks gets a jump
  half way, at a point that depends on the CPU's speed, which the port's routine-counting time
  does not share.  Scenarios set a longer stall where the main view computes (the Alt-J spawn, a
  redraw after a scroll) and keep 8 or 16 where the game really waits (fights, messages).
* The sound: the port's OPL is Nuked OPL3 and its sequencer reproduces the AIL AdLib driver
  (velocity through the driver's 82..127 table); the mix has DOSBox-X's levels (OPL as Nuked
  gives it, the DAC at 256 per step).  The compare takes an interval's level over its audible
  blocks, so two captures that start a passage at different moments agree.
* Every clock jump is logged in run.json with the wait it ended, how far into the wait it came,
  and `GGameState`, so the DOS and port logs of one scenario can be lined up jump by jump.
* What the harness itself adds is not compared: DOS's `DONE.FLG` and the batch's lines on the
  text screen after the game has ended (`C:\>echo done > DONE.FLG`, the prompt).  A file the
  game still has open when the run ends is reported as timing: its last writes may still sit in
  the emulator's file buffer.

## What made the port differ from DOS, and the rules learned

Each of these produced a divergence (or a crash) the harness found:

* **Struct packing.**  Turbo C packs every struct; MSVC aligns.  `/Zp1`.
* **Far pointers taken apart.**  Code that reads a far pointer's `seg`/`ofs` halves as numbers
  (`FP_OFF(dst) - FP_OFF(start)` for a size, `MUSHandle.seg < need`) breaks when the pointer is a
  host pointer: use pointer differences and `FP_SEG(FAR_T_AS(...))`.
* **Reads past a local or global array.**  The original sometimes reads one past the end
  (`shades[row + 1]` with row 8 in `constr_drawMapView`).  DOS reads the neighbouring variable;
  the port reads something else or crashes.  Each case is reproduced from what DOS reads there
  (the neighbours in the original stack frame) and documented at the site.
* **The unowned party.**  Units, entities and records of nobody have party 0xFF, and the original
  looks their sheet up as `GLeaderSheets[0xFF]`, past the array: the number there
  (`expThresholds[0][35]` = 0x003519C0) taken as a far pointer is DOS memory 0035:19C0, a table of
  the DOS kernel that is the same in every run (faction byte 0xDB: nobody's, never the player's).
  `PARTY_SHEET(p)` / `PARTY_FACTION(p)` (st_globals.h) make that read explicit, and the port holds
  a copy of the table at the same address (`port_bios.c`).
* **Far pointer arithmetic wraps.**  Indexing a far array changes only the 16-bit offset, so row
  -1 of a map is 64K ahead of it, not just before it: `init_flagCellEdges` (a river on the top
  edge) writes into `FillGrid` in DOS and wrote into `GUnitGrid` in the port.  `MAP_ROW`
  (init.c) addresses rows as the original does.  `constr_placementQuality` reads the row above a
  farm on the top edge the same way (`FLAGS_ABOVE`, mapview.c): the flags 64K past the map in DOS
  made such a farm "next to water" and worth more food, so a leader's food production differed
  (`load2`, `stepped`).  Found by re-running the computation in both programs from the same state
  (`invoke party_recomputePartyStats 0`) and then modelling it in Python with and without the wrap.
  `fight_debugDumpGrids` (the verbose mode's arena grids) indexes A000:row*320 by col - 0x1280,
  which wraps to screen row 190 + row; the port wrote those 105 bytes a row below VRAM, into the
  heap block of a cached cross-hair graphic, and the next draw of it stopped at `error(27)` waiting
  for a key (`debug`).  Found with a write watch on the overwritten bytes.
* **The harness's two threads.**  The watchdog moves the clock for loops that call nothing; it
  must not do so while the game thread renders the sound of a tick of its own, or both render
  into one OPL state and frame count.  After the game exits (`after_exit`) the hook flag was
  clear, and every Quit Game ended in a capture growing by gigabytes.
* **The width of `int`.**  Turbo C's int is 16 bits, MSVC's 32: a uint16_t compared with -1, a
  16-bit difference that goes negative, a product that wraps before it is divided or widened.
  `scripts/port_intcheck.py` types every expression by both compilers' rules and lists the sites
  where they can disagree; the fix is a cast to the Turbo C type (`(uint16_t)(MouseY - 0x86) / 13`,
  `(uint16_t)*found == NO_ENTITY`), which Turbo C compiles to the same code: REBUILT.EXE stays
  byte-identical, which verifies it.  Products of small coordinates and percentages that cannot
  leave 16 bits were reviewed and left alone.
* **Uninitialised locals** read stack garbage in DOS (`minimap_drawPanelEntitiesFiltered`'s `gindex`
  at `[bp-0Ah]`); handled only where a scenario diverges.  `agentai_pickAnimation` stores an unset
  `facing` (a stunned agent, a dying one with the 0x12 animation), which is 0xAA in every run of
  the original: `FACING_UNSET`.
* **The machine's hardware.**  The harness's DOSBox-X has a Sound Blaster 16 with an OPL2, a PC
  speaker and an MPU-401: the ProAudio Spectrum Plus DIGPAK finds no card and the game quits, so
  the port refuses that driver too.  The DIGPAK keeps its "playing" flag in its own image (offset
  240h), and the sound's `isPlaying` pointer points there, in the port as well.
* **The port's clock is not DOS's CPU.**  The port moves its clock by routine entries, so a
  computation made of many small calls (`alignUp4`, `attact_isBlocked`, the map redraw after a
  scroll) takes up to twice the ticks it takes in DOSBox.  Where such a computation outlasts the
  harness's `clock stall`, the port gets a clock jump half way through it that DOS does not get,
  and the game's time-dependent state parts from there.  The scenarios set the stall above the
  longest computation (64 around scrolls, 192 for the leaders' AI turns in `load`/`load2`); the
  real waits (fades, messages, letter-by-letter text) still take one jump each.  What cannot be
  set that way is the sound: an effect plays for a fixed time, so in a slow stretch of the port
  more of the game's work happens while it plays, and a restarted ambient effect loads into the
  data cache (`heap[25]`) at another moment (`load`, `city`, `demo`).
* **The mouse driver's interrupt.**  The port delivers a mouse move or press to the game's
  handler (`videoMiceEvent`) from its routine-entry hook; with the hook's flag still set, the
  handler's own entry was invisible, so `call videoMiceEvent` waited until some later path
  delivered it, five clock jumps late in `demo`, and the demo's battle ran on from another point.
  `mouse_interrupt` (port_harness.c) clears the flag for the handler, as DOSBox sees the handler
  the driver calls.
* **Stale halves of pointers.**  Freed memory a later block reuses keeps old far pointers; when
  both programs store a 16-bit word over the offset half of one (`finalboss`, the score screens),
  what is left of it is a DOS segment in one program and the top half of a host address in the
  other.  The comparator (`stale_half_ptr_equal`, stateharn.py) takes the two as equal when the
  written words agree and the 64 KB the segment spans overlaps the 64 KB the host half spans.
* **Clock jumps inside computations, in DOS too.**  `clock stall` is counted in the emulator's
  ticks, so a computation that outlasts it gets a jump half way through, in the slower program
  only: the original's redraw after a mouse move (`demo`, game state 20) and the rebuild's change
  of scene (`demoend`) take longer than 16 ticks.  Those stretches run with `clock stall 48`.  The
  keep-fall rounds of `lose` and `win` waited with `ticks 60` while the clock was held, which lets
  the emulator's clock in at points that follow the CPU's speed: the pictures and notices then
  re-read evicted resources in another order.  They now advance by game steps (`step 60`), as
  `finalboss` does.
* **Scenario sync points.**  `until GLOBAL == V` is polled once per tick, so the two programs stop
  at different moments of the same frame; every scenario's prelude now syncs on routine entries
  (`call ui_drawLeaderPanel` + `call palette_loadSeasonPalette`).

## What the port does not reproduce (out of scope)

The port is a modern build of the game: digital sound and AdLib music through SDL3 and Nuked OPL3,
nothing of the DOS machine beyond what the game itself needs.  Scenarios that exercise the DOS
machine's own hardware are run against the port but not counted in its parity:

* `setup_pas`, `setup_pas16`: the ProAudio Spectrum drivers (refused, as on the harness's machine).
* `setup_pc`, `setup_roland`: the PC speaker and the MT-32 (the port has the AdLib only).
* `himem`: XMS/EMS for the stash cache (the port's memory is flat; `fmReadIntoHimem` and its kin
  are never reached).
* Sound-card timing: how long an effect plays, so when an ambient effect is restarted and which
  one is drawn from the game's random numbers.  Scenarios that compare game state over many turns
  run with digital sound off (`set assets scripts/assets/nosfx`, or Sound: Off at the setup
  prompt); the sound itself is compared by the setup and menu scenarios.  A digital effect is also
  read into the stash when it starts, so its timing moves the stash's layout as well: `city`,
  `play`, `placelater`, `demo`, `demo_long`, `load`, `load2`, `sheetmap` and `world2` run without
  it for that reason.
* The mixer's output level.  What the game asks the sound hardware to play is compared as game
  state (the effect and music globals, `DIGHandle`, `CurrentlyPlayingSfx`, the music sequence);
  the mixed output is the port's own (Nuked OPL3, its XMIDI player, its sample mixer) against
  DOSBox's emulation of the Sound Blaster and the OPL, and differs in level where a sound
  straddles a sample point or a sound card filters it.  `portharn.py` reports a level that differs
  as `driver` (informational; `stateharn.WAV_CAT`).  Music alone matches within about 10%
  (`load2`: 814/413 only on a half-second interval cut at a different point, 1.08 elsewhere).
* `setup_gold`: the AdLib Gold card.  The game state matches but for leftover bytes in a cache
  block that held the Gold driver's data in DOS.
* `debug` (verbose mode) and `stashdump`: the debug output `printf`s into the 320x400 mode, which
  DOSBox's BIOS draws into the picture; the port prints to its console (with host addresses for
  `stashdump`'s pointers).  The game state of both is clean.
* The BIOS teletype drawing text into a graphics mode: the game prints only in text mode, but
  `forceview` invokes `input_folder_name` (a routine the game never calls) in the 320x400 mode,
  where DOSBox's BIOS draws the typed name into the picture and the port does not.

## Results

Port against the DOS goldens (REBUILT.EXE's run, with the original's noise run where a scenario
has one), every scenario in `scripts/scenarios`, the control categories (game, ui, video, audio,
music, io) compared at every sample:

| | scenarios |
|---|---|
| clean | 69 of 74 |
| in scope, clean | 69 of 69 (the five below are out of scope, as the user decided) |
| out of scope | `himem`, `setup_gold` (DOS hardware), `debug`, `stashdump`, `forceview` (BIOS text in a graphics mode; game state clean except `forceview`'s typed name) |

`setup_pas`, `setup_pas16`, `setup_pc` and `setup_roland` run clean as well (the port refuses or
does without those drivers at the same points as the DOS machine), though they are not counted
for parity.

The DOS pairs (original against REBUILT.EXE) of the end-game and timing-sensitive scenarios are
clean too: `lose`, `win`, `demo`, `demoend`, `finalboss`, `wave300`, `conquest`.

**End of the game.**  `finalboss` (87 samples): the final wave's 58 strongholds taken, Mindark's
keep, "the end of the game", the score entry, Great Achievements.  `lose` (39 samples): the
first wave's keeps and one of the second, then the player's own: the defeat picture, Game over,
the score entry.  `win` (39 samples), `wave300`, `conquest` (save 5 played to the final wave),
`promote` (the rivals defeated): all clean.

**Save and load.**  `load`, `load2` (every turn of a loaded game compared, 15 samples), `stepped`,
`suspend`, `loadmouse`, `menus2`, `world2`..`world5`: clean, from save slots written by DOS.
`menus` saves over the third slot and loads it back in the same run, and `play_long` saves after
a long stretch of play; both compare the files left on the drive byte for byte: clean.

**Coverage.**  `scripts/port_coverage.py` over the 74 runs: 710 of 711 game routines entered
(99.9%; 709 before `promote` reached `season_rivalsDefeated`).  The one never entered is
`fmReadIntoHimem`, the XMS/EMS path of the stash, which the port does not have.
