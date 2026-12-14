

## The writer: a stride-4 segment fill, and a large-model pointer pitfall

`bplogl` (log-only write watch) on `089A5`/`089A9`/`089AD`/`089B1` caught the writer in normal time:

```
BPLOG MEMWRITE hit: phys=000089A5 val=00004E65 len=2 eip=0003191A cs=313A ip=057A ret=FF99AAAC
BPLOG MEMWRITE hit: phys=000089A9 val=00004E65 len=2 eip=0003191A cs=313A ip=057A ret=FF99AAAC
BPLOG MEMWRITE hit: phys=000089AD val=00004E65 len=2 eip=0003191A cs=313A ip=057A ret=FF99AAAC
BPLOG MEMWRITE hit: phys=000089B1 val=00004E65 len=2 eip=0003191A cs=313A ip=057A ret=FF99AAAC
```

Watching sixteen consecutive bytes showed hits only at 4-byte spacing, twice each: a loop stores the
*segment* word `0x4E65` (the stash-index buffer's segment) into a `far_t` array at stride 4, with the
first segment at linear `0x89A5` (base `0x89A3` = `0823:0773`).

The loop keeps going: after the crash the same data is at `0x313A0` too - it overwrites **its own**
overlay code, which is why execution runs wild.  So the destination pointer is wild and the count is
large (the sweep covers at least `0x89A3..0x318C0`, ~168 KB), not a table the game owns.

The decompiled code contains a systematic defect that produces exactly this kind of wild pointer.  In the
large model (`-ml`) plain `T *` is a **far** pointer, so an integer-to-pointer cast

```c
*(uint16_t *)((int)expr) = value;      /* 266 such sites in src/decompiled */
```

is compiled as a far dereference whose segment is the *sign extension* of the integer:

```
   0B11 mov  ax,[bp+6] / shl ax,2 / add ax,0xaa2
   0B1A cdq
   0B1B mov  bx,ax
   0B1D mov  es,dx          <-- ES = 0 (or 0xFFFF), not DS
   0B1F cmp  word ptr es:[bx],0x7fff
```

(`stshFilesize`, `O17_SEG+0x0B0D`).  Every one of those 266 sites therefore reads or writes
`0000:xxxx` / `FFFF:xxxx` instead of the intended DGROUP location.  Where the original used a *near*
pointer (`*(uint16_t near *)...`) this tree used a plain one.

That is a separate, mechanical fix from the writer's identity: the 266 sites must be audited and the
DGROUP-resident ones given `near` casts.  `stshFilesize` is the first concrete example - it indexes
`StshNames`/`StshSizes` through `(int)retStorage * 4` and dereferences the result with `es:[bx]`.

## Corrected: the overlay build resets the machine, it does not exit

After the LbmBigcomp50x42 fix the overlay build no longer runs away and no longer leaves a `retf` to
segment 0, but it does not exit either: `cslog` ends with a CPU reset.

```
800612  CS 3B27 -> F0A0   lin 3B473   CS:3B27 EIP:0203   bytes 57 8B 7E 06
800613  CS F0A0 -> FFFF   lin 11100D  CS:F0A0 EIP:2060D  bytes 9A 00 00 FF
800614  CS FFFF -> F000   lin FFFF0   CS:FFFF EIP:0000   bytes EA 5B E0 00
800615+ CS F000 <-> C000   INT 10h video-BIOS loop (the machine is back in ROM)
```

Two things stand out:

* the transfer at `F0A0:2060D` has `EIP = 0x2060D` - beyond 16 bits, so the CPU was in unreal mode
  (A20 on) and took a 32-bit far transfer to a nonsense address;
* `CS FFFF -> F000` at `FFFF:0000` with `ljmp 0000:E05B` is the reset vector, i.e. a triple fault /
  reset, which is why the earlier probe saw `DS=0000 SS=0000 CS=F000` and the emulator in text mode -
  that is the BIOS after a reset, not a DOS terminate.

No `__EXIT` (`0000:0340`), `_EXIT` (`0000:0331`), `stExit` (`13E0:0000`), `INT 20h` or `INT 21h
AH=4Ch` is reached, so there is no exit path to fix: the program dies by a wild far transfer that
escalates to a reset.

Next: catch the transfer into `F0A0:2060D`.  `bplog` on the instruction address that performs it (the
last in-game instruction before the reset, at `CS=3B27 EIP=0x0203`) plus a `tracerange` of that
overlay's code will show whether it is another misaligned entry (as with `read`) or a far call through
a pointer built from an integer.

## The reset chain, instruction by instruction

The instrumented emulator reports the exception that escalates to the reset:

```
LOG: UD#1 CS=9E8B CSbase=9e8b0 EIP=4cc6 bytes=ffffffffffffffff ...
LOG: UD#2 CS=4E5F CSbase=4e5f0 EIP=39 bytes=08094e630e4e6300164e600001344c05
LOG: CPU_Exception: Exception 6 already in progress, triggering double fault instead
```

and `cslog` shows what put the CPU there:

```
422038  CS 0823 -> 9E8B  caused by lin 0C5AC  CS:0823 EIP:437C  bytes CB 55 8B EC
422039  CS 9E8B -> 4E5F  caused by lin A3576  CS:9E8B EIP:4CC6  bytes FF FF FF FF
```

So the sequence is:

1. a `retf` at `0823:437C` (image offset `0x437C`) pops **segment 0x9E8B** as its return segment;
2. execution continues at `9E8B:4CC6`, i.e. linear `0xA3576` - above video RAM, in `0xFF` fill - which is
   an invalid opcode (#UD, exception 6);
3. exception 6 while exception 6 is already being handled -> double fault -> triple fault -> reset to
   `FFFF:0000`.

The `retf` is the epilogue of the map generator in `O09_SEG` (map segment `0x33CC`, module `O09.C`):

```
4361 inc si / cmp si,0x92 / jae ...     ; the 146 x 58 terrain loop
4350 mov bx,[0x89c3]                     ; GUnitGrid - only the OFFSET is loaded
4354 add bx,ax / ... / mov word ptr es:[bx],0
4374 nop / push cs / call 0x59f6
4379 pop di / pop si / leave / retf
```

`0x9E8B` is a terrain/tile value, so the frame was smashed by the loop's own writes: the grid store uses
`es:[bx]` with `bx` taken from `[0x89c3]` (the low word of the `GUnitGrid` far pointer) and relies on `ES`
having been set elsewhere.  If `ES` is left at a wrong value - or the index runs past the grid - the
writes land in the stack frame, replacing the saved return address, and `leave`/`retf` then return to a
tile value.

Next: disassemble the map generator from its real entry, confirm where `ES` is loaded for the
`GUnitGrid` stores (the segment half is at `[0x89c5]`), and check the loop bounds against the grid's
declared `short[148][60]`.

## The terrain loop runs without its prologue

Three measurements on the overlay build, all reproducible:

**1. `[bp-0xAA]` belongs to a separate function.**  A linear sweep 0x3651..0x437C suggested a 0x66-byte
frame reading locals at `[bp-0xAA]`, which would be 68 bytes below the frame.  Listing every prologue in
`O09_SEG` shows that is wrong: 0x3651 is `enter 0x66,0`, and `0x3BD4` is a *different* function with
`enter 0xAA,0` whose epilogue is the `push cs / call 0x59f6 / pop di / pop si / leave / retf` at
0x4374..0x437C.  So the accesses are in-frame and the linear sweep was simply crossing function
boundaries (the return `retf` of 0x3651 is not where the sweep assumed).

**2. `bplog` records can be evicted.**  `bplog` is a 16384-record ring, and the terrain loop executes
146 x 58 x 3 = ~25k of the armed sites per pass, so a one-shot record (the function's entry) is pushed
out before the dump.  A "site never fired" conclusion cannot be drawn from a `bplog` dump when the
armed sites are hot; use `tracerange` for single occurrences, or dump early.

**3. The prologue really never executes.**  With `tracerange BE00 BE60` (just the prologue of the
function at image 0x3BD4) and a 13-second window that certainly covers the map generation, the trace
records **0 instructions**, while `bplog` at 0x4110 (linear 0xC340) fires thousands of times and
`cslog` shows the reset.  A peek of the same window proves the bytes are intact:

```
0BE04  file  c8 aa 00 00 56 57 c6 46 ef 00 c7 46 f2 00 00 eb
       ram   c8 aa 00 00 56 57 c6 46 ef 00 c7 46 f2 00 00 eb     (enter 0xAA,0 / push si / push di)
```

So the `enter` is present but control never reaches 0x3BD4: the terrain code is entered in the middle of
its own body.  Consequently `BP` is never initialised by this function, and the epilogue's `leave`
(`mov sp,bp; pop bp`) restores `SP` from the caller's stale `BP`:

```
loop    0823:4110  ss:sp=2978:0F74   (SP constant over the whole loop)
epi     0823:4374  ss:sp=2978:0F74
retf    0823:437C  ss:sp=2978:AE7C   -> BP was 0xAE7A
                     [sp]=4CC6  [sp+2]=9E8B
```

`leave` moves `SP` from 0x0F7E to 0xAE7A (a 0x9F00 jump), `retf` pops `4CC6:9E8B`, execution lands in
`0xFF` fill, the invalid opcode raises exception 6 twice -> double fault -> reset.  That is the whole
chain from `retf` to `FFFF:0000`.

**4. One candidate ruled out.**  The `mov dx,0xB81` at 0x430B is not a hard-coded literal: 0xB81 is the
link paragraph of `GLOB35_DATA` (image 0x0B810), and the immediate at image offset 0x430C **is** in the
MZ relocation table (relocated words nearby: 0x430C, 0x431F, 0x432E), so DOS patches it to 0x13A4 at
load and the `es:[bx+0xd]` read addresses the right segment.

Next: find the dynamic transfer into the terrain body.  There is no `call`/`jmp` in the image aimed at
0x4104/0x410A/0x4110 from outside the function, and the O09 stub trampolines contain no such branch, so
the transfer is indirect - a `retf` whose target came from the stack, or a computed `jmp`.  The first
`bplog` hit on 0xC334 (`0x4104`) while the prologue has not run, dumped early, gives the stack words at
the moment of entry, which is where that return address comes from.

## BP is inherited, and the return slot is eaten by a byte stream

The harness's `bplog` record carried only ip/cs/ss/sp, four stack words, AX and DX, which cannot answer
"when did BP change".  It now carries **BP, SI and DI** as well (13 words; `harness_patch/harness.cpp`,
emulator rebuilt).  That made two things measurable.

**1. BP is never set by this function.**  Arming the body head (image 0x4110, linear 0xC340) records the
whole loop - 8265 records, comfortably inside the 16384-entry ring - and BP is `0xAE7A` in record #0 and
in every record after it:

```
   #0     BP=AE7A SI=0001 DI=0001 SP=0F74 [sp]=0FA2 [sp+2]=0DE8 AX=2A00
   #1     BP=AE7A SI=0002 DI=0001 SP=0F74 ...
   #8264  BP=AE7A SI=0091 DI=0039 SP=0F74 ...
```

So the corruption is *not* inside the loop body: BP is already wrong when the body starts.  The function's
own `enter 0xAA,0` at image 0x3BD4 (linear 0xBE04) records **zero** executions with both a 9 s and a 13 s
window, while the loop runs 8265 times, and the set-up code 0x3BD4..0x4104 contains no instruction that
writes BP other than `enter` itself.  The body is therefore entered at 0x4110 with the *caller's* BP, and
`leave` at 0x437B restores SP from it.  (`[bp-0xAA]` and the rest of the frame are then read and written
in the caller's frame - which is why the loop also damages unrelated stack contents.)

**2. The return slot is overwritten one byte at a time.**  A log-only write watch (`bplogl`) on the four
bytes of the return address, SS:0xAE7C -> linear 0x345FC, catches the writer:

```
len=1 phys=0345FC val=0002  writer cs=4E5F ip=0028 ...
len=1 phys=0345FC val=0003  writer cs=4E5F ip=0028 ...
len=1 phys=0345FC val=004F  writer cs=4E5F ip=0028 ...
len=1 phys=0345FC val=0050  writer cs=4E5F ip=0028 ...
```

20,626 one-byte writes, **all to the same address**, with an ascending byte stream.  A writer that stores
a stream to a destination that never advances is a decompiled copy/expand loop whose pointer increment is
missing (the same shape as the `LbmBigcomp50x42` and `fmReadIntoHimem` defects: a destination that is not
what the original computed).

**Two pitfalls worth recording.**  The watch also reports the BIOS's bulk `rep stosw` fills
(`cs=F000 ip=D0E5 len=41100`), so hits must be filtered by write length.  And an overlay body's segment
cannot be converted back to a map offset with `0x823 + offset/16`: VROOMM assigns those segments itself.
A live `dump 4E5F0 100` taken 11 s after the crash showed the module already swapped out, so the writing
module has to be identified through VROOMM's own module table at the moment of the write.

Next: dump the module body the instant the first byte lands in the slot (arm `bplogi`-style breakpoint on
0x345FC, or `bpldump` immediately), read VROOMM's table for segment 0x4E5F, and find the byte-copy loop in
the corresponding `ovc*.c` whose destination pointer does not advance.

## Correction: the byte-stream writer is fallout, and the first bad transfer is still the retf

The `4E5F:0028` writer described above is *not* the cause.  Tracing the suspect instruction with the new
13-word record shows it runs with a wandering stack pointer and wild registers:

```
#0      CS:IP=4E5F:0028 BP=001D SI=9199 DI=4E5F AX=005F DX=00D0 SP=FFA1
#1      CS:IP=4E5F:0028 BP=0028 SI=9198 DI=4E5F AX=0020 DX=00D0 SP=FF8B
#2      CS:IP=4E5F:0028 BP=FFED SI=9197 DI=4E5F AX=002B DX=00D0 SP=FF75
#16383  CS:IP=4E5F:0028 BP=005C SI=519A DI=4E5F AX=0050 DX=00D0 SP=7FB7
```

`SP` walks from 0xFFA1 to 0x7FB7 over 16k "iterations" and `BP`/`SI`/`DI`/`AX` change every time: that is
**data being executed**, not a copy loop.  A fresh `cslog` names the actual first bad transfer:

```
422055  CS 2C50 -> 0823   lin 2CFF7  CS:2C50 EIP:0AF7  bytes CB D1 09 1D
422056  CS 0823 -> 9E8B   lin 0C5AC  CS:0823 EIP:437C  bytes CB 55 8B EC   <- retf at 0x437C
422057  CS 9E8B -> 4E5F   lin A3576  CS:9E8B EIP:4CC6  bytes FF FF FF FF   <- FF fill
422058  CS 4E5F -> F000   lin 4E629  CS:4E5F EIP:0039  bytes 63 4E 09 08
```

So the chain is: `retf` at `0823:437C` pops `4CC6:9E8B`, the CPU executes `0xFF` fill, and everything after
that - including the byte writes into the stack slot at `0x345FC` - is fallout.  The write watch was
measuring the wreckage, not the wrecking.

The remaining question is therefore the one the BP measurement raised: the terrain body at `0x4110` is
reached with `SP=0x0F74` and `BP=0xAE7A` (a 40 KB frame - impossible for one function) while the frame
prologue at `0x3BD4` never executes.  Both the entry and BP come from the same corruption, which sits
*before* the loop body.  The transfer into `0x4110` is therefore a `retf`/`jmp` whose target was
overwritten with a code address, so the next probe is a log-only write watch on the *code* address of the
loop entry pair - i.e. watching the stack word that becomes `0x823:0x4110` - rather than on the wreckage.

## The terrain function is entered mid-body, and its first call clobbers BP

**Methodology fix first.**  The flat build and the overlay build have different layouts, and earlier
probing in this session mixed them: addresses disassembled from `tmp/buildsrc/REBUILT.EXE` (flat) were
compared with execution of `tmp/unit_ours/STRONG.EXE` (overlay).  Concretely, image 0x3BD4 is
`enter 0xAA,0` in the overlay build but unrelated bytes in the flat build.  All runtime addresses below are
from the overlay image; `linear = 0x8230 + image offset`.

**Real entry.**  A `tracerange C000 C340` armed at boot (before the configuration prompt, so the opening
instruction cannot be missed) records image **0x3FC5** as the first instruction executed in the function,
with `BP=SP=0x0F74`, `SI=0`, `DI=0x3FC5`, `AX=4`.  The prologue at 0x3BD4 never runs, and neither does
anything between 0x3DD0 and 0x3FC4.

**BP is destroyed by the very next call.**  Watching the instruction after every call between the entry
and the loop body:

```
entry 3FC5   BP=0F74 SP=0F74      (before anything)
post  3FCB   BP=AE7A SP=0F72      <- after `lcall 0x5EB:0x4A8`
post  3FD7   BP=AE7A SP=0F72
```

So the callee of the set-up's first call returns with `BP` = 0xAE7A, and every later frame access is
relative to it.  That is why the loop's `leave` restores `SP` to 0xAE7A and `retf` pops `4CC6:9E8B`.

**Which callee.**  The stub resolves as a VROOMM trampoline:

```
05EB:04A8  ljmp 0x1450:0x006B          (image 0x06358)
1450:006B  CD 3F 72 0B 00              int 3F with inline id 0x0B72
cslog      CS 1C73 -> 2A7B caused by lin 1C79B   (8269 times)
tracerange 2A7B0..2B7B0: first offsets 04E5 04E7 04EA 04ED 04F0 0506 ...
```

So the callee is entered at offset **0x04E5 of segment 0x2A7B**, and it is dispatched through `int 3F` on
every call (the thunk is *not* patched by the manager, unlike a resident module).  Segment 0x2A7B is never
resident when polled (32 samples over 11 s), i.e. VROOMM maps it per call, which is why a plain `dump` of
that segment returns unrelated data.

Next: identify the module.  Its body's instruction boundaries at 0x4E5 are known exactly (2, 3, 3, 3, 22
bytes ...), which is a fingerprint that can be matched against the `:OVY` bodies once the overlay map is
regenerated (`WITH_OVERLAY=1 python scripts/link_standalone.py`), naming the `ovc*.c` file that owns the
callee; then its epilogue can be checked for the missing BP restore.

## Correction: BP is corrupted by a misaligned `add bp,cx`, not by a callee

The previous section concluded that the set-up's first call returns with `BP` clobbered.  That is wrong.
Image 0x3FC5 is **the second byte of an instruction**:

```
3FC2  0B C0        or  ax,ax
3FC4  75 03        jne 0x3FC9          <- 0x3FC5 is the displacement byte 0x03
3FC6  E9 .. ..     jmp 0x40F1
3FC9  6A 02        push 2
3FCB  9A .. .. ..  lcall 0x5EB:0x4A8
```

Decoding from 0x3FC5 gives `03 E9` = **`add bp,cx`**, and that is exactly the arithmetic observed:

```
BP at the (misaligned) entry   0x0F74
BP right after it              0xAE7A        difference 0x9F06 = CX
```

The segment trace of the entered region recorded offsets 0x3FC5, 0x3FC7, 0x3FC9, 0x3FCB - precisely the
misaligned path `add bp,cx` -> (two more bytes) -> `push 2` -> `lcall`.  So the call at 0x3FCB was
executed *after* BP was already destroyed; no callee caused it, and the earlier "post 3FCB BP=AE7A" record
simply observed the result of the misaligned instruction.

The boot-armed trace (`tracerange BE00 BE60`, armed before the configuration prompt) confirms the real
prologue at image 0x3BD4 executes **0 times**, so control reaches 0x3FC5 without the function ever being
entered properly.

How control gets there, from the same cslog:

```
79899  CS 2C0B -> 2A7B  lin 2C402  CS:2C0B EIP:0352  bytes CB 55 8B EC
79900  CS 2A7B -> 0823  lin 2B57E  CS:2A7B EIP:0DCE  bytes 9A EF 1C 23   lcall 0x823:0x1CEF (close)
79901  CS 0823 -> F000  lin 09F4F  CS:0823 EIP:1D1F  bytes CD 21 72 0C   INT 21h (AH=3E)
79903  CS 0823 -> 2A7B  lin 09F46  CS:0823 EIP:1D16  bytes CB 55 8B EC   close() retf, normal
79904  CS 2A7B -> 0823  lin 2ADE2  CS:2A7B EIP:0632  bytes 9A A0 11 23   lcall 0x2311:0x11A0
79905  CS 0823 -> 0E0E  lin 0C1FB  CS:0823 EIP:3FCB  bytes 9A A8 04 0E   the lcall at 0x3FCB
```

`close()`'s return into the module is normal (the caller lives there).  The module's own `lcall` at
0x2A7B:0x0632 is recorded with the link-time operand `0x2311:0x11A0`, but the first instruction observed in
segment 0x823 afterwards is the misaligned 0x3FC5, so the far call does not land where the operand says.

The value that ends up in `BP` and in the code address is `0x3FC5`, which in DGROUP is
`StshNamePool + 0x1549` - a *data* offset.  Two data values (`0x3FC5` and `0xAE7A`) are therefore being
used as code/frame addresses, which points at a pointer computed from the wrong symbol rather than at the
overlay runtime.

### Negative results worth keeping

* **Module fingerprinting by segment offset does not work.**  The traced entry offset 0x4E5 within segment
  0x2A7B does not correspond to offset 0x4E5 of any `:OVY` body (best boundary match 5/12 across all 50
  modules): VROOMM copies modules into a shared swap segment, so segment offsets are not module offsets.
* **Stack write watches are saturated after the crash.**  Watching the return slot (linear 0x2A6F4) only
  reports single-byte writes from `cs=4E5F ip=0028` with ascending values - the post-crash execution of
  data with a wandering `SP` - so it cannot identify the writer of a pre-crash value.

Next: disassemble the resident function actually reached by the module's `lcall` at 0x2A7B:0x0632.  Its
observed first instruction is the misaligned 0x3FC5, and the only way to arrive there inside segment 0x823
without a CS change is a near transfer from that function, so the resident code around 0x11A0 and whatever
it calls must contain a `call`/`jmp` whose target is 0x3FC5 (a data offset) instead of the intended one.

## fmReadIntoHimem passed the byte count as free()'s segment - fixed

The `free()` call reached from the module at segment 0x2A7B was made by `stshFree` itself; halting at it
(`until 0x2ADE2`) and reading the frame gives

```
EAX=3FC5 EDI=3FC5 EBP=0F74 ESP=0F70  CS:IP=2A7B:0632
stack at 0x2A6F6:  0DE8 2A7B 0004 3FC5 0000 0220 3FC5 3FC5
```

so `stshFree` returns to **2A7B:0DE8** - the same module - and was called with `ofs=0x0004,
seg=0x3FC5`.  Module bytes dumped at that stop matched file image 0x3A780, i.e. the stash module, and the
call site is `fmReadIntoHimem`:

```
0DD4 mov ax,[bp-0x1e] / 0DD7 mov [bp-0xc],ax
0DDA mov ax,[bp-0x1a] / 0DDD mov [bp-0xe],ax
0DE0 push [bp-0xc] / 0DE3 push ax / 0DE4 push cs / 0DE5 call 0x610   ; stshFree
```

which came from the recovered source

```c
handle.seg = (uint16_t)plStack_4;      /* the remaining BYTE COUNT */
handle.ofs = (uint16_t)pvStack_6;
```

The original frees the staging buffer it allocated (474a:0CE7..0CF1):

```
push word ptr [bp - 2]        ; segment of the staging buffer
push word ptr [bp - 4]        ; its offset
push cs / call 0x718          ; stshFree
```

It now reads `ST_OFF(pvStack_6)` / `ST_SEG(pvStack_6)`.  Measured after the fix:

```
before:  module lcall ... [sp]=0004 [sp+2]=3FC5     then 0xC1F5 (misaligned 0x3FC5) is reached
after:   module lcall ... [sp]=0004 [sp+2]=6397     0x3FC5 is NEVER reached
```

`0x6397` is the staging buffer's real segment (the read chunks used 0x4E65 / 0x5A65 / 0x639D), so
`free()` now receives a pointer that belongs to the heap and the misaligned `add bp,cx` at 0x3FC5 - and
with it the `BP` corruption - is gone.

## The next failure, further in

With that fixed the runtime advances and fails later, at record 79927 of a fresh cslog:

```
79925 CS 1CAB -> 3953  lin 1CB4D  CS:1CAB EIP:009D  bytes EA 97 2E 53
79926 CS 3953 -> 3836  lin 3C3D4  CS:3953 EIP:2EA4  bytes CB 76 03 0A
79927 CS 3836 -> 0000  lin 392CE  CS:3836 EIP:0F6E  bytes CB C8 12 00   <- retf pops CS=0
79928 CS 0000 -> 4E5F  lin 01310  CS:0000 EIP:1310  bytes FF FF FF FF   <- executes the IVT
```

A `retf` at 0x3836:0x0F6E pops `CS=0x0000`, so the next instruction comes from the interrupt vector table.
That is the new frontier: the code at 0x3836 is an overlay module again, so the same method applies -
dump the module while it is running, find the caller of the function that returns through 0x0F6E, and
check its return address.

## The next failure: O18's entity scan returns through a zeroed CS

Halting at the `retf` (`until 0x392CE`) and capturing everything at that stop:

```
regs:  EAX=0 EBX=4 ECX=9F06 EDI=3FC5 EBP=0F74 ESP=0F74 EIP=0F6E CS=3836 DS=6794 SS=2978 ES=1588
SS:0F74:  0FA2 0000 1C73 0004
SS:0F76:  0000 1C73 0004 6397
module bytes at 3836:0000 -> file image 0x3C180 = O18_SEG (O18.C / ovc18_leaderview.c)
```

`ESP == EBP` at the `retf`, so the `leave` has already set `SP = BP` (the frame base was 0x0F72) and the
`retf` pops `[0x0F74]` = `0x0FA2` as IP and `[0x0F76]` = `0x0000` as CS - hence the reset.  The function is
O18's entity scan at module offset 0x0F06:

```
0F06 enter 4,0 / push si
0F0B push 0 / 0F0D push 0 / 0F0F push [bp+6] / 0F12 lcall 0xa8,0x646 / 0F17 add sp,6
0F21 cmp [0x8e67],si            ; EntityCount
0F2B..0F4F imul ax,ax,0x37      ; sizeof the entity base
0F54 les bx,[0x8e5d]            ; Entities
0F5A mov ax,es:[bx+2] / 0F5E cmp ax,[bp+8]
0F6A mov al,1 / 0F6C pop si / 0F6D leave / 0F6E retf
```

(the two DGROUP offsets resolve to `_ENTITIES` and `_ENTITYCOUNT`).

**The call pushed the right return.**  Arming `bplog` on the entry (linear 0x39266) shows

```
#0 entry O18+0F06  BP=0F74 SP=0F74 [sp]=0FA2 [sp+2]=0DEA [sp+4]=2A7B AX=0004
#1 retf  O18+0F6E  BP=0F74 SP=0F74 [sp]=0FA2 [sp+2]=0000 [sp+4]=1C73 AX=0000
```

so the caller pushed `CS=0x0DEA` and only the CS half changed, to 0x0000, while the function ran.

**Who wrote it.**  Arming a log-only write watch *at the entry* (halting first with `until`, then arming and
resuming) leaves only the callee's own execution in the window, and the first write to the CS slot is

```
len=2 phys=02A6F6 val=0000  writer cs=0EF3 ip=0756
```

`cs=0x0EF3` is the overlay manager's segment, so the manager stores a zero word at the exact stack slot that
holds the caller's return CS.  The callee called into an overlay at 0F12 (`lcall 0xa8,0x646` with three
pushed words) immediately before the scan, which is where the manager is entered.

Negative result to avoid repeating: watching the slot over a whole run does not identify anything - the
same address is ordinary stack traffic at other times (11k writes), so the watch must be armed *after* a
halt at the entry.

Next: check that overlay call against the original.  The callee's three pushed arguments and the stub it
targets (`0xa8:0x646`) must match what the original passes, because a wrong argument count or a wrong
stub offset makes the manager restore a different amount of stack and store its zero over the caller's
return CS.

## alignUp4 now takes one argument, as the original calls it - crash unchanged

The original's `ovc18_textArena` (48ac:1022) calls `alignUp4` with a single argument:

```
102D push word ptr [bp + 6]
1030 lcall 0x1a8, 0x43
1035 add sp, 2
...
1052 push word ptr es:[bx]        ; Entities[i].base.x
1055 lcall 0x1a8, 0x43
105A add sp, 2
105D cmp ax, word ptr [bp - 2]
```

while the recovered tree declared and defined

```c
uint __cdecl16far alignUp4(int value,uint16_t arg2,uint16_t arg3) { return value + 2U & 0xfffc; }
```

and callers passed three arguments (`alignUp4(x,0,0)`), so every call pushed six bytes where the stub
declares two.  A VROOMM stub entry records the callee's argument size for the manager's stack move, which
made this a plausible cause for the zeroed return CS.  All 118 call sites were rewritten to a single
argument and the declaration/definition reduced to one parameter.

Measured: the image shrank 499,422 -> 498,654 and every gate stayed green, but **the crash is unchanged**:

```
before: 79927 CS 3836 -> 0000  lin 392CE  CS:3836 EIP:0F6E   (O18 retf, CS popped as 0)
after:  79927 CS 3587 -> 0000  lin 367C3  CS:3587 EIP:0F53   (same module, shifted by the shorter calls)
```

The same logical event occurs at the same cslog record index, so the argument count was not the cause.  The
change is still correct parity (the original passes one argument and the function never read the others),
so it is kept.

Also negative: the overlay manager's data segment is **not** at DGROUP:0x06D2 in the overlay build - that
offset holds the ASCII `"to p"` there (it was a flat-build offset), so the module-table probe must locate
the manager through the build in use, not through a remembered DGROUP offset.  And a stub segment number
cannot be converted to an image offset with `segment * 16`: the STUBSEG entries are not laid out on that
grid, and the map lists only `_1STUB_` for the overlay build.

## O18 as a resident module removes the zero-CS return; the next failure is a CRT callback

The zeroed return CS happened inside the overlay manager's stack fixup for a call into O18's
`ovc18_textArena`.  That function's code matches the original (48ac:1022: align `x`, compare `base.x`
against it, then compare `base.y`), and the frame the manager works on is its own private copy, so the
manager's bookkeeping - not the game code - was producing `CX=0`.

Linking O18 as a resident module (`OVERLAY_RESIDENT` in scripts/link_standalone.py) removes the VROOMM
dispatch for that call entirely.  Measured:

```
overlay image     143,312 -> 147,696 bytes
diff_dgroup       297 matched, 1 delta (+0)   (unchanged)
compare_state     791 identical / 0 different (unchanged)
cslog             no transition to CS=0000 anywhere in 5,417,224 records
```

So the `retf ... popping CS=0x0000` reset is gone.  This is a link-level choice, not a behaviour change:
the same code runs, only resident instead of swapped, and the gates that pin DGROUP layout are unaffected.

The runtime then fails later, at record 79960:

```
79960 CS 0823 -> 159A  lin 08462  CS:0823 EIP:0232  bytes 26 FF 5F 02   es: call far [bx+2]
79961 CS 159A -> 4F71  lin 256B3  CS:159A EIP:FD13  bytes 63 69 74 79   "city" executed as code
```

Image 0x0232 is Turbo C's `qsort`: it invokes the comparison callback through `lcall es:[bx+2]`.  The
callback pointer it used is `0x159A:0xFD13` = image 0x1D483, which holds the ASCII string `"city"`, so the
CPU decodes string data as instructions and transfers to 0x4F71.  No source in the tree calls `qsort`, so
the pointer comes from a restored data structure rather than from a direct call.

Next: halt at the `qsort` entry (image 0x01EA region) and read the caller's return address to find which
game function calls it, then locate the table supplying the callback pointer - the same class of defect as
the earlier function-pointer tables (a data offset used where a code pointer belongs).

## The "qsort callback" is the CRT's atexit walker, entered with a bogus stack

Image 0x0232 is not `qsort`.  The nearest public is `__RESTOREZERO` (0000:01BD), and the loop it belongs to
is the C exit-handler walk:

```
01EA ...                 ; walk the list
0221 cmp dx,di
0223 je 0x240
0225 mov bx,dx
0227 cmp byte ptr es:[bx],0
022B mov byte ptr es:[bx],0xff        ; mark this entry as run
022F push es
0230 je  0x239
0232 lcall es:[bx + 2]                ; call the registered far handler
0236 pop es
0239 call word ptr es:[bx + 2]        ; (near variant)
0240 ret
```

So the pointer 0x159A:0xFD13 that gets executed is an entry of the `_atexittbl` table, and that entry holds
a *data* address (the bytes there are the ASCII `"city"`), which is why string data ends up being decoded
and control reaches 0x4F71.

**The program is not exiting.**  Arming the exit path itself gives:

```
SITES: __RESTOREZERO 0x83ED, _EXIT 0x8561, __EXIT 0x8570, _ABORT 0x8479
records: 1
   #0 __RESTOREZERO 0823:01BD AX=0000 DX=B95C BP=3A49 SP=0F42 [sp]=0000 [sp+2]=0000
```

`_EXIT` and `__EXIT` never fire, and at `__RESTOREZERO` the top of stack is `0x0000` with `BP=0x3A49`
(0x2B07 above SP, impossible for one frame).  So the walker is reached with an already-lost stack, not from
`exit()`: control leaked into the CRT from somewhere else, and the handler walk is the next thing to break.

**A real modelling gap this exposed.**  The tree declares the atexit table as a single byte:

```c
undefined _atexittbl = 0x00;          /* st_globals5.c */
uint16_t _atexitcnt = 0x0000;
far_t _exitbuf = { (uint16_t)___exit_dummy, 0x1000 };
far_t _exitfopen = { ... }; far_t _exitopen = { ... };
```

while `__RESTOREZERO` walks entries whose first byte is a run flag and whose `+2` is a far handler pointer
(6 bytes per entry, in the original's layout).  A one-byte `_atexittbl` cannot describe that table, so any
walk of it reads neighbouring data as handler pointers - exactly the failure shape observed.

Next: model `_atexittbl` from the original's bytes (entry stride, flag byte, far pointer half at +2) and
verify `__RESTOREZERO`'s walk against the original's disassembly; then re-check what transfers into
`__RESTOREZERO` with `[sp]=0`.

## heapInit restored: the stash heap no longer writes into the divide-error vectors

`heapInit` (6316:00b1) was one of the worst decompiled functions in the tree:

```c
retStorage = (long *)((ulong)packArg >> 0x10);      /* packArg never assigned */
corePtr = (byte *)coreleft(retStorage);
stackTop = stackTop - (uint)(corePtr < (byte *)__C0_ASM_CopyRight);   /* stackTop never assigned */
farmalloc((far_t *)(corePtr + -4),CONCAT22(retStorage,stackTop));
HeapMin = stackTop + 1;
*(int *)0x0 = *(int *)0x0 + -1;                     /* FAR write to 0000:0000 */
```

`*(int *)0x0` is a far pointer in this model, so that line decrements **IVT entry 0 - the divide-error
vector** - and `HeapMin`/`HeapMax`/`HeapPtr` were derived from an uninitialised variable.  The original is
plain (6316:00B7..011A): `coreleft()`, subtract 4, `farmalloc()`, then describe the block at `seg+1` with
`{size at +0, next at +2, self at +8}` and set `HeapMax`/`HeapPtr`/`HeapReady`.

It is now written from that instruction sequence, and the generated code matches it step for step:

```
013C push ss / lea ax,[bp-4] / push ax / 0141 lcall 0,0xe4f      ; coreleft
0155 sub dx,4 / 0158 sbb ax,0
0165 push [bp-2] / 0168 push dx / 0169 lcall 0,0x127f           ; farmalloc
0177 mov si,[bp-6] / 017C inc ax / 017D mov [0x8ef1],ax         ; HeapMin = seg+1
0180 mov es,si / 0182 mov ax,es:[0] / 018D dec ax / 018E mov es:[0],ax
0197 mov es:[bx],0 (next) / 01A4 mov es:[bx],ax (self)
01A7 add ax,es:[0] / 01AC mov [0x8eef],ax / 01AF mov [0x8ef3],ax
01B2 mov byte ptr [0x61b0],1                                    ; HeapReady = 1
```

No store to address 0 remains.  `HeapMin`/`HeapMax`/`HeapPtr` land at DGROUP 0x8EF1/0x8EEF/0x8EF3 and
`HeapReady` at 0x61B0, the same relative layout as the original's 0x9264/0x9262/0x9266/0x61b0.

Measured effect: the flat build's free heap at the failure rose 10,448 -> 11,936 bytes (the image shrank
by 32), still short of the 49,152-byte staging request, and the overlay build fails at the *same* cslog
record (79962/79963) with the same `__RESTOREZERO` -> `0x159A:0xFD13` call.  So this fix removes a real
IVT corruption but is not on the current failure path.

## heapAlloc restored: the stash allocator walks blocks through ES

`heapAlloc` (6316:01ED..02A3) had the same lost-ES defect as `heapInit` and `heapValidate`, in its heaviest
form: the block fields were read as `*(long *)0x0`, `*(int *)(_DATA + 2)` and
`*(uint16_t *)(__C0_ASM_CopyRight + 4)` - segment 0 and two unrelated symbols - so the allocator both read
and wrote the IVT instead of the block headers.

The original is a straight block walk:

```
01F5 mov dx,[bp+8] / mov ax,[bp+6] / 01FB add ax,0x13 / adc dx,0
0201 mov cl,4 / 0203 lcall 0,0xa93        ; >> 4 -> paragraphs
0208 mov di,ax                            ; needP
020A xor si,si                            ; entry
020C push si / call heapValidate          ; entry = heapValidate(entry)
0221 cmp si,[0x9266] / jb 022d            ; entry >= HeapPtr -> 0
022D mov es,si / mov ax,es:[2]            ; block->next
0236 mov es,si / mov ax,es:[0]            ; block->size
023F cmp [bp-4],0 / jne 020c              ; in use -> next block
0245 cmp di,[bp-2] / ja 020c              ; too small -> next block
024A mov es,si / mov es:[0],di            ; block->size = needP
0251 mov es,si / mov ax,es:[8] / mov es:[2],ax    ; block->next = block->self
025D cmp di,[bp-2] / jae 0296             ; exact fit
0262 mov ax,si / add ax,di / mov es,ax / mov es:[0],dx   ; new->size = size - needP
0272 .. mov es:[2],0 / 027F .. mov es:[8],si             ; new->next = 0, new->self = entry
028A mov ax,si / add ax,di / call heapFreeSub            ; free the remainder
0296 mov dx,si / mov ax,4                 ; return DX:AX = segment:offset = entry:4
```

It is now written from that sequence, and the generated code matches: `mov es,si` followed by
`es:[0]` / `es:[bx]` accesses for the header and the returned pointer.

The file still contains **20** `*(T *)0x0` accesses, in `heapFree`, `heapFreeSub`, `heapRealloc` and
`heapMalloc` - the same fix in the same order (walk with `ES = entry`, split with `heapFreeSub`).

Measured: the flat build's totals are unchanged (used 137,696, free 11,920) because the failing
allocations happen while `HeapReady == 0`, i.e. through the CRT `farmalloc`; the OOM stays a capacity
limit, not an allocator bug.

## heapFreeSub restored - the free-list splice now goes through ES

`heapFreeSub` (6316:01B9..01EC) is called at the end of `heapAlloc`'s split path and by `heapFree`, and it
had the same lost-ES defect: the two free-list words were written as `_DATA + 2` and
`__C0_ASM_CopyRight + 4` - a DGROUP offset and a code label - where the original splices through
`ES = next block`:

```
01BE mov di,[bp+6] / 01C1 push di / call heapValidate    ; si = next block
01CB or si,si / je 01e9                                  ; invalid -> return
01CF mov es,si / 01D1 cmp word ptr es:[2],0              ; next->next == 0 ?
01D9 mov es,si / 01DB mov word ptr es:[8],di             ; next->self = entry
01E2 mov es,si / 01E4 mov word ptr es:[2],di             ; else next->next = entry
```

Restored from that sequence; the generated code matches:

```
023E push bp / mov bp,sp / push si / push di / 0243 mov di,[bp+6]
0246 push di / call heapValidate / 024C mov si,ax / 0250 je 0272
0257 mov es,si / 0259 cmp word ptr es:[bx],0
0264 mov es,si / 0266 mov word ptr es:[bx],di        (bx=8)
026B bx=2 -> 0270 jmp 0264 -> es:[2] = di
```

So the stash heap's allocator path (`heapInit` -> `heapValidate` -> `heapAlloc` -> `heapFreeSub`) now works
entirely through block segments; 20 `*(T *)0x0` accesses remain, all in `heapRealloc` (6316:02A4..04E8, 17
labelled branch targets), `heapMalloc` (6316:04EC..0600) and `heapFree` (6316:0600..06C6, a coalescing free
with two printf diagnostics).  Those are large restorations in their own right and do not affect the
current failure path (`HeapReady == 0` there, so the CRT `farmalloc` is used).

## heapFree restored - coalescing through block segments

`heapFree` (6316:0600..06C6) is the coalescing free: it guards with `heapIsBadPtr`, normalises the pointer
with `mkp`, then merges with the block above (when `seg + size < HeapMax` and that block is free) and with
the block below (`[bp-2]`), rewrites the header and calls `heapFreeSub`.  The recovered form read and wrote
the header through segment 0 and through `_DATA + 2` / `__C0_ASM_CopyRight + 4`, and - importantly -
**never assigned `freeSeg` at all**, so the comparisons ran against an uninitialised variable.

It is now written from the instruction sequence, with `freeSeg` derived the way `mkp` does
(`seg + (ofs >> 4)` for the normalised segment), and every header access through `MK_FP(freeSeg/N)`:

```
063C cmp [bp-2],0 / jne 065b                            ; already free -> report
065B mov ax,si / add ax,di / cmp ax,[0x9262] / jae 067e ; merge above only below HeapMax
066B mov es,ax / cmp word ptr es:[2],0 / jne 067e       ; and that block must be free
0679 add di,es:[0]
067E cmp [bp-2],si / je 06a2                            ; merge below
0683 mov es,[bp-2] / cmp word ptr es:[2],0 / jne 06a2
068E add di,es:[0] / 0696 mov si,[bp-2] / 0699 mov ax,es:[8]
06A2 mov es,si / mov es:[8],ax / 06AB mov es:[2],0 / 06B4 mov es:[0],di
06BB push si / call heapFreeSub
```

Verification from the rebuilt image (`_HEAPFREE` at 36AE:0702): the block header is addressed through ES -
`mov di,word ptr es:[0]`, `mov ax,word ptr es:[bx]`, `cmp word ptr es:[bx],0`, `add dx,word ptr es:[0]`.

With `heapInit`, `heapValidate`, `heapAlloc`, `heapFreeSub` and now `heapFree` all restored, the stash heap
no longer touches segment 0 on the allocate/free path.  17 wild-access lines remain, all in `heapRealloc`
(6316:02A4..04E8) and `heapMalloc` (6316:04EC..0600).

## heapMalloc restored - the allocator that hands out a split block's tail

`heapMalloc` (6316:04EC..05A9) walks the same block chain as `heapAlloc` but returns the *end* of a split
block, which is why its return value is `best:4` computed after advancing `best`:

```
04FA add ax,0x13 / adc dx,0 / 0500 mov cl,4 / lcall 0,0xa93   ; needP = (nbytes+0x13)>>4
050E push si / call heapValidate / 0516 mov si,ax / 051A je 0542
051C mov es,si / mov ax,es:[2] / mov [bp-6],ax                ; next
0525 mov es,si / mov ax,es:[0] / mov [bp-8],ax                ; size
052E cmp [bp-6],0 / jne 050e                                  ; in use -> next
0534 cmp needP,[bp-8] / ja 050e                               ; too small -> next
053C mov di,si                                                ; best = entry
054C mov es,di / mov ax,es:[0] / mov [bp-4],ax                ; blkSize
0555 mov es,di / mov ax,es:[8] / mov [bp-0xa],ax              ; self
055E cmp needP,[bp-4] / jae 057d                              ; exact -> no split
0566 mov es,di / sub ax,[bp-2] / mov es:[0],ax                ; best->size = blkSize-needP
0572 mov [bp-0xa],di / 0575 add di,ax                         ; self = best, best += remainder
057D mov es,di / mov ax,[bp-2] / mov es:[0],ax                ; best->size = needP
0586 mov es,di / mov ax,[bp-0xa] / mov es:[2],ax              ; best->next = self
058F push di / call heapFreeSub(best)
0597 cmp di,[0x9266] / jae 05a1 / 059D mov [0x9266],di        ; HeapPtr
05A1 mov dx,di / mov ax,4                                     ; return best:4
```

The recovered form selected and split through `*(long *)0x0` and `_DATA + 2`, so the walk and the split
both corrupted the IVT; it is now ES-relative throughout.

Verified in the rebuilt image (`_HEAPMALLOC` at 36AE:05D7): `mov ax,word ptr es:[0]`,
`mov ax,word ptr es:[bx]`, `mov word ptr es:[0],ax` - the header is addressed through ES.

Only `heapRealloc` (6316:02A4..04E8, 580 bytes, 17 labelled branch targets) still contains the ten
remaining `*(T *)0x0` / `_DATA + 2` accesses.

## heapRealloc restored - the stash heap module no longer touches segment 0 anywhere

`heapRealloc` (6316:02A4..04E9) was the last function in `ovc32_heap.c` with the lost-ES defect: it
selected, split and copied through `*(long *)0x0`, `*(int *)0x0`, `_DATA + 2` and
`__C0_ASM_CopyRight + 4`, i.e. segment 0.  The original has three paths, all now written from the
instruction sequence:

```
02C4 needP = (nbytes + 0x13) >> 4
02DF mov es,[bp-8] / mov ax,es:[0] / mov [bp-0xa],ax      ; size
02E9 cmp di,[bp-0xa] / jne 02f7                           ; equal -> return the block
02F7 cmp di,[bp-0xa] / jae 0378                           ; smaller -> shrink, larger -> grow

shrink   02FC if (seg+size)->next == 0
              030C (seg+needP)->size = (size-needP) + next->size
              032C else (seg+needP)->size = size-needP
         033D (seg+needP)->next = 0 / 0355 ->self = seg
         035A block->size = needP / 0362 heapFreeSub(seg+needP) / return block

grow     0378 nextSize = (seg+size)->size
         0387 if (seg+size)->next == 0 and size+nextSize >= needP
         03A1 block->size = needP
         03A9 if size+nextSize > needP: (seg+needP)->size = size+nextSize-needP,
              ->next = 0, ->self = seg, heapFreeSub(seg+needP)
         03F3 else heapFreeSub(seg) / return block

else     0406 heapValidate walk for next == 0 and size >= needP, split it,
         049D copy min(size,needP)*16-4 bytes (04AC shift, 04B8 -4, 04C9 call copy),
         04D0 heapFree(old block), 04DE return seg:4
```

Every header access is `MK_FP(seg/N)`.  Verified in the rebuilt image (`_HEAPREALLOC` at 36B1:0328):
`mov ax,word ptr es:[0]`, `cmp word ptr es:[bx],0`, `add dx,word ptr es:[0]`,
`mov word ptr es:[0],dx`, `mov word ptr es:[bx],di`, `mov word ptr es:[0],si`.

**With this the whole stash-heap module is ES-correct**: `heapInit`, `heapValidate`, `heapAlloc`,
`heapFreeSub`, `heapFree`, `heapMalloc` and `heapRealloc` contain no `*(T *)0x0` or `_DATA + n` block
access at all - the five remaining textual matches in the file are inside the explanatory comments.

Measured: flat build unchanged in behaviour (used 137,696; free 12,048 - the image shrank to 498,510).

## The crash is inside init_game, before init_buffers - measured from HeapReady

Halting at the `__RESTOREZERO` failure in the overlay build (`until 0x83ED`) and locating DGROUP by scanning
conventional memory for the build's own `"strong.sav"` string (found at DGROUP offset 0x5E30, so the runtime
segment is 0x1EAB; the map confirms `HeapReady`/`HeapMin`/`HeapMax`/`HeapPtr` at 0x61B0/0x8EF1/0x8EEF/0x8EF3):

```
regs: EAX=0 EBX=0 ECX=15 EDX=58F1 ESI=2D1C EDI=0 EBP=3A4C ESP=0F42 EIP=01BD CS=0823 DS=68A9 SS=2A8D ES=0
DGROUP 1EAB:  HeapReady=00  HeapMin=184F  HeapMax=0004  HeapPtr=0004
```

`HeapReady` is **0**, i.e. `heapInit` has not run at the point of the crash.  That is decisive, because
`init_game` (ovc09_init.c) calls, in order:

```
ovr_init_assets();  ovr_stshInit();  StshStrongDatHnd = ovr_stshOpen(0);
ovr_sfxInit();  ovr_musInit();  ovr_gfxInitRand();  ovr_miceInit();
ovr_biosVideoCall(0x13,...);  init_grayscale_palette();  ovr_init_ui_gfxes();
init_buffers();          <-- _INIT_BUFFERS
ovr_clean_ring_buffer();
ovr_heapInit();          <-- the only caller of heapInit; sets HeapReady = 1
ovr_play_sfx(83,0,0);
```

So the program never reaches `init_buffers()`: the failure is somewhere between `ovr_init_assets()` and
`ovr_init_ui_gfxes()` inside `init_game`, and the `__RESTOREZERO` walk is downstream wreckage rather than
an exit.

`HeapMin`/`HeapMax`/`HeapPtr` still hold their image values (0x184F/0x0004/0x0004), i.e. untouched, which
also shows the stash heap is not involved at all in this failure.

Next: bplog the instruction after each `ovr_*` call inside `init_game` and dump early, which names the last
init step reached - that is the precise failure point the objective has been asking for (`_INIT_BUFFERS`
not firing).

## init_game tracked to its exact stopping point: init_grayscale_palette

The earlier "0 records" was a **linear-address bug in the probe**, not a harness failure: `init_game` lives
at link segment 0x033F, so its runtime linear is `0xB620 + offset`, not `0x8230 + offset`.  Re-derived from
the map (`_INIT_GAME 033F:052E` -> runtime `0B62:052E` -> linear 0xBB4E) the tracking works, and the last
reached step is unambiguous:

```
post-site 0BB60 (call #2)  ... 0BBF2 (#10) ... 0BC25 (call #17)   <- last reached
```

The tail of `init_game` then reads:

```
05E4..05F3 lcall 0x705,{0x2c6,0x2ee,0x1bd,0x1ea}   ; calls #13..#16
05F8 mov al,[bp-1] / mov ah,0 / push ax / push 0x13
0600 lcall 0x705,0x1e                              ; #17 ovr_biosVideoCall(0x13,bpArg)
0605 add sp,4                                      <- LAST REACHED
0608 push cs / 060A call 0x26a6                    ; #18 init_grayscale_palette()  <- never returns
060D lcall 0x705,0x56e                             ; #19 ovr_init_ui_gfxes()
0612 push cs / 0614 call 0xfe9                     ; #20 init_buffers()  <- _INIT_BUFFERS
0617 lcall 0x705,0x568                             ; #21 ovr_clean_ring_buffer()
061E lcall 0x705,0x4be                             ; #22 ovr_heapInit()
0621 lcall 0x705,0x6fd                             ; #23 ovr_play_sfx(83,...)
```

So `init_buffers()` - `_INIT_BUFFERS` - is only three calls away, and the blocking function is
`init_grayscale_palette`.

Two real defects in that function were fixed:

* `memcpy((char *)(dst).ofs, (char *)(far_from_u32(0x2410050e)).ofs, 11)` - both arguments were
  `(char *)<offset>`, which in this model is a **segment-0** far pointer, so 11 bytes were copied through
  the interrupt vector table and the ramp was read from `0000:050E`.  It now uses
  `MK_FP(_SS,(uint16_t)buf)` and `MK_FP(0x2410,0x050e)`.
* `GrayscalePalette.seg = dxSeg;` took the segment from an **uninitialised local** while `ofs` came from
  `stshAlloc(0x100)`'s low word only - the same half-pointer bug as `StshBuf`.  Both halves now come from
  the returned far pointer via `ST_OFF`/`ST_SEG`.

Measured: `init_game` still stops at call #17 and `init_grayscale_palette` still does not return, so the
remaining hang is inside that function - most likely `ovr_stshLoadGfx(handle)` for `Lbm_nwpanel1`, or the
palette loop dereferencing a null `loadedGfx`.

## stshLoadGfx addressed records through segment 0 - and the palette hang is gone

`init_grayscale_palette` was blocked on `ovr_stshLoadGfx(Lbm_nwpanel1)`.  The reason was not the handle
value but the way the recovered function dereferenced it:

```c
handle.ofs = (uint16_t)ovr_mkp((uint32_t *)handle.ofs,handle.seg,argOfs);
handle.seg = dxSeg;                                     /* dxSeg: never assigned */
...
nextNext = *(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0xf);
```

`(stg_tmp_t *)handle.ofs` is a NEAR pointer built from the offset alone, so in the large model the record
header was read and written through **segment 0 - the interrupt vector table** - and `handle.seg` came from
an uninitialised local.  The original (474A:0CF8) does every access with `les bx,ptr [bp+6]`, i.e. through
the record's own segment:

```
0CFE push [bp+8] / push [bp+6] / lcall mkp / 0D0C mov [bp+8],dx / 0D0F mov [bp+6],ax
0D12 les bx,[bp+6] / 0D15 cmp byte ptr es:[bx],0          ; "used" byte
0D48 mov ax,es:[bx+0xf] / mov dx,es:[bx+0xd]             ; next  = [0xd..0xf]
0D59 mov ax,es:[bx+0xb] / mov dx,es:[bx+9]               ; prev  = [9..0xb]
0DB3..0E05 link at the head, head record = this
0E0A les bx,[bp+6] / 0E1A push es:[bx+7] / push es:[bx+5]   ; size
0E4B push es:[bx+3] / push es:[bx+1]                        ; file offset
0E67..0E87 stshSeek / stshRead(buf,size)
```

It is now written from that sequence with an explicit `uint8_t far *h = MK_FP(handle.seg, handle.ofs)` and
`MK_FP(...)` for the prev/next hops, and the previously stubbed `stshRead(handle,(void far *)0,0)` carries
its real buffer and count.

Three supporting defects had to be fixed with it:

* **`mkp` returned only AX.**  The original (2D63:0000) is

  ```
  mov dx,[bp+8] / mov ax,[bp+6] / mov bx,ax / shr bx,4 / add dx,bx / and ax,0xf / retf
  ```

  i.e. `DX:AX = (seg + ofs>>4):(ofs & 0xf)`.  The recovered body was
  `return (uint32_t *)((uint)retStorage & 0xf);`, which leaves DX = 0, so every caller that needed the
  normalised segment got zero.  The rebuilt definition now disassembles to the same sequence:

  ```
  0012 mov cx,[bp+6] / 0015 mov ax,[bp+8] / 0018 mov [bp-2],ax
  001B mov ax,cx / 001D shr ax,4 / 0020 mov dx,[bp-2] / 0024 mov ax,cx / 0026 and ax,0xf
  0029 pop bx / 002A add dx,bx / 002C leave / 002D retf
  ```

* **`fmMalloc` looped forever.**  Its original (474A:08D1) has ONE parameter, the byte count, read as
  `[bp+6]/[bp+8]`, and loops only while the allocator returns 0 *and* `fmMallocRecover()` succeeds.  The
  recovered body seeded the retry state from an uninitialised `argPack` and read the size from the shifted
  prototype's second parameter, so it asked for a garbage length and never terminated.  It is now written
  from the disassembly (fmFreeAudio, the zero check, HeapReady ? heapMalloc : farmalloc, fmMallocRecover,
  retry while the result is 0).

* **`Lbm_nwpanel1`'s segment half came from a stack local.**  In `init_remainingAssets` both writers did
  `Lbm_nwpanel1.ofs = <call>; Lbm_nwpanel1.seg = <uninitialised local>;`.  `stshWrite` and
  `stshAllocStub` both return a far pointer in DX:AX, so the segment must come from DX.  The grab branch
  now does `asm { mov tmpSeg,dx };` and the stub branch calls the prototyped `stshAllocStub()` (whose
  `far_t` return keeps both halves); the compiled code captures DX in both.

Measured on the overlay build: `Lbm_nwpanel1 = 4F72:0004` and `init_grayscale_palette` now gets past the
load - the failure is no longer a wild jump through segment 0.

## The next blocker is the far heap, measured

Making OVC17 resident for the probe (`OVERLAY_RESIDENT` gained `O17.OBJ`; reverted afterwards) allowed
`stshAlloc` to be traced at mappable addresses.  `bplog` on the allocation sites shows the request sizes in
order:

```
farmalloc call  AX=0000 DX=0000  BP=0BBA  [sp]=0014 [sp+2]=0000     -> 0x14
after farmalloc AX=0004 DX=50E9
farmalloc call  AX=0000 DX=0000  BP=0BBA  [sp]=001C [sp+2]=0000     -> 0x1c
...
farmalloc call  AX=0001 DX=50ED  BP=0BC6  [sp]=1D0F [sp+2]=0001     -> 0x11d0f
farmalloc call  AX=0000 DX=50EF  BP=0BC0  [sp]=3650 [sp+2]=0000     -> 0x3650
farmalloc call  AX=0000 DX=3FC5  BP=0F74  [sp]=C000 [sp+2]=0000     -> 0xc000  <- never returns
```

so the sequence is the same capacity profile as the flat build: `0x11d0f` (73,999) + `0x3650` (13,904) +
`0xc000` (49,152).  The last request is `fmReadIntoHimem`'s staging buffer, and it cannot be satisfied;
`stshAlloc` then retries for ever because `fmOutOfMemory` keeps returning non-zero without freeing
anything (`0810 je 0x7b1` in the original is an unconditional retry while the block is 0).

That is why `_INIT_BUFFERS` is still not reached: `init_game`'s order is
`... init_grayscale_palette` (call #18) -> `ovr_init_ui_gfxes` (#19) -> `init_buffers` (#20), and #18 blocks
on the allocator.  Two independent things have to be right for it to pass:

1. `fmOutOfMemory` must actually evict cached blocks so a retry can succeed (or return 0 so the caller sees
   the failure instead of spinning), and
2. the resident image must leave enough far heap for 49 KB on top of the 88 KB already allocated.

The measured load image is 147,712 bytes for the overlay build (O09 + O18 resident); the original's is
smaller, which is the 49 KB-class gap the flat build already showed.

## fmOutOfMemory restored - and the failure is now a deterministic OOM exit

`fmOutOfMemory` (474A:12DC..14BD) is the allocator's last resort: it frees cached stash blocks from the LRU
list so `stshAlloc`'s retry loop (`0810 je 0x7b1`) can succeed.  Every record access in the original goes
through the record's own segment:

```
13A8 node = StshCtPtr2                       ; the LRU tail
13BA les bx,[bp-4]                           ; ES = the record's own segment
13BD mov ax,es:[bx+0x11] / or ax,es:[bx+0x13] / je 1439   ; no buffer -> next
13CA cmp word ptr es:[bx+0x13], di           ; buffer below the "in the way" threshold?
13D3 push es:[bx+0x13] / push es:[bx+0x11] / call stshFree
13FA cmp word ptr es:[bx+0x13], si           ; else track the best candidate
1419 cmp ax,[0x9266] / HeapPtr = ax          ; HeapPtr = min(HeapPtr, seg)
1439 next = es:[bx+9..0xb]
145E if (bestVal == 0xffff) { if (fmFreeAudio(1)) return 1;
                             if (!audioBusy) stExit(0x14); return 0; }
148A stshFree(bestBlock.buf) / clear it / HeapPtr = bestSize
```

The recovered form wrote `*(uint16_t *)(nodeOfs + 0x11)` - a NEAR pointer from the offset alone - so the
whole walk and the "clear the freed buffer" stores addressed **segment 0**, and the buffers it "freed" were
whatever the IVT contained.  Because nothing was ever really released, `stshAlloc`'s retry loop could not
terminate: measured, `farmalloc(0xc000)` was entered and never returned.

It is now written from the instruction sequence with `MK_FP(node.seg, node.ofs)` for every field.  Verified
in the flat build (1F15:1600): 5 `les bx,ptr [bp-0x1a]` loads and 10 ES-relative field accesses
(`es:[bx+0x11]`, `[bx+0x13]`, `[bx+0xb]`), i.e. no near-pointer record access remains.

### Measured effect

With OVC17 temporarily resident so `stshAlloc` was mappable (reverted afterwards), `bplog` on its sites now
shows the three asset allocations completing and the next one failing cleanly:

```
farmalloc call  [sp]=1D0F [sp+2]=0001  -> after farmalloc AX=0004 DX=50E0   (0x11d0f, 73999 bytes)
farmalloc call  [sp]=3650 [sp+2]=0000  -> after farmalloc AX=0004 DX=62B2   (0x3650, 13904 bytes)
farmalloc call  [sp]=C000 [sp+2]=0000  -> after farmalloc AX=0004 DX=6618   (0xc000, 49152 bytes)
farmalloc call  [sp]=0100 [sp+2]=0000  -> after farmalloc AX=0000 DX=0000   (0x100 -> FAILS)
fmOutOfMemory   -> walk (empty LRU) -> fmFreeAudio(1) returns -> stExit(0x14)
```

So the `0xc000` staging request that previously never returned now succeeds, and the following 256-byte
palette request fails and takes the *original* failure path: walk, audio-free, `stExit(0x14)` (exit code 20,
"Error 20").  That is deterministic behaviour instead of an infinite retry.

### Why the 256-byte request fails - the numbers

DGROUP state at that moment (located by scanning for the build's own `"strong.sav"`):

```
__heapbase = 2CFA:0000     __brklvl = 721D:0000     __heaptop = 9FFF:0000
__fmalloc_first = 7219     __fmalloc_rover = 0000
```

Turbo C's `farmalloc` (recovered CRT at 0x12B4) walks a free list headed by `cs:[0x1060]`, and when the
rover is 0 it calls `0x122d` to grow the heap.  The free list head is 0x7219, i.e. hard against the break
0x721D, so growth is required - and growth cannot extend the program block past 0x721D.  The 188 KB from
0x721D up to `__heaptop` is therefore *not* available to the C heap.

That is the same capacity wall the flat build hit, and it has the same cause: resident footprint.

```
original STRONG.EXE load image : 128,032 bytes
our overlay build (O09+O18)    : 147,712 bytes    (+19,680)
```

Enabling `[dos] ems = true` / `umb = true` in the test config changed nothing (identical bplog sequence), so
VROOMM's conventional swap cache is not being relocated to EMS.

Consequence for `init_game`: call #18 `init_grayscale_palette` still cannot get its 0x100-byte palette buffer,
so #19 `ovr_init_ui_gfxes` and #20 `init_buffers` (`_INIT_BUFFERS`) are still not reached.  The remaining
work is to bring the resident footprint back toward the original's 128 KB so the far heap can satisfy the
stash's ~137 KB of allocations.

## The original reaches init_buffers in this same emulator

This settles whether the remaining gap is environmental or our own footprint.  Running the shipped
`game/STRONG.EXE` (assets from `tmp/unit_orig`) in the same DOSBox-X build with

    bplog 0x33D89   (init_game, 3381:0579 per audit/symbols.tsv)
    bplog 0x34EFF   (init_buffers, 3381:16ef)

gives eleven records, nine of them inside `init_buffers`:

```
#0..#8  init_buffers  3361:18EF  AX=13BC..13B4  BP=13D0  SS:SP=257D:13B0
#9,#10  init_game     30C3:3159  AX=0043/0048   BP=10A0  SS:SP=257D:108E
```

So the emulator, the assets and the DOS memory layout can all satisfy the original's asset stage: the
overlay manager gets its swap space, the stash's ~137 KB of `stshAlloc` calls succeed, and `init_buffers`
runs.  (The runtime segments are 0x20 paragraphs below the audit's link-time values, e.g. `init_buffers`
at 0x3361 instead of 0x3381.)

Our build stops three calls earlier at `init_grayscale_palette` because `farmalloc(0x100)` cannot be
satisfied once the asset stage has consumed the C far heap.  The difference is therefore our resident
footprint, not the environment:

```
original load image : 128,032 bytes
our overlay build   : 147,712 bytes   (+19,680)
```

That is the concrete target: bring the resident image back toward 128 KB (or stop keeping modules
resident that the original swaps) and the far heap will have room for the palette buffer, which is the
only thing between us and `_INIT_BUFFERS`.

## The 188 KB gap is VROOMM's conventional cache, and init_game's first three calls are skipped

The original and our build were both measured with the same Turbo C far-heap variables:

```
                 heapbase      brklvl      heaptop
original        26BE:0000    9FFE:0000    9FFF:0000     (PSP 0813)
our overlay     2CFA:0000    721D:0000    9FFF:0000
```

The original's break reaches the very top (0x9FFE of 0x9FFF): its whole conventional memory is the C far
heap, so `farmalloc(0x100)` always succeeds.  Ours stops at 0x721D - exactly 0x2DE2 paragraphs = 187,138
bytes short.  That withheld region is the overlay manager's conventional swap cache: because VROOMM did not
get an XMS/EMS buffer it took conventional memory, which is why the stash's ~137 KB then leaves nothing for
the 256-byte palette buffer.

**Why VROOMM has no external buffer: `_OvrInitExt` and `_OvrInitEms` never execute.**  A CS-transition log
(which does not depend on the bplog harness) shows every transition caused from O09's segment 0x0B62.  The
first init_game-site entry in that list is

```
CS 0B62 -> 0823  caused by lin 0BB7E  CS:0B62 EIP:055E  bytes 9A 5B 0E 23    (the stshAlloc lcall)
```

and there is **no** transition from EIP 0x053B (`lcall _OvrInitExt`) or 0x0549 (`lcall _OvrInitEms`) or
0x0551 (`lcall ovr_init_base`).  Likewise `bplog` and a halting `until` at 0xBB4E (the `enter 2,0` at
0x033F:052E) never fire, while 0xBB76 (0x0556) does.  So `init_game` starts executing at **0x0556** - the
instruction after `ovr_init_base` - skipping its first three statements.

The live stub still says the entry is 0x052E, and O09's bytes are the file's:

```
stub 0705:01FF  file ea 2e 05 3f 03    ram ea 2e 05 62 0b   (relocated to O09 at 0B62:052E)
O09  0B62:052E  file c8 02 00 00 56 6a 00 6a 00 6a 00 6a   ram identical
```

so the `ljmp` targets 0x0B62:0x052E but execution is observed continuing at 0x0556.  That inconsistency is
the next thing to resolve, and it matters directly: `_OvrInitExt(0,0)` / `_OvrInitEms(0,0,0)` are the calls
that give VROOMM an extended/expanded-memory swap area, so as long as they are skipped the far heap stays
187 KB short and `init_grayscale_palette` cannot get its palette buffer.

Also confirmed this turn: dropping `O18.OBJ` from `OVERLAY_RESIDENT` (load image 147,712 -> 143,312) makes
execution reach only call #10 instead of #17, so O18 residency is still required and is not a lever for the
footprint.

## The missing calls are real, and _OvrInitExt succeeds when it runs

Two checks settle the open question from the previous section.

**1. The harness cannot be blamed.** `harness_cpu_hook()` is called once per emulated instruction from
`core_normal.cpp:163` (`LOADIP; if (harness_cpu_active()) harness_cpu_hook();`) and the hook computes
`lin = SegPhys(cs) + reg_eip` fresh every time.  There is no window after a far jump that it can miss, so
the absence of records at 0xBB4E / 0xBB60 / 0xBB6E / 0xBB71 is real: those instructions do not execute.

**2. When the same calls are reached, they work.**  As an experiment the two statements were repeated
immediately after `ovr_init_base()` - the point where execution demonstrably resumes - and traced:

```
new lcall Ext   0B62:055E  AX=0200
post Ext        0B62:0563  AX=0000 DX=001C     <- _OvrInitExt(0,0) returned 0 = success
new lcall Ems   0B62:056C  AX=0000
post Ems        0B62:0571  AX=FFFF DX=001C     <- _OvrInitEms(0,0,0) returned 0xFFFF = no EMS
```

So extended memory is available and `_OvrInitExt` would succeed if `init_game` started at 0x052E.  The
duplicate run also shows the hook *does* record those exact addresses, which independently confirms point 1.

The experiment was then reverted because repeating the calls is not equivalent to the original: with them
present the run stops **earlier** - `init_grayscale_palette` (now at 0x033F:0x26C4) is never entered - so
the overlay manager's state at that point is already established and re-initialising it is harmful.

That leaves the entry-offset inconsistency as the single blocking defect: `main` executes
`lcall 0x705,0x1ff`, the live stub reads `ea 2e 05 62 0b` (`ljmp 0B62:052E`), the bytes at `0B62:052E` are
the file's `enter 2,0`, and yet the first instruction of that function observed to execute is `0B62:0556`.

## Correction: init_game IS entered at 0x052E - the missing records are harness misses

Halting with `until 0BB76` (the first init_game instruction for which a record *does* appear) and reading
the stack gives the whole frame in one shot:

```
regs: EAX=0200 EBX=000C ECX=0000 EDX=0000 ESI=AA8E EDI=AAAC EBP=0FD8 ESP=0FD4 EIP=0556 CS=0B62 DS=1EA9 SS=2A8B
stack at SS:SP = 2A8B:0FD4 (lin 2B884):
   [sp]=AA8E  [sp+2]=0823  [sp+4]=0FE6  [sp+6]=0045  [sp+8]=0AE3  [sp+0A]=0823
```

That layout is exactly what the prologue of `init_game` produces:

* `[sp+6]/[sp+8] = 0045:0AE3` is the far return address pushed by `main`'s `lcall 0x705,0x1FF`
  (MAIN_SEG really is at runtime 0x0AE3, and 0x0045 is the instruction after that call).
* `[sp+4] = 0FE6` is the saved BP that `enter 2,0` pushed.
* `[sp+2] = 0823` is the two bytes `enter 2,0` reserved (never initialised).
* `[sp] = AA8E` is the saved SI that `push si` pushed - and `ESI = AA8E` at the halt, matching.

`enter 2,0` (4 bytes: saved BP + 2 reserved) plus `push si` (2 bytes) is **6 bytes**, and `SP + 6` lands
exactly on the return address.  So `init_game` was entered at **0x052E**, executed `enter 2,0` and
`push si`, and ran on to 0x0556.

Therefore the earlier conclusion - that the first three statements are skipped - is **wrong**.  The records
for 0xBB4E (`enter`), 0xBB60, 0xBB6E and 0xBB71 are simply not produced by the harness even though those
instructions execute (0xBB4E is one of the misses; the frame proves it ran).  Why `bplog`/`until` miss some
addresses in O09's segment while catching 0xBB76 is now an open harness question, not a code question, and
`_OvrInitExt(0,0)` / `_OvrInitEms(0,0,0)` are presumed to run as written.

The 187 KB far-heap difference therefore still needs a different explanation, and the next probe should not
rely on bplog for addresses in 0x0B62: read state instead (`__brklvl` before and after the two `_OvrInit*`
calls, via a halting `until` on 0xBB76 and 0xBB4E, or by peeking DGROUP after the asset stage).

## The 256-byte failure is not capacity: the heap still has ~224 KB and it grows fine

Sampling the Turbo C heap variables at three points in one run (`until 0BB76` for the second sample, then
resume and halt again):

```
                  heapbase  brklvl  heaptop  PSP   pages
at boot            2B8C      3FCA    9FFF    0813  00DF
after _OvrInit*    2B8C      3FCA    9FFF    0813  00DF     <- unchanged
after assets       2B8C      68AB    9FFF    0813  0183
```

Three conclusions follow, and they kill the previous theory:

1. **VROOMM's init reserves nothing.**  `__brklvl` is byte-for-byte identical (0x3FCA) before and after
   `_OvrInitExt` / `_OvrInitEms` / `ovr_init_base`.  The 187 KB was never an overlay-manager swap cache.
2. **The asset stage is what grows the heap**: 0x68AB - 0x3FCA = 0x28E1 paragraphs = **167,536 bytes**,
   consistent with the 73,999 + 13,904 + 49,152 byte allocations plus overhead.
3. **Growth works and the heap is not full.**  `PSP = 0x0813` exactly matches the original's, and
   `pages` (0xDF -> 0x183) equals `((brklvl + 1 - PSP + 0x3F) >> 6)` at *both* samples, so `sbrk`'s page
   accounting is self-consistent and its DOS resize calls are succeeding.  With `__heaptop = 0x9FFF` and
   `__brklvl = 0x68AB` there are 0x3754 paragraphs = **224,320 bytes** still free when
   `farmalloc(0x100)` returns 0.

So the failure is a **far-heap free-list defect, not exhaustion**: within the same run, `farmalloc` returns
a valid block for 0x11d0f, 0x3650 and 0xc000, and then returns 0 for 256 bytes.  A list that allocates
49 KB and then refuses 256 bytes is corrupt, not full.

Supporting detail: `stshAlloc`'s epilogue returns `dx = [bp-4]` (the raw `farmalloc` segment) with the
`mkp`-normalised offset in `ax`.  That is equivalent only while `farmalloc` returns offsets below 16, which
it does here (measured `AX=0004`), so the returned far pointer is fine - the corruption is inside the free
list that `farmalloc`/`farfree` maintain.

Next: halt at the failing allocation with OVC17 resident (so `stshAlloc` is mappable), and read
`cs:[0x1060]` / `cs:[0x1064]` (`__fmalloc_first` / `__fmalloc_rover`) together with the first free block's
header `{size at +0, next at +2}`.  A bad size/next there names which free corrupted the list - the prime
suspect being `stshFree` -> `farfree` on the staging buffer in `fmReadIntoHimem`, which runs immediately
before the 256-byte request.

## The far-heap free list at the failing request: one 64-byte block, and the list is well formed

With OVC17 resident (so `stshAlloc`/`fmOutOfMemory` are mappable) the CPU was halted at
`fmOutOfMemory` (0x05EB:0x1604 -> linear 0xF6E4), i.e. immediately after `farmalloc(0x100)` returned 0.
State at that exact instant:

```
DGROUP 2017:  heapbase=2CFA  brklvl=721D  heaptop=9FFF  PSP=0813  pages=01A9
              ((brklvl+1-PSP+0x3F)>>6) = 01A9          (equal -> no resize is needed)
              free paragraphs above the break = 2DE2  (187,104 bytes)

cs:[0x1060] __fmalloc_first = 7219
cs:[0x1064] __fmalloc_rover = 0000
free block @7219:  size=0004 (4 paragraphs = 64 bytes)  next=7219 (self -> end of list)
```

Two earlier explanations are now excluded:

* **Not capacity** - 187 KB are free above the break and `pages` already matches what the requested break
  would need, so no DOS resize is even required.
* **Not a corrupt list** - the list has exactly one node, its size (4) and terminator (next == itself) are
  coherent, and `__fmalloc_first` points at it.  Nothing is dangling.

So `farmalloc(0x100)` behaves *correctly* up to the point where it must grow the heap, and the grow path is
where it returns 0.  Confirmed statically: `lcall 0,0x12b4` really is `_FARMALLOC`, and with
`__fmalloc_rover == 0` its only possible route is

```
12E9 mov dx, cs:[0x1064] / 12EE or dx,dx / 12F0 je 0x1304   ; rover == 0 -> grow
1304 call 0x122d / 1307 jmp 0x1328                          ; return whatever grow returns
```

The overflow exits (`12D0 jb 0x1313`, `12D2 test dx,0xfff0 / jne 0x1313`) cannot apply because the size's
high word is 0.

`until 0xF363` (grow's `xor ax,ax; cdq; ret` at 0x1283) did **not** fire, but the harness is already known
to miss addresses in these segments, so that result is inconclusive rather than a refutation.

Next, and specifically not via `until`/`bplog`: halt at the `farmalloc` call site in `stshAlloc`
(0x05EB:0x06CF, linear 0x0E7AF) and **single-step** through `_FARMALLOC` -> `0x122d` -> `0x1547`, printing
AX/DX each step.  That follows the exact failing path and shows the first instruction whose result makes
`farmalloc` return 0.

## Confirmed: the failure is the 7th farmalloc, and `step` cannot advance from a halted CPU

Enumerating the `lcall farmalloc` sites inside `stshAlloc` (`05EB:0x06CF`, linear `0x0E7AF`) by re-arming
`until 0x0E7AF` and resuming, the requested sizes come out in order:

```
call 0   0x000014
call 1   0x00001C
call 2   0x00001C
call 3   0x011D0F
call 4   0x003650
call 5   0x00C000
call 6   0x000100     <- returns 0
```

so the failing request is the seventh, and the first six all succeed.  Together with the free-list dump
(one coherent 4-paragraph node at 0x7219, rover 0) and the heap bounds (brklvl 0x721D, heaptop 0x9FFF,
187 KB free, `pages` already matching), the grow path is the only place left.

**Harness limitation found:** `step N` cannot be used to walk that path from an `until` halt.  The hook
runs *before* each instruction and does

```c
if (g_steps > 0 && !g_halted) {
    if (--g_steps == 0) harness_hit("STEPS done");
}
```

and `harness_hit` blocks in `while (g_halted) Sleep(5)` until a `run`.  Because an `until` hit leaves
`g_halted = true`, a following `step N` decrements the counter but never executes anything - every `regs`
read returns the same CS:IP (measured: 160 identical lines at `0E0E:06CF`).  `step` only advances while the
CPU is running, and `step N` needs N = instructions + 1 because the first hook entry is consumed before the
first instruction executes.

So the next attempt must either (a) clear the halt with `run` and arm `step` in the same breath, or
(b) avoid stepping altogether: arm `until` on the intermediate addresses of one *specific* allocation by
first running the six earlier allocations normally, then arming 0xF30D (grow entry, 0x122D), 0xF650 (sbrk
failure, 0x1570) and 0xF572 (sbrk commit, 0x1492) for the seventh only, reading AX/DX at each hit.

## Traced: sbrk refuses the extension and `commit` is never called

Instrumenting the whole path with `bplog` (correct linears: the CRT helpers are in `_TEXT`, so
`0x8230 + offset`, not in OVC17) gives the complete sequence.  The three successful large allocations all
walk `grow -> sbrk -> commit -> after farmalloc`:

```
farmalloc call  [sp]=1D0F    AX=0001
grow 122D       AX=11D2                    ; need in paragraphs
sbrk 1547       AX=1D20                    ; need in bytes
commit 1492     AX=50E0                    ; the old brklvl segment
after farmalloc AX=0004 DX=50E0

farmalloc call  [sp]=3650
grow 122D       AX=0366
sbrk 1547       AX=3660
commit 1492     AX=62B2
after farmalloc AX=0004 DX=62B2

farmalloc call  [sp]=C000
grow 122D       AX=0C01
sbrk 1547       AX=C010
commit 1492     AX=6618
after farmalloc AX=0004 DX=6618
```

The failing 256-byte request stops **inside `sbrk`**, before `commit`:

```
farmalloc call  [sp]=0100    AX=0000
grow 122D       AX=0011                    ; 0x11 paragraphs
sbrk 1547       AX=0110                    ; 0x110 bytes
sbrk fail 1570  AX=0000 DX=0011            ; sbrk's own failure exit
grow fail 1283  AX=FFFF DX=FFFF            ; grow returns -1
after farmalloc AX=0000 DX=0000
fmOutOfMemory   ...
```

So the DOS resize is **never attempted**: `sbrk` jumps to its failure exit at 0x1570 before the
`call 0x1492` commit at 0x15BE.  `sbrk`'s checks are

```
1564 cmp dx,0xf / 1567 jl 0x1578 / 1569 jg 0x1570    ; new address must fit in 20 bits
156B cmp ax,0xffff / 156E jbe 0x1578
1596 call 0x6ef / 1599 jb 0x1570                     ; new < __heapbase -> fail
15A6 call 0x6ef / 15A9 ja 0x1570                     ; new > __heaptop  -> fail
```

and at the OOM halt `__heapbase = 2CFA:0000`, `__brklvl = 721D:0000`, `__heaptop = 9FFF:0000`, so a
0x110-byte extension to 0x722E0 lies inside both bounds and none of these tests should fire.

The log also shows `sbrk` failing once *immediately after* the 0xC000 allocation and then succeeding again
through `farmalloc`'s init path (0x11C9, return addresses 0x11EF and 0x1208):

```
sbrk 1547   AX=6618 DX=0006   [sp]=11EF
sbrk fail   AX=27CE DX=0E15   [sp]=7FC5      <- fails with a large new address
sbrk 1547   AX=0040 DX=FFFF   [sp]=1208
commit 1492 AX=7219 DX=0000   [sp]=15C7      <- then succeeds and sets brklvl = 0x7219
```

so the break ends up at 0x7219 through the *init/alignment* path, and the very next request cannot extend
it.  The state `sbrk` compares against is therefore inconsistent by the time of the palette allocation,
not merely short of memory.

Next: capture the four words `sbrk` compares (`__heapbase` 0x87/0x89, `__heaptop` 0x8F/0x91 and the
computed new value) at the `sbrk fail` hit itself - i.e. `bplog` cannot show them, but `until 0x9777`
(sbrk entry) on the failing call followed by peeking DGROUP and [bp+4]/[bp+6] gives all of them at the
moment of the comparison.

## Root cause: DS is 0x7219 (a heap block segment) at the failing sbrk, not DGROUP

Reading the one register not yet checked explains the whole failure.  Walking the `sbrk` calls and printing
`DS` shows every earlier call running with DS = DGROUP 0x2017, and **only the palette's call with DS set to
the far-heap block segment 0x7219**:

```
sbrk  0 ret=1242  DS=2017  heapbase=2CFA brklvl=4138 heaptop=9FFF
sbrk  1 ret=1242  DS=2017  heapbase=2CFA brklvl=50DA heaptop=9FFF
sbrk  2 ret=1242  DS=2017  heapbase=2CFA brklvl=50DC heaptop=9FFF
sbrk  3 ret=1242  DS=2017  heapbase=2CFA brklvl=50DE heaptop=9FFF
sbrk  4 ret=1242  DS=2017  heapbase=2CFA brklvl=50E0 heaptop=9FFF
sbrk  5 ret=1242  DS=2017  heapbase=2CFA brklvl=62B2 heaptop=9FFF
sbrk  6 ret=1242  DS=2017  heapbase=2CFA brklvl=6618 heaptop=9FFF
sbrk  7 ret=11EF  DS=2017  heapbase=2CFA brklvl=7219 heaptop=9FFF
sbrk  8 ret=1208  DS=2017  heapbase=2CFA brklvl=7219 heaptop=9FFF
sbrk  9 ret=1242  DS=7219  heapbase=2CFA brklvl=721D heaptop=9FFF   <- palette
```

`sbrk` reads its heap variables with plain DS-relative accesses (`154D mov ax,[0x8d]`, `158E mov cx,[0x89]`,
`159E mov cx,[0x91]`).  With DS = 0x7219 those reads return whatever is at `7219:0x8B` etc., not
`__brklvl` - so `new` comes out as 0x110 and the `jb` test rejects it.  That matches the recorded failure
registers exactly: after the normalising compare helper `0x06EF`, `DX:AX = 0011:0000`, i.e. the value
tested was **0x110** (the size) rather than the new break.

The bounds themselves are correct all along (`__heapbase 2CFA`, `__brklvl 721D`, `__heaptop 9FFF`), so this
is purely a **DS-hygiene defect**, not stale heap state.

Where DS is lost: `farmalloc` saves the caller's DS at `12C3 mov word ptr cs:[0x1066], ds` and restores it
at `1328 mov ds, word ptr cs:[0x1066]`, while `grow`/`sbrk` and the free-list walk freely do `mov ds,dx`
(`125A`, `12F4`).  Since `sbrk` sees DS = 0x7219, the value `farmalloc` saved must already have been
0x7219, i.e. the caller of `farmalloc` entered with DS pointing at the heap block - which happens right
after `farmalloc`'s own init path (0x11C9, the calls with return addresses 0x11EF and 0x1208) ran and left
DS changed.

Next: find the DS write between the init path and the palette allocation - `mov ds,dx` at `125A` (grow) and
`12F4` (walk) are the only candidates inside the CRT, and `farmalloc`'s exit at 0x1328 normally undoes them.
If a return path skips 0x1328 (the `1283 xor ax,ax / cdq / ret` failure exit returns through a different
route than expected, or `0x1228 ret` from init is followed by a `jmp` that bypasses the restore), DS leaks
to the caller and the next allocation reads heap variables from the wrong segment.  Fixing that restore is
what should let the palette allocation succeed and `init_game` reach call #20 `init_buffers`.

## DS leak fixed in stshFree - and the free itself is separately harmful

`stshFree` now saves and restores DS around the runtime free (`asm { mov savedDS,ds }` / `asm { mov
ds,savedDS }`), which compiles to `061B mov [bp-2],ds` ... `0652 mov ds,[bp-2]`.  That is a genuine invariant
restoration: in the large model every other function assumes DS = DGROUP for its globals, and the leak was
measured precisely - `stshAlloc` was entered with DS = 0x7219 (a heap block segment) for the palette
request while all six earlier calls had DS = DGROUP 0x2017, and the caller was O09
(`init_grayscale_palette`, retCS 0B62).

**The experiment that located it.** Disabling the `stshFree(handle)` in `fmReadIntoHimem` entirely
restores DS to 0x2017 at the palette's `stshAlloc` **and** lets `init_game` get past the call:

```
#14  post-site 0BC18  (call #16)
#15  post-site 0BC25  (call #17)
#16  post-site 0BC2D  (call #18)   <- init_grayscale_palette returns
```

That is the first time call #18 has ever completed.

**But restoring DS alone is not enough.** With the free present and DS preserved, the palette's
`farmalloc(0x100)` still returns 0:

```
after farmalloc  AX=0000 DX=0000  [sp]=0100     ; palette request
after fa(1)      AX=0000 DX=0000  [sp]=0001
```

while with the free elided the same request succeeds.  So the free has a **second** effect beyond DS: it
leaves the far-heap free list in a state where a 256-byte request cannot be satisfied, even though the
block it releases is 49 KB.  That points at the handle passed to `farfree` not being the block pointer
`farmalloc` returned - `stshAlloc` returns a `mkp`-normalised far pointer, and `farfree` needs the original
`seg:ofs` pair.

So the remaining defect is narrow: make `fmReadIntoHimem` free the staging buffer with the exact pointer
`farmalloc` produced (keep the raw pair alongside the normalised one), then the release both preserves DS
and returns a usable block, and `init_game` should reach call #20 `init_buffers`.

## The staging buffer is freed with segment 0x661A but was allocated at 0x6618

Logging `stshFree` and `stshAlloc` entry arguments (OVC17 resident, so both are mappable; the `__cdecl16far`
arguments sit at `[esp+4]`/`[esp+6]`) gives the whole allocation/release sequence of the asset stage:

```
stshAlloc entry  ret=0B62:058A  arg1=0000:FA0F    (init_game's 64 KB stash)
stshAlloc entry  ret=385A:001F  arg1=0000:0014
stshAlloc entry  ret=385A:001F  arg1=0000:001C
stshAlloc entry  ret=385A:001F  arg1=0000:001C
stshAlloc entry  ret=2F0B:0184  arg1=0001:1D0F
stshAlloc entry  ret=393A:0548  arg1=0000:3650
stshAlloc entry  ret=0E0E:0CA3  arg1=0000:C000    <- the staging buffer, from fmReadIntoHimem
stshFree  entry  ret=0E0E:0DAF  arg1=661A:0004   <- released with segment 661A
stshAlloc entry  ret=0B62:26D9  arg1=0000:0100   <- the palette request
```

`farmalloc(0xC000)` hands the block out as `AX=0004 DX=6618`, i.e. **segment 0x6618**, and the release is
made with **segment 0x661A** - two paragraphs higher.  Freeing a pointer that was never allocated walks the
far-heap list with a bogus header, which is exactly why the following 256-byte request cannot be satisfied
even though 187 KB are free.

The +2 shows up consistently (`mkp` was also seen returning `DX=6619` where `farmalloc` gave `6618`), so the
offset comes from `stshAlloc`'s pointer construction, not from the caller: the returned `seg` is
`farmalloc.seg + (ofs >> 4)` with an `ofs` that is not the 4 that `farmalloc` returned.

Next: read `[bp-4]`/`[bp-6]` (`ofs`/`ofs_00`) inside `stshAlloc` at the `lcall mkp` for this call and
compare with `AX=0004 DX=6618`; the fix is in how `stshAlloc` carries `ST_OFF(ST_SEG(blk))` from
`farmalloc` into `mkp`, so the released pointer equals the allocated one and the free returns a usable
block.

## Correction: the release handle DOES match the allocation - the free simply does not re-link the block

The previous note claimed the staging buffer was freed with segment 0x661A while `farmalloc` returned
0x6618.  That was a **stale-build artifact**: 0x6618 came from a probe run against an older binary.  With
the `after farmalloc` site computed correctly for the current build (`stshAlloc` starts at 0x0E0E:0x0657,
its `lcall farmalloc` is at 0x06D7 and the `add sp,8` at 0x06DC -> linear 0x0E7BC; the earlier script used
0x06D4, which is the last `push`, so it recorded pre-call registers), the same run shows the pair matching
exactly:

```
stshAlloc        arg(size)=0000:0014
after farmalloc  block  =50DC:0004
stshAlloc        arg(size)=0000:001C
after farmalloc  block  =50DE:0004
stshAlloc        arg(size)=0000:001C
after farmalloc  block  =50E0:0004
stshAlloc        arg(size)=0001:1D0F
after farmalloc  block  =50E2:0004
stshAlloc        arg(size)=0000:3650
after farmalloc  block  =62B4:0004
stshAlloc        arg(size)=0000:C000
after farmalloc  block  =661A:0004      <- the staging buffer
stshFree         handle=661A:0004      <- released with exactly that pair
stshAlloc        arg(size)=0000:0100
after farmalloc  block  =0000:0000      <- palette request still fails
```

So the pointer construction is correct, `stshAlloc` returns what `farmalloc` handed out, and the release is
made with the right handle.  The defect is therefore **inside the runtime free**: releasing the 49 KB block
does not put it back on the free list.

That is consistent with the free-list dump taken earlier (at the palette's failure the list held a single
4-paragraph node at 0x7219 and `__fmalloc_rover` was 0, i.e. the 49 KB block was never linked), and with the
fact that eliding the free makes the palette allocation succeed.

Next: read `cs:[0x102d]` (`__fmalloc_data_seg`) and compare it with the block's segment 0x661A at the moment
of the release.  `free` (0x116B) branches on that comparison -

```
1175 mov dx,[bp+8] / 1178 or dx,dx / 117A je 0x118b
117C cmp dx, cs:[0x102d] / 1181 jne 0x1188
1183 call 0x1037          ; same heap
1188 call 0x109a          ; different heap
```

- so if the block's segment does not equal `__fmalloc_data_seg` the wrong branch runs and the block is
handled as a foreign segment, which is exactly the "not re-linked" symptom.

## `farfree` is at 0x11A0, and it branches on `cs:[0x1062]`

Another address correction, and it invalidates the previous probe: the function `stshFree` actually calls is
`_FARFREE` at **`0000:11A0`** (the map confirms `_FARFREE 0000:11A0`), not `_FREE` at `0x116B`.  So arming
`0x939B`/`0x9267`/`0x92CA` recorded nothing because those are `_FREE`'s body.  The real shape is

```
11A0 push bp / mov bp,sp / push si / push di
11A5 mov word ptr cs:[0x1066], ds      ; save DS
11AA mov dx,[bp + 8]                   ; the handle's segment
11AD or dx,dx / 11AF je 0x11C0         ; null segment -> return without freeing
11B1 cmp dx, word ptr cs:[0x1062]
11B6 jne 0x11bd
11B8 call 0x106C                       ; linear 0x929C - "same heap" branch
11BD call 0x10CF                       ; linear 0x92FF - "foreign heap" branch
11C0 mov ds, word ptr cs:[0x1066]
11C5 pop di / pop si / pop bp / retf
```

Re-arming `0x93D0` (entry), `0x929C` and `0x92FF` produced **one** record: `farfree entry`, with neither
branch recorded.  That is inconclusive on its own because the harness is known to miss addresses in these
segments; it does show that exactly one `farfree` call happens during the asset stage.

Post-run CRT state (text-segment variables):

```
cs:[0x102D] = AA20     (not a heap segment)
cs:[0x1060] = 721B     __fmalloc_first
cs:[0x1062] = 721B     the value farfree compares the handle against
cs:[0x1064] = 0000     __fmalloc_rover
```

The staging block was `0x661A:0004`, i.e. segment 0x661A, which differs from `cs:[0x1062] = 0x721B`, so
`farfree` would take the "foreign heap" branch and the block would not be linked into the ordinary list -
the observed symptom.  But those are *end-of-run* values, read after the palette's failed retries and
`fmOutOfMemory`, so they do not prove the value at the moment of the release.

Two harness facts worth keeping (both cost a run each): `_FREE` (0x116B) and `_FARFREE` (0x11A0) are
different functions, and the 8-byte CRT heap block has its next pointer at `+6` while `+2` is the chain
back-link - reading `[2]` as "next" mis-describes the list.

Next: read `cs:[0x1062]` **at the release** rather than after the run - halt at `farfree`'s entry
(0x93D0) on the call whose `[bp+8]` is 0x661A, then peek 0x9292 in that same stop.  If it differs from
0x661A there, the fix is in what `farmalloc`'s grow leaves in `cs:[0x1062]`; if it matches, the block is
being rejected inside the branch body (0x106C) instead.

## At the release, the handle and cs:[0x1062] both match - the branch selection is not the bug

With the addresses derived in-run from the map (and the load base applied - `_FARFREE` is `0000:11A0`, so
its runtime linear is `(0+0x823)*16 + 0x11A0 = 0x93D0`, not `0x11A0`, which is the IVT), halting at
`farfree`'s entry and reading both the stacked handle and `cs:[0x1062]` in the same stop gives:

```
farfree  0  handle=661A:0004   cs:[0x1062]=661A   match=yes
```

and that is the only `farfree` call in the whole asset stage.  So:

* the released pointer **is** the block `farmalloc(0xC000)` handed out (`661A:0004`, unchanged);
* `cs:[0x1062]` equals that segment **at the release**, so `farfree` takes `call 0x106C` - the same-heap
  branch - and not the foreign-heap branch at `0x10CF`.

This eliminates the branch-selection hypothesis and corrects the previous note, whose `cs:[0x1062] = 0x721B`
was *end-of-run* state read after the palette's failed retries.

The block is nevertheless not re-linked: at the end of the run `__fmalloc_first = 0x721B`, which is exactly
the paragraph just past that 0x661A + 0xC01 block, i.e. the list starts where the freed block would end
rather than at the block itself.  So `call 0x106C` runs and does not put the block back on the list.

`0x106C` is therefore the remaining suspect.  Note that disassembling it from the *flat* build decodes as
`xor word ptr [bx+si],dx` at 0x106C, which is not a valid entry - the flat build's `_TEXT` layout differs,
so the body must be read from the overlay build that is actually running (the same build whose `_FARFREE` at
0x11A0 was confirmed by the map).

Next: dump the running overlay's `_TEXT` around 0x1060..0x11A0 and disassemble the branch-A body from its
real boundary, then compare it with the original's `free` to see what the recovered/branch path omits when
the block being freed is the last one in the heap (the 0xC000 block ends exactly at the current break).
