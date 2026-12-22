/* Compiler environment: Turbo C++ library headers and a few portability macros. */
#ifndef ST_COMPAT_H
#define ST_COMPAT_H
/* Turbo C++ library headers: the program links CL.LIB, so its prototypes are the real ones. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mem.h>
#include <io.h>
#include <fcntl.h>
#include <dos.h>
#include <alloc.h>
#include <dir.h>
#include <conio.h>
#include <ctype.h>
#include <stdarg.h>
/* Turbo C++ 3.0 defines __TURBOC__, not __BORLANDC__; testing
   only the latter made `far` an empty macro here, so every far
   pointer degraded to a near one.  Turbo C also spells the
   conventions cdecl/pascal, and cdecl is the default. */
#if defined(__BORLANDC__) || defined(__TURBOC__)
#define __cdecl16far
#define __cdecl16near
#define __stdcall16far
#define __stdcall16near
#else
#define __cdecl16far
#define __cdecl16near
#define __stdcall16far
#define __stdcall16near
#define __cdecl
#define __pascal
#define __fastcall
#define far
#define near
#endif

/* <dos.h>'s MK_FP adds a near pointer to a _seg pointer, which rejects offsets that are themselves
   (far) pointers; this form accepts any arithmetic or pointer offset. */
#if defined(__BORLANDC__) || defined(__TURBOC__)
#undef MK_FP
#define MK_FP(seg,ofs) ((void far *)(((uint32_t)(uint16_t)(seg) << 16) | (uint16_t)(ofs)))
#endif

/* A pointer of type T * to seg:ofs.  Turbo C builds it in Borland's own way, a _seg pointer plus
   a near offset (one segment load, no arithmetic); any other compiler goes through MK_FP. */
#if defined(__BORLANDC__) || defined(__TURBOC__)
#define SEGPTR(T, seg, ofs) ((T _seg *)(seg) + (T near *)(ofs))
#else
#define SEGPTR(T, seg, ofs) ((T *)MK_FP((seg), (ofs)))
#endif
#ifndef true
#define true 1
#define false 0
#endif

#endif
