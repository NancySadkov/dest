/* Prototypes of ovc27_combat. */
#ifndef P27_H
#define P27_H
void __cdecl16far ovc27_intelAttackingNotice(int x1,int y1,int x2,int y2,int *rectOfs);
void __cdecl16far ovc27_drawDitherLine(int x1,int y1,int x2,int y2,brect_t *rect,byte rectSeg);
uint __cdecl16far ovc27_compute1(agnt_t far *agnt,int param,uint16_t arg3,uint16_t arg4);
int __cdecl16far ovc27_rollAgainstStat(agnt_t far *agnt,byte mode,uint16_t arg3,uint16_t arg4);
uint __cdecl16far ovc27_rollAgainstLevel(agnt_t far *agnt,uint32_t reqRecord,int agntIndex);
int __cdecl16far ovc27_levelRoll(byte level,byte threshold);
uint __cdecl16far ovc27_compute2(agnt_t far *agnt,int param,uint16_t arg3,uint16_t arg4);
uint __cdecl16far ovc27_pickRandomTarget(agnt_t far *agnt);
uint __cdecl16far ovc27_spellNotice(int agntIndex);
void __cdecl16far ovc27_drawAimSprite(int agntIndex,brect_t *rect,uint16_t type);
uint __cdecl16far ovc27_spellHalfDamage(agnt_t far *agnt);
uint __cdecl16far ovc27_breathHalfDamage(agnt_t far *agnt);
void __cdecl16far ovc27_textTakesHalfDamage3(agnt_t far *agnt,uint16_t agntIndex,uint16_t arg3,uint16_t arg4);
agnt_t far * __cdecl16far ovc27_findMatchingAgent(agnt_t far *agnt,byte recIndex,byte maxLevel,int far *cursor);
int __cdecl16far ovc27_rollToHitEntity(uint32_t agnt,byte column);
bool __cdecl16far ovc27_rollToHitAgent(agnt_t far *agnt,byte column);
char __cdecl16far ovc27_compute3(agnt_t far *agnt,char frames);
uint __cdecl16far ovc27_applyDamageOrSettle(uint16_t ptrOfs,uint16_t ptrSeg,agnt_t far *agnt,uint8_t frames,uint16_t arg5,uint16_t arg6);
#endif
