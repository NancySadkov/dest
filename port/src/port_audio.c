/* DIGPAK and MIDPAK for the SDL3 port.

   The original installs DIGPAK (sampled sound) and MIDPAK (XMIDI music through an AIL .ADV
   driver) behind INT 66h and talks to them through the small wrappers in drvasm.asm.  The port
   implements those wrappers: samples are mixed from the game's buffers, and the music is an XMIDI
   sequencer driving a software OPL (Nuked OPL3, in OPL2 mode as the AdLib driver uses it) with
   the instrument definitions of the MIDPAK.AD Global Timbre Library the game loads.

   Time: with a sound device the mixer's sample clock drives both drivers.  Headless (the state
   harness), port_audio_advance_ms drives them from the BIOS clock, so "is it still playing"
   answers follow the game's own time and every run gives the same answers. */
#include <string.h>
#include <SDL3/SDL.h>
#include "nukedopl.h"
#include "port.h"

static int RATE = 44100;                       /* 22050 headless: the harness's capture rate */
#define SEQ_HZ          120                     /* XMIDI interval rate */
#define MAX_VOICES      9
#define MAX_NOTES       64

/* ---- the game's sound structure (st_types.h sndstruc_t; 4-byte pointers in the port) ---- */
#pragma pack(push, 1)
typedef struct {
  uint8_t *sound;
  uint16_t sndlen;
  int16_t *isPlaying;
  uint16_t frequency;
} snd_t;
#pragma pack(pop)

static SDL_AudioStream *stream;
static int audio_live;                          /* a sound device plays the mix */

/* ---- DIGPAK -------------------------------------------------------------------------------- */

static struct {
  const uint8_t *data;
  uint32_t len;
  uint32_t pos_fx;                              /* 16.16 position in samples */
  uint32_t step_fx;
  int16_t *isPlaying;
  int playing;
  int pan;                                      /* 0x7F left .. 0 right, 0x40 centre */
} dig = { 0, 0, 0, 0, 0, 0, 0x40 };

static void dig_stop_locked(void)
{
  if (dig.playing && dig.isPlaying) {
    *dig.isPlaying = 0;
  }
  dig.playing = 0;
}

static void lock(void)
{
  if (stream) {
    SDL_LockAudioStream(stream);
  }
}

static void unlock(void)
{
  if (stream) {
    SDL_UnlockAudioStream(stream);
  }
}

unsigned char digSoundPlaying(void)
{
  unsigned char r;
  port_idle();
  lock();
  r = (unsigned char)(dig.playing ? 1 : 0);
  unlock();
  return r;
}

/* The DIGPAK driver points the sound's isPlaying at a semaphore word of its own (offset 240h of
   its .COM image, Sound Blaster driver) and keeps the "playing" flag there, so the game's own word
   (DigIsPlaying) is never written: the port does the same, the pointer being part of the game's
   state the harness compares. */
static uint32_t dig_sem_lin;                    /* 0: no DIGPAK loaded */

static void dig_take_semaphore(snd_t *s)
{
  if (dig_sem_lin) {
    s->isPlaying = (int16_t *)(port_mem + dig_sem_lin);
  }
}

int16_t digPreformatSound(void *sound)
{
  dig_take_semaphore(sound);                    /* 8-bit unsigned PCM is the driver's format */
  return 1;
}

static int16_t dig_play(void *sound)
{
  snd_t *s = sound;

  dig_take_semaphore(s);
  lock();
  dig_stop_locked();
  dig.data = s->sound;
  dig.len = s->sndlen;
  dig.pos_fx = 0;
  dig.step_fx = (uint32_t)(((uint64_t)(s->frequency ? s->frequency : 11025) << 16) / RATE);
  dig.isPlaying = s->isPlaying;
  dig.playing = dig.len != 0;
  if (dig.isPlaying) {
    *dig.isPlaying = (int16_t)(dig.playing ? 1 : 0);
  }
  unlock();
  return 1;
}

int16_t digPlayPreformatedSound(void *sound)
{
  return dig_play(sound);
}

int16_t digPlayPreformatedData(void *sound)
{
  return dig_play(sound);
}

void digStopCurrentSound(void)
{
  lock();
  dig_stop_locked();
  unlock();
}

char digIsInstalled(void)
{
  return 0;                                     /* nothing resident: the game loads its driver */
}

int16_t digSetSterioPanning(int16_t pan)
{
  lock();
  dig.pan = pan & 0x7F;
  unlock();
  return 1;
}

/* ---- the AIL AdLib driver: timbres from the Global Timbre Library ------------------------- */

typedef struct {
  int8_t transpose;
  uint8_t mod_avekm, mod_ksltl, mod_ad, mod_sr, mod_ws;
  uint8_t fb_c;
  uint8_t car_avekm, car_ksltl, car_ad, car_sr, car_ws;
} timbre_t;

static const uint8_t *gtl;                      /* the .AD image */

static int gtl_find(uint8_t bank, uint8_t patch, timbre_t *t)
{
  const uint8_t *e = gtl;
  int i;

  if (!e) {
    return 0;
  }
  for (i = 0; i < 1024; i++, e += 6) {
    uint32_t ofs;
    if (e[0] == 0xFF && e[1] == 0xFF) {
      break;
    }
    if (e[0] != patch || e[1] != bank) {
      continue;
    }
    memcpy(&ofs, e + 2, 4);
    {
      const uint8_t *d = gtl + ofs;
      uint16_t size = (uint16_t)(d[0] | (d[1] << 8));
      if (size < 14) {
        return 0;
      }
      t->transpose = (int8_t)d[2];
      t->mod_avekm = d[3];
      t->mod_ksltl = d[4];
      t->mod_ad = d[5];
      t->mod_sr = d[6];
      t->mod_ws = d[7];
      t->fb_c = d[8];
      t->car_avekm = d[9];
      t->car_ksltl = d[10];
      t->car_ad = d[11];
      t->car_sr = d[12];
      t->car_ws = d[13];
      return 1;
    }
  }
  return 0;
}

static opl3_chip opl;
static const uint8_t op_mod[MAX_VOICES] = { 0x00, 0x01, 0x02, 0x08, 0x09, 0x0A, 0x10, 0x11, 0x12 };

typedef struct {
  int active;
  int channel, note, key;                       /* MIDI channel, note as played, OPL key */
  uint32_t age;
  timbre_t t;
  int velocity;
} voice_t;

typedef struct {
  int program, bank, volume, expression, bend;  /* bend: -8192..8191 */
} chan_t;

static voice_t voices[MAX_VOICES];
static chan_t chans[16];
static uint32_t voice_clock;
static int master = 127;                        /* midSetRelativeValue, percent scaled */

static void opl_w(uint16_t reg, uint8_t v)
{
  OPL3_WriteReg(&opl, reg, v);
}

static uint8_t scale_tl(uint8_t ksltl, int level)       /* level 0..127 */
{
  int tl = ksltl & 0x3F;
  tl = 0x3F - ((0x3F - tl) * level) / 127;
  return (uint8_t)((ksltl & 0xC0) | tl);
}

/* the AIL AdLib driver's velocity sensitivity: a note's level by velocity / 8 */
static const uint8_t vel_graph[16] = { 82, 85, 88, 91, 94, 97, 100, 103, 106, 109, 112, 115, 118, 121, 124, 127 };

static void voice_levels(voice_t *v)
{
  chan_t *c = &chans[v->channel];
  int level = vel_graph[(v->velocity & 0x7F) >> 3] * c->volume / 127 * c->expression / 127 * master / 127;
  uint8_t m = op_mod[v - voices];
  int vi = (int)(v - voices);

  opl_w((uint16_t)(0x43 + m), scale_tl(v->t.car_ksltl, level));
  opl_w((uint16_t)(0x40 + m), (v->t.fb_c & 1) ? scale_tl(v->t.mod_ksltl, level) : v->t.mod_ksltl);
  (void)vi;
}

static void voice_pitch(voice_t *v, int keyon)
{
  chan_t *c = &chans[v->channel];
  double semis = v->key + c->bend * 2.0 / 8192.0;
  double f = 440.0 * SDL_pow(2.0, (semis - 69.0) / 12.0);
  int block = 0, fnum;
  int vi = (int)(v - voices);

  fnum = (int)(f * (double)(1 << 20) / 49716.0 + 0.5);
  while (fnum >= 1024 && block < 7) {
    block++;
    fnum = (int)(f * (double)(1 << (20 - block)) / 49716.0 + 0.5);
  }
  if (fnum > 1023) {
    fnum = 1023;
  }
  opl_w((uint16_t)(0xA0 + vi), (uint8_t)fnum);
  opl_w((uint16_t)(0xB0 + vi), (uint8_t)((keyon ? 0x20 : 0) | (block << 2) | (fnum >> 8)));
}

static void voice_off(voice_t *v)
{
  if (v->active) {
    voice_pitch(v, 0);
  }
  v->active = 0;
}

static void note_off(int ch, int note)
{
  int i;
  for (i = 0; i < MAX_VOICES; i++) {
    if (voices[i].active && voices[i].channel == ch && voices[i].note == note) {
      voice_off(&voices[i]);
      return;
    }
  }
}

static void note_on(int ch, int note, int vel)
{
  timbre_t t;
  voice_t *v = NULL;
  uint8_t m;
  int i, key;

  if (ch == 9) {
    if (!gtl_find(127, (uint8_t)note, &t)) {
      return;
    }
    key = t.transpose ? (uint8_t)t.transpose : note;
  } else {
    if (!gtl_find((uint8_t)chans[ch].bank, (uint8_t)chans[ch].program, &t)
        && !gtl_find(0, (uint8_t)chans[ch].program, &t)) {
      return;
    }
    key = note + t.transpose;
  }
  if (key < 0 || key > 127) {
    return;
  }
  for (i = 0; i < MAX_VOICES; i++) {
    if (!voices[i].active && (!v || voices[i].age < v->age)) {
      v = &voices[i];
    }
  }
  if (!v) {
    for (i = 0; i < MAX_VOICES; i++) {
      if (!v || voices[i].age < v->age) {
        v = &voices[i];
      }
    }
    voice_off(v);
  }
  m = op_mod[v - voices];
  v->active = 1;
  v->channel = ch;
  v->note = note;
  v->key = key;
  v->t = t;
  v->velocity = vel;
  v->age = ++voice_clock;
  opl_w((uint16_t)(0x20 + m), t.mod_avekm);
  opl_w((uint16_t)(0x60 + m), t.mod_ad);
  opl_w((uint16_t)(0x80 + m), t.mod_sr);
  opl_w((uint16_t)(0xE0 + m), t.mod_ws);
  opl_w((uint16_t)(0x23 + m), t.car_avekm);
  opl_w((uint16_t)(0x63 + m), t.car_ad);
  opl_w((uint16_t)(0x83 + m), t.car_sr);
  opl_w((uint16_t)(0xE3 + m), t.car_ws);
  opl_w((uint16_t)(0xC0 + (v - voices)), (uint8_t)(t.fb_c | 0x30));
  voice_levels(v);
  voice_pitch(v, 1);
}

static void all_notes_off(void)
{
  int i;
  for (i = 0; i < MAX_VOICES; i++) {
    voice_off(&voices[i]);
  }
}

static void chans_reset(void)
{
  int i;
  for (i = 0; i < 16; i++) {
    chans[i].program = 0;
    chans[i].bank = 0;
    chans[i].volume = 127;
    chans[i].expression = 127;
    chans[i].bend = 0;
  }
}

/* ---- the XMIDI sequencer ------------------------------------------------------------------- */

static struct {
  const uint8_t *evnt;
  uint32_t len, pos;
  uint32_t wait;                                /* intervals until the next event */
  int status;                                   /* 0 stopped, 1 playing, 2 done */
  struct { int ch, note; uint32_t left; } notes[MAX_NOTES];
  int nnotes;
  struct { uint32_t pos; int count; } loops[4];
  int nloops;
} seq;

static uint32_t be32(const uint8_t *p)
{
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t vlq(void)
{
  uint32_t v = 0;
  uint8_t b;
  do {
    if (seq.pos >= seq.len) {
      return v;
    }
    b = seq.evnt[seq.pos++];
    v = (v << 7) | (b & 0x7F);
  } while (b & 0x80);
  return v;
}

/* the EVNT chunk of the first sequence in an XMIDI file */
static const uint8_t *xmidi_find(const uint8_t *p, uint32_t size, const char *id, uint32_t *len)
{
  uint32_t i = 0;

  while (i + 8 <= size) {
    uint32_t n = be32(p + i + 4);
    if (memcmp(p + i, id, 4) == 0) {
      *len = n;
      return p + i + 8;
    }
    if (memcmp(p + i, "FORM", 4) == 0 || memcmp(p + i, "CAT ", 4) == 0) {
      const uint8_t *r = xmidi_find(p + i + 12, n >= 4 ? n - 4 : 0, id, len);
      if (r) {
        return r;
      }
    }
    i += 8 + n + (n & 1);
  }
  return NULL;
}

static void seq_note_tick(void)
{
  int i;
  for (i = 0; i < seq.nnotes;) {
    if (seq.notes[i].left <= 1) {
      note_off(seq.notes[i].ch, seq.notes[i].note);
      seq.notes[i] = seq.notes[--seq.nnotes];
    } else {
      seq.notes[i].left--;
      i++;
    }
  }
}

static void seq_controller(int ch, int ctl, int val)
{
  int i;

  switch (ctl) {
  case 7:
    chans[ch].volume = val;
    break;
  case 11:
    chans[ch].expression = val;
    break;
  case 114:                                     /* AIL patch bank select */
    chans[ch].bank = val;
    return;
  case 116:                                     /* AIL FOR loop: count (0 = forever) */
    if (seq.nloops < 4) {
      seq.loops[seq.nloops].pos = seq.pos;
      seq.loops[seq.nloops].count = val;
      seq.nloops++;
    }
    return;
  case 117:                                     /* AIL NEXT */
    if (seq.nloops > 0 && val >= 64) {
      int k = seq.nloops - 1;
      if (seq.loops[k].count == 0 || --seq.loops[k].count > 0) {
        seq.pos = seq.loops[k].pos;
      } else {
        seq.nloops--;
      }
    }
    return;
  case 121:
    chans[ch].bend = 0;
    chans[ch].expression = 127;
    break;
  case 123:
    for (i = 0; i < MAX_VOICES; i++) {
      if (voices[i].active && voices[i].channel == ch) {
        voice_off(&voices[i]);
      }
    }
    return;
  default:
    return;
  }
  for (i = 0; i < MAX_VOICES; i++) {
    if (voices[i].active && voices[i].channel == ch) {
      voice_levels(&voices[i]);
    }
  }
}

static void seq_stop(int status)
{
  all_notes_off();
  seq.nnotes = 0;
  seq.status = status;
}

static void seq_events(void)
{
  while (seq.status == 1 && seq.wait == 0) {
    uint8_t st;
    int ch;
    if (seq.pos >= seq.len) {
      seq_stop(2);
      return;
    }
    st = seq.evnt[seq.pos];
    if (st < 0x80) {                            /* an interval count */
      while (seq.pos < seq.len && seq.evnt[seq.pos] < 0x80) {
        seq.wait += seq.evnt[seq.pos++];
      }
      continue;
    }
    seq.pos++;
    ch = st & 0x0F;
    switch (st & 0xF0) {
    case 0x80: {
      int note = seq.evnt[seq.pos];
      seq.pos += 2;
      note_off(ch, note);
      break;
    }
    case 0x90: {
      int note = seq.evnt[seq.pos], vel = seq.evnt[seq.pos + 1];
      uint32_t dur;
      seq.pos += 2;
      dur = vlq();
      if (vel == 0) {
        note_off(ch, note);
        break;
      }
      note_on(ch, note, vel);
      if (seq.nnotes < MAX_NOTES) {
        seq.notes[seq.nnotes].ch = ch;
        seq.notes[seq.nnotes].note = note;
        seq.notes[seq.nnotes].left = dur ? dur : 1;
        seq.nnotes++;
      }
      break;
    }
    case 0xA0:
      seq.pos += 2;
      break;
    case 0xB0: {
      int ctl = seq.evnt[seq.pos], val = seq.evnt[seq.pos + 1];
      seq.pos += 2;
      seq_controller(ch, ctl, val);
      break;
    }
    case 0xC0:
      chans[ch].program = seq.evnt[seq.pos++];
      break;
    case 0xD0:
      seq.pos++;
      break;
    case 0xE0: {
      int i;
      chans[ch].bend = (seq.evnt[seq.pos] | (seq.evnt[seq.pos + 1] << 7)) - 8192;
      seq.pos += 2;
      for (i = 0; i < MAX_VOICES; i++) {
        if (voices[i].active && voices[i].channel == ch) {
          voice_pitch(&voices[i], 1);
        }
      }
      break;
    }
    default:
      if (st == 0xFF) {
        uint8_t type = seq.evnt[seq.pos++];
        uint32_t n = vlq();
        seq.pos += n;
        if (type == 0x2F) {
          seq_stop(2);
          return;
        }
      } else if (st == 0xF0 || st == 0xF7) {
        uint32_t n = vlq();
        seq.pos += n;
      }
      break;
    }
  }
}

static void seq_interval(void)
{
  if (seq.status != 1) {
    return;
  }
  seq_note_tick();
  if (seq.wait > 0) {
    seq.wait--;
  }
  seq_events();
}

static const uint8_t *xmidi_evnt;
static uint32_t xmidi_len;

int16_t midRegisterXMIDI(void *xmidi, uint16_t size, int16_t sequence)
{
  uint32_t len = 0;
  const uint8_t *e;

  (void)sequence;
  lock();
  e = xmidi_find((const uint8_t *)xmidi, size ? size : 0x10000u, "EVNT", &len);
  xmidi_evnt = e;
  xmidi_len = len;
  unlock();
  return (int16_t)(e != NULL);
}

int16_t midPlaySequence(int16_t sequence)
{
  (void)sequence;
  lock();
  seq_stop(0);
  chans_reset();
  memset(seq.loops, 0, sizeof(seq.loops));
  seq.nloops = 0;
  seq.evnt = xmidi_evnt;
  seq.len = xmidi_len;
  seq.pos = 0;
  seq.wait = 0;
  seq.status = seq.evnt ? 1 : 0;
  seq_events();
  unlock();
  return 1;
}

int16_t midSegueSequence(int16_t sequence, int16_t marker)
{
  (void)marker;
  return midPlaySequence(sequence);
}

void midMidiStop(void)
{
  lock();
  seq_stop(seq.status == 1 ? 2 : seq.status);
  unlock();
}

int16_t midGetSequenceStatus(void)
{
  int16_t s;
  port_idle();
  lock();
  s = (int16_t)seq.status;
  unlock();
  return s;
}

int16_t midIsLoaded(void)
{
  return 0;
}

int16_t midLoadDriver(void *state, void *driver)
{
  (void)state;
  lock();
  gtl = driver;                                 /* the .AD image: the Global Timbre Library */
  unlock();
  return 1;
}

int16_t midSetRelativeValue(int16_t value, int16_t time)
{
  int i;
  (void)time;
  lock();
  master = value < 0 ? 0 : value > 127 ? 127 : value * 127 / 100 > 127 ? 127 : value * 127 / 100;
  for (i = 0; i < MAX_VOICES; i++) {
    if (voices[i].active) {
      voice_levels(&voices[i]);
    }
  }
  unlock();
  return 1;
}

/* the game loads its driver images itself; the port's drivers are always ready */
int port_audio_driver_init(uint16_t driverSeg)
{
  /* the driver's .COM image at (driverSeg - 10h):0100, "DIGPAK" after its first jump */
  uint32_t com = LIN(driverSeg - 0x10, 0);
  if (memcmp(port_mem + com + 0x103, "DIGPAK", 6) == 0) {
    /* the card the driver is for, named after its "DIGPAK\0\r\n" header: the machine is
       DOSBox-X's (a Sound Blaster 16 with its OPL), where the ProAudio Spectrum Plus driver
       finds no card and the game quits with "Cannot find sound card." */
    static const char no_card[] = "ProAudio Spectrum, MediaVision";
    uint32_t i;
    for (i = com + 0x103; i < com + 0x140; i++) {
      if (memcmp(port_mem + i, no_card, sizeof(no_card)) == 0) {
        return 0;
      }
    }
    dig_sem_lin = com + 0x240;
  }
  return 1;
}

void port_audio_driver_done(uint16_t driverSeg)
{
  lock();
  seq_stop(0);
  dig_stop_locked();
  unlock();
  if (dig_sem_lin == LIN(driverSeg - 0x10, 0) + 0x240) {
    dig_sem_lin = 0;
  }
}

/* ---- the mixer ------------------------------------------------------------------------------ */

static uint32_t seq_phase;                      /* sample frames into the current interval */

static void render(int16_t *out, int frames)
{
  int i;
  for (i = 0; i < frames; i++) {
    int16_t s[2];
    int l, r;
    seq_phase += SEQ_HZ;
    if (seq_phase >= RATE) {
      seq_phase -= RATE;
      seq_interval();
    }
    OPL3_GenerateResampled(&opl, s);
    /* DOSBox-X's levels (the state harness compares the mixer output with its capture): the
       Sound Blaster DAC turns an 8-bit sample into (s - 128) * 256 */
    l = s[0];
    r = s[1];
    if (dig.playing) {
      uint32_t idx = dig.pos_fx >> 16;
      if (idx >= dig.len) {
        dig_stop_locked();
      } else {
        int smp = ((int)dig.data[idx] - 128) * 256;
        int pl = dig.pan, pr = 0x7F - dig.pan;
        l += smp * (pl > 0x40 ? 0x40 : pl) / 0x40;
        r += smp * (pr > 0x40 ? 0x40 : pr) / 0x40;
        dig.pos_fx += dig.step_fx;
      }
    }
    out[2 * i] = (int16_t)(l < -32768 ? -32768 : l > 32767 ? 32767 : l);
    out[2 * i + 1] = (int16_t)(r < -32768 ? -32768 : r > 32767 ? 32767 : r);
  }
}

static void SDLCALL feed(void *ud, SDL_AudioStream *s, int additional, int total)
{
  int16_t buf[2048];
  (void)ud;
  (void)total;
  while (additional > 0) {
    int frames = additional / 4;
    if (frames > 1024) {
      frames = 1024;
    }
    if (frames <= 0) {
      break;
    }
    render(buf, frames);                        /* (the stream's lock is held here) */
    SDL_PutAudioStreamData(s, buf, frames * 4);
    additional -= frames * 4;
  }
}

void port_audio_init(int enabled)
{
  SDL_AudioSpec spec;

  if (!enabled) {
    RATE = 22050;
  }
  OPL3_Reset(&opl, (uint32_t)RATE);
  opl_w(0x01, 0x20);                            /* waveform select on */
  chans_reset();
  if (!enabled) {
    return;
  }
  spec.format = SDL_AUDIO_S16;
  spec.channels = 2;
  spec.freq = RATE;
  stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
  if (stream) {
    audio_live = 1;
    SDL_ResumeAudioStreamDevice(stream);
  }
}

static void (*sink)(const int16_t *frames, int n);

void port_audio_set_sink(void (*fn)(const int16_t *frames, int n))
{
  sink = fn;
}

/* headless: the drivers' time moves with the game's clock (the BIOS tick); the sound goes to the
   harness's capture */
void port_audio_advance_ms(uint32_t ms)
{
  static uint32_t acc;                          /* frames * 1000 not yet rendered */
  int16_t buf[2 * 2048];

  if (audio_live) {
    return;
  }
  acc += ms * (uint32_t)RATE;
  while (acc >= 1000) {
    int frames = (int)(acc / 1000);
    if (frames > 2048) {
      frames = 2048;
    }
    render(buf, frames);
    acc -= (uint32_t)frames * 1000;
    if (sink) {
      sink(buf, frames);
    }
  }
}

void port_audio_shutdown(void)
{
  if (stream) {
    SDL_DestroyAudioStream(stream);
    stream = NULL;
  }
}
