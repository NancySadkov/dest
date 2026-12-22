/* Prototypes of spells. */
#ifndef SPELLS_H
#define SPELLS_H
void spells_drawLightningLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, brect_t far *rect,
                             unsigned char phase);
void spells_drawDitherLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, brect_t far *rect,
                          unsigned char phase);
char spells_canAffectTarget(agnt_t far *agnt, int16_t target);
unsigned char spells_leaderStatCheck(agnt_t far *agnt, unsigned char stat);
char spells_canCastSpell(agnt_t far *agnt, spell_t far *spell, int16_t target);
unsigned char spells_levelCheck(unsigned char level, unsigned char required);
char spells_rollSpecialAction(agnt_t far *agnt, int16_t target);
unsigned char spells_pickSpell(agnt_t far *agnt);
char spells_castSpell(int16_t index);
void spells_drawSpell(int16_t index, brect_t far *rect);
char spells_resistsSpells(agnt_t far *agnt);
char spells_resistsBreath(agnt_t far *agnt);
void spells_applySpellEffect(agnt_t far *caster, int16_t victimIndex);
agnt_t far *spells_nextSpellTarget(agnt_t far *caster, unsigned char spell,
                                  unsigned char maxLevel, int16_t far *cursor);
unsigned char spells_savingThrow(agnt_t far *agnt, unsigned char kind);
unsigned char spells_entitySavingThrow(entity_t far *e, unsigned char kind);
char spells_drainLevels(entity_t far *e, unsigned char levels);
char spells_energyDrain(agnt_t far *attacker, agnt_t far *victim, unsigned char levels);
#endif
