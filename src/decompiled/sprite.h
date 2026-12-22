/* Prototypes of sprite. */
#ifndef SPRITE_H
#define SPRITE_H
spr_t far *stshRleAnims(uint8_t far *pic, anm_t far *anms, uint16_t nanims);
spr_t far *stshSprite(int16_t file_id, anm_t far *anms, uint16_t nanims, bool grab);
void allocSprSeqs(void);
void stshInitSprites(bool grab);
void agnt_clear(void);
void ovc15_fillGridColumn(uint16_t x);
void ovc15_clearVisited(void);
void ovc15_refreshAgentGrid(void);
void ovc15_removeEntity(uint16_t index);
bool ovc15_findEntityAt(int16_t x, uint16_t y);
entity_t far *ovc15_spawnEntity(uint16_t x, uint16_t y, uint16_t destX, uint16_t destY,
                                uint8_t gindex, uint8_t count, uint8_t party);
void ovc15_spawnAgentFromUnit(int16_t index, uint8_t gindex, char party);
void ovc15_splitEntity(int16_t index);
char far *ovc15_copyTextCapitalized(char far *text);
char far *ovc15_capitalize(char far *dst, char far *src);
void stshStoreSprite(spr_t far *spr, anm_t far *anms, int16_t nanims);
bool ovc15_ownsFullRow(uint8_t index);
uint8_t ovc15_agentBaseY(agnt_t far *a);
bool ovc15_tryRandomMove(agnt_t far *a, int16_t side, bool keepPos, bool randomY);
bool ovc15_addEntityAgent(int16_t owner, int16_t side, bool randomY);
uint8_t ovc15_rollLevelHitPoints(entity_t far *e);
int32_t ovc15_applyXpBonus(entity_t far *e, int32_t xp);
bool ovc15_cellWindowFlagged(void);
void ovc15_positionCrosshair(void);
bool ovc15_selectLeftmostAgent(void);
bool ovc15_selectRightmostAgent(void);
bool ovc15_selectNextAgent(void);
bool ovc15_selectPrevAgent(void);
uint16_t ovc15_pickBusyLeaderEntity(void);
#endif
