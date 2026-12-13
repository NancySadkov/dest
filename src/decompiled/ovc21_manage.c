/*
 * ovc21_manage.c - leaders: character generation, the leader's stat panel, the settlement
 * screen with its census / property reports, and the map highlights they drive.
 * original: 4d05:0000 - 4d05:3466 (34 functions)
 *
 * A leader is a char_sheet_t in GLeaderSheets[].  The stat panel and every dialog here are
 * drawn in the "talk window" (talkwin9 cuts) to the right of the map.
 */
#include "recovered.h"

/* Classes (char_sheet_t.cls); 4..6 are the demi-humans with a level limit. */
#define CLASS_DWARF     4
#define CLASS_ELF       5
#define CLASS_HALFLING  6
#define NO_CLASS        0xFF

/* char_sheet_t.statMask: which parts of the sheet are filled in (and drawn). */
#define SHEET_CLASS     0x01
#define SHEET_NAME      0x02
#define SHEET_ALIGNMENT 0x04
#define SHEET_LEVEL     0x08
#define SHEET_HP        0x10
#define SHEET_STATS     0x20
#define SHEET_LEADER    0x40    /* a placed leader: also show the economy */

/* char_sheet_t.flags5d */
#define LEADER_NO_AUTOBUILD 0x02

#define STAT_INT        1
#define STAT_DEX        3
#define STAT_CON        4
#define STAT_MAX        18

#define NO_LEADER       0xFF
#define ALL_LEADERS     0xFF
#define MAX_LEADERS     80
#define FIRST_BUILDING_UNIT 0xF8    /* GUnits[] below this are not buildings */
#define STRUCTURE_KINDS 30          /* GStructures[] */
#define SHOW_DAMAGED    0xFE        /* structType: damaged buildings; band: all units */
#define MENU_CANCELLED  0xFE        /* ovc28_choosePagedEntry: Esc */

#define FONT02          (*(void far * far *)&Font02)
#define FAR_PTR_AT(v)   (*(void far * far *)&(v))
#define STAT_LABELS     GStatsLabels
#define ALIGN_NAMES     GAlignmentsNames
#define CLASS_NAMES     GUnitDescriptions
/* GPlayerTitles as [titleIndex - 1][gender]: "Baron ", "Baroness ", ... */
/* the victory messages, by alignment */
#define VICTORY_TEXTS   AlignmentVictories
#define TITLE_NAMES     ((char far * (far *)[2])GPlayerTitles)
#define STRUCTURE_NAME(i) (GStructures[i].name)
/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS    ((uint32_t (far *)[37])expThresholds)
#define TIMER_SEED      (*(unsigned long far *)&TimerSeed)
#define BIOS_TICKS      (**(unsigned long far * far *)&BDA_DailyTimeCounter)
/* GPopulationLo/Hi hold one long: the common fund shown on the stat panel. */
#define COMMON_FUND     (*(long far *)&GPopulationLo)
/* +0x1a of an entity record: the owning leader. */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)


/* 4d05:0000 */

/* Builds MenuItemEnabled: party slot -> leader index for the active leaders, 0xff elsewhere. */
void manage_mapPartySlots(void)
{
  int slot;
  int i;

  for (slot = 0; slot <= 4; slot++) {
    MenuItemEnabled[slot] = 0xff;
  }
  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active && GLeaderSheets[i]->partySlot != 0xff) {
      MenuItemEnabled[GLeaderSheets[i]->partySlot] = i;
    }
  }
}


/* 4d05:0081 */

/* Opens the talk window: installs the talkwin9 palette, clears the panel and blits the three
   window cuts. */
void manage_openTalkWindow(void)
{
  unsigned char palette[768];
  void far *gfx;

  mapViewActive = 0xff;
  ScreenMode = 1;
  gfx = stshLoadGfx(FAR_PTR_AT(talkwin9Cut5Ofs));
  calcSeasonPalette(gfx, palette);
  driver_fillRect(12, 7, 222, 150, 0xec, 0xa000);
  vgaSetPalette8bit(palette);
  blitGfxRect(FAR_PTR_AT(talkwin9Cut1Ofs), 0, 0, &BlitRects[1], 0x10, 0);
  blitGfxRect(FAR_PTR_AT(talkwin9Cut2Ofs), 0, 0, &BlitRects[1], 0x10, 0);
  blitGfxRect(FAR_PTR_AT(talkwin9Cut3Ofs), 0, 0, &BlitRects[1], 0x10, 0);
}


/* 4d05:0166 */

/* Redraws the lower part of the talk window (the prompt area). */
void manage_blitTalkWindow(void)
{
  brect_t clip[1] = { { 12, 99, 222, 150, 0xA000 } };

  blitGfxRect(FAR_PTR_AT(talkwin9Cut1Ofs), 0, 0, clip, 0x10, 0);
}


/* 4d05:01a3 */

/* Rolls `count` dice of `sides` sides and returns the sum. */
unsigned char manage_rollDice(unsigned char count, unsigned char sides)
{
  unsigned char total;

  total = 0;
  while (count--) {
    total = randBelow(sides) + total + 1;
  }
  return total;
}


/* 4d05:01d4 */

/* Rolls the six abilities: 3d6 + 0..3, at most 18. */
void manage_rollStats(char_sheet_t far *sheet)
{
  unsigned char i;

  for (i = 0; i < 6; i++) {
    sheet->stats[i] = manage_rollDice(3, 6) + randBelow(4);
    if (sheet->stats[i] >= STAT_MAX) {
      sheet->stats[i] = STAT_MAX;
    }
  }
  sheet->statMask |= SHEET_STATS;
}


/* 4d05:023a */

/* "st", "nd", "rd" or "th" for the number n. */
char far *manage_ordinalSuffix(int n)
{
  char far *suffix;
  int digit;

  digit = n % 10;
  if (digit == 1 && n != 11) {
    suffix = "st";
  } else if (digit == 2 && n != 12) {
    suffix = "nd";
  } else if (digit == 3 && n != 13) {
    suffix = "rd";
  } else {
    suffix = "th";
  }
  return suffix;
}


/* 4d05:029d */

/* The leader's level, clipped to the demi-human level limits (dwarf 12, elf 10, halfling 8). */
unsigned char manage_effectiveLevel(char_sheet_t far *sheet)
{
  if (sheet->cls == CLASS_DWARF && sheet->charLevel > 12) {
    return 12;
  }
  if (sheet->cls == CLASS_ELF && sheet->charLevel > 10) {
    return 10;
  }
  if (sheet->cls == CLASS_HALFLING && sheet->charLevel > 8) {
    return 8;
  }
  return sheet->charLevel;
}


/* 4d05:02f1 */

/* Whether a demi-human leader has reached the level limit of its class (and advances by attack
   rank from there on). */
unsigned char manage_hasAttackRank(char_sheet_t far *sheet)
{
  if (sheet->cls == CLASS_DWARF && sheet->charLevel >= 12) {
    return 1;
  }
  if (sheet->cls == CLASS_ELF && sheet->charLevel >= 10) {
    return 1;
  }
  if (sheet->cls == CLASS_HALFLING && sheet->charLevel >= 8) {
    return 1;
  }
  return 0;
}


/* 4d05:0340 */

/* The attack rank letter of a demi-human at or past its level limit ('C' at the limit for dwarves
   and elves, 'A' for halflings), or '0' when there is none. */
char manage_attackRankChar(char_sheet_t far *sheet)
{
  if (sheet->cls == CLASS_DWARF && sheet->charLevel >= 12) {
    return sheet->charLevel + ('C' - 12);
  }
  if (sheet->cls == CLASS_ELF && sheet->charLevel >= 10) {
    return sheet->charLevel + ('C' - 10);
  }
  if (sheet->cls == CLASS_HALFLING && sheet->charLevel >= 8) {
    return sheet->charLevel + ('A' - 8);
  }
  return '0';
}


/* 4d05:03a4 */

/* The title in front of a leader's name: the noble rank once promoted, else the class title from
   name level (9, halflings 8) on, else "". */
char far *manage_playerTitle(char_sheet_t far *sheet)
{
  char far *classTitles[7][2] = {
    { "Lord ", "Lady " },
    { "Wizard ", "Maga " },
    { "Patriarch ", "Matriarch " },
    { "Master Thief ", "Master Thief " },
    { "Dwarf Lord ", "Dwarf Lady " },
    { "Lord Wizard ", "Lady Maga " },
    { "Sheriff ", "Sheriff " }
  };

  if (sheet->cls == NO_CLASS) {
    return "";
  }
  if (sheet->titleIndex != 0) {
    return TITLE_NAMES[sheet->titleIndex - 1][sheet->gender];
  }
  if (sheet->charLevel >= 9 || (sheet->cls == CLASS_HALFLING && sheet->charLevel >= 8)) {
    return classTitles[sheet->cls][sheet->gender];
  }
  return "";
}


/* 4d05:044e */

/* The mean popularity of the active player leaders, 0 when there are none. */
unsigned manage_meanPopularity(void)
{
  int i;
  unsigned sum;
  unsigned char count;

  sum = 0;
  count = 0;
  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active && !GLeaderSheets[i]->faction) {
      sum += GLeaderSheets[i]->popularity;
      count++;
    }
  }
  if (count != 0) {
    sum /= count;
  }
  return sum;
}


/* 4d05:04c6 */

/* Draws a value right-aligned to end at x. */
void manage_blitLabelRight(char far *text, int x)
{
  TextBlitX = x - font_textWidth(text, FONT02);
  blitLabel(text, FONT02, 0xde, 0x50);
}


/* 4d05:0519 */

/* Draws a label in `colour` right-aligned to end at x. */
void manage_drawLabelEndingAt(char far *text, int x, unsigned char colour)
{
  TextBlitX = x - font_textWidth(text, FONT02);
  blitLabel(text, FONT02, 0xde, colour);
}


/* 4d05:056e */

/* Draws a leader's sheet in the talk window: abilities, title, name, alignment and class, and for
   a placed leader (or in debug mode) the economy and the promotion figures. */
void manage_drawStatPanel(char_sheet_t far *sheet)
{
  char number[120];
  char text[120];
  int titleWidth;
  unsigned char firstLeader;
  unsigned char mask;
  int i;
  int y;

  mask = sheet->statMask;
  if (mask & SHEET_STATS) {
    y = 27;
    for (i = 0; i < 6; i++) {
      TextBlitX = 21;
      TextBlitY = y;
      blitLabel(STAT_LABELS[i], FONT02, 0xde, 0xe0);
      stsprintf(number, "%d", sheet->stats[i]);
      manage_blitLabelRight(number, 49);
      y += 10;
    }
  }
  TextBlitY = 12;
  if (mask & SHEET_NAME) {
    TextBlitX = 21;
    titleWidth = font_textWidth(manage_playerTitle(sheet), FONT02);
    blitLabel(stsprintf(text, "%s%s, ", manage_playerTitle(sheet),
                        ovc45_compute9(number, (char far *)sheet, FONT02, 125 - titleWidth, 3)),
              FONT02, 0xde, 0x50);
  }
  if (mask & SHEET_ALIGNMENT) {
    blitLabel(fmVsprintf("%s ", ALIGN_NAMES[sheet->alignment]), FONT02, 0xde, 0x50);
  }
  if (mask & SHEET_CLASS) {
    blitLabel(fmVsprintf("%s", CLASS_NAMES[sheet->cls]), FONT02, 0xde, 0x50);
  }
  TextBlitY += 10;
  if (!(mask & SHEET_LEADER) && !DebugVerbose) {
    return;
  }

  TextBlitX = 55;
  blitLabel("Population", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(stsprintf(number, "%d", sheet->population), 125);
  TextBlitX = 130;
  ovc22_recomputePartyStats(sheet->charIndex);
  blitLabel("Food prod.", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(text, (unsigned)sheet->foodProd), 220);
  TextBlitY += 10;
  TextBlitX = 130;
  blitLabel("Food stored", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(text, sheet->foodStored), 220);
  TextBlitY += 10;
  TextBlitX = 55;
  blitLabel("Housing", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(stsprintf(number, "%d", sheet->housing), 125);
  TextBlitX = 130;
  blitLabel("Food storage", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(text, sheet->foodStorage), 220);
  TextBlitY += 15;

  if (sheet->maxTrade != 0) {
    TextBlitX = 55;
    if (sheet->foodSold >= 0) {
      blitLabel("Food bought", FONT02, 0xde, 0xe0);
      manage_blitLabelRight(litoa10(text, sheet->foodSold), 125);
    } else {
      blitLabel("Food sold", FONT02, 0xde, 0xe0);
      manage_blitLabelRight(litoa10(text, -sheet->foodSold), 125);
    }
    TextBlitX = 130;
    blitLabel("Max. trade", FONT02, 0xde, 0xe0);
    manage_blitLabelRight(litoa10(text, (unsigned)sheet->maxTrade), 220);
    TextBlitY += 15;
  }

  TextBlitX = 55;
  blitLabel("Income", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(number, sheet->income), 220);
  TextBlitY += 10;
  TextBlitX = 55;
  blitLabel("Gold", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(number, sheet->gold), 220);
  TextBlitY += 10;
  TextBlitX = 55;
  blitLabel("Vault storage", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(number, sheet->vaultStorage), 220);
  TextBlitY += 10;
  TextBlitX = 55;
  blitLabel("Fund Access", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(text, ovc45_scaleTenth(sheet->charIndex)), 220);
  TextBlitY += 10;
  TextBlitX = 55;
  blitLabel("Common fund", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(litoa10(text, COMMON_FUND), 220);

  firstLeader = manage_findFirstLeader();
  TextBlitY += 15;
  if (sheet->titleIndex == 0 || firstLeader == NO_LEADER ||
      GLeaderSheets[firstLeader]->titleIndex > 8) {
    return;
  }
  manage_drawLabelEndingAt("popularity", 125, 0xe0);
  manage_drawLabelEndingAt("city blocks", 220, 0xe0);
  TextBlitY += 10;
  TextBlitX = 17;
  blitLabel("Current", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(stsprintf(number, "%d%%", manage_meanPopularity()), 125);
  manage_blitLabelRight(stsprintf(number, "%d", GPromotableCount), 220);
  TextBlitY += 10;
  TextBlitX = 17;
  blitLabel("to promote", FONT02, 0xde, 0xe0);
  manage_blitLabelRight(stsprintf(number, "%d%%", season_getDifficulty()), 125);
  manage_blitLabelRight(stsprintf(number, "%d", season_promotableThreshold()), 220);
}


/* 4d05:0d7b */

/* Whether ability `stat` may be raised: it is below 18 and another of STR/INT/WIS is above 10
   (and so can give two points). */
unsigned char manage_statSelectable(unsigned char stat, char_sheet_t far *sheet)
{
  unsigned char i;

  if (sheet->stats[stat] >= STAT_MAX) {
    return 0;
  }
  for (i = 0; i <= 2; i++) {
    if (sheet->stats[i] > 10 && stat != i) {
      return 1;
    }
  }
  return 0;
}


/* 4d05:0dbe */

/* Lets the player raise the class's primary abilities by one for two points of another.
   Returns 0 when cancelled, 1 when accepted. */
unsigned char abilitiesDlg(char_sheet_t far *sheet)
{
  unsigned char primaryStat[7] = { 0, 1, 2, 3, 0, 0, 0 };
  unsigned char secondaryStat[7] = { 0xff, 0xff, 0xff, 0xff, 0xff, 1, 3 };
  unsigned char statOf[5];    /* [0]: the ability to raise; [n]: the ability of menu item n+1 */
  unsigned char i;
  unsigned char count;
  unsigned char choice;
  char far *items[4];

  for (;;) {
    _fsetmem(items, sizeof(items), 0);
    items[0] = "Accept";
    count = 1;
    if (manage_statSelectable(primaryStat[sheet->cls], sheet)) {
      statOf[count] = primaryStat[sheet->cls];
      items[count] = STAT_LABELS[primaryStat[sheet->cls]];
      count++;
    }
    if (secondaryStat[sheet->cls] != 0xff &&
        manage_statSelectable(secondaryStat[sheet->cls], sheet)) {
      statOf[count] = secondaryStat[sheet->cls];
      items[count] = STAT_LABELS[secondaryStat[sheet->cls]];
      count++;
    }
    if (count == 1) {
      return 1;
    }
    drawString("You may raise a primary ability by trading two points of another ability. "
               "Select ability to increase.");
    choice = uiInputText(items, count, 0, 0);
    if (!choice) {
      return 0;
    }
    if (choice == 1) {
      return 1;
    }
    statOf[0] = statOf[choice - 1];

    drawString("Select ability to adjust downwards by two points.");
    _fsetmem(items, sizeof(items), 0);
    items[0] = "Cancel";
    count = 1;
    for (i = 0; i <= 2; i++) {
      if (sheet->stats[i] > 10 && statOf[0] != i) {
        statOf[count] = i;
        items[count] = STAT_LABELS[i];
        count++;
      }
    }
    choice = uiInputText(items, count, 0, 0);
    if (!choice) {
      return 0;
    }
    if (choice == 1) {
      continue;
    }
    sheet->stats[statOf[0]]++;
    sheet->stats[statOf[choice - 1]] = sheet->stats[statOf[choice - 1]] - 2;
    manage_openTalkWindow();
    manage_drawStatPanel(sheet);
  }
}


/* 4d05:1095 */

/* Asks for the alignment; the first leader also gets its victory condition to confirm.
   Returns 0 when cancelled. */
unsigned char alignmentDlg(char_sheet_t far *sheet)
{
  char far *confirmItems[2] = { "OK", "Try Again" };
  int choice;

  for (;;) {
    drawString("Select an alignment.");
    choice = uiInputText(ALIGN_NAMES, 3, 0, 0);
    if (choice == 0) {
      return 0;
    }
    sheet->alignment = choice - 1;
    sheet->statMask |= SHEET_ALIGNMENT;
    if (CurPartySlot != 0) {
      return 1;
    }
    drawString(AlignmentGoals[choice - 1]);
    choice = uiInputText(confirmItems, 2, 0, 0);
    if (choice == 0) {
      return 0;
    }
    if (choice == 1) {
      return 1;
    }
  }
}


/* 4d05:1146 */

/* Asks for the leader's gender.  Returns 0 when cancelled. */
unsigned char uiPickGender(char_sheet_t far *sheet)
{
  int choice;

  drawString("Male or female?");
  choice = uiInputText(GGenderNames, 2, 0, 0);
  if (choice == 0) {
    return 0;
  }
  sheet->gender = choice - 1;
  return 1;
}


/* 4d05:118b */

/* The ability score adjustment: -3 (3) .. +3 (18). */
signed char manage_abilityModifier(unsigned char score)
{
  if (score <= 3) {
    return -3;
  }
  if (score <= 5) {
    return -2;
  }
  if (score <= 8) {
    return -1;
  }
  if (score <= 12) {
    return 0;
  }
  if (score <= 15) {
    return 1;
  }
  if (score <= 17) {
    return 2;
  }
  return 3;
}


/* 4d05:11cb */

/* Rolls the hit points: one class hit die plus the CON adjustment (at least 1) per level. */
void manage_rollHitPoints(char_sheet_t far *sheet)
{
  unsigned char hitDie[7] = { 8, 4, 6, 4, 8, 6, 6 };
  int total;
  int level;
  int roll;

  total = 0;
  for (level = 0; level < sheet->charLevel; level++) {
    roll = randBelow(hitDie[sheet->cls]) + manage_abilityModifier(sheet->stats[STAT_CON]) + 1;
    if (roll <= 0) {
      roll = 1;
    }
    total += roll;
  }
  sheet->hp[0] = total;
  sheet->hp[1] = total;
  sheet->statMask |= SHEET_HP;
}


/* 4d05:125c */

/* The generic agent record (AgntGs index) of a leader of class `cls`. */
unsigned char manage_classUnitType(unsigned char cls)
{
  switch (cls) {
  case 0:
  case 1:
  case 2:
  case 3:
    return cls;
  case CLASS_DWARF:
    return 10;
  case CLASS_ELF:
    return 8;
  case CLASS_HALFLING:
    return 11;
  }
  return 0;
}


/* 4d05:1296 */

/* Creates a leader: abilities, class, ability trades, hit points, alignment, gender and name.
   Returns the new sheet, or 0 when the player gave up. */
char_sheet_t far *chargen(void)
{
  char far *keepItems[2] = { "Keep", "Discard" };
  char far *name;
  int choice;
  int i;
  char_sheet_t far *sheet;
  char text[80];
  char far *items[9];
  signed char codes[9];
  int count;

  fmFreeAudio(1);
  ovc13_redrawPanelCells();
  sheet = stshAlloc(sizeof(char_sheet_t));

restart:
  _fmemset(sheet, 0, sizeof(char_sheet_t));
  sheet->charIndex = 0xff;

reroll:
  if (TIMER_SEED == 0) {
    TIMER_SEED = BIOS_TICKS;
  }
  srand8(TIMER_SEED);
  manage_openTalkWindow();
  manage_rollStats(sheet);
  manage_drawStatPanel(sheet);

  count = 0;
  codes[count] = 1;
  items[count++] = "Reroll";
  codes[count] = 0;
  items[count++] = 0;
  for (i = 0; i <= 3; i++) {
    codes[count] = i + 2;
    items[count++] = CLASS_NAMES[i];
  }
  codes[count] = CLASS_DWARF + 2;
  if (sheet->stats[STAT_CON] >= 9) {
    items[count++] = CLASS_NAMES[CLASS_DWARF];
  } else {
    items[count++] = 0;
  }
  codes[count] = CLASS_ELF + 2;
  if (sheet->stats[STAT_INT] >= 9) {
    items[count++] = CLASS_NAMES[CLASS_ELF];
  } else {
    items[count++] = 0;
  }
  codes[count] = CLASS_HALFLING + 2;
  if (sheet->stats[STAT_CON] >= 9 && sheet->stats[STAT_DEX] >= 9) {
    items[count++] = CLASS_NAMES[CLASS_HALFLING];
  } else {
    items[count++] = 0;
  }
  drawString("Reroll ability scores, or select the character's class.");
  choice = uiInputText(items, 9, 0, 0);
  if (choice != 0) {
    choice = codes[choice - 1];
  }
  if (choice == 0) {
    goto discard;
  }
  if (choice == 1) {
    TIMER_SEED = 0;
  }
  if (choice == 1) {
    goto reroll;
  }

  choice--;
  if (Difficulty <= 1) {
    sheet->flags5d |= 4;
  } else {
    sheet->flags5d |= 6;
  }
  sheet->cls = choice - 1;
  sheet->classStr = manage_classUnitType(sheet->cls);
  sheet->charLevel = 6;
  sheet->experience = EXP_BY_CLASS[sheet->cls][sheet->charLevel - 1];
  sheet->statMask |= SHEET_LEVEL;
  sheet->statMask |= SHEET_CLASS;
  switch (Difficulty) {
  case 1:
    sheet->gold = 500;
    break;
  case 2:
    sheet->gold = 300;
    break;
  default:
    sheet->gold = 100;
    break;
  }
  sheet->buildType[0] = 7;
  sheet->partySlot = 0xff;
  manage_drawStatPanel(sheet);
  if (!abilitiesDlg(sheet)) {
    if (!UserWantsExit) {
      goto restart;
    }
    goto discard;
  }
  manage_rollHitPoints(sheet);

alignment:
  manage_drawStatPanel(sheet);
  if (!alignmentDlg(sheet)) {
    if (!UserWantsExit) {
      goto restart;
    }
    goto discard;
  }

gender:
  manage_openTalkWindow();
  manage_drawStatPanel(sheet);
  if (!uiPickGender(sheet)) {
    if (!UserWantsExit) {
      goto alignment;
    }
    goto discard;
  }

askName:
  manage_blitTalkWindow();
  drawString("Select the character's name.");
  for (;;) {
    name = uiReadString(0, 6, 0);
    if (name != 0) {
      break;
    }
    if (inputCancelled) {
      if (!UserWantsExit) {
        goto gender;
      }
      goto discard;
    }
    manage_blitTalkWindow();
    drawString("Please type your character's name. Esc go back.");
  }
  drawString("");
  _fstrncpy(sheet->nameText, name, sizeof(sheet->nameText) - 1);
  stshFree(name);
  drawString(stsprintf(text, "Keep %s.", sheet));
  choice = uiInputText(keepItems, 2, 0, 0);
  if (choice == 0) {
    if (!UserWantsExit) {
      goto askName;
    }
    goto discard;
  }
  if (choice == 2) {
    goto discard;
  }
  sheet->statMask |= SHEET_NAME;
  manage_openTalkWindow();
  manage_drawStatPanel(sheet);
  TIMER_SEED = 0;
  return sheet;

discard:
  stshFree(sheet);
  return 0;
}


/* 4d05:17c7 */

/* Menu entry: the settlement screen of the leader in party slot `slot`. */
void manage_showSettlementScreen(unsigned char slot)
{
  attact_refreshAgentState();
  draw_freeRingBuffers();
  stop_audio();
  CurMusicType = 0xff;
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  TextBlitDstSeg = 0xa000;
  manage_settlementScreen(slot);
  if (!Cancelled) {
    stats_openCastlePanel();
    ovc41_closeMenu();
  }
}


/* 4d05:1835 */

/* The castle command on the map: opens the settlement screen of the leader standing at the view
   centre, or else creates a new leader (or takes the last unplaced one) and offers to place it. */
void manage_leaderMenu(void)
{
  char far *placeItems[2] = { "Place", "Continue" };
  char_sheet_t far *sheet;
  int choice;
  int i;

  blitLoadRleGfx(FAR_PTR_AT(FontHandle), MK_FP(0xa000, 0xc31d));
  attact_refreshAgentState();
  draw_freeRingBuffers();
  stop_audio();
  CurMusicType = 0xff;
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  TextBlitDstSeg = 0xa000;
  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active && GLeaderSheets[i]->x == GfxRndSeed &&
        GLeaderSheets[i]->y == GfxRndSeed2) {
      if (GCharLevelsInc) {
        GLeaderSheets[i]->gold += 10000;
        GCharLevelsInc = 0;
      }
      manage_settlementScreen(i);
      stats_openCastlePanel();
      ovc41_closeMenu();
      return;
    }
  }

  stats_drawStatsPanel();
  if (PartyCount == 0) {
    if (CurPartySlot >= PartySize) {
      ovc41_closeMenu();
      return;
    }
    sheet = chargen();
    if (sheet == 0) {
      stats_openCastlePanel();
      ovc41_closeMenu();
      return;
    }
    /* reuse the first empty sheet, else append one */
    for (i = 0; i < GLeaderCount; i++) {
      if (GLeaderSheets[i]->statMask == 0) {
        break;
      }
    }
    if (i < GLeaderCount) {
      PartyCount = i + 1;
      stshFree(GLeaderSheets[PartyCount - 1]);
    } else {
      if (GLeaderCount >= MAX_LEADERS) {
        stExit(0x1d);
      }
      GLeaderCount++;
      PartyCount = GLeaderCount;
    }
    sheet->statMask |= SHEET_LEADER;
    sheet->charIndex = PartyCount - 1;
    GLeaderSheets[PartyCount - 1] = sheet;
    if (CurPartySlot == 0) {
      sheet->titleIndex = 1;
    }
    CurPartySlot++;
  } else {
    manage_openTalkWindow();
    sheet = GLeaderSheets[PartyCount - 1];
    manage_drawStatPanel(sheet);
  }
  drawString(fmVsprintf("Place %s here.", sheet));
  choice = uiInputText(placeItems, 2, 0, 0);
  if (choice != 1) {
    stats_openCastlePanel();
    ovc41_closeMenu();
    return;
  }
  i = PartyCount - 1;
  if (CurPartySlot == 1) {
    placeStronghold(2);
  } else {
    placeStronghold(1);
  }
  ovc41_closeMenu();
}


/* 4d05:1b1d */

/* The index of the first leader with a noble title (the player's ruler), or NO_LEADER. */
unsigned char manage_findFirstLeader(void)
{
  unsigned char i;

  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->titleIndex != 0) {
      return i;
    }
  }
  return NO_LEADER;
}


/* 4d05:1b51 */

/* The next active leader of the same faction after `party` (cyclically), skipping the ruler;
   NO_LEADER when there is none. */
unsigned char manage_findNextLeaderFor(unsigned char party)
{
  unsigned char first;
  unsigned char i;

  first = manage_findFirstLeader();
  i = party;
  do {
    if (i < GLeaderCount && i != first && i != party && GLeaderSheets[i]->active &&
        GLeaderSheets[i]->faction == GLeaderSheets[party]->faction) {
      return i;
    }
    i++;
    if (i >= GLeaderCount) {
      i = 0;
    }
  } while (i != party);
  return NO_LEADER;
}


/* 4d05:1bee */

/* Menu codes of the settlement screen. */
#define SETTLE_DONE         1
#define SETTLE_RULER        2
#define SETTLE_NEXT_LEADER  3
#define SETTLE_CENSUS       4
#define SETTLE_PROPERTY     5
#define SETTLE_TOTAL_CENSUS 6
#define SETTLE_ALL_PROPERTY 7
#define SETTLE_AUTOBUILD    8
#define SETTLE_HELP         10

/* The settlement screen of leader `party`: its sheet in the talk window, its units highlighted on
   the map, and a menu to switch leader, toggle auto-build or open the census and property
   reports.  Sets Cancelled when left with Esc. */
void manage_settlementScreen(unsigned char party)
{
  char far *items[10];
  char message[400];
  char name[80];
  unsigned char soundPlayed;
  unsigned char redraw;
  unsigned char choice;
  signed char codes[10];
  char_sheet_t far *sheet;
  unsigned char keepMessage;
  unsigned char firstLeader;
  int count;
  int popularity;

  ovc13_redrawPanelCells();
  popularity = manage_meanPopularity();
  stats_drawStatsPanel();
  Seed_2000_d1da = GfxRndSeed;
  Seed_2000_d1d8 = GfxRndSeed2;
  soundPlayed = 0;
  Cancelled = 0;
  keepMessage = 0;
  do {
    manage_openTalkWindow();
    sheet = GLeaderSheets[party];
    if (sheet->faction == 0) {
      GfxRndSeed = sheet->x;
      GfxRndSeed2 = sheet->y;
    } else {
      GfxRndSeed = Seed_2000_d1da;
      GfxRndSeed2 = Seed_2000_d1d8;
    }
    partyFilter = party;
    unitTypeFilter = SHOW_DAMAGED;
    ovc13_redrawPanelCells();
    partyFilter = 0xff;
    unitTypeFilter = 0xff;
    manage_drawStatPanel(sheet);
    firstLeader = manage_findFirstLeader();
    if (keepMessage == 0) {
      if (firstLeader == party) {
        if (GHighScoreSaved == 0) {
          stsprintf(message, "Year %d. %s", GYear + 1, AlignmentGoals[sheet->alignment]);
        } else {
          stsprintf(message, "Year %d. This leader %s", GYear + 1,
                    VICTORY_TEXTS[sheet->alignment]);
        }
      } else {
        message[0] = 0;
      }
    }

    count = 0;
    if (sheet->faction == 0 && firstLeader != NO_LEADER && firstLeader != party) {
      items[count] = TITLE_NAMES[GLeaderSheets[firstLeader]->titleIndex - 1]
                                [GLeaderSheets[firstLeader]->gender];
      codes[count++] = SETTLE_RULER;
    } else {
      items[count] = 0;
      codes[count++] = SETTLE_RULER;
    }
    if (sheet->faction == 0 && manage_findNextLeaderFor(party) != NO_LEADER) {
      items[count] = "Next Leader";
    } else {
      items[count] = 0;
    }
    codes[count++] = SETTLE_NEXT_LEADER;
    if (sheet->faction == 0) {
      if (!(sheet->flags5d & LEADER_NO_AUTOBUILD)) {
        items[count] = "Auto-build    \x7f";
      } else {
        items[count] = "Auto-build";
      }
      codes[count++] = SETTLE_AUTOBUILD;
      items[count] = "Census";
      codes[count++] = SETTLE_CENSUS;
      items[count] = "Property";
      codes[count++] = SETTLE_PROPERTY;
    }
    if (sheet->faction == 0 && firstLeader == party) {
      items[count] = "Total Census";
      codes[count++] = SETTLE_TOTAL_CENSUS;
      items[count] = "All Property";
      codes[count++] = SETTLE_ALL_PROPERTY;
    }
    items[count] = "Help";
    codes[count++] = SETTLE_HELP;
    items[count] = "Done";
    codes[count++] = SETTLE_DONE;

    /* greet the player's leader once, by how popular the leaders are */
    if (GLeaderSheets[party]->faction == 0 && !soundPlayed) {
      if (season_getDifficulty() <= popularity) {
        SfxPending = 0x41;
      } else if (popularity <= 30) {
        SfxPending = 0x5b;
      } else {
        SfxPending = 0x3c;
      }
      CurSfxType3 = 0x3c;
      soundPlayed = 1;
    }

    choice = uiInputText(items, count, message, 0);
    if (choice != 0) {
      choice = codes[choice - 1];
    }
    redraw = 0;
    keepMessage = 0;
    switch (choice) {
    case SETTLE_RULER:
      party = firstLeader;
      redraw = 1;
      break;
    case SETTLE_NEXT_LEADER:
      party = manage_findNextLeaderFor(party);
      redraw = 1;
      break;
    case SETTLE_CENSUS:
      manage_censusScreen(party);
      if (!Cancelled) {
        redraw = 1;
      }
      break;
    case SETTLE_PROPERTY:
      manage_propertyScreen(party);
      if (!Cancelled) {
        redraw = 1;
      }
      break;
    case SETTLE_TOTAL_CENSUS:
      manage_censusScreen(ALL_LEADERS);
      if (!Cancelled) {
        redraw = 1;
      }
      break;
    case SETTLE_ALL_PROPERTY:
      manage_propertyScreen(ALL_LEADERS);
      if (!Cancelled) {
        redraw = 1;
      }
      break;
    case SETTLE_AUTOBUILD:
      sheet->flags5d ^= LEADER_NO_AUTOBUILD;
      if (!(sheet->flags5d & LEADER_NO_AUTOBUILD)) {
        stsprintf(message, "%s will now build homes automatically.",
                  ovc15_capitalize(name, sheet->nameText));
      } else {
        stsprintf(message, "%s will no longer build houses automatically.",
                  ovc15_capitalize(name, sheet->nameText));
      }
      keepMessage = 1;
      redraw = 1;
      break;
    case SETTLE_HELP:
      ovc50_runTextUi();
      redraw = 1;
      break;
    }
  } while (redraw);

  if (!Cancelled) {
    GfxRndSeed = Seed_2000_d1da;
    GfxRndSeed2 = Seed_2000_d1d8;
    ovc13_redrawPanelCells();
    stop_audio();
  }
}


/* 4d05:217a */

/* Formats n in decimal with thousands commas into buf; returns buf. */
char far *litoa10(char far *buf, long n)
{
  char negative;

  if (n < 0) {
    negative = 1;
    n = -n;
  } else {
    negative = 0;
  }
  buf[0] = n % 10 + '0';
  buf[1] = 0;
  while (n / 10 != 0) {
    if (strlen(buf) % 4 == 3) {
      _fmemmove(buf + 1, buf, strlen(buf) + 1);
      buf[0] = ',';
    }
    _fmemmove(buf + 1, buf, strlen(buf) + 1);
    n /= 10;
    buf[0] = n % 10 + '0';
  }
  if (negative) {
    _fmemmove(buf + 1, buf, strlen(buf) + 1);
    buf[0] = '-';
  }
  return buf;
}


/* 4d05:22b3 */

/* Counts the units of `party` (ALL_LEADERS: of the player) whose level is in minLevel..maxLevel,
   and their head count. */
void manage_countPopulation(unsigned char party, unsigned char minLevel, unsigned char maxLevel,
                            int far *units, int far *population)
{
  unsigned i;

  *units = 0;
  *population = 0;
  for (i = 0; i < EntityCount; i++) {
    if (party == ALL_LEADERS) {
      if (!AgntGs[Entities[i].base.gindex].ai &&
          Entities[i].base.level >= minLevel && Entities[i].base.level <= maxLevel) {
        (*units)++;
        *population += Entities[i].base.animFrame;
      }
    } else {
      if (ENT_PARTY(&Entities[i].base) == party &&
          Entities[i].base.level >= minLevel && Entities[i].base.level <= maxLevel) {
        (*units)++;
        *population += Entities[i].base.animFrame;
      }
    }
  }
}


/* 4d05:23fc */

/* Counts the buildings of kind `structType` that belong to `party` (ALL_LEADERS: to the player's
   leaders): per level in level1..3, and the ones under construction (from GRecords) in
   building/building1..3.  A building being upgraded still stands at its old level, so the
   upgrades are taken off level1/level2 and the total.  Returns the number of buildings. */
unsigned manage_countBuildings(unsigned char party, unsigned char structType, unsigned far *level1,
                          unsigned far *level2, unsigned far *level3, unsigned far *building, unsigned far *building1,
                          unsigned far *building2, unsigned far *building3)
{
  unsigned count;
  unsigned i;
  unsigned j;
  unsigned char type;

  count = 0;
  *level1 = 0;
  *level2 = 0;
  *level3 = 0;
  *building = 0;
  *building1 = 0;
  *building2 = 0;
  *building3 = 0;
  for (i = FIRST_BUILDING_UNIT; i < GUnitCount; i++) {
    if (party == ALL_LEADERS) {
      /* GUnits[].unitType is the owning leader */
      if (GUnits[i].unitType == NO_LEADER || GLeaderSheets[GUnits[i].unitType]->faction != 0) {
        continue;
      }
      type = GUnits[i].bldType;
      if (BuildingTypes[type].unitType != structType) {
        continue;
      }
      count++;
      if (BuildingTypes[type].resource == 1) {
        (*level1)++;
      } else if (BuildingTypes[type].resource == 2) {
        (*level2)++;
      } else if (BuildingTypes[type].resource == 3) {
        (*level3)++;
      }
    } else {
      if (GUnits[i].unitType != party) {
        continue;
      }
      type = GUnits[i].bldType;
      if (BuildingTypes[type].unitType != structType) {
        continue;
      }
      count++;
      if (BuildingTypes[type].resource == 1) {
        (*level1)++;
      } else if (BuildingTypes[type].resource == 2) {
        (*level2)++;
      } else if (BuildingTypes[type].resource == 3) {
        (*level3)++;
      }
    }
  }
  for (j = 0; j < GRecordCount; j++) {
    if (GRecords[j].party != party) {
      continue;
    }
    type = GRecords[j].bldType;
    if (BuildingTypes[type].unitType != structType) {
      continue;
    }
    (*building)++;
    if (BuildingTypes[type].resource == 1) {
      (*building1)++;
    } else if (BuildingTypes[type].resource == 2) {
      (*building2)++;
    } else if (BuildingTypes[type].resource == 3) {
      (*building3)++;
    }
  }
  count -= *building2 + *building3;
  *level1 -= *building2;
  *level2 -= *building3;
  return count;
}


/* 4d05:26f6 */

/* Menu codes of the property report. */
#define PROPERTY_DONE       1
#define PROPERTY_SUMMARY1   2
#define PROPERTY_SUMMARY2   3
#define PROPERTY_SUMMARY3   4
#define PROPERTY_DAMAGE     5       /* then 6.. : one structure kind each */
#define PROPERTY_LINES      13

/* The property report of `party` (ALL_LEADERS: of all player leaders): three pages of building
   counts per level, or one kind of structure (or the damaged ones) highlighted on the map.
   Sets Cancelled when left with Esc. */
void manage_propertyScreen(unsigned char party)
{
  char far *summaryItems[5] = { "Done", "Summary 1", "Summary 2", "Summary 3", "Damage" };
  char far *items[5 + STRUCTURE_KINDS];
  char text[80];
  char number[80];
  unsigned char page;
  unsigned char choice;
  unsigned total;
  unsigned building3;
  unsigned building2;
  unsigned building1;
  unsigned building;
  unsigned level3;
  unsigned level2;
  unsigned level1;
  char_sheet_t far *sheet;
  int i;
  int first;

  for (i = 0; i < 5; i++) {
    items[i] = summaryItems[i];
  }
  for (i = 0; i < STRUCTURE_KINDS; i++) {
    items[i + 5] = STRUCTURE_NAME(i);
  }
  choice = PROPERTY_SUMMARY1;
  manage_openTalkWindow();
  page = 0;
  do {
    if (choice == PROPERTY_SUMMARY1 || choice == PROPERTY_SUMMARY2 ||
        choice == PROPERTY_SUMMARY3) {
      if (ScreenMode == 0) {
        manage_openTalkWindow();
      } else {
        blitGfxRect(FAR_PTR_AT(talkwin9Cut1Ofs), 0, 0, &BlitRects[1], 0x10, 0);
      }
      TextBlitY = 12;
      TextBlitX = 17;
      if (party == ALL_LEADERS) {
        blitLabel("All property.", FONT02, 0xde, 0x50);
      } else {
        sheet = GLeaderSheets[party];
        blitLabel(stsprintf(text, "Buildings belonging to %s%s", manage_playerTitle(sheet),
                            ovc45_compute9(number, (char far *)sheet, FONT02, 105, 3)),
                  FONT02, 0xde, 0x50);
      }
      TextBlitY += 12;
      TextBlitX = 17;
      blitLabel("Buildings", FONT02, 0xde, 0xe0);
      manage_drawLabelEndingAt("Total", 100, 0xe0);
      manage_drawLabelEndingAt("Level 1", 140, 0xe0);
      manage_drawLabelEndingAt("Level 2", 180, 0xe0);
      manage_drawLabelEndingAt("Level 3", 220, 0xe0);
      TextBlitY += 12;
      if (choice == PROPERTY_SUMMARY3) {
        first = 2 * PROPERTY_LINES;
      } else if (choice == PROPERTY_SUMMARY2) {
        first = PROPERTY_LINES;
      } else {
        first = 0;
      }
      for (i = 0; i < PROPERTY_LINES; i++) {
        if (i + first >= STRUCTURE_KINDS) {
          continue;
        }
        TextBlitX = 17;
        blitLabel(STRUCTURE_NAME(i + first), FONT02, 0xde, 0xe0);
        total = manage_countBuildings(party, GStructures[i + first].type, &level1, &level2,
                                      &level3, &building, &building1, &building2, &building3);
        if (building == 0) {
          manage_blitLabelRight(litoa10(number, total), 100);
        } else {
          manage_blitLabelRight(stsprintf(text, "%d (%d)", total, building), 100);
        }
        if (GStructures[i + first].hasLevels) {
          if (building1 == 0) {
            manage_blitLabelRight(litoa10(number, level1), 140);
          } else {
            manage_blitLabelRight(stsprintf(text, "%d (%d)", level1, building1), 140);
          }
          if (building2 == 0) {
            manage_blitLabelRight(litoa10(number, level2), 180);
          } else {
            manage_blitLabelRight(stsprintf(text, "%d (%d)", level2, building2), 180);
          }
          if (building3 == 0) {
            manage_blitLabelRight(litoa10(number, level3), 220);
          } else {
            manage_blitLabelRight(stsprintf(text, "%d (%d)", level3, building3), 220);
          }
        }
        TextBlitY += 12;
      }
    } else if (choice == PROPERTY_DAMAGE) {
      manage_highlightStructures(party, SHOW_DAMAGED);
      keyboardInputMode = 1;
    } else {
      manage_highlightStructures(party, GStructures[choice - (PROPERTY_DAMAGE + 1)].type);
      keyboardInputMode = 1;
    }
    CurSfxType3 = 0x3c;
    choice = ovc28_choosePagedEntry(items, 5 + STRUCTURE_KINDS, 0, &page);
    keyboardInputMode = 0;
  } while (choice != 0 && choice != PROPERTY_DONE && choice != MENU_CANCELLED);

  if (ScreenMode == 0 && choice != MENU_CANCELLED) {
    manage_openTalkWindow();
  }
  if (choice == MENU_CANCELLED) {
    Cancelled = 1;
  }
}


/* 4d05:2bc4 */

/* Redraws the map with the structures of kind `structType` (SHOW_DAMAGED: the damaged ones) of
   `party` (ALL_LEADERS: of every player leader) highlighted, and says so. */
void manage_highlightStructures(unsigned char party, int structType)
{
  char text[256];
  int savedX;
  int savedY;
  int i;

  Highlight1 = structType;
  highlight1Extra = party;
  if (ScreenMode != 0) {
    stats_openCastlePanel();
  }
  savedX = GfxRndSeed;
  savedY = GfxRndSeed2;
  GfxRndSeed = Seed_2000_d1da;
  GfxRndSeed2 = Seed_2000_d1d8;
  ovc13_drawTerrainPanel();
  GfxRndSeed = savedX;
  GfxRndSeed2 = savedY;
  Highlight1 = 0xff;
  highlight1Extra = 0xff;
  if (structType != SHOW_DAMAGED) {
    for (i = 0; i < STRUCTURE_KINDS; i++) {
      if (GStructures[i].type == structType) {
        break;
      }
    }
    if (i == STRUCTURE_KINDS) {
      return;
    }
    if (party != ALL_LEADERS) {
      /* a sheet starts with the leader's name */
      say(stsprintf(text, "The %s belonging to %s the %s are highlighted in red.",
                    STRUCTURE_NAME(i), GLeaderSheets[party], ovc22_className(party)));
    } else {
      say(stsprintf(text, "The %s belonging to all leaders are highlighted in red.",
                    STRUCTURE_NAME(i)));
    }
  } else if (party != ALL_LEADERS) {
    say(stsprintf(text, "The damaged structures belonging to %s the %s are highlighted in red.",
                  GLeaderSheets[party], ovc22_className(party)));
  } else {
    say("The damaged structures belonging to all leaders are highlighted in red.");
  }
}


/* 4d05:2d79 */

/* Menu codes of the census. */
#define CENSUS_DONE         1
#define CENSUS_SUMMARY      2
#define CENSUS_ALL_LEVELS   3       /* then 4.. : one level band each */
#define LEVEL_BANDS         12

/* The census of `party` (ALL_LEADERS: of all player leaders): units and population per level
   band, or the units of one band shown on the map.  Sets Cancelled when left with Esc. */
void manage_censusScreen(unsigned char party)
{
  char far *bandLabels[LEVEL_BANDS] = {
    "level 1", "level 2", "level 3", "level 4", "level 5", "levels 6-10",
    "levels 11-15", "levels 16-20", "levels 20-25", "levels 26-30", "levels 31-35",
    "level 36"
  };
  /* bands 5.. of the demi-humans: past the level limit they advance by attack rank */
  char far *demiLabels[3][4] = {
    { "levels 6-10", "levels 11-12f", "levels 12g-12k", "levels 12l-12m" },
    { "levels 6-10c", "levels 10d-10h", "levels 10i- 10m", 0 },
    { "levels 6-8c", "levels 8d-8h", "levels 8i-8k", 0 }
  };
  unsigned char bandCount[7] = { 12, 12, 12, 12, 9, 8, 8 };
  char text[120];
  char name[120];
  int population;
  int units;
  char_sheet_t far *sheet;
  unsigned char page;
  unsigned char choice;
  unsigned char bands;
  unsigned char demiHuman;
  char far *items[3 + LEVEL_BANDS];
  int i;
  int count;

  demiHuman = 0;
  if (party == ALL_LEADERS) {
    bands = LEVEL_BANDS;
  } else if (GLeaderSheets[party]->cls == NO_CLASS) {
    bands = LEVEL_BANDS;
  } else {
    bands = bandCount[GLeaderSheets[party]->cls];
    if (GLeaderSheets[party]->cls >= CLASS_DWARF) {
      demiHuman = 1;
    }
  }
  count = 0;
  items[count++] = "Done";
  items[count++] = "Summary";
  items[count++] = "All levels";
  for (i = 0; i < bands; i++) {
    if (i >= 5 && demiHuman) {
      items[count++] = demiLabels[GLeaderSheets[party]->cls - CLASS_DWARF][i - 5];
    } else {
      items[count++] = bandLabels[i];
    }
  }

  choice = CENSUS_SUMMARY;
  manage_openTalkWindow();
  page = 0;
  do {
    if (choice == CENSUS_SUMMARY) {
      if (ScreenMode == 0) {
        manage_openTalkWindow();
      }
      TextBlitY = 12;
      TextBlitX = 17;
      if (party == ALL_LEADERS) {
        blitLabel("Total population.", FONT02, 0xde, 0x50);
      } else {
        sheet = GLeaderSheets[party];
        blitLabel(stsprintf(text, "%s population, loyal to %s%s", CLASS_NAMES[sheet->cls],
                            manage_playerTitle(sheet),
                            ovc45_compute9(name, (char far *)sheet, FONT02, 75, 3)),
                  FONT02, 0xde, 0x50);
      }
      TextBlitY += 12;
      TextBlitX = 137 - font_textWidth("UNITS", FONT02);
      blitLabel("UNITS", FONT02, 0xde, 0xe0);
      TextBlitX = 212 - font_textWidth("POPULATION", FONT02);
      blitLabel("POPULATION", FONT02, 0xde, 0xe0);
      TextBlitY += 12;
      for (i = 0; i < bands; i++) {
        TextBlitX = 17;
        if (i >= 5 && demiHuman) {
          blitLabel(demiLabels[GLeaderSheets[party]->cls - CLASS_DWARF][i - 5], FONT02, 319, 0xe0);
        } else {
          blitLabel(bandLabels[i], FONT02, 319, 0xe0);
        }
        manage_countPopulation(party, LevelRangeMin[i], LevelRangeMax[i], &units, &population);
        stsprintf(text, "%d", units);
        TextBlitX = 137 - font_textWidth(text, FONT02);
        blitLabel(text, FONT02, 0xde, 0x50);
        stsprintf(text, "%d", population);
        TextBlitX = 212 - font_textWidth(text, FONT02);
        blitLabel(text, FONT02, 0xde, 0x50);
        TextBlitY += 12;
      }
    } else if (choice == CENSUS_ALL_LEVELS) {
      keyboardInputMode = 1;
      manage_applyUnitFilter(party, SHOW_DAMAGED, items[choice - 1]);
    } else {
      keyboardInputMode = 1;
      manage_applyUnitFilter(party, choice - (CENSUS_ALL_LEVELS + 1), items[choice - 1]);
    }
    CurSfxType3 = 0x3c;
    choice = ovc28_choosePagedEntry(items, count, 0, &page);
    keyboardInputMode = 0;
  } while (choice != 0 && choice != CENSUS_DONE && choice != MENU_CANCELLED);

  if (choice == MENU_CANCELLED) {
    Cancelled = 1;
  }
}


/* 4d05:330c */

/* Redraws the map showing only the units of level band `band` (SHOW_DAMAGED: all units) of
   `party` (ALL_LEADERS: of everyone), and says so. */
void manage_applyUnitFilter(unsigned char party, int band, char far *bandName)
{
  char text[256];
  int savedX;
  int savedY;

  unitTypeFilter = band;
  partyFilter = party;
  if (ScreenMode != 0) {
    stats_openCastlePanel();
  }
  savedX = GfxRndSeed;
  savedY = GfxRndSeed2;
  GfxRndSeed = Seed_2000_d1da;
  GfxRndSeed2 = Seed_2000_d1d8;
  ovc13_drawTerrainPanel();
  GfxRndSeed = savedX;
  GfxRndSeed2 = savedY;
  unitTypeFilter = 0xff;
  partyFilter = 0xff;
  if (band == SHOW_DAMAGED) {
    if (party != ALL_LEADERS) {
      say(stsprintf(text, "All units loyal to %s the %s are displayed.", GLeaderSheets[party],
                    ovc22_className(party)));
    } else {
      say("All units are displayed.");
    }
  } else if (party != ALL_LEADERS) {
    say(stsprintf(text, "Only units of %s loyal to %s the %s are displayed.", bandName,
                  GLeaderSheets[party], ovc22_className(party)));
  } else {
    say(stsprintf(text, "Only units of %s are displayed.", bandName));
  }
}
