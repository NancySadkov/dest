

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
