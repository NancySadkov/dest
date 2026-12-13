/* Prototypes of ovc33_stats. */
#ifndef P33_H
#define P33_H
char __cdecl16far stats_compute1(agnt_t far *agnt);
uint8_t __cdecl16far stats_compute2(agnt_t far *agnt);
void __cdecl16far stats_drawStatsPanel(void);
undefined1 __cdecl16far stats_compute3(agnt_t far *agnt);
void __cdecl16far stats_drawPortrait(agntG_t far *gdata,byte portraitIndex,int palette);
char * __cdecl16far agntCopyNthField(uint8_t filed_index,char *dst,char *src);
char * __cdecl16far agntGetWeaponName(char *dst,uint8_t atype,bool magical,uint8_t field_index,int32_t agent);
far_t * __cdecl16far stats_textRingProt(char *dst,uint16_t src,uint16_t term,far_t ringValue);
char __cdecl16far stats_compute4(agnt_t far *agnt,uint16_t arg2);
char * __cdecl16far stats_formatThousands(char *text,uint32_t value);
void __cdecl16far drawAgntStats(agnt_t far *agnt,far_t cmap,uint16_t arg3);
char * __cdecl16far stats_readyStatusText(byte agntIndex,char *text);
void __cdecl16far stats_clearEntityFlag(char partyIndex);
void __cdecl16far stats_unreadyNotice(byte agnt_id);
uint __cdecl16far stats_isCursorUnitAtRest(int entityIndex);
void __cdecl16far stats_setAgentBase(byte agntIndex);
void __cdecl16far stats_calledAwayNotice(byte agntIndex);
undefined1 __cdecl16far stats_nextAgentByOwner(byte agntIndex);
undefined1 __cdecl16far stats_prevAgentByOwner(byte agntIndex);
void __cdecl16far stats_compute5(byte agntIndex);
void __cdecl16far stats_openAgentDetail(int agntIndex);
byte __cdecl16far stats_agentActionMenu(byte agntIndex,byte gfxIndex,int16_t x,int16_t y,brect_t *rect,uint16_t type);
bool __cdecl16far stats_selectAgentAt(uint16_t x,uint16_t y);
void __cdecl16far stats_openCastlePanel(void);
void __cdecl16far drawString(char *text,uint16_t widths,uint16_t arg3);
#endif
