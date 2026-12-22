/*
 * scores.c, overlay 38 - the "Great Achievements" high-score table (high.txt).
 * original: 68ac:0000 - 68ac:05ef (6 functions)
 *
 * The table holds SCORE_SLOTS lines, best first, each "<rank><title><name>@<strongholds>":
 * <rank> is a character that grows with the leader's title, <strongholds> the number of enemy
 * strongholds destroyed.  In memory it is an array of far string pointers (NULL = empty).
 */
#include "recovered.h"

#define SCORE_SLOTS     6
#define SCORE_SEP       '@'     /* separates the displayed name from the stronghold count */
#define SCORE_NAME_MAX  0x4f
#define RANK_CHAR_BASE  0x2f    /* rank character = titleIndex + RANK_CHAR_BASE */

#define SCORE_LEFT      0x16
#define SCORE_COUNT_X   0xc2
#define SCORE_ROW0_Y    0x2a
#define SCORE_ROW_H     0xf
#define SCORE_WIDTH     0xde
#define COLOR_HEADING   7
#define COLOR_ENTRY     8

#define MENU_ITEMS      10
#define MENU_DONE       7       /* the only item of the closing menu */

#define FONT03 FAR_T_AS(unsigned char, Font03)


/* 68ac:0000 */

/* Read the table from high.txt, or clear it when the file cannot be opened. */
void scores_loadHighScores(char far * far *scores)
{
  char path[80];
  int16_t fd;
  int16_t i;

  fd = open_wait_unlock_and_disk(stsprintf(path, "%shigh.txt", GWorkDir));
  if (fd >= 0) {
    for (i = 0; i < SCORE_SLOTS; i++) {
      scores[i] = saveui_readLine(fd);
    }
    close(fd);
  } else {
    for (i = 0; i < SCORE_SLOTS; i++) {
      scores[i] = 0;
    }
  }
}


/* 68ac:008a */

/* Write the non-empty entries of the table to high.txt. */
void scores_saveHighScores(char far * far *scores)
{
  char path[80];
  int16_t fd;
  int16_t i;

  fd = creat_wait_unlock_and_disk(stsprintf(path, "%shigh.txt", GWorkDir));
  if (fd >= 0) {
    for (i = 0; i < SCORE_SLOTS; i++) {
      if (scores[i] != 0) {
        saveui_writeLine(fd, scores[i]);
      }
    }
    close(fd);
  }
}


/* 68ac:00fd */

/* Free every entry and then the table itself. */
void scores_freeScoreTable(char far * far *scores)
{
  int16_t i;

  for (i = 0; i < SCORE_SLOTS; i++) {
    if (scores[i] != 0) {
      stshFree(scores[i]);
    }
  }
  stshFree(scores);
}


/* 68ac:0148 */

/* Show the high-score table until "Done" is chosen. */
void scores_showAchievements(void)
{
  char far *p;
  char far * far *scores;
  char name[80];
  char far *items[MENU_ITEMS];
  int16_t row;
  int16_t n;

  scores = stshAlloc(SCORE_SLOTS * sizeof(char far *));
  scores_loadHighScores(scores);
  saveui_blitPanel();
  TextBlitX = SCORE_LEFT;
  TextBlitY = 0xb;
  blitText("Great Achievements", FONT03, SCORE_WIDTH, COLOR_HEADING);
  TextBlitX = SCORE_LEFT;
  TextBlitY = 0x1a;
  blitText("Name", FONT03, SCORE_WIDTH, COLOR_HEADING);
  TextBlitX = 0xae;
  blitText("Enemies", FONT03, SCORE_WIDTH, COLOR_HEADING);
  for (row = 0; row < SCORE_SLOTS; row++) {
    TextBlitX = SCORE_LEFT;
    TextBlitY = row * SCORE_ROW_H + SCORE_ROW0_Y;
    if (scores[row] != 0) {
      p = scores[row];
      p++;                              /* skip the rank character */
      for (n = 0; n < SCORE_NAME_MAX && *p != SCORE_SEP && *p != '\0'; n++) {
        name[n] = *p;
        p++;
      }
      name[n] = '\0';
      blitText(name, FONT03, SCORE_WIDTH, COLOR_ENTRY);
      TextBlitX = SCORE_COUNT_X;
      if (*p == SCORE_SEP) {
        p++;
      }
      blitText(p, FONT03, SCORE_WIDTH, COLOR_ENTRY);
    }
  }
  _fmemset(items, 0, sizeof(items));
  items[MENU_DONE] = "Done";
  uiMenu(0, items, MENU_DONE + 1);
  scores_freeScoreTable(scores);
  saveui_blitPanel();
}


/* 68ac:0339 */

/* 1 when table entry `other` ranks strictly above the current game, whose line is `entry`:
   a higher rank character, or the same rank and more strongholds destroyed than
   strongholdsDestroyed.  An empty slot never does. */
unsigned char scores_scoreBeaten(char far *entry, char far *other)
{
  unsigned char entryRank;
  unsigned char otherRank;
  uint16_t destroyed;

  if (other == 0) {
    return 0;
  }
  entryRank = *entry;
  otherRank = *other;
  if (entryRank < otherRank) {
    return 1;
  }
  if (entryRank > otherRank) {
    return 0;
  }
  destroyed = 0;
  while (*other != '\0' && *other != SCORE_SEP) {
    other++;
  }
  if (*other == SCORE_SEP) {
    other++;
  }
  if (isdigit(*other)) {
    destroyed = *other - '0';
    other++;
    if (isdigit(*other)) {
      destroyed = destroyed * 10 + *other - '0';
    }
  }
  if (strongholdsDestroyed < destroyed) {
    return 1;
  }
  return 0;
}


/* 68ac:03fc */

/* Enter the first surviving leader into the high-score table (once per game). */
void scores_storeScoreEntry(void)
{
  unsigned char leader;
  char far * far *scores;
  char line[200];
  int16_t slot;

  if (GHighScoreSaved != 0) {
    return;
  }
  leader = manage_findFirstLeader();
  if (leader == 0xff) {
    return;
  }
  scores = stshAlloc(SCORE_SLOTS * sizeof(char far *));
  scores_loadHighScores(scores);
  if (scores[SCORE_SLOTS - 1] != 0) {
    stshFree(scores[SCORE_SLOTS - 1]);
  }
  sprintf(line, "%c%s%s@%d", GLeaderSheets[leader]->titleIndex + RANK_CHAR_BASE,
          manage_playerTitle(GLeaderSheets[leader]), GLeaderSheets[leader]->nameText,
          strongholdsDestroyed);
  for (slot = SCORE_SLOTS - 1; slot > 0; slot--) {
    if (scores_scoreBeaten(line, scores[slot - 1])) {
      break;
    }
    scores[slot] = scores[slot - 1];
  }
  scores[slot] = stshAlloc(strlen(line) + 1);
  strcpy(scores[slot], line);
  scores_saveHighScores(scores);
  scores_freeScoreTable(scores);
  GHighScoreSaved = 1;
}
