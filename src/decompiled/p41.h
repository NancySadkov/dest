/* Prototypes of ovc41_main. */
#ifndef P41_H
#define P41_H
uint16_t __cdecl16far ovc41_pluralSuffix(int count);
uint16_t __cdecl16far ovc41_compute2(int count);
void __cdecl16far ovc41_compute3(uint32_t view);
void __cdecl16far ovc41_compute4(agnt_t far *agnt,byte flag,byte pad,agnt_t far *other,uint16_t arg5,uint16_t arg6,uint16_t arg7,uint16_t arg8);
void __cdecl16far ovc41_markAgentDead(agnt_t far *agnt);
void __cdecl16far OVC41_6a8f_01e7_entry(agnt_t far *agnt,uint16_t arg2);
void __cdecl16far ovc41_advanceAnimFrame(agnt_t far *agnt,uint16_t arg2);
void __cdecl16far ovc41_removeAgent(uint agntIndex,int notify,uint16_t arg3);
uint16_t __cdecl16far ovc41_itemNameOfs(byte menuIndex,int gfxVariant);
char * __cdecl16far ovc41_isAre(int count);
void __cdecl16far ovc41_unitStatusText(byte menuIndex);
void __cdecl16far ovc41_debugDumpGrids(void);
uint __cdecl16far ovc41_settleAgentCombat(agnt_t far *a,agnt_t far *b,uint16_t arg3);
void __cdecl16far ovc41_flagAgents(void);
void __cdecl16far ovc41_paralyzeNearbyAgents(int agntIndex);
void __cdecl16far ovc41_placeTargetOf(int agntIndex);
uint16_t __cdecl16far ovc41_compute6(byte rank,uint8_t level);
void __cdecl16far ovc41_rollStatDice(byte rank,uint8_t level);
int __cdecl16far ovc41_compute8(byte rank,uint8_t level);
int __cdecl16far ovc41_turnUndeadNotice(agnt_t far *agnt);
void __cdecl16far ovc41_buildingNotice(char delta);
void __cdecl16far dbgPromoteEnemy(void);
void __cdecl16far ovc41_teardownGame(char playSound);
void __cdecl16far ovc41_enterLeaderView(void);
void __cdecl16far ovc41_scrollBackdrop(uint8_t dir,uint16_t coarse);
void __cdecl16far ovc41_cannotSeeTerrainNotice(void);
void __cdecl16far uiMainMenu(void);
void __cdecl16far ovc41_initIndexPerms(void);
void __cdecl16far ovc41_removeIndexPerm(uint removedIndex);
void __cdecl16far ovc41_redrawMenuRow(uint menuIndex);
undefined1 __cdecl16far ovc41_textParalyzed(agnt_t far *source,agnt_t far *victim,uint strength,uint16_t arg4,uint16_t arg5,uint16_t arg6);
byte * __cdecl16far ovc41_textOnlyPlaceSingle(agnt_t far *agntPtr,int agntIndex);
void __cdecl16far ovc41_specialAttack(agnt_t far *agnt,int targetIndex,uint16_t arg3,uint16_t arg4);
void __cdecl16far ovc41_resolveSpecialAttack(agnt_t far *agnt,uint16_t param);
void __cdecl16far ovc41_settleAgents(void);
int __cdecl16far ovc41_growthForLevel(agnt_t far *agnt,uint16_t arg2);
#endif
