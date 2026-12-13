/* Prototypes of ovc15_sprite. */
#ifndef P15_H
#define P15_H
spr_t far * __cdecl16far stshRleAnims(uint8_t far *src,anm_t far *anms,uint16_t nanims);
spr_t far * __cdecl16far stshSprite(int16_t file_id,anm_t far *anms,uint16_t nanims,uint8_t grab);
void __cdecl16far allocSprSeqs(void);
void __cdecl16far stshInitSprites(bool grab);
void __cdecl16far agnt_clear(void);
void __cdecl16far ovc15_fillGridColumn(uint vramOfs);
void __cdecl16far ovc15_clearVisited(void);
void __cdecl16far ovc15_refreshAgentGrid(void);
void __cdecl16far ovc15_removeEntity(uint entityIndex);
uint __cdecl16far ovc15_findEntityAt(uint16_t x,uint16_t y);
void __cdecl16far ovc15_spawnAgentFromUnit(int entityIndex,byte gindex,char partySlot);
void __cdecl16far ovc15_splitEntity(int entityIndex);
char far * __cdecl16far ovc15_capitalize(char far *dst,char far *src);
void __cdecl16far stshStoreSprite(spr_t far *spr,anm_t far *anms,uint16_t nanims);
uint16_t __cdecl16far ovc15_ownsFullRow(byte agntIndex);
uint16_t __cdecl16far ovc15_compute1(uint16_t *agnt);
int __cdecl16far ovc15_tryRandomMove(agnt_t far *agnt,int xSide,char keepPos,char randomY);
bool __cdecl16far ovc15_textArena(int owner,int dir,uint8_t flag);
uint8_t __cdecl16far ovc15_textView(agnt_t far *agnt);
long __cdecl16far ovc15_textError(agnt_t far *agnt,long value);
bool __cdecl16far ovc15_cellWindowFlagged(void);
void __cdecl16far ovc15_positionCrosshair(void);
bool __cdecl16far ovc15_selectLeftmostAgent(void);
bool __cdecl16far ovc15_selectRightmostAgent(void);
bool __cdecl16far ovc15_textArena4(void);
bool __cdecl16far ovc15_textArena5(void);
uint __cdecl16far ovc15_pickBusyLeaderEntity(void);
#endif
