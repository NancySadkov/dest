/*
 * ovc01_driver.c - the low-level driver overlay, original 2d63:0000 - 2d63:0c15 (60 routines).
 *
 * Every routine of this segment is hand-written assembly (no compiler frames, BP reused as a
 * counter, near helpers sharing the caller's frame, INT 10h/16h/33h/2Fh/66h wrappers), so the
 * code lives in ovc01asm.asm and is transcribed instruction for instruction.  The prototypes
 * are in p01.h.  This file is intentionally empty.
 */
#include "recovered.h"
