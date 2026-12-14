/* Prototypes of ovc15_sprite. */
#ifndef P15_H
#define P15_H
spr_t far *stshRleAnims(uint8_t far *pic, anm_t far *anms, unsigned nanims);
spr_t far *stshSprite(int file_id, anm_t far *anms, unsigned nanims, bool grab);
void allocSprSeqs(void);
void stshInitSprites(bool grab);
void agnt_clear(void);
void ovc15_fillGridColumn(unsigned x);
void ovc15_clearVisited(void);
void ovc15_refreshAgentGrid(void);
void ovc15_removeEntity(unsigned index);
bool ovc15_findEntityAt(int x, unsigned y);
entity_t far *ovc15_spawnEntity(unsigned x, unsigned y, unsigned destX, unsigned destY,
                                uint8_t gindex, uint8_t count, uint8_t party);
void ovc15_spawnAgentFromUnit(int index, uint8_t gindex, char party);
void ovc15_splitEntity(int index);
char far *ovc15_copyTextCapitalized(char far *text);
char far *ovc15_capitalize(char far *dst, char far *src);
void stshStoreSprite(spr_t far *spr, anm_t far *anms, int nanims);
bool ovc15_ownsFullRow(uint8_t index);
uint8_t ovc15_agentBaseY(agnt_t far *a);
bool ovc15_tryRandomMove(agnt_t far *a, int side, bool keepPos, bool randomY);
bool ovc15_addEntityAgent(int owner, int side, bool randomY);
uint8_t ovc15_rollLevelHitPoints(entity_t far *e);
long ovc15_applyXpBonus(entity_t far *e, long xp);
bool ovc15_cellWindowFlagged(void);
void ovc15_positionCrosshair(void);
bool ovc15_selectLeftmostAgent(void);
bool ovc15_selectRightmostAgent(void);
bool ovc15_selectNextAgent(void);
bool ovc15_selectPrevAgent(void);
unsigned ovc15_pickBusyLeaderEntity(void);
#endif
