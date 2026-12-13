/*
 * ovc35_bldng.c - recovered from STRONG.EXE
 * memory block: OVC35_bldng.c
 * range: 676c:0000 - 676c:064f
 * functions: 7
 */
#include "recovered.h"


/* 676c:0000 */

/* Returns the class byte of a party sheet (0 when unset). */

int __cdecl16far bldng_getClass(byte partyIndex)

{
  uint32_t sheetPtr;         /* the leader sheet's address */
  int retVal;               /* the value the function returns */
  
  if (*((char far *)GLeaderSheets[partyIndex] + 0x2f) == -1) {
    retVal = (uint)(partyIndex >> 6) << 8;
  }
  else {
    sheetPtr = (uint32_t)GLeaderSheets[partyIndex];
    retVal = CONCAT11((char)(((uint)partyIndex << 2) >> 8),*(undefined1 *)((int)sheetPtr + 0x2f));
  }
  return retVal;
}



/* 676c:003d */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R2] string "arena" */

bool __cdecl16far bldng_textArena(byte bldType,char partyIndex)

{
  /* Re-derived: may this building type be placed for `partyIndex`?  flags3 == 1 allows it
     outright; with bit 0x80 clear it is allowed when an entity of that party already reaches
     (flags3 & 0x7f); otherwise the party's first leader must exist and its titleIndex must reach
     (flags3 & 0x7f), and a hospital (unitType 0x12) additionally needs fewer than 5 existing
     hospitals and titleIndex >= count + 4. */
  byte reqLevel;
  bool allowed;
  byte leaderIndex;
  byte hospitalCount;
  uint entityIndex;
  uint recIndex;

  reqLevel = BuildingTypes[bldType].flags3;
  if (reqLevel == 1) {
    return true;
  }
  reqLevel = reqLevel & 0x7f;
  if ((BuildingTypes[bldType].flags3 & 0x80) == 0) {
    for (entityIndex = 0; entityIndex < (int)(uint)EntityCount;
         entityIndex = entityIndex + 1) {
      if ((AGNT_FIELD(&(Entities)[entityIndex], base.entity, 3) == partyIndex) &&
         (reqLevel <= (Entities)[entityIndex].base.level)) {
        return true;
      }
    }
    return false;
  }
  leaderIndex = manage_findFirstLeader();
  if (leaderIndex == 0xff) {
    return false;
  }
  if ((GLeaderSheets[leaderIndex])->titleIndex < reqLevel) {
    return false;
  }
  if (BuildingTypes[bldType].unitType != '\x12') {
    return true;
  }
  hospitalCount = ListCount;
  for (recIndex = 0; recIndex < (int)(uint)GRecordCount; recIndex = recIndex + 1) {
    if (BuildingTypes[GRecords[recIndex].reserved08].unitType == '\x12') {
      hospitalCount = hospitalCount + 1;
    }
  }
  if (5 <= hospitalCount) {
    return false;
  }
  if ((uint)(GLeaderSheets[leaderIndex])->titleIndex < hospitalCount + 4) {
    return false;
  }
  return true;
}



/* 676c:01b0 */
void __cdecl16far
bldng_buildMenuEntries(uint32_t bldTypes,far_t entries,int count,uint8_t partyIndex)

{
  /* 676c:01b0, re-derived.  Selection sort of the bldTypes uint16 array (and the
     parallel entries array) by BuildingTypes[usesGStrangeTable(bldTypes[i])].word at
     +0x125 ascending; then each entry's first byte is set to 0x40 when the party can
     afford it and 0x25 otherwise.  bldTypesOfs / entries.ofs are loop invariants and are
     hoisted out of the loops; the two dead segment copies and the
     constant-pointer comparison helper are gone. */
  int bldTypesOfs;
  uint tableIdx;
  uint sortKey;
  uint minKey;
  uint available;
  int i;
  int j;
  uint16_t swapTypes;
  far_t swapEntry;
  uint16_t *entryPair;
  uint16_t entryOfs;
  byte *entryPtr;

  bldTypesOfs = (int)bldTypes;
  for (i = 0; count + -1 > i; i = i + 1) {
    tableIdx = bldng_strangeChar(*(byte *)(bldTypesOfs + i * 2));
    minKey = BuildingTypes[(tableIdx & 0xff)].cost;
    for (j = i + 1; j < count; j = j + 1) {
      tableIdx = bldng_strangeChar(*(byte *)(bldTypesOfs + j * 2));
      sortKey = BuildingTypes[(tableIdx & 0xff)].cost;
      if (sortKey < minKey) {
        swapTypes = *(uint16_t *)(bldTypesOfs + j * 2);
        *(uint16_t *)(bldTypesOfs + j * 2) = *(uint16_t *)(bldTypesOfs + i * 2);
        *(uint16_t *)(bldTypesOfs + i * 2) = swapTypes;
        swapEntry = *(far_t *)(entries.ofs + j * 4);
        *(far_t *)(entries.ofs + j * 4) = *(far_t *)(entries.ofs + i * 4);
        *(far_t *)(entries.ofs + i * 4) = swapEntry;
        tableIdx = bldng_strangeChar(*(byte *)(bldTypesOfs + i * 2));
        minKey = BuildingTypes[(tableIdx & 0xff)].cost;
      }
    }
  }
  for (i = 0; i < count; i = i + 1) {
    tableIdx = bldng_strangeChar(*(byte *)(bldTypesOfs + i * 2));
    sortKey = BuildingTypes[(tableIdx & 0xff)].cost;
    entryPair = (uint16_t *)(entries.ofs + i * 4);
    entryOfs = *entryPair;
    entryPtr = (byte *)CONCAT22(entryPair[1],entryOfs);
    available = ovc45_compute3(partyIndex);
    if (((int)entryOfs < 0) || ((entryOfs == 0) && (available < sortKey))) {
setUnavailable:
      *entryPtr = 0x25;
    }
    else {
      tableIdx = bldng_strangeChar(*(byte *)(bldTypesOfs + i * 2));
      if (!bldng_textArena((byte)tableIdx,partyIndex)) goto setUnavailable;
      *entryPtr = 0x40;
    }
  }
}


/* 676c:0393 */

/* [R7] body shape: compute */

int __cdecl16far bldng_compute2(uint8_t buildType,char leader)

{
  byte leaderIdx;
  uint tableVal;
  int retVal;               /* the packed value every return path produces */
  byte extraout_AH;
  
  tableVal = bldng_strangeChar(buildType);
  /* 0x133 with a 0x27 stride is BuildingTypes[k].unitType (base 0x10e + 0x25). */
  if (BuildingTypes[tableVal & 0xff].unitType == '\x17') {
    leaderIdx = manage_findFirstLeader();
    if (leaderIdx == leader) {
      retVal = CONCAT11(extraout_AH,1);
    }
    else {
      retVal = (uint)extraout_AH << 8;
    }
  }
  else {
    retVal = CONCAT11((char)((uint)retVal >> 8),1);
  }
  return retVal;
}



/* 676c:03dd */
void bldng_selectBuildingType(byte partyIndex)

{
  undefined1 stk_fe0a;   /* stack slot fe0a */
  uint16_t tableOfs;
  far_t entries;
  far_t entries_00;
  far_t hint;
  uint typeVal;             /* bldng_strangeChar's result in the scan */
  uint classVal;            /* the leader's own class, after the scan */
  uint16_t allowed;         /* bldng_compute2's verdict for this building type */
  uint16_t widthWord;       /* (class * 0x27 + 0x10e), the building's name word */
  int recOfs;
  char *choiceText;         /* ovr_stsprintf's result */
  uint8_t *menuBase;        /* &menuEntries, the menu's far offset */
  uint16_t textSeg;         /* DX from ovr_stsprintf: the text's segment */
  uint16_t count;
  byte leaderIdx;          /* the leader whose buildings are being chosen */
  undefined1 widthLo;       /* the low byte of widthWord */
  uint8_t buildTypes;
  uint8_t menuEntries;
  uint16_t strangeEntries [97];  /* the far-pointer list built from GStrangeTable */
  char textBuf [200];       /* the formatted menu text */
  int buildIdx;             /* 7 .. 0x30, the building type scan */
  byte bitMask;
  
  bitMask = '\x01' << (AgntGs[(uint)(GLeaderSheets[leaderIdx])->classStr].shortName[3] & 0x1f);
  buildTypes = bldng_getClass(leaderIdx);
  buildTypes = buildTypes & 0xff;
  strangeEntries[0] = *(uint16_t near *)((int)&GStrangeTable[0x31].seg + buildTypes * 4);
  menuEntries = ((far_t far *)(GStrangeTable + 0x31) + buildTypes)->ofs;
  count = 1;
  buildIdx = 7;
  while( true ) {
    if (0x30 < buildIdx) break;
    typeVal = bldng_strangeChar((byte)buildIdx);
    if ((BuildingTypes[(typeVal & 0xff)].type & bitMask) != 0) {
      typeVal = bldng_strangeChar((byte)buildIdx);
      if ((uint8_t)((uint)BuildingTypes[typeVal & 0xff].halfWidth >> 8) == 0) {
        allowed = bldng_compute2((uint8_t)buildIdx,leaderIdx);
        if ((char)allowed != '\0') {
          *(int *)(&buildTypes + count * 2) = buildIdx;
          tableOfs = ((far_t far *)(GStrangeTable + 0x31) + buildIdx)->ofs;
          strangeEntries[count * 2] = *(uint16_t near *)((int)&GStrangeTable[0x31].seg + buildIdx * 4);
          *(uint16_t *)(&menuEntries + count * 4) = tableOfs;
          count = count + 1;
        }
      }
    }
    buildIdx = buildIdx + 1;
  }
  entries_00.seg = (uint16_t)_SS;
  entries_00.ofs = (uint16_t)&menuEntries;
  bldng_buildMenuEntries
            ((uint32_t)CONCAT22(_SS,&buildTypes),entries_00,count,leaderIdx);
  classVal = bldng_strangeChar
                    ((GLeaderSheets[leaderIdx])->buildType[0]);
  recOfs = (classVal & 0xff) * 0x27;
  widthWord = *(uint16_t *)(recOfs + 0x10e);
  widthLo = (undefined1)widthWord;
  choiceText = stsprintf(textBuf,(char *)CONCAT22(0x690b,_SS),
                         (char *)CONCAT13((char)((uint)widthWord >> 8),CONCAT12(widthLo,0x2410)),widthLo,
                         (char)*(uint16_t *)(recOfs + 0x110));
  asm { mov textSeg,dx };
  menuBase = &menuEntries;
  entries.seg = (uint16_t)_SS;
  entries.ofs = (uint16_t)menuBase;
  (*(uint8_t *)((uint8_t *)&(hint.seg))) = (char)textSeg;
  hint.ofs = (uint16_t)choiceText;
  (*(uint8_t *)((uint8_t *)&(hint.seg) + 1)) = (char)((uint)textSeg >> 8);
  ovc28_compute2(entries,count,hint,(char)choiceText,0);
  if ((char)menuBase != '\0') {
    (GLeaderSheets[leaderIdx])->buildType[0] =
         (&stk_fe0a)[((uint)menuBase & 0xff) * 2];
  }
  return;
}


/* 676c:05ac */

/* [R6] touches GStrangeTable */

uint16_t __cdecl16far bldng_strangeChar(byte typeIndex)

{
  return CONCAT11((char)((uint)typeIndex * 4 >> 8),
                  *(undefined1 *)(((far_t *)GStrangeTable)[typeIndex].ofs + 1));
}



/* 676c:05c3 */
uint16_t __cdecl16far bldng_randomStrangeChar(byte typeIndex)

{
  uint16_t randVal;
  int tableOfs;
  
  randVal = randBelow((uint)*(byte *)MK_FP(((far_t far *)GStrangeTable)[typeIndex].seg,((far_t far *)GStrangeTable)[typeIndex].ofs),0)   /* hand fix: the entry is a far pointer, not a far_t value */;
  tableOfs = (randVal & 0xff) + ((far_t far *)GStrangeTable + typeIndex)->ofs;
  return CONCAT11((char)((uint)tableOfs >> 8),*(undefined1 *)(tableOfs + 1));
}

