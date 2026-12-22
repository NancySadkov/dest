/*
 * advisor.c, overlay 39 - the advisor's report on the player's realm.
 * original: 690b:0000 - 690b:0bcf (4 functions)
 *
 * The advisor texts are the GTxtFiles text files: text1..text6 comment on the building under
 * the view centre, house1..5, hung1..5 and incom1..5 complain about housing, food and income
 * (1 = mild .. 5 = dire).  Each is a printf format taking the "lord"/"lady" form of address.
 */
#include "recovered.h"

#define TXT_FILES       34              /* entries of GTxtFiles / GTxtHandles */
#define TXT_TEXT1       8               /* text1.txt .. text6.txt: building remarks */
#define TXT_HOUSE0      13              /* + level 1..5: house1.txt .. house5.txt */
#define TXT_HUNG0       18              /* + level 1..5: hung1.txt .. hung5.txt */
#define TXT_INCOM0      23              /* + level 1..5: incom1.txt .. incom5.txt */
#define FIRST_FREE_UNIT 0xF8            /* GUnits[0 .. 0xF7] are the building-type templates */

/* 690b:0000 */

/* Load text file `fileId` and return a NUL-terminated copy of it on the heap (free it with
   stshFree).  The file's last byte is replaced by the NUL.  An invalid id gives "". */

char far *advisor_loadTextFile(unsigned char fileId)
{
  char far *src;
  char far *text;
  int32_t size;
  void far *data;

  if (fileId >= TXT_FILES) {
    text = stshAlloc(1);
    size = 1;
  } else {
    data = stshLoadGfx(GTxtHandles[fileId]);
    size = GTxtHandles[fileId]->sz;
    src = data;
    if (size == 0) {
      size++;
    }
    text = stshAlloc(size);
    memcpy(text, src, (uint16_t)size);
  }
  text[size - 1] = '\0';
  return text;
}


/* 690b:00d1 */

/* The form of address of the player: "lord", or "lady" for a female first leader. */
char far *advisor_lordOrLady(void)
{
  unsigned char leader;

  leader = manage_findFirstLeader();
  return (leader == 0xFF || !GLeaderSheets[leader]->gender) ? "lord" : "lady";
}


/* 690b:0111 */

/* The unit index of the building covering map cell (x, y): probes up to three cells to the
   left for a building whose type is wide enough to reach (x, y).  0 when there is none. */
int16_t advisor_findBuildingAt(int16_t x, int16_t y)
{
  unsigned char type;
  unsigned char back;

  for (back = 0; back < 4; back++) {
    type = land_getUnitType(x - back, y);
    if (type != 0 && back < BuildingTypes[type].size) {
      return land_getUnitIndex(x - back, y);
    }
  }
  return 0;
}


/* Load advisor text `fileId`, format it with the player's form of address and show it. */
#define ADVISE(fileId) {                                        \
    text = advisor_loadTextFile(fileId);                          \
    drawString(stsprintf(msg, text, advisor_lordOrLady()));       \
    stshFree(text);                                             \
  }

/* 690b:0180 */

/* The advisor's report for leader `partyIndex` (only for the player's own faction): first a
   remark on a building near the view centre, otherwise the worst of the food, housing and
   income complaints, or "all is well". */
void advisor_showAdvisorReport(unsigned char partyIndex)
{
  char far *text;
  uint16_t centreX;
  unsigned char bldType;
  unsigned char owner;
  unsigned char remark;
  unsigned char foodLevel;
  unsigned char incomeLevel;
  unsigned char housingLevel;
  unsigned char storedLevel;
  char msg[700];
  int16_t unitIndex;
  int16_t offset;

  if (partyIndex == 0xFF || GLeaderSheets[partyIndex]->faction != SIDE_PLAYER) {
    return;
  }

  centreX = alignUp4(GViewMapX);
  for (remark = 0; remark < 4; remark++) {
    for (offset = -2; offset <= 1; offset++) {
      if (bldrec_findRecordAt(centreX + offset, GViewMapY) != -1) {
        continue;               /* a construction site */
      }
      unitIndex = advisor_findBuildingAt(centreX + offset, GViewMapY);
      bldType = GUnits[unitIndex].bldType;
      owner = GUnits[unitIndex].owner;
      if (!remark && !PARTY_FACTION(owner) &&
          unitIndex >= FIRST_FREE_UNIT && GUnits[unitIndex].level < 8) {
        if (BuildingTypes[bldType].flags2 & BLDF2_FARM) {
          text = advisor_loadTextFile(TXT_TEXT1 + 1);
        } else {
          text = advisor_loadTextFile(TXT_TEXT1);
        }
        drawString(stsprintf(msg, text, advisor_lordOrLady()));
        stshFree(text);
        return;
      }
      if (remark == 1 && unitIndex < FIRST_FREE_UNIT && (BuildingTypes[bldType].flags2 & BLDF2_ROCK)) {
        ADVISE(TXT_TEXT1 + 2);
        return;
      }
      if (remark == 2 && unitIndex < FIRST_FREE_UNIT && (BuildingTypes[bldType].flags2 & BLDF2_TREE)) {
        ADVISE(TXT_TEXT1 + 3);
        return;
      }
      if (remark == 3 && land_cellFreeForBuilding(centreX + offset, GViewMapY) != 0) {
        ADVISE(TXT_TEXT1 + 4);
        return;
      }
      /* never reached: the loop stops after remark 3 */
      if (remark == 4 && unitIndex < FIRST_FREE_UNIT && (BuildingTypes[bldType].flags2 & BLDF2_SWAMP)) {
        ADVISE(TXT_TEXT1 + 5);
        return;
      }
    }
  }

  /* food production against the population */
  if (GLeaderSheets[partyIndex]->foodProd >=
      (uint16_t)(GLeaderSheets[partyIndex]->population * 3) / 2) {
    foodLevel = 0;
  } else if (GLeaderSheets[partyIndex]->foodProd >=
             GLeaderSheets[partyIndex]->population) {
    foodLevel = 1;
  } else if (GLeaderSheets[partyIndex]->foodProd >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 3) / 4) {
    foodLevel = 2;
  } else if (GLeaderSheets[partyIndex]->foodProd >=
             GLeaderSheets[partyIndex]->population / 2) {
    foodLevel = 3;
  } else if (GLeaderSheets[partyIndex]->foodProd >=
             GLeaderSheets[partyIndex]->population / 4) {
    foodLevel = 4;
  } else {
    foodLevel = 5;
  }

  /* food in store; a full store makes up for poor production */
  if (GLeaderSheets[partyIndex]->foodStored >=
      (uint16_t)(GLeaderSheets[partyIndex]->population * 40)) {
    storedLevel = 0;
  } else if (GLeaderSheets[partyIndex]->foodStored >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 20)) {
    storedLevel = 1;
  } else if (GLeaderSheets[partyIndex]->foodStored >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 60) / 4) {
    storedLevel = 2;
  } else if (GLeaderSheets[partyIndex]->foodStored >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 20) / 2) {
    storedLevel = 3;
  } else if (GLeaderSheets[partyIndex]->foodStored >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 20) / 4) {
    storedLevel = 4;
  } else {
    storedLevel = 5;
  }
  if (storedLevel < foodLevel) {
    foodLevel = storedLevel;
  }

  /* housing against the population */
  if (GLeaderSheets[partyIndex]->housing >=
      (uint16_t)(GLeaderSheets[partyIndex]->population * 3) / 2) {
    housingLevel = 0;
  } else if (GLeaderSheets[partyIndex]->housing >=
             GLeaderSheets[partyIndex]->population) {
    housingLevel = 1;
  } else if (GLeaderSheets[partyIndex]->housing >=
             (uint16_t)(GLeaderSheets[partyIndex]->population * 3) / 4) {
    housingLevel = 2;
  } else if (GLeaderSheets[partyIndex]->housing >=
             GLeaderSheets[partyIndex]->population / 2) {
    housingLevel = 3;
  } else if (GLeaderSheets[partyIndex]->housing >=
             GLeaderSheets[partyIndex]->population / 4) {
    housingLevel = 4;
  } else {
    housingLevel = 5;
  }

  /* income against the population */
  if ((uint16_t)GLeaderSheets[partyIndex]->income >=
      (uint16_t)(GLeaderSheets[partyIndex]->population * 2)) {
    incomeLevel = 0;
  } else if ((uint16_t)GLeaderSheets[partyIndex]->income >=
             GLeaderSheets[partyIndex]->population) {
    incomeLevel = 1;
  } else if ((uint16_t)GLeaderSheets[partyIndex]->income >=
             GLeaderSheets[partyIndex]->population / 2) {
    incomeLevel = 2;
  } else if (GLeaderSheets[partyIndex]->income >= 0) {
    incomeLevel = 3;
  } else if ((uint16_t)GLeaderSheets[partyIndex]->income >=
             (uint16_t)-GLeaderSheets[partyIndex]->population) {
    incomeLevel = 4;
  } else {
    incomeLevel = 5;
  }

  if (foodLevel > 0 && foodLevel >= housingLevel && foodLevel >= incomeLevel) {
    ADVISE(TXT_HUNG0 + foodLevel);
  } else if (housingLevel > 0 && housingLevel >= incomeLevel) {
    ADVISE(TXT_HOUSE0 + housingLevel);
  } else if (incomeLevel > 0) {
    ADVISE(TXT_INCOM0 + incomeLevel);
  } else {
    drawString(stsprintf(msg, AdvisorAllWellMsg, advisor_lordOrLady()));
  }
}
