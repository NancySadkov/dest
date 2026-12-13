/*
 * ovc27_combat.c - battle spells: choosing and casting them, drawing the bolts, their effects,
 * saving throws and energy drain.
 * original: 5ded:0000 - 5ded:2105 (17 functions; 2106..22af is not code)
 *
 * An agent whose class has a special ability (AgntGs[].flags AGF_CLERIC / AGF_MAGE /
 * AGF_CASTER) picks one of the Spells[] it may cast at its target (ovc27_pickSpell), announces
 * it (ovc27_castSpell) and stores the 1-based spell number in agnt->variant.  The spell is then
 * animated by ovc27_drawSpell, which counts agnt->animFrame up to 0xFF and lets ovc41 resolve
 * it; ovc27_applySpellEffect applies the effect to the victim.
 *
 * Saving throws use SaveTables[class]: rows of six bytes {max level, five save targets}, the
 * last row starting with 0xFF.
 */
#include "recovered.h"

#define SCREEN_W        320
#define NO_TARGET       0xFF
#define NO_LEADER       0xFF
#define NO_SAVE_CLASS   0xFF
#define FRAME_DONE      0xFF            /* agnt->animFrame: no spell animation running */
#define FRAME_EFFECT    0xF5            /* first frame of a spell without a missile */

/* AgntGs[].flags */
#define AGF_MAGE        0x0001
#define AGF_CLERIC      0x0002
#define AGF_SPELL_PREY  0x0004          /* a creature that the casters' spells go for */
#define AGF_CASTER      0x0800          /* casts the spells of casterKind 2 */
#define AGF_HESITANT    0x1000          /* sometimes does not cast at a target */
/* AgntGs[].flags2 */
#define AGF2_MINDLESS   0x0008          /* only cast at while agnt_compute9 is positive */
#define AGF2_UNDEAD     0x0010
#define AGF2_FIRE_HALF  0x0200          /* takes half damage from fire */
/* AgntGs[].flags3 */
#define AGF3_LIGHTNING  0x0001          /* lightning-breathing (attacker) / half lightning damage */
#define AGF3_FIRE_IMMUNE 0x0020
#define AGF3_UNCHARMABLE 0x0080

/* Agnts[].flags */
#define AF_CHARMED      0x0020
#define AF_HELD         0x0040
#define AF_ASLEEP       0x0080
#define AF_WEBBED       0x0100
#define AF_CHARM_FAILED 0x0400
#define AF_STONED       0x0800
#define AF_DISABLED     0x07E0

/* Spells[].casterKind */
#define CASTER_CLERIC   0
#define CASTER_MAGE     1
#define CASTER_OTHER    2

/* agnt->variant: the spell being cast (1-based Spells[] index) */
#define SPELL_LIGHTNING_BOLT    1
#define SPELL_MAGIC_MISSILE     2
#define SPELL_CHARM_PERSON      3
#define SPELL_FIREBALL          4
#define SPELL_CHARM_MONSTERS    5
#define SPELL_HOLD_PERSON       6
#define SPELL_SLEEP             7
#define SPELL_WEB               8
#define SPELL_HOLD_PERSON2      9
#define SPELL_CHARM             10
#define SPELL_FINGER_OF_DEATH   11
#define SPELL_DISINTEGRATE      12
#define SPELL_FLESH_TO_STONE    13
#define SPELL_STONE_GAZE        14
#define SPELL_MASS_CHARM        15
#define NUM_SPELLS              15

/* saving throw columns */
#define SAVE_SPELL      3

#define SFX_RANDOM_CAST '9'             /* Spells[].sfx: play 0x39 or 0x3A */
#define SFX_CHARM       0x1B
#define SFX_DRAIN       0x1C
#define SFX_FIREBALL    0x4C

/* agnt->state (+0x30) and its frame counter (+0x31) */
#define AGNT_STATE(a)        AGNT_FIELD(a, state, 0)
#define AGNT_STATE_FRAME(a)  AGNT_FIELD(a, state, 1)
#define STATE_ZAPPED    0x0A
#define STATE_HIT       0x0B
#define STATE_ASLEEP    0x0C
#define STATE_WEBBED    0x0D
#define STATE_HELD      0x10

/* A missile reuses its record: destX is its screen x, the low byte of destY its height above
   the ground and the high byte its facing (non-zero = flying left). */
#define MISSILE_Y(a)    AGNT_FIELD(a, destY, 0)
#define MISSILE_LEFT(a) AGNT_FIELD(a, destY, 1)
/* low byte of flags32: the spell graphic is mirrored */
#define AGNT_MIRROR(a)  AGNT_FIELD(a, flags32, 0)
/* high byte of flags32: the agent that webbed this one */
#define AGNT_WEBBER(a)  AGNT_FIELD(a, flags32, 1)

/* Entity fields that the agnt_t layout does not name. */
#define ENT_STATUS(e)   AGNT_WORD(e, frames, 1)      /* +0x14 */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)     /* +0x1a: owning leader */
#define ENT_EXP(e)      (*(long far *)&(e)->health)  /* +0x10: experience */
#define ENT_HP(e)       AGNT_FIELD(e, state, 1)      /* +0x31 */
#define ENT_HP_MAX(e)   AGNT_FIELD(e, flags32, 0)    /* +0x32 */

/* The class record's saving-throw class: AgntGs[].shortName[3] (+0x46), see the agntG_t notes. */
#define SAVE_CLASS(g)   ((g)->shortName[3])

#define STAT_WISDOM     2

/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS    ((uint32_t (far *)[37])expThresholds)

#define SPRITE_SET(a)   ((spr_t far *)(a)->frames)
#define ANM_CAST        3               /* the sprite set's casting animations */
#define ANM_CAST_ALT    4
#define PROJ_SPELL_HIT  13              /* SprProjectiles frame chain of the spell hit */

/* A byte of the frame buffer that `rect` draws into. */
#define RECT_PIXEL(rect, ofs) \
  (*((unsigned char _seg *)(rect)->seg + (unsigned char near *)(ofs)))


/* 5ded:0000 */

/* Draw a lightning bolt from (x1, y1) to (x2, y2), clipped to `rect`: a three pixel high line
   (dark, bright, dark) that wobbles up and down along a fixed pattern, starting at `phase`. */
void ovc27_drawLightningLine(int x1, int y1, int x2, int y2, brect_t far *rect,
                             unsigned char phase)
{
  unsigned char step;
  int tmp;
  int x;
  int slope;
  int errStep;
  int dirY;
  int err;
  int wobble[16] = { 0, -1, -2, -3, -1, 1, 3, 4, 2, 0, -1, 0, 1, 2, 1, 0 };
  register int y;
  register unsigned pixel;

  if (x2 < x1) {
    tmp = x2;
    x2 = x1;
    x1 = tmp;
    tmp = y2;
    y2 = y1;
    y1 = tmp;
  }
  if (rect->x > x1) {
    x1 = rect->x;
  }
  if (rect->w < x2) {
    x2 = rect->w;
  }
  if (x2 < x1) {
    return;
  }
  if (x1 != x2) {
    slope = (y2 - y1) / (x2 - x1);
    errStep = abs((y2 - y1) % (x2 - x1));
  } else {
    slope = 0;
    errStep = 0;
  }
  dirY = ovc07_signum(y2 - y1);
  err = (x2 - x1) >> 1;
  step = 0;
  for (x = x1; x <= x2; x++) {
    y = y1 + wobble[(step + phase) & 15] - 1;
    step++;
    pixel = y * SCREEN_W + x;
    if (rect->y <= y && rect->h >= y) {
      RECT_PIXEL(rect, pixel) = 0x0C;
    }
    y++;
    pixel += SCREEN_W;
    if (rect->y <= y && rect->h >= y) {
      RECT_PIXEL(rect, pixel) = 0x0F;
    }
    y++;
    pixel += SCREEN_W;
    if (rect->y <= y && rect->h >= y) {
      RECT_PIXEL(rect, pixel) = 0x0C;
    }
    y1 += slope;
    err += errStep;
    if (x2 - x1 <= err) {
      y1 += dirY;
      err -= x2 - x1;
    }
  }
}


/* 5ded:01ac */

/* Draw a three pixel high streak of fire from (x1, y1) to (x2, y2), clipped to `rect`: each
   row takes its colour from a 16-step pattern (starting at `phase`) and is only drawn on a
   third of the pixels, at random. */
void ovc27_drawDitherLine(int x1, int y1, int x2, int y2, brect_t far *rect,
                          unsigned char phase)
{
  unsigned char i;
  int tmp;
  int x;
  int slope;
  int errStep;
  int dirY;
  int err;
  int top[16] = { 0, 0, 4, 12, 13, 13, 13, 13, 12, 4, 0, 0, 0, 0, 0, 0 };
  int middle[16] = { 13, 13, 13, 13, 12, 4, 4, 12, 13, 13, 13, 13, 12, 4, 4, 12 };
  int bottom[16] = { 12, 4, 0, 0, 0, 0, 0, 0, 0, 0, 4, 12, 13, 13, 13, 13 };
  register int y;
  register unsigned pixel;

  if (x2 < x1) {
    tmp = x2;
    x2 = x1;
    x1 = tmp;
    tmp = y2;
    y2 = y1;
    y1 = tmp;
  }
  if (rect->x > x1) {
    x1 = rect->x;
  }
  if (rect->w < x2) {
    x2 = rect->w;
  }
  if (x2 < x1) {
    return;
  }
  if (x1 != x2) {
    slope = (y2 - y1) / (x2 - x1);
    errStep = abs((y2 - y1) % (x2 - x1));
  } else {
    slope = 0;
    errStep = 0;
  }
  dirY = ovc07_signum(y2 - y1);
  err = (x2 - x1) >> 1;
  i = phase;
  for (x = x1; x <= x2; x++) {
    i = (i + 1) & 15;
    y = y1 - 1;
    pixel = y * SCREEN_W + x;
    if (rect->y <= y && rect->h >= y && top[i] && !randBelow(3)) {
      RECT_PIXEL(rect, pixel) = top[i];
    }
    y++;
    pixel += SCREEN_W;
    if (rect->y <= y && rect->h >= y && middle[i] && !randBelow(3)) {
      RECT_PIXEL(rect, pixel) = middle[i];
    }
    y++;
    pixel += SCREEN_W;
    if (rect->y <= y && rect->h >= y && bottom[i] && !randBelow(3)) {
      RECT_PIXEL(rect, pixel) = bottom[i];
    }
    y1 += slope;
    err += errStep;
    if (x2 - x1 <= err) {
      y1 += dirY;
      err -= x2 - x1;
    }
  }
}


/* 5ded:0404 */

/* Can the special ability of `agnt` affect Agnts[target] at all?  Clerics below level 3 cannot
   turn undead; mages of level 4 go for the spell prey, of level 10 for anyone. */
char ovc27_canAffectTarget(agnt_t far *agnt, register int target)
{
  if (agnt->gdata->flags & AGF_CLERIC) {
    if ((Agnts[target].gdata->flags2 & AGF2_UNDEAD) && agnt->entity->base.level < 3) {
      return 0;
    }
    return 1;
  }
  if (agnt->gdata->flags & AGF_MAGE) {
    if ((Agnts[target].gdata->flags & AGF_SPELL_PREY) && agnt->entity->base.level >= 4) {
      return 1;
    }
    if (agnt->entity->base.level >= 10) {
      return 1;
    }
  }
  if ((agnt->gdata->flags & AGF_CASTER) && (Agnts[target].gdata->flags & AGF_SPELL_PREY)) {
    return 1;
  }
  return 0;
}


/* 5ded:04cd */

/* Roll 1..40 against stat `stat` of the leader that owns `agnt` (6 without a leader). */
unsigned char ovc27_leaderStatCheck(agnt_t far *agnt, unsigned char stat)
{
  unsigned char leader;
  unsigned char value;

  leader = ENT_PARTY(&agnt->entity->base);
  if (leader == NO_LEADER) {
    value = 6;
  } else {
    value = GLeaderSheets[leader]->stats[stat];
  }
  return randBelow(40) + 1 <= value ? 1 : 0;
}


/* 5ded:052d */

/* May `agnt` cast `spell` at Agnts[target]?  Checks the caster's class and level and the
   target's flags, level and the spell's chance. */
char ovc27_canCastSpell(agnt_t far *agnt, spell_t far *spell, int target)
{
  unsigned char clericLevels[10] = { 0, 1, 3, 5, 7, 9, 11, 15, 18, 21 };
  agnt_t far *victim;
  unsigned char mageLevels[11] = { 0, 2, 4, 6, 8, 10, 12, 17, 17, 17, 17 };

  victim = &Agnts[target];
  if (spell->casterKind == CASTER_CLERIC) {
    if (!(agnt->gdata->flags & AGF_CLERIC)) {
      return 0;
    }
    if (clericLevels[spell->minLevel] > agnt->entity->base.level) {
      return 0;
    }
  } else if (spell->casterKind == CASTER_MAGE) {
    if (!(agnt->gdata->flags & AGF_MAGE)) {
      return 0;
    }
    if (mageLevels[spell->minLevel] > agnt->entity->base.level) {
      return 0;
    }
  } else if (spell->casterKind == CASTER_OTHER) {
    if (!(agnt->gdata->flags & AGF_CASTER)) {
      return 0;
    }
  }
  if (victim->gdata->flags & spell->excludeGFlags) {
    return 0;
  }
  if (victim->gdata->flags2 & spell->excludeGFlags2) {
    return 0;
  }
  if (victim->gdata->flags3 & spell->excludeGFlags3) {
    return 0;
  }
  if (victim->flags & spell->excludeFlags) {
    return 0;
  }
  if (ENT_STATUS(&victim->entity->base) & spell->excludeStatus) {
    return 0;
  }
  if (spell->requireGFlags != 0 && !(victim->gdata->flags & spell->requireGFlags)) {
    return 0;
  }
  if (spell->requireGFlags2 != 0 && !(victim->gdata->flags2 & spell->requireGFlags2)) {
    return 0;
  }
  if (spell->requireGFlags3 != 0 && !(victim->gdata->flags3 & spell->requireGFlags3)) {
    return 0;
  }
  if (spell->requireFlags != 0 && !(victim->flags & spell->requireFlags)) {
    return 0;
  }
  if (spell->requireStatus != 0 && !(ENT_STATUS(&victim->entity->base) & spell->requireStatus)) {
    return 0;
  }
  if (spell->plainTargetOnly != 0 && victim->animVariant != 0) {
    return 0;
  }
  if (victim->entity->base.level >= spell->maxTargetLevel) {
    return 0;
  }
  if (spell->chance < 100 && randBelow(100) >= spell->chance) {
    return 0;
  }
  return 1;
}


/* 5ded:079d */

/* A level check: below `required` fails, at it succeeds one time in eight, above it always. */
unsigned char ovc27_levelCheck(unsigned char level, unsigned char required)
{
  return level < required ? 0
       : level == required ? (!randBelow(8) ? 1 : 0)
       : 1;
}


/* 5ded:07d0 */

/* Does `agnt` use its special ability against Agnts[target] this turn? */
char ovc27_rollSpecialAction(agnt_t far *agnt, register int target)
{
  unsigned char required;

  if (agnt->gdata->flags & AGF_CLERIC) {
    if (!ovc27_levelCheck(agnt->entity->base.level, 1)) {
      return 0;
    }
    if ((Agnts[target].gdata->flags2 & AGF2_UNDEAD) && agnt->entity->base.level < 3) {
      return 0;
    }
    if (!ovc27_leaderStatCheck(agnt, 1)) {
      return 0;
    }
    return 1;
  }
  if (agnt->gdata->flags & AGF_MAGE) {
    if (ovc27_canCastSpell(agnt, &Spells[8], target)) {
      required = 4;
    } else if (ovc27_canCastSpell(agnt, &Spells[10], target)) {
      required = 10;
    } else {
      return 0;
    }
    if (!ovc27_levelCheck(agnt->entity->base.level, required)) {
      return 0;
    }
    if (!ovc27_leaderStatCheck(agnt, 2)) {
      return 0;
    }
    return 1;
  }
  if ((agnt->gdata->flags & AGF_CASTER) && ovc27_leaderStatCheck(agnt, 5) &&
      !(Agnts[target].flags & AF_DISABLED) &&
      !(Agnts[target].gdata->flags3 & AGF3_UNCHARMABLE) &&
      (Agnts[target].gdata->flags & AGF_SPELL_PREY)) {
    return 1;
  }
  return 0;
}


/* 5ded:0960 */

/* Pick at random one of the spells `agnt` may cast at its target: the 1-based Spells[] index,
   or 0 when there is none. */
unsigned char ovc27_pickSpell(agnt_t far *agnt)
{
  unsigned char count;
  unsigned char i;
  unsigned char castable[NUM_SPELLS];

  if (agnt->target == NO_TARGET) {
    return 0;
  }
  _fmemset(castable, 0, NUM_SPELLS);
  count = 0;
  for (i = 0; i < NUM_SPELLS; i++) {
    if (ovc27_canCastSpell(agnt, &Spells[i], agnt->target)) {
      castable[count] = i + 1;
      count++;
    }
  }
  if (!count) {
    return 0;
  }
  return castable[randBelow(count)];
}


/* 5ded:0a05 */

/* Let Agnts[index] cast a spell at its target: pick it, announce it ("%s casts a %s spell %s
   %s."), play its sound and start its animation.  Returns 1 when a spell was cast. */
char ovc27_castSpell(int index)
{
  agnt_t far *agnt;
  agnt_t far *target;
  anm_t far *anm;
  spr_t far *spr;
  unsigned char spell;
  char msg[150];

  agnt = &Agnts[index];
  if (!(agnt->gdata->flags & (AGF_MAGE | AGF_CLERIC | AGF_CASTER))) {
    return 0;
  }
  if (agnt->animFrame != FRAME_DONE) {
    return 0;
  }
  target = &Agnts[agnt->target];
  if ((agnt->gdata->flags & AGF_HESITANT) && !(target->gdata->flags2 & AGF2_UNDEAD) &&
      (!(target->gdata->flags2 & AGF2_MINDLESS) || agnt_compute9(agnt) > 0) &&
      !randBelow(2)) {
    return 0;
  }
  spell = ovc27_pickSpell(agnt);
  if (!spell) {
    agnt_resetRecord(agnt);
    return 0;
  }
  uiNotify(stsprintf(msg, "%s casts a %s spell %s %s.",
                     ovc15_copyTextCapitalized(agnt->gdata->name), Spells[spell - 1].name,
                     Spells[spell - 1].preposition, target->gdata->name),
           GSavedBlitSeg);
  agnt->variant = spell;
  if (Spells[spell - 1].sfx == SFX_RANDOM_CAST) {
    play_sfxU(randBelow(2) + SFX_RANDOM_CAST, 0, audio_panFromX(&agnt->x));
  } else {
    play_sfxU(Spells[spell - 1].sfx, 0, audio_panFromX(&agnt->x));
  }
  if (!Spells[spell - 1].missileAnim) {
    agnt->animFrame = FRAME_EFFECT;
    return 1;
  }
  spr = SPRITE_SET(agnt);
  anm = spr->anms[agnt->frameIndex];
  if (anm == 0) {
    stExit(0x42);
  }
  agnt->animFrame = 0;
  MISSILE_Y(agnt) = anm->missileDy + agnt->screenY;
  if (!(char)agnt->level) {
    agnt->destX = anm->missileDx + agnt->screenX;
  } else {
    agnt->destX = agnt->screenX - anm->missileDx;
  }
  MISSILE_LEFT(agnt) = agnt->level;
  return 1;
}


/* 5ded:0cc2 */

/* Draw one frame of the spell Agnts[index] is casting at its target: the lightning bolt, or
   the streak of fire and the hit on the target.  The spell is resolved on its last frame. */
void ovc27_drawSpell(int index, brect_t far *rect)
{
  agnt_t far *agnt;
  agnt_t far *target;
  anm_t far *anm;
  anm_t far *targetAnm;
  void far *hit;
  spr_t far *spr;
  spr_t far *targetSpr;
  register unsigned x;
  register int aimX;

  agnt = &Agnts[index];
  target = &Agnts[agnt->target];
  if (agnt->combatState != 0 || agnt->target == NO_TARGET || agnt->animFrame == FRAME_DONE) {
    agnt->animFrame = FRAME_DONE;
    agnt->variant = 0;
    return;
  }
  spr = SPRITE_SET(agnt);
  if (agnt->animVariant != 0) {
    anm = spr->anms[ANM_CAST_ALT];
  } else {
    anm = spr->anms[ANM_CAST];
  }
  if (!(char)agnt->level) {
    x = agnt->screenX + anm->missileDx;
    if (target->screenX <= x) {
      agnt->animFrame = FRAME_DONE;
      agnt->variant = 0;
      return;
    }
  } else {
    x = agnt->screenX - anm->missileDx;
    if (target->screenX >= x) {
      agnt->animFrame = FRAME_DONE;
      agnt->variant = 0;
      return;
    }
  }
  targetSpr = SPRITE_SET(target);
  targetAnm = targetSpr->anms[target->frameIndex];
  if (target->screenY == 0 && target->screenX == 0) {
    return;
  }
  if (agnt->variant == SPELL_LIGHTNING_BOLT) {
    if (agnt->animFrame < 0xFC) {
      ovc27_drawLightningLine(x, anm->missileDy + agnt->screenY, target->screenX,
                              target->screenY - (targetAnm->y >> 1), rect, agnt->animFrame);
    }
    blitGfxRect(BoltSprites[agnt->animFrame & 3], target->screenX,
                target->screenY - (targetAnm->y >> 1), rect, 0x10, 0);
  } else {
    if (target->screenX > x) {
      AGNT_MIRROR(agnt) = 0;
      aimX = target->screenX - 8;
    } else {
      AGNT_MIRROR(agnt) = 1;
      aimX = target->screenX + 8;
    }
    if (agnt->animFrame < 0xFB) {
      ovc27_drawDitherLine(x, anm->missileDy + agnt->screenY, aimX, target->screenY - 6, rect,
                           agnt->animFrame << 1);
    }
    if (agnt->animFrame >= 0xF9) {
      hit = stash_copyPalette((cte_t far *)FAR_T_AS(spr_t, SprProjectiles)->frames[PROJ_SPELL_HIT],
                              agnt->animFrame + 7);
      blitGfxRect((stgo_t far *)((char far *)hit + 6), target->screenX, target->screenY, rect,
                  0x10, AGNT_MIRROR(agnt));
    }
  }
  agnt->animFrame++;
  agnt->health = 2;
  if (agnt->animFrame == FRAME_DONE) {
    ovc41_resolveSpecialAttack(agnt, agnt->target);
    agnt->variant = 0;
    agnt->health = 0;
  }
}


/* 5ded:0fd2 */

/* Does `agnt` take half damage from spells?  (Reports it when it does.) */
char ovc27_resistsSpells(agnt_t far *agnt)
{
  char msg[120];
  char name[80];

  if ((SAVE_CLASS(agnt->gdata) == 4 && agnt->entity->base.level >= 16) ||
      (SAVE_CLASS(agnt->gdata) == 6 && agnt->entity->base.level >= 9)) {
    uiNotify(stsprintf(msg, "%s takes half damage from spells.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    return 1;
  }
  return 0;
}


/* 5ded:105e */

/* Does `agnt` take half damage from dragon breath?  (Reports it when it does.) */
char ovc27_resistsBreath(agnt_t far *agnt)
{
  char msg[120];
  char name[80];

  if ((SAVE_CLASS(agnt->gdata) == 5 && agnt->entity->base.level >= 14) ||
      (SAVE_CLASS(agnt->gdata) == 6 && agnt->entity->base.level >= 15)) {
    uiNotify(stsprintf(msg, "%s takes half damage from dragon breath.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    return 1;
  }
  return 0;
}


/* 5ded:10ea */

/* Apply the spell `caster` has cast (caster->variant) to Agnts[victimIndex]. */
void ovc27_applySpellEffect(agnt_t far *caster, register int victimIndex)
{
  int cursor;
  int budget;
  int dice;
  agnt_t far *victim;
  char msg[120];
  char name1[80];               /* the first name in a message */
  char name2[80];               /* the second name */
  register int damage;

  victim = &Agnts[victimIndex];
  if (caster->variant == SPELL_LIGHTNING_BOLT) {
    if (caster->gdata->flags3 & AGF3_LIGHTNING) {
      /* a lightning-breathing creature */
      damage = caster->strength;
      if (ovc27_resistsBreath(victim)) {
        damage >>= 1;
      }
    } else {
      damage = manage_rollDice(caster->entity->base.level, 6);
      if (ovc27_resistsSpells(victim)) {
        damage >>= 1;
      }
    }
    if (victim->gdata->flags3 & AGF3_LIGHTNING) {
      damage >>= 1;
      uiNotify(stsprintf(msg, "%s takes half damage from lightning.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, name1))),
               GSavedBlitSeg);
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      damage >>= 1;
    }
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_HIT;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_MAGIC_MISSILE) {
    dice = caster->entity->base.level / 5 * 2 + 1;
    damage = manage_rollDice(dice, 6) + dice;
    if (ovc27_resistsSpells(victim)) {
      damage >>= 1;
    }
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_HIT;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_CHARM) {
    if (victim->flags & (AF_CHARMED | AF_CHARM_FAILED)) {
      return;
    }
    if (randBelow(3) == 0 && ovc27_savingThrow(victim, SAVE_SPELL) == 0) {
      uiNotify(stsprintf(msg, "%s is charmed by %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                         agnt_statusText(caster, name2)),
               GSavedBlitSeg);
      ovc41_killAgent(victim);
      victim->faction = caster->faction;
      victim->flags |= AF_CHARMED;
      play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
      return;
    }
    uiNotify(stsprintf(msg, "%s fails to charm %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(caster, name1)),
                       agnt_statusText(victim, name2)),
             GSavedBlitSeg);
    victim->flags |= AF_CHARM_FAILED;
  } else if (caster->variant == SPELL_CHARM_PERSON || caster->variant == SPELL_CHARM_MONSTERS) {
    if (victim->flags & AF_CHARMED) {
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    uiNotify(stsprintf(msg, "%s is charmed by %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                       agnt_statusText(caster, name2)),
             GSavedBlitSeg);
    victim->faction = caster->faction;
    ovc41_killAgent(victim);
    victim->flags |= AF_CHARMED;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
  } else if (caster->variant == SPELL_FIREBALL) {
    play_sfxU(SFX_FIREBALL, 0, audio_panFromX(&victim->x));
    if (victim->gdata->flags3 & AGF3_FIRE_IMMUNE) {
      uiNotify(stsprintf(msg, "%s is immune to fire.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, name1))),
               GSavedBlitSeg);
      return;
    }
    ovc28_waitTicks(6);
    damage = manage_rollDice(caster->entity->base.level, 6) + 1;
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      damage >>= 1;
    }
    if (ovc27_resistsSpells(victim)) {
      damage >>= 1;
    }
    if (victim->gdata->flags2 & AGF2_FIRE_HALF) {
      uiNotify(stsprintf(msg, "%s takes half damage from fire.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, name1))),
               GSavedBlitSeg);
      damage >>= 1;
    }
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_ZAPPED;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_HOLD_PERSON) {
    if (victim->animVariant != 0) {
      return;
    }
    if (victim->flags & AF_HELD) {
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    uiNotify(stsprintf(msg, "%s is held by %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                       agnt_statusText(caster, name2)),
             GSavedBlitSeg);
    ovc41_killAgent(victim);
    victim->flags |= AF_HELD;
    AGNT_STATE(victim) = STATE_HELD;
    AGNT_STATE_FRAME(victim) = 0;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
  } else if (caster->variant == SPELL_SLEEP) {
    if (victim->animVariant != 0) {
      return;
    }
    if (victim->flags & AF_ASLEEP) {
      return;
    }
    if (victim->entity->base.level >= 5) {
      return;
    }
    uiNotify(stsprintf(msg, "%s is put to sleep by %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                       agnt_statusText(caster, name2)),
             GSavedBlitSeg);
    ovc41_killAgent(victim);
    victim->flags |= AF_ASLEEP;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
    AGNT_STATE(victim) = STATE_ASLEEP;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_WEB) {
    if (victim->animVariant != 0) {
      return;
    }
    if (victim->flags & AF_WEBBED) {
      return;
    }
    uiNotify(stsprintf(msg, "%s is entangled in a web created by %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                       agnt_statusText(caster, name2)),
             GSavedBlitSeg);
    AGNT_WEBBER(victim) = AGNT_MIRROR(caster);
    AGNT_STATE(victim) = STATE_WEBBED;
    AGNT_STATE_FRAME(victim) = 5;
    victim->flags |= AF_WEBBED;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
  } else if (caster->variant == SPELL_HOLD_PERSON2) {
    if (victim->flags & AF_HELD) {
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    uiNotify(stsprintf(msg, "%s is held by %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                       agnt_statusText(caster, name2)),
             GSavedBlitSeg);
    ovc41_killAgent(victim);
    victim->flags |= AF_HELD;
    AGNT_STATE(victim) = STATE_HELD;
    AGNT_STATE_FRAME(victim) = 0;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
  } else if (caster->variant == SPELL_FINGER_OF_DEATH) {
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    damage = victim->strength;
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_HIT;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_DISINTEGRATE) {
    if (victim->entity->base.level >= 8) {
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    damage = victim->strength;
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_HIT;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_FLESH_TO_STONE) {
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    damage = victim->strength;
    ovc41_applyDamage(caster, victim, damage);
    AGNT_STATE(victim) = STATE_HIT;
    AGNT_STATE_FRAME(victim) = 0;
  } else if (caster->variant == SPELL_STONE_GAZE) {
    if (victim->animVariant != 0) {
      return;
    }
    if (ovc27_savingThrow(victim, SAVE_SPELL)) {
      return;
    }
    ovc41_killAgent(victim);
    victim->flags |= AF_STONED;
    play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
  } else if (caster->variant == SPELL_MASS_CHARM) {
    /* charm the target and then further enemies, up to 30 levels in all */
    budget = 30;
    cursor = 0;
    do {
      if (!(victim->flags & AF_CHARMED) && ovc27_savingThrow(victim, SAVE_SPELL) == 0) {
        uiNotify(stsprintf(msg, "%s is charmed by %s.",
                           ovc15_copyTextCapitalized(agnt_statusText(victim, name1)),
                           agnt_statusText(caster, name2)),
                 GSavedBlitSeg);
        ovc41_killAgent(victim);
        victim->faction = caster->faction;
        victim->flags |= AF_CHARMED;
        play_sfxU(SFX_CHARM, 0, audio_panFromX(&victim->x));
      }
      do {
        victim = ovc27_nextSpellTarget(caster, SPELL_MASS_CHARM - 1, budget, &cursor);
      } while (victim != 0 && cursor == victimIndex);
      if (victim != 0) {
        budget -= victim->entity->base.level;
      }
    } while (victim != 0 && budget != 0);
  }
}


/* 5ded:1beb */

/* The next agent from Agnts[*cursor] on that is an enemy of `caster`, of at most `maxLevel`,
   and that Spells[spell] may be cast at; 0 when there is none.  *cursor moves past it. */
agnt_t far *ovc27_nextSpellTarget(agnt_t far *caster, unsigned char spell,
                                  unsigned char maxLevel, int far *cursor)
{
  while (AgntCount > *cursor) {
    if (Agnts[*cursor].entity->base.level <= maxLevel &&
        Agnts[*cursor].gdata->ai != caster->faction &&
        ovc27_canCastSpell(caster, &Spells[spell], *cursor)) {
      return &Agnts[(*cursor)++];
    }
    (*cursor)++;
  }
  return 0;
}


/* 5ded:1c94 */

/* Saving throw of the battle agent `agnt` (by the level of its unit) against `kind`; saves
   against spells get the leader's wisdom bonus.  1 = saved. */
char ovc27_savingThrow(agnt_t far *agnt, unsigned char kind)
{
  unsigned char far *row;
  unsigned char level;
  unsigned char saveClass;
  signed char target;

  level = agnt->entity->base.level;
  saveClass = SAVE_CLASS(agnt->gdata);
  row = SaveTables[saveClass];
  if (saveClass == NO_SAVE_CLASS) {
    saveClass = 0;
    if (agnt->gdata->levelLimit <= 3) {
      level >>= 1;
    }
  }
  row = SaveTables[saveClass];
  while (*row != 0xFF && *row < level) {
    row += 6;
  }
  target = row[kind + 1];
  if (kind == SAVE_SPELL && ENT_PARTY(&agnt->entity->base) != NO_LEADER) {
    target -= manage_abilityModifier(GLeaderSheets[ENT_PARTY(&agnt->entity->base)]->stats[STAT_WISDOM]);
  }
  if (randBelow(20) + 1 < target) {
    return 0;
  }
  return 1;
}


/* 5ded:1d8e */

/* Saving throw of the map entity `e` against `kind`.  Note that a save against spells first
   sets the leader's wisdom to 18.  1 = saved. */
char ovc27_entitySavingThrow(agnt_t far *e, unsigned char kind)
{
  unsigned char far *row;
  unsigned char level;
  unsigned char saveClass;
  signed char target;

  level = e->level;
  saveClass = SAVE_CLASS(&AgntGs[e->gindex]);
  row = SaveTables[saveClass];
  if (saveClass == NO_SAVE_CLASS) {
    saveClass = 0;
    if (AgntGs[e->gindex].levelLimit <= 3) {
      level >>= 1;
    }
  }
  row = SaveTables[saveClass];
  while (*row != 0xFF && *row < level) {
    row += 6;
  }
  target = row[kind + 1];
  if (kind == SAVE_SPELL && ENT_PARTY(e) != NO_LEADER) {
    GLeaderSheets[ENT_PARTY(e)]->stats[STAT_WISDOM] = 18;
    target -= manage_abilityModifier(GLeaderSheets[ENT_PARTY(e)]->stats[STAT_WISDOM]);
  }
  if (randBelow(20) + 1 < target) {
    return 0;
  }
  return 1;
}


/* 5ded:1eb7 */

/* Drain up to `levels` levels from the entity `e`: lower its level, hit points and experience.
   Returns 1 when it had no level left to lose (it is left at level 1). */
char ovc27_drainLevels(agnt_t far *e, unsigned char levels)
{
  unsigned lostHp;
  char drained;
  unsigned char saveClass;

  lostHp = 0;
  while (levels-- && e->level != 0) {
    lostHp += ovc15_rollLevelHitPoints(e);
    e->level--;
  }
  if (!e->level) {
    e->level = 1;
    drained = 1;
  } else {
    drained = 0;
  }
  if (ENT_HP_MAX(e) <= lostHp) {
    ENT_HP_MAX(e) = 1;
  } else {
    ENT_HP_MAX(e) -= lostHp;
  }
  if (ENT_HP(e) <= lostHp) {
    ENT_HP(e) = 1;
  } else {
    ENT_HP(e) -= lostHp;
  }
  if (ENT_HP(e) > ENT_HP_MAX(e)) {
    ENT_HP(e) = ENT_HP_MAX(e);
  }
  saveClass = SAVE_CLASS(&AgntGs[e->gindex]);
  if (saveClass == NO_SAVE_CLASS) {
    saveClass = 0;
  }
  ENT_EXP(e) = EXP_BY_CLASS[saveClass][e->level - 1];
  return drained;
}


/* 5ded:1fe1 */

/* `attacker` drains `levels` levels from `victim`.  When the victim's unit has no level left
   the victim is defeated (returns 0); otherwise the strength of every agent of the unit is cut
   to its new hit points (returns 1). */
char ovc27_energyDrain(agnt_t far *attacker, agnt_t far *victim, unsigned char levels)
{
  entity_t far *e;
  register int i;

  e = victim->entity;
  if (ovc27_drainLevels(&e->base, levels)) {
    ovc41_defeatAgent(attacker, victim);
    return 0;
  }
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner != victim->owner) {
      continue;
    }
    if (Agnts[i].strengthMax > ENT_HP_MAX(&e->base)) {
      Agnts[i].strengthMax = ENT_HP_MAX(&e->base);
    }
    if (Agnts[i].strength > Agnts[i].strengthMax) {
      Agnts[i].strength = Agnts[i].strengthMax;
    }
  }
  play_sfxU(SFX_DRAIN, 0, audio_panFromX(&victim->x));
  return 1;
}
