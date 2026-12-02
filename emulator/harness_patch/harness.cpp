/*
 *  RE harness for DOSBox-X — modded build for reverse-engineering.
 *
 *  TCP server on 127.0.0.1:23946 (override: env HARNPORT).
 *  Audio capture: HARNESS_WAV=<path> records from power-on, or use
 *  wavstart <path> / wavstate / wavstop with the CPU halted.
 *  See AGENTS.md for the full command reference.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <windows.h>

#include "SDL.h"

#include "dosbox.h"
#include "logging.h"
#include "mem.h"
#include "paging.h"
#include "cpu.h"
#include "regs.h"
#include "vga.h"
#include "timer.h"
#include "mouse.h"
#include "harness.h"

/* Wave-capture hooks defined in src/hardware/hardware.cpp.  They are safe to
 * call while the harness has the CPU halted; the mixer is not mixing then. */
void CAPTURE_StartWaveTo(const char *path);
void CAPTURE_ArmWaveTo(const char *path);
void CAPTURE_StopWave(void);
bool CAPTURE_IsWaveActive(void);

#if C_HARNESS
#define CRLF "\r\n"

/* ------------------------------------------------------------------ */
/* state                                                               */

static volatile bool g_cpu_active = false;
static volatile bool g_halted = false;
static volatile bool g_halt_printed = false;
static volatile bool g_internal = false;

static SOCKET g_listen = INVALID_SOCKET;
static SOCKET g_client = INVALID_SOCKET;
static HANDLE g_thread = NULL;
static CRITICAL_SECTION g_sendlock;
static CRITICAL_SECTION g_qllock;

struct VWatch {
    uint32_t x, y;      /* pixel coords */
    uint32_t clo, chi;  /* inclusive color range */
    uint32_t mod;       /* page size = width*height (resolved at arm) */
    uint32_t off;       /* y*width+x (resolved at arm) */
    bool     armed;
};
static VWatch g_vwatch[16];
static int    g_nvwatch = 0;

struct MWbp { uint32_t addr; bool armed; bool lin; bool logonly; };
static MWbp g_mwbp[16];
static int  g_nmwb = 0;

struct CBp { uint32_t addr; bool armed; };
static CBp g_cbp[16];
static int  g_ncbp = 0;

static uint32_t g_until = 0; static bool g_until_on = false;
static uint32_t g_steps = 0;

/* INT F8h tracer: records the AX value of every `CD F8` the guest executes, so the
 * original's and the rebuild's sequence of SHADOW service calls can be diffed. */
/* CS-transition log: records every change of code segment together with the
 * linear address of the instruction that caused it. A far call/jmp/ret/iret is
 * the only way CS changes, so the last entry before control is lost names the
 * offending instruction. */
/* Log-only execute breakpoints: record (eip, cs, ss, sp, [ss:sp]) without
 * halting, in a ring, so the tail of a hot call site is available. */
/* The milestone walks name a dozen-plus functions; four sites forced several runs per
   question, and each run is minutes of emulation.  Raised so one walk can cover a whole
   call sequence. */
#define PLOG_MAX 24
/* A phase census needs to see every call, not just the recent ones: the stash record
   budget is ~3.5k allocations, so 512 records wrapped several times. */
#define PLOG_RING 16384
static uint32_t g_plog_addr[PLOG_MAX];
static int      g_nplog = 0;
static uint16_t g_plog[PLOG_RING][13];  /* +[5]=far ret CS, +[6..7]=first two args, +[8]=AX, +[9]=DX, +[10]=BP, +[11]=SI, +[12]=DI */
static int      g_plog_pos = 0, g_plog_n = 0;

static FILE *g_cslog = NULL;
static uint16_t g_cs_prev = 0xFFFF;
static uint32_t g_cs_prev_lin = 0;
static long     g_cslog_n = 0;

static FILE *g_intlog = NULL;
static uint32_t g_intlog_n = 0;

/* Last-N ring of INT F8h / INT 33h calls, always armed, written out by 'intdump'.
 * The tail of a run is therefore available even when call volume is huge. */
#define IRING 64
static uint16_t g_iring[IRING][10];
static int      g_iring_pos = 0;
static int      g_iring_n = 0;
static void iring_push(const uint16_t *r) {
    int i;
    for (i = 0; i < 10; i++) g_iring[g_iring_pos][i] = r[i];
    g_iring_pos = (g_iring_pos + 1) % IRING;
    if (g_iring_n < IRING) g_iring_n++;
}

/* mouse state applied from the emulation thread (socket-thread calls into the
 * mouse driver are not reliably seen by the guest). */
static volatile bool g_mpos_pending = false;
static float g_mnx = 0.0f, g_mny = 0.0f;
static volatile bool g_mbtn_pending = false;
static int g_mbtn = 0;
static volatile uint32_t g_mrelease_at = 0;
static volatile bool g_mabs_pending = false;
static int g_mabsx = 0, g_mabsy = 0;

/* The guest keeps its own absolute cursor (SHADOW.COM integrates the INT 33h
 * motion counters), so the harness mirrors that model to synthesise clicks at
 * arbitrary positions.  1 mickey == 1 game pixel, observed directly. */
static int g_cursor_x = 160, g_cursor_y = 100;

static void cursor_clamp(int *x, int *y) {
    if (*x < 0) *x = 0;
    if (*y < 0) *y = 0;
    if (*x > 319) *x = 319;
    if (*y > 199) *y = 199;
}

static FILE *g_trace = NULL;
static uint32_t g_trace_lo = 0x10000, g_trace_hi = 0xA5000;

static char g_lasthit[1024];

struct QOp { char cmd[256]; };
static QOp  g_queue[32];
static int  g_qn = 0;

/* ------------------------------------------------------------------ */

static void sock_send(const char *fmt, ...) {
    SOCKET s = g_client;
    if (s == INVALID_SOCKET) return;
    char buf[4096];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    buf[n] = 0;
    EnterCriticalSection(&g_sendlock);
    send(s, buf, n, 0);
    LeaveCriticalSection(&g_sendlock);
}

static uint8_t rd_lin8(uint32_t lin) { return mem_readb_inline(lin); }
static uint32_t rd_lin32(uint32_t lin) { return mem_readd_inline(lin); }
static void wr_lin8(uint32_t lin, uint8_t v) {
    g_internal = true; mem_writeb_inline(lin, v); g_internal = false;
}
static void wr_lin32(uint32_t lin, uint32_t v) {
    g_internal = true; mem_writed_inline(lin, v); g_internal = false;
}

static uint32_t fb_width(void)  { return (uint32_t)vga.draw.width; }
static uint32_t fb_height(void) { return (uint32_t)vga.draw.height; }

/* physical write address -> framebuffer offset (vga.mem.linear space) */
static bool addr_to_fb(uint32_t phys, uint64_t *fb_off) {
    if (vga.mem.linear == NULL) return false;
    if (vga.lfb.addr != 0 && phys >= vga.lfb.addr &&
        phys < vga.lfb.addr + vga.mem.memsize) {
        *fb_off = phys - vga.lfb.addr;
        return true;
    }
    if (phys >= 0xA0000 && phys < 0xB0000) {
        *fb_off = (uint64_t)vga.svga.bank_write_full + (phys - 0xA0000);
        return true;
    }
    return false;
}

/* physical of a linear address (paging-aware) */
static uint32_t lin2phys(uint32_t lin) {
    return (uint32_t)PAGING_GetPhysicalAddress(lin);
}

/* ------------------------------------------------------------------ */
/* watch checking (hot path). Never suppresses the write; raises halt  */

static void harness_hit(const char *what) {
    _snprintf(g_lasthit, sizeof(g_lasthit) - 1, "%s", what);
    g_lasthit[sizeof(g_lasthit) - 1] = 0;
    g_halt_printed = false;
    g_halted = true;
}

/* seedpoke: the next guest write to LIN is replaced by VAL (one shot), so a
 * value computed from wall-clock state (the srand seed) can be pinned. */
static uint32_t g_sp_addr = 0, g_sp_val = 0;
static volatile bool g_sp_armed = false, g_sp_pending = false;

bool harness_mem_write_check(const PhysPt linAddr, const uint32_t val, const Bitu len) {
    if (g_internal) return false;
    if (!g_cpu_active) return false;
    if (g_sp_armed && (uint32_t)linAddr == g_sp_addr) {
        g_sp_armed = false;
        g_sp_pending = true;      /* overwrite after this instruction retires */
    }

    uint32_t phys = lin2phys((uint32_t)linAddr);
    /* the physical page the TLB will really write (catches stale-TLB aliases) */
    { HostPt t = get_tlb_write(linAddr); if (t && t != (HostPt)0) { uint32_t hp = (uint32_t)((t + linAddr) - MemBase); if (hp < (64u<<20)) phys = hp; } }
    uint32_t eip = (uint32_t)SegPhys(cs) + reg_eip;

    for (int i = 0; i < g_nmwb; i++) {
        if (!g_mwbp[i].armed) continue;
        uint32_t base = g_mwbp[i].lin ? (uint32_t)linAddr : phys;
        if (g_mwbp[i].addr >= base && g_mwbp[i].addr < base + (uint32_t)len) {
            char tmp[160];
            _snprintf(tmp, sizeof(tmp) - 1,
                      "MEMWRITE hit: bp#%d phys=%08X val=%08X len=%u eip=%08X",
                      i, phys, val, (unsigned)len, eip);
            if (g_mwbp[i].logonly) {
                /* log and keep running: one line per write, with the caller's
                 * return address from [esp] for context.
                 *
                 * `eip` above is the combined physical address (SegPhys(cs)+reg_eip),
                 * which does not invert back to the linker's segment numbering.  The
                 * separate cs and eip fields let a log-only sweep name the writing
                 * function directly, without the ~5 s cost of a halting watchpoint. */
                uint32_t ret = mem_readd(SegPhys(ss) + (reg_esp & cpu.stack.mask));
                LOG_MSG("BPLOG %s cs=%04X ip=%04X ret=%08X", tmp,
                        (unsigned)SegValue(cs), (unsigned)reg_eip, ret);
                continue;
            }
            harness_hit(tmp);
            return false;
        }
    }

    if (g_nvwatch == 0) return false;
    uint64_t fb;
    if (!addr_to_fb(phys, &fb)) return false;
    for (int i = 0; i < g_nvwatch; i++) {
        VWatch &w = g_vwatch[i];
        if (!w.armed) continue;
        for (Bitu b = 0; b < len; b++) {
            uint64_t off = fb + b;
            uint8_t  pv  = (uint8_t)(val >> (8 * b));
            if ((uint32_t)(off % w.mod) == w.off && pv >= w.clo && pv <= w.chi) {
                char tmp[224];
                _snprintf(tmp, sizeof(tmp) - 1,
                    "VWATCH hit: w#%d fb_off=%llu pix=(%u,%u) pagepix=(%u,%u) color=%u eip=%08X",
                    i, (unsigned long long)off, w.x, w.y,
                    (unsigned)((uint32_t)(off % w.mod) % fb_width()),
                    (unsigned)((uint32_t)(off % w.mod) / fb_width()),
                    pv, eip);
                harness_hit(tmp);
                return false;
            }
        }
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* reports                                                             */

static void dump_regs(void) {
    sock_send("EAX=%08X EBX=%08X ECX=%08X EDX=%08X\r\n"
              "ESI=%08X EDI=%08X EBP=%08X ESP=%08X\r\n"
              "EIP=%08X CS=%04X(csbase=%08X) DS=%04X SS=%04X ES=%04X FS=%04X GS=%04X\r\n"
              "EFLAGS=%08X\r\n",
              reg_eax, reg_ebx, reg_ecx, reg_edx,
              reg_esi, reg_edi, reg_ebp, reg_esp,
              reg_eip, SegValue(cs), (uint32_t)SegPhys(cs),
              SegValue(ds), SegValue(ss), SegValue(es), SegValue(fs), SegValue(gs), reg_flags);
}

static void dump_backtrace(void) {
    uint32_t base = (uint32_t)SegPhys(ss);
    uint32_t sp = (uint32_t)reg_esp;
    sock_send("BACKTRACE (stack scan, code range %08X-%08X):\r\n",
              g_trace_lo, g_trace_hi);
    int found = 0;
    for (uint32_t i = 0; i < 8192 && found < 40; i++) {
        uint32_t a = base + sp + i * 4;
        if (a > 0xFFFFFFF0u) break;
        uint32_t v = rd_lin32(a);
        if (v >= g_trace_lo && v < g_trace_hi) {
            sock_send("  [esp+%04X] %08X\r\n", i * 4, v);
            found++;
        }
    }
    if (!found) sock_send("  (no code pointers found)\r\n");
}

/* ------------------------------------------------------------------ */
/* framebuffer dumps                                                   */

static void write_bmp_text(const char *path);
static void write_bmp(const char *path) {
    uint32_t w = fb_width(), h = fb_height();
    if (w == 0 || h == 0 || vga.mem.linear == NULL) {
        sock_send("ERR fb not ready (w=%u h=%u)\r\n", w, h);
        return;
    }
    if (vga.mode == M_TEXT) { write_bmp_text(path); return; }
    uint32_t start = (uint32_t)vga.draw.address;
    uint32_t pitch = (uint32_t)vga.draw.line_length;
    if (pitch < w) pitch = w;
    if (start + pitch * (h - 1) + w > vga.mem.memsize) start = 0;
    FILE *f = fopen(path, "wb");
    if (!f) { sock_send("ERR cannot open %s\r\n", path); return; }
    uint32_t rowbytes = (w + 3) & ~3u;
    uint32_t datasz = rowbytes * h;
    uint32_t off = 14 + 40 + 256 * 4;
    uint32_t filesz = off + datasz;
    uint8_t hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    memcpy(hdr + 2, &filesz, 4); memcpy(hdr + 10, &off, 4);
    uint32_t h40 = 40; memcpy(hdr + 14, &h40, 4);
    memcpy(hdr + 18, &w, 4);
    int32_t hh = (int32_t)h; memcpy(hdr + 22, &hh, 4);
    uint16_t planes = 1; memcpy(hdr + 26, &planes, 2);
    uint16_t bpp = 8; memcpy(hdr + 28, &bpp, 2);
    memcpy(hdr + 34, &datasz, 4);
    fwrite(hdr, 1, 54, f);
    int dacbits = vga.dac.bits;
    for (int i = 0; i < 256; i++) {
        uint32_t r = vga.dac.rgb[i].red, g = vga.dac.rgb[i].green, b = vga.dac.rgb[i].blue;
        if (dacbits == 6) { r <<= 2; g <<= 2; b <<= 2; }
        uint8_t q[4] = { (uint8_t)b, (uint8_t)g, (uint8_t)r, 0 };
        fwrite(q, 1, 4, f);
    }
    for (uint32_t y = h; y-- > 0; ) {
        fwrite(vga.mem.linear + start + y * pitch, 1, w, f);
        for (uint32_t p = w; p < rowbytes; p++) fputc(0, f);
    }
    fclose(f);
    sock_send("OK bmp %s (%ux%u start=%08X)\r\n", path, w, h, start);
}

static void write_fbdump(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) { sock_send("ERR cannot open %s\r\n", path); return; }
    fwrite(vga.mem.linear, 1, vga.mem.memsize, f);
    fclose(f);
    char mp[512];
    _snprintf(mp, sizeof(mp) - 1, "%s.meta", path);
    FILE *m = fopen(mp, "w");
    if (m) {
        fprintf(m, "mode=%d width=%u height=%u memsize=%u lfb=%08X draw.address=%08X\n",
                (int)vga.mode, fb_width(), fb_height(), vga.mem.memsize,
                vga.lfb.addr, (uint32_t)vga.draw.address);
        for (int i = 0; i < 256; i++)
            fprintf(m, "pal %d %d %d %d\n", i, vga.dac.rgb[i].red,
                    vga.dac.rgb[i].green, vga.dac.rgb[i].blue);
        fclose(m);
    }
    sock_send("OK fbdump %s (%u bytes)\r\n", path, vga.mem.memsize);
}

/* text-mode screenshot: render text cells with the VGA BIOS font */
static void write_bmp_text(const char *path) {
    uint32_t cols = fb_width() / 9;
    uint32_t rows = fb_height() / 16;
    if (cols == 0 || rows == 0 || vga.mem.linear == NULL) {
        sock_send("ERR text mode bad dims\r\n");
        return;
    }
    uint32_t W = cols * 9, H = rows * 16;
    FILE *f = fopen(path, "wb");
    if (!f) { sock_send("ERR open\r\n"); return; }
    uint32_t rowbytes = (W + 3) & ~3u;
    uint32_t datasz = rowbytes * H;
    uint32_t off = 14 + 40 + 256 * 4;
    uint32_t filesz = off + datasz;
    uint8_t hdr[54] = {0};
    hdr[0]='B'; hdr[1]='M';
    memcpy(hdr+2, &filesz, 4); memcpy(hdr+10, &off, 4);
    uint32_t h40 = 40; memcpy(hdr+14, &h40, 4);
    memcpy(hdr+18, &W, 4);
    int32_t hh = (int32_t)H; memcpy(hdr+22, &hh, 4);
    uint16_t planes = 1; memcpy(hdr+26, &planes, 2);
    uint16_t bpp = 8; memcpy(hdr+28, &bpp, 2);
    memcpy(hdr+34, &datasz, 4);
    fwrite(hdr, 1, 54, f);
    int dacbits = vga.dac.bits;
    for (int i = 0; i < 256; i++) {
        uint32_t r = vga.dac.rgb[i].red, g = vga.dac.rgb[i].green, b = vga.dac.rgb[i].blue;
        if (dacbits == 6) { r <<= 2; g <<= 2; b <<= 2; }
        uint8_t q[4] = { (uint8_t)b, (uint8_t)g, (uint8_t)r, 0 };
        fwrite(q, 1, 4, f);
    }
    uint8_t *img = (uint8_t *)calloc(rowbytes * H, 1);
    for (uint32_t r0 = 0; r0 < rows; r0++) {
        for (uint32_t c0 = 0; c0 < cols; c0++) {
            uint32_t idx = (r0 * cols + c0) * 2;
            if (idx + 1 >= vga.mem.memsize) continue;
            uint8_t ch = vga.mem.linear[idx];
            uint8_t attr = vga.mem.linear[idx + 1];
            uint8_t fg = attr & 0x0F;
            uint8_t bg = (attr >> 4) & 0x07;
            for (uint32_t y = 0; y < 16; y++) {
                uint8_t bits = 0;
                if (ch >= 0xC0 && ch <= 0xDF) {
                    uint32_t fo = 0xFFA6Eu + (ch - 0xC0) * 8 + (y >> 1);
                    bits = rd_lin8(fo);
                } else {
                    uint32_t fo = 0xC1E5Eu + ch * 16 + y;
                    bits = rd_lin8(fo);
                }
                uint8_t *dst = img + (H - 1 - (r0 * 16 + y)) * rowbytes + c0 * 9;
                for (uint32_t x = 0; x < 8; x++)
                    dst[x] = (bits & (0x80 >> x)) ? fg : bg;
                dst[8] = bg;
            }
        }
    }
    for (uint32_t y = 0; y < H; y++) fwrite(img + y * rowbytes, 1, rowbytes, f);
    fclose(f);
    free(img);
    sock_send("OK textbmp %s (%ux%u)\r\n", path, W, H);
}

/* ------------------------------------------------------------------ */
/* synthetic input                                                     */

static void push_key(const char *name, bool down) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    SDL_Scancode sc = SDL_SCANCODE_UNKNOWN;
    if      (!strcmp(name, "left"))    sc = SDL_SCANCODE_LEFT;
    else if (!strcmp(name, "right"))   sc = SDL_SCANCODE_RIGHT;
    else if (!strcmp(name, "up"))      sc = SDL_SCANCODE_UP;
    else if (!strcmp(name, "down"))    sc = SDL_SCANCODE_DOWN;
    else if (!strcmp(name, "return"))  sc = SDL_SCANCODE_RETURN;
    else if (!strcmp(name, "enter"))   sc = SDL_SCANCODE_RETURN;
    else if (!strcmp(name, "escape"))  sc = SDL_SCANCODE_ESCAPE;
    else if (!strcmp(name, "esc"))     sc = SDL_SCANCODE_ESCAPE;
    else if (!strcmp(name, "space"))   sc = SDL_SCANCODE_SPACE;
    else if (!strcmp(name, "tab"))     sc = SDL_SCANCODE_TAB;
    else if (!strcmp(name, "backspace")) sc = SDL_SCANCODE_BACKSPACE;
    else if (name[0] >= 'a' && name[0] <= 'z' && name[1] == 0)
        sc = (SDL_Scancode)(SDL_SCANCODE_A + (name[0] - 'a'));
    else if (name[0] >= '1' && name[0] <= '9' && name[1] == 0)
        sc = (SDL_Scancode)(SDL_SCANCODE_1 + (name[0] - '1'));
    else if (!strcmp(name, "f1")) sc = SDL_SCANCODE_F1;
    else if (!strcmp(name, "f2")) sc = SDL_SCANCODE_F2;
    else if (!strcmp(name, "f3")) sc = SDL_SCANCODE_F3;
    else if (!strcmp(name, "f4")) sc = SDL_SCANCODE_F4;
    else if (!strcmp(name, "f5")) sc = SDL_SCANCODE_F5;
    else if (!strcmp(name, "f9")) sc = SDL_SCANCODE_F9;
    if (sc == SDL_SCANCODE_UNKNOWN) { sock_send("ERR bad key %s\r\n", name); return; }
    ev.key.keysym.scancode = sc;
    ev.key.keysym.sym = SDL_GetKeyFromScancode(sc);
    ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    ev.key.repeat = 0;
    SDL_PushEvent(&ev);
    sock_send("OK key %s %s\r\n", name, down ? "down" : "up");
}


/* scancode for an ASCII char, with shift flag */
static bool ascii_scancode(unsigned char ch, SDL_Scancode *sc, bool *shift) {
    *shift = false;
    if (ch >= 'a' && ch <= 'z') { *sc = (SDL_Scancode)(SDL_SCANCODE_A + (ch - 'a')); return true; }
    if (ch >= 'A' && ch <= 'Z') { *sc = (SDL_Scancode)(SDL_SCANCODE_A + (ch - 'A')); *shift = true; return true; }
    if (ch >= '1' && ch <= '9') { *sc = (SDL_Scancode)(SDL_SCANCODE_1 + (ch - '1')); return true; }
    if (ch == '0') { *sc = SDL_SCANCODE_0; return true; }
    if (ch == ' ') { *sc = SDL_SCANCODE_SPACE; return true; }
    if (ch == '.') { *sc = SDL_SCANCODE_PERIOD; return true; }
    if (ch == ',') { *sc = SDL_SCANCODE_COMMA; return true; }
    if (ch == '-') { *sc = SDL_SCANCODE_MINUS; return true; }
    if (ch == '=') { *sc = SDL_SCANCODE_EQUALS; return true; }
    if (ch == '/') { *sc = SDL_SCANCODE_SLASH; return true; }
    if (ch == ';') { *sc = SDL_SCANCODE_SEMICOLON; return true; }
    if (ch == 0x5C) { *sc = SDL_SCANCODE_BACKSLASH; return true; }
    if (ch == ':') { *sc = SDL_SCANCODE_SEMICOLON; *shift = true; return true; }
    if (ch == '_') { *sc = SDL_SCANCODE_MINUS; *shift = true; return true; }
    return false;
}

static void type_text(const char *text) {
    SDL_Event ev;
    for (const char *p = text; *p; p++) {
        SDL_Scancode sc;
        bool shift;
        if (!ascii_scancode((unsigned char)*p, &sc, &shift)) continue;
        if (shift) {
            memset(&ev, 0, sizeof(ev));
            ev.type = SDL_KEYDOWN;
            ev.key.keysym.scancode = SDL_SCANCODE_LSHIFT;
            ev.key.keysym.sym = SDLK_LSHIFT;
            ev.key.state = SDL_PRESSED;
            SDL_PushEvent(&ev);
        }
        memset(&ev, 0, sizeof(ev));
        ev.type = SDL_KEYDOWN;
        ev.key.keysym.scancode = sc;
        ev.key.keysym.sym = SDL_GetKeyFromScancode(sc);
        ev.key.state = SDL_PRESSED;
        SDL_PushEvent(&ev);
        Sleep(12);
        memset(&ev, 0, sizeof(ev));
        ev.type = SDL_KEYUP;
        ev.key.keysym.scancode = sc;
        ev.key.keysym.sym = SDL_GetKeyFromScancode(sc);
        ev.key.state = SDL_RELEASED;
        SDL_PushEvent(&ev);
        if (shift) {
            memset(&ev, 0, sizeof(ev));
            ev.type = SDL_KEYUP;
            ev.key.keysym.scancode = SDL_SCANCODE_LSHIFT;
            ev.key.keysym.sym = SDLK_LSHIFT;
            ev.key.state = SDL_RELEASED;
            SDL_PushEvent(&ev);
        }
        Sleep(12);
    }
}

extern void harness_sdl_render_rect(int *ox, int *oy, int *w, int *h);
extern void *harness_sdl_window(void);

static void push_mouse(bool motion, bool down, bool up, int gx, int gy) {
    int ox = 0, oy = 0, rw = 0, rh = 0;
    harness_sdl_render_rect(&ox, &oy, &rw, &rh);
    void *win = harness_sdl_window();
    if (!win || rw <= 0 || rh <= 0) { sock_send("ERR no window yet\r\n"); return; }
    int ww = 0, wh = 0;
    SDL_GetWindowSize((SDL_Window *)win, &ww, &wh);
    uint32_t gw = fb_width(), gh = fb_height();
    if (!gw || !gh) { sock_send("ERR mode unknown\r\n"); return; }
    int wx = ox + gx * rw / (int)gw;
    int wy = oy + gy * rh / (int)gh;
    if (wx < 0) wx = 0; if (wy < 0) wy = 0;
    if (wx >= ww) wx = ww - 1; if (wy >= wh) wy = wh - 1;
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    if (motion) {
        ev.type = SDL_MOUSEMOTION;
        ev.motion.x = wx; ev.motion.y = wy;
        SDL_PushEvent(&ev);
    }
    if (down) {
        memset(&ev, 0, sizeof(ev));
        ev.type = SDL_MOUSEBUTTONDOWN;
        ev.button.button = SDL_BUTTON_LEFT;
        ev.button.state = SDL_PRESSED;
        ev.button.x = wx; ev.button.y = wy;
        SDL_PushEvent(&ev);
    }
    if (up) {
        memset(&ev, 0, sizeof(ev));
        ev.type = SDL_MOUSEBUTTONUP;
        ev.button.button = SDL_BUTTON_LEFT;
        ev.button.state = SDL_RELEASED;
        ev.button.x = wx; ev.button.y = wy;
        SDL_PushEvent(&ev);
    }
    sock_send("OK mouse win=(%d,%d) game=(%d,%d)\r\n", wx, wy, gx, gy);
}

/* ------------------------------------------------------------------ */
/* heavy ops (main emu thread when running; socket thread when halted) */

static void q_push(const char *cmd) {
    EnterCriticalSection(&g_qllock);
    if (g_qn < 32) {
        _snprintf(g_queue[g_qn].cmd, sizeof(g_queue[0].cmd) - 1, "%s", cmd);
        g_qn++;
    }
    LeaveCriticalSection(&g_qllock);
}

static bool q_pop_exec(char *cmd, size_t csz) {
    EnterCriticalSection(&g_qllock);
    if (g_qn == 0) { LeaveCriticalSection(&g_qllock); return false; }
    _snprintf(cmd, csz, "%s", g_queue[0].cmd);
    for (int i = 1; i < g_qn; i++) g_queue[i - 1] = g_queue[i];
    g_qn--;
    LeaveCriticalSection(&g_qllock);
    return true;
}

static void exec_heavy(char *line) {
    if (!strncmp(line, "dump ", 5)) {
        uint32_t lin, len; char path[256];
        if (sscanf(line + 5, "%X %X %255s", &lin, &len, path) == 3) {
            FILE *f = fopen(path, "wb");
            if (!f) { sock_send("ERR open\r\n"); return; }
            for (uint32_t i = 0; i < len; i++) fputc(rd_lin8(lin + i), f);
            fclose(f);
            sock_send("OK dump %s (%u bytes @%08X)\r\n", path, len, lin);
        } else sock_send("ERR usage: dump <lin> <len> <file>\r\n");
    } else if (!strncmp(line, "fbdump ", 7)) {
        write_fbdump(line + 7);
    } else if (!strncmp(line, "shot ", 5) || !strncmp(line, "bmp ", 4)) {
        write_bmp(strchr(line, ' ') + 1);
    } else if (!strncmp(line, "backtrace", 9)) {
        dump_backtrace();
    } else if (!strncmp(line, "regs", 4)) {
        dump_regs();
    } else if (!strncmp(line, "pokeb ", 6)) {
        uint32_t lin; unsigned v;
        if (sscanf(line + 6, "%X %X", &lin, &v) == 2) {
            wr_lin8(lin, (uint8_t)v);
            sock_send("OK pokeb %08X=%02X\r\n", lin, v & 0xFF);
        }
    } else if (!strncmp(line, "poked ", 6)) {
        uint32_t lin; unsigned v;
        if (sscanf(line + 6, "%X %X", &lin, &v) == 2) {
            wr_lin32(lin, v);
            sock_send("OK poked %08X=%08X\r\n", lin, v);
        }
    } else if (!strncmp(line, "peek ", 5)) {
        uint32_t lin; unsigned n = 4;
        sscanf(line + 5, "%X %u", &lin, &n);
        if (n > 64) n = 64;
        sock_send("DATA");
        for (unsigned i = 0; i < n; i++) sock_send(" %02X", rd_lin8(lin + i));
        sock_send("\r\n");
    } else if (!strncmp(line, "savestate ", 10)) {
        unsigned slot;
        if (sscanf(line + 10, "%u", &slot) == 1 &&
            slot < SaveState::SLOT_COUNT * SaveState::MAX_PAGE) {
            extern bool auto_save_state;
            bool prev = auto_save_state;
            auto_save_state = true;
            try {
                SaveState::instance().save(slot);
                sock_send("OK savestate %u\r\n", slot);
            } catch (SaveState::Error &e) {
                sock_send("ERR savestate: %s\r\n", e.c_str());
            }
            auto_save_state = prev;
        } else sock_send("ERR usage: savestate <slot 0-99>\r\n");
    } else if (!strncmp(line, "vwatcharm", 9)) {
        uint32_t w = fb_width(), h = fb_height();
        if (!w || !h) { sock_send("ERR no mode yet\r\n"); return; }
        for (int i = 0; i < g_nvwatch; i++) {
            g_vwatch[i].mod = w * h;
            g_vwatch[i].off = g_vwatch[i].y * w + g_vwatch[i].x;
            g_vwatch[i].armed = true;
        }
        g_cpu_active = true;
        sock_send("OK %d watches armed (page=%ux%u)\r\n", g_nvwatch, w, h);
    } else {
        sock_send("ERR unknown heavy cmd: %s\r\n", line);
    }
}

static bool is_heavy(const char *l) {
    return !strncmp(l, "dump ", 5) || !strncmp(l, "fbdump ", 7) ||
           !strncmp(l, "shot ", 5) || !strncmp(l, "bmp ", 4) ||
           !strncmp(l, "backtrace", 9) || !strncmp(l, "regs", 4) ||
           !strncmp(l, "pokeb ", 6) || !strncmp(l, "poked ", 6) ||
           !strncmp(l, "peek ", 5) || !strncmp(l, "vwatcharm", 9) ||
           !strncmp(l, "savestate ", 10);
}

/* called from timer (main thread, emulation context) */
static void harness_tick(void) {
    if (g_halted) return;
    char cmd[256];
    for (int n = 0; n < 8; n++) {
        if (!q_pop_exec(cmd, sizeof(cmd))) break;
        exec_heavy(cmd);
    }
}

/* ------------------------------------------------------------------ */
/* cpu hook                                                            */

/* ------------------------------------------------------------------ */
/* call tracer: logs entry (regs + stack args + strings) and return    */
/* (eax) for every function in a loaded table.  The table holds        */
/* offsets relative to a module base that is DERIVED at run time by    */
/* matching a byte signature the first time the CPU executes it.       */

static bool     g_ct_on = false, g_ct_based = false;
static uint32_t g_ct_sigoff = 0, g_ct_base = 0, g_ct_lo = 0, g_ct_hi = 0;
static uint8_t  g_ct_sig[64]; static int g_ct_siglen = 0;
static uint8_t *g_ct_bits = NULL;          /* bit per byte offset in [lo,hi) */
static uint16_t *g_ct_ids = NULL;          /* id per offset (only where bit set) */
static uint32_t *g_ct_cnt = NULL;          /* per-id call counts */
static uint32_t g_ct_cap = 400;            /* per-id log cap */
static uint32_t g_ct_nids = 0;
static uint32_t g_ct_offs_tmp[8192]; static uint16_t g_ct_id_tmp[8192]; static int g_ct_n = 0;
static FILE    *g_ct_out = NULL;
static uint64_t g_ct_seq = 0;
static uint32_t g_ct_break_id = 0xFFFF;    /* halt when this id is entered */
static uint32_t g_ct_break_n = 0;          /* ...on its Nth call (1-based) */
struct CtFrame { uint32_t ret, esp; uint16_t id; bool logged; };
struct CtStack { uint16_t ss; int sp; CtFrame f[512]; };
static CtStack g_ct_stk[4]; static int g_ct_nstk = 0;

static bool safe_rd8(uint32_t lin, uint8_t *v) {
    HostPt t = get_tlb_read(lin);
    if (!t) return false;
    *v = host_readb(t + lin);
    return true;
}
static bool safe_rd32(uint32_t lin, uint32_t *v) {
    uint8_t b[4];
    for (int i = 0; i < 4; i++) if (!safe_rd8(lin + i, &b[i])) return false;
    *v = b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24);
    return true;
}
/* emit a printable C string at lin if there is one (>=2 chars) */
static void ct_str(uint32_t lin) {
    if (lin < 0x1000) return;
    char s[48]; int n = 0; uint8_t c;
    for (; n < 40; n++) {
        if (!safe_rd8(lin + n, &c)) return;
        if (c == 0) break;
        if (c < 0x20 || c > 0x7E) return;
        s[n] = (c == ' ') ? '_' : (char)c;
    }
    if (n < 2) return;
    s[n] = 0;
    fprintf(g_ct_out, " \"%s\"", s);
}

static CtStack *ct_stack(void) {
    uint16_t sv = (uint16_t)SegValue(ss);
    for (int i = 0; i < g_ct_nstk; i++) if (g_ct_stk[i].ss == sv) return &g_ct_stk[i];
    if (g_ct_nstk < 4) { g_ct_stk[g_ct_nstk].ss = sv; g_ct_stk[g_ct_nstk].sp = 0; return &g_ct_stk[g_ct_nstk++]; }
    return &g_ct_stk[3];
}

static void ct_hook(uint32_t lin) {
    if (!g_ct_based) {
        for (int i = 0; i < g_ct_siglen; i++) {
            uint8_t b;
            if (!safe_rd8(lin + i, &b) || b != g_ct_sig[i]) return;
        }
        g_ct_based = true;
        g_ct_base = lin - g_ct_sigoff;
        fprintf(g_ct_out, "B %08X\n", g_ct_base);
        LOG_MSG("HARNESS: calltrace base %08X", g_ct_base);
    }
    uint32_t esp = (uint32_t)reg_esp;
    CtStack *st = ct_stack();
    /* return detection */
    while (st->sp > 0) {
        CtFrame &t = st->f[st->sp - 1];
        if (lin == t.ret && esp > t.esp) {
            if (t.logged) fprintf(g_ct_out, "R %u %X\n", t.id, (uint32_t)reg_eax);
            st->sp--;
            continue;   /* nested frames can share a return (tail calls) */
        }
        break;
    }
    uint32_t off = lin - g_ct_base;
    if (off < g_ct_lo || off >= g_ct_hi) return;
    uint32_t k = off - g_ct_lo;
    if (!(g_ct_bits[k >> 3] & (1 << (k & 7)))) return;
    uint16_t id = g_ct_ids[k];
    uint32_t ret = 0;
    safe_rd32(esp, &ret);
    /* frames whose entry esp is at/below ours have returned unseen */
    while (st->sp > 0 && st->f[st->sp - 1].esp <= esp) st->sp--;
    uint32_t n = ++g_ct_cnt[id];
    bool logit = n <= g_ct_cap;
    if (st->sp < 512) {
        CtFrame &f = st->f[st->sp++];
        f.ret = ret; f.esp = esp; f.id = id; f.logged = logit;
    }
    g_ct_seq++;
    if (logit) {
        uint32_t a[4] = {0, 0, 0, 0};
        for (int i = 0; i < 4; i++) safe_rd32(esp + 4 + 4 * i, &a[i]);
        fprintf(g_ct_out, "C %u %u %X %X %X %X | %X %X %X %X",
                id, st->sp, (uint32_t)reg_eax, (uint32_t)reg_edx, (uint32_t)reg_ebx,
                (uint32_t)reg_ecx, a[0], a[1], a[2], a[3]);
        ct_str((uint32_t)reg_eax); ct_str((uint32_t)reg_edx);
        ct_str((uint32_t)reg_ebx); ct_str((uint32_t)reg_ecx);
        ct_str(a[0]); ct_str(a[1]); ct_str(a[2]);
        if (SegValue(es) != SegValue(ds))
            fprintf(g_ct_out, " !ES=%04X", (unsigned)SegValue(es));
        fputc('\n', g_ct_out);
    }
    if (id == g_ct_break_id && n == g_ct_break_n) {
        char tmp[96];
        _snprintf(tmp, sizeof(tmp) - 1, "CTBREAK id %u call %u at %08X", id, n, lin);
        fflush(g_ct_out);
        harness_hit(tmp);
    }
}

/* ctload <file> <outfile>: file = "sig <off> <hex>" then "<off> <id>" lines */
static void ct_load(const char *args) {
    char inp[260], outp[260];
    if (sscanf(args, "%259s %259s", inp, outp) != 2) { sock_send("ERR usage: ctload <table> <out>\r\n"); return; }
    FILE *f = fopen(inp, "r");
    if (!f) { sock_send("ERR open table\r\n"); return; }
    char line[512]; g_ct_n = 0; g_ct_siglen = 0; uint32_t maxid = 0;
    while (fgets(line, sizeof(line), f)) {
        if (!strncmp(line, "sig ", 4)) {
            char hex[200];
            if (sscanf(line + 4, "%X %199s", &g_ct_sigoff, hex) == 2) {
                for (int i = 0; hex[2 * i] && hex[2 * i + 1] && i < 64; i++) {
                    unsigned v; sscanf(hex + 2 * i, "%2X", &v); g_ct_sig[g_ct_siglen++] = (uint8_t)v;
                }
            }
        } else if (!strncmp(line, "cap ", 4)) {
            sscanf(line + 4, "%u", &g_ct_cap);
        } else {
            unsigned o, id;
            if (sscanf(line, "%X %u", &o, &id) == 2 && g_ct_n < 8192) {
                g_ct_offs_tmp[g_ct_n] = o; g_ct_id_tmp[g_ct_n] = (uint16_t)id; g_ct_n++;
                if (id > maxid) maxid = id;
            }
        }
    }
    fclose(f);
    if (!g_ct_siglen || !g_ct_n) { sock_send("ERR table empty\r\n"); return; }
    g_ct_lo = 0xFFFFFFFF; g_ct_hi = 0;
    for (int i = 0; i < g_ct_n; i++) {
        if (g_ct_offs_tmp[i] < g_ct_lo) g_ct_lo = g_ct_offs_tmp[i];
        if (g_ct_offs_tmp[i] + 1 > g_ct_hi) g_ct_hi = g_ct_offs_tmp[i] + 1;
    }
    uint32_t span = g_ct_hi - g_ct_lo;
    free(g_ct_bits); free(g_ct_ids); free(g_ct_cnt);
    g_ct_bits = (uint8_t *)calloc(span / 8 + 1, 1);
    g_ct_ids = (uint16_t *)calloc(span, 2);
    g_ct_nids = maxid + 1;
    g_ct_cnt = (uint32_t *)calloc(g_ct_nids, 4);
    for (int i = 0; i < g_ct_n; i++) {
        uint32_t k = g_ct_offs_tmp[i] - g_ct_lo;
        g_ct_bits[k >> 3] |= (uint8_t)(1 << (k & 7));
        g_ct_ids[k] = g_ct_id_tmp[i];
    }
    if (g_ct_out) fclose(g_ct_out);
    g_ct_out = fopen(outp, "w");
    if (!g_ct_out) { sock_send("ERR open out\r\n"); return; }
    setvbuf(g_ct_out, NULL, _IOFBF, 1 << 20);
    g_ct_based = false; g_ct_nstk = 0; g_ct_seq = 0;
    g_ct_on = true; g_cpu_active = true;
    sock_send("OK calltrace %d funcs span %X sig@%X len %d cap %u\r\n",
              g_ct_n, span, g_ct_sigoff, g_ct_siglen, g_ct_cap);
}

bool harness_cpu_hook(void) {
    if (!g_cpu_active) return false;

    if (g_mpos_pending) {
        g_mpos_pending = false;
        Mouse_CursorMoved(0.0f, 0.0f, g_mnx, g_mny, false);
    }
    if (g_mabs_pending) {
        g_mabs_pending = false;
        Mouse_SetPositionAbs(g_mabsx, g_mabsy);
    }
    if (g_mbtn_pending) {
        g_mbtn_pending = false;
        if (g_mbtn) Mouse_ButtonPressed(0);
        else Mouse_ButtonReleased(0);
    }
    if (g_mrelease_at != 0 && SDL_GetTicks() >= g_mrelease_at) {
        g_mrelease_at = 0;
        Mouse_ButtonReleased(0);
    }

    uint32_t lin = (uint32_t)SegPhys(cs) + reg_eip;

    for (int i = 0; i < g_nplog; i++) {
        if (g_plog_addr[i] == lin) {
            uint16_t *r = g_plog[g_plog_pos];
            r[0] = (uint16_t)(reg_eip & 0xFFFF);
            r[1] = (uint16_t)SegValue(cs);
            r[2] = (uint16_t)SegValue(ss);
            r[3] = (uint16_t)(reg_esp & 0xFFFF);
            r[4] = (uint16_t)rd_lin8((uint32_t)SegPhys(ss) + (reg_esp & 0xFFFF)) |
                   ((uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 1) & 0xFFFF)) << 8);
            /* the word just above [sp]: for a far-called entry this is the caller's CS, which
               names the segment that performed the lcall without needing a halting breakpoint. */
            r[5] = (uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 2) & 0xFFFF)) |
                   ((uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 3) & 0xFFFF)) << 8);
            r[6] = (uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 4) & 0xFFFF)) |
                   ((uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 5) & 0xFFFF)) << 8);
            r[7] = (uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 6) & 0xFFFF)) |
                   ((uint16_t)rd_lin8((uint32_t)SegPhys(ss) + ((reg_esp + 7) & 0xFFFF)) << 8);
            r[8] = (uint16_t)reg_ax;
            r[9] = (uint16_t)reg_dx;
            r[10] = (uint16_t)reg_ebp;
            r[11] = (uint16_t)reg_esi;
            r[12] = (uint16_t)reg_edi;
            g_plog_pos = (g_plog_pos + 1) % PLOG_RING;
            if (g_plog_n < PLOG_RING) g_plog_n++;
        }
    }

    {
        uint16_t cs_now = (uint16_t)SegValue(cs);
        if (cs_now != g_cs_prev) {
            if (g_cslog != NULL) {
                fprintf(g_cslog, "%ld  CS %04X -> %04X  caused by lin %05X CS:%04X EIP:%04X  bytes %02X %02X %02X %02X\n",
                        g_cslog_n++, g_cs_prev, cs_now,
                        g_cs_prev_lin, (unsigned)g_cs_prev, (unsigned)(g_cs_prev_lin - (g_cs_prev * 16)),
                        rd_lin8(g_cs_prev_lin), rd_lin8(g_cs_prev_lin + 1),
                        rd_lin8(g_cs_prev_lin + 2), rd_lin8(g_cs_prev_lin + 3));
            }
            g_cs_prev = cs_now;
        }
        g_cs_prev_lin = lin;
    }

    if (rd_lin8(lin) == 0xCD &&
        (rd_lin8(lin + 1) == 0xF8 || rd_lin8(lin + 1) == 0x33 ||
         rd_lin8(lin + 1) == 0x16 || rd_lin8(lin + 1) == 0x21 ||
         rd_lin8(lin + 1) == 0x3F)) {
        uint16_t rec[10];
        rec[0] = rd_lin8(lin + 1);            /* which vector */
        rec[1] = reg_ax; rec[2] = reg_bx; rec[3] = reg_cx; rec[4] = reg_dx;
        rec[5] = reg_si; rec[6] = reg_di;
        rec[7] = (uint16_t)SegValue(ds); rec[8] = (uint16_t)SegValue(cs);
        rec[9] = (uint16_t)(reg_eip & 0xFFFF);
        iring_push(rec);
        if (g_intlog != NULL) {
            fwrite(rec, 2, 10, g_intlog);
            if (++g_intlog_n >= 400000) { fclose(g_intlog); g_intlog = NULL; }
        }
    }

    if (g_ct_on) ct_hook(lin);
    if (g_sp_pending) {
        g_sp_pending = false;
        wr_lin32(g_sp_addr, g_sp_val);
        LOG_MSG("HARNESS: seedpoke %08X <- %08X", g_sp_addr, g_sp_val);
    }

    if (g_trace && lin >= g_trace_lo && lin < g_trace_hi)
        fwrite(&lin, 1, 4, g_trace);

    for (int i = 0; i < g_ncbp; i++) {
        if (g_cbp[i].armed && g_cbp[i].addr == lin) {
            char tmp[128];
            _snprintf(tmp, sizeof(tmp) - 1, "BP hit: #%d at %08X", i, lin);
            harness_hit(tmp);
        }
    }
    if (g_until_on && lin == g_until) {
        char tmp[96];
        _snprintf(tmp, sizeof(tmp) - 1, "UNTIL reached: %08X", lin);
        harness_hit(tmp);
        g_until_on = false;
    }
    if (g_steps > 0 && !g_halted) {
        if (--g_steps == 0) harness_hit("STEPS done");
    }

    if (g_halted) {
        if (!g_halt_printed) {
            g_halt_printed = true;
            sock_send("HALT: %s\r\n", g_lasthit);
            dump_regs();
            sock_send("(send 'run' to continue; heavy commands execute now)\r\n");
        }
        while (g_halted) Sleep(5);
        sock_send("RESUMED\r\n");
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* command dispatch (socket thread)                                    */

static void exec_light(char *line) {
    if (!strncmp(line, "ping", 4)) {
        sock_send("PONG halted=%d mode=%ux%u\r\n", (int)g_halted, fb_width(), fb_height());
    } else if (!strncmp(line, "run", 3)) {
        g_halted = false;
    } else if (!strncmp(line, "wavstart ", 9)) {
        /* Record the mixer to a known WAV.  Halt first: the mixer runs on the
         * emulation thread, and starting the writer while it is mixing would
         * race on capture.wave.writer. */
        if (!g_halted) {
            sock_send("ERR wavstart needs 'halt' first\r\n");
        } else {
            CAPTURE_StartWaveTo(line + 9);
            sock_send("OK wavstart %s\r\n", line + 9);
        }
    } else if (!strncmp(line, "wavstop", 7)) {
        if (!g_halted) {
            sock_send("ERR wavstop needs 'halt' first\r\n");
        } else {
            CAPTURE_StopWave();
            sock_send("OK wavstop\r\n");
        }
    } else if (!strncmp(line, "wavstate", 8)) {
        sock_send("OK wavstate active=%d\r\n", (int)CAPTURE_IsWaveActive());
    } else if (!strncmp(line, "loadstate ", 10)) {
        /* Restoring a full machine snapshot cannot be done safely from this
         * thread (the restore calls back into emulator services that must own
         * the emulation thread), so it is not supported here.  The .sav files
         * written by 'savestate' are ordinary DOSBox-X save slots and can be
         * loaded with the normal save-slot hotkeys. */
        sock_send("ERR loadstate unsupported - use the DOSBox-X slot hotkeys\r\n");
    } else if (!strncmp(line, "cslog ", 6)) {
        if (!strncmp(line + 6, "off", 3)) {
            if (g_cslog) { fclose(g_cslog); g_cslog = NULL; }
            sock_send("OK cslog stopped, %ld transitions\r\n", g_cslog_n);
        } else {
            if (g_cslog) { fclose(g_cslog); g_cslog = NULL; }
            g_cslog = fopen(line + 6, "w");
            g_cs_prev = 0xFFFF; g_cslog_n = 0;
            if (!g_cslog) sock_send("ERR cannot open\r\n");
            else { g_cpu_active = true; sock_send("OK cslog -> %s\r\n", line + 6); }
        }
    } else if (!strncmp(line, "bplog ", 6)) {
        unsigned a;
        if (g_nplog < PLOG_MAX && sscanf(line + 6, "%X", &a) == 1) {
            g_plog_addr[g_nplog++] = a;
            g_cpu_active = true;
            sock_send("OK bplog %08X (log-only, no halt)\r\n", a);
        } else sock_send("ERR usage: bplog <linear>\r\n");
    } else if (!strncmp(line, "bplogclear", 10)) {
        g_nplog = 0; g_plog_n = 0; g_plog_pos = 0;
        sock_send("OK bplog cleared\r\n");
    } else if (!strncmp(line, "bpldump ", 8)) {
        FILE *f = fopen(line + 8, "wb");
        if (!f) {
            sock_send("ERR cannot open\r\n");
        } else {
            int i, start = (g_plog_pos - g_plog_n + PLOG_RING) % PLOG_RING;
            for (i = 0; i < g_plog_n; i++)
                fwrite(g_plog[(start + i) % PLOG_RING], 2, 13, f);
            fclose(f);
            sock_send("OK bpldump %d records\r\n", g_plog_n);
        }
    } else if (!strncmp(line, "intdump ", 8)) {
        FILE *f = fopen(line + 8, "wb");
        if (!f) {
            sock_send("ERR cannot open\r\n");
        } else {
            int i, start = (g_iring_pos - g_iring_n + IRING) % IRING;
            for (i = 0; i < g_iring_n; i++)
                fwrite(g_iring[(start + i) % IRING], 2, 10, f);
            fclose(f);
            sock_send("OK intdump %d records\r\n", g_iring_n);
        }
    } else if (!strncmp(line, "intlog ", 7)) {
        /* intlog <file>  - start recording INT F8h AX/BX pairs to <file>
         * intlog off     - stop (closes the file) */
        if (!strncmp(line + 7, "off", 3)) {
            if (g_intlog) { fclose(g_intlog); g_intlog = NULL; }
            sock_send("OK intlog stopped, %u records\r\n", (unsigned)g_intlog_n);
        } else {
            if (g_intlog) { fclose(g_intlog); g_intlog = NULL; }
            g_intlog = fopen(line + 7, "wb");
            g_intlog_n = 0;
            if (!g_intlog) sock_send("ERR cannot open %s\r\n", line + 7);
            else { g_cpu_active = true; sock_send("OK intlog -> %s\r\n", line + 7); }
        }
    } else if (!strncmp(line, "vwatch ", 7)) {
        unsigned x, y, lo, hi;
        if (g_nvwatch < 16 && sscanf(line + 7, "%u %u %u %u", &x, &y, &lo, &hi) == 4) {
            VWatch &w = g_vwatch[g_nvwatch++];
            w.x = x; w.y = y; w.clo = lo; w.chi = hi;
            w.mod = 0; w.off = 0; w.armed = false;
            sock_send("OK vwatch queued (%u,%u) color %u-%u (now 'vwatcharm')\r\n",
                      x, y, lo, hi);
        } else sock_send("ERR usage: vwatch <x> <y> <colorlo> <colorhi>\r\n");
    } else if (!strncmp(line, "vwatchclear", 11)) {
        g_nvwatch = 0;
        sock_send("OK watches cleared\r\n");
    } else if (!strncmp(line, "l2p ", 4)) {
        unsigned a;
        if (sscanf(line + 4, "%X", &a) == 1)
            sock_send("OK l2p %08X -> %08X\r\n", a, lin2phys(a));
        else sock_send("ERR usage: l2p LIN\r\n");
    } else if (!strncmp(line, "bplogl ", 7)) {
        /* like bpwritel, but logs each write to the emulator log instead of halting */
        unsigned a;
        if (g_nmwb < 16 && sscanf(line + 7, "%X", &a) == 1) {
            g_mwbp[g_nmwb].addr = a; g_mwbp[g_nmwb].armed = true;
            g_mwbp[g_nmwb].lin = true; g_mwbp[g_nmwb].logonly = true; g_nmwb++;
            g_cpu_active = true;
            sock_send("OK bplogl %08X" CRLF, a);
        } else sock_send("ERR table full" CRLF);
    } else if (!strncmp(line, "bpwritel ", 9)) {
        /* like bpwrite, but LIN is a linear (paged) address */
        unsigned a;
        if (g_nmwb < 16 && sscanf(line + 9, "%X", &a) == 1) {
            g_mwbp[g_nmwb].addr = a; g_mwbp[g_nmwb].armed = true;
            g_mwbp[g_nmwb].lin = true; g_mwbp[g_nmwb].logonly = false; g_nmwb++;
            g_cpu_active = true;
            sock_send("OK bpwritel %08X\r\n", a);
        } else sock_send("ERR table full\r\n");
    } else if (!strncmp(line, "bpwrite ", 8)) {
        unsigned a;
        if (g_nmwb < 16 && sscanf(line + 8, "%X", &a) == 1) {
            g_mwbp[g_nmwb].addr = a; g_mwbp[g_nmwb].armed = true;
            g_mwbp[g_nmwb].lin = false; g_mwbp[g_nmwb].logonly = false; g_nmwb++;
            g_cpu_active = true;
            sock_send("OK bpwrite %08X\r\n", a);
        } else sock_send("ERR table full\r\n");
    } else if (!strncmp(line, "bpwriteclear", 12)) {
        g_nmwb = 0; sock_send("OK mwbp cleared\r\n");
    } else if (!strncmp(line, "bp ", 3)) {
        unsigned a;
        if (g_ncbp < 16 && sscanf(line + 3, "%X", &a) == 1) {
            g_cbp[g_ncbp].addr = a; g_cbp[g_ncbp].armed = true; g_ncbp++;
            g_cpu_active = true;
            sock_send("OK bp %08X\r\n", a);
        }
    } else if (!strncmp(line, "bpclear", 7)) {
        g_ncbp = 0; sock_send("OK bps cleared\r\n");
    } else if (!strncmp(line, "until ", 6)) {
        unsigned a;
        if (sscanf(line + 6, "%X", &a) == 1) {
            g_until = a; g_until_on = true; g_cpu_active = true;
            sock_send("OK until %08X\r\n", a);
        }
    } else if (!strncmp(line, "step ", 5)) {
        unsigned n;
        if (sscanf(line + 5, "%u", &n) == 1 && n) {
            g_steps = n; g_cpu_active = true;
            sock_send("OK stepping %u\r\n", n);
        }
    } else if (!strncmp(line, "seedpoke ", 9)) {
        unsigned a, v;
        if (sscanf(line + 9, "%X %X", &a, &v) == 2) {
            g_sp_addr = a; g_sp_val = v; g_sp_armed = true; g_sp_pending = false;
            g_cpu_active = true;
            sock_send("OK seedpoke %08X=%08X" CRLF, a, v);
        }
    } else if (!strncmp(line, "ctload ", 7)) {
        ct_load(line + 7);
    } else if (!strncmp(line, "ctflush", 7)) {
        if (g_ct_out) fflush(g_ct_out);
        sock_send("OK ctflush based=%d base=%08X seq=%llu\r\n", (int)g_ct_based, g_ct_base,
                  (unsigned long long)g_ct_seq);
    } else if (!strncmp(line, "ctoff", 5)) {
        g_ct_on = false;
        if (g_ct_out) { fclose(g_ct_out); g_ct_out = NULL; }
        sock_send("OK calltrace off\r\n");
    } else if (!strncmp(line, "ctcap ", 6)) {
        sscanf(line + 6, "%u", &g_ct_cap);
        if (g_ct_cnt) memset(g_ct_cnt, 0, g_ct_nids * 4);
        sock_send("OK ctcap %u (counts reset)\r\n", g_ct_cap);
    } else if (!strncmp(line, "ctbreak ", 8)) {
        unsigned id, n = 1;
        sscanf(line + 8, "%u %u", &id, &n);
        g_ct_break_id = id; g_ct_break_n = n;
        sock_send("OK ctbreak id %u call %u\r\n", id, n);
    } else if (!strncmp(line, "ctbase", 6)) {
        sock_send("CTBASE based=%d base=%08X\r\n", (int)g_ct_based, g_ct_base);
    } else if (!strncmp(line, "traceon", 7)) {
        if (!g_trace) g_trace = fopen("trace.bin", "wb");
        if (g_trace) setvbuf(g_trace, NULL, _IOFBF, 1 << 22);
        g_cpu_active = true;
        sock_send("OK tracing to trace.bin (range %X-%X)\r\n", g_trace_lo, g_trace_hi);
    } else if (!strncmp(line, "traceoff", 8)) {
        if (g_trace) {
            const uint32_t end = 0xFFFFFFFEu;
            fwrite(&end, 1, 4, g_trace);
            fclose(g_trace);
            g_trace = NULL;
        }
        sock_send("OK trace closed\r\n");
    } else if (!strncmp(line, "tracerange ", 11)) {
        unsigned lo, hi;
        if (sscanf(line + 11, "%X %X", &lo, &hi) == 2) {
            g_trace_lo = lo; g_trace_hi = hi;
            sock_send("OK tracerange %X-%X\r\n", lo, hi);
        }
    } else if (!strncmp(line, "click ", 6)) {
        unsigned x, y;
        if (sscanf(line + 6, "%u %u", &x, &y) == 2) {
            push_mouse(true, false, false, (int)x, (int)y);
            Sleep(15);
            push_mouse(false, true, false, (int)x, (int)y);
            Sleep(25);
            push_mouse(false, false, true, (int)x, (int)y);
        }
    } else if (!strncmp(line, "holdclick ", 10)) {
        /* the guest polls the mouse at a much lower rate than 15 ms; a
         * short synthetic click can be missed entirely.  Hold the button
         * for a caller-chosen number of milliseconds. */
        unsigned x, y, ms;
        if (sscanf(line + 10, "%u %u %u", &x, &y, &ms) == 3) {
            if (ms < 30) ms = 30;
            push_mouse(true, false, false, (int)x, (int)y);
            Sleep(ms);
            push_mouse(false, true, false, (int)x, (int)y);
            Sleep(30);
            push_mouse(false, false, true, (int)x, (int)y);
            sock_send("OK holdclick (%u,%u) %ums\r\n", x, y, ms);
        } else sock_send("ERR usage: holdclick <x> <y> <ms>\r\n");
    } else if (!strncmp(line, "mclick ", 7)) {
        /* Drive the emulated DOS mouse directly.  Synthetic SDL events are
         * unreliable when the host window is not focused, and SHADOW.COM
         * reads INT 33 rather than the SDL event stream. */
        unsigned x, y, ms;
        if (sscanf(line + 7, "%u %u %u", &x, &y, &ms) == 3) {
            unsigned gw = fb_width(), gh = fb_height();
            if (!gw || !gh) { sock_send("ERR no mode\r\n"); }
            else {
                if (ms < 30) ms = 30;
                Mouse_CursorMoved(0.0f, 0.0f, (float)x / (float)gw,
                                  (float)y / (float)gh, false);
                Mouse_ButtonPressed(0);
                Sleep(ms);
                Mouse_ButtonReleased(0);
                sock_send("OK mclick (%u,%u) %ums\r\n", x, y, ms);
            }
        } else sock_send("ERR usage: mclick <x> <y> <ms>\r\n");
    } else if (!strncmp(line, "gmove ", 6)) {
        unsigned x, y;
        if (sscanf(line + 6, "%u %u", &x, &y) == 2) {
            int dx = (int)x - g_cursor_x, dy = (int)y - g_cursor_y;
            Mouse_AddMickeys(dx, dy);
            cursor_clamp(&g_cursor_x, &g_cursor_y);
            g_cursor_x = (int)x; g_cursor_y = (int)y;
            cursor_clamp(&g_cursor_x, &g_cursor_y);
            sock_send("OK gmove (%u,%u) d=%d,%d\r\n", x, y, dx, dy);
        } else sock_send("ERR usage: gmove <x> <y>\r\n");
    } else if (!strncmp(line, "gsync ", 6)) {
        unsigned x, y;
        if (sscanf(line + 6, "%u %u", &x, &y) == 2) {
            g_cursor_x = (int)x; g_cursor_y = (int)y;
            sock_send("OK gsync %d,%d\r\n", g_cursor_x, g_cursor_y);
        } else sock_send("ERR usage: gsync <x> <y>\r\n");
    } else if (!strncmp(line, "gclick ", 7)) {
        unsigned x, y, ms;
        if (sscanf(line + 7, "%u %u %u", &x, &y, &ms) == 3) {
            if (ms < 40) ms = 40;
            /* Home first. The guest integrates the deltas we hand it and clamps to
             * 0..319/0..199, so a big negative nudge pins it at (0,0) whatever the
             * model thought; only then is the absolute target exact. Without this the
             * software cursor model drifts and clicks land somewhere else. */
            Mouse_AddMickeys(-1000, -1000);
            g_cursor_x = 0; g_cursor_y = 0;
            Sleep(30);
            Mouse_AddMickeys((int)x, (int)y);
            g_cursor_x = (int)x; g_cursor_y = (int)y;
            Sleep(40);                     /* let the guest consume the move */
            Mouse_ButtonPressed(0);
            Sleep(ms);
            Mouse_ButtonReleased(0);
            sock_send("OK gclick (%u,%u) %ums\r\n", x, y, ms);
        } else sock_send("ERR usage: gclick <x> <y> <ms>\r\n");
    } else if (!strncmp(line, "gclick2 ", 8)) {
        unsigned x, y, ms;
        if (sscanf(line + 8, "%u %u %u", &x, &y, &ms) == 3) {
            if (ms < 40) ms = 40;
            Mouse_AddMickeys(-1000, -1000);
            g_cursor_x = 0; g_cursor_y = 0;
            Sleep(30);
            Mouse_AddMickeys((int)x, (int)y);
            g_cursor_x = (int)x; g_cursor_y = (int)y;
            Sleep(40);
            Mouse_ButtonPressed(1);
            Sleep(ms);
            Mouse_ButtonReleased(1);
            sock_send("OK gclick2 (%u,%u) %ums\r\n", x, y, ms);
        } else sock_send("ERR usage: gclick2 <x> <y> <ms>\r\n");
    } else if (!strncmp(line, "gdown", 5)) {
        Mouse_ButtonPressed(0); sock_send("OK gdown\r\n");
    } else if (!strncmp(line, "gup", 3)) {
        Mouse_ButtonReleased(0); sock_send("OK gup\r\n");
    } else if (!strncmp(line, "mick ", 5)) {
        int dx, dy;
        if (sscanf(line + 5, "%d %d", &dx, &dy) == 2) {
            Mouse_AddMickeys(dx, dy);
            sock_send("OK mick %d %d\r\n", dx, dy);
        } else sock_send("ERR usage: mick <dx> <dy>\r\n");
    } else if (!strncmp(line, "mabs ", 5)) {
        unsigned x, y;
        if (sscanf(line + 5, "%u %u", &x, &y) == 2) {
            /* Apply immediately. The deferred path depends on the CPU hook
             * running, and when it is not the position silently never moves. */
            Mouse_SetPositionAbs((int)x, (int)y);
            g_mabsx = (int)x; g_mabsy = (int)y;
            g_cursor_x = (int)x; g_cursor_y = (int)y;
            g_cpu_active = true;
            sock_send("OK mabs (%u,%u)\r\n", x, y);
        } else sock_send("ERR usage: mabs <x> <y>\r\n");
    } else if (!strncmp(line, "mstate", 6)) {
        int px, py, mx, my, btn;
        Mouse_GetStateAbs(&px, &py, &mx, &my, &btn);
        sock_send("MSTATE x=%d y=%d max=%d,%d btn=%d\r\n", px, py, mx, my, btn);
    } else if (!strncmp(line, "mset ", 5)) {
        unsigned x, y;
        if (sscanf(line + 5, "%u %u", &x, &y) == 2) {
            unsigned gw = fb_width(), gh = fb_height();
            if (gw && gh) {
                g_mnx = (float)x / (float)gw;
                g_mny = (float)y / (float)gh;
                g_mpos_pending = true;
                g_cpu_active = true;
                sock_send("OK mset (%u,%u)\r\n", x, y);
            } else sock_send("ERR no mode\r\n");
        } else sock_send("ERR usage: mset <x> <y>\r\n");
    } else if (!strncmp(line, "mclick2 ", 8)) {
        unsigned x, y, ms;
        if (sscanf(line + 8, "%u %u %u", &x, &y, &ms) == 3) {
            unsigned gw = fb_width(), gh = fb_height();
            if (gw && gh) {
                g_mnx = (float)x / (float)gw;
                g_mny = (float)y / (float)gh;
                g_mpos_pending = true;
                g_mbtn = 1; g_mbtn_pending = true;
                g_mrelease_at = SDL_GetTicks() + (ms < 30 ? 30 : ms);
                g_cpu_active = true;
                sock_send("OK mclick2 (%u,%u) %ums\r\n", x, y, ms);
            } else sock_send("ERR no mode\r\n");
        } else sock_send("ERR usage: mclick2 <x> <y> <ms>\r\n");
    } else if (!strncmp(line, "mmove ", 6)) {
        int dx, dy;
        if (sscanf(line + 6, "%d %d", &dx, &dy) == 2) {
            Mouse_CursorMoved((float)dx, (float)dy, 0.0f, 0.0f, true);
            sock_send("OK mmove %d %d\r\n", dx, dy);
        } else sock_send("ERR usage: mmove dx dy\r\n");
    } else if (!strncmp(line, "mdown", 5)) {
        Mouse_ButtonPressed(0); sock_send("OK mdown\r\n");
    } else if (!strncmp(line, "mup", 3)) {
        Mouse_ButtonReleased(0); sock_send("OK mup\r\n");
    } else if (!strncmp(line, "rclick ", 7)) {
        unsigned x, y;
        if (sscanf(line + 7, "%u %u", &x, &y) == 2) {
            push_mouse(true, false, false, (int)x, (int)y);
            Sleep(15);
            SDL_Event ev;
            memset(&ev, 0, sizeof(ev));
            ev.type = SDL_MOUSEBUTTONDOWN;
            ev.button.button = SDL_BUTTON_RIGHT;
            ev.button.state = SDL_PRESSED;
            int ox, oy, rw, rh;
            harness_sdl_render_rect(&ox, &oy, &rw, &rh);
            ev.button.x = ox + (int)x; ev.button.y = oy + (int)y;
            SDL_PushEvent(&ev);
            Sleep(25);
            memset(&ev, 0, sizeof(ev));
            ev.type = SDL_MOUSEBUTTONUP;
            ev.button.button = SDL_BUTTON_RIGHT;
            ev.button.state = SDL_RELEASED;
            ev.button.x = ox + (int)x; ev.button.y = oy + (int)y;
            SDL_PushEvent(&ev);
            sock_send("OK rclick (%u,%u)\r\n", x, y);
        }
    } else if (!strncmp(line, "move ", 5)) {
        unsigned x, y;
        if (sscanf(line + 5, "%u %u", &x, &y) == 2) push_mouse(true, false, false, (int)x, (int)y);
    } else if (!strncmp(line, "key ", 4)) {
        char kn[32]; unsigned delay = 40;
        int n = sscanf(line + 4, "%31s %u", kn, &delay);
        if (n >= 1) {
            push_key(kn, true);
            Sleep(delay ? delay : 40);
            push_key(kn, false);
        }
    } else if (!strncmp(line, "bootgame", 8)) {
        sock_send("OK booting game...\r\n");
        type_text("mount c C:\\USERS\\NANGL\\D\\CODE\\RE\\HOG");
        push_key("return", true); Sleep(15); push_key("return", false);
        Sleep(400);
        type_text("C:");
        push_key("return", true); Sleep(15); push_key("return", false);
        Sleep(400);
        type_text("HAMGAM.EXE Z");
        push_key("return", true); Sleep(15); push_key("return", false);
        sock_send("OK game launch typed\r\n");
    } else if (!strncmp(line, "type ", 5)) {
        type_text(line + 5);
        sock_send("OK typed\r\n");
    } else if (!strncmp(line, "wait ", 5)) {
        unsigned ms;
        if (sscanf(line + 5, "%u", &ms) == 1) { Sleep(ms); sock_send("OK waited %u\r\n", ms); }
    } else if (!strncmp(line, "find ", 5)) {
        /* find <hexbytes> [start] [end] - scan guest physical memory */
        char pattok[160] = {0};
        unsigned int s32 = 0x100000, e32 = 0x2000000;
        int n = sscanf(line + 5, "%159s %x %x", pattok, &s32, &e32);
        unsigned char pat[80];
        int plen = 0;
        const char *q = pattok;
        while (q[0] && q[1] && plen < 80) {
            int hi = -1, lo = -1;
            int v;
            v = q[0]; hi = (v >= '0' && v <= '9') ? v - '0' : ((v | 32) - 'a' + 10);
            v = q[1]; lo = (v >= '0' && v <= '9') ? v - '0' : ((v | 32) - 'a' + 10);
            if (hi < 0 || hi > 15 || lo < 0 || lo > 15) break;
            pat[plen++] = (unsigned char)((hi << 4) | lo);
            q += 2;
        }
        if (plen > 0) {
            Bitu total = MEM_TotalPages() << 12;
            if (e32 > total) e32 = (unsigned int)total;
            if (s32 >= e32) s32 = 0;
            Bitu start = s32, end = e32;
            const HostPt base = MemBase;
            int foundat = -1;
            for (Bitu a = start; a + plen <= end; a++) {
                if (base[a] != pat[0]) continue;
                if (memcmp(base + a, pat, plen) == 0) { foundat = (int)a; break; }
            }
            if (foundat >= 0) sock_send("FOUND %08X" CRLF, foundat);
            else sock_send("NOTFOUND" CRLF);
        } else {
            sock_send("ERR find plen=%d" CRLF, plen);
        }
    } else if (!strncmp(line, "halt", 4)) {
        harness_hit("manual halt");
        g_cpu_active = true;
        sock_send("OK halting at next instruction\r\n");
    } else if (line[0] == 0) {
        /* ignore */
    } else if (is_heavy(line)) {
        if (g_halted) exec_heavy(line);   /* CPU blocked: safe here */
        else { q_push(line); sock_send("OK queued heavy\r\n"); }
    } else {
        sock_send("ERR unknown: %s\r\n", line);
    }
}

/* ------------------------------------------------------------------ */

static DWORD WINAPI socket_thread(LPVOID) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    g_listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int reuse = 1;
    setsockopt(g_listen, SOL_SOCKET, SO_REUSEADDR, (char *)&reuse, sizeof(reuse));
    sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    const char *pe = getenv("HARNPORT");
    u_short port = (u_short)(pe ? atoi(pe) : 23946);
    sa.sin_port = htons(port);
    if (bind(g_listen, (sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        LOG_MSG("HARNESS: bind failed on port %d", (int)port);
        return 0;
    }
    listen(g_listen, 2);
    LOG_MSG("HARNESS: listening on 127.0.0.1:%d", (int)port);

    char buf[8192];
    for (;;) {
        SOCKET c = accept(g_listen, NULL, NULL);
        if (c == INVALID_SOCKET) { Sleep(100); continue; }
        EnterCriticalSection(&g_sendlock);
        if (g_client != INVALID_SOCKET) closesocket(g_client);
        g_client = c;
        LeaveCriticalSection(&g_sendlock);
        sock_send("HARNESS ready halted=%d mode=%ux%u\r\n",
                  (int)g_halted, fb_width(), fb_height());

        int used = 0;
        for (;;) {
            int n = recv(c, buf + used, (int)(sizeof(buf) - 1 - used), 0);
            if (n <= 0) break;
            used += n;
            buf[used] = 0;
            char *p = buf;
            char *nl;
            while ((nl = strchr(p, '\n')) != NULL) {
                *nl = 0;
                size_t L = strlen(p);
                while (L && p[L - 1] == '\r') p[--L] = 0;
                exec_light(p);
                p = nl + 1;
            }
            used = (int)strlen(p);
            memmove(buf, p, used + 1);
        }
        EnterCriticalSection(&g_sendlock);
        closesocket(c);
        if (g_client == c) g_client = INVALID_SOCKET;
        LeaveCriticalSection(&g_sendlock);
    }
}

/* ------------------------------------------------------------------ */

void harness_init(void) {
    InitializeCriticalSection(&g_sendlock);
    InitializeCriticalSection(&g_qllock);
    TIMER_AddTickHandler(harness_tick);
    g_thread = CreateThread(NULL, 0, socket_thread, NULL, 0, NULL);
    LOG_MSG("HARNESS: init");
}

void harness_set_cpu_active(bool a) { g_cpu_active = a; }
bool harness_cpu_active(void) { return g_cpu_active; }

#endif /* C_HARNESS */
