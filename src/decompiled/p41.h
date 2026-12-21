/* Prototypes of ovc41_main. */
#ifndef P41_H
#define P41_H
char far *ovc41_pluralSuffix(int16_t count);
char far *ovc41_pluralSuffixCopy(int16_t count);
void ovc41_checkLevelUp(entity_t far *e);
void ovc41_awardKillXp(entity_t far *victim, uint8_t count, entity_t far *killer);
void ovc41_markAgentDead(agnt_t far *agnt);
void ovc41_killAgent(agnt_t far *agnt);
void ovc41_advanceAnimFrame(agnt_t far *agnt);
void ovc41_removeAgent(int16_t index, int16_t notify);
char far *ovc41_slotClassName(uint8_t slot, int16_t count);
char far *ovc41_isAre(int16_t count);
void ovc41_unitStatusText(uint8_t slot);
void ovc41_debugDumpGrids(void);
bool ovc41_defeatAgent(agnt_t far *attacker, agnt_t far *victim);
void ovc41_debugStoneAgent(void);
void ovc41_blastNearbyAgents(int16_t index);
void ovc41_placeTargetOf(int16_t index);
uint8_t ovc41_turnUndeadTarget(uint8_t rank, uint8_t level);
uint8_t ovc41_rollTurnedLevels(uint8_t rank, uint8_t level);
bool ovc41_canDestroyUndead(uint8_t rank, uint8_t level);
bool ovc41_turnUndead(agnt_t far *agnt);
void ovc41_debugCycleBuilding(char delta);
void dbgCycleEntityKind(void);
void ovc41_redrawGameScreen(char playSound);
void ovc41_enterLeaderView(void);
void ovc41_scrollBackdrop(uint8_t dir, uint8_t coarse);
void ovc41_toggleBattleMode(void);
void ovc41_closeMenu(void);
void uiMainMenu(void);
void ovc41_initIndexPerms(void);
void ovc41_removeIndexPerm(int16_t removed);
void ovc41_redrawMenuRow(int16_t row);
bool ovc41_applyDamage(agnt_t far *source, agnt_t far *victim, int16_t damage);
void ovc41_castCureSpell(agnt_t far *caster, int16_t targetIndex);
void ovc41_specialAttack(agnt_t far *agnt, int16_t targetIndex);
void ovc41_resolveSpecialAttack(agnt_t far *agnt, int16_t targetIndex);
void ovc41_debugDefeatEnemies(void);
uint32_t ovc41_xpValue(entity_t far *e);
#endif
