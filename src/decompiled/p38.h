/* Prototypes of ovc38_scores. */
#ifndef P38_H
#define P38_H
void __cdecl16far ovc38_loadHighScores(far_t entries);
void __cdecl16far ovc38_saveHighScores(far_t entries);
void __cdecl16far ovc38_freeScoreTable(far_t handle);
void __cdecl16far ovc38_showAchievements(void);
int16_t __cdecl16far ovc38_scan1(char far *s1,char far *s2);
void __cdecl16far ovc38_storeScoreEntry(void);
#endif
