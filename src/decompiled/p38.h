/* Prototypes of ovc38_scores. */
#ifndef P38_H
#define P38_H
void ovc38_loadHighScores(char far * far *scores);
void ovc38_saveHighScores(char far * far *scores);
void ovc38_freeScoreTable(char far * far *scores);
void ovc38_showAchievements(void);
unsigned char ovc38_scoreBeaten(char far *entry, char far *other);
void ovc38_storeScoreEntry(void);
#endif
