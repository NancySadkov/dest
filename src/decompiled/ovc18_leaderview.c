/*
 * ovc18_leaderview.c - recovered from STRONG.EXE
 * memory block: OVC18_leaderview.c
 * range: 48ac:0000 - 48ac:150f
 * functions: 9
 */
#include "recovered.h"


/* 48ac:0000 */

/* Blits the trianglsCut4 graphic to the screen and sets its loaded flag. */

void __cdecl16far ovc18_blitTriangles(void)

{
  far_t gfx;
  
  gfx.seg = trianglsCut4Seg;
  gfx.ofs = trianglsCut4Ofs;
  blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c306)),0);
  trianglesShown = 1;
  return;
}



/* 48ac:0027 */

/* Blits the nwpanel1Cut4 panel to the screen when GameRunning is clear. */

void __cdecl16far ovc18_blitPanelIfNotRunning(void)

{
  far_t gfx;
  
  if (!GameRunning) {
    gfx.seg = nwpanel1Cut4Seg;
    gfx.ofs = nwpanel1Cut4Ofs;
    blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c306)),0);
  }
  return;
}



/* 48ac:0051 */

/* Shows the "View %s." description and graphics for the leader standing on the cursor cell. */

void __cdecl16far ovc18_showLeaderView(void)

{
  bool arenaReady;
  char *msg;
  uint placeResult;
  char *nameOfs;
  int leaderIdx;
  uint8_t partyCounts;
  char *savedNameOfs;
  uint16_t nameSeg;
  
  trianglesShown = 0;
  if ((MsgShown != '\0') || (GameRunning)) {
    MsgShown = '\0';
  }
  else {
    _fmemset(MK_FP(_SS, &savedNameOfs), 0, 2);
    for (leaderIdx = 0; leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
      if ((((GLeaderSheets[leaderIdx])->active != '\0') &&
          ((&partyCounts)[*((uint8_t far *)GLeaderSheets[leaderIdx] + 0x3f)] =
                (&partyCounts)[*((uint8_t far *)GLeaderSheets[leaderIdx] + 0x3f)] + 0x1,
          (GLeaderSheets[leaderIdx])->x == GfxRndSeed)) &&
         ((GLeaderSheets[leaderIdx])->y == GfxRndSeed2)) {
        arenaReady = draw_textArena();
        if (!arenaReady) {
          return;
        }
        nameSeg = (uint16_t)SEG_OF(GLeaderSheets[leaderIdx]);
        nameOfs = (char *)far_ofs_u32(GLeaderSheets[leaderIdx]);
        savedNameOfs = nameOfs;
        if (GameRunning == false) {
          msg = fmVsprintf((char *)(dgroupStrings_45C5 + 0x0),(char *)CONCAT22(nameSeg,nameOfs));
          say(msg,nameOfs);
        }
        ovc18_blitTriangles();
        return;
      }
    }
    if (PartyCount != 0) {
      nameSeg = (uint16_t)SEG_OF(GLeaderSheets[PartyCount - 1]);
      nameOfs = (char *)far_ofs_u32(GLeaderSheets[PartyCount - 1]);
      savedNameOfs = nameOfs;
      placeResult = ovc18_canPlaceUnit();
      if ((char)placeResult == '\0') {
        msg = fmVsprintf((char *)(dgroupStrings_45C5 + 0x13),(char *)CONCAT22(nameSeg,savedNameOfs));
        say(msg,nameOfs);
      }
      else {
        msg = fmVsprintf((char *)(dgroupStrings_45C5 + 0x9),(char *)CONCAT22(nameSeg,savedNameOfs));
        say(msg,nameOfs);
      }
      trianglesShown = 1;
      ovc18_blitTriangles();
      return;
    }
    if (CurPartySlot < PartySize) {
      if (GameRunning == false) {
        if (CurPartySlot == 0) {
          say((char *)(char *)(dgroupStrings_45C5 + 0x2B),0x2410);
        }
        else {
          say((char *)(char *)(dgroupStrings_45C5 + 0x45),0x2410);
        }
      }
      trianglesShown = 1;
      ovc18_blitTriangles();
      return;
    }
  }
  ovc18_blitPanelIfNotRunning();
  return;
}



/* 48ac:0251 */
uint8_t * __cdecl16far
ovc18_spawnClassAgent
          (uint16_t x,uint16_t y,uint16_t destX,uint16_t destY,uint8_t classStr,uint8_t partyIndex,
          uint16_t mode)

{
  uint8_t sprite;
  uint8_t leaderClass;

  leaderClass = (GLeaderSheets[partyIndex])->classStr;
  if ((AgntGs[(uint)leaderClass].flags3 & 0x800) != 0) {
    /* random sprite index; 0x13/0x19/6/0x1a as the image's five-entry jump table stores them */
    switch ((uint16_t)(randBelow(5,0) & 0xff)) {
    case 0:
      sprite = 0x13;
      break;
    case 1:
      sprite = 0x19;
      break;
    case 2:
      sprite = 6;
      break;
    default:
      sprite = 0x1a;
      break;
    }
  }
  else if ((byte)classStr < 6) {
    sprite = 6;
  }
  else if ((byte)classStr < 0xb) {
    sprite = 0x19;
  }
  else {
    sprite = 0x13;
  }
  if ((byte)mode == 2) {
    return (uint8_t *)
           ovc15_spawnEntity(x,y,destX,destY,sprite,0xa,partyIndex);
  }
  return (uint8_t *)
         ovc15_spawnEntity(x,y,destX,destY,sprite,
                    *(uint8_t *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0xa4),partyIndex);
}


/* 48ac:0382 */

/* Places the leader's figure: one of seven fixed sprite indices by class, two coin flips for
   class 0, the class's own animation index for 0xff, and then a spawnClassAgent pass when the
   class record's flags2 bit 0x8000 is set.  Re-derived from the image; the former body held
   another function's text-drawing code (see doc/step6_entry.md). */

char * __cdecl16far
ovc18_textTypeLen
          (uint8_t partyIndex,uint16_t destX,uint16_t destY,uint8_t mode)

{
  uint8_t classStr;
  uint16_t sheetX;
  uint16_t sheetY;
  char_sheet_t far *sheet;

  sheet = GLeaderSheets[partyIndex];
  sheetX = sheet->x;
  sheetY = sheet->y;
  switch (sheet->cls) {
  case 0:
    if ((randBelow(2,0) & 0xff) == 0) {
      ovc15_spawnEntity(sheetX,sheetY,destX,destY,0,1,partyIndex);
      if ((randBelow(2,0) & 0xff) == 0) {
        ovc15_spawnEntity(sheetX,sheetY,destX,destY,5,1,partyIndex);
      }
    }
    else {
      ovc15_spawnEntity(sheetX,sheetY,destX,destY,5,1,partyIndex);
      if ((randBelow(2,0) & 0xff) == 0) {
        ovc15_spawnEntity(sheetX,sheetY,destX,destY,0,1,partyIndex);
      }
    }
    break;
  case 1:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,1,1,partyIndex);
    break;
  case 2:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,2,1,partyIndex);
    break;
  case 3:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,3,1,partyIndex);
    break;
  case 4:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,0xa,1,partyIndex);
    break;
  case 5:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,8,1,partyIndex);
    break;
  case 6:
    ovc15_spawnEntity(sheetX,sheetY,destX,destY,0xb,1,partyIndex);
    break;
  case 0xff:
    classStr = sheet->classStr;
    if ((AgntGs[(uint)classStr].flags3 & 0x800) == 0) {
      ovc15_spawnEntity(sheetX,sheetY,destX,destY,sheet->classStr,1,partyIndex);
    }
    break;
  }
  classStr = sheet->classStr;
  if ((AgntGs[(uint)classStr].flags2 & 0x8000) != 0) {
    return (char *)
           ovc18_spawnClassAgent(sheetX,sheetY,destX,destY,1,partyIndex,mode);
  }
  return (char *)0x0;
}


/* 48ac:05f2 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Checks a fortress site and reports the matching rejection message. */

void __cdecl16far ovc18_checkFortressPlacement(char strongholdKind)

{
  undefined1 stk_ffea;   /* stack slot ffea */
  undefined1 stk_ffec;   /* stack slot ffec */
  uint32_t lastPartyPtr;
  far_t dst;
  bool arenaDrawn;
  uint entXAligned;         /* alignUp4(Entities[i].base.x) */
  uint cursorAligned;       /* alignUp4(GfxRndSeed), compared with it */
  uint dyVal;               /* the leader's y minus the cursor y */
  char *textPtr;
  undefined1 *bufPtr;
  uint entSign;
  uint dySign;              /* sign(dyVal), for the absolute value */
  uint entityIndex;
  int leaderIndex;
  uint16_t diArg;           /* the value the image leaves in DI */
  undefined1 xLo;
  undefined1 xHi;
  char partyIndex;
  undefined1 rectCopy [13];  /* the copied rectangle */
  uint8_t scratchByte;      /* a one-byte scratch the callees are given by address */
  uint foundIdx;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)rectCopy;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)((uint)_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241045b9))).ofs, (12));
  for (entityIndex = 0; partyIndex = (char)diArg, entityIndex < EntityCount; entityIndex = entityIndex + 1) {
    if (AgntGs[(uint)(Entities)[entityIndex].base.gindex].ai != '\0') {
      entXAligned = alignUp4((Entities)[entityIndex].base.x);
      xLo = (undefined1)entXAligned;
      xHi = (undefined1)(entXAligned >> 8);
      cursorAligned = alignUp4(GfxRndSeed);
      if ((CONCAT11(xHi,xLo) == cursorAligned) &&
         ((Entities)[entityIndex].base.y == GfxRndSeed2)) {
        stats_openCastlePanel();
        say((char *)(char *)(dgroupStrings_45C5 + 0xC4),0x10);
        MsgShown = 1;
        return;
      }
    }
  }
  for (leaderIndex = 0; leaderIndex < (int)(uint)GLeaderCount; leaderIndex = leaderIndex + 1) {
    if ((((GLeaderSheets[leaderIndex])->active != '\0') &&
        ((GLeaderSheets[leaderIndex])->x == GfxRndSeed)) &&
       ((GLeaderSheets[leaderIndex])->y == GfxRndSeed2)) {
      stats_openCastlePanel();
      say((char *)(char *)(dgroupStrings_45C5 + 0xF3),0x10);
      MsgShown = 1;
      return;
    }
  }
  if (strongholdKind == '\x02') {
    entityIndex = constr_checkPlacement(GfxRndSeed - 2,GfxRndSeed2,(char)GfxRndSeed2);
    if ((((entityIndex & 0xff) == 0) ||
        (entityIndex = constr_checkPlacement(GfxRndSeed - 1,GfxRndSeed2,(char)GfxRndSeed2),
        (entityIndex & 0xff) == 0)) ||
       ((entityIndex = constr_checkPlacement(GfxRndSeed,GfxRndSeed2,(char)GfxRndSeed2),
        (entityIndex & 0xff) == 0 ||
        (entityIndex = constr_checkPlacement(GfxRndSeed + 1,GfxRndSeed2,(char)GfxRndSeed2),
        (entityIndex & 0xff) == 0)))) {
      stats_openCastlePanel();
      bufPtr = &stk_ffea;
      textPtr = fmVsprintf((char *)(dgroupStrings_45C5 + 0x117),
                              (char *)CONCAT13((char)((uint)*(uint16_t *)
                                                             (&stk_ffec +
                                                             (uint)placementStatus * 4) >> 8),
                                               CONCAT12((char)*(uint16_t *)
                                                               (&stk_ffec +
                                                               (uint)placementStatus * 4),
                                                        *(uint16_t *)
                                                         (bufPtr + (uint)placementStatus * 4))));
      say(textPtr,(char)bufPtr);
      MsgShown = 1;
      return;
    }
  }
  else {
    entityIndex = constr_checkPlacement(GfxRndSeed - 1,GfxRndSeed2,(char)GfxRndSeed2);
    if (((entityIndex & 0xff) == 0) ||
       (entityIndex = constr_checkPlacement(GfxRndSeed,GfxRndSeed2,(char)GfxRndSeed2),
       (entityIndex & 0xff) == 0)) {
      stats_openCastlePanel();
      bufPtr = &stk_ffea;
      textPtr = fmVsprintf((char *)(dgroupStrings_45C5 + 0x14E),
                              (char *)CONCAT13((char)((uint)*(uint16_t *)
                                                             (&stk_ffec +
                                                             (uint)placementStatus * 4) >> 8),
                                               CONCAT12((char)*(uint16_t *)
                                                               (&stk_ffec +
                                                               (uint)placementStatus * 4),
                                                        *(uint16_t *)
                                                         (bufPtr + (uint)placementStatus * 4))));
      say(textPtr,(char)bufPtr);
      MsgShown = 1;
      return;
    }
  }
  arenaDrawn = draw_textArena();
  if (arenaDrawn) {
    if (1 < CurPartySlot) {
      foundIdx = 0xffff;
      for (leaderIndex = 0; leaderIndex < (int)(uint)GLeaderCount; leaderIndex = leaderIndex + 1) {
        if ((((GLeaderSheets[leaderIndex])->active != '\0') &&
            (*((char far *)GLeaderSheets[leaderIndex] + 0x3f) == '\0')) &&
           (entityIndex = (GLeaderSheets[leaderIndex])->x - GfxRndSeed,
           entSign = (int)entityIndex >> 0xf,
           dyVal = (GLeaderSheets[leaderIndex])->y - GfxRndSeed2,
           dySign = (int)dyVal >> 0xf, entityIndex = ((entityIndex ^ entSign) - entSign) + ((dyVal ^ dySign) - dySign),
           entityIndex < foundIdx)) {
          foundIdx = entityIndex;
        }
      }
      if (0x1e < foundIdx) {
        stats_openCastlePanel();
        say((char *)(char *)(dgroupStrings_45C5 + 0x16F),0x10);
        MsgShown = 1;
        return;
      }
    }
    lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
    *(uint16_t *)((int)lastPartyPtr + 0x39) = GfxRndSeed;
    lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
    *(uint16_t *)((int)lastPartyPtr + 0x3b) = GfxRndSeed2;
    lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
    *(undefined1 *)((int)lastPartyPtr + 0x3d) = 1;
    lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
    *(char *)((int)lastPartyPtr + 0x89) = CurPartySlot - 1;
    if (strongholdKind == '\x02') {
      lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
      *(undefined1 *)((int)lastPartyPtr + 0x5a) = 1;
      createConstructionRecordFar(0x89,GfxRndSeed - 2,GfxRndSeed2,(uint8_t *)CONCAT22(_SS,&scratchByte),
                 PartyCount - 1,partyIndex,(char)GfxRndSeed2,(char)&scratchByte,PartyCount - 1);
      ovc18_textTypeLen(PartyCount - 1,GfxRndSeed,GfxRndSeed2,0x0);
      ovc22_spawnLeaderUnit(PartyCount - 1,(uint16_t)&scratchByte);
    }
    else {
      lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
      *(char *)((int)lastPartyPtr + 0x5a) = strongholdKind;
      lastPartyPtr = *(uint32_t *)((uint)PartyCount * 4 + -4);
      createConstructionRecordFar(*(byte *)((int)(far_t *)(worldMenuLabels + 0xb) +
                          (uint)*(byte *)((int)lastPartyPtr + 0x3e) * 0x95),GfxRndSeed - 1,GfxRndSeed2,
                 (uint8_t *)CONCAT22(_SS,&scratchByte),PartyCount - 1,partyIndex,(char)GfxRndSeed2
                 ,(char)&scratchByte,PartyCount - 1);
      ovc18_textTypeLen(PartyCount - 1,GfxRndSeed,GfxRndSeed2,0x0);
    }
    if (2 < Difficulty) {
      ovc22_spawnLeaderUnit(PartyCount - 1,(uint16_t)&scratchByte);
    }
    ovc22_textRingProt(PartyCount - 1);
    PartyCount = 0;
    manage_mapPartySlots();
    stats_openCastlePanel();
    unit_markVisibility();
    say((char *)0x286cd,0x10);
    if (PlayerIndex == '\0') {
      ovc30_nextWave(2);
    }
  }
  else {
    stats_openCastlePanel();
    say((char *)(char *)(dgroupStrings_45C5 + 0x16F),0x10);
    MsgShown = 1;
  }
  return;
}



/* 48ac:0bf4 */

/* [R4] calls ovr_randBelow */

uint __cdecl16far ovc18_placeRandomUnit(int x,int y,byte bldType,byte unitType,uint16_t arg5,uint16_t arg6)

{
  uint16_t *flagCell;       /* &GMapFlags[y][x] */
  uint unitIdx;            /* (randDraw & 0xff) + 0xf8, the unit slot chosen */
  uint col;                /* the grid column scanned for the evicted unit */
  uint flagKind;           /* constr_placementQuality(x,y) */
  uint16_t randDraw;
  short (*unitGrid) [148] [60];  /* GUnitGrid, the unit grid being cleared */
  uint siArg;
  uint16_t segDead;        /* a SEG_OF hoist, stored and never read */
  uint row;                 /* the grid row scanned for the evicted unit */
  
  unitGrid = (short (*) [148] [60])GUnitGrid;
  segDead = (uint16_t)((ulong)GUnitGrid >> 0x10);
  if (bldType == 0) {
    if ((uint)(*unitGrid)[x][y] < 0xf8) {
      (*unitGrid)[x][y] = 0;
    }
    else {
      siArg = (*unitGrid)[x][y];
      (GUnits + siArg)->bldType = 0;
      (GUnits)[siArg].level = 8;
      (GUnits)[siArg].unitType = 0xff;
      (*(short (*) [148] [60])GUnitGrid)[x][y] = 0;
    }
    flagCell = (uint16_t *)((*(short (*) [60] [148])GMapFlags)[y] + x);
    *flagCell = *flagCell & 0x3fff;
  }
  else {
    if ((uint)(*unitGrid)[x][y] < 0xf8) {
      siArg = 0xf8;
      while ((siArg < GUnitCount && ((GUnits + siArg)->bldType != 0))) {
        siArg = siArg + 1;
      }
      if (GUnitCount <= siArg) {
        if (GUnitCount + 1 < 0x4b0) {
          GUnitCount = GUnitCount + 1;
        }
        else {
          randDraw = randBelow(0x3b8,0);
          unitIdx = (randDraw & 0xff) + 0xf8;
          siArg = unitIdx;
          do {
            if ((((*(uint *)((uint8_t *)&BuildingTypes[siArg] + 19) & 0xa0) != 0) ||
                (*(char *)((uint8_t *)&BuildingTypes[siArg] + 37) == '\0')) ||
               (*(char *)((uint8_t *)&BuildingTypes[siArg] + 37) == '\a')) break;
            siArg = siArg + 1;
            if (0x4af < siArg) {
              siArg = 0xf8;
            }
          } while (unitIdx != siArg);
          for (row = 0; row < 0x94; row = row + 1) {
            for (col = 0; col < 0x3c; col = col + 1) {
              segDead = (uint16_t)((ulong)GUnitGrid >> 0x10);
              if ((*(short (*) [148] [60])GUnitGrid)[row][col] == siArg) {
                (*(short (*) [148] [60])GUnitGrid)[row][col] = 0;
              }
            }
          }
        }
      }
    }
    else {
      siArg = (*unitGrid)[x][y];
    }
    (GUnits + siArg)->bldType = bldType;
    (GUnits)[siArg].level = 8;
    (GUnits)[siArg].unitType = unitType;
    (GUnits)[siArg].x = x;
    (GUnits)[siArg].y = y;
    (*(short (*) [148] [60])GUnitGrid)[x][y] = siArg;
    segDead = (uint16_t)((ulong)GMapFlags >> 0x10);
    (*(short (*) [60] [148])GMapFlags)[y][x] =
         (*(short (*) [60] [148])GMapFlags)[y][x] & 0x3fffU |
         (uint)BuildingTypes[bldType].flags << 0xe;
    if ((BuildingTypes[bldType].flags2 & 0x40) == 0) {
      (GUnits)[siArg].timer = 0;
    }
    else {
      flagKind = constr_placementQuality(x,y);
      if ((flagKind & 0xff) == 3) {
        randDraw = randBelow(0x28,0);
        (GUnits)[siArg].timer = (char)randDraw + 0x1e;
      }
      else if ((flagKind & 0xff) == 4) {
        randDraw = randBelow(0x50,0);
        (GUnits)[siArg].timer = (char)randDraw + 0x3c;
      }
      else {
        randDraw = randBelow(0x14,0);
        (GUnits)[siArg].timer = (char)randDraw + 0xf;
      }
    }
  }
  return siArg;
}



/* 48ac:1022 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R2] string "arena" */

bool __cdecl16far ovc18_textArena(uint16_t x,uint16_t y)

{
  uint xAligned;
  uint entX;
  uint entIdx;              /* 0 .. EntityCount, the entity being matched */
  
  xAligned = alignUp4(x);
  entIdx = 0;
  while( true ) {
    if (EntityCount <= entIdx) {
      return false;
    }
    entX = alignUp4((Entities)[entIdx].base.x);
    if ((entX == xAligned) && ((Entities)[entIdx].base.y == y)) break;
    entIdx = entIdx + 1;
  }
  return true;
}



/* 48ac:1092 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

byte __cdecl16far ovc18_canPlaceUnit(void)

{
  /* Re-derived: 1 when the cursor may place a unit - not on an entity, not on a leader, and the
     two cells to the left free; additionally the cells two-left and one-right when CurPartySlot
     is 1, and no active leader further than 0x1e away when it is above 1.  The exported
     `return <high byte> & 0xff00` in the leader branch was stale AH: ip 0x0110 is `mov al,0`. */
  bool inArena;
  bool blocked;
  uint entAlignedX;
  uint cursorAlignedX;
  uint dx;
  uint dxSign;
  uint dy;
  uint dySign;
  uint dist;
  uint bestDist;
  uint ok;
  int leaderIdx;

  inArena = draw_textArena();
  if (inArena == false) {
    return 0;
  }
  for (leaderIdx = 0; leaderIdx < (int)(uint)EntityCount; leaderIdx = leaderIdx + 1) {
    if (AgntGs[(uint)(Entities)[leaderIdx].base.gindex].ai != '\0') {
      entAlignedX = alignUp4((Entities)[leaderIdx].base.x);
      cursorAlignedX = alignUp4(GfxRndSeed);
      if ((entAlignedX == cursorAlignedX) &&
         ((uint)(Entities)[leaderIdx].base.y == (uint)GfxRndSeed2)) {
        return 0;
      }
    }
  }
  for (leaderIdx = 0; leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
    if (((GLeaderSheets[leaderIdx])->active != '\0') &&
       ((GLeaderSheets[leaderIdx])->x == GfxRndSeed) &&
       ((GLeaderSheets[leaderIdx])->y == GfxRndSeed2)) {
      return 0;
    }
  }
  ok = constr_checkPlacement(GfxRndSeed + -1,GfxRndSeed2,0);
  blocked = ((ok & 0xff) == 0);
  if (blocked == false) {
    ok = constr_checkPlacement(GfxRndSeed,GfxRndSeed2,0);
    blocked = ((ok & 0xff) == 0);
  }
  if (blocked) {
    return 0;
  }
  if (CurPartySlot == 1) {
    ok = constr_checkPlacement(GfxRndSeed + -2,GfxRndSeed2,0);
    blocked = ((ok & 0xff) == 0);
    if (blocked == false) {
      ok = constr_checkPlacement(GfxRndSeed + 1,GfxRndSeed2,0);
      blocked = ((ok & 0xff) == 0);
    }
    if (blocked) {
      return 0;
    }
  }
  if (1 < CurPartySlot) {
    bestDist = 0xffff;
    for (leaderIdx = 0; leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
      if (((GLeaderSheets[leaderIdx])->active != '\0') &&
         (*((char far *)GLeaderSheets[leaderIdx] + 0x3f) == '\0')) {
        dx = (GLeaderSheets[leaderIdx])->x - GfxRndSeed;
        dxSign = (int)dx >> 0xf;
        dy = (GLeaderSheets[leaderIdx])->y - GfxRndSeed2;
        dySign = (int)dy >> 0xf;
        dist = ((dx ^ dxSign) - dxSign) + ((dy ^ dySign) - dySign);
        if (dist < bestDist) {
          bestDist = dist;
        }
      }
    }
    if (0x1e < bestDist) {
      return 0;
    }
  }
  return 1;
}


