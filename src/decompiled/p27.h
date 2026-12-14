/* Prototypes of ovc27_combat. */
#ifndef P27_H
#define P27_H
void ovc27_drawLightningLine(int x1, int y1, int x2, int y2, brect_t far *rect,
                             unsigned char phase);
void ovc27_drawDitherLine(int x1, int y1, int x2, int y2, brect_t far *rect,
                          unsigned char phase);
char ovc27_canAffectTarget(agnt_t far *agnt, int target);
unsigned char ovc27_leaderStatCheck(agnt_t far *agnt, unsigned char stat);
char ovc27_canCastSpell(agnt_t far *agnt, spell_t far *spell, int target);
unsigned char ovc27_levelCheck(unsigned char level, unsigned char required);
char ovc27_rollSpecialAction(agnt_t far *agnt, int target);
unsigned char ovc27_pickSpell(agnt_t far *agnt);
char ovc27_castSpell(int index);
void ovc27_drawSpell(int index, brect_t far *rect);
char ovc27_resistsSpells(agnt_t far *agnt);
char ovc27_resistsBreath(agnt_t far *agnt);
void ovc27_applySpellEffect(agnt_t far *caster, int victimIndex);
agnt_t far *ovc27_nextSpellTarget(agnt_t far *caster, unsigned char spell,
                                  unsigned char maxLevel, int far *cursor);
unsigned char ovc27_savingThrow(agnt_t far *agnt, unsigned char kind);
unsigned char ovc27_entitySavingThrow(entity_t far *e, unsigned char kind);
char ovc27_drainLevels(entity_t far *e, unsigned char levels);
char ovc27_energyDrain(agnt_t far *attacker, agnt_t far *victim, unsigned char levels);
#endif
