/* Prototypes of ovc12_agnt. */
#ifndef P12_H
#define P12_H
unsigned char agnt_isAnimating(void);
unsigned agnt_compute1(int x);
int agnt_clampX(int x);
char agnt_compute3(agnt_t far *agnt);
char agnt_compute4(unsigned char far *cell);
char agnt_computeFrameExtents(agnt_t far *agnt, unsigned char far *found);
char agnt_findPlacementCell(agnt_t far *agnt, unsigned char far *found, unsigned char prev);
char agnt_directionTo(agnt_t far *agnt, int far *xDir, int far *yDir, unsigned far *distance);
void agnt_resetRecord(agnt_t far *agnt);
void agnt_compute5(agnt_t far *agnt);
void agnt_advanceAnimFrame(agnt_t far *agnt);
char far *agnt_statusText(agnt_t far *agnt, char far *buf);
char agnt_abilityModifier(unsigned char leader, unsigned char ability);
char agnt_compute8(entity_t far *entity);
char agnt_compute9(agnt_t far *agnt);
char agnt_compute10(entity_t far *entity);
char agnt_compute11(agnt_t far *agnt);
char agnt_canAct(agnt_t far *agnt);
char agnt_compute12(agnt_t far *agnt, agnt_t far *other);
void agnt_setAnimation(agnt_t far *agnt, anm_t far *anim, unsigned char far *frame);
void agnt_drawSpriteFrame(unsigned char index, brect_t far *rect);
void agnt_compute13(agnt_t far *agnt);
void agnt_remapGridRefs(int from, int to);
void agnt_removeFromGrid(int index);
void agnt_shiftGridIndices(int index);
char agnt_sortByY(int index);
void agnt_releaseEntity(entity_t far *entity);
void agnt_freeAudioCuts(void);
void agnt_drawCursorFrame(void);
unsigned char agnt_compute14(unsigned char level);
char agnt_compute15(unsigned char rank, unsigned char level);
char agnt_acquireTarget(agnt_t far *agnt, unsigned char far *found);
void agnt_blitCrossFrame(void);
char agnt_compute16(agnt_t far *agnt, agnt_t far *other);
#endif
