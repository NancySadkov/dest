/* The host side of the SDL3 port: the window, the keyboard and the mouse, the BIOS clock and the
   picture.

   Interactive, the game runs on its own thread as it ran on the DOS machine, and this thread is
   the hardware around it: it moves the BIOS clock 18.2 times a second (IRQ 0), turns key presses
   into BIOS keyboard words and mouse motion into driver state, and shows the VGA frame buffer (or
   the text screen) 60 times a second.  Input reaches the game at its next poll point (a routine
   entry, see port_harness.c), where an interrupt could have come in on the DOS machine.

   Under the state harness (--scenario) there is no window and no thread: the game runs on the main
   thread and the scenario supplies the keys, the mouse and the clock. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "port.h"
#include "port_vgadata.h"

#define TICK_HZ         (1193182.0 / 65536.0)
#define WIN_SCALE       3

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static int tex_w, tex_h;
static int headless;
static volatile int quitting;
static uint64_t t0_ms;

int port_headless(void)
{
  return headless;
}

uint64_t port_now_ms(void)
{
  return SDL_GetTicks();
}

void port_quit(int code)
{
  quitting = 1;
  exit(code);
}

/* ---- input queue: filled here, drained on the game thread ---------------------------------- */

typedef struct { int kind, a, b, c; } inev_t;   /* kind 1 key word, 2 mouse x y buttons */
static SDL_Mutex *in_lock;
static inev_t in_q[256];
static int in_head, in_tail;
volatile int port_input_pending;

static void in_push(int kind, int a, int b, int c)
{
  SDL_LockMutex(in_lock);
  if (((in_tail + 1) & 255) != in_head) {
    in_q[in_tail].kind = kind;
    in_q[in_tail].a = a;
    in_q[in_tail].b = b;
    in_q[in_tail].c = c;
    in_tail = (in_tail + 1) & 255;
  }
  port_input_pending = 1;
  SDL_UnlockMutex(in_lock);
}

/* on the game thread: what came in since the last poll */
void port_input_drain(void)
{
  if (!in_lock) {
    return;
  }
  SDL_LockMutex(in_lock);
  port_input_pending = 0;
  while (in_head != in_tail) {
    inev_t e = in_q[in_head];
    in_head = (in_head + 1) & 255;
    if (e.kind == 1) {
      port_kb_push((uint16_t)e.a);
    } else if (e.kind == 2) {
      port_mouse_set(e.a, e.b, e.c);
    } else if (e.kind == 3) {
      MEM8(BDA_KBFLAGS) = (uint8_t)e.a;
    }
  }
  SDL_UnlockMutex(in_lock);
  port_mouse_events();
}

/* ---- keys: SDL scancode -> BIOS keyboard word (scan code << 8 | character) ------------------- */

typedef struct { SDL_Scancode sc; uint8_t scan; char normal, shifted; } keymap_t;
static const keymap_t keymap[] = {
  { SDL_SCANCODE_ESCAPE, 0x01, 27, 27 },
  { SDL_SCANCODE_1, 0x02, '1', '!' }, { SDL_SCANCODE_2, 0x03, '2', '@' }, { SDL_SCANCODE_3, 0x04, '3', '#' },
  { SDL_SCANCODE_4, 0x05, '4', '$' }, { SDL_SCANCODE_5, 0x06, '5', '%' }, { SDL_SCANCODE_6, 0x07, '6', '^' },
  { SDL_SCANCODE_7, 0x08, '7', '&' }, { SDL_SCANCODE_8, 0x09, '8', '*' }, { SDL_SCANCODE_9, 0x0A, '9', '(' },
  { SDL_SCANCODE_0, 0x0B, '0', ')' }, { SDL_SCANCODE_MINUS, 0x0C, '-', '_' }, { SDL_SCANCODE_EQUALS, 0x0D, '=', '+' },
  { SDL_SCANCODE_BACKSPACE, 0x0E, 8, 8 }, { SDL_SCANCODE_TAB, 0x0F, 9, 0 },
  { SDL_SCANCODE_Q, 0x10, 'q', 'Q' }, { SDL_SCANCODE_W, 0x11, 'w', 'W' }, { SDL_SCANCODE_E, 0x12, 'e', 'E' },
  { SDL_SCANCODE_R, 0x13, 'r', 'R' }, { SDL_SCANCODE_T, 0x14, 't', 'T' }, { SDL_SCANCODE_Y, 0x15, 'y', 'Y' },
  { SDL_SCANCODE_U, 0x16, 'u', 'U' }, { SDL_SCANCODE_I, 0x17, 'i', 'I' }, { SDL_SCANCODE_O, 0x18, 'o', 'O' },
  { SDL_SCANCODE_P, 0x19, 'p', 'P' }, { SDL_SCANCODE_LEFTBRACKET, 0x1A, '[', '{' },
  { SDL_SCANCODE_RIGHTBRACKET, 0x1B, ']', '}' }, { SDL_SCANCODE_RETURN, 0x1C, 13, 13 },
  { SDL_SCANCODE_A, 0x1E, 'a', 'A' }, { SDL_SCANCODE_S, 0x1F, 's', 'S' }, { SDL_SCANCODE_D, 0x20, 'd', 'D' },
  { SDL_SCANCODE_F, 0x21, 'f', 'F' }, { SDL_SCANCODE_G, 0x22, 'g', 'G' }, { SDL_SCANCODE_H, 0x23, 'h', 'H' },
  { SDL_SCANCODE_J, 0x24, 'j', 'J' }, { SDL_SCANCODE_K, 0x25, 'k', 'K' }, { SDL_SCANCODE_L, 0x26, 'l', 'L' },
  { SDL_SCANCODE_SEMICOLON, 0x27, ';', ':' }, { SDL_SCANCODE_APOSTROPHE, 0x28, '\'', '"' },
  { SDL_SCANCODE_GRAVE, 0x29, '`', '~' }, { SDL_SCANCODE_BACKSLASH, 0x2B, '\\', '|' },
  { SDL_SCANCODE_Z, 0x2C, 'z', 'Z' }, { SDL_SCANCODE_X, 0x2D, 'x', 'X' }, { SDL_SCANCODE_C, 0x2E, 'c', 'C' },
  { SDL_SCANCODE_V, 0x2F, 'v', 'V' }, { SDL_SCANCODE_B, 0x30, 'b', 'B' }, { SDL_SCANCODE_N, 0x31, 'n', 'N' },
  { SDL_SCANCODE_M, 0x32, 'm', 'M' }, { SDL_SCANCODE_COMMA, 0x33, ',', '<' }, { SDL_SCANCODE_PERIOD, 0x34, '.', '>' },
  { SDL_SCANCODE_SLASH, 0x35, '/', '?' }, { SDL_SCANCODE_KP_MULTIPLY, 0x37, '*', '*' },
  { SDL_SCANCODE_SPACE, 0x39, ' ', ' ' },
  { SDL_SCANCODE_F1, 0x3B, 0, 0 }, { SDL_SCANCODE_F2, 0x3C, 0, 0 }, { SDL_SCANCODE_F3, 0x3D, 0, 0 },
  { SDL_SCANCODE_F4, 0x3E, 0, 0 }, { SDL_SCANCODE_F5, 0x3F, 0, 0 }, { SDL_SCANCODE_F6, 0x40, 0, 0 },
  { SDL_SCANCODE_F7, 0x41, 0, 0 }, { SDL_SCANCODE_F8, 0x42, 0, 0 }, { SDL_SCANCODE_F9, 0x43, 0, 0 },
  { SDL_SCANCODE_F10, 0x44, 0, 0 },
  { SDL_SCANCODE_HOME, 0x47, 0, 0 }, { SDL_SCANCODE_UP, 0x48, 0, 0 }, { SDL_SCANCODE_PAGEUP, 0x49, 0, 0 },
  { SDL_SCANCODE_KP_MINUS, 0x4A, '-', '-' }, { SDL_SCANCODE_LEFT, 0x4B, 0, 0 }, { SDL_SCANCODE_KP_5, 0x4C, 0, '5' },
  { SDL_SCANCODE_RIGHT, 0x4D, 0, 0 }, { SDL_SCANCODE_KP_PLUS, 0x4E, '+', '+' }, { SDL_SCANCODE_END, 0x4F, 0, 0 },
  { SDL_SCANCODE_DOWN, 0x50, 0, 0 }, { SDL_SCANCODE_PAGEDOWN, 0x51, 0, 0 }, { SDL_SCANCODE_INSERT, 0x52, 0, 0 },
  { SDL_SCANCODE_DELETE, 0x53, 0, 0 }, { SDL_SCANCODE_KP_ENTER, 0x1C, 13, 13 },
  { SDL_SCANCODE_KP_8, 0x48, 0, '8' }, { SDL_SCANCODE_KP_2, 0x50, 0, '2' }, { SDL_SCANCODE_KP_4, 0x4B, 0, '4' },
  { SDL_SCANCODE_KP_6, 0x4D, 0, '6' }, { SDL_SCANCODE_KP_7, 0x47, 0, '7' }, { SDL_SCANCODE_KP_9, 0x49, 0, '9' },
  { SDL_SCANCODE_KP_1, 0x4F, 0, '1' }, { SDL_SCANCODE_KP_3, 0x51, 0, '3' },
};

static void key_down(const SDL_KeyboardEvent *k)
{
  size_t i;
  SDL_Keymod mod = k->mod;

  for (i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++) {
    const keymap_t *m = &keymap[i];
    uint8_t scan = m->scan, ch;
    if (m->sc != k->scancode) {
      continue;
    }
    if (mod & SDL_KMOD_ALT) {
      ch = 0;
      if (scan >= 0x3B && scan <= 0x44) {
        scan = (uint8_t)(scan + 0x2D);          /* Alt-F1.. 68h.. */
      }
    } else if (mod & SDL_KMOD_CTRL) {
      ch = (m->normal >= 'a' && m->normal <= 'z') ? (uint8_t)(m->normal - 'a' + 1) : 0;
      if (scan >= 0x3B && scan <= 0x44) {
        scan = (uint8_t)(scan + 0x23);
      }
    } else if (mod & SDL_KMOD_SHIFT) {
      ch = (uint8_t)m->shifted;
      if (scan >= 0x3B && scan <= 0x44) {
        scan = (uint8_t)(scan + 0x19);
      }
    } else {
      ch = (uint8_t)m->normal;
      if ((mod & SDL_KMOD_CAPS) && ch >= 'a' && ch <= 'z') {
        ch = (uint8_t)(ch - 32);
      }
    }
    in_push(1, (scan << 8) | ch, 0, 0);
    return;
  }
}

static void shift_flags(SDL_Keymod mod)
{
  int f = 0;
  if (mod & SDL_KMOD_RSHIFT) f |= 1;
  if (mod & SDL_KMOD_LSHIFT) f |= 2;
  if (mod & SDL_KMOD_CTRL) f |= 4;
  if (mod & SDL_KMOD_ALT) f |= 8;
  if (mod & SDL_KMOD_NUM) f |= 0x20;
  if (mod & SDL_KMOD_CAPS) f |= 0x40;
  in_push(3, f, 0, 0);
}

/* ---- the picture ------------------------------------------------------------------------------ */

static uint32_t frame[720 * 400];
static const uint8_t cga[16][3] = {
  { 0, 0, 0 }, { 0, 0, 42 }, { 0, 42, 0 }, { 0, 42, 42 }, { 42, 0, 0 }, { 42, 0, 42 }, { 42, 21, 0 }, { 42, 42, 42 },
  { 21, 21, 21 }, { 21, 21, 63 }, { 21, 63, 21 }, { 21, 63, 63 }, { 63, 21, 21 }, { 63, 21, 63 }, { 63, 63, 21 }, { 63, 63, 63 }
};

static uint32_t rgb6(const uint8_t *c)
{
  return 0xFF000000u | ((uint32_t)(c[0] * 255 / 63) << 16) | ((uint32_t)(c[1] * 255 / 63) << 8) | (uint32_t)(c[2] * 255 / 63);
}

static void draw_frame(int *w, int *h)
{
  if (port_video_mode() == 0x13) {
    uint32_t pal[256];
    const uint8_t *vram = port_mem + 0xA0000;
    int i;
    for (i = 0; i < 256; i++) {
      pal[i] = rgb6(port_dac[i]);
    }
    for (i = 0; i < 320 * 200; i++) {
      frame[i] = pal[vram[i]];
    }
    *w = 320;
    *h = 200;
  } else {
    const uint8_t *t = port_mem + 0xB8000;
    int row, col, y, x;
    uint32_t pal[16];
    for (x = 0; x < 16; x++) {
      pal[x] = rgb6(cga[x]);
    }
    for (row = 0; row < 25; row++) {
      for (col = 0; col < 80; col++) {
        uint8_t ch = t[(row * 80 + col) * 2], at = t[(row * 80 + col) * 2 + 1];
        uint32_t fg = pal[at & 15], bg = pal[(at >> 4) & 7];
        for (y = 0; y < 16; y++) {
          uint8_t bits = vga_font16[ch * 16 + y];
          uint32_t *p = frame + (row * 16 + y) * 720 + col * 9;
          for (x = 0; x < 8; x++) {
            p[x] = (bits & (0x80 >> x)) ? fg : bg;
          }
          p[8] = (ch >= 0xC0 && ch <= 0xDF && (bits & 1)) ? fg : bg;
        }
      }
    }
    *w = 720;
    *h = 400;
  }
}

/* the current picture as a BMP file (the harness's `shot`, PORT_AUTOSHOT) */
int port_save_bmp(const char *path)
{
  int w, h, ok;
  SDL_Surface *sf;

  draw_frame(&w, &h);
  sf = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ARGB8888, frame, w * 4);
  if (!sf) {
    return 0;
  }
  ok = SDL_SaveBMP(sf, path);
  SDL_DestroySurface(sf);
  return ok;
}

void port_present(int force)
{
  int w, h;
  (void)force;
  if (headless || !renderer) {
    return;
  }
  draw_frame(&w, &h);
  if (!texture || w != tex_w || h != tex_h) {
    if (texture) {
      SDL_DestroyTexture(texture);
    }
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    tex_w = w;
    tex_h = h;
  }
  SDL_UpdateTexture(texture, NULL, frame, w * 4);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderTexture(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);
}

/* ---- poll points --------------------------------------------------------------------------------- */

void port_idle(void)
{
  if (port_harness_on) {
    port_harness_poll();
    return;
  }
  port_input_drain();
}

/* vgaWaitVerticalRetrace: the next 70 Hz retrace */
void port_wait_retrace(void)
{
  if (port_harness_on) {
    port_harness_poll();
    return;
  }
  {
    uint64_t ns = SDL_GetTicksNS(), period = 1000000000ull / 70;
    uint64_t next = (ns / period + 1) * period;
    SDL_DelayPrecise(next - ns);
  }
  port_input_drain();
}

/* ---- the machine --------------------------------------------------------------------------------- */

static char *game_argv[4];
static int game_argc;

static int SDLCALL game_thread(void *ud)
{
  (void)ud;
  main_game((int16_t)game_argc, game_argv);
  quitting = 1;
  exit(0);
  return 0;
}

static void find_root(const char *exe, const char *opt)
{
  char buf[1024];
  const char *cands[3];
  int i;

  if (opt) {
    snprintf(port_root, 1024, "%s", opt);
    return;
  }
  /* the exe's own folder first: dropped into the game's folder, it plays from there */
  if (SDL_GetBasePath()) {
    FILE *f;
    snprintf(buf, sizeof(buf), "%sSTRONG.DAT", SDL_GetBasePath());
    f = fopen(buf, "rb");
    if (f) {
      fclose(f);
      _fullpath(port_root, SDL_GetBasePath(), 1024);
      return;
    }
  }
  cands[0] = "game";
  cands[1] = "..\\..\\game";
  cands[2] = ".";
  for (i = 0; i < 3; i++) {
    FILE *f;
    snprintf(buf, sizeof(buf), "%s\\STRONG.DAT", cands[i]);
    f = fopen(buf, "rb");
    if (f) {
      fclose(f);
      _fullpath(port_root, cands[i], 1024);
      return;
    }
  }
  (void)exe;
  _fullpath(port_root, ".", 1024);
}

static void usage(void)
{
  fprintf(stderr,
    "StrongSDL [--root DIR] [--nosound] [--monitor] [game arguments]\n"
    "  --root DIR   the directory that is drive C: (holds STRONG.DAT); default ./game\n"
    "  --monitor    headless, driven by the state harness on stdin/stdout (scripts/portharn.py)\n");
}

int main(int argc, char **argv)
{
  const char *root = NULL;
  int sound = 1, monitor = 0, i;
  static char arg0[64];

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) {
      root = argv[++i];
    } else if (strcmp(argv[i], "--monitor") == 0) {
      monitor = 1;
    } else if (strcmp(argv[i], "--nosound") == 0) {
      sound = 0;
    } else if (strcmp(argv[i], "--help") == 0) {
      usage();
      return 0;
    } else if (game_argc < 3) {
      game_argv[1 + game_argc++] = argv[i];
    }
  }
  find_root(argv[0], root);
  port_dos_args(arg0, sizeof(arg0));
  game_argv[0] = arg0;
  game_argc++;
  headless = monitor;

  port_bios_init();
  port_dos_init(game_argc, game_argv);
  t0_ms = SDL_GetTicks();

  if (headless) {
    if (!SDL_Init(0)) {
      fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    }
    port_audio_init(0);
    port_harness_init(NULL, NULL);
    main_game((int16_t)game_argc, game_argv);
    port_harness_finish("exit");
    return 0;
  }

  if (!SDL_Init(SDL_INIT_VIDEO | (sound ? SDL_INIT_AUDIO : 0))) {
    fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    return 1;
  }
  if (!SDL_CreateWindowAndRenderer("Stronghold", 320 * WIN_SCALE, 240 * WIN_SCALE, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
    fprintf(stderr, "SDL_CreateWindowAndRenderer: %s\n", SDL_GetError());
    return 1;
  }
  SDL_SetRenderLogicalPresentation(renderer, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX);
  SDL_SetRenderVSync(renderer, 1);
  SDL_HideCursor();
  in_lock = SDL_CreateMutex();
  port_audio_init(sound);
  {
    SDL_Thread *th = SDL_CreateThread(game_thread, "game", NULL);
    uint64_t ticks_done = 0, next_shot = 0;
    const char *autoshot = SDL_getenv("PORT_AUTOSHOT");
    int shot_no = 0;
    if (!th) {
      fprintf(stderr, "SDL_CreateThread: %s\n", SDL_GetError());
      return 1;
    }
    while (!quitting) {
      SDL_Event e;
      uint64_t due;
      int buttons_changed = 0;
      while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
          quitting = 1;
          break;
        case SDL_EVENT_KEY_DOWN:
          shift_flags(e.key.mod);
          key_down(&e.key);
          break;
        case SDL_EVENT_KEY_UP:
          shift_flags(e.key.mod);
          break;
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
          buttons_changed = 1;
          break;
        default:
          break;
        }
      }
      if (buttons_changed) {
        float mx, my, lx, ly;
        SDL_MouseButtonFlags b = SDL_GetMouseState(&mx, &my);
        int x, y, btn = 0;
        SDL_RenderCoordinatesFromWindow(renderer, mx, my, &lx, &ly);
        x = (int)lx;                            /* 640 wide: the driver's 0..639 */
        y = (int)(ly * 200.0f / 480.0f);
        if (b & SDL_BUTTON_LMASK) btn |= 1;
        if (b & SDL_BUTTON_RMASK) btn |= 2;
        if (b & SDL_BUTTON_MMASK) btn |= 4;
        in_push(2, x < 0 ? 0 : x > 639 ? 639 : x, y < 0 ? 0 : y > 199 ? 199 : y, btn);
      }
      due = (uint64_t)((double)(SDL_GetTicks() - t0_ms) * TICK_HZ / 1000.0);
      if (due > ticks_done) {
        port_tick_advance((uint32_t)(due - ticks_done));
        ticks_done = due;
      }
      port_present(0);
      if (autoshot && SDL_GetTicks() >= next_shot) {
        char path[1100];
        snprintf(path, sizeof(path), "%s\\shot_%03d.bmp", autoshot, shot_no++);
        port_save_bmp(path);
        next_shot = SDL_GetTicks() + 2000;
      }
    }
  }
  port_audio_shutdown();
  exit(0);
}
