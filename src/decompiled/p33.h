/* Prototypes of ovc33_stats. */
#ifndef P33_H
#define P33_H
char stats_rankLetter(agnt_t far *agnt);
unsigned char stats_displayLevel(agnt_t far *agnt);
void stats_drawStatsPanel(void);
char stats_isPastLevelCap(agnt_t far *agnt);
void stats_drawPortrait(agntG_t far *g, unsigned char index, unsigned char far *palette);
char far *agntCopyNthField(unsigned char index, char far *dst, char far *src);
char far *agntGetWeaponName(char far *dst, unsigned char type, unsigned char bonus,
                            unsigned char variant, agnt_t far *agnt);
char far *stats_armorName(char far *dst, unsigned char type, char ac, char bonus);
char stats_armorClass(entity_t far *unit);
char far *stats_formatThousands(char far *text, int32_t value);
void drawAgntStats(agnt_t far *agnt, unsigned char far *palette);
char far *stats_readyStatusText(unsigned char agntIndex, char far *text);
void stats_clearPartyFirst(char party);
void stats_toggleReady(unsigned char agntIndex);
unsigned char stats_isBasedAtViewCentre(int16_t index);
void stats_setAgentBase(unsigned char agntIndex);
void stats_clearAgentBase(unsigned char agntIndex);
unsigned char stats_nextAgentByOwner(unsigned char agntIndex);
unsigned char stats_prevAgentByOwner(unsigned char agntIndex);
void stats_splitUnit(unsigned char agntIndex);
void stats_openAgentDetail(int16_t agntIndex);
void stats_agentActionMenu(unsigned char agntIndex);
unsigned char stats_selectAgentAt(int16_t x, int16_t y);
void stats_openCastlePanel(void);
void drawString(char far *text);
#endif
