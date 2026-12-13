/*
 * ovc47_constrct.c - the land information panel and the building action menu.
 * original: 7e7c:0000 - 7e7c:2f6d (6 functions)
 *
 * land_info (F5..F8, or a click on a cursor column) describes the square under one of the four
 * cursor columns: a construction site gets the Suspend / Change party menu, an existing
 * building gets constrct_buildingMenu (description, salvage, repair, upgrade, ownership).
 *
 * GUnits[] is the per-square building table; its unitType byte holds the index of the leader
 * that holds the building (0xff = nobody).  Indices from 0xf8 up are squares without a
 * building record.
 */
#include "recovered.h"

#define NO_PARTY        0xFF
#define NO_UNIT         0xF8            /* GUnits indices from here up have no record */

/* Entity record bytes the agnt_t layout cannot name (see ovc13_panel.c / ovc22_classes.c). */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)                /* +0x1a: owning leader */
#define ENT_EXP(e)      (*(long far *)&(e)->health)             /* +0x10: experience */

/* GPopulationLo/Hi hold one long: the common fund shown on the stat panel (see ovc21). */
#define COMMON_FUND     (*(long far *)&GPopulationLo)

#define BIOS_TICKS      (*FAR_T_AS(unsigned long, BDA_DailyTimeCounter))
#define FONT03          FAR_T_AS(font_t, Font03)

/* bldtp_t+0x1e as a byte: how many types further on the upgraded building is (0 = none). */
#define BLD_UPGRADE_STEP(t) BLD_FIELD(&BuildingTypes[t], halfWidth, 0)

/* The class record word at +0x48, which the stronghold capture reward scales. */
#define CLASS_REWARD(g) AGNT_WORD(&AgntGs[g], shortName, 5)

#define BLD_NAME(t)     ovc15_copyTextCapitalized(BuildingTypes[t].name)

/* Leaders of faction 0 are the human player's. */
#define IS_PLAYER_LEADER(p) (!GLeaderSheets[p]->faction)


/* 7e7c:0000 */

/* Let every leader spawn up to ten units; redraw the map if one of them appeared on screen. */
void constrct_spawnUnits(void)
{
  register int i;
  unsigned char leader;
  unsigned char onScreen;

  onScreen = 0;
  for (leader = 0; leader < GLeaderCount; leader++) {
    for (i = 0; i < 10; i++) {
      ovc22_spawnLeaderUnit(leader, &onScreen);
    }
  }
  if (onScreen) {
    constr_flushDirtyRects();
  }
}


/* 7e7c:004b */

/* Describe the square under cursor column `col` (0..3) and offer its actions. */
void land_info(char col)
{
  char far *confirm[2];
  unsigned char codes[10];
  struct { char far *items[1]; } done = { { "Done" } };   /* a one-entry menu */
  int x;
  unsigned char sel;
  unsigned char found;
  unsigned char bldType;
  unsigned char dirty;
  int entityIdx;
  unsigned char tileIdx;
  unsigned char mixed;
  unsigned char again;
  unsigned char holder;
  unsigned char water;
  char msg[0x200];
  char far *list[10];
  char line1[0x50];
  char line2[0x50];
  register int n;
  register unsigned unitIdx;

  attact_refreshAgentState();
  savedMenuItem = GMenuItem;
  dirty = 0;
  ovc18_blitPanelIfNotRunning();
  if (col >= 3) {
    col = 3;
  }
  if (col < 0) {
    col = 0;
  }
  tileIdx = 0xFF;
  holder = NO_PARTY;
  x = (int)GfxRndSeed + col - 2;
  bldType = ovc45_buildingAtColumn(&x);
  unitIdx = ovc45_getUnitIndex(x, GfxRndSeed2);
  if (GUnits[unitIdx].unitType != NO_PARTY) {
    holder = GUnits[unitIdx].unitType;
  }
  if (GTileRecords[col] != -1) {
    if (!GRecords[GTileRecords[col]].countdownStart) {
      GRecords[GTileRecords[col]].countdownStart = 1;
    }
    tileIdx = col;
    holder = GRecords[GTileRecords[tileIdx]].party;
  }
  if (!(BuildingTypes[bldType].flags2 & 0x80) && GUnits[unitIdx].level <= 2) {
    play_sfx(randBelow(2) + 0x3F, 0);
  }
  found = ovc45_findEntityAt(GfxRndSeed, GfxRndSeed2, (unsigned far *)&entityIdx, &mixed, holder);
  if (found == 0xFF) {
    ovc41_enterLeaderView();
    return;
  }

  if (!found) {
    /* none of our parties here: describe the square only */
    if (tileIdx != 0xFF) {
      bldType = GRecords[GTileRecords[tileIdx]].bldType;
      strcpy(msg, fmVsprintf("%s: %d%% complete. Owned by %s.", BLD_NAME(bldType),
                             100 - GRecords[GTileRecords[tileIdx]].countdown * 100 /
                                   GRecords[GTileRecords[tileIdx]].countdownStart,
                             ovc45_fitText(line1,
                                           GLeaderSheets[GRecords[GTileRecords[tileIdx]].party]->nameText,
                                           FONT03, 0xB9, 2)));
    } else if (GUnits[unitIdx].unitType != NO_PARTY) {
      if (BuildingTypes[bldType].durability != 100) {
        strcpy(msg, fmVsprintf("%s (%u/%u): Held by %s.", BLD_NAME(bldType),
                               ovc45_scaleByLevel(GUnits[unitIdx].level, BuildingTypes[bldType].durability),
                               BuildingTypes[bldType].durability,
                               GLeaderSheets[GUnits[unitIdx].unitType]->nameText));
        if (constrct_needsHomedUnit(unitIdx)) {
          strcat(msg, " Home a unit here to halt damage.");
        }
      } else {
        strcpy(msg, fmVsprintf("%s: Held by %s.", BLD_NAME(bldType),
                               GLeaderSheets[GUnits[unitIdx].unitType]->nameText));
      }
    } else {
      if (!bldType) {
        water = ovc45_waterLevelAt(x, GfxRndSeed2);
      } else {
        water = 0;
      }
      if (water == 2) {
        strcpy(msg, "Water:");
      } else if (water == 1) {
        strcpy(msg, "Shore:");
      } else {
        strcpy(msg, fmVsprintf("%s:", BLD_NAME(bldType)));
      }
    }
    sel = ui_chooseFromList(done.items, 1, msg);
  } else if (tileIdx != 0xFF) {
    /* a construction site */
    bldType = GRecords[GTileRecords[tileIdx]].bldType;
    n = 0;
    if (bldType != 0) {
      list[n] = "Suspend";
      codes[n] = 1;
      n++;
    }
    if (mixed) {
      list[n] = "Change party";
      codes[n] = 2;
      n++;
    }
    list[n] = "Done";
    codes[n] = 3;
    n++;
    again = 0;
    do {
      if (bldType != 0) {
        strcpy(msg, fmVsprintf("%s: %d%% complete. Owned by %s. Active party is %s the %s.",
                               BLD_NAME(bldType),
                               100 - GRecords[GTileRecords[tileIdx]].countdown * 100 /
                                     GRecords[GTileRecords[tileIdx]].countdownStart,
                               ovc45_fitText(line1,
                                             GLeaderSheets[GRecords[GTileRecords[tileIdx]].party]->nameText,
                                             FONT03, 0x5F, 2),
                               ovc45_fitText(line2,
                                             GLeaderSheets[ENT_PARTY(&Entities[entityIdx].base)]->nameText,
                                             FONT03, 0x5F, 3),
                               ovc22_className(ENT_PARTY(&Entities[entityIdx].base))));
      } else {
        strcpy(msg, fmVsprintf("Clearing of land: %d%% complete. Owned by %s. Active party is %s the %s.",
                               100 - GRecords[GTileRecords[tileIdx]].countdown * 100 /
                                     GRecords[GTileRecords[tileIdx]].countdownStart,
                               ovc45_fitText(line1,
                                             GLeaderSheets[GRecords[GTileRecords[tileIdx]].party]->nameText,
                                             FONT03, 0x4A, 2),
                               ovc45_fitText(line2,
                                             GLeaderSheets[ENT_PARTY(&Entities[entityIdx].base)]->nameText,
                                             FONT03, 0x4A, 3),
                               ovc22_className(ENT_PARTY(&Entities[entityIdx].base))));
      }
      goldPartyIndex = ENT_PARTY(&Entities[entityIdx].base);
      sel = ui_chooseFromList(list, n, msg);
      goldPartyIndex = NO_PARTY;
      if (sel != 0) {
        sel = codes[sel - 1];
      }
      if (sel == 1) {
        confirm[0] = list[0];
        confirm[1] = "No";
        sel = ui_chooseFromList(confirm, 2,
                                fmVsprintf("Construction of %s will be permanently suspended. Are you sure?",
                                           BLD_NAME(bldType)));
        if (sel == 1) {
          bldrec_removeRecord(GTileRecords[tileIdx]);
        }
        again = 1;
      } else if (sel == 2) {
        found = ovc45_choosePartyAt((int)GfxRndSeed + col - 2, GfxRndSeed2, &entityIdx);
        if (found == 0xFF) {
          again = 1;
        }
      } else if (sel == 3 || !sel) {
        again = 1;
      }
    } while (!again);
  } else if ((BuildingTypes[bldType].flags2 & 2) && unitIdx < NO_UNIT) {
    ovc45_excavateMenu(mixed, bldType, entityIdx, x, &dirty);
  } else if ((BuildingTypes[bldType].flags2 & 0x20) && unitIdx < NO_UNIT) {
    ovc45_treeMenu(mixed, bldType, entityIdx, x, &dirty);
  } else if (!bldType) {
    ovc45_placementMenu((int)GfxRndSeed + col - 2, GfxRndSeed2, entityIdx, found, mixed);
  } else {
    constrct_buildingMenu(col, &dirty, entityIdx, x, GfxRndSeed2, mixed);
  }
  if (dirty) {
    constr_flushDirtyRects();
  }
  ui_drawLeaderPanel();
  ovc41_enterLeaderView();
}


/* 7e7c:0b40 */

/* The training bonus in percent: 20, plus 4 per title step of the first leader from title 5 on. */
int constrct_trainingBonus(void)
{
  unsigned char leader;

  leader = manage_findFirstLeader();
  if (leader == NO_PARTY) {
    return 0;
  }
  if (GLeaderSheets[leader]->titleIndex >= 5) {
    return GLeaderSheets[leader]->titleIndex * 4 + 20;
  }
  return 20;
}


/* 7e7c:0b9c */

/* The action menu of the building at cursor column `col`.  The text shows who holds the building
   and who the active party is; "Information" toggles it to the building's description.  The
   other actions are Salvage / Demolish (or the type's own action), Repair, Upgrade, New Owner
   and Change Party.  `mapX` is land_info's square x and `mapY` the cursor row. */
void constrct_buildingMenu(unsigned char col, unsigned char far *dirty, int entityIdx, int mapX,
                           int mapY, unsigned char canChangeParty)
{
  char far *confirm[2];
  unsigned char codes[10];
  int x;
  unsigned food;
  unsigned housing;
  unsigned char sel;
  unsigned cost;
  unsigned salvage;
  unsigned char bldType;
  unsigned char party;
  unsigned char ruinType;
  unsigned char holder;
  unsigned unitIdx;
  unsigned char chosen;
  unsigned char trainLevel;
  unsigned char done;
  char line1[0x50];
  char line2[0x50];
  char text[0x200];
  char far *list[10];
  register int n;
  register unsigned income;

  done = 0;
  x = (int)GfxRndSeed + col - 2;
  bldType = ovc45_buildingAtColumn(&x);
  unitIdx = ovc45_getUnitIndex(x, GfxRndSeed2);

  for (;;) {
    party = ENT_PARTY(&Entities[entityIdx].base);
    if (!done) {
      /* who holds the building, and the active party */
      if (GUnits[unitIdx].unitType != NO_PARTY) {
        if (BuildingTypes[bldType].durability != 100) {
          strcpy(text, fmVsprintf("%s (%d/%d): Owned by %s. Active party is %s the %s.",
                                  BLD_NAME(bldType),
                                  ovc45_scaleByLevel(GUnits[unitIdx].level, BuildingTypes[bldType].durability),
                                  BuildingTypes[bldType].durability,
                                  ovc45_fitText(line1, GLeaderSheets[GUnits[unitIdx].unitType]->nameText,
                                                FONT03, 0x46, 2),
                                  ovc45_fitText(line2, GLeaderSheets[party]->nameText, FONT03, 0x46, 3),
                                  ovc22_className(ENT_PARTY(&Entities[entityIdx].base))));
        } else {
          strcpy(text, fmVsprintf("%s: Owned by %s. Active party is %s the %s.",
                                  BLD_NAME(bldType),
                                  ovc45_fitText(line1, GLeaderSheets[GUnits[unitIdx].unitType]->nameText,
                                                FONT03, 0x46, 2),
                                  ovc45_fitText(line2, GLeaderSheets[party]->nameText, FONT03, 0x46, 3),
                                  ovc22_className(ENT_PARTY(&Entities[entityIdx].base))));
        }
      } else {
        strcpy(text, fmVsprintf("%s: Active party is %s the %s.",
                                BLD_NAME(bldType),
                                ovc45_fitText(line1, GLeaderSheets[party]->nameText, FONT03, 0x55, 3),
                                ovc22_className(party)));
      }
    } else {
      /* what the building does */
      if (GUnits[unitIdx].unitType != NO_PARTY) {
        food = ovc22_buildingFoodOutput(bldType, GUnits[unitIdx].unitType,
                                        GUnits[unitIdx].x, GUnits[unitIdx].y);
        income = ovc22_seasonalIncome(bldType, GUnits[unitIdx].unitType,
                                      GUnits[unitIdx].x, GUnits[unitIdx].y);
        housing = BuildingTypes[bldType].housing;
      } else {
        food = 0;
        income = 0;
        housing = 0;
      }
      if (BuildingTypes[bldType].unitType == 6) {
        trainLevel = TrainingLevelCap[BuildingTypes[bldType].resource - 1];
        switch (GLeaderSheets[party]->cls) {
        case 5:
          if (trainLevel > 10) {
            trainLevel = 10;
          }
          break;
        case 4:
          if (trainLevel > 12) {
            trainLevel = 12;
          }
          break;
        case 6:
          if (trainLevel > 8) {
            trainLevel = 8;
          }
          break;
        }
        stsprintf(text, "%s: Costs %d gold and provides training to level %d.",
                  BLD_NAME(bldType), -income, trainLevel);
      } else if (BuildingTypes[bldType].unitType == 1) {
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Replaces broken weapons.",
                                  BLD_NAME(bldType), -income));
        } else {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Forges +%d weapons.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        }
      } else if (BuildingTypes[bldType].unitType == 0x1D) {
        /* The original tests resource == 1 twice, so the armor class text is never shown. */
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Improves armor.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
        } else if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Improves armor class by -%d.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
        }
      } else if (BuildingTypes[bldType].unitType == 0xD) {
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Replaces broken bows.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        } else {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Creates +%d bow and arrows.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        }
      } else if (BuildingTypes[bldType].unitType == 0xE) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Increases unit size of five units by %d.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == 0xF) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Increases building speed by %d0%%.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == 0x17) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Enhances training by %d%%.",
                                BLD_NAME(bldType), -income, constrct_trainingBonus()));
      } else if (BuildingTypes[bldType].unitType == 0x10) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Produces +%d rings of protection.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == 0x11) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Produces mirrors for medusae combat. Increases tower range by 5.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == 0x12) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Attracts new units to this location.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == 0x13) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Provides %u units of gold storage.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == 0x14) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Claim trees automatically.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == 0x15) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Repairs buildings at season changes.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == 0x16) {
        strcpy(text, fmVsprintf("%s: Trades %d food for gold. Total trade is %d food.",
                                BLD_NAME(bldType), BuildingTypes[bldType].production,
                                GLeaderSheets[party]->maxTrade));
      } else if (BuildingTypes[bldType].unitType == 4) {
        strcpy(text, fmVsprintf("%s: Creates %d gold of income, and accesses %d%% of the market fund.",
                                BLD_NAME(bldType), income, ovc45_rankPercent(GUnits[unitIdx].unitType)));
      } else if (BuildingTypes[bldType].unitType == 2) {
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides visibility of %d squares n/s, %d squares e/w.",
                                BLD_NAME(bldType), -income, unit_sightRadius(unitIdx),
                                unit_sightRadius(unitIdx) * 2));
      } else if (BuildingTypes[bldType].unitType == 5) {
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides storage for %u food.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == 0x13) {
        /* unreachable: 0x13 is matched above */
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides storage for %u gold.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == 0) {
        if (BuildingTypes[bldType].storage > 0) {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s and storage for %d food.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[ovc45_isPlural(housing)],
                                  BuildingTypes[bldType].storage));
        } else {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[ovc45_isPlural(housing)]));
        }
      } else if (BuildingTypes[bldType].unitType == 8) {
        if (BuildingTypes[bldType].storage > 0) {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s and storage for %d food.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[ovc45_isPlural(housing)],
                                  BuildingTypes[bldType].storage));
        } else {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[ovc45_isPlural(housing)]));
        }
      } else if (BuildingTypes[bldType].unitType == 9) {
        strcpy(text, fmVsprintf("%s: %s %d gold. Feeds %d %s.",
                                BLD_NAME(bldType), ovc45_costOrIncomeLabel(income), abs(income),
                                food, PersonWordPtrs[ovc45_isPlural(food)]));
      } else if (food > 0 || income > 0 || housing > 0) {
        if (food > 0) {
          if (housing > 0) {
            strcpy(text, fmVsprintf("%s: %s %d gold. provides housing for %d %s and feeds %d %s.",
                                    BLD_NAME(bldType), ovc45_costOrIncomeLabel(income), abs(income),
                                    housing, PersonWordPtrs[ovc45_isPlural(housing)],
                                    food, PersonWordPtrs[ovc45_isPlural(food)]));
          } else {
            strcpy(text, fmVsprintf("%s: %s %d gold. Feeds %d %s.",
                                    BLD_NAME(bldType), ovc45_costOrIncomeLabel(income), abs(income),
                                    food, PersonWordPtrs[ovc45_isPlural(food)]));
          }
        } else if (housing > 0) {
          strcpy(text, fmVsprintf("%s: %s %d gold. Provides housing for %d %s.",
                                  BLD_NAME(bldType), ovc45_costOrIncomeLabel(income), abs(income),
                                  housing, PersonWordPtrs[ovc45_isPlural(housing)]));
        } else {
          strcpy(text, fmVsprintf("%s: %s %d gold.",
                                  BLD_NAME(bldType), ovc45_costOrIncomeLabel(income), abs(income)));
        }
      }
    }

    /* the action menu */
    n = 0;
    salvage = BuildingTypes[bldType].cost * GUnits[unitIdx].level / 24 + 1;
    codes[n] = 1;
    if (BuildingTypes[bldType].action) {
      list[n++] = BuildingTypes[bldType].action;
    } else if (unitIdx >= NO_UNIT && BuildingTypes[bldType].cost > 0 &&
               !(BuildingTypes[bldType].flags2 & 4)) {
      list[n++] = "Salvage";
      if (done) {
        strcat(text, fmVsprintf(" Salvage value %d gold.", salvage));
      }
    } else {
      if (!(BuildingTypes[bldType].flags2 & 4) || GUnits[unitIdx].unitType == NO_PARTY ||
          !IS_PLAYER_LEADER(GUnits[unitIdx].unitType)) {
        list[n++] = "Demolish";
      }
      salvage = 0;
    }
    if (ovc45_isPlayerParty(GUnits[unitIdx].unitType) && GUnits[unitIdx].level < 8) {
      codes[n] = 2;
      list[n++] = "Repair";
      cost = BuildingTypes[bldType].cost / 5 + 1;
      if (!done) {
        strcat(text, fmVsprintf(" Repair costs %d gp.", cost));
      }
    } else if (ovc45_isPlayerParty(GUnits[unitIdx].unitType) && BLD_UPGRADE_STEP(bldType) != 0) {
      codes[n] = 3;
      list[n++] = "Upgrade";
      cost = BuildingTypes[bldType + BLD_UPGRADE_STEP(bldType)].cost;
      if (!done) {
        strcat(text, fmVsprintf(" Upgrade costs %d gp.", cost));
      }
    }
    holder = GUnits[unitIdx].unitType;
    if (!(BuildingTypes[bldType].flags2 & 0x400) && holder != NO_PARTY && IS_PLAYER_LEADER(holder)) {
      codes[n] = 7;
      list[n++] = "Information";
    }
    if (!(BuildingTypes[bldType].flags2 & 4) && unitIdx >= NO_UNIT &&
        ENT_PARTY(&Entities[entityIdx].base) != holder) {
      codes[n] = 6;
      list[n++] = "New Owner";
    }
    if (canChangeParty) {
      codes[n] = 4;
      list[n++] = "Change Party";
    }
    codes[n] = 5;
    list[n++] = "Done";
    goldPartyIndex = party;
    sel = ui_chooseFromList(list, n, text);
    goldPartyIndex = NO_PARTY;
    if (sel > 0) {
      sel = codes[sel - 1];
    }

    switch (sel) {
    case 0:
    case 5:
      return;

    case 1:     /* the type's own action, Salvage or Demolish */
      if (unitIdx >= NO_UNIT) {
        confirm[0] = list[0];
        confirm[1] = "No";
        if (salvage != 0) {
          sel = ui_chooseFromList(confirm, 2,
                                  fmVsprintf("%s will be salvaged for %d gold. Are you sure?",
                                             BLD_NAME(bldType), salvage));
        } else if (BuildingTypes[bldType].flags2 & 4) {
          sel = 1;
        } else {
          sel = ui_chooseFromList(confirm, 2,
                                  fmVsprintf("Get rid of %s permanently. Are you sure?",
                                             BuildingTypes[bldType].name));
        }
        if (sel != 1) {
          return;
        }
      } else {
        cost = 0;       /* sic: salvage keeps its value, so it is still paid out below */
      }
      if (BuildingTypes[bldType].flags2 & 4) {
        constrct_rewardStrongholdCapture(GUnits[unitIdx].unitType, entityIdx);
        createConstructionRecordFar(0, x, GfxRndSeed2, dirty, ENT_PARTY(&Entities[entityIdx].base));
        salvage = 0;
      } else if (BuildingTypes[bldType].flags2 & 0x400) {
        createConstructionRecord(0, x, GfxRndSeed2, dirty, ENT_PARTY(&Entities[entityIdx].base), 3);
      } else {
        createConstructionRecordFar(0, x, GfxRndSeed2, dirty, ENT_PARTY(&Entities[entityIdx].base));
      }
      if (BuildingTypes[bldType].flags2 & 0x20) {
        play_sfx(0x30, 0);
      } else {
        play_sfx(0x2F, 0);
      }
      if (BuildingTypes[bldType].flags2 & 0x400) {
        say(fmVsprintf("%s is being filled.", BLD_NAME(bldType)));
        inputUpdate(MessageDelay * 2);
      } else if (salvage > 0) {
        say(fmVsprintf("%s salvaged for %d gold.", BLD_NAME(bldType), salvage));
        party = ENT_PARTY(&Entities[entityIdx].base);
        GLeaderSheets[party]->gold += salvage;
        if (GLeaderSheets[party]->gold > GLeaderSheets[party]->vaultStorage) {
          GLeaderSheets[party]->gold = GLeaderSheets[party]->vaultStorage;
        }
        inputUpdate(MessageDelay * 2 + 18);
      } else {
        say(fmVsprintf("%s is demolished.", BLD_NAME(bldType)));
        inputUpdate(MessageDelay * 2);
      }
      if (BuildingTypes[bldType].flags2 & 4) {
        ovc24_checkStrongholds();
      }
      return;

    case 2:     /* Repair */
      if (ovc45_availableGold(ENT_PARTY(&Entities[entityIdx].base)) < cost) {
        say(fmVsprintf("%s does not have enough gold.",
                       ovc15_copyTextCapitalized(GLeaderSheets[ENT_PARTY(&Entities[entityIdx].base)]->nameText)));
        inputUpdate(MessageDelay * 2 + 18);
        return;
      }
      play_sfx(0x4D, 0);
      say(fmVsprintf("%s repaired.", BLD_NAME(bldType)));
      GUnits[unitIdx].level = 8;
      ovc45_payFromGold(ENT_PARTY(&Entities[entityIdx].base), cost);
      ruinType = GUnits[unitIdx].bldType;
      if (FAR_T_AS(void, BldGfxRuin[ruinType * 3 + 1]) != 0 || BuildingTypes[ruinType].flags == 0x10) {
        *dirty = 1;
      }
      inputUpdate(MessageDelay * 2);
      return;

    case 3:     /* Upgrade */
      if (ovc45_availableGold(ENT_PARTY(&Entities[entityIdx].base)) < cost) {
        say(fmVsprintf("%s does not have enough gold.",
                       ovc15_copyTextCapitalized(GLeaderSheets[ENT_PARTY(&Entities[entityIdx].base)]->nameText)));
        return;
      }
      if (GRecordCount >= 50) {
        say("Too many construction sites.");
        inputUpdate(MessageDelay * 2 + 18);
        return;
      }
      play_sfx(0x4E, 0);
      say(fmVsprintf("%s upgraded.", BLD_NAME(bldType)));
      createConstructionRecord(bldType + BLD_UPGRADE_STEP(bldType), x, GfxRndSeed2, dirty,
                               GUnits[unitIdx].unitType, 0);
      ovc45_payFromGold(ENT_PARTY(&Entities[entityIdx].base), cost);
      *dirty = 1;
      inputUpdate(MessageDelay * 2);
      return;

    case 4:     /* Change Party */
      chosen = ovc45_choosePartyAt(mapX, mapY, &entityIdx);
      if (chosen == 0xFF) {
        return;
      }
      party = ENT_PARTY(&Entities[entityIdx].base);
      break;

    case 6:     /* New Owner */
      GUnits[unitIdx].unitType = ENT_PARTY(&Entities[entityIdx].base);
      break;

    case 7:     /* Information */
      done = !done;
      break;
    }
  }
}


/* 7e7c:2b4c */

/* Taking over the stronghold of `leader`: the reward is 15 times his class's value.  It is
   shared as experience among our units on the cursor squares, and the capturing party (that
   of entity `entityIdx`) gets it as gold, minus a tenth for the common fund. */
void constrct_rewardStrongholdCapture(unsigned char leader, int entityIdx)
{
  long exp;
  long gold;
  long tithe;
  long each;
  unsigned char gindex;
  unsigned char party;
  char msg[0x8C];
  register unsigned i;
  register int count;

  party = ENT_PARTY(&Entities[entityIdx].base);
  if (leader == NO_PARTY || party == NO_PARTY) {
    return;
  }
  gindex = GLeaderSheets[leader]->classStr;
  exp = (unsigned)(CLASS_REWARD(gindex) * 15);
  gold = (unsigned)(CLASS_REWARD(gindex) * 15);
  count = 0;
  for (i = 0; i < EntityCount; i++) {
    if (bldrec_isCursorCell(Entities[i].base.x, Entities[i].base.y)) {
      gindex = Entities[i].base.gindex;
      if (!AgntGs[gindex].ai) {
        count++;
      }
    }
  }
  each = exp / count + 1;
  exp = each * count;
  say(stsprintf(msg, "%ld experience obtained. %ld experience given to each unit. %ld gold recovered.",
                exp, each, gold));
  tithe = gold / 10;
  GLeaderSheets[party]->gold += gold - tithe;
  COMMON_FUND += tithe;
  if (GLeaderSheets[party]->gold > GLeaderSheets[party]->vaultStorage) {
    GLeaderSheets[party]->gold = GLeaderSheets[party]->vaultStorage;
  }
  /* The original clears the count right before testing it, so the experience is never
     handed out. */
  count = 0;
  if (count) {
    for (i = 0; i < EntityCount; i++) {
      if (bldrec_isCursorCell(Entities[i].base.x, Entities[i].base.y)) {
        gindex = Entities[i].base.gindex;
        if (!AgntGs[gindex].ai) {
          ENT_EXP(&Entities[i].base) += each;
          ovc41_checkLevelUp(&Entities[i].base);
        }
      }
    }
  }
  TextBlitCycle = BIOS_TICKS;
  inputUpdate(0x36);
}


/* 7e7c:2e8e */

/* Whether the building of square `unitIdx` belongs to a human leader and none of the four map
   cells next to it has a unit homed there (map flag 0x1000). */
unsigned char constrct_needsHomedUnit(int unitIdx)
{
  unsigned char holder;
  int x;
  int y;
  register unsigned flags;
  register int k;

  if (GUnits[unitIdx].unitType == NO_PARTY) {
    return 0;
  }
  holder = GUnits[unitIdx].unitType;
  if (GLeaderSheets[holder]->faction != 0) {
    return 0;
  }
  x = alignUp4(GUnits[unitIdx].x);
  y = GUnits[unitIdx].y;
  flags = 0;
  for (k = 0; k < 4; k++) {
    flags |= GMapFlags[y][x + k - 2] & 0x1000;
  }
  if (flags == 0) {
    return 1;
  }
  return 0;
}
