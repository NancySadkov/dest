# DeSt
Decompilation of the 1993 AD&D Stronghold game for DOS (SSI / Stormfront Studios).

![Dragon Image](https://github.com/NancyAurum/dest/blob/main/dragon.png)

The whole of `STRONG.EXE` is recovered as readable C in `src/`. It builds with the original's
compiler, Turbo C++ 3.0, into a DOS executable that plays the same as the original. The same
sources also build, unchanged, as a native Windows program and as a browser game with SDL3.

The game's data (`STRONG.DAT`, `STRONG.FLI`, ...) is not part of this repository; you need your
own copy of the game.


# Status

* **Source:** every routine of the game is decompiled by hand into C: 61 modules in `src/`, one
  per original overlay/segment (the overlay number and address are in each file's header), with
  named structs, fields, globals and symbolic constants (`src/st_consts.h`,
  `doc/magic_numbers.md`). The AGENTS.md grep checks report nothing (`scripts/grep_checks.py`).
* **DOS rebuild:** all modules compile with Turbo C++ 3.0 and link, with the original's overlay
  manager, into `REBUILT.EXE`. Data is byte-exact with the original; code is functionally
  equivalent, not byte-identical.
* **Parity:** a state harness runs the original and the rebuild side by side in a modded DOSBox-X
  through scripted scenarios (74 of them: setup, menus, building, battles, spells, saving and
  loading, the final boss, winning and losing). It compares the game, UI, video, audio, music and
  file state at every sample, and the DOS scenarios run clean.
* **SDL3 port:** a Windows build with software AdLib music (Nuked OPL3), checked against the DOS
  runs with the same scenarios (all 69 in-scope scenarios clean). There is also a drop-in
  `StrongSDL.exe` for the game's folder.
* **Browser port:** the SDL3 port built with Emscripten to JavaScript, packaged for itch.io; saves
  are kept in the browser.


# Building

### DOS (Turbo C++ 3.0, in DOSBox)

    python scripts/build_standalone.py                 # compile every module -> tmp/buildsrc
    WITH_OVERLAY=1 python scripts/link_standalone.py   # link -> tmp/buildsrc/REBUILT.EXE

The compiler (`tools/TC30`) runs under the DOSBox in `emulator/`. `scripts/stage_build.py`
stages `src/` with 8.3 names first; `tmp/build_report.tsv` lists the result per module.

### Windows (SDL3)

    python port/build.py              # -> tmp/port/StrongSDL.exe (console, used by the harness)
    python port/build.py --release    # also build/StrongSDL.exe: windowed, no DLLs

Needs Visual Studio 2022 (32-bit x86) and the DOS build above, whose image becomes the port's
DOS memory. Copy `build/StrongSDL.exe` into the game's folder (next to `STRONG.DAT`) and run it;
`--nosound` and `--root DIR` are optional.

### Browser (Emscripten, for itch.io)

    python port/build_web.py          # -> build/web/ and build/StrongholdWeb.zip
    python port/build_web.py --serve  # ... and serve it at http://localhost:8000/

Needs the emsdk (`$EMSDK`, else `../emsdk`) and the game's files in `game/`, which are packed
into the build. The zip has `index.html` at its top: upload it to itch.io as an HTML game with a
960x720 viewport.

See `doc/sdl3_port.md` for how the ports are put together.


# Verification

    python scripts/stateharn.py suite          # original vs REBUILT.EXE, every scenario
    python scripts/portharn.py suite           # SDL3 port vs the DOS runs

Scenarios are in `scripts/scenarios/*.scn`; `doc/state_harness.md` describes the harness, the
scenario language and how samples are compared.


# Layout

| path | what it is |
|---|---|
| `src/` | the recovered game source (C, Turbo C++ 3.0) |
| `port/` | the SDL3 platform layer (`src/`), the Windows and browser build scripts, the browser page (`web/`) |
| `scripts/` | build, harness and analysis scripts; `scripts/scenarios/` the harness scenarios |
| `emulator/` | the modded DOSBox-X the harness drives (`harness_patch/`) |
| `doc/` | notes: `rewrite_guide.md`, `state_harness.md`, `sdl3_port.md`, `magic_numbers.md`, file formats, DOS references |
| `assets/` | the raw assets recovered from STRONG.DAT (LBMs, VOCs, XMIs, ...) |
| `gpr/`, `fidb/` | the Ghidra project and function ID databases used for the decompilation |
| `audit/` | data-segment and alias audits of the rebuild against the original |
| `tools/ungrab` | recovers the files from the English STRONG.DAT; `st.exe grab` in `assets/` packs them back |
| `tools/mzap` | converts the Borland FBOV-overlaid STRONG.EXE into a plain MZ file for Ghidra and IDA |

The LBM files are PBM LBMs and can be edited with
[Deluxe Paint](https://winworldpc.com/product/deluxepaint/2x).


# Known issues

* The SDL3 port does not emulate the DOS-specific hardware paths (Pro Audio Spectrum, extended
  memory for the music); `doc/sdl3_port.md` lists what is out of scope.
* PBM LBM files are not re-encoded with the original RLE.
