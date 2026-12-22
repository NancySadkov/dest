/*
 * bldinfo.c, overlay 47 - the land information panel and the building action menu.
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

#define NO_UNIT         0xF8            /* GUnits indices from here up have no record */


#define BIOS_TICKS      (*FAR_T_AS(uint32_t, BDA_DailyTimeCounter))
#define FONT03          FAR_T_AS(font_t, Font03)

/* The class record word at +0x48, which the stronghold capture reward scales. */
#define CLASS_REWARD(g) (AgntGs[g].xpValue)

#define BLD_NAME(t)     sprite_copyTextCapitalized(BuildingTypes[t].name)

/* Leaders of faction 0 are the human player's. */
#define IS_PLAYER_LEADER(p) (!GLeaderSheets[p]->faction)


/* 7e7c:0000 */

/* Let every leader spawn up to ten units; redraw the map if one of them appeared on screen. */
void constrct_spawnUnits(void)
{
  register int16_t i;
  unsigned char leader;
  unsigned char onScreen;

  onScreen = 0;
  for (leader = 0; leader < GLeaderCount; leader++) {
    for (i = 0; i < 10; i++) {
      party_spawnLeaderUnit(leader, &onScreen);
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
  int16_t x;
  unsigned char sel;
  unsigned char found;
  unsigned char bldType;
  unsigned char dirty;
  int16_t entityIdx;
  unsigned char tileIdx;
  unsigned char mixed;
  unsigned char again;
  unsigned char holder;
  unsigned char water;
  char msg[0x200];
  char far *list[10];
  char line1[0x50];
  char line2[0x50];
  register int16_t n;
  register uint16_t unitIdx;

  attact_refreshAgentState();
  savedMenuItem = GMenuItem;
  dirty = 0;
  leader_blitPanelIfNotRunning();
  if (col >= 3) {
    col = 3;
  }
  if (col < 0) {
    col = 0;
  }
  tileIdx = 0xFF;
  holder = NO_PARTY;
  x = (int16_t)GViewMapX + col - 2;
  bldType = land_buildingAtColumn(&x);
  unitIdx = land_getUnitIndex(x, GViewMapY);
  if (GUnits[unitIdx].owner != NO_PARTY) {
    holder = GUnits[unitIdx].owner;
  }
  if (GTileRecords[col] != 0xFFFF) {   /* -1: no record (unsigned, as in 16-bit int) */
    if (!GRecords[GTileRecords[col]].countdownStart) {
      GRecords[GTileRecords[col]].countdownStart = 1;
    }
    tileIdx = col;
    holder = GRecords[GTileRecords[tileIdx]].party;
  }
  if (!(BuildingTypes[bldType].flags2 & BLDF2_FARM) && GUnits[unitIdx].level <= 2) {
    play_sfx(randBelow(2) + SFX_45A, 0);
  }
  found = land_findEntityAt(GViewMapX, GViewMapY, &entityIdx, &mixed, holder);
  if (found == 0xFF) {
    fight_enterLeaderView();
    return;
  }

  if (!found) {
    /* none of our parties here: describe the square only */
    if (tileIdx != 0xFF) {
      bldType = GRecords[GTileRecords[tileIdx]].bldType;
      strcpy(msg, fmVsprintf("%s: %d%% complete. Owned by %s.", BLD_NAME(bldType),
                             100 - GRecords[GTileRecords[tileIdx]].countdown * 100 /
                                   GRecords[GTileRecords[tileIdx]].countdownStart,
                             land_fitText(line1,
                                           PARTY_SHEET(GRecords[GTileRecords[tileIdx]].party)->nameText,
                                           FONT03, 0xB9, 2)));
    } else if (GUnits[unitIdx].owner != NO_PARTY) {
      if (BuildingTypes[bldType].durability != 100) {
        strcpy(msg, fmVsprintf("%s (%u/%u): Held by %s.", BLD_NAME(bldType),
                               land_scaleByLevel(GUnits[unitIdx].level, BuildingTypes[bldType].durability),
                               BuildingTypes[bldType].durability,
                               GLeaderSheets[GUnits[unitIdx].owner]->nameText));
        if (constrct_needsHomedUnit(unitIdx)) {
          strcat(msg, " Home a unit here to halt damage.");
        }
      } else {
        strcpy(msg, fmVsprintf("%s: Held by %s.", BLD_NAME(bldType),
                               GLeaderSheets[GUnits[unitIdx].owner]->nameText));
      }
    } else {
      if (!bldType) {
        water = land_waterLevelAt(x, GViewMapY);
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
                               land_fitText(line1,
                                             PARTY_SHEET(GRecords[GTileRecords[tileIdx]].party)->nameText,
                                             FONT03, 0x5F, 2),
                               land_fitText(line2,
                                             GLeaderSheets[Entities[entityIdx].party]->nameText,
                                             FONT03, 0x5F, 3),
                               party_className(Entities[entityIdx].party)));
      } else {
        strcpy(msg, fmVsprintf("Clearing of land: %d%% complete. Owned by %s. Active party is %s the %s.",
                               100 - GRecords[GTileRecords[tileIdx]].countdown * 100 /
                                     GRecords[GTileRecords[tileIdx]].countdownStart,
                               land_fitText(line1,
                                             PARTY_SHEET(GRecords[GTileRecords[tileIdx]].party)->nameText,
                                             FONT03, 0x4A, 2),
                               land_fitText(line2,
                                             GLeaderSheets[Entities[entityIdx].party]->nameText,
                                             FONT03, 0x4A, 3),
                               party_className(Entities[entityIdx].party)));
      }
      goldPartyIndex = Entities[entityIdx].party;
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
        found = land_choosePartyAt((int16_t)GViewMapX + col - 2, GViewMapY, &entityIdx);
        if (found == 0xFF) {
          again = 1;
        }
      } else if (sel == 3 || !sel) {
        again = 1;
      }
    } while (!again);
  } else if ((BuildingTypes[bldType].flags2 & BLDF2_ROCK) && unitIdx < NO_UNIT) {
    land_excavateMenu(mixed, bldType, entityIdx, x, &dirty);
  } else if ((BuildingTypes[bldType].flags2 & BLDF2_TREE) && unitIdx < NO_UNIT) {
    land_treeMenu(mixed, bldType, entityIdx, x, &dirty);
  } else if (!bldType) {
    land_placementMenu((int16_t)GViewMapX + col - 2, GViewMapY, entityIdx, found, mixed);
  } else {
    constrct_buildingMenu(col, &dirty, entityIdx, x, GViewMapY, mixed);
  }
  if (dirty) {
    constr_flushDirtyRects();
  }
  ui_drawLeaderPanel();
  fight_enterLeaderView();
}


/* 7e7c:0b40 */

/* The training bonus in percent: 20, plus 4 per title step of the first leader from title 5 on. */
int16_t constrct_trainingBonus(void)
{
  unsigned char leader;

  leader = manage_findFirstLeader();
  if (leader == NO_PARTY) {
    return 0;
  }
  if (GLeaderSheets[leader]->titleIndex >= TITLE_DUKE) {
    return GLeaderSheets[leader]->titleIndex * 4 + 20;
  }
  return 20;
}


/* 7e7c:0b9c */

/* The action menu of the building at cursor column `col`.  The text shows who holds the building
   and who the active party is; "Information" toggles it to the building's description.  The
   other actions are Salvage / Demolish (or the type's own action), Repair, Upgrade, New Owner
   and Change Party.  `mapX` is land_info's square x and `mapY` the cursor row. */
void constrct_buildingMenu(unsigned char col, unsigned char far *dirty, int16_t entityIdx, int16_t mapX,
                           int16_t mapY, unsigned char canChangeParty)
{
  char far *confirm[2];
  unsigned char codes[10];
  int16_t x;
  uint16_t food;
  uint16_t housing;
  unsigned char sel;
  uint16_t cost;
  uint16_t salvage;
  unsigned char bldType;
  unsigned char party;
  unsigned char ruinType;
  unsigned char holder;
  uint16_t unitIdx;
  unsigned char chosen;
  unsigned char trainLevel;
  unsigned char done;
  char line1[0x50];
  char line2[0x50];
  char text[0x200];
  char far *list[10];
  register int16_t n;
  register uint16_t income;

  done = 0;
  x = (int16_t)GViewMapX + col - 2;
  bldType = land_buildingAtColumn(&x);
  unitIdx = land_getUnitIndex(x, GViewMapY);

  for (;;) {
    party = Entities[entityIdx].party;
    if (!done) {
      /* who holds the building, and the active party */
      if (GUnits[unitIdx].owner != NO_PARTY) {
        if (BuildingTypes[bldType].durability != 100) {
          strcpy(text, fmVsprintf("%s (%d/%d): Owned by %s. Active party is %s the %s.",
                                  BLD_NAME(bldType),
                                  land_scaleByLevel(GUnits[unitIdx].level, BuildingTypes[bldType].durability),
                                  BuildingTypes[bldType].durability,
                                  land_fitText(line1, GLeaderSheets[GUnits[unitIdx].owner]->nameText,
                                                FONT03, 0x46, 2),
                                  land_fitText(line2, GLeaderSheets[party]->nameText, FONT03, 0x46, 3),
                                  party_className(Entities[entityIdx].party)));
        } else {
          strcpy(text, fmVsprintf("%s: Owned by %s. Active party is %s the %s.",
                                  BLD_NAME(bldType),
                                  land_fitText(line1, GLeaderSheets[GUnits[unitIdx].owner]->nameText,
                                                FONT03, 0x46, 2),
                                  land_fitText(line2, GLeaderSheets[party]->nameText, FONT03, 0x46, 3),
                                  party_className(Entities[entityIdx].party)));
        }
      } else {
        strcpy(text, fmVsprintf("%s: Active party is %s the %s.",
                                BLD_NAME(bldType),
                                land_fitText(line1, GLeaderSheets[party]->nameText, FONT03, 0x55, 3),
                                party_className(party)));
      }
    } else {
      /* what the building does */
      if (GUnits[unitIdx].owner != NO_PARTY) {
        food = party_buildingFoodOutput(bldType, GUnits[unitIdx].owner,
                                        GUnits[unitIdx].x, GUnits[unitIdx].y);
        income = party_seasonalIncome(bldType, GUnits[unitIdx].owner,
                                      GUnits[unitIdx].x, GUnits[unitIdx].y);
        housing = BuildingTypes[bldType].housing;
      } else {
        food = 0;
        income = 0;
        housing = 0;
      }
      if (BuildingTypes[bldType].unitType == BCAT_GUILD) {
        trainLevel = TrainingLevelCap[BuildingTypes[bldType].resource - 1];
        switch (GLeaderSheets[party]->cls) {
        case CLASS_ELF:
          if (trainLevel > 10) {
            trainLevel = 10;
          }
          break;
        case CLASS_DWARF:
          if (trainLevel > 12) {
            trainLevel = 12;
          }
          break;
        case CLASS_HALFLING:
          if (trainLevel > 8) {
            trainLevel = 8;
          }
          break;
        }
        stsprintf(text, "%s: Costs %d gold and provides training to level %d.",
                  BLD_NAME(bldType), -income, trainLevel);
      } else if (BuildingTypes[bldType].unitType == BCAT_FORGE) {
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Replaces broken weapons.",
                                  BLD_NAME(bldType), -income));
        } else {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Forges +%d weapons.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        }
      } else if (BuildingTypes[bldType].unitType == BCAT_ARMORY) {
        /* The original tests resource == 1 twice, so the armor class text is never shown. */
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Improves armor.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
        } else if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Improves armor class by -%d.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
        }
      } else if (BuildingTypes[bldType].unitType == BCAT_ARROWSMITH) {
        if (BuildingTypes[bldType].resource == 1) {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Replaces broken bows.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        } else {
          strcpy(text, fmVsprintf("%s: Costs %d gold of income. Creates +%d bow and arrows.",
                                  BLD_NAME(bldType), -income, BuildingTypes[bldType].resource - 1));
        }
      } else if (BuildingTypes[bldType].unitType == BCAT_BATH_HOUSE) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Increases unit size of five units by %d.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == BCAT_MASONRY) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Increases building speed by %d0%%.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == BCAT_ARENA) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Enhances training by %d%%.",
                                BLD_NAME(bldType), -income, constrct_trainingBonus()));
      } else if (BuildingTypes[bldType].unitType == BCAT_JEWELER) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Produces +%d rings of protection.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].resource));
      } else if (BuildingTypes[bldType].unitType == BCAT_GLASSWORKS) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Produces mirrors for medusae combat. Increases tower range by 5.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == BCAT_OUTPOST) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Attracts new units to this location.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == BCAT_BANK) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Provides %u units of gold storage.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == BCAT_FORESTER) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Claim trees automatically.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == BCAT_BUILDERS_HALL) {
        strcpy(text, fmVsprintf("%s: Costs %d gold. Repairs buildings at season changes.",
                                BLD_NAME(bldType), -income));
      } else if (BuildingTypes[bldType].unitType == BCAT_TRADING_POST) {
        strcpy(text, fmVsprintf("%s: Trades %d food for gold. Total trade is %d food.",
                                BLD_NAME(bldType), BuildingTypes[bldType].production,
                                GLeaderSheets[party]->maxTrade));
      } else if (BuildingTypes[bldType].unitType == BCAT_MARKETPLACE) {
        strcpy(text, fmVsprintf("%s: Creates %d gold of income, and accesses %d%% of the market fund.",
                                BLD_NAME(bldType), income, land_rankPercent(GUnits[unitIdx].owner)));
      } else if (BuildingTypes[bldType].unitType == BCAT_TOWER) {
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides visibility of %d squares n/s, %d squares e/w.",
                                BLD_NAME(bldType), -income, unit_sightRadius(unitIdx),
                                unit_sightRadius(unitIdx) * 2));
      } else if (BuildingTypes[bldType].unitType == BCAT_STORAGE) {
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides storage for %u food.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == BCAT_BANK) {
        /* unreachable: 0x13 is matched above */
        strcpy(text, fmVsprintf("%s: Costs %d gold of income and provides storage for %u gold.",
                                BLD_NAME(bldType), -income, BuildingTypes[bldType].storage));
      } else if (BuildingTypes[bldType].unitType == BCAT_HOUSE) {
        if (BuildingTypes[bldType].storage > 0) {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s and storage for %d food.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[land_isPlural(housing)],
                                  BuildingTypes[bldType].storage));
        } else {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[land_isPlural(housing)]));
        }
      } else if (BuildingTypes[bldType].unitType == BCAT_KEEP) {
        if (BuildingTypes[bldType].storage > 0) {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s and storage for %d food.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[land_isPlural(housing)],
                                  BuildingTypes[bldType].storage));
        } else {
          strcpy(text, fmVsprintf("%s: Provides housing for %d %s.",
                                  BLD_NAME(bldType), housing, PersonWordPtrs[land_isPlural(housing)]));
        }
      } else if (BuildingTypes[bldType].unitType == BCAT_TREE) {
        strcpy(text, fmVsprintf("%s: %s %d gold. Feeds %d %s.",
                                BLD_NAME(bldType), land_costOrIncomeLabel(income), abs(income),
                                food, PersonWordPtrs[land_isPlural(food)]));
      } else if (food > 0 || income > 0 || housing > 0) {
        if (food > 0) {
          if (housing > 0) {
            strcpy(text, fmVsprintf("%s: %s %d gold. provides housing for %d %s and feeds %d %s.",
                                    BLD_NAME(bldType), land_costOrIncomeLabel(income), abs(income),
                                    housing, PersonWordPtrs[land_isPlural(housing)],
                                    food, PersonWordPtrs[land_isPlural(food)]));
          } else {
            strcpy(text, fmVsprintf("%s: %s %d gold. Feeds %d %s.",
                                    BLD_NAME(bldType), land_costOrIncomeLabel(income), abs(income),
                                    food, PersonWordPtrs[land_isPlural(food)]));
          }
        } else if (housing > 0) {
          strcpy(text, fmVsprintf("%s: %s %d gold. Provides housing for %d %s.",
                                  BLD_NAME(bldType), land_costOrIncomeLabel(income), abs(income),
                                  housing, PersonWordPtrs[land_isPlural(housing)]));
        } else {
          strcpy(text, fmVsprintf("%s: %s %d gold.",
                                  BLD_NAME(bldType), land_costOrIncomeLabel(income), abs(income)));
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
               !(BuildingTypes[bldType].flags2 & BLDF2_KEEP)) {
      list[n++] = "Salvage";
      if (done) {
        strcat(text, fmVsprintf(" Salvage value %d gold.", salvage));
      }
    } else {
      if (!(BuildingTypes[bldType].flags2 & BLDF2_KEEP) || GUnits[unitIdx].owner == NO_PARTY ||
          !IS_PLAYER_LEADER(GUnits[unitIdx].owner)) {
        list[n++] = "Demolish";
      }
      salvage = 0;
    }
    if (land_isPlayerParty(GUnits[unitIdx].owner) && GUnits[unitIdx].level < 8) {
      codes[n] = 2;
      list[n++] = "Repair";
      cost = BuildingTypes[bldType].cost / 5 + 1;
      if (!done) {
        strcat(text, fmVsprintf(" Repair costs %d gp.", cost));
      }
    } else if (land_isPlayerParty(GUnits[unitIdx].owner) &&
               BuildingTypes[bldType].upgradeStep != 0) {
      codes[n] = 3;
      list[n++] = "Upgrade";
      cost = BuildingTypes[bldType + BuildingTypes[bldType].upgradeStep].cost;
      if (!done) {
        strcat(text, fmVsprintf(" Upgrade costs %d gp.", cost));
      }
    }
    holder = GUnits[unitIdx].owner;
    if (!(BuildingTypes[bldType].flags2 & BLDF2_SWAMP) && holder != NO_PARTY && IS_PLAYER_LEADER(holder)) {
      codes[n] = 7;
      list[n++] = "Information";
    }
    if (!(BuildingTypes[bldType].flags2 & BLDF2_KEEP) && unitIdx >= NO_UNIT &&
        Entities[entityIdx].party != holder) {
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
        } else if (BuildingTypes[bldType].flags2 & BLDF2_KEEP) {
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
      if (BuildingTypes[bldType].flags2 & BLDF2_KEEP) {
        constrct_rewardStrongholdCapture(GUnits[unitIdx].owner, entityIdx);
        createConstructionRecordFar(0, x, GViewMapY, dirty, Entities[entityIdx].party);
        salvage = 0;
      } else if (BuildingTypes[bldType].flags2 & BLDF2_SWAMP) {
        createConstructionRecord(0, x, GViewMapY, dirty, Entities[entityIdx].party, 3);
      } else {
        createConstructionRecordFar(0, x, GViewMapY, dirty, Entities[entityIdx].party);
      }
      if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
        play_sfx(SFX_8, 0);
      } else {
        play_sfx(SFX_2, 0);
      }
      if (BuildingTypes[bldType].flags2 & BLDF2_SWAMP) {
        say(fmVsprintf("%s is being filled.", BLD_NAME(bldType)));
        inputUpdate(MessageDelay * 2);
      } else if (salvage > 0) {
        say(fmVsprintf("%s salvaged for %d gold.", BLD_NAME(bldType), salvage));
        party = Entities[entityIdx].party;
        GLeaderSheets[party]->gold += salvage;
        if (GLeaderSheets[party]->gold > GLeaderSheets[party]->vaultStorage) {
          GLeaderSheets[party]->gold = GLeaderSheets[party]->vaultStorage;
        }
        inputUpdate(MessageDelay * 2 + 18);
      } else {
        say(fmVsprintf("%s is demolished.", BLD_NAME(bldType)));
        inputUpdate(MessageDelay * 2);
      }
      if (BuildingTypes[bldType].flags2 & BLDF2_KEEP) {
        battle_checkStrongholds();
      }
      return;

    case 2:     /* Repair */
      if (land_availableGold(Entities[entityIdx].party) < cost) {
        say(fmVsprintf("%s does not have enough gold.",
                       sprite_copyTextCapitalized(GLeaderSheets[Entities[entityIdx].party]->nameText)));
        inputUpdate(MessageDelay * 2 + 18);
        return;
      }
      play_sfx(MUS_PLACEB1, 0);
      say(fmVsprintf("%s repaired.", BLD_NAME(bldType)));
      GUnits[unitIdx].level = 8;
      land_payFromGold(Entities[entityIdx].party, cost);
      ruinType = GUnits[unitIdx].bldType;
      if (FAR_T_AS(void, BldGfxRuin[ruinType * 3 + 1]) != 0 || BuildingTypes[ruinType].flags == BLDF_FARM) {
        *dirty = 1;
      }
      inputUpdate(MessageDelay * 2);
      return;

    case 3:     /* Upgrade */
      if (land_availableGold(Entities[entityIdx].party) < cost) {
        say(fmVsprintf("%s does not have enough gold.",
                       sprite_copyTextCapitalized(GLeaderSheets[Entities[entityIdx].party]->nameText)));
        return;
      }
      if (GRecordCount >= 50) {
        say("Too many construction sites.");
        inputUpdate(MessageDelay * 2 + 18);
        return;
      }
      play_sfx(MUS_PLACEB2, 0);
      say(fmVsprintf("%s upgraded.", BLD_NAME(bldType)));
      createConstructionRecord(bldType + BuildingTypes[bldType].upgradeStep, x, GViewMapY, dirty,
                               GUnits[unitIdx].owner, 0);
      land_payFromGold(Entities[entityIdx].party, cost);
      *dirty = 1;
      inputUpdate(MessageDelay * 2);
      return;

    case 4:     /* Change Party */
      chosen = land_choosePartyAt(mapX, mapY, &entityIdx);
      if (chosen == 0xFF) {
        return;
      }
      party = Entities[entityIdx].party;
      break;

    case 6:     /* New Owner */
      GUnits[unitIdx].owner = Entities[entityIdx].party;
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
void constrct_rewardStrongholdCapture(unsigned char leader, int16_t entityIdx)
{
  int32_t exp;
  int32_t gold;
  int32_t tithe;
  int32_t each;
  unsigned char gindex;
  unsigned char party;
  char msg[0x8C];
  register uint16_t i;
  register int16_t count;

  party = Entities[entityIdx].party;
  if (leader == NO_PARTY || party == NO_PARTY) {
    return;
  }
  gindex = GLeaderSheets[leader]->classStr;
  exp = (uint16_t)(CLASS_REWARD(gindex) * 15);
  gold = (uint16_t)(CLASS_REWARD(gindex) * 15);
  count = 0;
  for (i = 0; i < EntityCount; i++) {
    if (bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
      gindex = Entities[i].gindex;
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
  GCommonFund += tithe;
  if (GLeaderSheets[party]->gold > GLeaderSheets[party]->vaultStorage) {
    GLeaderSheets[party]->gold = GLeaderSheets[party]->vaultStorage;
  }
  /* The original clears the count right before testing it, so the experience is never
     handed out. */
  count = 0;
  if (count) {
    for (i = 0; i < EntityCount; i++) {
      if (bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
        gindex = Entities[i].gindex;
        if (!AgntGs[gindex].ai) {
          Entities[i].exp += each;
          fight_checkLevelUp(&Entities[i]);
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
unsigned char constrct_needsHomedUnit(int16_t unitIdx)
{
  unsigned char holder;
  int16_t x;
  int16_t y;
  register uint16_t flags;
  register int16_t k;

  if (GUnits[unitIdx].owner == NO_PARTY) {
    return 0;
  }
  holder = GUnits[unitIdx].owner;
  if (GLeaderSheets[holder]->faction != SIDE_PLAYER) {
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
