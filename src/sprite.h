/* Prototypes of sprite. */
#ifndef SPRITE_H
#define SPRITE_H
spr_t far *stshRleAnims(uint8_t far *pic, anm_t far *anms, uint16_t nanims);
spr_t far *stshSprite(int16_t file_id, anm_t far *anms, uint16_t nanims, bool grab);
void allocSprSeqs(void);
void stshInitSprites(bool grab);
void agnt_clear(void);
void sprite_fillGridColumn(uint16_t x);
void sprite_clearVisited(void);
void sprite_refreshAgentGrid(void);
void sprite_removeEntity(uint16_t index);
bool sprite_findEntityAt(int16_t x, uint16_t y);
entity_t far *sprite_spawnEntity(uint16_t x, uint16_t y, uint16_t destX, uint16_t destY,
                                uint8_t gindex, uint8_t count, uint8_t party);
void sprite_spawnAgentFromUnit(int16_t index, uint8_t gindex, char party);
void sprite_splitEntity(int16_t index);
char far *sprite_copyTextCapitalized(char far *text);
char far *sprite_capitalize(char far *dst, char far *src);
void stshStoreSprite(spr_t far *spr, anm_t far *anms, int16_t nanims);
bool sprite_ownsFullRow(uint8_t index);
uint8_t sprite_agentBaseY(agnt_t far *a);
bool sprite_tryRandomMove(agnt_t far *a, int16_t side, bool keepPos, bool randomY);
bool sprite_addEntityAgent(int16_t owner, int16_t side, bool randomY);
uint8_t sprite_rollLevelHitPoints(entity_t far *e);
int32_t sprite_applyXpBonus(entity_t far *e, int32_t xp);
bool sprite_cellWindowFlagged(void);
void sprite_positionCrosshair(void);
bool sprite_selectLeftmostAgent(void);
bool sprite_selectRightmostAgent(void);
bool sprite_selectNextAgent(void);
bool sprite_selectPrevAgent(void);
uint16_t sprite_pickBusyLeaderEntity(void);
#endif
