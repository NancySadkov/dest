/* Prototypes of ovc23_bldrec. */
#ifndef P23_H
#define P23_H
uint16_t __cdecl16far ovc23_textAdlibNone(void);
undefined1 __cdecl16far ovc23_tickRecordsAt(uint16_t x,int y,char excluded,uint16_t arg4);
bool __cdecl16far ovc23_isCursorAt(uint16_t x,int y);
int __cdecl16far ovc23_shadeCornerBR(int x,int bldType);
int __cdecl16far ovc23_shadeCornerBR2(int x,int step);
void __cdecl16far ovc23_textBuildThfres01Lbm(far_t dst);
int __cdecl16far ovc23_isLargeBuilding(int x,int y);
void __cdecl16far ovc23_setCursorFlag(int x,int y);
uint __cdecl16far ovc23_neighbourAllowsDir(int x,int y,byte dir);
bool __cdecl16far ovc23_textConstructionAbandoned(int x,int y,byte dir);
void __cdecl16far ovc23_rebuildDirectionFlags(int x,int y);
void __cdecl16far ovc23_placeBuilding(int x,int y,byte bldType,uint8_t unitType);
void __cdecl16far ovc23_removeRecord(int recordIndex);
void __cdecl16far createConstructionRecord(byte bldType,int x,int y,uint8_t *outFlag,char partyIndex,uint16_t arg6,uint16_t arg7,uint16_t arg8,uint16_t arg9,uint16_t arg10);
void __cdecl16far createConstructionRecordFar(byte bldType,int x,int y,uint8_t *outFlag,byte outFlagSeg,char partyIndex,uint16_t arg7,uint16_t arg8,uint16_t arg9);
void __cdecl16far ovc23_drawBuildingFrame(int x,int y,int recordIndex,brect_t *rect,uint16_t type);
void __cdecl16far ovc23_drawBuildingFrame2(int x,int y,int recordIndex,brect_t *rect,uint16_t type);
uint __cdecl16far ovc23_findRecordAt(int x,int y,uint16_t arg3);
void __cdecl16far ovc23_abandonConstruction(int recordIndex);
void __cdecl16far OVC23_55fe_29a2_entry(void);
uint __cdecl16far ovc23_compute1(int x,int y,byte bldType,uint8_t unitType);
int __cdecl16far ovc23_findClearColumn(int x,int y);
int __cdecl16far ovc23_compute2(int x,uint16_t y);
void __cdecl16far ovc23_drownUnitsAt(uint16_t x,uint16_t y);
byte __cdecl16far ovc23_countRecordsByKind(byte amount,byte partyIndex,int recordIndex);
uint __cdecl16far alignUp4(int value);
#endif
