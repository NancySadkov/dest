/* The original's hand-written assembly (src/decompiled/gameasm.asm, drvasm.asm, mouseasm.asm) in
   C for the SDL3 port.  Each routine follows the instructions of its assembly: the same loop
   counts (16-bit, a count of 0 meaning 65536 where the assembly uses LOOP), the same byte
   arithmetic and the same order of reads and writes.  Routines that take a segment address their
   buffer through 16-bit offsets from seg:0000, as the assembly does; routines that take far
   pointers work on the pointers themselves.  The state gameasm.asm keeps in its code segment
   (the random generator, the audio driver vectors, the XMS/EMS and INT 24h words) stays in the
   arena at the rebuild's addresses: the harness compares it. */
#include <string.h>
#include "port.h"

#define SCREEN_W        320
#define SCREEN_H        200
#define MAP_ROW_BYTES   296
#define SEGB(seg)       (port_mem + ((uint32_t)(uint16_t)(seg) << 4))

/* gameasm.asm code-segment state, located from the routine that follows it (port_image.asm
   labels the routines) */
extern uint8_t port_asm_audio_init[];           /* _audio_init */
extern uint8_t port_asm_xms_init[];
extern uint8_t port_asm_ems_init[];
extern uint8_t port_asm_ems_read[];
extern uint8_t port_asm_rand8[];
extern uint8_t port_asm_ioerr_install[];
#define AUDIO_INIT_VEC  (port_asm_audio_init - 8)       /* dw 0200h, seg */
#define AUDIO_DONE_VEC  (port_asm_audio_init - 4)       /* dw 0203h, seg */
#define XMS_KB          (*(uint16_t *)(port_asm_xms_init - 20))
#define EMS_HND         (*(uint16_t *)(port_asm_ems_init - 2))
#define RND_OUT         (port_asm_rand8[-6])
#define RND_STATE       (port_asm_rand8 - 5)
#define IOERR_RETRY     (port_asm_ioerr_install[-8])
#define IOERR_CODE      (*(uint16_t *)(port_asm_ioerr_install - 6))
#define IOERR_SAVED     ((uint16_t *)(port_asm_ioerr_install - 4))

/* ---- audio driver entry ---------------------------------------------------------------- */

int port_audio_driver_init(uint16_t driverSeg);
void port_audio_driver_done(uint16_t driverSeg);

int16_t audio_init(uint16_t driverSeg)
{
  ((uint16_t *)AUDIO_INIT_VEC)[1] = (uint16_t)(driverSeg - 0x10);
  return port_audio_driver_init(driverSeg) ? 1 : 0;
}

void audio_done(uint16_t driverSeg)
{
  ((uint16_t *)AUDIO_DONE_VEC)[1] = (uint16_t)(driverSeg - 0x10);
  port_audio_driver_done(driverSeg);
}

/* ---- XMS / EMS: none (the harness runs without them) ---------------------------------- */

uint32_t xms_init(void)
{
  XMS_KB = 0;
  return 0;
}

void xms_copyFromBlock(void *dst, int32_t src, uint32_t count)
{
  (void)dst; (void)src; (void)count;
}

void xms_copyToBlock(int32_t dst, void *src, uint32_t count)
{
  (void)dst; (void)src; (void)count;
}

void xmsFree(void)
{
}

void stshInit_scan(uint32_t size)
{
  (void)size;
}

uint32_t ems_init(void)
{
  port_harness_io("open", 0, 0, 0, "EMMXXXX0");  /* the EMS driver's device: not there */
  return 0;                                     /* no "EMMXXXX0" device */
}

uint32_t ems_initKeepBx(void)
{
  port_harness_io("open", 0, 0, 0, "EMMXXXX0");
  return 0;
}

void ems_read(void *dst, int32_t src, uint32_t count)
{
  (void)dst; (void)src; (void)count;
}

void ems_write(int32_t dst, void *src, uint32_t count)
{
  (void)dst; (void)src; (void)count;
}

void emsFree(void)
{
  if (EMS_HND != 0) {
    EMS_HND = 0;
  }
}

void ems_realloc(uint32_t size)
{
  (void)size;
}

/* ---- the 8-bit lagged-carry random generator ------------------------------------------ */

unsigned char rand8(void)
{
  uint8_t *s = RND_STATE;
  unsigned sum = (unsigned)s[0] + s[3] + 1;     /* stc / adc */
  unsigned char al = (unsigned char)sum;

  sum = (unsigned)al + s[4] + (sum >> 8);
  al = (unsigned char)sum;
  RND_OUT = al;
  /* std / rep movsb from state+3 down: the state shifts up one, rnd_out enters at state[0] */
  s[4] = s[3];
  s[3] = s[2];
  s[2] = s[1];
  s[1] = s[0];
  s[0] = RND_OUT;
  return al;
}

void srand8(uint32_t seed)
{
  uint8_t *s = RND_STATE;
  int i;

  port_harness_on_srand8(&seed);
  s[0] = (uint8_t)(seed ^ 0x55);
  s[1] = (uint8_t)((seed >> 8) ^ 0x55);
  s[2] = (uint8_t)((seed >> 16) ^ 0x55);
  s[3] = (uint8_t)((seed >> 24) ^ 0x55);
  RND_OUT = 0;
  s[4] = 0;
  for (i = 0; i < 200; i++) {
    rand8();
  }
}

/* ---- INT 24h critical-error handler ---------------------------------------------------- */

void ioErrorHndlrInstall(void)
{
  IOERR_SAVED[0] = MEM16(0x24 * 4);
  IOERR_SAVED[1] = MEM16(0x24 * 4 + 2);
  IOERR_CODE = 0;
  IOERR_RETRY = 5;
}

uint16_t ioErrorHndlrUninstall(void)
{
  return IOERR_CODE;
}

/* ---- far pointers ------------------------------------------------------------------------ */

void *mkp(void *p)
{
  return p;                                     /* a flat pointer is its own normal form */
}

void *lowNibble(void *p)
{
  return p;
}

uint32_t swapBytes32(uint32_t v)
{
  uint8_t b0 = (uint8_t)v, b1 = (uint8_t)(v >> 8), b2 = (uint8_t)(v >> 16), b3 = (uint8_t)(v >> 24);
  /* al = byte 3, ah = byte 2, dl = byte 0, dh = byte 1 */
  return ((uint32_t)b1 << 24) | ((uint32_t)b0 << 16) | ((uint32_t)b2 << 8) | b3;
}

uint16_t swapBytes16(uint16_t w)
{
  return (uint16_t)((w >> 8) | (w << 8));
}

uint8_t vda_query(void)
{
  return 0;                                     /* INT 2Fh/1600h: no Windows enhanced mode */
}

/* ---- 320x200 buffers by segment ---------------------------------------------------------- */

static void movsb(uint8_t *d, const uint8_t *src, uint32_t n)      /* rep movsb, forward */
{
  while (n--) {
    *d++ = *src++;
  }
}

static uint16_t row_offset(uint16_t y)          /* xchg ah, al / add / shr 2 / add */
{
  uint16_t ax = (uint16_t)((y << 8) | (y >> 8));
  return (uint16_t)(ax + (ax >> 2));
}

void blitRaw(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t srcSeg, uint16_t dstSeg)
{
  uint8_t *src = SEGB(srcSeg), *dst = SEGB(dstSeg);
  uint16_t si = (uint16_t)(row_offset(y1) + x1), di = si;
  uint16_t rows = (uint16_t)(y2 - y1 + 1), width = (uint16_t)(x2 - x1 + 1);
  uint16_t skip = (uint16_t)(SCREEN_W - width), n;

  do {
    for (n = width; n; n--) {
      dst[di++] = src[si++];
    }
    si = (uint16_t)(si + skip);
    di = (uint16_t)(di + skip);
  } while (--rows);
}

void driver_fillRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, int16_t colour, uint16_t dstSeg)
{
  uint8_t *dst = SEGB(dstSeg);
  uint16_t t, di, rows, width, skip, n;

  if (x1 > x2) {
    t = x1; x1 = x2; x2 = t;
  }
  if (y1 > y2) {
    t = y1; y1 = y2; y2 = t;
  }
  di = (uint16_t)(row_offset(y1) + x1);
  rows = (uint16_t)(y2 - y1 + 1);
  width = (uint16_t)(x2 - x1 + 1);
  skip = (uint16_t)(SCREEN_W - width);
  do {
    for (n = width; n; n--) {
      dst[di++] = (uint8_t)colour;
    }
    di = (uint16_t)(di + skip);
  } while (--rows);
}

void driver_hLine(uint16_t x1, uint16_t x2, uint16_t y, uint8_t colour, uint16_t dstSeg)
{
  uint8_t *dst = SEGB(dstSeg);
  uint16_t t, di, n;

  if (x1 > x2) {
    t = x1; x1 = x2; x2 = t;
  }
  di = (uint16_t)(row_offset(y) + x1);
  for (n = (uint16_t)(x2 - x1 + 1); n; n--) {
    dst[di++] = colour;
  }
}

void driver_cornerPattern(int16_t ofs, uint8_t y, uint8_t colour1, uint8_t colour2, uint16_t dstSeg)
{
  uint8_t *dst = SEGB(dstSeg);
  uint16_t di = (uint16_t)(ofs + row_offset(y));

  dst[di] = colour1;
  dst[(uint16_t)(di + 1)] = colour1;
  dst[(uint16_t)(di + SCREEN_W)] = colour1;
  dst[(uint16_t)(di + SCREEN_W + 1)] = colour2;
  dst[(uint16_t)(di + 2 * SCREEN_W)] = colour2;
  dst[(uint16_t)(di + 2 * SCREEN_W + 1)] = colour2;
}

void driver_cornerPatternMirrored(int16_t ofs, uint8_t y, uint8_t colour1, uint8_t colour2, uint16_t dstSeg)
{
  uint8_t *dst = SEGB(dstSeg);
  uint16_t di = (uint16_t)(ofs + row_offset(y));

  dst[di] = colour1;
  dst[(uint16_t)(di + 1)] = colour1;
  dst[(uint16_t)(di + SCREEN_W + 1)] = colour1;
  dst[(uint16_t)(di + SCREEN_W)] = colour2;
  dst[(uint16_t)(di + 2 * SCREEN_W)] = colour2;
  dst[(uint16_t)(di + 2 * SCREEN_W + 1)] = colour2;
}

void driver_drawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, uint16_t dstSeg)
{
  uint8_t *es = SEGB(dstSeg);
  uint8_t al = (uint8_t)colour;
  int16_t step = SCREEN_W, cx, bx, t, err, inc_minor, inc_both;
  uint16_t di, n;
  int ymajor = 0;

  cx = (int16_t)(x2 - x1);
  if (cx == 0) {                                /* vertical */
    int16_t top = y1;
    if (y2 < y1) {                              /* sub / jge: the signed compare */
      cx = (int16_t)(y1 - y2);
      top = y2;
    } else {
      cx = (int16_t)(y2 - y1);
    }
    n = (uint16_t)(cx + 1);
    di = (uint16_t)(row_offset((uint16_t)top) + x1);
    do {
      es[di++] = al;
      di = (uint16_t)(di + SCREEN_W - 1);
    } while (--n);
    return;
  }
  if (cx < 0) {
    cx = (int16_t)-cx;
    t = x1; x1 = x2; x2 = t;
    t = y1; y1 = y2; y2 = t;
  }
  bx = (int16_t)(y2 - y1);
  if (bx == 0) {                                /* horizontal */
    di = (uint16_t)(row_offset((uint16_t)y1) + x1);
    for (n = (uint16_t)(cx + 1); n; n--) {
      es[di++] = al;
    }
    return;
  }
  if (bx < 0) {
    bx = (int16_t)-bx;
    step = -SCREEN_W;
  }
  if (bx > cx) {
    ymajor = 1;
    t = bx; bx = cx; cx = t;
  }
  inc_minor = (int16_t)(bx << 1);
  err = (int16_t)(inc_minor - cx);
  inc_both = (int16_t)(err - cx);
  di = (uint16_t)(row_offset((uint16_t)y1) + x1);
  n = (uint16_t)(cx + 1);
  if (!ymajor) {
    do {
      es[di++] = al;
      if (err >= 0) {
        err = (int16_t)(err + inc_both);
        di = (uint16_t)(di + step);
      } else {
        err = (int16_t)(err + inc_minor);
      }
    } while (--n);
  } else {
    do {
      es[di++] = al;
      di = (uint16_t)(di + step);
      if (err < 0) {
        err = (int16_t)(err + inc_minor);
        di--;
      } else {
        err = (int16_t)(err + inc_both);
      }
    } while (--n);
  }
}

/* driver_fillTriangle's frame: the DDA state of the long edge and of the current short edge */
typedef struct {
  uint8_t short_rem, short_err, short_dy;       /* [bp-6] [bp-2] [bp-0Ah] */
  int16_t short_step, short_dir;                /* [bp-4] [bp-8] */
  uint8_t long_rem, long_err, long_dy;          /* [bp-10h] [bp-0Ch] [bp-14h] */
  int16_t long_step, long_dir;                  /* [bp-0Eh] [bp-12h] */
} tri_t;

static void tri_edge(int16_t dx, uint8_t dy, uint8_t *rem, int16_t *step, int16_t *dir)
{
  int16_t q = 0, r = 0;

  *dir = (int16_t)(dx < 0 ? -1 : 1);
  if (dy != 0) {
    q = (int16_t)(dx / (int16_t)dy);
    r = (int16_t)(dx % (int16_t)dy);
    if (r < 0) {
      r = (int16_t)-r;
    }
  }
  *rem = (uint8_t)r;
  *step = (int16_t)(q + SCREEN_W);
}

static void tri_spans(tri_t *f, uint8_t *es, uint16_t *si, uint16_t *di, uint16_t rows, uint8_t colour)
{
  uint8_t bl = f->short_rem, bh = f->long_rem, dl = f->short_err, dh = f->long_err;

  do {
    int16_t cx = (int16_t)(*di - *si);
    uint16_t n, p = *si;
    int back = 0;
    if (cx < 0) {
      cx = (int16_t)-cx;
      back = 1;
    }
    n = (uint16_t)(cx + 1);
    do {
      es[p] = colour;
      p = (uint16_t)(back ? p - 1 : p + 1);
    } while (--n);
    *si = (uint16_t)(*si + f->short_step);
    if (dl < bl) {
      *si = (uint16_t)(*si + f->short_dir);
      dl = (uint8_t)(dl - bl + f->short_dy);
    } else {
      dl = (uint8_t)(dl - bl);
    }
    *di = (uint16_t)(*di + f->long_step);
    if (dh < bh) {
      *di = (uint16_t)(*di + f->long_dir);
      dh = (uint8_t)(dh - bh + f->long_dy);
    } else {
      dh = (uint8_t)(dh - bh);
    }
  } while (--rows);
}

void driver_fillTriangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3,
                         int16_t colour, uint16_t dstSeg)
{
  uint8_t *es = SEGB(dstSeg);
  uint8_t b1 = (uint8_t)y1, b2 = (uint8_t)y2, b3 = (uint8_t)y3, tb;
  int16_t t;
  tri_t f;
  uint16_t si, di;
  uint8_t cl;

  /* sort by y (the low bytes only are swapped, the x words whole) */
  if (b1 > b2) {
    tb = b1; b1 = b2; b2 = tb;
    t = x1; x1 = x2; x2 = t;
  }
  if (b1 > b3) {
    tb = b1; b1 = b3; b3 = tb;
    t = x1; x1 = x3; x3 = t;
  }
  if (b2 > b3) {
    tb = b2; b2 = b3; b3 = tb;
    t = x2; x2 = x3; x3 = t;
  }
  f.long_dy = (uint8_t)(b3 - b1);
  tri_edge((int16_t)(x3 - x1), f.long_dy, &f.long_rem, &f.long_step, &f.long_dir);
  f.long_err = (uint8_t)(f.long_dy >> 1);
  cl = (uint8_t)(b2 - b1);
  f.short_dy = cl;
  tri_edge((int16_t)(x2 - x1), cl, &f.short_rem, &f.short_step, &f.short_dir);
  f.short_err = (uint8_t)(cl >> 1);
  si = (uint16_t)(x1 + (uint16_t)b1 * 256 + (uint16_t)b1 * 64);
  di = si;
  if (cl != 0) {
    tri_spans(&f, es, &si, &di, cl, (uint8_t)colour);
    f.long_err = f.long_err;                    /* (the long edge's error lives on in the frame:
                                                   the spans helper keeps it in DH only) */
  }
  /* the lower part: the short edge from vertex 2 to vertex 3 */
  cl = (uint8_t)(b3 - b2);
  f.short_dy = cl;
  tri_edge((int16_t)(x3 - x2), cl, &f.short_rem, &f.short_step, &f.short_dir);
  f.short_err = (uint8_t)(cl >> 1);
  si = (uint16_t)(x2 + (uint16_t)b2 * 256 + (uint16_t)b2 * 64);
  tri_spans(&f, es, &si, &di, (uint16_t)(uint8_t)(cl + 1), (uint8_t)colour);
}

void driver_fillSpan(int16_t x1, int16_t x2, int16_t y, int16_t colour, void *clipp)
{
  int16_t *clip = (int16_t *)clipp;             /* brect_t: x1 y1 x2 y2 seg */
  int16_t di = x1, cx = x2, t;
  uint8_t dh = (uint8_t)y;
  uint16_t ofs, n;
  uint8_t *es;

  if (di > cx) {
    t = cx; cx = di; di = t;
  }
  if (di < clip[0]) {
    di = clip[0];
  }
  if (cx > clip[2]) {
    cx = clip[2];
  }
  if (cx < di) {
    return;
  }
  cx = (int16_t)(cx - di);
  if (dh < (uint8_t)clip[1] || dh > (uint8_t)clip[3]) {
    return;
  }
  ofs = (uint16_t)(di + ((uint16_t)dh << 8) + ((uint16_t)dh << 6));
  es = SEGB((uint16_t)clip[4]);
  for (n = (uint16_t)(cx + 1); n; n--) {
    es[ofs++] = (uint8_t)colour;
  }
}

/* ---- far-pointer buffers ------------------------------------------------------------------ */

void grabRemap(uint8_t *pixels, uint8_t from, uint8_t to)
{
  uint16_t n = SCREEN_W * SCREEN_H;
  while (n--) {
    if (*pixels == from) {
      *pixels = to;
    }
    pixels++;
  }
}

void blitTillAlpha(unsigned char *dst, unsigned char *src, uint16_t size)
{
  do {
    unsigned char al = *src++;
    if (al) {
      *dst = al;
    }
    dst++;
  } while (--size);
}

void lbm_combine_bitplanes(uint8_t *src, uint8_t *dst, uint16_t npixels, uint16_t nplanes, uint16_t plane_sz)
{
  unsigned sh = nplanes & 7;
  uint8_t ah = (uint8_t)((1u << sh) | (1u >> (8 - sh)));     /* rol 1, nplanes */
  uint8_t dh = 0x80;
  uint8_t *bp = src;
  uint16_t n = npixels;

  do {
    uint8_t *si = bp, al = 0, dl = 1;
    do {
      if (*si & dh) {
        al |= dl;
      }
      dl = (uint8_t)((dl << 1) | (dl >> 7));
      si += plane_sz;
    } while (dl != ah);
    *dst++ = al;
    if (dh & 1) {
      bp++;
    }
    dh = (uint8_t)((dh >> 1) | (dh << 7));
  } while (--n);
}

void masked_memcpy(char *dst, char *src, int16_t skip, int16_t src_sz, int16_t dst_sz, uint16_t mask)
{
  char *send = src + (uint16_t)src_sz, *dend = dst + (uint16_t)dst_sz;
  uint16_t left = (uint16_t)skip;

  while (dst < dend && src < send) {
    if (mask & 1) {
      if (left != 0) {
        left--;
      } else {
        if (*src) {
          *dst = *src;
        }
        dst++;
      }
    }
    src++;
    mask = (uint16_t)((mask >> 1) | (mask << 15));
  }
}

int16_t unrle(unsigned char *src, unsigned char *dst, uint16_t len)
{
  unsigned char *si = src, *end = dst + len;

  do {
    unsigned char al;
    uint8_t cl;
    do {
      al = *si++;
    } while (al == 0x80);
    if (al > 0x80) {
      cl = (uint8_t)((al ^ 0xFF) + 2);
      al = *si++;
      memset(dst, al, cl);
      dst += cl;
    } else {
      cl = (uint8_t)(al + 1);
      movsb(dst, si, cl);
      si += cl;
      dst += cl;
    }
  } while (dst < end);
  return (int16_t)(si - src);
}

int16_t rle_blit_decode(uint8_t *src, uint8_t *dst, uint16_t sz)
{
  uint8_t *si = src, *end = dst + sz;

  do {
    uint8_t al;
    uint8_t cl;
    do {
      al = *si++;
    } while (al == 0x80);
    if (al > 0x80) {
      cl = (uint8_t)((al ^ 0xFF) + 2);
      al = *si++;
      if (al) {
        memset(dst, al, cl);
      }
      dst += cl;
    } else {
      for (cl = (uint8_t)(al + 1); cl; cl--) {
        al = *si++;
        if (al) {
          *dst = al;
        }
        dst++;
      }
    }
  } while (dst < end);
  return (int16_t)(si - src);
}

int16_t unrle_mirror(unsigned char *src, unsigned char *dst, uint16_t len)
{
  unsigned char *si = src;
  intptr_t di = (intptr_t)(dst + len) - 1, lo = (intptr_t)dst;

  do {
    unsigned char al;
    uint8_t cl;
    do {
      al = *si++;
    } while (al == 0x80);
    if (al > 0x80) {
      cl = (uint8_t)((al ^ 0xFF) + 2);
      al = *si++;
      while (cl--) {
        *(unsigned char *)di-- = al;
      }
    } else {
      for (cl = (uint8_t)(al + 1); cl; cl--) {
        *(unsigned char *)di-- = *si++;
      }
    }
  } while (di >= lo);
  return (int16_t)(si - src);
}

int16_t unrle_mirrorTransparent(char *src, char *dst, uint16_t count)
{
  unsigned char *si = (unsigned char *)src;
  intptr_t di = (intptr_t)(dst + count) - 1, lo = (intptr_t)dst;

  do {
    unsigned char al;
    uint8_t cl;
    do {
      al = *si++;
    } while (al == 0x80);
    if (al > 0x80) {
      cl = (uint8_t)((al ^ 0xFF) + 2);
      al = *si++;
      if (al) {
        while (cl--) {
          *(unsigned char *)di-- = al;
        }
      } else {
        di -= cl;
      }
    } else {
      for (cl = (uint8_t)(al + 1); cl; cl--) {
        al = *si++;
        if (al) {
          *(unsigned char *)di = al;
        }
        di--;
      }
    }
  } while (di >= lo);
  return (int16_t)((char *)si - src);
}

int16_t countRunLength(uint8_t *src, uint16_t avail, uint16_t maxRun)
{
  uint8_t *si = src, *end;
  uint8_t ah;

  if (avail > maxRun) {
    avail = maxRun;
  }
  end = src + avail;
  ah = *si++;
  while (si < end) {
    if (*si++ != ah) {
      si--;
      break;
    }
  }
  return (int16_t)(si - src);
}

int16_t rle_line(uint8_t *src, uint8_t *dst, uint16_t npixels)
{
  uint8_t *si = src, *bx = src, *end = src + npixels, *di = dst;

  while (1) {
    uint8_t *start = si, *lim;
    uint16_t room = (uint16_t)(end - si), run;
    uint8_t al;
    if (room >= 0x80) {
      room = 0x80;
    }
    lim = si + room;
    al = *si;
    do {
      si++;
    } while (si < lim && al == *si);
    run = (uint16_t)(si - start);
    si = start;
    if (run >= 3) {
      if (bx != si) {                           /* flush the literal before the run */
        uint16_t n = (uint16_t)(si - bx);
        *di++ = (uint8_t)(n - 1);
        movsb(di, bx, n);
        di += n;
        bx = si;
      }
      *di++ = (uint8_t)(1 - run);
      *di++ = *si;
      si += run;
      bx = si;
      if (si < end) {
        continue;
      }
      break;
    }
    si++;                                       /* one more literal byte */
    {
      uint16_t n = (uint16_t)(si - bx);
      if ((uint8_t)n < 0x80 && si < end) {
        continue;
      }
      *di++ = (uint8_t)((uint8_t)n - 1);
      movsb(di, bx, n);
      di += n;
      bx += n;
      si = bx;
      if (si < end) {
        continue;
      }
      break;
    }
  }
  return (int16_t)(di - dst);
}

void driver_ditherRun(unsigned char *buf, uint16_t count, unsigned char fill, unsigned char threshold,
                      unsigned char *pattern, uint16_t index)
{
  uint16_t bp = index;

  if (fill != 0) {
    do {
      if (*buf != 0) {
        bp = (uint16_t)((bp + 1) & 0xFF);
        *buf = pattern[bp] >= threshold ? 0 : fill;
      }
      buf++;
    } while (--count);
  } else {
    do {
      unsigned char al = *buf;
      if (al != 0) {
        unsigned char dl = pattern[bp];
        bp = (uint16_t)((bp + 1) & 0xFF);
        *buf = dl < threshold ? al : 0;
      }
      buf++;
    } while (--count);
  }
}

char driver_terrainShadeSloped(char cornerA, uint8_t cornerB, char cornerC)
{
  uint8_t bl = cornerB, bh = (uint8_t)cornerA, dl = (uint8_t)cornerC;
  uint16_t dx;

  dl = (uint8_t)(dl + bh);
  dx = (uint16_t)(dl + bl);
  dx >>= 7;
  dl = (uint8_t)dx;
  if (dl > 2) {
    dl = 2;
  }
  dl = (uint8_t)(dl * 5 + 0xF4);
  bl = (uint8_t)(bl - bh);
  bl = (uint8_t)((int8_t)bl >> 2);
  bl = (uint8_t)(bl + 2);
  if ((int8_t)bl < 0) {
    bl = 0;
  } else if (bl > 4) {
    bl = 4;
  }
  return (char)(dl - bl);
}

char driver_terrainShadeFlat(char cornerA, uint8_t cornerB, char cornerC)
{
  uint8_t dl = (uint8_t)((uint8_t)cornerC + (uint8_t)cornerA);
  uint16_t dx = (uint16_t)(dl + cornerB);

  dx >>= 7;
  dl = (uint8_t)dx;
  if (dl > 2) {
    dl = 2;
  }
  return (char)(dl * 5 + 0xF2);
}

static void map_flags_rect(uint32_t buf, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t mask, int set)
{
  uint8_t *base = (uint8_t *)(uintptr_t)buf;
  uint8_t *row = base + 2 * x1 + (int32_t)(uint16_t)((uint16_t)y1 * MAP_ROW_BYTES);
  uint16_t rows = (uint16_t)(y2 - y1 + 1), cols = (uint16_t)(x2 - x1 + 1), n;

  do {
    uint16_t *w = (uint16_t *)row;
    for (n = cols; ; ) {
      if (set) {
        *w |= mask;
      } else {
        *w &= mask;
      }
      w++;
      if (--n == 0) {
        break;
      }
    }
    row += MAP_ROW_BYTES;
  } while (--rows);
}

void driver_setMapFlagsRect(uint32_t buf, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t mask)
{
  map_flags_rect(buf, x1, y1, x2, y2, mask, 1);
}

void driver_clearMapFlagsRect(uint32_t buf, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t mask)
{
  map_flags_rect(buf, x1, y1, x2, y2, mask, 0);
}

void driver_unrleScreen(void *src, void *dst, int16_t lines)
{
  uint8_t *si = src, *rowp = dst;
  uint16_t rows = SCREEN_H;

  (void)lines;
  do {
    uint8_t *di = rowp;
    uint8_t bl = *si++;
    while (bl != 0) {
      uint8_t al = *si++;
      uint8_t n;
      if (al & 0x80) {
        n = (uint8_t)-al;
        movsb(di, si, n);
        si += n;
        di += n;
      } else {
        n = al;
        al = *si++;
        memset(di, al, n);
        di += n;
      }
      bl--;
    }
    rowp += SCREEN_W;
  } while (--rows);
}

void driver_unrleSprite(void *src, void *dst)
{
  uint8_t *si = src, *rowp;
  uint16_t first = *(uint16_t *)si, rows;

  si += 2;
  rowp = (uint8_t *)dst + (uint16_t)(first * SCREEN_W);
  rows = *(uint16_t *)si;
  si += 2;
  do {
    uint8_t *di = rowp;
    uint8_t bl = *si++;
    while (bl != 0) {
      uint8_t al, n;
      di += *si++;
      al = *si++;
      if (al & 0x80) {
        n = (uint8_t)-al;
        al = *si++;
        memset(di, al, n);
        di += n;
      } else {
        n = al;
        movsb(di, si, n);
        si += n;
        di += n;
      }
      bl--;
    }
    rowp += SCREEN_W;
  } while (--rows);
}

void driver_copyWords(void *src, void *dst, uint16_t count)
{
  uint16_t *s = src, *d = dst;
  while (count--) {
    *d++ = *s++;
  }
}

void driver_zeroWords(void *dst, uint16_t count)
{
  uint16_t *d = dst;
  while (count--) {
    *d++ = 0;
  }
}

/* ---- VGA DAC -------------------------------------------------------------------------------- */

void vgaSetPalette(uint8_t *pal, uint8_t first, uint16_t count)
{
  uint8_t idx = first;
  do {
    port_dac[idx][0] = pal[0] & 0x3F;
    port_dac[idx][1] = pal[1] & 0x3F;
    port_dac[idx][2] = pal[2] & 0x3F;
    pal += 3;
    idx++;
  } while (--count);
  port_dac_dirty = 1;
}

void vgaSetPalette8bit(uint8_t *pal)
{
  vgaSetPalette(pal, 0, 256);
}

void vgaDoSomethingWithPalette(int16_t *chunk)
{
  uint8_t *si = (uint8_t *)chunk;
  uint16_t packets = *(uint16_t *)si, ax, di = 0, n;

  si += 2;
  ax = packets;
  while (packets != 0) {
    ax = (uint16_t)((ax & 0xFF00) | *si++);
    di = (uint16_t)(di + ax);
    ax = (uint16_t)((ax & 0xFF00) | *si++);
    n = ax ? ax : 0x100;
    do {
      uint8_t idx = (uint8_t)di;
      ax = di++;                                /* mov ax, di: AH carries into the next packet */
      port_dac[idx][0] = *si++ & 0x3F;
      port_dac[idx][1] = *si++ & 0x3F;
      port_dac[idx][2] = *si++ & 0x3F;
    } while (--n);
    packets--;
  }
  port_dac_dirty = 1;
}

void fli_readColorChunk(void *src, void *dstp)
{
  uint8_t *si = src, *di = dstp;
  uint16_t ax = *(uint16_t *)si, bx = ax, cx;

  si += 2;
  while (bx != 0) {
    ax = (uint16_t)((ax & 0xFF00) | *si++);
    di += (uint32_t)ax * 3;
    ax = (uint16_t)((ax & 0xFF00) | *si++);
    if ((ax & 0xFF) == 0) {
      ax = 0x100;
    }
    cx = (uint16_t)(ax * 3);
    movsb(di, si, cx);
    di += cx;
    si += cx;
    bx--;
  }
}

void vgaWaitVerticalRetrace(void)
{
  extern void port_wait_retrace(void);
  port_wait_retrace();
}
