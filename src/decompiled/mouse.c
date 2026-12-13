/*
 * mouse.c - the mouse driver glue, original 138e:0002 - 138e:01ca (3 routines).
 *
 * All three routines are hand-written assembly that keeps its data (the event handler's
 * private stack and the saved DS/SS/SP) in the code segment, so the code lives in
 * mouseasm.asm and is transcribed instruction for instruction.  The prototypes are in
 * pmouse.h.  This file is intentionally empty.
 */
#include "recovered.h"
