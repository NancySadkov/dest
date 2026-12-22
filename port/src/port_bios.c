/* The BIOS and DOS-driver side of the SDL3 port: the BIOS keyboard ring (INT 16h), the mouse driver
   (INT 33h, with the game's event handler), VGA mode setting and the DAC, the DOS console (the text
   screen printf writes to) and the BIOS clock.  All of it keeps its state where DOS keeps it: the
   BIOS data area, the text screen at B800:0000 and the frame buffer at A000:0000 are in the arena. */
#include <stdio.h>
#include <string.h>
#include "port.h"
#include "port_vgadata.h"

uint8_t port_dac[256][3];
int port_dac_dirty = 1;

/* ---- BIOS data area -------------------------------------------------------------------- */

/* DOS memory 0035:19C0 (linear 1D10h), a table of DOSBox's DOS kernel, the same in every run.
   The original reads it as a leader's sheet: GLeaderSheets[0xFF], past the array, holds the
   number 0x003519C0 (expThresholds[0][35]), and an unowned unit or square has party 0xFF (see
   PARTY_SHEET).  0xAE bytes, a char_sheet_t. */
static const uint8_t dos_1d10[0xAE] = {
    0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB,
    0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB,
    0xBC, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB,
    0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB,
    0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB,
    0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB,
    0xFC, 0xFD, 0xFE, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

void port_bios_init(void)
{
  memcpy(port_mem + 0x1D10, dos_1d10, sizeof(dos_1d10));
  memset(port_mem + 0x400, 0, 0x100);
  MEM16(0x410) = 0x0063;                        /* equipment: VGA colour, mouse, FPU */
  MEM16(BDA_MEMKB) = 640;
  MEM16(BDA_KBHEAD) = 0x1E;
  MEM16(BDA_KBTAIL) = 0x1E;
  MEM16(BDA_KBSTART) = 0x1E;
  MEM16(BDA_KBEND) = 0x3E;
  MEM8(BDA_VMODE) = 3;
  MEM16(0x44A) = 80;
  MEM16(0x44C) = 0x1000;
  MEM16(0x463) = 0x3D4;
  MEM8(0x484) = 24;
  MEM16(0x485) = 16;
  MEM32(BDA_TICKS) = 0x10000;                   /* the harness's tick0 */
  {
    uint16_t *t = (uint16_t *)(port_mem + 0xB8000);
    int i;
    for (i = 0; i < 0x4000; i++) {
      t[i] = 0x0720;
    }
  }
}

/* ---- keyboard: the BIOS ring at 0040:001E (INT 16h) ------------------------------------ */

int port_kb_push(uint16_t word)
{
  uint16_t start = MEM16(BDA_KBSTART), end = MEM16(BDA_KBEND);
  uint16_t head = MEM16(BDA_KBHEAD), tail = MEM16(BDA_KBTAIL);
  uint16_t next = (uint16_t)(tail + 2);

  if (next >= end) {
    next = start;
  }
  if (next == head) {
    return 0;
  }
  MEM16(0x400 + tail) = word;
  MEM16(BDA_KBTAIL) = next;
  return 1;
}

int port_kb_avail(void)
{
  return MEM16(BDA_KBHEAD) != MEM16(BDA_KBTAIL);
}

uint16_t port_kb_pop(void)
{
  uint16_t head = MEM16(BDA_KBHEAD), word = MEM16(0x400 + head);

  head = (uint16_t)(head + 2);
  if (head >= MEM16(BDA_KBEND)) {
    head = MEM16(BDA_KBSTART);
  }
  MEM16(BDA_KBHEAD) = head;
  return word;
}

uint16_t biosReadKey(void)
{
  while (!port_kb_avail()) {
    port_idle();
  }
  return port_kb_pop();
}

char biosKeyAvail(void)
{
  port_idle();
  return (char)(port_kb_avail() ? 1 : 0);
}

/* ---- mouse driver (INT 33h) ------------------------------------------------------------ */

static struct {
  int installed;                                /* function 0 done */
  int x, y, buttons;                            /* driver coordinates: 0..639, 0..199 */
  int xmin, xmax, ymin, ymax;
  uint16_t mask;                                /* user handler's event mask (0 = none) */
  uint16_t pending;                             /* events not yet handed to the handler */
  uint16_t press0;                              /* left presses since function 5 */
} mouse = { 0, 320, 100, 0, 0, 639, 0, 199, 0, 0, 0 };   /* the pointer starts centred */

static int clampi(int v, int lo, int hi)
{
  return v < lo ? lo : v > hi ? hi : v;
}

void port_mouse_set(int x, int y, int buttons)
{
  uint16_t ev = 0;

  x = clampi(x, mouse.xmin, mouse.xmax);
  y = clampi(y, mouse.ymin, mouse.ymax);
  if (x != mouse.x || y != mouse.y) {
    ev |= 1;
  }
  if ((buttons & 1) && !(mouse.buttons & 1)) {
    ev |= 2;
    mouse.press0++;
  }
  if (!(buttons & 1) && (mouse.buttons & 1)) {
    ev |= 4;
  }
  if ((buttons & 2) && !(mouse.buttons & 2)) {
    ev |= 8;
  }
  if (!(buttons & 2) && (mouse.buttons & 2)) {
    ev |= 16;
  }
  mouse.x = x;
  mouse.y = y;
  mouse.buttons = buttons;
  mouse.pending |= ev;
}

void port_mouse_get(int *x, int *y, int *buttons)
{
  *x = mouse.x;
  *y = mouse.y;
  *buttons = mouse.buttons;
}

/* the driver calls the user handler from its interrupt; the port calls it at the next poll */
void port_mouse_events(void)
{
  uint16_t ev = (uint16_t)(mouse.pending & mouse.mask);

  mouse.pending = 0;
  if (ev && mouse.installed) {
    videoMiceEvent((int16_t)mouse.x, (int16_t)mouse.y, (unsigned char)ev);
  }
}

int16_t miceInitDriver(void)
{
  mouse.installed = 1;
  mouse.x = 320;                                /* function 0 (reset) centres the pointer */
  mouse.y = 100;
  mouse.xmin = 0;                               /* function 7: 0..27Fh */
  mouse.xmax = 0x27F;
  mouse.ymin = 0;                               /* function 8: 0..0C7h */
  mouse.ymax = 0xC7;
  mouse.x = clampi(mouse.x, 0, 0x27F);
  mouse.y = clampi(mouse.y, 0, 0xC7);
  mouse.mask = 3;                               /* function 0Ch: moves and left presses */
  mouse.pending = 0;
  return 0;
}

void miceDisableHandler(void)
{
  mouse.mask = 0;
}

uint16_t miceButtonsStates(void)
{
  port_idle();
  return (uint16_t)(mouse.buttons & 7);
}

uint16_t miceButton0PressStates(void)
{
  port_idle();
  mouse.press0 = 0;
  return (uint16_t)(mouse.buttons & 7);
}

void miceSetPosition(uint16_t col, uint16_t row)
{
  mouse.x = clampi(col, mouse.xmin, mouse.xmax);
  mouse.y = clampi(row, mouse.ymin, mouse.ymax);
}

/* ---- video (INT 10h) ---------------------------------------------------------------------- */

uint8_t port_video_mode(void)
{
  return MEM8(BDA_VMODE);
}

static void text_clear(int attr)
{
  uint16_t *t = (uint16_t *)(port_mem + 0xB8000);
  int i;
  for (i = 0; i < 80 * 25; i++) {
    t[i] = (uint16_t)((attr << 8) | ' ');
  }
}

void biosVideoCall(uint16_t ax)
{
  uint8_t ah = (uint8_t)(ax >> 8), al = (uint8_t)ax;
  int i;

  if (ah != 0) {
    return;
  }
  if ((al & 0x7F) == 0x13) {
    if (!(al & 0x80)) {
      memset(port_mem + 0xA0000, 0, 0x10000);
    }
    MEM8(BDA_VMODE) = 0x13;
    MEM16(0x44A) = 40;
    for (i = 0; i < 248; i++) {
      port_dac[i][0] = vga_default_palette[i][0];
      port_dac[i][1] = vga_default_palette[i][1];
      port_dac[i][2] = vga_default_palette[i][2];
    }
    for (; i < 256; i++) {
      port_dac[i][0] = port_dac[i][1] = port_dac[i][2] = 0;
    }
  } else {
    if (!(al & 0x80)) {
      uint16_t *t = (uint16_t *)(port_mem + 0xB8000);
      for (i = 0; i < 0x4000; i++) {
        t[i] = 0x0720;
      }
    }
    MEM8(BDA_VMODE) = (uint8_t)(al & 0x7F);
    MEM16(0x44A) = 80;
  }
  MEM16(BDA_CURSOR) = 0;
  port_dac_dirty = 1;
}

/* ---- the DOS console: printf through the BIOS teletype -------------------------------------- */

static void tty_scroll(void)
{
  uint16_t *t = (uint16_t *)(port_mem + 0xB8000);
  int i;
  memmove(t, t + 80, 80 * 24 * 2);
  for (i = 0; i < 80; i++) {
    t[80 * 24 + i] = 0x0720;
  }
}

static void tty_char(unsigned char c)
{
  uint8_t col = MEM8(BDA_CURSOR), row = MEM8(BDA_CURSOR + 1);

  switch (c) {
  case '\r':
    col = 0;
    break;
  case '\n':
    if (++row > 24) {
      row = 24;
      tty_scroll();
    }
    break;
  case '\b':
    if (col > 0) {
      col--;
    }
    break;
  case 7:
    break;
  default:
    port_mem[0xB8000 + (row * 80 + col) * 2] = c;
    if (++col >= 80) {
      col = 0;
      if (++row > 24) {
        row = 24;
        tty_scroll();
      }
    }
    break;
  }
  MEM8(BDA_CURSOR) = col;
  MEM8(BDA_CURSOR + 1) = row;
}

/* stdout is a text-mode stream: \n goes out as CR LF */
void port_tty_write(const char *s, size_t n)
{
  size_t i;

  if (port_headless()) {
    fwrite(s, 1, n, stderr);                    /* the harness log keeps the console text */
  }
  if (MEM8(BDA_VMODE) == 0x13) {
    return;                                     /* (the BIOS would draw it into the picture) */
  }
  for (i = 0; i < n; i++) {
    if (s[i] == '\n') {
      tty_char('\r');
    }
    tty_char((unsigned char)s[i]);
  }
}

void clrscr(void)
{
  text_clear(0x07);
  MEM16(BDA_CURSOR) = 0;
}

/* ---- the BIOS clock (IRQ 0) ------------------------------------------------------------------ */

void port_tick_advance(uint32_t n)
{
  while (n--) {
    uint32_t t = VMEM32(BDA_TICKS) + 1;
    if (t >= 0x1800B0u) {
      t = 0;
      MEM8(BDA_MIDNIGHT) = 1;
    }
    VMEM32(BDA_TICKS) = t;
  }
}
