/*
 * ovc30_waves.c - recovered from STRONG.EXE
 * memory block: OVC30_waves.c
 * range: 619c:0000 - 619c:0baf
 * functions: 7
 */
#include "recovered.h"


/* 619c:0000 */

/* Derives a 1..10 factor from the Difficulty setting (60 / difficulty, default 10). */

uint __cdecl16far ovc30_difficultyFactor(void)

{
  uint factor;
  
  if (*(char *)(Difficulty + 0x5de4) == '\0') {
    factor = 10;
  }
  else {
    factor = (uint)(0x3c / (ulong)(long)(int)(uint)*(byte *)(Difficulty + 0x5de4));
    if (factor == 0) {
      factor = 1;
    }
    if (9 < factor) {
      factor = 10;
    }
  }
  return factor;
}



/* 619c:004e */

/* Advances the player index, spawns the next enemy wave and reports it. */

/* 619c:004e */

/* Starts the next enemy wave.  On the first wave (PlayerIndex becomes 1) it
   spawns the low, medium and high bands, each of size
   enemyBase*[Difficulty] + randBelow(*IntelEnemies[Difficulty] + 1); on the
   second wave it spawns the elite band only, plus one more unit when
   Difficulty > 1, and announces the wave.  flags bit 0 asks for the
   "All enemies destroyed." notice, bit 1 suppresses the blit-rect update. */

void __cdecl16far ovc30_nextWave(byte flags)

{
  typedef char far *stsprintf_far_t(char *buf,char far *fmt,int v);

  char msg[0x79];
  char far *line;
  byte pending;

  if (PlayerIndex < 2) {
    PlayerIndex = PlayerIndex + 1;
    if (PlayerIndex == 1) {
      pending = enemyBaseLow[Difficulty] +
                (byte)randBelow((byte)lowIntelEnemies[Difficulty] + 1,0);
      while (pending != '\0') {
        pending = pending - 1;
        ovc30_textDivideError((byte)ovc30_randomInBand(0),1,1,0x19,0,0);
      }
      pending = enemyBaseMed[Difficulty] +
                (byte)randBelow((byte)lowIntelEnemies[Difficulty] + 1,0);
      while (pending != '\0') {
        pending = pending - 1;
        ovc30_textDivideError((byte)ovc30_randomInBand(1),1,1,0x19,0,0);
      }
      pending = enemyBaseHigh[Difficulty] +
                (byte)randBelow((byte)highIntelEnemies[Difficulty] + 1,0);
      while (pending != '\0') {
        pending = pending - 1;
        ovc30_textDivideError((byte)ovc30_randomInBand(2),1,1,0,0,0);
      }
    }
    else {
      pending = enemyBaseWave[Difficulty];
      while (pending != '\0') {
        pending = pending - 1;
        ovc30_textDivideError((byte)ovc30_randomInBand(3),1,1,0,0,0);
      }
      if (1 < Difficulty) {
        ovc30_textDivideError((byte)ovc30_randomInBand(4),1,1,0,0,0);
      }
      if ((flags & 1) != 0) {
        uiNotify((char far *)(char *)(dgroupStrings_5DF8 + 0x0),0xa000,0);
        inputUpdate((ulong)((uint)MessageDelay * 2 + 0x36));
      }
      line = ((stsprintf_far_t *)ovr_stsprintf)
                 (msg,(char far *)(char *)(dgroupStrings_5DF8 + 0x17),PlayerIndex + 1);
      uiNotify(line,0xa000,0);
      inputUpdate((ulong)((uint)MessageDelay * 2 + 0x36));
    }
    if ((flags & 2) == 0) {
      constr_redrawBattleView();
    }
  }
  return;
}



/* 619c:025d */

/* [R4] calls ovr_randBelow */

uint16_t __cdecl16far ovc30_randomInBand(byte band)

{
  uint16_t packed;
  uint16_t randVal;
  uint8_t bandMax;
  byte bandMaxCopy [2];      /* a copy of LevelBandMax's first two bytes */
  uint8_t bandMin;
  byte bandMinCopy [2];      /* a copy of LevelBandMin's first two bytes */
  
  memcpy(&bandMinCopy, &((*(uint16_t *)((uint8_t *)&(LevelBandMin) + 2))), 2);
  bandMin = (*(uint16_t *)((uint8_t *)&(LevelBandMin)));
  memcpy(&bandMaxCopy, &((*(uint16_t *)((uint8_t *)&(LevelBandMax) + 2))), 2);
  bandMax = (*(uint16_t *)((uint8_t *)&(LevelBandMax)));
  if (band == 4) {
    packed = CONCAT11(SUB21((*(uint16_t *)((uint8_t *)&(LevelBandMax) + 2)),1),0x29);
  }
  else {
    do {
      do {
        randVal = randBelow(0x2a,0);
      } while ((char)randVal == ')');
    } while (((AgntGs[(randVal & 0xff)].ai == '\0') ||
             (*(byte near *)((int)&worldMenuLabels[0xc].seg + (randVal & 0xff) * 0x95) < (&bandMin)[band]))
            || ((&bandMax)[band] < *(byte near *)((int)&worldMenuLabels[0xc].seg + (randVal & 0xff) * 0x95)
               ));
    packed = CONCAT11((char)((uint)(&bandMax + band) >> 8),(char)randVal);
  }
  return packed;
}



/* 619c:031d */

/* [R7] body shape: compute */

undefined1 __cdecl16far ovc30_compute1(byte level)

{
  undefined1 waveKind;      /* 0, 1 or 2, which wave band to draw */
  
  if (level < 5) {
    waveKind = 0;
  }
  else if (level < 9) {
    waveKind = 1;
  }
  else {
    waveKind = 2;
  }
  return waveKind;
}



/* 619c:0339 */
uint __cdecl16far ovc30_createLeader(byte gindex,uint16_t x,uint16_t y)

{
  uint16_t labelWord;
  uint newIdx;
  uint16_t genderRoll;
  far_t far *ringText;
  uint dxSeg;             /* the segment the image holds in DX at entry */
  byte partyIndex;
  uint count;
  char_sheet_t *sheet;
  uint sheetSeg;
  
  count = 0;
  while ((count < GLeaderCount && ((GLeaderSheets[count])->statMask != '\0'))) {
    count = count + 1;
  }
  if (count < GLeaderCount) {
    sheetSeg = ((uint16_t *)(count * 4))[1];
    sheet = (char_sheet_t *)*(uint16_t *)(count * 4);
  }
  else {
    if (0x4f < GLeaderCount) {
                    /* WARNING: Subroutine does not return */
      stExit(0x21);
    }
    if (!GameRunning) {
      fmFreeAudio(1);
    }
    sheet = stshAlloc(0xae);
    count = (uint)GLeaderCount;
    newIdx = (uint)GLeaderCount;
    ((uint16_t *)(newIdx * 4))[1] = dxSeg;
    *(uint16_t *)(newIdx * 4) = (uint16_t)sheet;   /* hand fix: store of the far pointer's offset half */
    GLeaderCount = GLeaderCount + 1;
    sheetSeg = dxSeg;
  }
  _fmemset(MK_FP(sheetSeg, (uint16_t)sheet), 0, 0xae);
  partyIndex = (byte)count;
  labelWord = *(uint16_t near *)((int)&worldMenuLabels[1].ofs + 1 + (uint)gindex * 0x95);
  strcpy((char *)CONCAT22(sheetSeg,sheet),
         (char *)CONCAT13((char)((uint)labelWord >> 8),
                          CONCAT12((char)labelWord,
                                   *(uint16_t near *)((int)&worldMenuLabels[0].seg + 1 + (uint)gindex * 0x95))));
  sheet->active = 1;
  sheet->x = x;
  sheet->y = y;
  sheet->classStr = gindex;
  sheet->cls = 0xff;
  sheet->race = 3;
  genderRoll = randBelow(1,0);
  sheet->gender = (byte)genderRoll;
  manage_rollStats(sheet,(char)sheetSeg);
  if (*(char near *)((int)&worldMenuLabels[0xc].seg + (uint)gindex * 0x95) != -1) {
    sheet->stats[1] = *(byte near *)((int)&worldMenuLabels[0xc].seg + (uint)gindex * 0x95);
  }
  if ((AgntGs[(uint)gindex].flags3 & 0x800) != 0) {
    sheet->stats[4] = 0x12;
  }
  sheet->faction = AgntGs[(uint)gindex].ai;
  sheet->alignment = *(byte *)((int)(far_t far *)(worldMenuLabels + 9) + (uint)gindex * 0x95);
  sheet->hp[0] = AgntGs[(uint)gindex].strength;
  sheet->hp[1] = sheet->hp[0];
  sheet->statMask = sheet->statMask | 0x16;
  sheet->spyReports = 0x1;
  *(uint16_t *)((int)&sheet->gold + 2) = 0;
  *(uint16_t *)&sheet->gold = 100;
  sheet->partySlot = 0xff;
  ringText = ovc22_textRingProt(partyIndex);
  return CONCAT11((char)((uint)ringText >> 8),partyIndex);
}


/* 619c:05a5 */

/* [R2] string "Divide error\r\n" */

byte __cdecl16far ovc30_textDivideError(byte gindex,int frames,char mode,byte percent,uint16_t arg5,uint16_t arg6)

{
  byte *flagsByte;
  uint32_t sheet;
  bool rejected;
  bool inArena;
  int baseDist;
  int scanIdx;
  int twiceFactor;
  uint16_t yRoll;
  uint dx;
  uint mapOk;
  uint newLeader;
  uint dy;
  uint factor;
  uint16_t spawnX;
  uint16_t roll;
  uint dxSign;
  uint dySign;
  byte retries;
  byte leaderIndex;
  int maxDist;
  uint16_t spawnY;
  int maxBound;
  int minBound;
  int tries;
  int count;
  
  tries = 1;
  leaderIndex = 0xff;
  baseDist = ovc25_compute1(gindex);
  maxDist = baseDist * 3 + 0xf;
  if (0x31 < maxDist) {
    maxDist = 0x32;
  }
  do {
    if (frames == 0) {
      return leaderIndex;
    }
    if (mode == '\x02') {
      spawnY = demoCenterY;
      mode = '\x01';
      spawnX = demoCenterX;
    }
    else if (mode == '\0') {
      minBound = demoCenterX + tries * -8;
      maxBound = demoCenterX + tries * 8;
      if (minBound < 8) {
        minBound = 8;
      }
      if (0x8c < maxBound) {
        maxBound = 0x8c;
      }
      spawnX = randBelow((maxBound - minBound) + 1,0);
      spawnX = (spawnX & 0xff) + minBound & 0xfffc;
      minBound = demoCenterY + tries * -4;
      maxBound = demoCenterY + tries * 4;
      if (minBound < 8) {
        minBound = 8;
      }
      if (0x34 < maxBound) {
        maxBound = 0x34;
      }
      yRoll = randBelow((maxBound - minBound) + 1,0);
      spawnY = (yRoll & 0xff) + minBound;
    }
    else {
      retries = 0;
      do {
        rejected = false;
        spawnX = randBelow(0x8c,0);
        spawnX = (spawnX & 0xff) + 4 & 0xfffc;
        spawnY = randBelow(0x3a,0);
        spawnY = spawnY & 0xff;
        for (scanIdx = 0; scanIdx < (int)(uint)GLeaderCount; scanIdx = scanIdx + 1) {
          if ((((GLeaderSheets[scanIdx])->active != '\0') &&
              (*((char far *)GLeaderSheets[scanIdx] + 0x3f) != '\0')) &&
             (dx = (GLeaderSheets[scanIdx])->x - spawnX,
             dxSign = (int)dx >> 0xf,
             dy = (GLeaderSheets[scanIdx])->y - spawnY,
             dySign = (int)dy >> 0xf,
             (int)((int)((dx ^ dxSign) - dxSign) / 2 + ((dy ^ dySign) - dySign)) < 10)) {
            rejected = true;
            retries = retries + 1;
            break;
          }
          if ((((GLeaderSheets[scanIdx])->active != '\0') &&
              (*((char far *)GLeaderSheets[scanIdx] + 0x3f) == '\0')) &&
             (dx = (GLeaderSheets[scanIdx])->x - spawnX,
             dxSign = (int)dx >> 0xf,
             dy = (GLeaderSheets[scanIdx])->y - spawnY,
             dySign = (int)dy >> 0xf,
             (int)((int)((dx ^ dxSign) - dxSign) / 2 + ((dy ^ dySign) - dySign)) < maxDist)) {
            rejected = true;
            retries = retries + 1;
            break;
          }
        }
      } while ((rejected) && (retries < 100));
    }
    mapOk = constr_checkPlacement(spawnX - 1,spawnY,0);
    if ((((char)mapOk == '\0') ||
        (mapOk = constr_checkPlacement(spawnX,spawnY,0), (char)mapOk == '\0')) ||
       (inArena = ovc18_textArena(spawnX,spawnY), inArena)) {
      tries = tries + 1;
      if (500 < tries) {
        return leaderIndex;
      }
    }
    else {
      newLeader = ovc30_createLeader(gindex,spawnX,spawnY);
      leaderIndex = (byte)newLeader;
      if (1 < PlayerIndex) {
        sheet = *(uint32_t *)((newLeader & 0xff) << 2);
        flagsByte = (byte *)((int)sheet + 0x5d);
        *flagsByte = *flagsByte | 0x10;
      }
      if ((AgntGs[(uint)gindex].flags3 & 0x800) == 0) {
        if (PlayerIndex < 2) {
          sheet = *(uint32_t *)((newLeader & 0xff) << 2);
          ovc15_spawnEntity(spawnX,spawnY,spawnX,spawnY,gindex,*(uint8_t *)((int)sheet + 0xa4),leaderIndex,0,0,0,0)
          ;
        }
        else {
          for (count = 0; factor = ovc30_difficultyFactor(), count < (int)(factor & 0xff);
              count = count + 1) {
            ovc15_spawnEntity(spawnX,spawnY,spawnX,spawnY,gindex,0xa,leaderIndex,0,0,0,0);
          }
        }
      }
      else {
        ovc15_spawnEntity(spawnX,spawnY,spawnX,spawnY,gindex,0x1,leaderIndex,0,0,0,0);
        for (count = 0; factor = ovc30_difficultyFactor(), twiceFactor = (factor & 0xff) * 2,
            twiceFactor - count != 0 && count <= twiceFactor; count = count + 1) {
          ovc18_textTypeLen(leaderIndex,spawnX,spawnY,0x2,0,0);
        }
      }
      if ((AgntGs[(uint)gindex].flags3 & 0x1000) != 0) {
        ovc30_ditherUnitCells(spawnX,spawnY,0);
      }
      sheet = *(uint32_t *)((newLeader & 0xff) << 2);
      *(undefined1 *)((int)sheet + 0x5a) = 0;
      ((short (*) [148] [60])GUnitGrid)[-1][spawnX + 0x93][spawnY] =
           (uint)*(byte *)((int)(far_t *)(worldMenuLabels + 0xb) + (uint)gindex * 0x95);
      ovc23_placeBuilding(spawnX - 1,spawnY,
                 *(byte *)(((short (*) [148] [60])GUnitGrid)[-1][spawnX + 0x93] + spawnY),leaderIndex
                );
      ovc23_placeBuilding(spawnX,spawnY,0,leaderIndex);
      (*(short (*) [148] [60])GUnitGrid)[spawnX][spawnY] = 0;
      frames = frames + -1;
      demoCenterY = spawnY;
      demoCenterX = spawnX;
      roll = randBelow(100,0);
      mode = (byte)roll < percent;
      tries = 0;
    }
  } while( true );
}



/* 619c:0a5e */

/* [R4] calls ovr_randBelow */

void __cdecl16far ovc30_ditherUnitCells(int centerX,int centerY,uint16_t arg3)

{
  uint16_t randPick;
  uint cellRes;             /* ovr_ovc45_compute4's verdict */
  int dy;                   /* -8 .. 8, the column offset */
  int dx;                   /* -0xc .. 0xc, the row offset */
  
  for (dx = -0xc; dx < 0xd; dx = dx + 1) {
    for (dy = -8; dy < 9; dy = dy + 1) {
      randPick = randBelow(2,0);
      if ((randPick & 0xff) == 0) {
        cellRes = ovc45_compute4(centerX + dx,centerY + dy,0);
        if ((char)cellRes != '\0') {
          randPick = randBelow(9,0);
          (*(short (*) [148] [60])GUnitGrid)[centerX + dx][centerY + dy] =
               (randPick & 0xff) + 0xef;
        }
      }
    }
  }
  return;
}


