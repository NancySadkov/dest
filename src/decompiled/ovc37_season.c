/*
 * ovc37_season.c - seasons, leader promotion and the end of the game.
 * original: 67e7:0000 - 67e7:0c4f (11 functions)
 *
 * The year has three seasons (0 = spring/summer, 1 = fall, 2 = winter).  GTimeLo counts the
 * turns of the current season: spring lasts 30 turns and turns into summer at 15, the other
 * seasons last 15.  A season change fades the screen, rebuilds the palette with the season's
 * colours, repairs buildings and, depending on the difficulty, raises PlayerCount.
 *
 * A leader is promoted (titleIndex 1..9) once the mean popularity and the number of
 * "promotable" buildings (units whose four cells lie inside the player's territory) are high
 * enough; the last promotion, or the defeat of every rival, ends the game.
 */
#include "recovered.h"

#define FIRST_BUILDING_UNIT 0xf8        /* units below this index are not buildings */
#define MAX_TITLE           9           /* titleIndex of the final rank */
#define NO_LEADER           0xff

#define SEASON_SPRING       0
#define SEASON_TURNS        15          /* turns per season; spring counts double (summer) */

#define TERRITORY_MASK      0x3000      /* the two territory bits of a GMapFlags cell */
#define TERRITORY_PLAYER    0x1000      /* faction 0's territory bit */

/* The nine "l<n>Cut2" handles (l1Cut2Ofs .. l9Cut2Seg): one per season group and season. */
#define SEASON_CUTS ((cte_t far * far *)&l1Cut2Ofs)

/* The far pointer a far_t variable holds. */
#define FAR_PTR(var) (*(void far * far *)&(var))

/* GPlayerTitles as [title - 1][gender]: "Baron ", "Baroness ", ... */
#define TITLE_NAMES ((char far * (*)[2])GPlayerTitles)

#define SCREEN_SEG          0xa000      /* uiNotify: draw straight to VGA memory */


/* 67e7:0000 */

/* 1 when no active leader of another faction is left. */
char season_rivalsDefeated(void)
{
  int i;

  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active != 0 && GLeaderSheets[i]->faction != 0) {
      return 0;
    }
  }
  return 1;
}


/* 67e7:004d */

/* Promote the player's leader to the next title and show the promotion screen.  The game is
   won (score stored, achievements shown) when no high score was saved yet and either
   PlayerIndex >= 2 with an alignment-2 leader and every rival defeated, or the final title is
   reached by an alignment-0 leader, or by an alignment-1 leader with every rival defeated.
   Returns 1 when promoted. */
char season_textHalflingCastle(unsigned char formatIndex)
{
  unsigned char leader;
  char won;
  char_sheet_t far *sheet;
  char name[80];
  char text[80];

  leader = manage_findFirstLeader();
  if (leader == NO_LEADER) {
    return 0;
  }
  sheet = GLeaderSheets[leader];
  if (sheet->titleIndex >= MAX_TITLE) {
    return 0;
  }
  sheet->titleIndex++;
  strcpy(text, TITLE_NAMES[sheet->titleIndex - 1][sheet->gender]);
  text[strlen(text) - 1] = 0;

  if (!GHighScoreSaved
      && ((PlayerIndex >= 2 && GLeaderSheets[leader]->alignment == 2
           && season_rivalsDefeated())
          || (GLeaderSheets[leader]->titleIndex >= MAX_TITLE
              && (GLeaderSheets[leader]->alignment == 0
                  || (GLeaderSheets[leader]->alignment == 1 && season_rivalsDefeated()))))) {
    won = 1;
  } else {
    won = 0;
  }

  if (won) {
    ovc40_showBackdropScreen(2, ovc15_capitalize(name, sheet->nameText), text, formatIndex);
  } else {
    ovc40_showBackdropScreen(0, ovc15_capitalize(name, sheet->nameText), text, formatIndex);
  }

  if (won) {
    stop_audio();
    CurMusicType = 0x54;
    play_sfx(0x54, 0);
    ovc38_storeScoreEntry();
    miceRestoreArea(&BlitRects[1]);
    stats_drawStatsPanel();
    say("Your may continue playing, but your score will not be recorded.");
    ovc38_showAchievements();
    ovc28_textHalflingCastle();
    ovc41_closeMenu();
    miceBlitRect(&BlitRects[1]);
    stop_audio();
    CurMusicType = 0xff;
  }
  return 1;
}


/* 67e7:026a */

/* An enemy leader `leaderIndex` was defeated: promote the player's leader, at most once per
   band (0 or 1, from the defeated leader's class level cap) for the two lower bands.  Returns
   season_textHalflingCastle's result, 0 when nothing happened. */
char season_checkEndGame(unsigned char leaderIndex)
{
  unsigned char band;
  unsigned char cls;

  if (!GLeaderSheets[leaderIndex]->faction) {
    return 0;
  }
  cls = GLeaderSheets[leaderIndex]->classStr;
  band = ovc30_compute1(AgntGs[cls].levelLimit);
  if (band <= 1) {
    if (promotionBandUsed[band] != 0) {
      return 0;
    }
    promotionBandUsed[band] = 1;
  }
  return season_textHalflingCastle(0);
}


/* 67e7:030a */

/* GPromotableCount = the number of the player's buildings lying in the player's territory. */
void season_countPromotable(void)
{
  unsigned char owner;
  unsigned char bldType;
  unsigned i;
  int x;
  int y;
  unsigned territory;
  int k;

  GPromotableCount = 0;
  for (i = FIRST_BUILDING_UNIT; i < GUnitCount; i++) {
    owner = GUnits[i].unitType;
    bldType = GUnits[i].bldType;
    if (!(BuildingTypes[bldType].flags2 & 0x60) && owner != NO_LEADER
        && !GLeaderSheets[owner]->faction) {
      x = alignUp4(GUnits[i].x);
      y = GUnits[i].y;
      territory = 0;
      for (k = 0; k < 4; k++) {
        territory |= GMapFlags[y][x + k - 2] & TERRITORY_MASK;
      }
      if (territory == TERRITORY_PLAYER) {
        GPromotableCount++;
      }
    }
  }
}


/* 67e7:042b */

/* Once per turn: promote the player's leader when popularity and buildings allow it. */
void season_maybePromote(void)
{
  unsigned char leader;

  season_countPromotable();
  leader = manage_findFirstLeader();
  if (leader == NO_LEADER || GLeaderSheets[leader]->titleIndex >= MAX_TITLE) {
    return;
  }
  if (manage_meanPopularity() < season_getDifficulty()) {
    return;
  }
  if (season_promotableThreshold() > GPromotableCount) {
    return;
  }
  if (season_textHalflingCastle(1)) {
    promotionCount++;
  }
}


/* 67e7:048f */

/* Promotable buildings needed for the next promotion: 50 more per promotion so far. */
int season_promotableThreshold(void)
{
  unsigned char leader;
  char_sheet_t far *sheet;

  leader = manage_findFirstLeader();
  if (leader == NO_LEADER) {
    return 0;
  }
  sheet = GLeaderSheets[leader];
  if (sheet->titleIndex >= MAX_TITLE) {
    return GPromotableCount;
  }
  return promotionCount * 50 + 50;
}


/* 67e7:04e5 */

/* Mean popularity needed for the next promotion, by difficulty (100 = unreachable). */
unsigned char season_getDifficulty(void)
{
  unsigned char leader;
  char_sheet_t far *sheet;

  leader = manage_findFirstLeader();
  if (leader == NO_LEADER) {
    return 100;
  }
  sheet = GLeaderSheets[leader];
  if (sheet->titleIndex >= MAX_TITLE) {
    return 100;
  }
  switch (Difficulty) {
  case 1:
    if (sheet->titleIndex <= 4) {
      return sheet->titleIndex * 2 + 53;
    }
    return sheet->titleIndex + 57;
  case 2:
    return sheet->titleIndex * 2 + 53;
  default:
    return sheet->titleIndex * 3 + 52;
  }
}


/* 67e7:058d */

/* Build the season palette in `dst` (768 bytes) from the panel palette `src`: entries 0xa0..0xcf
   come from the season's cut, 0xf0..0xfe are the season's colours at a quarter brightness, and
   outside the game a few fixed colours are set.  Returns the season's cut handle. */
cte_t far *calcSeasonPalette(void far *src, unsigned char far *dst)
{
  unsigned char seasonColors[3][45] = {
    { 0x43, 0x8B, 0x27, 0x3F, 0x7F, 0x2F, 0x43, 0x73, 0x37, 0x43, 0x67, 0x3B, 0x43, 0x5F, 0x3F,
      0xDF, 0xA3, 0x6F, 0xCF, 0x9B, 0x6F, 0xC3, 0x97, 0x6B, 0xB3, 0x93, 0x67, 0xA7, 0x8B, 0x67,
      0xC3, 0x7F, 0x63, 0xAF, 0x6B, 0x4F, 0x9B, 0x5F, 0x3B, 0x87, 0x4F, 0x2B, 0x73, 0x43, 0x1F },
    { 0xA3, 0xB3, 0x6F, 0x93, 0xA7, 0x6F, 0x87, 0x9B, 0x6F, 0x7F, 0x8F, 0x6F, 0x77, 0x83, 0x6F,
      0xDF, 0xC3, 0xAB, 0xCF, 0xB3, 0x9B, 0xC3, 0xA7, 0x8F, 0xB3, 0x9B, 0x83, 0xA7, 0x8F, 0x77,
      0xC3, 0x7F, 0x63, 0xAF, 0x6B, 0x4F, 0x9B, 0x5F, 0x3B, 0x87, 0x4F, 0x2B, 0x73, 0x43, 0x1F },
    { 0xDF, 0xD7, 0xE7, 0xCB, 0xBF, 0xDB, 0xB7, 0xAB, 0xCF, 0xA7, 0x97, 0xC3, 0x93, 0x87, 0xBB,
      0xDF, 0xD7, 0xE7, 0xCB, 0xBF, 0xDB, 0xB7, 0xAB, 0xCF, 0xA7, 0x97, 0xC3, 0x93, 0x87, 0xBB,
      0xC3, 0x7F, 0x63, 0xAF, 0x6B, 0x4F, 0x9B, 0x5F, 0x3B, 0x87, 0x4F, 0x2B, 0x73, 0x43, 0x1F }
  };
  void far *cutPalette;
  unsigned char colorA[3] = { 0x22, 0x24, 0x3F };
  unsigned char colorB[3] = { 0x29, 0x2C, 0x3F };
  unsigned char colorC[3] = { 0x3F, 0x00, 0x00 };
  unsigned char i;
  cte_t far *cut;

  _fmemmove(dst, src, 0x300);
  cut = SEASON_CUTS[seasonGroupBase + GSeason];
  cutPalette = stshLoadGfx(cut);
  _fmemmove(dst + 0x1e0, cutPalette, 0x90);
  _fmemmove(dst + 0x2d0, seasonColors[GSeason], 45);
  if (!GameRunning) {
    _fmemmove(dst + 0x2ac, colorA, 3);
    _fmemmove(dst + 0x2af, colorA, 3);
    _fmemmove(dst + 0x2b2, colorB, 3);
    _fmemmove(dst + 0x2b5, colorB, 3);
    _fmemmove(dst + 0x2be, colorC, 3);
  }
  for (i = 0; i < 45; i++) {
    dst[i + 0x2d0] = dst[i + 0x2d0] >> 2;
  }
  return cut;
}


/* 67e7:073e */

/* Advance the season clock by one turn and handle a change of season. */
void updSeason(void)
{
  unsigned char season;
  unsigned char rank;
  void far *panel;
  unsigned char oldSeason;
  char text[80];
  char far *names[3] = { "spring", "fall", "winter" };
  unsigned char palette[768];

  oldSeason = GSeason;
  season = GSeason;
  GTimeLo++;
  if (GTimeHi != 0 && !season && GTimeLo < SEASON_TURNS) {
    GTimeLo = SEASON_TURNS;
    GTimeHi = 0;
  }
  if (!GSeason) {
    if (GTimeHi != 0 || GTimeLo >= 2 * SEASON_TURNS) {
      season++;
      GTimeLo = 0;
    }
  } else {
    if (GTimeHi != 0 || GTimeLo >= SEASON_TURNS) {
      season++;
      GTimeLo = 0;
    }
  }
  if (season >= 3) {
    season = SEASON_SPRING;
  }
  if (oldSeason != season || (!season && GTimeLo == SEASON_TURNS)) {
    if (!season && GTimeLo == 0) {
      GYear++;
    }
    panel = stshLoadGfx(FAR_PTR(Lbm_nwpanel1));
    calcSeasonPalette(panel, palette);
    ovc40_fadePaletteToBlack(palette);
    miceRestoreArea(&BlitRects[1]);
    GSeason = season;
    ovc41_teardownGame(0);
    miceBlitRect(&BlitRects[1]);
    if (!season && GTimeLo == SEASON_TURNS) {
      uiNotify("The season has changed to summer.", SCREEN_SEG);
    } else {
      uiNotify(stsprintf(text, "The season has changed to %s.", names[season]), SCREEN_SEG);
    }
    panel = stshLoadGfx(FAR_PTR(Lbm_nwpanel1));
    calcSeasonPalette(panel, palette);
    setSeasonPalette(palette);
    GTimeHi = 0;

    /* 0 = spring, 1 = summer, 2 = fall, 3 = winter */
    if (!season && GTimeLo == SEASON_TURNS) {
      rank = 1;
    } else if (!season) {
      rank = 0;
    } else {
      rank = season + 1;
    }
    season_repairBuildings(rank);

    if (PlayerCount < 100) {
      switch (Difficulty) {
      case 1:
        if (!rank) {
          PlayerCount++;
        }
        break;
      default:
        if (rank & 1) {
          PlayerCount++;
        }
        break;
      case 3:
        PlayerCount++;
        break;
      }
    }
  }
}


/* 67e7:09b9 */

/* 1 when the four cells right of unit `unitIndex` are all in `leader`'s faction territory. */
char season_unitInsideTerritory(int unitIndex, unsigned char leader)
{
  int x;
  int y;
  unsigned territory;
  int k;

  x = alignUp4(GUnits[unitIndex].x);
  y = GUnits[unitIndex].y;
  territory = 0;
  for (k = 0; k < 4; k++) {
    territory |= GMapFlags[y][x + k - 2] & TERRITORY_MASK;
  }
  if (TERRITORY_PLAYER << GLeaderSheets[leader]->faction == territory) {
    return 1;
  }
  return 0;
}


/* 67e7:0a5c */

/* At the start of quarter `rank` (0 spring .. 3 winter) restore every damaged building
   (level < 8) inside its owner's territory, for the leaders whose tailA5 count reaches the
   quarter's threshold, and report how many were repaired. */
void season_repairBuildings(unsigned char rank)
{
  /* minimum tailA5 per quarter (a struct: the original copies it as one 4-byte value) */
  struct { unsigned char t[4]; } thresholds = { { 1, 3, 2, 4 } };
  unsigned char leader;
  char text[120];
  unsigned i;
  unsigned count;

  count = 0;
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (thresholds.t[rank] > GLeaderSheets[leader]->tailA5) {
      continue;
    }
    for (i = FIRST_BUILDING_UNIT; i < GUnitCount; i++) {
      if (GUnits[i].unitType == leader && GUnits[i].level < 8
          && season_unitInsideTerritory(i, leader)) {
        GUnits[i].level = 8;
        count++;
      }
    }
  }
  if (count > 0) {
    inputUpdate(0x24);
    uiNotify(stsprintf(text, "%d building%s repaired.", count, ovc41_pluralSuffix(count)),
             SCREEN_SEG);
  }
}
