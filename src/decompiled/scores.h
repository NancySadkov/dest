/* Prototypes of scores. */
#ifndef SCORES_H
#define SCORES_H
void scores_loadHighScores(char far * far *scores);
void scores_saveHighScores(char far * far *scores);
void scores_freeScoreTable(char far * far *scores);
void scores_showAchievements(void);
unsigned char scores_scoreBeaten(char far *entry, char far *other);
void scores_storeScoreEntry(void);
#endif
