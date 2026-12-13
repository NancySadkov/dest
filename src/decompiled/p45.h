/* Prototypes of ovc45_unitinfo. */
#ifndef P45_H
#define P45_H
byte __cdecl16far ovc45_getUnitType(int x,int y);
short __cdecl16far ovc45_getUnitIndex(int x,int y);
uint __cdecl16far ovc45_findLowestSlot(int slotMin,int x,uint16_t y,uint *entityIndexOut);
char * __cdecl16far ovc45_findEntityAt(uint16_t x,uint16_t y,uint *foundIndex,uint8_t *foundFlagOut,char foundFlag);
uint16_t __cdecl16far ovc45_textChoosePartyBuild(uint16_t x,uint16_t y,int *entityIndexPtr,uint16_t arg4);
uint8_t __cdecl16far ovc45_cellFlagged(int x,int y);
bool __cdecl16far ovc45_cellFullyFlagged(int x,int y);
int __cdecl16far ovc45_cellBelowBlocked(int x,int y);
uint __cdecl16far ovc45_compute1(byte bldType,int x,int y);
uint16_t __cdecl16far ovc45_scaleTenth(uint8_t partyIndex,uint16_t arg2,uint16_t arg3);
int __cdecl16far ovc45_rankPercent(byte partyIndex);
long __cdecl16far ovc45_compute3(byte partyIndex);
void __cdecl16far ovc45_payFromGold(byte partyIndex,uint goldLo,int goldHi);
uint __cdecl16far ovc45_compute4(int x,uint16_t y,uint16_t arg3);
uint __cdecl16far ovc45_compute5(void);
bool __cdecl16far ovc45_textArena2(byte bldType);
uint __cdecl16far ovc45_buildPlacementMessage(uint x,uint16_t y,int entityIndex,uint16_t reserved,char flag);
uint __cdecl16far ovc45_randomForClass(int entityIndex);
void __cdecl16far ovc45_textDone(char foundFlag,byte bldType,int entityIndex,uint16_t x,uint16_t outFlag,uint16_t outFlagSeg,uint16_t arg7,uint16_t arg8);
bool __cdecl16far ovc45_compute6(uint16_t value);
void __cdecl16far ovc45_textDone2(char foundFlag,byte bldType,int entityIndex,uint16_t x,uint16_t outFlag,uint16_t outFlagSeg,uint16_t arg7,uint16_t arg8);
uint __cdecl16far ovc45_unitTypeBelow(int far *x);
int __cdecl16far ovc45_cellFlagState(int x,int y);
uint8_t __cdecl16far ovc45_compute7(byte a,byte b);
bool __cdecl16far ovc45_showLandInfo(int screenX,uint16_t y);
uint8_t __cdecl16far ovc45_compute8(byte partyIndex);
char * __cdecl16far ovc45_costOrIncomeLabel(int amount);
uint __cdecl16far ovc45_cellGeometryOk(char mode,uint x,int y);
#endif
