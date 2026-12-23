/*
 * audio.c, overlay 11 - sound effects and music through the DIGPAK / MIDPAK drivers.
 * original: 3a5b:0000 - 3a5b:0c1f (13 functions)
 *
 * Every audio file of STRONG.DAT has a record in AudioHandles[id]; AudioIsSample[id] (the word table
 * at 218e:0114) is nonzero for digitised sound effects and 0 for XMIDI music.  The sample that
 * is playing lives in DIGHandle, the music sequence in MUSHandle; both are private copies made
 * by stash_loadFromStrongDat and are given back by fmFreeAudio when memory runs out.
 *
 * Both buffers start with a 13-byte header (digsnd_t) in front of the data.  For a sample the
 * header holds the DIGPAK SNDSTRUC that is handed to the driver.
 */
#include "recovered.h"

#define SAMPLE_MAX_SB   30000u  /* longest sample for the Sound Blaster class drivers */

/* The far_t handles, viewed as the far pointers they hold. */
#define DIG_SOUND       (*(digsnd_t far * far *)&DIGHandle)
#define MUS_DATA        (*(digsnd_t far * far *)&MUSHandle)
#define DIG_DRIVER      (*(void far * far *)&DigDrvHandle)
#define MIDPAK_DRIVER   (*(void far * far *)&MIDHandle)
#define CMIDPAK_COM     (*(cte_t far * far *)&cmidpakComOfs)
#define MIDPAK_AD       (*(cte_t far * far *)&midpakAd)
#define BIOS_TICKS      (**(uint32_t far * far *)&BDA_DailyTimeCounter)

/* The driver records stshLoadAudioDrivers fills: the MIDPAK .ADV drivers and the DIGPAK .COM
   drivers, each an array of far record pointers indexed by the setup choice. */
#define MusDrivers      ((cte_t far * far *)&musDriver0Ofs)
#define SfxDrivers      ((cte_t far * far *)&ibmsndComOfs)


/* The sound setups that cannot play several sound kinds: samples are cut to SAMPLE_MAX_SB and
   the ambient (3) and background (4) sounds are skipped. */
#define LIMITED_SFX()   (CFG_Sfx == '1' || CFG_Sfx == '4' || CFG_Sfx == '9')

/* play_sfxU modes. */
#define PLAY_NOW        0       /* stop whatever plays */
#define PLAY_IF_IDLE    1       /* unless something else is playing */
#define PLAY_AFTER      2       /* wait for the current one to end */
#define PLAY_AMBIENT    3       /* also becomes the repeating ambient sound */
#define PLAY_BACKGROUND 4

#define PAN_CENTRE      0x40

/* DigIsPlaying (2410:8f92), the DIGPAK "is playing" word the driver updates, is defined in
   st_globals5.c at its original DGROUP offset. */


/* 3a5b:0000 */

/* Called from the main loop: restart the music when it stopped and play the next ambient sound
   when the previous one ended.  Each ambient type plays one of a few random variants. */
void audio_scheduleAmbient(void)
{
  unsigned char sfx;

  if (GameRunning) {
    if (!audio_isPlaying()) {
      GameRunning = 0;
      play_sfx(MUS_THEME2, PLAY_NOW);
      GameRunning = 1;
    }
  } else {
    if (MusRunning && CurMusicType != AUDIO_NONE && !audio_isPlaying()) {
      play_sfx(CurMusicType, PLAY_NOW);
    }
    if (SfxRunning && CurSfxType3 != AUDIO_NONE && !digSoundPlaying()) {
      sfx = CurSfxType3;
      if (CurSfxType3 == SFX_RIV1) {
        sfx = randBelow(3) + SFX_RIV1;
      } else if (CurSfxType3 == SFX_BROOK1) {
        sfx = randBelow(3) + SFX_BROOK1;
      } else if (CurSfxType3 == SFX_BIRDSSP) {
        /* this one plays after a random pause of 0 or 128..199 ticks */
        if (attact_tickDelta(SfxTick) < SfxDeadline) {
          return;
        }
        sfx = randBelow(4) + SFX_BIRDSSP;
        if (random(2) == 0) {
          SfxDeadline = 0;
        } else {
          SfxDeadline = (unsigned char)randBelow(0x48) + 0x80;
        }
        SfxTick = BIOS_TICKS;
      } else if (CurSfxType3 == SFX_SAW1OUT) {
        sfx = randBelow(3) + SFX_SAW1OUT;
      } else if (CurSfxType3 == SFX_FARM1) {
        sfx = randBelow(3) + SFX_FARM1;
      } else if (CurSfxType3 == SFX_HOWL1) {
        sfx = randBelow(3) + SFX_HOWL1;
      } else if (CurSfxType3 == SFX_BREEZE1) {
        sfx = randBelow(3) + SFX_BREEZE1;
      } else if (CurSfxType3 == SFX_MARK1) {
        sfx = randBelow(3) + SFX_MARK1;
      } else if (CurSfxType3 == SFX_TRN1OUT) {
        sfx = randBelow(3) + SFX_TRN1OUT;
      } else if (CurSfxType3 == SFX_MINE1OUT) {
        sfx = randBelow(3) + SFX_MINE1OUT;
      } else if (CurSfxType3 == SFX_OUTDOOR1) {
        sfx = randBelow(3) + SFX_OUTDOOR1;
      } else if (CurSfxType3 == SFX_UNHAPPY1) {
        sfx = randBelow(6) + SFX_OUTDOOR1;
      } else if (CurSfxType3 == SFX_CRICK1) {
        sfx = randBelow(6) + SFX_CRICK1;
      } else if (CurSfxType3 == SFX_FORG1OUT) {
        sfx = randBelow(3) + SFX_FORG3OUT;
      }
      play_sfx(sfx, PLAY_BACKGROUND);
    }
  }
}


/* 3a5b:026f */

/* Free the sample and the music buffers to make room (only those not being loaded; unless
   `force`, only those not playing).  Returns nonzero when something was freed. */
char fmFreeAudio(char force)
{
  char freed;

  freed = 0;
  if (SfxRunning && DIG_SOUND != NULL && (force || !digSoundPlaying()) && !DigLoading) {
    if (digSoundPlaying()) {
      digStopCurrentSound();
    }
    stshFree(DIG_SOUND);
    DIG_SOUND = NULL;
    freed = 1;
  }
  if (MusRunning && MUS_DATA != NULL && !MusLoading) {
    if (force || midGetSequenceStatus() != 1) {
      if (midGetSequenceStatus() == 1) {
        midMidiStop();
      }
      stshFree(MUS_DATA);
      MUS_DATA = NULL;
      freed = 1;
    }
  }
  return freed;
}


/* 3a5b:032e */

void stop_audio(void)
{
  if (GameRunning == 0) {
    fmFreeAudio(1);
    CurSfxType3 = AUDIO_NONE;
  }
}


/* 3a5b:034e */

/* Whether a sound effect or the music is playing. */
unsigned char audio_isPlaying(void)
{
  if (SfxRunning && digSoundPlaying()) {
    return 1;
  }
  if (MusRunning && midGetSequenceStatus() == 1) {
    return 1;
  }
  return 0;
}


/* 3a5b:037e */

unsigned char audio_isMusicPlaying(void)
{
  if (MusRunning && midGetSequenceStatus() == 1) {
    return 1;
  }
  return 0;
}


/* 3a5b:039a */

/* Play audio file `id` (music files go to audio_playMusic) in `mode`, panned to `pan`
   (0..0x7F, PAN_CENTRE = centre). */
void play_sfxU(unsigned char id, int16_t mode, uint16_t pan)
{
  int32_t size;
  uint32_t len;

  if (GameRunning) {
    return;
  }
  if (id == 0xFF) {
    return;
  }
  if (id >= 0x8A || AudioHandles[id] == NULL) {
    stExit(0x22);
  }
  if (AudioIsSample[id] == 0) {
    audio_playMusic(id, mode);
    return;
  }
  if (!AudioAssetsReady1) {
    return;
  }
  if (!SfxRunning) {
    return;
  }
  if (CurrentlyPlayingSfx != id && mode == PLAY_IF_IDLE && digSoundPlaying()) {
    return;
  }
  if (LIMITED_SFX() && (mode == PLAY_AMBIENT || mode == PLAY_BACKGROUND)) {
    return;
  }
  while (mode == PLAY_AFTER && digSoundPlaying()) {
  }
  if (digSoundPlaying()) {
    digStopCurrentSound();
  }
  DigLoading = 1;
  audioBusy = 1;
  if (DIG_SOUND != NULL) {
    stshFree(DIG_SOUND);
  }
  DIG_SOUND = NULL;
  DIG_SOUND = stash_loadFromStrongDat(AudioHandles[id]);
  audioBusy = 0;
  if (DIG_SOUND == NULL) {
    return;
  }
  if (LIMITED_SFX()) {
    len = DIG_SOUND->snd.sndlen;
    if (len > SAMPLE_MAX_SB) {
      len = SAMPLE_MAX_SB;
    }
  } else {
    len = DIG_SOUND->snd.sndlen;
  }
  size = len + (DIGSND_HEADER + 1) - 1;
  DIG_SOUND = stshRealloc(DIG_SOUND, size);
  DigLoading = 0;
  DIG_SOUND->snd.sound = DIG_SOUND->data;
  DIG_SOUND->snd.isPlaying = &DigIsPlaying;
  DIG_SOUND->snd.sndlen = (uint16_t)len;
  digPreformatSound(&DIG_SOUND->snd);
  digPlayPreformatedSound(&DIG_SOUND->snd);
  /* keep clear of the centre band on either side */
  if (pan >= 0x3D && pan <= 0x3F) {
    pan = 0x3C;
  } else if (pan >= 0x40 && pan <= 0x42) {
    pan = 0x43;
  }
  digSetSterioPanning(pan);
  if (mode == PLAY_AMBIENT) {
    CurSfxType3 = id;
  }
  CurrentlyPlayingSfx = id;
}


/* 3a5b:0633 */

void play_sfx(unsigned char id, int16_t mode)
{
  play_sfxU(id, mode, PAN_CENTRE);
}


/* 3a5b:0648 */

/* Start music file `track` (modes as for play_sfxU). */
void audio_playMusic(unsigned char track, int16_t mode)
{
  char registered;

  if (!MusRunning) {
    return;
  }
  if (!AudioAssetsReady2) {
    return;
  }
  if (CurrentTrack != track && mode == PLAY_IF_IDLE && midGetSequenceStatus() == 1) {
    return;
  }
  while (mode == PLAY_AFTER && midGetSequenceStatus() == 1) {
  }
  midMidiStop();
  audioBusy = 1;
  MusLoading = 1;
  if (MUS_DATA != NULL) {
    stshFree(MUS_DATA);
  }
  MUS_DATA = NULL;
  MUS_DATA = stash_loadFromStrongDat(AudioHandles[track]);
  audioBusy = 0;
  if (MUS_DATA == NULL) {
    return;
  }
  MusLoading = 0;
  registered = midRegisterXMIDI(MUS_DATA->data, MUS_DATA->snd.sndlen, 0);
  if (registered) {
    midSetRelativeValue(100, 0);
    midPlaySequence(0);
  } else {
    printf("Midi error\r");
  }
  CurrentTrack = track;
}


/* 3a5b:0761 */

/* A driver image loaded at `image` (`size` bytes), moved up to the next paragraph boundary if
   needed; returns it as segment:0000. */
void far *audio_alignBufferSeg(void far *image, int32_t size)
{
  uint16_t seg;
  uint16_t ofs;
  void far *aligned;

  ofs = FP_OFF(image);
  if ((ofs & 0xF) == 0) {
    return alignToSeg(image);
  }
  seg = FP_SEG(image);
  aligned = MK_FP(seg + 1, ofs & 0xFFF0);
  _fmemmove(aligned, image, size - 15);
  return alignToSeg(aligned);
}


/* 3a5b:07c2 */

/* Patch the IRQ setup choice `ch` ('0' = driver default, else a hex digit) into the DIGPAK
   driver's parameter bytes at +0x108. */
void audio_parseHexDigit(void far *driver, char ch)
{
  unsigned char far *drv;

  if (ch == '0') {
    return;
  }
  drv = driver;
  if (drv[0x108] == 0xFF) {
    return;
  }
  if (isdigit(ch)) {
    drv[0x108] = ch - '0';
  } else {
    drv[0x108] = ch - 'A' + 10;
  }
  drv[0x109] = 0;
}


/* 3a5b:081e */

/* Use the resident DIGPAK driver, or load the one chosen in setup (CFG_Sfx '1'..'9', 'A'..'F')
   from STRONG.DAT and install it. */
void sfxInit(void)
{
  int16_t choice;

  if (digIsInstalled()) {
    SfxRunning = 1;
    return;
  }
  if (CFG_Sfx >= '1' && CFG_Sfx <= '9') {
    choice = CFG_Sfx - '1';
  } else if (CFG_Sfx >= 'A' && CFG_Sfx <= 'F') {
    choice = CFG_Sfx - 'A' + 9;
  }
  if (SfxDrivers[choice] == NULL) {
    return;
  }
  SfxDrvImage = stshLoadGfx(SfxDrivers[choice]);
  DIG_DRIVER = audio_alignBufferSeg(SfxDrvImage, SfxDrivers[choice]->sz);
  audio_parseHexDigit(DIG_DRIVER, CFG_Irq);
  stshForgetCached(SfxDrivers[choice]);
  if (audio_init(FP_SEG(DIG_DRIVER))) {
    SfxRunning = 1;
  } else {
    DIG_DRIVER = NULL;
    stExit(0x81);
  }
}


/* 3a5b:0956 */

/* Use the resident MIDPAK, or load MIDPAK.COM, the .ADV driver chosen in setup (CFG_Mus) and
   the MIDPAK.AD patches from STRONG.DAT and install them. */
void musInit(void)
{
  int16_t choice;

  if (midIsLoaded()) {
    MusRunning = 1;
    return;
  }
  if (CFG_Mus >= '1' && CFG_Mus <= '9') {
    choice = CFG_Mus - '1';
  } else if (CFG_Mus >= 'A' && CFG_Mus <= 'F') {
    choice = CFG_Mus - 'A' + 9;
  }
  if (MusDrivers[choice] == NULL) {
    return;
  }
  MidpakImage = stshLoadGfx(CMIDPAK_COM);
  MIDPAK_DRIVER = audio_alignBufferSeg(MidpakImage, CMIDPAK_COM->sz);
  stshForgetCached(CMIDPAK_COM);
  MusAdvImage = stshLoadGfx(MusDrivers[choice]);
  MusAdvDriver = audio_alignBufferSeg(MusAdvImage, MusDrivers[choice]->sz);
  stshForgetCached(MusDrivers[choice]);
  MidpakAdImage = stshLoadGfx(MIDPAK_AD);
  stshForgetCached(MIDPAK_AD);
  if (!audio_init(FP_SEG(MIDPAK_DRIVER))) {
    MIDPAK_DRIVER = NULL;
    stExit(0x82);
  } else {
    midLoadDriver(MusAdvDriver, MidpakAdImage);
    MusRunning = 1;
  }
}


/* 3a5b:0afd */

/* Stereo pan 0x7F (left) .. 0 (right) for a map x (`x` points at it, e.g. &agnt->x). */
int16_t audio_panFromX(int16_t far *x)
{
  register int16_t pan;

  pan = (uint16_t)(*x * 0x7F) / 210;
  if (pan < 0) {
    pan = 0;
  }
  if (pan > 0x7F) {
    pan = 0x7F;
  }
  return 0x7F - pan;
}
