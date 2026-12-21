/* Prototypes of ovc12_agnt. */
#ifndef P12_H
#define P12_H
unsigned char agnt_isAnimating(void);
uint16_t agnt_groundYAtColumn(int16_t x);
int16_t agnt_clampX(int16_t x);
char agnt_spotUnavailable(agnt_t far *agnt);
char agnt_cellOccupied(unsigned char far *cell);
char agnt_computeFrameExtents(agnt_t far *agnt, unsigned char far *found);
char agnt_findPlacementCell(agnt_t far *agnt, unsigned char far *found, unsigned char prev);
char agnt_directionTo(agnt_t far *agnt, int16_t far *xDir, int16_t far *yDir, uint16_t far *distance);
void agnt_resetRecord(agnt_t far *agnt);
void agnt_zeroHealth(agnt_t far *agnt);
void agnt_advanceAnimFrame(agnt_t far *agnt);
char far *agnt_statusText(agnt_t far *agnt, char far *buf);
char agnt_abilityModifier(unsigned char leader, unsigned char ability);
char agnt_entityWeaponBonus(entity_t far *entity);
char agnt_weaponBonus(agnt_t far *agnt);
char agnt_entityArmorBonus(entity_t far *entity);
char agnt_armorBonus(agnt_t far *agnt);
char agnt_canAct(agnt_t far *agnt);
char agnt_isFacedBy(agnt_t far *agnt, agnt_t far *other);
void agnt_setAnimation(agnt_t far *agnt, anm_t far *anim, unsigned char far *frame);
void agnt_drawSpriteFrame(unsigned char index, brect_t far *rect);
void agnt_startHeldOrSleeping(agnt_t far *agnt);
void agnt_remapGridRefs(int16_t from, int16_t to);
void agnt_removeFromGrid(int16_t index);
void agnt_shiftGridIndices(int16_t index);
char agnt_sortByY(int16_t index);
void agnt_releaseEntity(entity_t far *entity);
void agnt_freeAudioCuts(void);
void agnt_drawCursorFrame(void);
unsigned char agnt_rankBand(unsigned char level);
char agnt_canFaceRank(unsigned char rank, unsigned char level);
char agnt_acquireTarget(agnt_t far *agnt, unsigned char far *found);
void agnt_blitCrossFrame(void);
char agnt_weaponCanHurt(agnt_t far *agnt, agnt_t far *other);
#endif
