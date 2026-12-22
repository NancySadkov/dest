/* The routine-entry hook and the state-harness monitor of the SDL3 port.

   Every game routine starts with a call to _penter (/Gh).  Interactive, that is where input from
   the window thread reaches the game, as an interrupt would on the DOS machine.

   Under the state harness (--monitor) the port is what the modded DOSBox-X is to
   scripts/stateharn.py: a machine a controller stops and starts, reads and writes.  It speaks the
   same line protocol on stdin/stdout (scripts/portharn.py drives it with stateharn's scenario
   runner, so every scenario command means the same thing for both):

     peek LIN N | pokeb LIN V | poked LIN V | dump LIN N PATH     memory (LIN: DOS linear address)
     bp ADDR | bpwritel LIN | bpclear | bpwriteclear              ADDR: a routine's host address
     run | halt | ping | quit
     fbdump PATH | bmp PATH | mstate | mabs X Y | mdown | mup | wavstart PATH | wavstop
     seed V (the pending srand8 seed) | iotrace 0|1 | ppt N (routine entries per BIOS tick)
     invoke FN STR N ARG... (call routine FN from the halted entry; see run_invokes) | where
     cover PATH (each routine entered so far and how often: "ADDR COUNT" lines)

   A stop is reported as "HALT: BP hit: #n at ADDR caller=RET args=...", "HALT: MEMWRITE hit:
   bp#n phys=LIN eip=WRITER", "HALT: IO {...}" (a DOS file call, with iotrace), "HALT: INVOKED
   eax=V", "HALT: CRASH ..." (an exception in the game, with the last routines entered) or
   "HALT: START".

   Time is virtual: the BIOS clock moves one tick every `ppt` routine entries (and port poll
   points), so a run is the same every time.  A loop that waits on the clock without calling
   anything gets its ticks from a watchdog thread that suspends the game thread, as the timer
   interrupt would have come in.  Memory-write breakpoints are exact: the watched pages are made
   read-only, and a write to one is let through by single-stepping the writing instruction. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

int port_harness_on;
extern volatile int port_input_pending;
void port_input_drain(void);
void srand8(uint32_t seed);
void port_audio_set_sink(void (*sink)(const int16_t *frames, int n));

#define MAX_BP          64
#define MAX_WATCH       64

static volatile int in_hook;
static volatile LONG ent;                       /* routine entries (and poll points) so far */
static int ppt = 2000;
static int since_tick;
static uintptr_t bps[MAX_BP];
static int nbp;
static uint32_t watches[MAX_WATCH];
static int nwatch;
static volatile int halted;                     /* the game thread waits for `run` */
static volatile int suspended;                  /* ... or is suspended by the watchdog */
static volatile int want_halt;
static volatile int running;                    /* past START */
static volatile int in_veh;
static int iotrace;
static uint32_t *pending_seed;
static HANDLE resume_ev, game_thread, out_h;
static CRITICAL_SECTION out_cs;
static int mouse_x, mouse_y, mouse_btn;

/* ---- output: Win32 only (the watchdog may stop the game thread inside the C library) -------- */

static void out_line(const char *s)
{
  DWORD n;
  EnterCriticalSection(&out_cs);
  WriteFile(out_h, s, (DWORD)strlen(s), &n, NULL);
  WriteFile(out_h, "\n", 1, &n, NULL);
  LeaveCriticalSection(&out_cs);
}

static char *hex(char *o, uint32_t v, int digits)
{
  static const char d[] = "0123456789ABCDEF";
  int i;
  for (i = digits - 1; i >= 0; i--) {
    *o++ = d[(v >> (i * 4)) & 15];
  }
  *o = 0;
  return o;
}

/* ---- write watches: read-only pages ----------------------------------------------------------- */

static uintptr_t page_of(uint32_t lin)
{
  return ((uintptr_t)(port_mem + lin)) & ~(uintptr_t)0xFFF;
}

static void protect_watches(int on)
{
  int i;
  DWORD old;
  for (i = 0; i < nwatch; i++) {
    VirtualProtect((void *)page_of(watches[i]), 1, on ? PAGE_READONLY : PAGE_READWRITE, &old);
  }
}

static uintptr_t step_pages[8];
static int nstep;
static uintptr_t fault_addr;
static uintptr_t fault_eip;                     /* the writing instruction (reported) */
static int fault_watch;

/* The watch a write at `addr` hits.  A watch is one byte, as the DOS harness's (`bpwritel`).
   The fault gives the first byte written, not the size: a write that starts at the byte hits
   it; one that starts below it (a wider store that may reach it) is decided after the step, by
   whether the byte changed. */
static int cand_watch = -1;                     /* that case: the watch, and its byte before */
static uint8_t cand_before;

static int watch_hit(uintptr_t addr)
{
  int i;
  for (i = 0; i < nwatch; i++) {
    uintptr_t w = (uintptr_t)(port_mem + watches[i]);
    if (addr == w) {
      return i;
    }
  }
  for (i = 0; i < nwatch; i++) {
    uintptr_t w = (uintptr_t)(port_mem + watches[i]);
    if (addr < w && w < addr + 16 && cand_watch < 0) {
      cand_watch = i;
      cand_before = *(const uint8_t *)w;
    }
  }
  return -1;
}

static void mon_halt(const char *msg);
static const uint32_t *cur_args;               /* the entered routine's arguments (bp reports) */
static uintptr_t recent[32];                   /* the last routines entered (`where`) */
static unsigned recent_n;
static uintptr_t recent_from[32];              /* where each was called from (`where`) */

/* a fault the port does not handle: say where, then let the process die */
static void crash_report(EXCEPTION_POINTERS *x)
{
  char msg[600], *o = msg;
  unsigned i;
  o += sprintf(o, "HALT: CRASH code=%08X eip=%08X addr=%08X recent=", (unsigned)x->ExceptionRecord->ExceptionCode,
               (unsigned)x->ContextRecord->Eip,
               (unsigned)(x->ExceptionRecord->NumberParameters >= 2 ? x->ExceptionRecord->ExceptionInformation[1] : 0));
  for (i = 0; i < 16; i++) {
    o += sprintf(o, "%08X ", (unsigned)recent[(recent_n - 1 - i) & 31]);
  }
  o += sprintf(o, "stack=");
  for (i = 0; i < 12; i++) {
    o += sprintf(o, "%08X ", ((unsigned *)x->ContextRecord->Esp)[i]);
  }
  o += sprintf(o, "ecx=%08X edi=%08X", (unsigned)x->ContextRecord->Ecx, (unsigned)x->ContextRecord->Edi);
  out_line(msg);
}

static LONG CALLBACK veh(EXCEPTION_POINTERS *x)
{
  EXCEPTION_RECORD *r = x->ExceptionRecord;

  if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2 && r->ExceptionInformation[0] == 1) {
    uintptr_t a = (uintptr_t)r->ExceptionInformation[1];
    DWORD old;
    if (a < (uintptr_t)port_mem || a >= (uintptr_t)port_mem + PORT_MEM_SIZE || nstep >= 8) {
      crash_report(x);
      return EXCEPTION_CONTINUE_SEARCH;
    }
    in_veh = 1;
    step_pages[nstep++] = a & ~(uintptr_t)0xFFF;
    VirtualProtect((void *)(a & ~(uintptr_t)0xFFF), 1, PAGE_READWRITE, &old);
    if (nstep == 1) {
      fault_addr = a;
      fault_eip = x->ContextRecord->Eip;
      fault_watch = watch_hit(a);
    } else if (fault_watch < 0) {
      fault_watch = watch_hit(a);
    }
    x->ContextRecord->EFlags |= 0x100;          /* trap after the write */
    return EXCEPTION_CONTINUE_EXECUTION;
  }
  if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r->ExceptionCode == EXCEPTION_INT_DIVIDE_BY_ZERO
      || r->ExceptionCode == EXCEPTION_STACK_OVERFLOW || r->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION) {
    crash_report(x);
    return EXCEPTION_CONTINUE_SEARCH;
  }
  if (r->ExceptionCode == EXCEPTION_SINGLE_STEP && nstep > 0) {
    int i, w = fault_watch;
    DWORD old;
    uintptr_t a = fault_addr;
    if (w < 0 && cand_watch >= 0 &&
        cand_before != port_mem[watches[cand_watch]]) {
      w = cand_watch;
    }
    cand_watch = -1;
    for (i = 0; i < nstep; i++) {
      VirtualProtect((void *)step_pages[i], 1, PAGE_READONLY, &old);
    }
    nstep = 0;
    in_veh = 0;
    if (w >= 0 && running) {
      char msg[80], *o;
      strcpy(msg, "MEMWRITE hit: bp#");
      o = msg + strlen(msg);
      o += sprintf(o, "%d phys=", w);
      hex(o, watches[w], 5);
      sprintf(o + 5, " eip=%08X", (unsigned)fault_eip);
      (void)a;
      mon_halt(msg);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
  }
  return EXCEPTION_CONTINUE_SEARCH;
}

/* ---- stops ------------------------------------------------------------------------------------ */

/* The mouse driver's interrupt: the game's handler (videoMiceEvent) runs as a routine of its own,
   whose entry the harness sees (a `call videoMiceEvent` waits for it) and counts, as DOSBox sees
   the handler the driver calls. */
static void mouse_interrupt(void)
{
  int hook = in_hook;
  const uint32_t *args = cur_args;
  in_hook = 0;
  port_mouse_events();
  in_hook = hook;
  cur_args = args;
}

static void mon_halt(const char *msg)
{
  char line[400];
  snprintf(line, sizeof(line), "HALT: %s", msg);
  halted = 1;
  out_line(line);
  WaitForSingleObject(resume_ev, INFINITE);
  if (!in_veh) {
    /* a mouse move or button the harness made while the game stood: the driver's interrupt
       comes as soon as the machine runs again, before the game goes on (the original drops a
       move that comes while the cursor's previous one is still to be drawn) */
    mouse_interrupt();
  }
}

/* one BIOS tick of virtual time */
static void virtual_tick(void)
{
  port_tick_advance(1);
  port_audio_advance_ms(55);
}


/* `invoke FN STR N ARG...` (hex): call the game routine FN with N 32-bit cdecl arguments from the
   game thread, at the routine entry it is halted at (the DOS harness calls it from the stopped
   overlay stub), then halt with `INVOKED eax=...`, and with STR set the bytes of the string at
   EAX up to its NUL. */
static volatile int inv_pending;
static uintptr_t inv_fn;
static uint32_t inv_args[16];
static int inv_n, inv_str;

static uint32_t call_cdecl(uintptr_t fn, const uint32_t *args, int n)
{
  uint32_t r;
  __asm {
    mov  ebx, esp
    mov  ecx, n
    mov  esi, args
  push_arg:
    test ecx, ecx
    jz   pushed
    push dword ptr [esi + ecx * 4 - 4]
    dec  ecx
    jmp  push_arg
  pushed:
    call fn
    mov  esp, ebx
    mov  r, eax
  }
  return r;
}

static void run_invokes(void)
{
  while (inv_pending) {
    char msg[300], *o;
    uint32_t r;
    int hook = in_hook;
    const uint32_t *args = cur_args;
    inv_pending = 0;
    in_hook = 0;
    r = call_cdecl(inv_fn, inv_args, inv_n);
    in_hook = hook;
    cur_args = args;
    o = msg + sprintf(msg, "INVOKED eax=%08X", r);
    if (inv_str) {
      int i;
      o += sprintf(o, " str=");
      __try {
        for (i = 0; i < 64 && ((const unsigned char *)(uintptr_t)r)[i]; i++) {
          o = hex(o, ((const unsigned char *)(uintptr_t)r)[i], 2);
        }
      } __except (EXCEPTION_EXECUTE_HANDLER) {
        o += sprintf(o, "?");
      }
    }
    mon_halt(msg);
  }
}

/* ---- coverage: how often each routine was entered -------------------------------------------- */

#define COVER_SLOTS     16384                   /* a power of two, well above the routine count */
static uintptr_t cover_fn[COVER_SLOTS];
static uint32_t cover_n[COVER_SLOTS];

static void cover_hit(uintptr_t func)
{
  unsigned h = (unsigned)(func * 2654435761u) & (COVER_SLOTS - 1);
  while (cover_fn[h] != func && cover_fn[h] != 0) {
    h = (h + 1) & (COVER_SLOTS - 1);
  }
  cover_fn[h] = func;
  cover_n[h]++;
}

static int cover_write(const char *path)
{
  FILE *f = fopen(path, "w");
  int i;
  if (!f) {
    return 0;
  }
  for (i = 0; i < COVER_SLOTS; i++) {
    if (cover_fn[i]) {
      fprintf(f, "%08X %u\n", (unsigned)cover_fn[i], (unsigned)cover_n[i]);
    }
  }
  fclose(f);
  return 1;
}

static void harness_step(uintptr_t func, const char *extra)
{
  int i;

  InterlockedIncrement(&ent);
  if (func) {
    recent_from[recent_n & 31] = cur_args ? cur_args[-1] : 0;  /* the routine's return address */
    recent[recent_n++ & 31] = func;
    cover_hit(func);
  }
  mouse_interrupt();
  if (++since_tick >= ppt) {
    since_tick = 0;
    virtual_tick();
  }
  if (want_halt) {
    want_halt = 0;
    mon_halt("halted");
    run_invokes();
  }
  if (func) {
    for (i = 0; i < nbp; i++) {
      if (bps[i] == func) {
        char msg[300], *o;
        o = msg + sprintf(msg, "BP hit: #%d at ", i);
        o = hex(o, (uint32_t)func, 8);
        if (extra) {
          o += sprintf(o, "%s", extra);
        }
        if (cur_args) {
          const uint32_t *a = cur_args;
          sprintf(o, " caller=%08X args=%08X %08X %08X %08X %08X %08X %08X %08X %08X %08X", a[-1], a[0],
                  a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]);
        }
        mon_halt(msg);
        run_invokes();
        break;
      }
    }
  }
}

/* every game routine starts with a call here */
static void __cdecl routine_entry(uint32_t ret)
{
  if (in_hook) {
    return;
  }
  in_hook = 1;
  if (!port_harness_on) {
    if (port_input_pending) {
      port_input_drain();
    }
  } else if (running) {
    /* the routine's arguments: above _penter's frame (the pushed return address, PUSHFD,
       PUSHAD, the return into the routine) and the routine's own return address */
    cur_args = (const uint32_t *)((const char *)&ret + 48);
    harness_step((uintptr_t)ret - 5, NULL);
    cur_args = NULL;
  }
  in_hook = 0;
}

__declspec(naked) void __cdecl _penter(void)
{
  __asm {
    pushad
    pushfd
    mov  eax, [esp + 36]
    push eax
    call routine_entry
    add  esp, 4
    popfd
    popad
    ret
  }
}

/* port routines that wait (BIOS keyboard, mouse, sound status) count as progress */
void port_harness_poll(void)
{
  if (in_hook || !running) {
    return;
  }
  in_hook = 1;
  harness_step(0, NULL);
  in_hook = 0;
}

void port_harness_on_srand8(uint32_t *seed)
{
  char extra[32];
  if (!port_harness_on || !running) {
    return;
  }
  pending_seed = seed;
  strcpy(extra, " seed=");
  hex(extra + 6, *seed, 8);
  in_hook = 1;
  harness_step((uintptr_t)srand8, extra);
  in_hook = 0;
  pending_seed = NULL;
}

void port_harness_io(const char *op, int al, int bx, uint32_t cxdx, const char *name)
{
  char msg[400], *o;
  int h, first = 1;

  if (!port_harness_on || !running || !iotrace) {
    return;
  }
  o = msg + sprintf(msg, "IO {\"op\": \"%s\", \"al\": %d, \"bx\": %d, \"cx\": %u, \"dx\": %u, \"used\": [",
                    op, al, bx, (unsigned)(cxdx >> 16), (unsigned)(cxdx & 0xFFFF));
  if (strcmp(op, "read") == 0 || strcmp(op, "write") == 0) {
    o = msg + sprintf(msg, "IO {\"op\": \"%s\", \"al\": %d, \"bx\": %d, \"cx\": %u, \"dx\": 0, \"used\": [",
                      op, al, bx, (unsigned)cxdx);
  }
  for (h = 0; h < 20; h++) {
    if (MEM8(LIN(PORT_PSP, 0x18 + h)) != 0xFF) {
      o += sprintf(o, first ? "%d" : ", %d", h);
      first = 0;
    }
  }
  o += sprintf(o, "]");
  if (name) {
    const char *p;
    o += sprintf(o, ", \"name\": \"");
    for (p = name; *p && o < msg + sizeof(msg) - 8; p++) {
      if (*p == '\\' || *p == '"') {
        *o++ = '\\';
      }
      *o++ = *p;
    }
    *o++ = '"';
  }
  strcpy(o, "}");
  in_hook = 1;
  mon_halt(msg);
  in_hook = 0;
}

/* ---- the watchdog: ticks for loops that call nothing -------------------------------------------- */

static DWORD WINAPI watchdog(void *ud)
{
  LONG last = -1;
  DWORD still = 0;
  (void)ud;
  for (;;) {
    Sleep(2);
    if (!running || halted) {
      last = -1;
      still = 0;
      continue;
    }
    if (ent != last) {
      last = ent;
      still = GetTickCount();
      continue;
    }
    if (GetTickCount() - still < 10) {
      continue;
    }
    SuspendThread(game_thread);
    if (halted || in_veh || in_hook || ent != last) {
      ResumeThread(game_thread);
      last = -1;
      continue;
    }
    /* the timer interrupt */
    {
      int w = -1, i;
      protect_watches(0);
      port_tick_advance(1);
      port_audio_advance_ms(55);
      protect_watches(1);
      for (i = 0; i < nwatch; i++) {
        if (watches[i] >= BDA_TICKS && watches[i] < BDA_TICKS + 4) {
          w = i;
        }
      }
      if (w >= 0 || want_halt) {
        char msg[80], *o;
        if (w >= 0) {
          o = msg + sprintf(msg, "HALT: MEMWRITE hit: bp#%d phys=", w);
          hex(o, watches[w], 5);
        } else {
          strcpy(msg, "HALT: halted");
        }
        want_halt = 0;
        suspended = 1;
        halted = 1;
        out_line(msg);
        while (halted) {                        /* `run` resumes the thread */
          Sleep(1);
        }
      } else {
        ResumeThread(game_thread);
      }
    }
    still = GetTickCount();
  }
}

/* ---- the picture, the sound, the files ------------------------------------------------------------ */

static int write_file(const char *path, const void *data, size_t n)
{
  HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  DWORD w = 0;
  if (f == INVALID_HANDLE_VALUE) {
    return 0;
  }
  WriteFile(f, data, (DWORD)n, &w, NULL);
  CloseHandle(f);
  return w == n;
}

/* VGA memory as DOSBox-X's fbdump writes it: mode 13h chained, each pixel in plane (x & 3) of the
   4-byte group at 16 * (offset / 4); the .meta file names the mode and lists the DAC */
static void fbdump(const char *path, char *reply, size_t rn)
{
  static uint8_t fb[0x100000];
  char meta[256 * 24 + 200], mpath[1100], *o = meta;
  int i, text = port_video_mode() != 0x13;

  memset(fb, 0, sizeof(fb));
  if (!text) {
    for (i = 0; i < 0x10000; i++) {
      fb[16 * (i >> 2) + (i & 3)] = port_mem[0xA0000 + i];
    }
  }
  o += sprintf(o, text ? "mode=10 width=720 height=400 memsize=1048576 lfb=E0000000 draw.address=00000000\n"
                       : "mode=3 width=320 height=400 memsize=1048576 lfb=E0000000 draw.address=00000000\n");
  for (i = 0; i < 256; i++) {
    o += sprintf(o, "pal %d %d %d %d\n", i, port_dac[i][0], port_dac[i][1], port_dac[i][2]);
  }
  write_file(path, fb, sizeof(fb));
  snprintf(mpath, sizeof(mpath), "%s.meta", path);
  write_file(mpath, meta, strlen(meta));
  snprintf(reply, rn, "OK fbdump %s (1048576 bytes)", path);
}

static HANDLE wav_h = INVALID_HANDLE_VALUE;
static uint32_t wav_bytes;

static void wav_header(HANDLE f, uint32_t bytes)
{
  uint8_t h[44];
  DWORD w;
  uint32_t rate = 22050, brate = rate * 4;
  memcpy(h, "RIFF", 4);
  *(uint32_t *)(h + 4) = 36 + bytes;
  memcpy(h + 8, "WAVEfmt ", 8);
  *(uint32_t *)(h + 16) = 16;
  *(uint16_t *)(h + 20) = 1;
  *(uint16_t *)(h + 22) = 2;
  *(uint32_t *)(h + 24) = rate;
  *(uint32_t *)(h + 28) = brate;
  *(uint16_t *)(h + 32) = 4;
  *(uint16_t *)(h + 34) = 16;
  memcpy(h + 36, "data", 4);
  *(uint32_t *)(h + 40) = bytes;
  SetFilePointer(f, 0, NULL, FILE_BEGIN);
  WriteFile(f, h, 44, &w, NULL);
}

static void wav_sink(const int16_t *frames, int n)
{
  DWORD w;
  if (wav_h != INVALID_HANDLE_VALUE) {
    WriteFile(wav_h, frames, (DWORD)n * 4, &w, NULL);
    wav_bytes += (uint32_t)n * 4;
  }
}

static void wav_stop(void)
{
  if (wav_h != INVALID_HANDLE_VALUE) {
    wav_header(wav_h, wav_bytes);
    CloseHandle(wav_h);
    wav_h = INVALID_HANDLE_VALUE;
  }
}

/* ---- the command loop ------------------------------------------------------------------------ */

static void resume(void)
{
  if (!halted) {
    return;
  }
  if (suspended) {
    suspended = 0;
    halted = 0;
    ResumeThread(game_thread);
  } else {
    halted = 0;
    SetEvent(resume_ev);
  }
}

static DWORD WINAPI monitor(void *ud)
{
  char line[1200], reply[1400];
  (void)ud;

  while (fgets(line, sizeof(line), stdin)) {
    char cmd[32] = "", a1[1100] = "", a2[64] = "", a3[1100] = "";
    unsigned v1 = 0, v2 = 0;
    size_t L = strlen(line);
    while (L && (line[L - 1] == '\n' || line[L - 1] == '\r')) {
      line[--L] = 0;
    }
    sscanf(line, "%31s %1099s %63s %1099[^\n]", cmd, a1, a2, a3);
    sscanf(a1, "%x", &v1);
    sscanf(a2, "%x", &v2);
    strcpy(reply, "OK");
    if (strcmp(cmd, "run") == 0) {
      resume();
      continue;
    } else if (strcmp(cmd, "invoke") == 0) {
      /* invoke FN STR N ARG... */
      const char *q = line + 6;
      int k, used, n = 0, str = 0;
      unsigned fn = 0, v;
      if (sscanf(q, "%x %d %d%n", &fn, &str, &n, &used) == 3 && n >= 0 && n <= 16) {
        q += used;
        for (k = 0; k < n && sscanf(q, "%x%n", &v, &used) == 1; k++) {
          inv_args[k] = v;
          q += used;
        }
        inv_fn = fn;
        inv_n = n;
        inv_str = str;
        inv_pending = 1;
      } else {
        strcpy(reply, "ERR invoke");
      }
    } else if (strcmp(cmd, "halt") == 0) {
      want_halt = 1;
      continue;
    } else if (strcmp(cmd, "peek") == 0) {
      unsigned n = 0, i;
      char *o = reply + sprintf(reply, "DATA ");
      sscanf(a2, "%u", &n);
      for (i = 0; i < n && i < 256 && v1 + i < PORT_MEM_SIZE; i++) {
        o = hex(o, port_mem[v1 + i], 2);
      }
    } else if (strcmp(cmd, "pokeb") == 0 || strcmp(cmd, "pokew") == 0 || strcmp(cmd, "poked") == 0) {
      if (v1 + 4 <= PORT_MEM_SIZE) {
        protect_watches(0);
        if (cmd[4] == 'b') {
          port_mem[v1] = (uint8_t)v2;
        } else if (cmd[4] == 'w') {
          MEM16(v1) = (uint16_t)v2;
        } else {
          MEM32(v1) = v2;
        }
        protect_watches(1);
      }
    } else if (strcmp(cmd, "dump") == 0) {
      if (!write_file(a3, port_mem + v1, v2)) {
        snprintf(reply, sizeof(reply), "ERR dump %s", a3);
      } else {
        snprintf(reply, sizeof(reply), "OK dump %s", a3);
      }
    } else if (strcmp(cmd, "bp") == 0) {
      if (nbp < MAX_BP) {
        bps[nbp++] = v1;
      }
    } else if (strcmp(cmd, "bpclear") == 0) {
      nbp = 0;
    } else if (strcmp(cmd, "bpwritel") == 0) {
      if (nwatch < MAX_WATCH && v1 < PORT_MEM_SIZE) {
        protect_watches(0);
        watches[nwatch++] = v1;
        protect_watches(1);
      }
    } else if (strcmp(cmd, "bpwriteclear") == 0) {
      protect_watches(0);
      nwatch = 0;
    } else if (strcmp(cmd, "fbdump") == 0) {
      fbdump(a1, reply, sizeof(reply));
    } else if (strcmp(cmd, "bmp") == 0) {
      port_save_bmp(a1);
    } else if (strcmp(cmd, "mstate") == 0) {
      int x, y, b;
      port_mouse_get(&x, &y, &b);
      snprintf(reply, sizeof(reply), "MSTATE x=%d y=%d btn=%d", x, y, b);
    } else if (strcmp(cmd, "mabs") == 0) {
      sscanf(a1, "%d", &mouse_x);
      sscanf(a2, "%d", &mouse_y);
      port_mouse_set(mouse_x, mouse_y, mouse_btn);
    } else if (strcmp(cmd, "mdown") == 0 || strcmp(cmd, "mup") == 0) {
      int x, y, b;
      mouse_btn = cmd[1] == 'd' ? 1 : 0;
      port_mouse_get(&x, &y, &b);               /* where the pointer is now: the game may have */
      port_mouse_set(x, y, mouse_btn);          /* moved it since `mabs` (function 4) */
    } else if (strcmp(cmd, "wavstart") == 0) {
      wav_stop();
      wav_h = CreateFileA(a1, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
      wav_bytes = 0;
      if (wav_h != INVALID_HANDLE_VALUE) {
        wav_header(wav_h, 0);
      }
    } else if (strcmp(cmd, "wavstop") == 0) {
      wav_stop();
    } else if (strcmp(cmd, "seed") == 0) {
      if (pending_seed) {
        *pending_seed = v1;
      } else {
        strcpy(reply, "ERR no srand8 pending");
      }
    } else if (strcmp(cmd, "iotrace") == 0) {
      iotrace = v1 != 0;
    } else if (strcmp(cmd, "ppt") == 0) {
      sscanf(a1, "%d", &ppt);
      if (ppt < 1) {
        ppt = 1;
      }
    } else if (strcmp(cmd, "where") == 0) {
      char *o = reply + sprintf(reply, "WHERE");
      unsigned i;
      CONTEXT ctx;
      /* where the game thread is now (an address in a routine the hook does not see, such as
         the C library's), then the routines entered last */
      ctx.ContextFlags = CONTEXT_CONTROL;
      if (!halted && SuspendThread(game_thread) != (DWORD)-1) {
        o += sprintf(o, GetThreadContext(game_thread, &ctx) ? " eip=%08X" : " eip=?", (unsigned)ctx.Eip);
        ResumeThread(game_thread);
      }
      for (i = 0; i < 32; i++) {
        o += sprintf(o, " %08X<%08X", (unsigned)recent[(recent_n - 1 - i) & 31],
                     (unsigned)recent_from[(recent_n - 1 - i) & 31]);
      }
    } else if (strcmp(cmd, "cover") == 0) {
      if (!cover_write(a1)) {
        snprintf(reply, sizeof(reply), "ERR cover %s", a1);
      }
    } else if (strcmp(cmd, "ping") == 0) {
      snprintf(reply, sizeof(reply), "PONG %ld", (long)ent);
    } else if (strcmp(cmd, "quit") == 0) {
      wav_stop();
      ExitProcess(0);
    } else {
      snprintf(reply, sizeof(reply), "ERR unknown %s", cmd);
    }
    out_line(reply);
  }
  wav_stop();
  ExitProcess(0);
  return 0;
}

/* the game has ended (exit): the machine goes on as DOS would, its clock running */
static void after_exit(void)
{
  if (!port_harness_on) {
    return;
  }
  /* in_hook keeps the watchdog out: each step counts as progress, and a watchdog tick taken
     while this thread renders the sound of its own tick would render into the same OPL state and
     frame count from two threads (a run-away capture, gigabytes of it) */
  in_hook = 1;
  for (;;) {
    harness_step(0, NULL);
  }
}

void port_harness_init(const char *scenario, const char *outdir)
{
  (void)scenario; (void)outdir;
  port_harness_on = 1;
  InitializeCriticalSection(&out_cs);
  out_h = GetStdHandle(STD_OUTPUT_HANDLE);
  resume_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
  DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &game_thread, 0, FALSE,
                  DUPLICATE_SAME_ACCESS);
  AddVectoredExceptionHandler(1, veh);
  port_audio_set_sink(wav_sink);
  atexit(after_exit);
  CreateThread(NULL, 0, monitor, NULL, 0, NULL);
  CreateThread(NULL, 0, watchdog, NULL, 0, NULL);
  running = 1;
  in_hook = 1;
  mon_halt("START");
  in_hook = 0;
}

void port_harness_finish(const char *status)
{
  (void)status;
  after_exit();
}
