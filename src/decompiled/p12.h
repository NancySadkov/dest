/* Prototypes of ovc12_agnt. */
#ifndef P12_H
#define P12_H
bool __cdecl16far agnt_isAnimating(void);
uint16_t __cdecl16far agnt_compute1(int y);
int __cdecl16far agnt_clampX(int x);
undefined1 __cdecl16far agnt_compute3(agnt_t far *agnt);
bool __cdecl16far agnt_compute4(char *flag);
undefined1 __cdecl16far agnt_computeFrameExtents(agnt_t far *agnt,uint8_t *result,uint16_t arg3);
undefined1 __cdecl16far agnt_findPlacementCell(agnt_t far *agnt,byte *out);
bool __cdecl16far agnt_directionTo(agnt_t far *agnt,uint16_t *xDir,uint16_t *yDir,uint16_t *distance);
void __cdecl16far agnt_resetRecord(agnt_t far *agnt);
void __cdecl16far agnt_compute5(agnt_t far *agnt);
void __cdecl16far agnt_advanceAnimFrame(agnt_t far *agnt,uint16_t arg2);
char far * __cdecl16far agnt_statusText(agnt_t far *agnt,char *text,uint16_t arg3);
uint16_t __cdecl16far agnt_abilityModifier(byte partyIndex,byte abilityIndex);
byte __cdecl16far agnt_compute8(agnt_t far *agnt,uint16_t arg2);
byte __cdecl16far agnt_compute9(agnt_t far *agnt,uint16_t arg2);
byte __cdecl16far agnt_compute10(agnt_t far *agnt,uint16_t arg2);
byte __cdecl16far agnt_compute11(agnt_t far *agnt,uint16_t arg2);
undefined1 __cdecl16far agnt_canAct(agnt_t far *agnt,uint16_t arg2);
uint __cdecl16far agnt_compute12(agnt_t far *a,agnt_t far *b,uint16_t arg3,uint16_t arg4,uint16_t arg5);
void __cdecl16far agnt_setAnimation(agnt_t far *agnt, anm_t far *anim, stg_tmp_t *sprite, uint16_t arg4, uint16_t arg5, uint16_t arg6, uint16_t arg7);
void __cdecl16far agnt_drawSpriteFrame(byte index,brect_t *rect,uint16_t type);
void __cdecl16far agnt_compute13(agnt_t far *agnt,uint16_t arg2);
void __cdecl16far agnt_remapGridRefs(uint fromIndex,int toIndex);
void __cdecl16far agnt_removeFromGrid(uint agntIndex);
void __cdecl16far agnt_shiftGridIndices(int agntIndex);
uint __cdecl16far agnt_sortByY(int agntIndex);
void __cdecl16far agnt_releaseEntity(entity_t *ptr,uint16_t arg2);
void __cdecl16far agnt_freeAudioCuts(void);
void __cdecl16far agnt_drawCursorFrame(void);
byte __cdecl16far agnt_compute14(byte level);
int __cdecl16far agnt_compute15(byte rank,uint8_t level);
uint __cdecl16far agnt_acquireTarget(agnt_t far *agnt,char *agntIndex,uint16_t arg3);
void __cdecl16far agnt_blitCrossFrame(void);
undefined1 __cdecl16far agnt_compute16(agnt_t far *a,agnt_t far *b);
#endif
