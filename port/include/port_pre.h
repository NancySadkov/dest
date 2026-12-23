/* Forced ahead of every game source in the SDL3 port (port/build.py /FI).  The Turbo C keywords
   that have no meaning for a flat 32-bit compiler become empty; far pointers are plain pointers.
   The C library headers come first, so that the Turbo C library functions whose behaviour the
   host's differs from (file modes, DOS paths, printf's 16-bit int, rand) can then be routed to
   the port's versions (port/src/port_dos.c) by name. */
#ifndef PORT_PRE_H
#define PORT_PRE_H
#define cdecl
#define _cdecl
#define pascal
#define _pascal
#define huge
#define _huge
#define interrupt
#define _seg
#define _loadds
#define _saveregs
/* register pseudo-variables named only to steer Turbo C's register allocation */
#define _SI 0
#define _DI 0
/* Turbo C's sharing mode for open(): the host does not share-lock files anyway */
#define O_DENYNONE 0x1000000       /* DOS sharing mode 40h, see port_open */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <io.h>
#include <fcntl.h>
#include <direct.h>
#include <ctype.h>

/* the game's main() is called by the port's (port/src/port_sdl.c) */
#define main main_game

/* printf goes to the DOS console (the text screen at B800:0000); int conversions without `l`
   take 16 bits, as Turbo C's do */
int port_printf(const char *fmt, ...);
int port_sprintf(char *dst, const char *fmt, ...);
int port_vsprintf(char *dst, const char *fmt, va_list ap);
int port_puts(const char *s);
#define printf port_printf
#define sprintf port_sprintf
#define vsprintf port_vsprintf
#define puts port_puts

/* DOS file calls: paths are DOS paths on drive C: (the port's game directory); _creat's second
   argument is a DOS attribute, files are binary (the game sets _fmode = O_BINARY) */
int port_open(const char *path, int flags, ...);
int port_creat(const char *path, int attrib);
int port_unlink(const char *path);
int port_chdir(const char *path);
char *port_getcwd(char *buf, int n);
int port_mkdir(const char *path);
int port_read(int fd, void *buf, unsigned n);
int port_write(int fd, const void *buf, unsigned n);
int port_close(int fd);
long port_lseek(int fd, long ofs, int whence);
long port_filelength(int fd);
#define _open(...) port_open(__VA_ARGS__)
#define open(...) port_open(__VA_ARGS__)
#define _creat(p, a) port_creat((p), (a))
#define creat(p, a) port_creat((p), (a))
#define unlink(p) port_unlink(p)
#define chdir(p) port_chdir(p)
#define getcwd(b, n) port_getcwd((b), (n))
#define mkdir(p) port_mkdir(p)
#define read(f, b, n) port_read((f), (b), (n))
#define _read(f, b, n) port_read((f), (b), (n))
#define write(f, b, n) port_write((f), (b), (n))
#define _write(f, b, n) port_write((f), (b), (n))
#define close(f) port_close(f)
#define _close(f) port_close(f)
#define lseek(f, o, w) port_lseek((f), (o), (w))
#define filelength(f) port_filelength(f)

/* Turbo C's rand(): the seed is the C runtime's, in DOS memory */
int port_rand(void);
void port_srand(unsigned seed);
#define rand port_rand
#define srand port_srand
#define random(n) ((int16_t)(((int32_t)port_rand() * (n)) / 0x8000L))

/* the remaining Turbo C library calls MSVC lacks */
void clrscr(void);
char *port_fstrstr(const char *s, const char *sub);
#define _fsetmem(dst, n, v) memset((dst), (v), (n))
#define _fstrstr port_fstrstr
int _OvrInitExt(unsigned long extStart, unsigned long extLength);
int _OvrInitEms(unsigned emsHandle, unsigned emsFirst, unsigned emsPages);

/* The browser build runs the game on the page's only thread, and the BIOS clock moves only when
   the game gives the page a turn.  Some waits spin on the clock word with no call in the loop
   (palette.c's fades: while (BIOS_TICKS == tick) {}), so every read of it goes through the far
   pointer the game keeps to it, BDA_DailyTimeCounter, and here that pointer is fetched by a call
   (port/src/port_sdl.c) that lets the page run when its time is due. */
#ifdef __EMSCRIPTEN__
#define BDA_DailyTimeCounter (*port_bda_ticks_ref())
/* and leaving the game (Quit, ESC at the set-up prompt) starts the page again */
void port_exit(int code);
#define exit port_exit
#endif
#endif
