/*
 * ovc11_audio.c - recovered from STRONG.EXE
 * memory block: OVC11_audio.c
 * range: 3a5b:0000 - 3a5b:0c1f
 * functions: 13
 */
#include "recovered.h"


/* 3a5b:0000 */
void __cdecl16far audio_scheduleAmbient(void)

{
  bool soundPlaying;
  uint8_t sfxId;
  uint playing;             /* audio_isPlaying's result */
  uint randVal;             /* rand(), scaled into the jitter delay */
  uint16_t roll;
  ulong *deadline;          /* ovr_attact_tickDelta's result */
  int dxVal;              /* the value the image carries in DX */
  long lVar6;
  uint16_t sfxWord;         /* {roll low byte, sfxId}: the word play_sfx is given */
  uint16_t divLo;           /* 0x8000, the divisor's low word */
  uint16_t tickWord;        /* the BDA tick counter's high word */
  uint16_t deadZero;        /* 0, overwritten before any read */
  uint16_t divisorHi;
  undefined1 sfxHiByte;     /* the next sound tick's high byte, never written here */
  
  if (GameRunning) {
    playing = audio_isPlaying();
    if ((playing & 0xff) == 0) {
      GameRunning = false;
      play_sfx(46,0,0);
      GameRunning = true;
    }
  }
  else {
    if (((MusRunning != '\0') && (CurMusicType != 0xff)) &&
       (playing = audio_isPlaying(), (playing & 0xff) == 0)) {
      play_sfx((uint)CurMusicType,0,0);
    }
    if (((SfxRunning != '\0') && (CurSfxType3 != 0xff)) && (soundPlaying = digSoundPlaying(), !soundPlaying))
    {
      deadZero = 0;
      if (CurSfxType3 == 0x80) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x80;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x83) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x83;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x76) {
        deadline = attact_tickDelta(sfxTickLo,CONCAT13(0x76,CONCAT12(sfxHiByte,sfxTickHi)),0);
        if ((dxVal == 0) && (deadline < SfxDeadline)) {
          return;
        }
        roll = randBelow(4,0);
        sfxId = (char)roll + 0x76;
        divisorHi = 0;
        divLo = 0x8000;
        randVal = rand();
        lVar6 = ((long)(CONCAT22(((int)randVal >> 0xf) << 1 | (uint)((int)randVal < 0),randVal << 1)) / (long)(CONCAT22(divisorHi,divLo)));
        if ((int)lVar6 == 0) {
          SfxDeadline = (uint16_t)(0x0);
        }
        else {
          roll = randBelow(0x48,0);
          SfxDeadline = (uint16_t)(((roll & 0xff) + 0x80));
        }
        tickWord = *(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
        sfxTickLo = *(uint16_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs);   /* hand fix: the offset half is the address, and sfxTickLo is 16-bit */
        sfxTickHi = tickWord;
      }
      else if (CurSfxType3 == 0x70) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x70;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x86) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x86;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x7a) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x7a;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x7d) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x7d;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x6a) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x6a;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x64) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x64;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x67) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x67;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x5e) {
        roll = randBelow(3,0);
        sfxId = (char)roll + 0x5e;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x61) {
        roll = randBelow(6,0);
        sfxId = (char)roll + 0x5e;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else if (CurSfxType3 == 0x73) {
        roll = randBelow(6,0);
        sfxId = (char)roll + 0x73;
        sfxWord = CONCAT11((char)(roll >> 8),sfxId);
      }
      else {
        sfxId = CurSfxType3;
        if (CurSfxType3 == 0x6f) {
          roll = randBelow(3,0);
          sfxId = (char)roll + 0x6d;
          sfxWord = CONCAT11((char)(roll >> 8),sfxId);
        }
      }
      play_sfx(CONCAT11((char)((uint)sfxWord >> 8),sfxId),4,0);
    }
  }
  return;
}


/* 3a5b:026f */

/* Frees audio buffers, when we are out of space.
   Returns true on success. */

bool __cdecl16far fmFreeAudio(uint16_t force)

{
  bool playing;
  uint musState;
  far_t handle;
  far_t handle_00;
  uint8_t result;
  
  result = 0x0;
  if ((((SfxRunning != '\0') && (DIGHandle.ofs != 0 || DIGHandle.seg != 0)) &&
      (((char)force != '\0' || (playing = digSoundPlaying(), !playing)))) && (DIG_2410_07a8 == '\0')
     ) {
    playing = digSoundPlaying();
    if (playing) {
      digStopCurrentSound();
    }
    handle.seg = DIGHandle.seg;
    handle.ofs = DIGHandle.ofs;
    stshFree(handle);
    DIGHandle.seg = 0;
    DIGHandle.ofs = 0;
    result = 0x1;
  }
  if (((MusRunning != '\0') && (MUSHandle.ofs != 0 || MUSHandle.seg != 0)) &&
     (musState = (uint)MUS_2410_07a9, musState == 0)) {
    if (((char)force == '\0') && (midGetSequenceStatus(), musState == 1)) {
      return (bool)result;
    }
    midGetSequenceStatus();
    if (musState == 1) {
      midMidiStop();
    }
    handle_00.seg = MUSHandle.seg;
    handle_00.ofs = MUSHandle.ofs;
    stshFree(handle_00);
    MUSHandle.seg = 0;
    MUSHandle.ofs = 0;
    result = 0x1;
  }
  return (bool)result;
}



/* 3a5b:032e */

void __cdecl16far stop_audio(void)

{
  if (!GameRunning) {
    fmFreeAudio(1);
    CurSfxType3 = 0xff;
  }
  return;
}



/* 3a5b:034e */

/* Returns whether a sound effect or the music sequence is currently playing. */

uint __cdecl16far audio_isPlaying(void)

{
  /* 3a5b:034e (file 0x2C6FE), re-derived: the original is

       if (SfxRunning) { digSoundPlaying() ; if (al) return 1 }
       if (MusRunning) { if (midGetSequenceStatus() == 1) return 1 }
       return 0

     with `mov al,1` at 0x2C711/0x2C726 and `mov al,0` at 0x2C72A.  The exported
     `extraout_AH` / `AX` pseudo-registers were stale-High-byte artifacts, and the
     `AX == 1` test after the second call was testing that stale value instead of
     `midGetSequenceStatus()`'s own return (the original compares `ax` right after the
     lcall, 0x2C721). */
  if (SfxRunning != '\0') {
    if (digSoundPlaying()) {
      return 1;
    }
  }
  if (MusRunning != '\0') {
    if (midGetSequenceStatus() == 1) {
      return 1;
    }
  }
  return 0;
}



/* 3a5b:037e */

/* [R1] forwards to ovr_midGetSequenceStatus */

uint __cdecl16far ovr_midGetSequenceStatus_entry(void)

{
  uint axVal;             /* the value the image carries in AX */
  
  if ((MusRunning != '\0') && (midGetSequenceStatus(), axVal == 1)) {
    return 1;
  }
  return axVal & 0xff00;
}



/* 3a5b:039a */
void __cdecl16far play_sfxU(byte fid,int type,uint16_t unk,uint16_t arg4,uint16_t arg5)

{
  bool playing;
  uint8_t *digBuf;          /* ovr_stshRealloc's grown sound buffer */
  uint16_t stashSeg;
  uint16_t recOfs;
  uint16_t blockSize;
  uint16_t blockSeg;
  far_t entry;
  uint sampleLen;
  
  if ((!GameRunning) && (fid != 0xff)) {
    if ((0x89 < fid) || (*(int *)((uint)fid * 4) == 0 && ((int *)((uint)fid * 4))[1] == 0)) {
                    /* WARNING: Subroutine does not return */
      stExit(0x22);
    }
    if (*(int *)((uint)fid * 2 + 0x114) == 0) {
      audio_textMidiError(fid,type);
    }
    else if ((((AudioAssetsReady1 != '\0') && (SfxRunning != '\0')) &&
             ((CurrentlyPlayingSfx == fid ||
              ((type != 1 || (playing = digSoundPlaying(), !playing)))))) &&
            (((CFG_Sfx != '1' && ((CFG_Sfx != '4' && (CFG_Sfx != '9')))) ||
             ((type != 3 && (type != 4)))))) {
      do {
        if (type != 2) break;
        playing = digSoundPlaying();
      } while (playing);
      playing = digSoundPlaying();
      if (playing) {
        digStopCurrentSound();
      }
      DIG_2410_07a8 = 1;
      audioBusy = 1;
      if (DIGHandle.ofs != 0 || DIGHandle.seg != 0) {
        stshFree(DIGHandle);
      }
      DIGHandle.ofs = 0;
      DIGHandle.seg = 0;
      stashSeg = 0x1703;
      entry.seg = ((uint16_t *)((uint)fid * 4))[1];
      entry.ofs = *(uint16_t *)((uint)fid * 4);
      DIGHandle.ofs = (uint16_t)stash_loadFromStrongDat(entry);
      DIGHandle.seg = stashSeg;
      audioBusy = 0;
      if ((undefined1 *)DIGHandle.ofs != (undefined1 *)0x0 || stashSeg != 0) {
        if (((CFG_Sfx == '1') || (CFG_Sfx == '4')) || (CFG_Sfx == '9')) {
          sampleLen = *(uint far *)((uint8_t far *)MK_FP(DIGHandle.seg, DIGHandle.ofs) +  5);
          if (30000 < sampleLen) {
            sampleLen = 30000;
          }
        }
        else {
          sampleLen = *(uint far *)((uint8_t far *)MK_FP(DIGHandle.seg, DIGHandle.ofs) +  5);
        }
        blockSize = sampleLen + 0xd;
        digBuf = stshRealloc((uint32_t)CONCAT22(stashSeg,DIGHandle.ofs),
                                 CONCAT22((uint)(0xfff1 < sampleLen) - (uint)(sampleLen == 0xfff2),
                                          blockSize));
        DIGHandle.seg = blockSize;
        DIGHandle.ofs = (uint16_t)digBuf;
        DIG_2410_07a8 = 0;
        *(uint16_t *)(digBuf + 3) = blockSize;
        *(uint8_t **)(digBuf + 1) = digBuf + 0xd;
        blockSeg = DIGHandle.seg;
        recOfs = DIGHandle.ofs;
        *(uint16_t *)(recOfs + 9) = 0x2410;   /* hand fix: 2-byte segment-half slot; the literal offset is that DGROUP segment value */
        *(uint16_t *)(recOfs + 7) = 0x8f92;
        *(uint far *)((uint8_t far *)MK_FP(DIGHandle.seg, DIGHandle.ofs) +  5) = sampleLen;
        digPreformatSound();
        digPlayPreformatedSound();
        digSetSterioPanning();
        if (type == 3) {
          CurSfxType3 = fid;
        }
        CurrentlyPlayingSfx = fid;
      }
    }
  }
  return;
}


/* 3a5b:0633 */

void __cdecl16far play_sfx(int16_t track,int16_t type,uint16_t arg3)

{
  play_sfxU((byte)track,type,0x40,0,0);
  return;
}



/* 3a5b:0648 */

/* [R2] string "Midi error\r" */

void __cdecl16far audio_textMidiError(byte track,int status)

{
  char handleChk;           /* MUSHandle's offset plus CR, the failure test */
  uint trackState;          /* the previous track or the play status, then the result */
  uint16_t musSeg;
  bool wasPlaying;
  far_t entry;
  
  if (((MusRunning != '\0') && (AudioAssetsReady2 != '\0')) &&
     ((trackState = (uint)CurrentTrack, CurrentTrack == track ||
      ((status != 1 || (midGetSequenceStatus(), trackState != 1)))))) {
    do {
      if (status != 2) break;
      midGetSequenceStatus();
      wasPlaying = trackState == 1;
      trackState = 1;
    } while (wasPlaying);
    midMidiStop();
    audioBusy = 1;
    MUS_2410_07a9 = 1;
    if (MUSHandle.ofs != 0 || MUSHandle.seg != 0) {
      stshFree(MUSHandle);
    }
    MUSHandle.ofs = 0;
    MUSHandle.seg = 0;
    musSeg = 0x1703;
    entry.seg = ((uint16_t *)((uint)track * 4))[1];
    entry.ofs = *(uint16_t *)((uint)track * 4);
    MUSHandle.ofs = (uint16_t)stash_loadFromStrongDat(entry);
    MUSHandle.seg = musSeg;
    audioBusy = 0;
    if ((undefined1 *)MUSHandle.ofs != (undefined1 *)0x0 || musSeg != 0) {
      MUS_2410_07a9 = 0;
      handleChk = (char)MUSHandle.ofs + '\r';
      midRegisterXMIDI();
      if (handleChk == '\0') {
        printf("Midi error\r");
      }
      else {
        midSetRelativeValue();
        midPlaySequence(0);
      }
      CurrentTrack = track;
    }
  }
  return;
}



/* 3a5b:0761 */

/* [R4] calls ovr_alignToSeg */

uint16_t __cdecl16far audio_alignBufferSeg(uint8_t *ofs,uint16_t seg,int size)

{
  far_t ptr;
  uint16_t alignedSeg;
  char *arg04;
  
  if (((uint)arg04 & 0xf) == 0) {
    ptr.seg = (uint16_t)(uint8_t *)ofs;
    ptr.ofs = (uint16_t)arg04;
    alignedSeg = alignToSeg(ptr);
  }
  else {
    _fmemmove((char *)((ulong)CONCAT22((uint8_t *)ofs + 1,arg04) & 0xfffffff0),
              (char far *)MK_FP((uint8_t *)ofs,arg04),(*(uint16_t *)((uint8_t *)&(ofs) + 2)) - 0xf);
    alignedSeg = alignToSeg(far_from_u32((uint32_t)((ulong)CONCAT22((uint8_t *)ofs + 1,arg04) &
                                  0xfffffff0)));
  }
  return alignedSeg;
}



/* 3a5b:07c2 */

/* Converts one character to a hex digit in the driver parameter at +0x108 and clears the next byte.
    */

void __cdecl16far audio_parseHexDigit(char *driverData,char ch)

{
  
  if (ch != '0') {
    if (((char *)driverData)[0x108] != -1) {
      if ((((byte *)_ctype + 1)[ch] & 2) == 0) {
        ((char *)driverData)[0x108] = ch + -0x37;
      }
      else {
        ((char *)driverData)[0x108] = ch + -0x30;
      }
      ((char *)driverData)[0x109] = '\0';
    }
  }
  return;
}



/* 3a5b:081e */
void __cdecl16far sfxInit(void)

{
  far_t handle;
  bool installed;           /* whether the driver reports itself installed */
  undefined1 extraout_AH;
  uint8_t *drvSegPtr;        /* the driver record's segment half from DX */
  int recOfs;
  int sizeArg;              /* the driver's reported size, from SI */
  uint16_t recSeg;
  int size;
  
  size = sizeArg;
  installed = digIsInstalled();
  if (installed) {
    SfxRunning = 1;
  }
  else {
    if ((CFG_Sfx < '1') || ('9' < CFG_Sfx)) {
      if (('@' < CFG_Sfx) && (CFG_Sfx < 'G')) {
        sizeArg = CFG_Sfx + -0x38;
      }
    }
    else {
      sizeArg = CFG_Sfx + -0x31;
    }
    if (((uint16_t *)&ibmsndComOfs)[sizeArg * 2] != 0 ||
        ((uint16_t *)&ibmsndComSeg)[sizeArg * 2] != 0) {
      (*(uint8_t *)((uint8_t *)&(handle.seg))) = (char)((uint16_t *)&ibmsndComSeg)[sizeArg * 2];
      handle.ofs = ((uint16_t *)&ibmsndComOfs)[sizeArg * 2];
      (*(uint8_t *)((uint8_t *)&(handle.seg) + 1)) = (char)((uint)((uint16_t *)&ibmsndComSeg)[sizeArg * 2] >> 8);
      SfxGfxOfs = stshLoadGfx(handle);
      recSeg = (uint16_t)
              ((ulong)*(uint32_t *)((uint16_t *)&ibmsndComOfs + sizeArg * 2) >> 0x10);
      recOfs = (int)*(uint32_t *)((uint16_t *)&ibmsndComOfs + sizeArg * 2);
      SfxGfxSeg = (uint16_t)drvSegPtr;   /* hand fix: segment is 16-bit */
      DIGHandle.ofs =
           audio_alignBufferSeg
                     ((uint8_t *)CONCAT22(*(uint16_t *)(recOfs + 5),drvSegPtr),*(uint16_t *)(recOfs + 7)
                      ,size);
      DIGHandle.seg = (uint16_t)drvSegPtr;
      audio_parseHexDigit((char *)CONCAT22(drvSegPtr,DIGHandle.ofs),CFG_Irq);
      ovc20_compute1((char *)((uint16_t *)&ibmsndComOfs)[sizeArg * 2],
                         (char)((uint16_t *)&ibmsndComSeg)[sizeArg * 2]);
      installed = audio_init(DIGHandle.seg);
      if (CONCAT11(extraout_AH,installed) == 0) {
        DIGHandle.seg = 0;
        DIGHandle.ofs = 0;
                    /* WARNING: Subroutine does not return */
        stExit(0x81);
      }
      SfxRunning = 1;
    }
  }
  return;
}


/* 3a5b:0956 */
void __cdecl16far musInit(void)

{
  far_t handle;
  far_t handle_00;
  bool installed;           /* whether the driver reports itself installed */
  undefined1 extraout_AH;
  undefined1 extraout_AH_00;
  uint8_t *drvSegPtr;        /* the driver record's segment half from DX */
  int recOfs;
  int sizeArg;              /* the driver's reported size, from SI */
  uint16_t recSeg;
  int size;
  
  size = sizeArg;
  installed = midIsLoaded();
  if (CONCAT11(extraout_AH,installed) == 0) {
    if ((CFG_Mus < '1') || ('9' < CFG_Mus)) {
      if (('@' < CFG_Mus) && (CFG_Mus < 'G')) {
        sizeArg = CFG_Mus + -0x38;
      }
    }
    else {
      sizeArg = CFG_Mus + -0x31;
    }
    if (((uint16_t *)&musDriver0Ofs)[sizeArg * 2] != 0 ||
        ((uint16_t *)&musDriver0Seg)[sizeArg * 2] != 0) {
      MidGfxOfs = stshLoadGfx(cmidpakComOfs);
      MidGfxSeg = (uint16_t)drvSegPtr;   /* hand fix: segment is 16-bit */
      MIDHandle.ofs =
           audio_alignBufferSeg
                     ((uint8_t *)CONCAT22(*(uint16_t *)((char *)cmidpakComOfs + 5),drvSegPtr),
                      *(uint16_t *)((char *)cmidpakComOfs + 7),size);
      MIDHandle.seg = (uint16_t)drvSegPtr;
      ovc20_compute1(cmidpakComOfs,cmidpakComSeg);
      handle.seg = ((uint16_t *)&musDriver0Seg)[sizeArg * 2];
      handle.ofs = ((uint16_t *)&musDriver0Ofs)[sizeArg * 2];
      MusGfxOfs = stshLoadGfx(handle);
      recSeg = (uint16_t)
              ((ulong)*(uint32_t *)((uint16_t *)&musDriver0Ofs + sizeArg * 2) >> 0x10);
      recOfs = (int)*(uint32_t *)((uint16_t *)&musDriver0Ofs + sizeArg * 2);
      MusGfxSeg = (uint16_t)drvSegPtr;   /* hand fix: segment is 16-bit */
      MusHandle_07ca = audio_alignBufferSeg
                            ((uint8_t *)CONCAT22(*(uint16_t *)(recOfs + 5),drvSegPtr),
                             *(uint16_t *)(recOfs + 7),size);
      MusHandleSeg = (uint16_t)drvSegPtr;   /* hand fix: segment is 16-bit */
      ovc20_compute1((char *)((uint16_t *)&musDriver0Ofs)[sizeArg * 2],
                         ((uint16_t *)&musDriver0Seg)[sizeArg * 2]);
      handle_00.seg = midpakAd.seg;
      handle_00.ofs = midpakAd.ofs;
      MusDrvOfs = stshLoadGfx(handle_00);
      MusDrvSeg = (uint16_t)drvSegPtr;   /* hand fix: segment is 16-bit */
      ovc20_compute1((char *)midpakAd.ofs,midpakAd.seg);
      installed = audio_init(MIDHandle.seg);
      if (CONCAT11(extraout_AH_00,installed) == 0) {
        MIDHandle.seg = 0;
        MIDHandle.ofs = 0;
                    /* WARNING: Subroutine does not return */
        stExit(0x82);
      }
      midLoadDriver();
      MusRunning = 1;
    }
  }
  else {
    MusRunning = 1;
  }
  return;
}


/* 3a5b:0afd */

/* WARNING: Removing unreachable block (ram,0x0003b0c9) */
/* Returns a 0..0x7f pan value from an agent's x (0x7f - clamp(x*127/210)). */

int __cdecl16far audio_panFromX(agnt_t far *agnt,uint16_t arg2)

{
  uint panVal;              /* the agent's x scaled into 0..0x7f */
  
  panVal = (uint)(((long)(int)agnt->x * 0x7f & 0xffffU) / 0xd2);
  if (0x7f < panVal) {
    panVal = 0x7f;
  }
  return 0x7f - panVal;
}


