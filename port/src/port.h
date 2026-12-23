/* The SDL3 port's platform layer: what the DOS machine, the BIOS, DOS, the Turbo C library and
   the original's hand-written assembly gave the game.

   DOS conventional memory is one arena, port_mem (port_image, generated from REBUILT.EXE by
   scripts/port_genimage.py): the rebuild's code and data at load segment 088D, as under the state
   harness, the PSP at 087D, the far heap above the program, the VGA frame buffer at A000:0000,
   the text screen at B800:0000 and the BIOS data area at 0040:0000.  A segment is a paragraph
   number in it.  Everything the game reads or writes through a far pointer is in it, so the
   memory has the DOS layout byte for byte and the harness compares it with the rebuild's. */
#ifndef PORT_H
#define PORT_H
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

extern uint8_t *port_mem;
#define PORT_MEM_SIZE 0x110000u

/* the DOS layout of the arena */
#define PORT_PSP        0x087Du         /* program segment prefix */
#define PORT_LOADSEG    0x088Du         /* the program image */
#define PORT_MEMTOP     0x9FFFu         /* top of conventional memory (PSP word 2) */

#define LIN(seg, ofs)   (((uint32_t)(uint16_t)(seg) << 4) + (uint16_t)(ofs))
#define MEM8(lin)       (port_mem[(lin)])
#define MEM16(lin)      (*(uint16_t *)(port_mem + (lin)))
#define MEM32(lin)      (*(uint32_t *)(port_mem + (lin)))
#define VMEM32(lin)     (*(volatile uint32_t *)(port_mem + (lin)))
#define PTR_LIN(p)      ((uint32_t)((const uint8_t *)(p) - port_mem))

/* BIOS data area */
#define BDA_KBFLAGS     0x417
#define BDA_KBHEAD      0x41A
#define BDA_KBTAIL      0x41C
#define BDA_KBSTART     0x480
#define BDA_KBEND       0x482
#define BDA_VMODE       0x449
#define BDA_CURSOR      0x450
#define BDA_TICKS       0x46C
#define BDA_MIDNIGHT    0x470
#define BDA_MEMKB       0x413

/* ---- port_dos.c: the machine, DOS and the C runtime ---- */
void port_dos_init(int argc, char **argv);
void port_dos_args(char *argv0, size_t n);
const char *port_host_path(const char *dospath, char *out, size_t n);
extern char port_root[];                /* host directory that is DOS drive C:\ */
#ifdef __EMSCRIPTEN__
#define PORT_HOST_SEP   '/'
#else
#define PORT_HOST_SEP   '\\'
#endif
void port_files_changed(void);          /* port_sdl.c: a file on drive C: was written or removed */

/* ---- port_bios.c: keyboard ring, mouse driver, VGA, text console, clock ---- */
void port_bios_init(void);
int port_kb_push(uint16_t word);        /* into the BIOS ring; 0 when full */
int port_kb_avail(void);
uint16_t port_kb_pop(void);
void port_mouse_set(int x, int y, int buttons);        /* x in the driver's 0..639 */
void port_mouse_get(int *x, int *y, int *buttons);
void port_mouse_events(void);           /* run the game's event handler for what changed */
extern uint8_t port_dac[256][3];        /* VGA DAC, 6-bit */
extern int port_dac_dirty;
uint8_t port_video_mode(void);
void port_tty_write(const char *s, size_t n);
void port_tick_advance(uint32_t n);     /* BIOS clock (0040:006C) moves n ticks */

/* ---- port_sdl.c: host window, input, frame pacing ---- */
void port_idle(void);                   /* a poll point: events, present, harness */
void port_present(int force);
int port_headless(void);
uint64_t port_now_ms(void);
void port_quit(int code);
int port_save_bmp(const char *path);    /* the picture as shown */

/* ---- port_audio.c: DIGPAK and MIDPAK on the host's audio ---- */
void port_audio_init(int enabled);
void port_audio_advance_ms(uint32_t ms);       /* headless: drive the drivers' time */
void port_audio_shutdown(void);

/* ---- port_harness.c: scenario runner and state sampler ---- */
extern int port_harness_on;
void port_harness_init(const char *scenario, const char *outdir);
void port_harness_poll(void);           /* from port_idle: waits, keys, samples */
void port_harness_on_srand8(uint32_t *seed);
void port_harness_io(const char *op, int al, int bx, uint32_t cxdx, const char *name);  /* a DOS file call */
void port_harness_finish(const char *status);

/* the game */
void main_game(int16_t argc, char **argv);      /* the game's main(), renamed by port_pre.h */
void videoMiceEvent(int16_t x, int16_t y, unsigned char mask);
#endif
