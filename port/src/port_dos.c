/* The DOS machine for the SDL3 port: the memory arena with the PSP and the DOS memory blocks, the
   Turbo C far heap (a transcription of Borland's FARHEAP.ASM / FBRK.C, so every block lands on the
   paragraph and gets the header it has in DOS), the DOS file calls on a virtual drive C:, and the
   Turbo C library functions whose behaviour the host's library does not share (printf's 16-bit
   int, rand, _creat's attribute argument). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <direct.h>
#include <errno.h>
#include "port.h"

/* ---------------------------------------------------------------------------------------------
   the arena */

extern uint8_t port_image[];                    /* port_image.asm: 1 MiB + 64 KiB */
uint8_t *port_mem = port_image;

/* C runtime state at the rebuild's addresses (labels of port_image.asm) */
extern uint8_t port_crt_first[];                /* ___first, ___last, ___rover (code segment) */
extern uint8_t port_crt_brklvl[];               /* char huge *_brklvl */
extern uint8_t port_crt_heapbase[];
extern uint8_t port_crt_heaptop[];
extern uint8_t port_crt_psp[];                  /* unsigned _psp */
extern uint8_t port_crt_stack[];                /* the _STACK segment */
extern uint8_t port_crt_osmajor[];              /* unsigned char _osmajor, _osminor */
extern uint8_t port_crt_randseed[];             /* rand()'s long seed */
extern uint8_t port_crt_xsize[];                /* FBRK.C normalize()'s static xsize */

uint16_t _psp = PORT_PSP;
static void handles_init(void);
static char dos_cwd[80];

uint16_t port_fp_seg(const void *p)
{
  return (uint16_t)(PTR_LIN(p) >> 4);
}

uint16_t port_fp_off(const void *p)
{
  return (uint16_t)(PTR_LIN(p) & 0xF);
}

unsigned char peekb(unsigned seg, unsigned ofs) { return MEM8(LIN(seg, ofs)); }
void pokeb(unsigned seg, unsigned ofs, unsigned char v) { MEM8(LIN(seg, ofs)) = v; }
int peek(unsigned seg, unsigned ofs) { return (int16_t)MEM16(LIN(seg, ofs)); }
void poke(unsigned seg, unsigned ofs, int v) { MEM16(LIN(seg, ofs)) = (uint16_t)v; }

void movedata(unsigned srcseg, unsigned srcoff, unsigned dstseg, unsigned dstoff, unsigned n)
{
  memmove(port_mem + LIN(dstseg, dstoff), port_mem + LIN(srcseg, srcoff), (uint16_t)n);
}

/* far pointer variables of the C runtime, kept in DOS form (offset word, segment word) */
static uint32_t fp_get(const uint8_t *v)
{
  return LIN(((const uint16_t *)v)[1], ((const uint16_t *)v)[0]);
}

static void fp_set(uint8_t *v, uint32_t lin)    /* huge pointers are kept normalized */
{
  ((uint16_t *)v)[0] = (uint16_t)(lin & 0xF);
  ((uint16_t *)v)[1] = (uint16_t)(lin >> 4);
}

/* ---------------------------------------------------------------------------------------------
   DOS memory blocks (INT 21h 48h-4Ah): the program's block and the free block above it, laid
   out as DOS does it (a 5-byte header where a block ends, sig/owner/size) */

#define MCB_SIG(s)   MEM8(LIN((s) - 1, 0))
#define MCB_OWNER(s) MEM16(LIN((s) - 1, 1))
#define MCB_SIZE(s)  MEM16(LIN((s) - 1, 3))

static void dos_log_mem(int ah, unsigned bx)
{
  (void)ah; (void)bx;
}

int setblock(unsigned seg, unsigned paras)
{
  uint16_t total = (uint16_t)(PORT_MEMTOP - seg);       /* this block and the free rest */
  dos_log_mem(0x4A, paras);
  if (paras > total) {
    return total;
  }
  if (paras < total) {
    uint16_t nseg = (uint16_t)(seg + paras + 1);        /* the free block's data segment */
    MCB_SIG(nseg) = 'Z';
    MCB_OWNER(nseg) = 0;
    MCB_SIZE(nseg) = (uint16_t)(total - paras - 1);
    MCB_SIG(seg) = 'M';
  } else {
    MCB_SIG(seg) = 'Z';
  }
  MCB_SIZE(seg) = (uint16_t)paras;
  return -1;
}

int allocmem(unsigned paras, unsigned *seg)
{
  (void)paras; (void)seg;
  dos_log_mem(0x48, paras);
  return 0;                                     /* the program owns all memory: none free */
}

int freemem(unsigned seg)
{
  (void)seg;
  return -1;
}

/* ---------------------------------------------------------------------------------------------
   Turbo C far heap.  Block header (paragraph `seg`): +0 size in paragraphs, +2 previous block's
   segment (0 when this block is free; then +8 holds it), +4/+6 the free list links.  The user
   pointer is seg:0004.  __first/__last/__rover live in the C runtime's code segment. */

#define FIRST   (((uint16_t *)port_crt_first)[0])
#define LAST    (((uint16_t *)port_crt_first)[1])
#define ROVER   (((uint16_t *)port_crt_first)[2])
#define XSIZE   (*(uint16_t *)port_crt_xsize)
#define HW(s, o)        MEM16(LIN((s), (o)))
#define BSIZE(s)        HW(s, 0)
#define PREV_REAL(s)    HW(s, 2)
#define PREV_FREE(s)    HW(s, 4)
#define NEXT_FREE(s)    HW(s, 6)
#define PREV_REAL2(s)   HW(s, 8)
#define USED_HEADER     4
#define SBRK_FAIL       0xFFFFFFFFu

/* FBRK.C normalize: grow or shrink the program's DOS block (in 1 KB steps) to reach `cp` */
static int brk_normalize(uint32_t cp)
{
  uint16_t psp = *(uint16_t *)port_crt_psp;
  uint16_t size, result;

  size = (uint16_t)(1 + (cp >> 4));
  size = (uint16_t)(size - psp);
  size = (uint16_t)((uint16_t)(size + 63) >> 6);
  if (size == XSIZE) {
    fp_set(port_crt_brklvl, cp);
    return 1;
  }
  size = (uint16_t)(size << 6);
  result = (uint16_t)(fp_get(port_crt_heaptop) >> 4);
  if ((uint16_t)(size + psp) > result) {
    size = (uint16_t)(result - psp);
  }
  result = (uint16_t)setblock(psp, size);
  if (result == 0xFFFF) {
    XSIZE = (uint16_t)(size >> 6);
    fp_set(port_crt_brklvl, cp);
    return 1;
  }
  fp_set(port_crt_heaptop, LIN(psp + result, 0));
  return 0;
}

static int crt_brk(uint32_t addr)
{
  if (addr < fp_get(port_crt_heapbase) || addr > fp_get(port_crt_heaptop) || !brk_normalize(addr)) {
    return -1;
  }
  return 0;
}

static uint32_t crt_sbrk(int32_t incr)
{
  uint32_t old = fp_get(port_crt_brklvl), cp;

  if ((int64_t)old + incr > 0xFFFFF) {
    return SBRK_FAIL;
  }
  cp = (uint32_t)((int64_t)old + incr);
  if (cp < fp_get(port_crt_heapbase) || cp > fp_get(port_crt_heaptop)) {
    return SBRK_FAIL;
  }
  if (!brk_normalize(cp)) {
    return SBRK_FAIL;
  }
  return old;
}

static void pull_free_block(uint16_t b)
{
  uint16_t next, prev;

  if (b == NEXT_FREE(b)) {
    ROVER = 0;
    return;
  }
  next = NEXT_FREE(b);
  prev = PREV_FREE(b);
  NEXT_FREE(prev) = next;
  PREV_FREE(next) = prev;
  ROVER = prev;
}

static void insert_free_block(uint16_t b)
{
  uint16_t r = ROVER, next;

  if (r == 0) {
    ROVER = b;
    PREV_FREE(b) = b;
    NEXT_FREE(b) = b;
    return;
  }
  next = NEXT_FREE(r);
  NEXT_FREE(r) = b;
  PREV_FREE(b) = r;
  PREV_FREE(next) = b;
  NEXT_FREE(b) = next;
}

/* merge free block `b` into free block `into` just below it */
static void join_free_blocks(uint16_t into, uint16_t b)
{
  BSIZE(into) = (uint16_t)(BSIZE(into) + BSIZE(b));
  PREV_REAL((uint16_t)(b + BSIZE(b))) = into;
  pull_free_block(b);
}

static void free_last_block(uint16_t b)
{
  uint16_t prev;

  if (b == FIRST) {
    FIRST = LAST = ROVER = 0;
    crt_brk(LIN(b, 0));
    return;
  }
  prev = PREV_REAL(b);
  if (PREV_REAL(prev) != 0) {                   /* the block below is in use */
    LAST = prev;
    crt_brk(LIN(b, 0));
    return;
  }
  if (prev == FIRST) {                          /* only a free block is left */
    b = FIRST;
    FIRST = LAST = ROVER = 0;
    crt_brk(LIN(b, 0));
    return;
  }
  LAST = PREV_REAL2(prev);
  pull_free_block(prev);
  crt_brk(LIN(prev, 0));
}

static void free_inner_block(uint16_t b)
{
  uint16_t prev = PREV_REAL(b), keep, next;

  PREV_REAL(b) = 0;
  PREV_REAL2(b) = prev;
  if (b != FIRST && PREV_REAL(prev) == 0) {     /* the block below is free: grow it */
    uint16_t size = BSIZE(b);
    keep = prev;
    BSIZE(prev) = (uint16_t)(BSIZE(prev) + size);
    next = (uint16_t)(b + size);
    if (PREV_REAL(next) == 0) {
      PREV_REAL2(next) = prev;
    } else {
      PREV_REAL(next) = prev;
    }
  } else {
    insert_free_block(b);
    keep = b;
  }
  next = (uint16_t)(keep + BSIZE(keep));
  if (PREV_REAL(next) == 0) {
    join_free_blocks(keep, next);
  }
}

void farfree(void *p)
{
  uint16_t seg;

  if (p == NULL) {
    return;
  }
  seg = port_fp_seg(p);
  if (seg == 0) {
    return;
  }
  if (seg == LAST) {
    free_last_block(seg);
  } else {
    free_inner_block(seg);
  }
}

static void *seg_ptr(uint16_t seg)
{
  return seg ? port_mem + LIN(seg, USED_HEADER) : NULL;
}

static uint16_t create_heap(uint16_t paras)
{
  uint32_t r = crt_sbrk(0);
  uint16_t seg;

  if (r != SBRK_FAIL && (r & 0xF)) {
    crt_sbrk((int32_t)(16 - (r & 0xF)));
  }
  r = crt_sbrk((int32_t)((uint32_t)paras << 4));
  if (r == SBRK_FAIL) {
    return 0;
  }
  seg = (uint16_t)(r >> 4);
  FIRST = LAST = seg;
  BSIZE(seg) = paras;
  PREV_REAL(seg) = seg;
  return seg;
}

static uint16_t extend_heap(uint16_t paras)
{
  uint32_t r = crt_sbrk((int32_t)((uint32_t)paras << 4));
  uint16_t seg, prev;

  if (r == SBRK_FAIL) {
    return 0;
  }
  seg = (uint16_t)(r >> 4);
  if (r & 0xF) {
    if (crt_sbrk((int32_t)(16 - (r & 0xF))) == SBRK_FAIL) {
      return 0;
    }
    seg++;
  }
  prev = LAST;
  LAST = seg;
  BSIZE(seg) = paras;
  PREV_REAL(seg) = prev;
  return seg;
}

static uint16_t allocate_partial_block(uint16_t b, uint16_t paras)
{
  uint16_t nb;

  BSIZE(b) = (uint16_t)(BSIZE(b) - paras);
  nb = (uint16_t)(b + BSIZE(b));
  BSIZE(nb) = paras;
  PREV_REAL(nb) = b;
  PREV_REAL((uint16_t)(nb + paras)) = nb;
  return nb;
}

/* bytes -> paragraphs with the header, 0 when too large for the 1 MB address space */
static uint16_t heap_paras(unsigned long n)
{
  uint64_t t = (uint64_t)(uint32_t)n + USED_HEADER + 15;

  if (t > 0xFFFFFFFFu || (t & 0xFFF00000u)) {
    return 0;
  }
  return (uint16_t)(t >> 4);
}

void *farmalloc(unsigned long n)
{
  uint16_t paras, seg, start;

  if (n == 0) {
    return NULL;
  }
  paras = heap_paras(n);
  if (paras == 0) {
    return NULL;
  }
  if (FIRST == 0) {
    return seg_ptr(create_heap(paras));
  }
  seg = ROVER;
  if (seg == 0) {
    return seg_ptr(extend_heap(paras));
  }
  start = seg;
  do {
    if (BSIZE(seg) >= paras) {
      if (BSIZE(seg) > paras) {
        return seg_ptr(allocate_partial_block(seg, paras));
      }
      pull_free_block(seg);
      PREV_REAL(seg) = PREV_REAL2(seg);
      return seg_ptr(seg);
    }
    seg = NEXT_FREE(seg);
  } while (seg != start);
  return seg_ptr(extend_heap(paras));
}

void *farcalloc(unsigned long n, unsigned long size)
{
  uint64_t total = (uint64_t)n * size;
  void *p;

  if (total > 0xFFFFFFFFu) {
    return NULL;
  }
  p = farmalloc((unsigned long)total);
  if (p != NULL) {
    memset(p, 0, (size_t)total);
  }
  return p;
}

void *farrealloc(void *p, unsigned long n)
{
  uint16_t seg = p ? port_fp_seg(p) : 0, paras, old;

  if (seg == 0) {
    return farmalloc(n);
  }
  if (n == 0) {
    farfree(p);
    return NULL;
  }
  paras = heap_paras(n);
  if (paras == 0) {
    return NULL;
  }
  old = BSIZE(seg);
  if (old < paras) {                            /* ExpandBlock: move to a new block */
    uint8_t *np = farmalloc(n);
    if (np == NULL) {
      return NULL;
    }
    memmove(np, port_mem + LIN(seg, USED_HEADER), (size_t)BSIZE(seg) * 16 - USED_HEADER);
    farfree(port_mem + LIN(seg, USED_HEADER));
    return np;
  }
  if (old > paras) {                            /* ShrinkBlock */
    if (seg == LAST) {
      BSIZE(seg) = paras;
      crt_brk(LIN(seg + paras, 0));
    } else {
      uint16_t rest = (uint16_t)(seg + paras), next = (uint16_t)(seg + old);
      BSIZE(rest) = (uint16_t)(old - paras);
      PREV_REAL(rest) = seg;
      BSIZE(seg) = paras;
      if (PREV_REAL(next) == 0) {
        PREV_REAL2(next) = rest;
      } else {
        PREV_REAL(next) = rest;
      }
      farfree(port_mem + LIN(rest, USED_HEADER));
    }
  }
  return port_mem + LIN(seg, USED_HEADER);
}

unsigned long farcoreleft(void)
{
  uint32_t value = fp_get(port_crt_heaptop) - fp_get(port_crt_brklvl);

  if (value > 16) {
    value -= 16;
  }
  return value & 0xFFFFFFF0u;
}

unsigned long coreleft(void)
{
  return farcoreleft();
}

/* ---------------------------------------------------------------------------------------------
   Turbo C rand(): the seed is the RAND module's long, where the rebuild keeps it */

int port_rand(void)
{
  uint32_t *seed = (uint32_t *)port_crt_randseed;

  *seed = *seed * 0x015A4E35u + 1;
  return (int)((*seed >> 16) & 0x7FFF);
}

void port_srand(unsigned seed)
{
  *(uint32_t *)port_crt_randseed = (uint16_t)seed;
}

/* ---------------------------------------------------------------------------------------------
   start-up: what DOS, the C runtime start-up (C0.ASM) and the overlay manager have done by the
   time main() runs in the rebuild */

#define PROGRAM_PARAS   0x230D          /* C0's setblock: image + stack, from the PSP */
#define OVRBUF_PARAS    0x1102          /* VROOMM's overlay buffer, the far heap's first block */
#define CRTBUF_PARAS    0x0021          /* a 512-byte block the start-up allocates next */

static void heap_take(uint16_t paras)
{
  void *p = farmalloc((unsigned long)paras * 16 - USED_HEADER - 15);
  if (p == NULL || BSIZE(port_fp_seg(p)) != paras) {
    fprintf(stderr, "port: start-up heap block of %u paragraphs failed\n", paras);
    exit(1);
  }
}

void port_dos_args(char *argv0, size_t n)
{
  snprintf(argv0, n, "C:\\STRONG.EXE");
}

void port_dos_init(int argc, char **argv)
{
  uint32_t psp = LIN(PORT_PSP, 0);

  _set_fmode(_O_BINARY);
  /* the C start-up copies the program name and the arguments to the top of the stack, where
     argv points (at SS:13F8 for the program run from C:\, as in the DOS harness) */
  {
    char *at = (char *)port_crt_stack + 0x13F8;
    int i;
    for (i = 0; i < argc; i++) {
      size_t n = strlen(argv[i]) + 1;
      memcpy(at, argv[i], n);
      argv[i] = at;
      at += n;
    }
  }
  port_crt_osmajor[0] = 5;                      /* the C start-up's DOS version: 5.0, as DOSBox */
  port_crt_osmajor[1] = 0;
  /* interrupt vector table: nothing installed (INT 66h empty: no resident sound driver) */
  memset(port_mem, 0, 0x400);
  /* PSP */
  memset(port_mem + psp, 0, 0x100);
  MEM8(psp) = 0xCD;
  MEM8(psp + 1) = 0x20;
  MEM16(psp + 2) = PORT_MEMTOP;
  memset(port_mem + psp + 0x18, 0xFF, 20);      /* job file table */
  MEM8(psp + 0x18) = 1;                         /* stdin, stdout, stderr: CON */
  MEM8(psp + 0x19) = 1;
  MEM8(psp + 0x1A) = 1;
  MEM8(psp + 0x1B) = 0;                         /* stdaux */
  MEM8(psp + 0x1C) = 2;                         /* stdprn */
  (void)0;
  MEM16(psp + 0x32) = 20;
  MEM16(psp + 0x34) = 0x18;
  MEM16(psp + 0x36) = PORT_PSP;
  /* the program's memory block: everything up to the top */
  MCB_SIG(PORT_PSP) = 'Z';
  MCB_OWNER(PORT_PSP) = PORT_PSP;
  MCB_SIZE(PORT_PSP) = (uint16_t)(PORT_MEMTOP - PORT_PSP);
  /* the C runtime start-up */
  *(uint16_t *)port_crt_psp = PORT_PSP;
  setblock(PORT_PSP, PROGRAM_PARAS);
  fp_set(port_crt_heapbase, LIN(PORT_PSP + PROGRAM_PARAS, 0));
  fp_set(port_crt_brklvl, LIN(PORT_PSP + PROGRAM_PARAS, 0));
  fp_set(port_crt_heaptop, LIN(PORT_MEMTOP, 0));
  XSIZE = 0;
  handles_init();
  FIRST = LAST = ROVER = 0;
  /* the overlay manager's buffer and the start-up's block: the game's first allocation then
     lands where it does in DOS */
  heap_take(OVRBUF_PARAS);
  heap_take(CRTBUF_PARAS);
}

/* ---------------------------------------------------------------------------------------------
   DOS files: drive C: is the port's game directory (port_root) */

char port_root[1024];
                   /* current directory, without drive and leading \ */

/* the host path of DOS path `dospath`; NULL for another drive */
const char *port_host_path(const char *dospath, char *out, size_t n)
{
  char parts[16][16];
  int np = 0, i;
  const char *p = dospath;
  char buf[160];
  size_t len;

  if (p[0] && p[1] == ':') {
    if (toupper((unsigned char)p[0]) != 'C') {
      return NULL;
    }
    p += 2;
  }
  if (*p == '\\' || *p == '/') {
    snprintf(buf, sizeof(buf), "%s", p + 1);
  } else if (dos_cwd[0]) {
    snprintf(buf, sizeof(buf), "%s\\%s", dos_cwd, p);
  } else {
    snprintf(buf, sizeof(buf), "%s", p);
  }
  for (p = buf; *p;) {
    char comp[64];
    size_t k = 0;
    while (*p && *p != '\\' && *p != '/') {
      if (k < sizeof(comp) - 1) {
        comp[k++] = *p;
      }
      p++;
    }
    comp[k] = 0;
    if (*p) {
      p++;
    }
    if (k == 0 || strcmp(comp, ".") == 0) {
      continue;
    }
    if (strcmp(comp, "..") == 0) {
      if (np > 0) {
        np--;
      }
      continue;
    }
    if (np < 16) {
      /* DOS names: 8.3, upper case */
      char name[16];
      const char *dot = strchr(comp, '.');
      size_t b = dot ? (size_t)(dot - comp) : strlen(comp), e = 0;
      size_t m;
      for (m = 0; m < b && m < 8; m++) {
        name[m] = (char)toupper((unsigned char)comp[m]);
      }
      if (dot) {
        name[m++] = '.';
        for (e = 1; dot[e] && e <= 3; e++) {
          name[m++] = (char)toupper((unsigned char)dot[e]);
        }
      }
      name[m] = 0;
      strcpy(parts[np++], name);
    }
  }
  len = (size_t)snprintf(out, n, "%s", port_root);
  for (i = 0; i < np && len < n; i++) {
    len += (size_t)snprintf(out + len, n - len, "%c%s", PORT_HOST_SEP, parts[i]);
  }
  return out;
}

/* DOS handles: the job file table in the PSP says which are in use (0-4 the standard devices, 5
   the executable the overlay manager keeps open); host_fd holds the host file behind each.  Every
   call is reported to the harness as the INT 21h call it is (port_harness_io), with the register
   values the state harness logs on DOS. */
#define JFT(h)          MEM8(LIN(PORT_PSP, 0x18 + (h)))
#define DOS_HANDLES     20
#define PORT_O_DENYNONE 0x1000000       /* port_pre.h's O_DENYNONE: DOS sharing mode 40h */
static int host_fd[DOS_HANDLES];
static char host_written[DOS_HANDLES];          /* the drive changed through it: see port_close */

static void handles_init(void)
{
  int h;
  for (h = 0; h < DOS_HANDLES; h++) {
    host_fd[h] = -1;
  }
  JFT(5) = 3;                                   /* C:\STRONG.EXE, the overlays */
}

static int handle_new(int fd)
{
  int h;
  if (fd < 0) {
    return -1;
  }
  for (h = 0; h < DOS_HANDLES; h++) {
    if (JFT(h) == 0xFF) {
      JFT(h) = (uint8_t)(h);
      host_fd[h] = fd;
      host_written[h] = 0;
      return h;
    }
  }
  _close(fd);
  errno = EMFILE;
  return -1;
}

static int handle_fd(int h)
{
  if (h < 0 || h >= DOS_HANDLES || JFT(h) == 0xFF || host_fd[h] < 0) {
    errno = EBADF;
    return -1;
  }
  return host_fd[h];
}

int port_open(const char *path, int flags, ...)
{
  char host[1200];
  int fd = -1, al = (flags & 3) | ((flags & PORT_O_DENYNONE) ? 0x40 : 0);

  port_harness_io("open", al, 0, 0, path);
  if (port_host_path(path, host, sizeof(host))) {
    fd = _open(host, (flags & ~(_O_TEXT | PORT_O_DENYNONE)) | _O_BINARY, _S_IREAD | _S_IWRITE);
  } else {
    errno = ENOENT;
  }
  return handle_new(fd);
}

/* Turbo C's _creat takes a DOS attribute (0: a normal file) */
int port_creat(const char *path, int attrib)
{
  char host[1200];
  int fd = -1;

  (void)attrib;
  port_harness_io("create", 4, 0, 0, path);
  if (port_host_path(path, host, sizeof(host))) {
    fd = _open(host, _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY, _S_IREAD | _S_IWRITE);
  } else {
    errno = ENOENT;
  }
  return handle_new(fd);
}

int port_unlink(const char *path)
{
  char host[1200];
  int r;

  port_harness_io("delete", 0, 0, 0, path);
  if (!port_host_path(path, host, sizeof(host))) {
    errno = ENOENT;
    return -1;
  }
  r = _unlink(host);
  port_files_changed();
  return r;
}

int port_mkdir(const char *path)
{
  char host[1200];
  int r;

  if (!port_host_path(path, host, sizeof(host))) {
    errno = ENOENT;
    return -1;
  }
  r = _mkdir(host);
  port_files_changed();
  return r;
}

int port_chdir(const char *path)
{
  char host[1200], probe[1200];
  struct _stat st;
  const char *p;

  port_harness_io("chdir", 0, 0, 0, path);
  if (!port_host_path(path, host, sizeof(host))) {
    errno = ENOENT;
    return -1;
  }
  if (_stat(host, &st) != 0 || !(st.st_mode & _S_IFDIR)) {
    errno = ENOENT;
    return -1;
  }
  /* the new current directory, as DOS keeps it: the path below the root */
  snprintf(probe, sizeof(probe), "%s", host + strlen(port_root));
  p = probe;
  while (*p == '\\') {
    p++;
  }
  snprintf(dos_cwd, sizeof(dos_cwd), "%s", p);
  return 0;
}

char *port_getcwd(char *buf, int n)
{
  char tmp[96];

  snprintf(tmp, sizeof(tmp), "C:\\%s", dos_cwd);
  if (buf == NULL) {
    buf = malloc((size_t)(n > 0 ? n : (int)strlen(tmp) + 1));
  }
  if ((int)strlen(tmp) >= n) {
    errno = ERANGE;
    return NULL;
  }
  strcpy(buf, tmp);
  return buf;
}

int getdisk(void)
{
  return 2;
}

int setdisk(int drive)
{
  (void)drive;
  return 26;                                    /* LASTDRIVE=Z */
}

int getcurdir(int drive, char *dir)
{
  if (drive != 0 && drive != 3) {
    return -1;
  }
  strcpy(dir, dos_cwd);
  return 0;
}

struct ffblk;
int findfirst(const char *path, struct ffblk *f, int attrib)
{
  (void)f; (void)attrib;
  port_harness_io("findfirst", 0, 0, 0, path);
  errno = ENOENT;
  return -1;
}

int findnext(struct ffblk *f)
{
  (void)f;
  return -1;
}

/* reads and writes go through a host buffer: the arena may carry the harness's write watches,
   which a kernel copy would not respect */
int port_read(int h, void *buf, unsigned n)
{
  static uint8_t tmp[0x10000];
  int fd = handle_fd(h), r;

  port_harness_io("read", 0, h, (uint16_t)n, NULL);
  if (fd < 0) {
    return -1;
  }
  r = _read(fd, tmp, (uint16_t)n);
  if (r > 0) {
    memcpy(buf, tmp, (size_t)r);
  }
  return r;
}

int port_write(int h, const void *buf, unsigned n)
{
  int fd;

  if (h == 1 || h == 2) {                       /* the console */
    port_tty_write(buf, (uint16_t)n);
    return (uint16_t)n;
  }
  fd = handle_fd(h);
  port_harness_io("write", 0, h, (uint16_t)n, NULL);
  if (fd < 0) {
    return -1;
  }
  host_written[h] = 1;
  return _write(fd, buf, (uint16_t)n);
}

int port_close(int h)
{
  int fd = handle_fd(h), r;

  port_harness_io("close", 0, h, 0, NULL);
  if (fd < 0) {
    return -1;
  }
  host_fd[h] = -1;
  JFT(h) = 0xFF;
  r = _close(fd);
  if (host_written[h]) {
    port_files_changed();
  }
  return r;
}

long port_lseek(int h, long ofs, int whence)
{
  int fd = handle_fd(h);

  port_harness_io("seek", whence, h, (uint32_t)ofs, NULL);
  if (fd < 0) {
    return -1;
  }
  return _lseek(fd, ofs, whence);
}

/* Turbo C's filelength: three seeks */
long port_filelength(int h)
{
  long pos = port_lseek(h, 0, SEEK_CUR), len;
  len = port_lseek(h, 0, SEEK_END);
  port_lseek(h, pos, SEEK_SET);
  return len;
}

/* ---------------------------------------------------------------------------------------------
   printf with Turbo C's argument sizes: d i u o x X c take a 16-bit int unless `l` is given */

int port_vsprintf(char *dst, const char *fmt, va_list ap)
{
  char *o = dst;

  while (*fmt) {
    char spec[40];
    size_t k = 0;
    int lng = 0;
    char conv;

    if (*fmt != '%') {
      *o++ = *fmt++;
      continue;
    }
    spec[k++] = *fmt++;
    if (*fmt == '%') {
      *o++ = '%';
      fmt++;
      continue;
    }
    while (*fmt && strchr("-+ #0", *fmt) && k < 30) {
      spec[k++] = *fmt++;
    }
    if (*fmt == '*') {
      k += (size_t)sprintf(spec + k, "%d", (int16_t)va_arg(ap, int));
      fmt++;
    } else {
      while (isdigit((unsigned char)*fmt) && k < 30) {
        spec[k++] = *fmt++;
      }
    }
    if (*fmt == '.') {
      spec[k++] = *fmt++;
      if (*fmt == '*') {
        k += (size_t)sprintf(spec + k, "%d", (int16_t)va_arg(ap, int));
        fmt++;
      } else {
        while (isdigit((unsigned char)*fmt) && k < 30) {
          spec[k++] = *fmt++;
        }
      }
    }
    while (*fmt && strchr("FNhlL", *fmt)) {
      if (*fmt == 'l') {
        lng = 1;
      } else if (*fmt == 'L') {
        lng = 2;
      }
      fmt++;
    }
    conv = *fmt;
    if (conv == 0) {
      break;
    }
    fmt++;
    switch (conv) {
    case 'd':
    case 'i':
      spec[k++] = 'l';
      spec[k++] = conv;
      spec[k] = 0;
      o += sprintf(o, spec, lng ? (long)va_arg(ap, long) : (long)(int16_t)va_arg(ap, int));
      break;
    case 'u':
    case 'o':
    case 'x':
    case 'X':
      spec[k++] = 'l';
      spec[k++] = conv;
      spec[k] = 0;
      o += sprintf(o, spec, lng ? (unsigned long)va_arg(ap, unsigned long)
                               : (unsigned long)(uint16_t)va_arg(ap, int));
      break;
    case 'c':
      spec[k++] = 'c';
      spec[k] = 0;
      o += sprintf(o, spec, (char)va_arg(ap, int));
      break;
    case 's':
      spec[k++] = 's';
      spec[k] = 0;
      {
        const char *s = va_arg(ap, const char *);
        o += sprintf(o, spec, s ? s : "(null)");
      }
      break;
    case 'p': {
      void *p = va_arg(ap, void *);
      o += sprintf(o, "%04X:%04X", port_fp_seg(p), port_fp_off(p));
      break;
    }
    case 'n':
      *va_arg(ap, int16_t *) = (int16_t)(o - dst);
      break;
    case 'e':
    case 'E':
    case 'f':
    case 'g':
    case 'G':
      spec[k++] = conv;
      spec[k] = 0;
      o += sprintf(o, spec, va_arg(ap, double));
      (void)lng;
      break;
    default:
      *o++ = conv;
      break;
    }
  }
  *o = 0;
  return (int)(o - dst);
}

int port_sprintf(char *dst, const char *fmt, ...)
{
  va_list ap;
  int n;

  va_start(ap, fmt);
  n = port_vsprintf(dst, fmt, ap);
  va_end(ap);
  return n;
}

int port_printf(const char *fmt, ...)
{
  char buf[4096];
  va_list ap;
  int n;

  va_start(ap, fmt);
  n = port_vsprintf(buf, fmt, ap);
  va_end(ap);
  port_tty_write(buf, (size_t)n);
  return n;
}

int port_puts(const char *s)
{
  port_tty_write(s, strlen(s));
  port_tty_write("\n", 1);
  return 0;
}

char *port_fstrstr(const char *s, const char *sub)
{
  return strstr(s, sub);
}

/* ---------------------------------------------------------------------------------------------
   the rest of <dos.h> */

struct date { int da_year; char da_day; char da_mon; };
struct time { unsigned char ti_min, ti_hour, ti_hund, ti_sec; };

void getdate(struct date *d)
{
  d->da_year = 1993;
  d->da_day = 1;
  d->da_mon = 1;
}

void gettime(struct time *t)
{
  t->ti_min = t->ti_hour = t->ti_hund = t->ti_sec = 0;
}

void sound(unsigned hz)
{
  (void)hz;
}

void nosound(void)
{
}

void delay(unsigned ms)
{
  uint64_t end = port_now_ms() + ms;
  while (port_now_ms() < end) {
    port_idle();
  }
}

/* overlay manager entry points the game calls at start-up: no extended memory for overlays */
int _OvrInitExt(unsigned long extStart, unsigned long extLength)
{
  (void)extStart; (void)extLength;
  return -1;
}

int _OvrInitEms(unsigned emsHandle, unsigned emsFirst, unsigned emsPages)
{
  (void)emsHandle; (void)emsFirst; (void)emsPages;
  port_harness_io("open", 0, 0, 0, "EMMXXXX0");  /* the overlay manager's probe for EMS */
  return -1;
}
