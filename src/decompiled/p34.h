/* Prototypes of ovc34_unit. */
#ifndef P34_H
#define P34_H
int __cdecl16far unit_buildingValue(int unitIndex);
void __cdecl16far unit_markVisibility(void);
uint __cdecl16far keyprocessor_handleCursorKeys(uint16_t *cursorX,uint16_t *cursorY,uint8_t *input);
void __cdecl16far ui_textDefineRegionCommand(byte menuIndex);
void __cdecl16far unit_deleteSquareAt(byte menuIndex,uint16_t x,int y);
void __cdecl16far unit_setEntityState(char state,int entityIndex,uint16_t unitFlags,uint16_t unitFlagsSeg);
#endif
