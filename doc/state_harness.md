# State-comparison harness (`scripts/stateharn.py`)

AGENTS.md step 6: run the original and the rebuild through the same scripted scenario in the modded
DOSBox-X (`emulator/dosbox-x-mod.exe`, TCP control channel), sample their state at game-level sync
points and report the first divergence per category.

## Running

    # original vs original (determinism check) - two emulators in parallel
    python scripts/stateharn.py pair --a game/STRONG.EXE --b game/STRONG.EXE \
        --scenario scripts/scenarios/demo.scn --out tmp/sh/oo --port 24100

    # original vs rebuild
    python scripts/stateharn.py pair --a game/STRONG.EXE \
        --b tmp/buildsrc/REBUILT.EXE --bmap tmp/buildsrc/REBUILT.MAP \
        --scenario scripts/scenarios/demo.scn --out tmp/sh/or --port 24110

    # every scenario in scripts/scenarios, three pairs at a time; exit 0 when all are CLEAN
    python scripts/stateharn.py suite [NAME...] [--out tmp/sh/suite] [--jobs 3]

    # single run, and comparing two finished runs again (no emulator needed)
    python scripts/stateharn.py run --exe X.EXE [--map X.MAP] --scenario S --out DIR --port P
    python scripts/stateharn.py compare DIR_A DIR_B [--out DIR]

`pair` uses ports P and P+1, writes `OUT/A`, `OUT/B` and `OUT/compare/` and exits 0 only when the
result is CLEAN. Each run gets a fresh directory: `drive/` (the exe copied as STRONG.EXE,
STRONG.DAT/FLI, DIR.TXT, a copy of STRONG.SAV), `dosbox.conf`, `harn.log` (the control-channel
transcript), `run.json` (samples, sync events, srand8 log, status) and raw samples per sample `k`:
`mem_k.bin` (0..A0000), `text_k.bin` (B8000), `vram_k.bin` + `.meta` (fbdump), `wav_k.wav`.
`compare/` holds `report.txt`, `report.json`, `unmatched.tsv` and the A/B PNGs of the first sample
whose video differs. `demo.scn` takes about 75 s per pair.

Both runs get the same emulator configuration: S3 SVGA, 386 normal core, `cycles=fixed 20000`, no
EMS/XMS/UMB, SB16 220/7/1/5 with OPL2, PC speaker, `nosound` (the mixer still renders, it is only
not played), turbo on (emulated time is unaffected), `fastbioslogo=true`.

## Determinism

* `fastbioslogo=true` removes the one host-time dependence of the emulated boot (the BIOS logo
  waits one *host* second while polling INT 16h, which shifted the PIT phase against DOSBox's 1 ms
  scheduling grid; mixer, SB DMA and the game's stack contents then differed by a few cycles).
* Start barrier: the autoexec runs `HGATE.COM` (written by the harness) before the game; it sleeps
  in `HLT` until the harness sets word 0000:04F0. The harness reads the absolute emulated time at
  an IRQ0 from the power-on WAV capture (22050 frames/s), counts IRQ0s up to `startirq` (default
  600, about 33 s emulated) and releases the gate there, so the game always starts at the same
  emulated instant.
* At the game's first INT 21h (DS = its PSP, AH = 30h) the BIOS tick counter is set to `tick0` and
  the midnight flag cleared.
* `srand8` is breakpointed throughout: a seed within 0x40 ticks of the BIOS counter is
  time-derived and is replaced by `timeseed` (and `TimerSeed` and `GSeed`, the globals the game
  keeps it in: a random world's seed is saved with the game); constant seeds are logged
  and compared. CRT `rand()` is never seeded, so it needs nothing.
* Input is injected only while the CPU is halted at a sync point: keys go straight into the BIOS
  keyboard ring (0040:001E..003D), the mouse goes through the DOS mouse driver (`mabs`/`mdown`/`mup`).

Result: two original runs of `demo.scn` (9 samples: config prompt, intro, self-running demo,
mouse move, click, keys) are byte-identical in every memory dump, VRAM dump and WAV interval,
both run sequentially and in parallel.

## Making two different executables comparable

The original and the rebuild are different programs: other segment addresses, another overlay
split, a few paragraphs more of code.  Four things had to be equalised or modelled before their
state could be compared; each was found as a "divergence" and traced to its cause.

* **Same heap addresses.**  `HGATE.COM` ends by staying resident (INT 27h), and for the smaller
  executable it keeps `max(need) - need` extra paragraphs (need = load image + minimum allocation
  from the EXE header).  Both programs then end at the same address, so the far heap that follows
  has the same segment numbers and the same free memory in both runs.  This is not cosmetic: the
  game reads words outside its arrays and acts on them.  `attact_updateEngaged` reads the two
  words before `GMapFlags` for an entity at x < 2, y = 0 (the far-heap block header, whose second
  word is a segment number) and from that decides whether the entity is "engaged", which costs it
  morale; `init_generateMap` reads the header of the block after `GMapCells` for the last map row.
  With equal segments these reads return the same values in both programs.
* **Zeroed free memory.**  Before it goes resident the gate clears conventional memory above
  itself, so heap bytes the game allocates and never writes are equal.
* **Sync on game events.**  The original spends longer in the overlay manager (about 750 EXE
  seeks against 130 in the first 160 ticks), so the rebuild reaches the same game event some ticks
  earlier.  Samples are therefore taken at game events: the Nth call of a routine (`call`, which
  for an overlaid function breaks on its resident overlay stub in either program), the Nth file
  call (`iocall`), the Nth write of a variable (`onwrite`).
* **The clock.**  The game is real-time: a turn passes every 91 ticks, buildings go up by a
  counter that runs every 2 ticks, the idle animation advances every 4, messages stay up for a
  number of ticks.  Two programs that do not take exactly the same time between two game events
  drift apart in all of that.  `tickjump N` moves the BIOS clock forward at an exact game event
  (after a jump longer than every interval, all of the game's time stamps have expired in both
  programs and its pacing restarts in step); `clock stop` holds the tick count the game sees, so
  that time moves only by `tickjump`.  While the clock is stopped and an awaited event does not
  come for 8 real ticks, the game is in a loop waiting for ticks; the harness then jumps the clock
  by 1000 ticks, which ends that wait at once.  Each such wait takes exactly one jump in either
  program; the number of jumps is recorded per sample and compared.  This applies to `call`,
  `iocall` and `keyread` waits (some menus look at the keyboard only once per tick).

`pair --noise [F]` runs A's executable a third time at F (default 0.93) of the CPU speed; whatever
differs between the two A runs at a sample is then reported as timing rather than as a failure.
(For the scenarios here it finds nothing: the original at 93% speed is identical to itself, which
is how a suspected "timing" difference in file order was shown to be real and traced to the
clock phase above.)
A scenario can ask for this itself with `set noise 0.93`.  `city` and `world4` do; in `city`, while a building goes up
in the view, the builders' sound effects (XMIDI pieces read from STRONG.DAT when the previous one
has ended) follow emulated real time, not the clock the harness holds, and which effect is read at
which turn changes with the CPU speed in the original itself.  The original at 93% speed makes
the same file calls there as the rebuild at full speed.

The sound does more than read files.  `audio_scheduleAmbient`, called from the main loop, picks
the next ambient sound with the game's random generator (`rand8`) whenever the previous one has
ended, so every sound end moves the generator the whole game draws from, at a moment that real
time decides.  Usually nothing visible depends on the next few numbers before a turn reseeds the
generator.  In an arena battle everything does: the original at 93% speed then differs from
itself in dozens of game items.  (Ctrl-S does not help: it mutes the effects but leaves the
scheduler drawing a number on every pass of the main loop.)  The `debug` scenario therefore sets
the game up without sound at the first prompt (SPACE, 6), which also runs the setup code.

## Scenarios

| scenario | what it covers | samples |
|---|---|---|
| `demo` | configuration prompt, intro animations, the self-running demo with mouse move and click, leaving it | 9 |
| `demo_long` | 175 agent steps of the demo without input; it stops there because from about step 200 on the demo's course depends on the CPU speed in the original itself (sound, see above) | 7 |
| `play` | new game on "First City": menus, copy protection prompt, leader selection, scrolling, clicks, 8 turns | 11 |
| `play_long` | new game on "World 1", hostile: map view, recruit/train/build orders, 40 turns, Save Game (the save file is compared) | 15 |
| `load` | Load Game (second save), 30 turns of an advanced game with its messages and map battles, Quit Game | 10 |
| `load2` | the same with the fifth save | 10 |
| `stepped` | the second save with sound off, 20 turns with the clock stepped one tick at a time (`step`): units march and fight as in real time, in step between the two programs | 10 |
| `conquest` | the fifth save with sound off: the three enemy keeps left, each already held by the player's units, taken in play (the view moved onto the keep with the cursor keys, F6, Demolish); the stronghold check that follows destroys each with its notice and scrolling picture (Enter, Done), and the last brings the final wave, 58 leaders; the game, saved paused, is resumed (P) and the wave followed for ten stepped turns | 25 |
| `wave300` | `conquest` continued for 300 stepped turns of the final wave, sampled every 20: the wave's leaders march and fight, the player's gold is spent down by upkeep (2.35 to 1.30 million), no stronghold falls on either side | 38 |
| `menus` | the main menu: Message Delay (down to 0, up, test), Great Achievements, Save Game over a slot, Delete Game (Yes and No), Load Game, Quit | 15 |
| `world2` .. `world5` | the other four worlds, each with a leader created in the game (fighter, thief, cleric, elf; lawful, chaotic, neutral), orders and 40 to 120 turns; `world2` also opens the leader's sheet and the help pages, `world3` places its leader by a click on the overview map | 8 to 16 |
| `random` | a random world with custom hostility settings and a dwarf leader, 60 turns | 10 |
| `sheets` | the First City: a leader's sheet from the name list, Census, Property, Total Census, All Property with their sub-lists, Help, Auto-build, Next Leader | 31 |
| `city` | the First City: the dialogs of the four land panels (F5 to F8), placing a building, the dialogs of two clicks in the 3-D view, orders for three leaders, 30 turns while the building goes up (`set noise`, see below) | 24 |
| `agent` | the First City: a click on a unit in the 3-D view (the unit menu with the advisor's report), its Ready / Home buttons (the click meant for Unassigned at x=150 lands on Home's edge), Unassigned after Home (the base cleared), Home again, help, the leader's sheet from there | 19 |
| `debug` | `STRONG.EXE debug`, set up without sound at the first prompt (the setup code), Message Delay 0, the First City: the debug keys turn Ular's units into mage and skeleton (Alt-C) and spawn ten units per leader (Alt-J), and the arena runs 150 steps with battle rounds, spells and damage; stone (Alt-Y), defeat (Alt-Z), seed, level cheat, verbose mode, cell dither, building cyclers, destroy latches, the promotion and castle screens | 29 |
| `drain` | the same set-up; Ular's fighter unit against a wight unit (their kinds set one short with `pokefar`, then Alt-C), 360 arena steps: melee strikes, three energy drains (a level lost), two of the fighter's troops killed (`countwrite` on both units' troop counts) | 20 |
| `win` | `STRONG.EXE debug`, world 2 with a leader created in the game: Alt-K seven times, each followed by the stronghold check: every enemy stronghold destroyed with its notice and picture, the second wave spawned and destroyed, "You have defeated all enemies." | 39 |
| `finalboss` | `STRONG.EXE debug`, the play of `conquest` (the fifth save's last three keeps taken, the final wave spawned), then Alt-K 58 times, each round stepped to its picture: every stronghold of the final wave destroyed in leader order, the last Mindark's ("Mindark stronghold destroyed. Congratulations, you have achieved your objective."), then "You have defeated all enemies.", the score entry and Great Achievements.  Each round ends with 40 steps for the fade: with fewer, the next Alt-K is lost in its input flush | 87 |
| `lose` | the `debug` set-up: four enemy strongholds destroyed (Alt-K), the second wave, then the player's own stronghold (Alt-G): the defeat picture, "Game over", the score entry, Great Achievements and the main menu | 39 |
| `strongfall` | strongholds destroyed by the ordinary rule instead of the destroy latches (units of the other side on the square, none of its own fighting there, the building no longer a stronghold), the state made with Alt-C (unit kinds, and so sides) and Alt-B (building type): the player's leader Sade loses hers (notice, defeat picture), then the griffon leader's falls to units of the player's side (notice, Ular promoted to Count), and a turn passes.  `set noise`: the long scroll loads resources in real time | 27 |
| `turnundead` | the `drain` set-up with a cleric unit against a skeleton unit: turning undead, the cure spells | 20 |
| `breath` | the same with a mage unit against a red dragon: its breath and the resistance to it | 20 |
| `controls` | the debug set-up: the pause key twice, Alt-J in the main view, the tree and excavate menus of a square where a party stands, and a unit-order region drawn with A, the cursor keys and Enter, two turns | 20 |
| `place` | the debug set-up: the land panel of an empty square by the water, Change Building (two Enters: the first is taken while the button is redrawn, in the original too), the N/S bridge refused, the E/W wall, the list's second page, an N/S gate placed and paid, two turns | 23 |
| `mouse` | the debug set-up: clicks on the overview map, the unit-count slider, the overview's scroll bar, A and Esc (battle mode), the map window in battle mode, the scroll bar again, a turn | 14 |
| `panels` | the debug set-up after Alt-J: Information on the panels of a farm, dwarven homes, marketplaces, a dwarf keep, a cleric keep and leatherworks, Change Party on a marketplace, an upgrade, a turn | 39 |
| `land` | the debug set-up after Alt-J: Excavate (a mineral search) and Claim on trees where a party stands, the panel of open water, a turn | 18 |
| `spells` | as `breath`, with the mage unit's level set to 10 (`pokefar`): the spells of that level and the dragon's saving throws against them | 20 |
| `loadmouse` | the second save picked by a mouse click on its row of the Load Game list, Yes (two Enters: the first is taken while the row is redrawn, in the original too), Begin Play, the next leader, two turns | 7 |
| `keep` | the debug set-up, the view moved to the griffons' keep (68,13): the panels of the land beside it and of the keep ("Keep (50/50): Held by griffon.", the homed-unit check), a turn | 12 |
| `capture` | the debug set-up: the griffon units moved off their keep and Ular's fighter unit onto it (`pokefar`; the panel offers nothing where a computer-run unit stands), Demolish on the keep's panel (the stronghold taken: experience and gold), a turn ("Keep is demolished.") | 11 |
| `outpost` | as `place` to the building list, its third page, Outpost: refused with the rank the next outpost needs ("Next outpost available at rank Marquis."), Done, a turn | 17 |
| `bridge` | as `place` to the building list, its second page, the E/W bridge: it passes the bridge's water checks and is placed and paid for, a turn | 16 |
| `suspend` | `bridge`'s E/W bridge placed, then its site's panel: Suspend and Suspend again at "... permanently suspended. Are you sure?" (the site's record removed), a turn | 19 |
| `veteran` | as `agent` to the unit menu, with the dwarf unit set to level 12 first (`pokefar`): its stats read "12th lv rn C", the rank letter of a demi-human past its cap | 4 |
| `offscreen` | `drain`'s set-up with the view moved three screens east, then the archer unit at Ular's home made a wight (`pokefar`): eight turns resolve its fight with the fighter unit on the map, not in the arena (hits, weapons worn, saving throws, units destroyed) | 17 |
| `placelater` | `world2`'s new world: borin made, Continue at "Place borin here.", the view moved with "Place borin." at each spot the stronghold may go, then the leader menu places borin at (80,32).  One Enter to place: a second one is read while the placement runs, at a point that depends on speed (it diverged that way, and matched with stops at each step) | 11 |
| `repair` | the debug set-up: one of Thax's buildings made the repair building, another damaged, the season clock set two steps before spring (`pokefar`, `poke`); the 15th turn counts the repair building, then `GTimeHi` set: the next turn brings spring and repairs the building | 12 |
| `promote` | the debug set-up: Alt-P promotes Ular title by title (three Alt-P / Enter pairs per promotion screen, clock held); before the last, the four rival leaders made inactive (`pokefar GLeaderSheets[i]`), so the final title wins: the Emperor screen, "Emperor Ular" in the Great Achievements, the score stored, play continuing | 20 |
| `spores` | the debug set-up: a far computer-run unit made a blast spore, 20 of the player's units diseased (`pokefar`); ten turns: units succumb to blast spore disease (1 in 40 each turn, no level-6 healer to cure them) and blast spore units rise in their place | 17 |
| `march` | the debug set-up: the skeleton leader (25 units at its stronghold) marked as warned (`pokefar GLeaderSheets[3]`); when the leaders' AI runs (every 10th turn) it sends ten units towards the nearest enemy leader's stronghold | 15 |
| `region` | the debug set-up: A (battle mode, "Define region to command fighters loyal to Ular."), the first corner moved with the cursor keys and fixed with Enter, the second dragged over Ular's units ("10 fighter units ... found"), H: "10 fighter units homed." | 10 |
| `phoenix` | as `spells`, against a lesser phoenix: of all kinds the one that leaves a level-10 mage only the lightning bolt and magic missile, so the bolt is cast (its jagged line drawn) | 20 |
| `masscharm` | as `spells`, a level-18 mage against a level-7 purple worm (the kind that leaves it the fewest spells): mass charm is cast and goes on to further targets within its level budget | 20 |
| `medusa` | as `spells`, a dwarf unit against a medusa unit: the gaze that turns a dwarf facing her to stone | 20 |
| `paralysis` | as `spells`; after the first stretch a mage's arena agent is marked paralyzed (`poke Agnts`); on a later step it shakes it off ("... is no longer paralyzed.", the unit's troop count restored) | 21 |
| `compass` | the set-up of `agent`; a click on the compass button by Pause opens the movement menu, then clicks on its north and west arrows move and turn the view (a click counts only on the art's hot colours) | 6 |
| `sheetmap` | the set-up of `sheets`; Census, then All Levels (Ular's units on the big map), and a click on a spot of the map moves the view there (68,28).  The clock runs while the census table and the message under the map wait out their delays | 8 |
| `rebridge` | as `bridge` to the E/w bridge placed at (50,48); the cell made to hold the rival's N/S bridge (unit 325, flag 4: it drained water) and the construction record marked done (`pokefar GUnitGrid`, `poke GRecords`); in the second turn the new bridge replaces the old: the drained water floods back, then is drained again | 18 |
| `arena` | the set-up of `repair`; Thax's building at (76,47) made an arena (`pokefar GUnits`), its land panel (F7) and Information: "Arena: Costs 25 gold. Enhances training by 20%. Salvage value 1667 gold." | 8 |
| `walls` | the set-up of `repair`; cells (73..77, 44..49) made to hold the N/S wall (`pokefar GUnitGrid`), the view redrawn one step west and back: the walls' edges drawn as shaded vertical strips, the front row's clearing the grid columns behind them | 8 |
| `attract` | the set-up of `mouse`; clicks on Neeva's and Thax's triangles and at the end of the unit-count slider attract every unit of theirs free to come ("Attracting 1 of a possible 1 clerical unit to this location."); the nearest such units are ordered to the square; two turns | 12 |
| `standoff` | as `spores`, with entities 20..39 marked as never having moved (target 0xff); when a battle off the view leaves the winners nobody they can harm, their best unit moves one square away, in the first open direction from a random start.  The count of waits a clock jump ends varies with speed (`set noise`) | 17 |
| `demoend` | the self-running demo, untouched, to its closing backdrop screen (captions in the demo's font) and the start of the next round.  The demo runs against the clock: its arena's agents and the random generator differ with speed in the original too (25 such items, excused by `set noise`); the screen, the UI and the sound compare | 4 |
| `himem` | as `agent` to the unit menu, with DOSBox offering XMS and EMS (`set xms true`, `set ems true`; every other scenario runs without): the game copies its data file into them at start and reads from there | 4 |
| `toad` | as `spells`, a dwarf unit against a giant toad unit, with Ular's fourth stat set to 0 (`pokefar GLeaderSheets[0]`): the roll before an ordinary attack fails, and the toad pulls dwarves in with its tongue | 20 |
| `forcearena` | as `spells`, then functions the game never calls, called with `invoke` in the battle: the plural suffix and a slot's class names, the mage unit split in two, an agent's ground row, spot test and action reset, the agent selection walk and the crosshair, and the build module's view redraws | 15 |
| `forceview` | as `agent` to its start, then functions the game never calls, called with `invoke` in the First City's main view, in groups, each from one stop at `agnt_drawCursorFrame` (entered once a tick; `attact_tickDelta` is entered a number of times a tick that depends on timers set apart by the two programs' load times): the configuration reader, file test and file-name character test, the heap's long copy, the demi-human level caps and attack ranks (for Thax at 13 and Domac at 11, poked and put back inside the stop), a building near a square, a free cell around one, a resource feature's type, a word swap, a land test, a party's farthest unit, the blit module's dithered fill and clipped graphic, the stash file's position and size, an unloaded record stored, a sound rate, a graphic cut from the screen, the unit split, the save-directory prompt (given keys queued with `type`), and a map cell test |
| `grab` | `STRONG.EXE grab`, the developers' pass that rebuilds STRONG.DAT from the picture files; without them it stops at "File read error mouse03.lbm" | 2 |
| `grabfull` | `STRONG.EXE grab` with stand-in input files (`python scripts/make_grab_assets.py` writes them to `tmp/grabassets`; `set assets` copies them onto the drive): 365 pictures (tiles of colour, with the frame-step markers of a sprite sheet in every fourth column; the font sheets with glyph boxes marked as the font cutter expects; uncompressed and ByteRun1 PBM and bit-plane ILBM in turn), 104 sounds, 42 songs, two animations, the text, sound-driver and saved-game files stored under a literal name.  The pass reads all 547 and writes a 13.4 MB STRONG.DAT, byte for byte the same from both programs.  It runs on the clock, so the samples are where it enters its steps (`call`), not at given ticks; at the sprite step `invoke` adds a record (`stshStoreBlock`), cuts a font (`stshProcessFont`) and lists the free heap blocks (`heapValidateAll`, a key after each) | 6 |
| `setup_pc`, `setup_adlib`, `setup_roland` | the sound setup at the first prompt (PC speaker; Adlib; Roland music with Sound Blaster effects and the IRQ question), GAME.CFG written, that card's drivers loaded, 20 demo steps | 3 to 6 |
| `setup_sbpro1`, `setup_sbpro2`, `setup_gold` | the same for Sound Blaster Pro type 1 and 2 and Adlib Gold, each on the matching emulated card (`set sbtype`, `set oplmode`) | 3 to 4 |
| `setup_pas`, `setup_pas16` | Pro Audio Spectrum Plus and 16, which the emulator lacks: GAME.CFG written; the Plus driver reports "Cannot find sound card." and the game returns to DOS; the 16's probe stops the emulated machine, so that run ends just before it (file call 400) | 2 |
| `stashdump` | the debug key Alt-M: the resource cache list printed from both ends (record and data addresses lie in the far heap, at the same addresses in both programs), then 10 agent steps | 10 |

Sample counts are approximate where a scenario is regenerated.  `demo`, `demo_long`, `play`,
`play_long`, `load` and `load2` are written by hand; the others come from one generator script
that is not part of the repository (the `.scn` files are the source).

Coverage is measured three ways:

* `python scripts/ovl_coverage.py SUITE_DIR...` lists, from the file traces of the rebuild's
  runs, which overlay modules were loaded in which scenario.  With the scenarios above all 50
  are loaded.
* `count ROUTINE...` in a scenario counts the entries of chosen routines; the counts are stored
  with every sample and compared between the two programs.  The battle and spell routines are
  counted in `debug`, `drain`, `demo_long`, `load`, `load2`, `play_long`, the worlds and
  `random`; the stronghold, end-of-game and wave routines in `win` and `lose`.
* `countwrite NAME [OFS]` counts the writes to one byte, stored like the entry counts.  A
  routine called inside its own overlay module has no stub `count` could break on (the arena's
  kills: `fight_applyDamage` -> `fight_killAgent`), so `debug` and `drain` count the writes to
  the fighting units' troop counts instead: one per unit lost or regained.
* `python scripts/fncover.py build | run | report` measures which C functions the scenarios
  execute.  The emulator has 16 code breakpoints, so the coverage build marks the functions
  itself: a staged copy of the tree (`tmp/cover/src`) gets `char coverMark_ = (CoverBits[N] =
  1);` as the first declaration of every function, the scenarios run on that build alone, and
  the bytes of `CoverBits` in the memory dumps say what ran.  `run` keeps, per scenario, the
  names of the functions that ran (`tmp/cover/hits/<scenario>.txt`) and deletes the run;
  `report` sums them up (`tmp/cover/report.txt`, `uncovered.tsv`).  On 2026-12-20, with the 69
  scenarios above: all 711 C functions (assembly routines are not marked).  The functions the
  game never calls (no call, no pointer; every function's calls match the original's, so the
  original never calls them either) and `stats_splitUnit`, unreachable (no item of the unit menu
  carries its code, 3), are called with `invoke` in `forcearena`, `forceview` and `grabfull`, and
  so are `heapMemmove`, the copy when `heapRealloc` cannot grow a block in place (its growing
  blocks are the eight rotating `fmVsprintf` strings and the capitalised-name buffer, and no
  scenario has a used block behind one that must grow), and `input_folder_name`, the prompt for
  a save directory on a read-only drive.  The developers' `grab` pass and the loaders of loose
  picture, font, sound and song files it reads run in `grabfull` on stand-in files
  (`scripts/make_grab_assets.py`); `heapValidateAll`, the heap check, which prints the heap's
  addresses, runs there too, where the two programs' heaps lie at the same segments.

## Scenario language (`scripts/scenarios/*.scn`)

One op per line, `#` comments. Ticks are BIOS ticks (18.2 Hz emulated time).

| op | meaning |
|---|---|
| `set KEY VALUE` | `cycles`, `args` (game command line), `sbtype` and `oplmode` (the emulated sound card, default `sb16` and `opl2`), `xms` and `ems` (`true`: DOSBox offers that memory, default `false`), `tick0`, `timeseed`, `turbo`, `startirq`, `timeout` (s of host time per wait), `mouse_xscale` (2: the game sets the driver's x range to 0..639); `assets DIR` (a directory under the repository copied onto the run's drive, over the game's files); `noise F` (0 = off): run the original a third time at F of the CPU speed, as `pair --noise` does, for a scenario whose course depends on emulated real time |
| `ticks N` | run N BIOS ticks |
| `key NAME...` | push keys (`enter`, `esc`, `space`, `f1`.., arrows, single characters) |
| `type TEXT` | push the characters of TEXT |
| `keyread [N] [MAXTICKS]` | run until the game consumed N keys (BIOS ring head moved) |
| `mouse X Y` | move the pointer to game coordinates (320x200) |
| `down` / `up` | left button |
| `click X Y [HOLD]` | move, 1 tick, press, HOLD ticks (default 2), release |
| `call ROUTINE [N] [MAXTICKS]` | run until ROUTINE was entered N times; ROUTINE is a function name (resolved per exe: audit tables / map file), `int:XX` (current handler of vector XX) or `@LINEAR` |
| `until GLOBAL OP VALUE [MAXTICKS]` | run until the 16-bit global satisfies `==`, `!=`, `>=`, `<=` (tested at every BIOS tick) |
| `iocall N [MAXTICKS]` | run until the game's Nth DOS file call (needs `set iotrace 1`) |
| `onwrite GLOBAL [N] [MAXTICKS]` | run until the Nth write of the global's first byte (e.g. `GDailyTimeCounter`, stamped at the end of every turn) |
| `countwrite NAME [OFS]` | from here on count the writes to one byte: the global NAME, or with OFS the byte at OFS in the block the far pointer variable NAME points to; stored with the entry counts |
| `tickjump N` | add N to the BIOS tick count |
| `step N [ROUTINE] [stop:NAME]...` | with the clock stopped, N times: move the clock one tick and run to the next entry of ROUTINE (default `agnt_drawCursorFrame`, entered once per main-view pass) or of `draw_pollConfirm` (once per poll of a message's wait); the game then runs as in real time, tick by tick, at the same game points in both programs.  Another wait (a picture loading, a fade) gets its tick after 150 emulator ticks without either (fewer let a tick land inside a slow pass, a turn of 58 leaders' AI, at different points in the two programs), counted in the log.  `stop:NAME` ends the steps at an entry of NAME |
| `invoke ROUTINE [ARG...] [key:NAME] [load:LOADER[:A,B]] [=al\|=ax\|=str]` | call ROUTINE, a function the game never calls, from where the last `call` stopped (an overlay entry stub): through ROUTINE's own entry stub when it has one, else in its module, which must be in memory (the module's stub segment header, word 10h, names the segment it is loaded at).  The stopped stub becomes for one pass a far jump to a trampoline in the unused vectors 80h-8Fh that saves the registers, pushes the arguments, calls ROUTINE and goes on where the stub led; if the overlay manager swaps the stub's module meanwhile, the stub's offset is put back, and the trampoline goes on straight into the module, or, when the module is out, through the stub, whose second pass (after INT 3Fh) is then not an entry seen by `call` or `count`.  Arguments: numbers (one word), `far:NAME[i][+OFS]` (the far pointer stored in NAME), `ptr:NAME[+OFS]` (NAME's own address), `str:TEXT` and `buf:HEX` (placed in scratch memory in vectors B0h-EFh); `key:NAME` keeps a key in the BIOS buffer while ROUTINE runs; `load:LOADER[:A,B]` first calls LOADER (arguments written as for ROUTINE), a routine of ROUTINE's module with an entry stub, so that the module is loaded, and takes its segment from the stub header at run time.  The trampoline opens a BP frame, as the overlay manager walks BP frames to find return addresses into modules it moves.  An `invoke` right after another (only harness ops such as `sample` or `pokefar` between) goes on from the first one's trampoline, with no game code run between the calls.  With `=al`/`=ax`/`=str` the result, and `str:`/`buf:` arguments as the call left them, are stored with the entry counts (`invoke N ROUTINE`), and compared |
| `pokefar NAME OFS VALUE` | store one byte at OFS in the block the far pointer variable NAME points to: a state the game's keys cannot reach, set the same way in both programs; `NAME[i]` follows the i-th far pointer of an array of them (a leader's sheet in `GLeaderSheets`) |
| `poke NAME OFS VALUE` | store one byte at OFS from the variable NAME itself (a turn counter moved on), the same way in both programs |
| `clock stop` / `clock run` | hold / release the tick count the game sees (see above) |
| `clock jump N` | the size of the jump that ends a timer wait while the clock is stopped (default 1000 ticks, eleven turns); an arena battle waits before each step of its agents, so a scenario sets 2 for a fight and 1000 again afterwards |
| `clock stall N` | how many real ticks without the awaited event are taken for a timer wait (default 8); a computation longer than that would get its jump in the middle, at a place that depends on the CPU speed |
| `count ROUTINE...` | from here on count the entries of these routines (at most 12; overlaid ones are counted at their entry stub, i.e. calls from other modules); the counts are stored with every sample and compared |
| `sample [LABEL]` | take a sample |

MAXTICKS defaults to 1080 (one minute); 0 means unlimited. An exact wait (`call`, `iocall`,
`onwrite`) that does not complete stops the run (`status` in run.json); the comparison then
reports DIVERGED and the reason.  Samples taken after `ticks`/`keyread`/`until` are only as exact
as a tick; use them where the game is idle (menus).

Rules the scenarios follow (each was learned from a false divergence):

* In the main view the game is never idle (agents, the cross-blit queue and the random generator
  move between ticks), so a sample there is taken at an exact sync, `call draw_waitForInput 1 600`,
  never after `ticks N`.  Inside a menu or dialog `ticks N` + `sample` is fine; a dialog over the
  3-D view needs about 40 ticks to finish drawing at 20000 cycles.
* The view's redraw can take more than 10 ticks; a click is preceded by `ticks 12` and holds the
  button for 12 ticks (`click X Y 12`), or the game does not see it.
* After a mouse click the input loop may be entered once more in one program than in the other
  (the press is latched by the driver's callback and delivered at the next poll), so keys that
  follow a click in the main view are synchronised by `keyread` + `ticks`, not by counting
  entries of `draw_waitForInput`; the next exact sync is the end of the turn.
* After `tickjump 2000` a turn runs: wait for it (`onwrite GDailyTimeCounter 1 900`) before the
  next input.
* A game's main view is reached by exact syncs, `call ui_drawLeaderPanel 1 4000` then
  `call palette_loadSeasonPalette 1 400`, not by `until GGameState == 8`: `until` is tested once per
  tick, and the SDL3 port (doc/sdl3_port.md), whose ticks are counted in routine entries, stopped
  a few agent steps away from DOS.

## What is compared

Every item is compared per sample; for each category the report gives the first diverging sample,
the item (symbol and field/offset), both values, the original address, and the per-sample count of
diverging items.

* **game** - every `audit/state_map.tsv` row plus the DGROUP BSS rows of `audit/dgroup_data.csv`
  above 2410:8900 that state_map lacks, plus state the original keeps in its code segment
  (gameasm vectors and XMS/EMS move structures, `rand8` output and state at 1000:06F2..06F7).
  Pointer-reachable heap: the Borland far heap is walked from `__first` (found through farmalloc's
  `mov dx,cs:[__first]`); used blocks are compared by contents, free blocks by size; each block is
  named after the global that points at it. Typed tables (`HEAP_TABLES`, currently `GUnits` x
  `GUnitCount`, 9-byte records) are compared field by field. The srand8 seed sequence is compared.
* **ui** - UI globals (mouse, cursor, menus, blit rects, text cursor...; `UI_RE`), mouse driver
  position/buttons (`mstate`), BDA video mode, shift state and keyboard ring pointers.
* **video** - BIOS mode, text screen, and VRAM as rendered pixels: each byte of the first 256 KB is
  looked up in the VGA DAC palette (mode 13h chain-4 is decoded from DOSBox's planar layout) and
  compared as RGB; the report gives page/x/y, both indices and colours and the number of differing
  bytes, and the palette separately.
* **audio** - audio driver globals (`AUDIO_RE`: AIL handles, sound buffers, gameasm audio vector)
  and the mixer output: a WAV per sample interval (wavstop/wavstart at each sample), compared
  frame by frame (first differing frame and time, frame counts, RMS).
* **music** - music driver globals (`MUSIC_RE`).
* **io** - with `set iotrace 1`, every DOS file call of the game (create/open/close/read/write/
  seek/delete with file name, sizes and positions; the overlay manager's reads of the EXE are left
  out) as one sequence over the run, and the files on the drive when the run ends (size and
  SHA-1; the first differing byte is reported).
* informational, never fail a comparison: **timing** (tick stamps; the blink phase
  `FlashToggle` and the three palette entries it drives; `BlitFrame`, the idle animation frame,
  with its 13x4 screen rectangle and the use order it gives its picture in the resource cache;
  `grec_t.buildTimer` within 4; mixer intervals whose level agrees within 15%), **runtime** (CRT,
  VROOMM, startup segments), **const** (string literals and other data that must never change),
  **driver** (the DIGPAK/MIDPAK images loaded from disk and their private state).

Every byte of the 14 far data segments and of DGROUP is compared: bytes that no audit row names
become `unnamed_SEG_OFS` rows.  A row whose name the rebuild does not have is located between its
nearest named neighbours when those lie exactly as far apart in the rebuild as in the original
(`between`; about 1640 rows).  113 rows remain unmatched, all C runtime or constants.

Normalisation: a 4-byte far pointer (or a 2-byte segment word) compares equal when both sides name
the same thing: `Symbol+offset` inside the image, `heap[i]+offset`, `dos[i]+offset` (DOS MCB
chain), `psp+offset`, `bios:XXX`, or pointers to equal C strings. Raw `DGROUP`/load/PSP segments
are recognised as such. The VROOMM overlay buffer (the first heap block of the original, size
`__ovrbuffer`) is runtime state and is taken out of the heap list, so heap indices line up with the
non-overlaid rebuild.

Symbol resolution: for the original, rows are at their audit address (image offset =
(seg-0x1000)*16+ofs; runtime linear = load segment*16 + image offset). For the rebuild, by name in
the TLINK map's "Publics by Value" (leading underscore stripped, case-insensitive), then by a
`_2410_XXXX` address tag in a public name, then by base symbol + delta for fields of a named array
or struct; code-segment state is anchored on the routine that owns it. Rows that resolve in only
one executable are not compared; they are counted per category in the report and listed in
`compare/unmatched.tsv`. Names the audit tables give to two addresses (`AMBIGUOUS`, e.g.
AudioHandles, DIGHandle, MusHandle, GWorkDir) are always reported unmatched rather than guessed.

The map-file path was validated with a synthetic map generated from the original's symbol tables:
the original run as "rebuild" against itself compares CLEAN apart from those ambiguous names.

## Known gaps

* Only the left mouse button is wired; `shot` uses the emulator's `bmp`, which is wrong in mode 13h
  (use the PNGs from `compare/`).
* The whole VRAM is compared; the CRTC start address (which page is visible) is not captured.
* DGROUP's stack is not compared, nor free heap blocks' contents. Stack space inside a used heap
  block (the sound driver's block holds its private stack) is compared like any other contents,
  so stale stack bytes can show up there against the rebuild. OPL/SB register files are covered
  only through the WAV.
* `until` reads a 16-bit value and is tested once per tick.
* The rebuild's heap must allocate blocks in the same order and sizes for block-by-block
  comparison to line up; a size difference is reported at the first block that differs.
* In the stash arena a lone byte that differs by the high byte of the distance between the two
  heaps is taken for half of a stale far pointer (the arena is reused without clearing).  With the
  padding above that distance is 0 and the rule is inert.
* Stronghold falls by play: `conquest` takes the fifth save's last three enemy keeps through the
  game's own controls; that brings the final wave instead of the end, and `wave300` plays it for
  300 turns in step between the two programs (`step`).  A loss by play was looked for the same
  way: neither those 300 turns nor 400 stepped turns of a new game in hostile world 4 (sound
  off) brought any attack on the player's keep; all 16 leaders of that world were alive at the end.  (A computer leader announces an attack
  only on a nearest enemy with 20 units or more, `intel_intelAttackingNotice`: a new game's
  player is too small to draw one, and a large one holds its square.)
  Of the five saves only the fifth has the final wave already in play with enemies left: 17
  keeps, defended by 11 to 62 units each (453 in all), against the player's 100 units.  The
  third save's three keeps are `conquest`; the first has no enemy left (the game already won).
  A win by promotion was tried from the second save (a lawful ruler at title 6, mean popularity
  48 of the 65 needed, 176 of 200 buildings): plots (10 gold, food 5, income 1) placed through the
  cell panels (F5-F8, Change Building, Farmland, Place) on every free cell where the player's units
  stood, 15 sites in all, the clock then stepped for 20 turns.  A site is built only while an idle
  unit of its party stands on it, and units roam: one building was finished in those 20 turns and
  the popularity did not move, against some 124 buildings and 17 points of popularity needed for
  the three promotions.
* The end of the game, the final boss included, is driven in debug mode (`STRONG.EXE debug`, whose
  only effect is the debug keys): `finalboss` (the final wave and Mindark's keep), `win`, `lose`
  and `promote`.
* What no scenario drives yet: a game won or lost through play alone, and the game with a Pro
  Audio Spectrum (the emulator has none).  The game's code has nothing particular to that card: `sfxInit` and `musInit` take the
  driver for the configured digit from a table (`pasfm.adv`, `pasopl.adv`, PAUDIO.COM among the
  others), load it from STRONG.DAT and call it through the same DIGPAK and MIDPAK interface as
  for every card; `setup_pas` runs that far, and from there on only the driver (the same bytes in
  both programs) differs from the Sound Blaster runs.  The rule that destroys a stronghold in play is driven
  by `strongfall` (with the state set by debug keys), and what follows a lost or won game by
  `lose` and `win` (every enemy stronghold destroyed) and `promote` (the final title reached with
  every rival gone, through Alt-P).  Reaching that state by play alone takes far too long: with the clock
  stopped units hardly move between turns (300 turns of each of the five saves: no stronghold
  lost), and with the clock running the second save played 527 turns with 33 attacks and none
  lost, while a real-time run stays in step between the two programs for a few hundred agent
  steps only (`demo_long`).  The player's own stronghold falls only at level 0 (with enemy units
  on its square), and its level drops only by decay, which skips buildings inside the player's
  territory and otherwise takes a level with chance 70 in 1500 a turn: some 170 turns with enemy
  units holding the square for the eight levels of a main castle.
  A win by play needs the final title: a promotion each turn the leaders' mean popularity
  reaches 52-79 (by title and difficulty) and they hold 50 promotable buildings per promotion
  already earned (`season_maybePromote`), and the final one wins for a lawful leader, or a
  neutral one with every rival gone.  A new game's lawful leader is still at title 1 after 40
  turns (`world2`, `world4`); in the First City (title 2, mean popularity 58 of 57 needed, 62
  of 100 buildings) 300 turns of the debug set-up added one building and popularity fell to 36
  by turn 200, so nothing was promoted. No shipped save is a promotion away from the end either: the first and
  fifth are already at the final title (9), the second at 6 (mean popularity 48 of the 65 its
  difficulty needs, 176 of the 200 promotable buildings; two more promotions would follow), and
  at 4 as `load` plays it (popularity 54 of 64).
* A name in `onwrite` and `countwrite` may be `@LINEAR` (a hex address), for diagnosis.  Every
  run also logs the DOS memory calls (48h/49h/4Ah) in `run.json` (`dosmem`, with `set iotrace
  1`); they are not compared.
* The C runtime grows the program's DOS block in 1 KB steps counted from its PSP, and DOS writes
  a free block's header (5 bytes) at every end.  The two programs are loaded at PSPs that are not
  a multiple of 1 KB apart, so these headers land in different places.  In a used heap block a
  header the game never wrote over (one side) against zeros (other side) is ignored, and so is
  the tail of one whose first bytes the game wrote the same in both: owner 0 and the size that
  follows, top of memory - segment - 1.  A header at a heap block's own paragraph keeps only its fifth byte (the
  heap writes its 4-byte block header over the rest): that byte, the free size's high byte (the
  free block then ran to the top of conventional memory), against what the game left in the
  other program, is ignored too.  For the same reason the MAPF_FLIPPED bit of the map's
  last row is not compared (`LAYOUT_DEPENDENT`): `init_generateMap` computes it from the row past
  GMapCells, whatever memory lies there (heap headers, other blocks, such DOS headers).
* `call` and `count` break on an overlaid routine's resident entry stub.  A stub entry that still
  holds `INT 3Fh` traps into the overlay manager, which loads the module, patches the entry to
  a far jump and runs it again; when that happens depends on what is in memory and differs
  between the two programs, so the trapping pass is not taken for an entry of the routine.
* `count` sees the calls that cross modules only: a routine called from its own overlay module
  has no stub to break on (`countwrite` on a byte the routine writes stands in for it).
* The first divergence of the original against an unfinished rebuild will often be in startup
  (a crash or missing symbols shows up as a stopped run or a large unmatched count).
