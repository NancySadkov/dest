# Why the flat build cannot reach `_INIT_BUFFERS`

Measured 2026-12-02 on the default (flat) link, `REBUILT.EXE` load image 500,544 bytes,
66 modules, `LINK.LOG` 0 errors.

## The numbers

Turbo C keeps its far-heap control words in DGROUP:

```
0x87 __heapbase (offset, segment)   0x8b __brklvl   0x8f __heaptop
```

Startup stores the offset halves at 0x87/0x8b/0x8f and the segment halves at 0x89/0x8d/0x91, so the
segment words are the ones that move; reading only the offset word shows 0 and is misleading.

`tmp/probe_heap2.py` reads all three pairs:

```
boot   heapbase=7BEF:0000 brklvl=7C13:0000 heaptop=9FFF:0000
       used 576 bytes, free 147,136 bytes

end    heapbase=7BEF:0000 brklvl=9D8D:0000 heaptop=9FFF:0000   ("Error 20")
       used 137,696 bytes, free 10,016 bytes
```

The allocation that cannot be satisfied is `fmReadIntoHimem`'s staging buffer:

```
_STSHALLOC 0xC000  <- _FMREADINTOHIMEM+0xDC
```

`0xC000` = 49,152 bytes.  At the failure point there are **10,016** bytes free - a shortfall of
~39 KB.  The game stops earlier, in `stshAlloc`'s own out-of-memory path (`stExit(0x14)`, screen
"Error 20"), because the arena cannot find a contiguous block of that size.

## Why moving data out of DGROUP does not help

`__heapbase` is 0x7BEF, i.e. roughly 21 KB *past* the end of the DGROUP segment (0x66BE), and
`__heaptop` is the top of the DOS memory block (0x9FFF).  The heap therefore starts above the whole
resident image, not at the end of DGROUP's used bytes.  Shrinking DGROUP only moves bytes from one
part of the image to another.

This was measured, not assumed.  Moving six large objects that the original keeps in their own
segments (`StshNames` 2176, `GRecords` 900, `GTileRecords` 512, `GLeaderSheets` 320, `MiceSaveBuf`
289, `GfxRndBytes` 256 - 4,453 bytes total) out of DGROUP with the `far far` form:

```
DGROUP data end        0xB2F8 -> 0xA192     (-4,454, as expected)
REBUILT.EXE            500,544 -> 505,150   (+4,606: the objects became separate,
                                             paragraph-aligned, file-backed segments)
free heap at failure   10,016 -> 7,840      (-2,176: the heap starts above the image)
```

`diff_dgroup`, `compare_state` (787 identical / 0 different) and `grep_checks` were unchanged by the
move, so it bought nothing and cost heap; it was reverted.

## Consequence

Reaching `_INIT_BUFFERS` requires the resident image to shrink by ~39 KB.  The only mechanism that
does that is the original's overlay structure: the reference `STRONG.EXE` has a 128,032-byte DOS
load image and keeps the remaining ~383 KB as VROOMM overlays.  With the overlay link the image is
118-137 KB, which leaves the ~490 KB heap the game expects.

That is why the overlay build is the only route to `_INIT_BUFFERS` / `GUnitCount`, and why it is
currently parked: on `WITH_OVERLAY=1` the run stops in VROOMM ("Runtime overlay error") while
reloading module O20, or bounces between `0x0040:1DB0` (`FF FF FF FF`) and an `iret` at
`0x4CCE:000F`.  VROOMM's own state word is `[0x10]=0x01` (initialised, non-EMS) and
`_OvrInitExt(0,0)` returns 0, so the manager is up; the failure is inside the library's swap path.

Per AGENTS.md the VROOMM runtime is the toolchain's business, so the flat build's heap ceiling is
not something to chase further by reshuffling data.


## Checked and rejected: the repeated code blocks in O44_SEG

A duplicate scan of the image reports 64-byte windows repeating at 0x300 intervals.  They are in
O44_SEG (ovc44_strong_dat.c), not O46 as an earlier offset/paragraph mix-up suggested.  Comparing
the whole 768-byte neighbourhoods shows six *distinct* blocks (six different MD5s) that share their
setup code - i.e. six similar routines, not one routine emitted six times.  There is therefore no
reclaimable duplication there, and the stshAllocStub loop is not a code-size lever.

## Overlay link checked: the module table and file offsets are correct

The `WITH_OVERLAY=1` build (load image 143,760, 362,976 bytes of overlays) was instrumented to settle
whether the O20 reload failure is a link defect or VROOMM's runtime.

VROOMM installs its INT 3F handler at `map 06D2:04F0`; `__INITMODULES` (06D2:0297) walks 8-byte
entries at `manager_ds:0x1A0` testing bit 1 of the word at +4.  Reading that table at runtime gives
104 overlay entries, and every one matches `REBUILT.MAP`.  For O20:

```
map  1459:0000 0020 O20_TEXT     -> table (0x1C7C, 0x20)    [0x1C7C = 0x1459 + base 0x823]
map  145B:0000 0093 O20_SEG      -> table (0x1C7E, 0x93)
map  3E52:0000 2702 O20_SEG :OVY -> body at image-relative 0x3E520, length 0x2702
```

The `:OVY` offsets in the map are *image-relative*; the file offset is `cparhdr * 16 + offset`, and
the overlay build's `cparhdr` is 0x1A0 (0x1A00 bytes).  So O20's body is at file
`0x1A00 + 0x3E520 = 0x3FF20`.  Trapping INT 21h shows VROOMM doing exactly that:

```
lseek h=0005 off=003FF20 whence=0     ; O20_SEG
read  h=0005 len=028F4 to 2A97:0000   ; >= the 0x2702 body
```

and all seven observed seeks equal `0x1A00 + :OVY start` (0x3C380 = 0x1A00 + 0x3A980 for O17_SEG,
0x63CD0 = 0x1A00 + 0x622D0 for O44_SEG, ...).  The loaded bytes are real code: the body starts with
`enter 0x308,0`, and the stub's requested offset 0x59D lands on `55 8B EC` (push bp; mov bp,sp; push
si) at file 0x404BD.

So the table entry, its length and the file offset are all right - the reload failure is inside
VROOMM's swap/relocation path, not a defect in our link.

## Instrumenting VROOMM's load path: the current overlay build fails differently

Log-only watches (the bplog ring records AX/DX, so no halting breakpoint is needed) were armed at
`INT 3F` dispatch 06D2:04F0, `__READOVRDISK` 06D2:04C2, `__SWAPOVERLAY` 06D2:0D0D,
`__CHECKOVERLAY` 06D2:088F, the loader call site 06D2:05CD/05D2 (AX = result, CF = error), the
error jump 06D2:0616, the six `ljmp 0:0x27b` fatal throws in _OVRTEXT_, and `__EXIT` (0000:0340 in
the overlay link - it moves between links).

One 120 s run with the configuration prompt answered:

```
INT3F dispatch      95-297 calls
__READOVRDISK       25-81 calls
__SWAPOVERLAY      104-315 calls
after loader        every call returns with CF clear (AX = the loaded segment)
0x0616 error jump   0
six fatal throws    0
__CHECKOVERLAY      0
__EXIT              0
parked              CS=0000 EIP=003D  (post-DOS-terminate state)
```

So with the current 143,760-byte resident overlay link the failure is no longer "Runtime overlay
error": every overlay request is satisfied, none of VROOMM's fatal throws is taken, and the program
terminates during startup through DOS rather than through `__EXIT`.  The earlier error message
belonged to the smaller 132 KB-resident link, so the symptom is link-size dependent and again sits
inside VROOMM's own state machine rather than in our code.

Note also that the run needs the "ENTER: use previous configuration" prompt answered; a single key
2.5 s after start is too early and leaves the build sitting at that prompt.

## The original's heap, measured - and the allocation sizes it uses

`scripts/probe_orig_heap.py` runs the *original* `game/STRONG.EXE` under the same DOSBox-X harness and
reads Turbo C's heap pointers while its configuration menu is on screen.  DGROUP is located by
searching conventional memory for three known DGROUP strings (`"Sound (1."` at 0x5f00,
`"strong.sav"` at 0x5e30, `"Demo cancelled."` at 0x7165); all three resolve to the same segment, so the
reading does not depend on which segment DS happens to hold.  The search uses the harness `dump`
command because `peek` returns at most 64 bytes per call.

```
original   DS=1C33  heapbase=26BE:0000  brklvl=37E1:0000  heaptop=9FFF:0000
           used at the configuration menu: 70,192 bytes
           free:                          426,464 bytes
           total heap capacity:           496,656 bytes
rebuild    DS=66BE  heapbase=7BD5:0000  heaptop=9FFF:0000
           free at boot:                  147,552 bytes
           free at the failure:            10,432 bytes
           total heap capacity:           148,128 bytes
```

So the original has ~348 KB more heap than the flat rebuild - the rebuild's resident image is 500,126
bytes against the original's 128,032, and the heap starts above the image.

## Is the 0xC000 staging request genuine, or does our stshInit over-allocate?

Both halves check out in the original's own code, found by searching its binary for the immediate
encodings Turbo C emits for these calls (`push 0 / push size`):

```
                                     original  rebuild
stshAlloc(0x11d0f)  push 1,0x1d0f         2       1     (the original also reads 0x11d0f)
stshAlloc(0x3650)   push 0,0x3650         1       1
staging  0xc000     push 0,0xc000         2       2
stshAlloc(0x1c)     push 0,0x1c           5       5
```

The 0xC000 request is the original's own (`fmReadIntoHimem`'s staging buffer), and every other
allocation site in our `stshInit` uses the same size as the original's code.  Our start-up therefore
does **not** allocate more than the original: it allocates the same ~136.6 KB (0x1c + 0x11d0f + 0x3650
+ 0xc000) that the original does, and the original succeeds only because it starts with 426 KB free
instead of 147 KB.

That leaves the resident image size as the single cause, which is the overlay link's job.

## The overlay build's "exit": a far call through a near-typed XMS pointer

The overlay build used to appear to stop at `CS=0000 EIP=003D`.  The harness `cslog` (one line per CS
transition, with the instruction that caused it) shows that this was not an exit at all but a runaway:

```
79836  CS 2C14 -> 0000  lin 02C243  CS:2C14 EIP:0103  bytes CB 59 5D CB
79837  CS 0000 -> F000  lin 00003C  CS:0000 EIP:003C  bytes F4 00 70 00
79838  CS F000 -> 0000  lin 0FFEB7  CS:F000 EIP:FEB7  bytes CF 00 00 00
79840  CS 021E -> 4E65  lin 0021E5  CS:021E EIP:0005  bytes 00 00 00 00
79842  CS 6A00 -> 4E65  lin 0A0000  CS:6A00 EIP:36000 bytes FF FF FF FF
```

`2C14:0103` is a `retf` that popped a far-return segment of 0; execution then walked the interrupt
vector table and VGA memory.  Runtime segment `1D91` is the `UTIL_SEG` stub (map `156E`, `STUBSEG`),
so the failing overlay is `UTIL`.

Disassembling `UTIL_SEG+0x00F8` in our link:

```
00F5 push 0x1000
00F8 mov  ax,[0x9076]        ; xms_driver.ofs
00FB xor  dx,dx              ; <-- segment zero
00FD push cs
00FE push 0x104
0101 push dx
0102 push ax
0103 retf                    ; far call to 0:ofs
```

The source was `(*(code *)xms_driver.ofs)(0x1000);` and `typedef unsigned short code();` declares a
**near** function type.  In the large model that cast takes only the far pointer's offset, so the
compiler emits a call through `CS`/segment 0 instead of the stored far pointer.

The original does it correctly, which also gives the command bytes:

```
50EA add ax,0x3ff / adc dx,0 / mov bx,0x400 / div bx / xchg dx,ax
50F6 mov ah,9
50F8 lcall [0x43]            ; DGROUP:0x43 holds the driver's offset and segment
...
7047 mov ah,0xb              ; move extended memory block
704D lcall [0x43]
```

Five sites had the bug.  Each now calls through `MK_FP(xms_driver.seg,xms_driver.ofs)` with its
original command: `AH=9` with `DX` = the rounded-up KB size for `stshInit_scan` (whose result is the
handle, not the size), and `AH=0x0b` for the four move helpers.

After the fix the runaway is gone.  A `cslog` run now shows 79,893 transitions ending at a normal
`INT 21h` (`AH=3F`, a file read at `0823:079B`) instead of executing segment 0, and the emulator itself
stays alive (verified separately).  The harness socket closes at ~2.4 s, so the post-fix screen has not
been captured yet - that is the next measurement, not a new crash.

For completeness: overlay bodies do contain 669 far transfers to segment 0 (calls into resident code,
`9A xx xx 00 00`).  Those are relocated by VROOMM and work - the crash was the dynamic call through a
near-typed pointer, which no relocation can fix.

## The emulator "exit" was DOSBox-X's own E_Exit, not the game

After the XMS fix the overlay build's emulator process disappeared ~5.8 s after the configuration
screen.  Launching the emulator directly (so its stdout and exit code are visible) shows why:

```
LOG: E_Exit: DOS:0x65:Unhandled country information call 87
```

`E_Exit` shuts the emulator down.  The guest had executed `INT 21h` with `AH=0x65` (extended country
information) and an unimplemented subfunction `AL=0x87`.  Real DOS answers an unsupported subfunction
with `CF=1` and error 1 (invalid function), so the emulator now does the same instead of exiting:

```c
/* emulator/dosbox-x/src/dos/dos.cpp, AH=0x65 default case */
LOG(LOG_DOSMISC,LOG_ERROR)("DOS:0x65:Unhandled country information call %2X",reg_al);
reg_ax = 1;             /* DOS error 1: invalid function */
CALLBACK_SCF(true);
```

The instrumented emulator (`emulator/dosbox-x-mod.exe`) was rebuilt with this change
(`scripts/build_emulator.py`).  The DOSBox-X tree is untracked in this repository, so the change lives
in the working tree, not in a commit.

With that, the overlay build no longer dies at the configuration screen.

## Next overlay failure: a far return to segment 0x4900 after a file read

The run now reaches `CS=6A00`/`DS=0813` in a loop.  `scripts/analyze_cslog.py` finds the first bad
transition:

```
79890  CS 0823 -> F000  0823:079B  CD 21        ; INT 21h inside the runtime's read()
79891  CS F000 -> 0823  F000:D0E5  CF           ; iret back
79892  CS 0823 -> 4900  0823:07A7  CB B9 05 00  ; retf of read() -> segment 0x4900
79893  CS 4900 -> 4E65  4900:5652  63 4E 16 2C  ; executing data as code
79894  CS 4E65 -> 6A00  4E65:004A  9A 9B 08 00
79895  CS 6A00 -> F000  lin A0000  FF FF FF FF  ; VGA memory
```

`0823:079B` is the runtime's `read()` (`AH=3F`) and `0x07A7` is its `retf`.  The error path is balanced
(`push ax; call __DOSERROR`, whose epilogue is `ret 2`), and the two `push cs; call read` sites are
correct far-call emulations, so the far-return word was overwritten - most plausibly by the read
itself, i.e. our caller passed a buffer or count that overlaps the stack frame.  That is the next
measurement: log the caller's `[bp+6]` (handle), `[bp+8]` (buffer) and `[bp+0xc]` (count) at the read
that fails.

## fmReadIntoHimem read into segment 0

Arming `bplog` on the runtime's `read` wrapper (image `0823:25A4`, where the argument block is on the
stack) identified the failing call:

```
cs=0823 handle=0006 bufOfs=3FC5 bufSeg=0000 ss:sp=297A:0F5E
```

The buffer was `MK_FP(0, 0x3FC5)` - segment zero, i.e. the interrupt vector table and BIOS data area.
The source was

```c
plVar1 = (long *)read((int)retStorage,(long *)CONCAT22(plVar1,plStack_4),diArg);
```

in `fmReadIntoHimem`: `CONCAT22(chunkLength, position)` was used as the read buffer, and the count was
the leftover `DI` rather than the chunk.  The chunk length, the read result and a pointer segment were
all the one variable `plVar1`.

It now reads the chunk into the buffer `stshAlloc` returned (`pvStack_6`) with the chunk length, and
copies the bytes that actually arrived:

```
last call sites after the fix:
   handle=0006 bufOfs=0004 bufSeg=4E65  ss:sp=297A:0B96   (chunk 1)
   handle=0006 bufOfs=0004 bufSeg=5A65  ss:sp=297A:0B96   (chunk 2, same linear buffer)
   handle=0006 bufOfs=0004 bufSeg=639D  ss:sp=297A:0F5E   (chunk 3)
```

`4E65:0004 + 0xC000 = 5A65:0004`, so the segment advance is the correct normalisation of one linear
buffer, not three different destinations.

## The stack is still overwritten, but not by this read

The far return still lands on segment 0x4900.  Recording both the call site and `read`'s `retf`
(`0823:07A7`) shows the corruption directly:

```
call site: ss:sp=297A:0F5E   (return address 0823:25A7 on the stack)
retf     : ss:sp=297A:6576   retIP=2C9A retCS=4900
```

`SP` grew by 0x5618 between entry and the `retf`, and the return words were replaced.  That cannot come
from the read's own prologue/epilogue (a handful of `push`/`pop`) and the new buffer is nowhere near
SS:SP, so the next measurement is the `INT 21h` itself: log the count `CX` and the result `AX`/CF at
`0823:079D` for the failing read, and check whether DOS is writing past the buffer or whether an
earlier frame has already moved SP.

## The fatal INT 21h is reached with an already-destroyed stack

Logging the read helper's `INT 21h` (`0823:079B`), the instruction after it (`0823:079D`) and its `retf`
(`0823:07A7`) settles what the crash is - and it is not the read overwriting its own frame:

```
good:  INT  ss:sp=297A:0B90 AX=3F01 DX=0004  words=1D98 0BA8 25A7 0823
       POST ss:sp=297A:0B90 AX=C000 DX=0004
       RETF ss:sp=297A:0B94 AX=C000 DX=0004  words=25A7 0823 0006 0004
good:  INT  ss:sp=297A:0B90 AX=3F10 DX=0004
       POST ss:sp=297A:0B90 AX=5D0F DX=0004
       RETF ss:sp=297A:0B94 AX=5D0F DX=0004  words=25A7 0823 0006 0004
fatal: INT  ss:sp=297A:6572 AX=6587 DX=0004  words=0813 5052 2C9A 4900
       POST ss:sp=297A:6572 AX=0001 DX=0004
       RETF ss:sp=297A:6576 AX=FFFF DX=0004  words=2C9A 4900 830B 04C4
```

Two things follow:

* the fatal interrupt is `AX=6587` - the `AH=0x65` country-information call that made DOSBox-X's
  `E_Exit` fire.  It is not a call from our source (no `mov ah,65h` exists anywhere in the binary): the
  runaway executes the `CD 21` byte at `0823:079B` with `AH` left over from whatever ran before.
* at that point `SS:SP` is already `297A:6572` and the four words on the stack are
  `0813 5052 2C9A 4900`, not the `1D98 ... 25A7 0823` of a real read frame.  The read that follows is a
  *symptom*: the stack pointer moved from `0B94` to `6572` and the frame became garbage before the
  interrupt was executed.

The two chunk reads of the stash index (`C000` then `5D0F`, exactly `0x11d0f`) complete normally with
`AX` equal to the requested count.  The corruption therefore happens after `stshReadFile` returns, in
the code that follows it (`close`, then the `func_0x0007ffe0` allocations - the recovered
`push cs; call 0` allocator thunk in `stshAllocStub`).

That is the next place to instrument: log entry/exit of `func_0x0007ffe0` and `close` with their
`SS:SP`, to find which call returns with the stack already moved.

## Instruction-level trace of the last read

Logging `read`'s entry (`0823:0779`), the `push ds` at `0823:078F`, the `INT 21h`, the `pop ds`, the
`retf` and the wrapper's continuation (`0823:25A7`) gives the whole path, in order:

```
read entry  0823:0779  ss:sp=297A:0BAE AX=0005 DX=0110  words=25A7 0823 0006 47FE
078F push ds 0823:078F  ss:sp=297A:0BAC AX=0005 DX=0110
079B int 21  0823:079B  ss:sp=297A:0BAA AX=3F05 DX=47FE
079D pop ds  0823:079D  ss:sp=297A:0BAA AX=0004 DX=47FE
07A7 retf    0823:07A7  ss:sp=297A:0BAE AX=0004
25A7 wrapper 0823:25A7  ss:sp=297A:0BB2 AX=0004
...
read entry  0823:0779  ss:sp=297A:0B94 AX=C001 DX=0000  words=25A7 0823 0006 0004
079B int 21  0823:079B  ss:sp=297A:0B90 AX=3F01 DX=0004
079D pop ds  0823:079D  ss:sp=297A:0B90 AX=C000
07A7 retf    0823:07A7  ss:sp=297A:0B94 AX=C000
25A7 wrapper 0823:25A7  ss:sp=297A:0B98 AX=C000
read entry  0823:0779  ss:sp=297A:0B94 AX=5D10 DX=0000  words=25A7 0823 0006 0004
079B int 21  0823:079B  ss:sp=297A:0B90 AX=3F10 DX=0004
079D pop ds  0823:079D  ss:sp=297A:0B90 AX=5D0F
07A7 retf    0823:07A7  ss:sp=297A:0B94 AX=5D0F
25A7 wrapper 0823:25A7  ss:sp=297A:0B98 AX=5D0F
read entry  0823:0779  ss:sp=297A:0F5C AX=3FC6 DX=639D  words=25A7 0823 0006 0004
078F push ds 0823:078F  ss:sp=297A:6574 AX=6587 DX=639D  words=5052 2C9A 4900 830B
079B int 21  0823:079B  ss:sp=297A:6572 AX=6587 DX=0004  words=0813 5052 2C9A 4900
```

Every completed read has the pattern `entry -> 078F -> 079B -> 079D -> 07A7 -> 25A7` with `SP`
changing only by the words each instruction pushes.  The last "read entry" has no `078F`/`079B`/`07A7`/
`25A7` continuation of its own: the next record is `078F` with `SP=6574` and `AX=6587`, i.e. the
runaway.  So control leaves the straight line between `push bp` (0x0779) and the flags test (0x0787) -
a span of four instructions that cannot change `SP` - which means that entry record is a stray jump to
`read`'s entry with stale stack words (they happen to match the previous call's frame: handle 6,
buffer offset 4), not a real call from the wrapper.

The corruption therefore happens in the code that runs *after* the wrapper returns from the `0x5d0f`
read (`25A7` with `SP=0B98`), i.e. in the tail of `stshReadFile`/`stshInit`, before the runaway's stray
jump.  The next instrumentation point is that return: log the caller of `stshReadFile`
(`fmReadIntoHimem`, runtime `1C75:0C56`) on entry and exit with `SS:SP`, and the instructions of
`stshInit` that follow it.

## Instruction trace: the "last read" is misaligned execution, not a call

`tracerange 89A0 89E0` + `traceon` records the linear address of every instruction executed inside
`read`'s body.  Sixteen invocations were traced; fourteen follow the straight line

```
89A9 89AA 89AC 89AF 89B1 89B7 89BF 89C0 89C2 89C5 89C8 89CB 89CD 89CE ...
push bp / mov bp,sp / mov bx,[bp+6] / shl bx,1 / test [bx+87B8],2 / je 78F / push ds / mov ah,3F /
mov bx,[bp+6] / mov cx,[bp+0xc] / lds dx,[bp+8] / int 21h / pop ds / jb ...
```

The last one does not:

```
89A9 89AB 89AC 89AF 89B1 89B3 89B6 89B7 89B9 89BB 89BE 89BF 89C0 89C2 ...
```

After the `push bp` at `89A9` the next instruction is `89AB` - the *middle* of `mov bp,sp` (which is
`89AA`, two bytes).  From there the byte stream is consumed misaligned, which is why `mov ax,5` shows as
`89B9 89BB 89BE` and the `jmp 0x7a3` "falls through" to `push ds`.

So the last `read entry` record is not a call from the wrapper at all: execution entered `read`'s bytes
one byte early (`0x89A8`) and decoded them as different instructions.  That also explains `AX=0x6587` at
the `INT 21h` it eventually reaches and the `retf` to `0x4900`: everything after the stray jump is
garbage, and `read` itself is innocent.

The corruption is therefore a jump to `0x89A8` (one byte before `read`'s entry) from elsewhere.  The
next measurement is a short trace of the code that runs between the last good read
(`25A7 wrapper`, `SP=0B98`) and that jump - the tail of `stshReadFile`/`stshInit` - which requires
tracing the resident range around it for a brief window rather than `read`'s own body.

## The resident code is overwritten with stash-index data

Comparing the running image with `REBUILT.EXE` after the crash (peek at `0823:xxxx` vs the file at
`header + (linear - 0x8230)`) shows the code is no longer what was loaded:

```
089A0 (64 bytes) differing: 16
    +0x05 file 25 ram 65
    +0x06 file FF ram 4E
    +0x09 file 55 ram 65
    +0x0A file 8B ram 4E
    +0x0D file 5E ram 65
    +0x0E file 06 ram 4E
    ...
08230 (64 bytes) differing: 2
    +0x01 file 75 ram 98      <- the DGROUP relocation (1575 -> 1D98), expected
```

`0823:0775` onwards (inside `read` itself) has been replaced by data whose words are `0x4E65` - the
segment of the stash-index buffer, i.e. a table of far pointers.  That is why execution entered `read`
"one byte early": the bytes it decoded were no longer the function's instructions.

So the chain is: something writes the stash-index data over the resident image at linear
`0x89A5`..`0x89xx`; the next call to `read` starts decoding the overwritten bytes, runs wild, and the
runaway eventually issues `INT 21h` with `AH=0x65` and `retf`s to segment `0x4900`.

`bpwritel` (a halting write watch on `0x89A5`) is the right instrument, but the runs in which it was
armed did not reach the crash within the observation window (the sampled CPU state showed `CS=313A`,
`EDX=4E65`, i.e. still in the asset stage), so the writer is not yet captured.  The next attempt should
use `bplogl` (log-only, one line per write with the writer's `cs:ip` and return address) on the four
words at `089A5`, `089A9`, `089AD`, `089B1` and let the run continue for a full minute, then read the
emulator log for the first `MEMWRITE hit` line.
