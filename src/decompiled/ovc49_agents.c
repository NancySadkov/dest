/*
 * ovc49_agents.c - battle agents: the per-agent AI, animation choice and the per-frame update.
 * original: 8699:0000 - 8699:441f (9 functions)
 *
 * The battle field is a grid of 10 rows by 0x69 columns (AgntArrayA for walking agents,
 * AgntArrayB for flying ones, animVariant != 0); each cell holds the 1-based index of the agent
 * standing there, or 0.  An agent covers two rows (three for a flyer) and the columns of its
 * current animation's half width around x.
 *
 * During a battle several agent fields have a combat meaning (see the ACT_* codes below):
 *   targetX low/high byte  the signed x and y step of the agent's movement (-1, 0, 1);
 *   targetY                the frame counter of the current action;
 *   target                 the 0-based index of the agent being acted on;
 *   gindex                 the kind of attack (0..6) chosen by the AI;
 *   level                  the facing (0 or 1);
 *   health                 the current action (ACT_*);
 *   timer                  a free-running tick that varies the idle frames.
 */
#include "recovered.h"

#define GRID_ROWS       10
#define GRID_COLS       0x69
#define ARENA_MAX_X     0xD2
#define FIELD_TOP_Y     20      /* agents below this y are off the field (still arriving) */

/* Combat actions (agnt->health). */
#define ACT_IDLE        0
#define ACT_BACK_OFF    1       /* walking while facing the other way */
#define ACT_ATTACK      2       /* gindex says which attack */
#define ACT_SPECIAL     3       /* ability or spell; gindex 6 = at a target, 0 = at a friend */
#define ACT_SPECIAL4    4       /* sound 0x32; kind flag 0x4000, the agent's entity is engaged */
#define ACT_SPECIAL5    5       /* sound 0x1e; kind flag2 0x40 against a target with flag2 0x80 */
#define ACT_SPECIAL6    6       /* sound 0x1f; kind flag2 0x100 against a facing target */

/* The movement step kept in the two bytes of targetX. */
#define AGNT_DIR_X(a)   (((signed char far *)&(a)->targetX)[0])
#define AGNT_DIR_Y(a)   (((signed char far *)&(a)->targetX)[1])

/* A missile reuses its agent's record: destX is its screen x, the low byte of destY its screen
   y and the high byte its facing (non-zero = flying left). */
#define MISSILE_Y(a)    AGNT_FIELD(a, destY, 0)
#define MISSILE_LEFT(a) AGNT_FIELD(a, destY, 1)

/* An entity record's +0x14 status word (bit 1: protected by a mirror image) and +0x18 byte
   (engaged in combat). */
#define ENT_STATUS(e)   AGNT_WORD(e, frames, 1)
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)

/* The two halves of the battle view saved before the agents are drawn (ovc12). */
#define SAVED_CUT_TOP     (*(stg_t far * far *)&audioSaveCut1Ofs)
#define SAVED_CUT_BOTTOM  (*(stg_t far * far *)&audioSaveCut2Ofs)

/* Pixel (x, y) of a 320-wide screen buffer in segment `seg`. */
#define SCREEN_AT(seg, x, y) \
  ((unsigned char far *)MK_FP(seg, 0) + (y) * 320 + (x))

/* A flyer is drawn this far above the ground. */
#define FLYER_Y_OFS     (-22)

/* An agent's `frames` pointer addresses its kind's sprite set: an animation definition and a
   frame chain per animation id. */
#define AGNT_SPRITE(a)  ((spr_t far *)(a)->frames)


/* 8699:0000 */

/* Look for an enemy that can be fought in the grid cells within the reach of the agent's
   extents[1].  Stores the enemy's 1-based index in *found and returns it, or 0. */
char ovc49_findEnemyInReach1(agnt_t far *agnt, unsigned char far *found)
{
  unsigned char faction;
  int baseRow;
  int lane;
  int colStart;
  int colEnd;
  char colStep;
  char laneStep;
  spr_t far *sprite;
  anm_t far *anim;
  int row;
  int col;

  if (!agnt->gdata->extents[1][1]) {
    *found = 0;
    return 0;
  }
  faction = agnt->faction;
  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anms[agnt->frameIndex];
  baseRow = agnt->y >> 1;
  if (baseRow < 0) {
    baseRow = 0;
  }
  if (baseRow > 9) {
    baseRow = 9;
  }
  if (!(char)agnt->level) {
    colStep = 1;
    colStart = ((agnt->gdata->extents[1][0] + anim->halfWidth + agnt->x) >> 1) - 1;
    colEnd = colStart + ((agnt->gdata->extents[1][1] - agnt->gdata->extents[1][0]) >> 1);
  } else {
    colStep = -1;
    colStart = ((-agnt->gdata->extents[1][0] - anim->halfWidth + agnt->x) >> 1) + 1;
    colEnd = colStart - ((agnt->gdata->extents[1][1] - agnt->gdata->extents[1][0]) >> 1);
  }
  if (colStart < 0) {
    colStart = 0;
  }
  if (colEnd < 0) {
    colEnd = 0;
  }
  if (colStart >= GRID_COLS) {
    colStart = GRID_COLS - 1;
  }
  if (colEnd >= GRID_COLS) {
    colEnd = GRID_COLS - 1;
  }
  for (col = colStart; col != colEnd; col += colStep) {
    for (lane = 0; lane <= agnt->gdata->extents[1][2] >> 1; lane++) {
      for (laneStep = -1; (laneStep <= 1 && lane != 0) || (laneStep == -1 && lane == 0);
           laneStep += 2) {
        row = baseRow + lane * laneStep;
        if (row >= 0 && row < GRID_ROWS) {
          if (AgntArrayA[row][col] != 0 && AgntArrayA[row][col] <= AgntCount &&
              Agnts[AgntArrayA[row][col] - 1].faction != faction &&
              !Agnts[AgntArrayA[row][col] - 1].combatState) {
            *found = AgntArrayA[row][col];
            if (agnt_compute4(found)) {
              return *found;
            }
          }
          if (AgntArrayB[row][col] != 0 && AgntArrayB[row][col] <= AgntCount &&
              Agnts[AgntArrayB[row][col] - 1].faction != faction &&
              !Agnts[AgntArrayB[row][col] - 1].combatState) {
            *found = AgntArrayB[row][col];
            return *found;
          }
        }
      }
    }
  }
  *found = 0;
  return 0;
}


/* 8699:036e */

/* The same search within the reach of the agent's extents[0]. */
char ovc49_findEnemyInReach0(agnt_t far *agnt, unsigned char far *found)
{
  unsigned char faction;
  int baseRow;
  int lane;
  int colStart;
  int colEnd;
  char colStep;
  char laneStep;
  spr_t far *sprite;
  anm_t far *anim;
  int row;
  int col;

  if (!agnt->gdata->extents[0][1]) {
    *found = 0;
    return 0;
  }
  faction = agnt->faction;
  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anms[agnt->frameIndex];
  baseRow = agnt->y >> 1;
  if (baseRow < 0) {
    baseRow = 0;
  }
  if (baseRow > 9) {
    baseRow = 9;
  }
  if (!(char)agnt->level) {
    colStep = 1;
    colStart = ((agnt->gdata->extents[0][0] + anim->halfWidth + agnt->x) >> 1) - 1;
    colEnd = colStart + ((agnt->gdata->extents[0][1] - agnt->gdata->extents[0][0]) >> 1);
  } else {
    colStep = -1;
    colStart = ((-agnt->gdata->extents[0][0] - anim->halfWidth + agnt->x) >> 1) + 1;
    colEnd = colStart - ((agnt->gdata->extents[0][1] - agnt->gdata->extents[0][0]) >> 1);
  }
  if (colStart < 0) {
    colStart = 0;
  }
  if (colEnd < 0) {
    colEnd = 0;
  }
  if (colStart >= GRID_COLS) {
    colStart = GRID_COLS - 1;
  }
  if (colEnd >= GRID_COLS) {
    colEnd = GRID_COLS - 1;
  }
  for (col = colStart; col != colEnd; col += colStep) {
    for (lane = 0; lane <= agnt->gdata->extents[0][2] >> 1; lane++) {
      for (laneStep = -1; (laneStep <= 1 && lane != 0) || (laneStep == -1 && lane == 0);
           laneStep += 2) {
        row = baseRow + lane * laneStep;
        if (row >= 0 && row < GRID_ROWS) {
          if (AgntArrayA[row][col] != 0 && AgntArrayA[row][col] <= AgntCount &&
              Agnts[AgntArrayA[row][col] - 1].faction != faction &&
              !Agnts[AgntArrayA[row][col] - 1].combatState) {
            *found = AgntArrayA[row][col];
            if (agnt_compute4(found)) {
              return *found;
            }
          }
          if (AgntArrayB[row][col] != 0 && AgntArrayB[row][col] <= AgntCount &&
              Agnts[AgntArrayB[row][col] - 1].faction != faction &&
              !Agnts[AgntArrayB[row][col] - 1].combatState) {
            *found = AgntArrayB[row][col];
            return *found;
          }
        }
      }
    }
  }
  *found = 0;
  return 0;
}


/* 8699:06dc */

/* Are any of the grid cells the agent would cover already taken?  A walker covers two rows,
   a flyer three. */
char ovc49_isSpotTaken(agnt_t far *agnt)
{
  int colStart;
  int colEnd;
  spr_t far *sprite;
  anm_t far *anim;
  register int row;
  register int col;

  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anms[agnt->frameIndex];
  row = agnt->y >> 1;
  if (row < 0) {
    row = 0;
  }
  if (row >= GRID_ROWS - 2) {
    row = GRID_ROWS - 3;
  }
  colStart = (agnt->x - anim->halfWidth) >> 1;
  colEnd = (agnt->x + anim->halfWidth) >> 1;
  if (colStart < 0) {
    colStart = 0;
  }
  if (colEnd < 0) {
    colEnd = 0;
  }
  if (colStart >= GRID_COLS) {
    colStart = GRID_COLS - 1;
  }
  if (colEnd >= GRID_COLS) {
    colEnd = GRID_COLS - 1;
  }
  if (colEnd < colStart) {
    stExit(0x1e);
  }
  if (!agnt->animVariant) {
    for (col = colStart; col <= colEnd; col++) {
      if (AgntArrayA[row][col] != 0) {
        return 1;
      }
      if (AgntArrayA[row + 1][col] != 0) {
        return 1;
      }
    }
  } else {
    for (col = colStart; col <= colEnd; col++) {
      if (AgntArrayB[row][col] != 0) {
        return 1;
      }
      if (AgntArrayB[row + 1][col] != 0) {
        return 1;
      }
      if (AgntArrayB[row + 2][col] != 0) {
        return 1;
      }
    }
  }
  return 0;
}


/* 8699:0849 */

/* Is battle-field column x over water? */
char ovc49_isOverWater(int x)
{
  if (x < 0 || x > ARENA_MAX_X) {
    return 0;
  }
  return !columnIsLand[x];
}


/* 8699:0874 */

/* One AI step for Agnts[index] (`agnt`): wear off paralysis and webs, then choose what the agent
   does next - flee, attack an enemy in reach, use a special ability, regenerate, or wander. */
void ovc49_thinkAgent(agnt_t far *agnt, unsigned char index)
{
  unsigned distance;
  unsigned char found;
  int dirX;
  int dirY;
  char msg[0x50];
  char name[0x50];

  if (agnt->combatState) {
    return;
  }
  if (agnt->animFrame != 0xFF) {
    return;
  }
  if ((agnt->flags & 0x200) && !randBelow(12)) {
    agnt->flags &= ~0x200;
    uiNotify(stsprintf(msg, "%s is no longer paralyzed.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    ovc41_advanceAnimFrame(agnt);
    attact_drawAverageBar();
  }
  if ((agnt->flags & 0x100) &&
      (randBelow(0x40) == 0 || ((agnt->gdata->flags3 & 0x2000) && randBelow(0x20) == 0))) {
    agnt->flags &= ~0x100;
    uiNotify(stsprintf(msg, "%s breaks free of the web.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    AGNT_FIELD(agnt, state, 0) = 0;
    agnt_compute13(agnt);
    attact_drawAverageBar();
  }
  if (agnt->flags & 0xBC0) {
    AGNT_DIR_X(agnt) = 0;
    AGNT_DIR_Y(agnt) = 0;
    agnt->health = ACT_IDLE;
    return;
  }

  /* still arriving: march up onto the field */
  if (AGNT_DIR_Y(agnt) >= 0 && agnt->y > FIELD_TOP_Y && ovc49_isFleeing(agnt) == 0) {
    AGNT_DIR_Y(agnt) = -1;
    if (!AGNT_DIR_X(agnt)) {
      AGNT_DIR_X(agnt) = randBelow(3) - 1;
    }
    return;
  }

  if (ovc49_isFleeing(agnt)) {
    if (agnt->moveState == 2) {
      return;
    }
    if ((!AGNT_DIR_Y(agnt) && !AGNT_DIR_X(agnt) && randBelow(4) == 0) ||
        AGNT_DIR_Y(agnt) < 0 || agnt->moveState != 1 || randBelow(8) == 0) {
      agnt->moveState = 1;
      AGNT_DIR_Y(agnt) = randBelow(2);
      AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
      if (agnt->x < 0x2A) {
        AGNT_DIR_X(agnt) = -1;
      } else if (agnt->x > 0xB4) {
        AGNT_DIR_X(agnt) = 1;
      } else {
        AGNT_DIR_Y(agnt) = 1;
      }
    }
    return;
  }

  if (agnt->animVariant != 0 && agnt_canAct(agnt)) {
    /* a flyer */
    if ((agnt->gdata->flags & 0x400) && agnt->y <= FIELD_TOP_Y &&
        ovc49_findEnemyInReach1(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y &&
        ovc27_rollSpecialAction(agnt, found - 1)) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 1;
    } else if (agnt->y <= FIELD_TOP_Y && ovc27_leaderStatCheck(agnt, 3) &&
               ovc49_findEnemyInReach0(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 0;
    } else if ((agnt->gdata->flags2 & 0x200) && agnt->y <= FIELD_TOP_Y &&
               agnt_computeFrameExtents(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 4;
    } else if ((agnt->gdata->flags3 & 1) && agnt->y <= FIELD_TOP_Y &&
               agnt_computeFrameExtents(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 5;
    } else if (((AGNT_DIR_X(agnt) > 0 && agnt->x > 0xAA) ||
                (AGNT_DIR_X(agnt) < 0 && agnt->x < 0x34)) && randBelow(8) == 0) {
      /* turn back at the edge of the field */
      if (agnt_directionTo(agnt, &dirX, &dirY, &distance)) {
        AGNT_DIR_Y(agnt) = dirY;
      } else {
        AGNT_DIR_Y(agnt) = 0;
      }
      AGNT_DIR_X(agnt) = -AGNT_DIR_X(agnt);
      Agnts[index].health = ACT_BACK_OFF;
      agnt->targetY = 0;
    }
    return;
  }

  if (agnt->animVariant || !agnt_canAct(agnt) || agnt->moveState || agnt->animFrame != 0xFF) {
    return;
  }
  /* a walker */
  if ((agnt->gdata->flags & 1) && ovc27_leaderStatCheck(agnt, 2) &&
      agnt_acquireTarget(agnt, &found)) {
    agnt->health = ACT_SPECIAL;
    agnt->targetY = 0;
    agnt->target = found - 1;
    agnt->gindex = 6;
  } else if ((agnt->gdata->flags & 1) && agnt->entity->base.level >= 2 &&
             ovc27_leaderStatCheck(agnt, 2) && agnt_findPlacementCell(agnt, &found, index)) {
    agnt->health = ACT_SPECIAL;
    agnt->targetY = 0;
    agnt->target = found - 1;
    agnt->flags |= 0x18;
    agnt->gindex = 0;
  } else if ((agnt->gdata->flags & 0x400) && agnt->y <= FIELD_TOP_Y &&
             ovc49_findEnemyInReach1(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y &&
             ovc27_rollSpecialAction(agnt, found - 1)) {
    agnt->health = ACT_ATTACK;
    agnt->targetY = 0;
    agnt->target = found - 1;
    agnt->gindex = 1;
  } else if (agnt->y <= FIELD_TOP_Y && ovc27_leaderStatCheck(agnt, 3)) {
    if (ovc49_findEnemyInReach0(agnt, &found) && Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 0;
    } else if ((agnt->gdata->flags2 & 1) && agnt_computeFrameExtents(agnt, &found) &&
               Agnts[found - 1].y <= FIELD_TOP_Y &&
               (!(agnt->gdata->flags3 & 0x400) || randBelow(0x14) == 0) &&
               agnt_compute16(agnt, &Agnts[found - 1])) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 2;
    } else if ((agnt->gdata->flags2 & 0x200) && agnt_computeFrameExtents(agnt, &found) &&
               (!(agnt->gdata->flags3 & 0x400) || randBelow(0x14) == 0) &&
               Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 4;
    } else if ((agnt->gdata->flags3 & 1) && agnt_computeFrameExtents(agnt, &found) &&
               Agnts[found - 1].y <= FIELD_TOP_Y) {
      agnt->health = ACT_ATTACK;
      agnt->targetY = 0;
      agnt->target = found - 1;
      agnt->gindex = 5;
    }
  } else if (agnt->y <= FIELD_TOP_Y && randBelow(0x20) == 0 && (agnt->gdata->flags & 0x4000) &&
             agnt->health != ACT_SPECIAL4 && ENT_ENGAGED(&agnt->entity->base) != 0) {
    agnt->health = ACT_SPECIAL4;
    agnt->targetY = 0;
    play_sfxU(0x32, 0, audio_panFromX(&agnt->x));
  } else if (agnt->y <= FIELD_TOP_Y && randBelow(8) == 0 && (agnt->gdata->flags2 & 0x40) &&
             agnt->health != ACT_SPECIAL5 && ovc49_findEnemyInReach1(agnt, &found) &&
             (Agnts[found - 1].gdata->flags2 & 0x80)) {
    play_sfxU(0x1E, 0, audio_panFromX(&Agnts[index].x));
    agnt->target = found - 1;
    agnt->health = ACT_SPECIAL5;
    agnt->targetY = 0;
  } else if (agnt->y <= FIELD_TOP_Y && (agnt->gdata->flags2 & 0x100) &&
             agnt->health != ACT_SPECIAL6 && ovc49_findEnemyInReach1(agnt, &found) &&
             agnt_compute12(agnt, &Agnts[found - 1]) && !(Agnts[found - 1].flags & 0x800) &&
             (Agnts[found - 1].gdata->flags & 4)) {
    play_sfxU(0x1F, 0, audio_panFromX(&Agnts[index].x));
    agnt->target = found - 1;
    agnt->health = ACT_SPECIAL6;
    agnt->targetY = 0;
    agnt->gindex = 3;
  } else if ((agnt->gdata->flags3 & 0x200) && agnt->strength + 3 <= agnt->strengthMax &&
             randBelow(0x40) == 0) {
    agnt->strength += 3;
    play_sfxU(0x4A, 0, audio_panFromX(&agnt->x));
    uiNotify(stsprintf(msg, "%s regenerates 3 hitpoints to a total of %d hitpoints.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name)), agnt->strength),
             GSavedBlitSeg);
  } else if ((!AGNT_DIR_X(agnt) && !AGNT_DIR_Y(agnt)) || randBelow(8) == 0) {
    /* wander */
    if (agnt->health == ACT_SPECIAL4) {
      return;
    }
    if (randBelow(12) == 0) {
      if (!AGNT_DIR_X(agnt) && !AGNT_DIR_Y(agnt)) {
        AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
        AGNT_DIR_Y(agnt) = randBelow(3) - 1;
      } else {
        AGNT_DIR_X(agnt) = 0;
        AGNT_DIR_Y(agnt) = 0;
      }
    } else if (agnt_directionTo(agnt, &dirX, &dirY, &distance)) {
      AGNT_DIR_Y(agnt) = dirY;
      if (distance < 0x6E && (agnt->gdata->flags3 & 0x10)) {
        /* keeps its distance */
        if (distance < 0x30) {
          if (agnt->screenX >= 0x14 && agnt->screenX <= 0xBE) {
            if (dirX == 0) {
              AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
            } else {
              AGNT_DIR_X(agnt) = -dirX;
            }
          } else {
            AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
            AGNT_DIR_Y(agnt) = randBelow(3) - 1;
          }
        } else {
          if (dirX >= 0) {
            agnt->level = 0;
          } else {
            agnt->level = 1;
          }
          AGNT_DIR_X(agnt) = 0;
          AGNT_DIR_Y(agnt) = 0;
        }
      } else if (distance < 6) {
        if (dirX >= 0) {
          agnt->level = 0;
        } else {
          agnt->level = 1;
        }
        AGNT_DIR_X(agnt) = 0;
        AGNT_DIR_Y(agnt) = 0;
      } else if (dirX == 0) {
        AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
      } else {
        AGNT_DIR_X(agnt) = dirX;
      }
    } else {
      if (randBelow(8) == 0) {
        if (!AGNT_DIR_X(agnt)) {
          AGNT_DIR_X(agnt) = randBelow(2) * 2 - 1;
        } else {
          AGNT_DIR_X(agnt) = 0;
        }
      }
      AGNT_DIR_Y(agnt) = 0;
    }
    if ((AGNT_DIR_X(agnt) > 0 && agnt->level != 0) ||
        (AGNT_DIR_X(agnt) < 0 && !(char)agnt->level)) {
      agnt->health = ACT_BACK_OFF;
    } else {
      agnt->health = ACT_IDLE;
    }
  }
}


/* 8699:1711 */

/* Is the agent leaving the battle (routed, its entity gone, or a side's agent when both sides
   are on the field)? */
unsigned char ovc49_isFleeing(agnt_t far *agnt)
{
  return agnt->moveState < 2 &&
         ((agnt->flags & 4) || agnt->moveState == 1 || (agnt->teamCode == 2 && BothFactions));
}


/* 8699:1753 */

/* Store `value` (the agent's 1-based index, or 0 to clear) in the grid cells the agent covers. */
void ovc49_fillGridCells(unsigned char value, agnt_t far *agnt)
{
  spr_t far *sprite;
  anm_t far *anim;
  int colEnd;
  register int colStart;
  register int row;

  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anms[agnt->frameIndex];
  row = agnt->y >> 1;
  if (row < 0) {
    row = 0;
  }
  if (row >= GRID_ROWS - 2) {
    row = GRID_ROWS - 3;
  }
  colStart = (agnt->x - anim->halfWidth) >> 1;
  colEnd = (agnt->x + anim->halfWidth) >> 1;
  if (colStart < 0) {
    colStart = 0;
  }
  if (colEnd < 0) {
    colEnd = 0;
  }
  if (colStart >= GRID_COLS) {
    colStart = GRID_COLS - 1;
  }
  if (colEnd >= GRID_COLS) {
    colEnd = GRID_COLS - 1;
  }
  if (!agnt->animVariant) {
    _fmemset(&AgntArrayA[row][colStart], value, colEnd - colStart + 1);
    _fmemset(&AgntArrayA[row + 1][colStart], value, colEnd - colStart + 1);
  } else {
    _fmemset(&AgntArrayB[row][colStart], value, colEnd - colStart + 1);
    _fmemset(&AgntArrayB[row + 1][colStart], value, colEnd - colStart + 1);
    _fmemset(&AgntArrayB[row + 2][colStart], value, colEnd - colStart + 1);
  }
}


/* 8699:18c4 */

/* Choose the agent's animation (frameIndex) from its state, action, movement and the slope of
   the ground under it, and keep its action frame counter in the animation's range.  Returns
   the chosen animation. */
unsigned char ovc49_pickAnimation(agnt_t far *agnt)
{
  unsigned char frame;
  unsigned char facing;
  spr_t far *sprite;
  anm_t far *anim;
  register int step;
  register int slope;

  sprite = AGNT_SPRITE(agnt);
  slope = columnSlope[agnt_clampX(agnt->x)];
  if (agnt->combatState == 1) {
    /* dying */
    if (agnt->gdata->flags3 & 2) {
      frame = 0x12;
    } else if (!agnt->animVariant) {
      if (AGNT_DIR_X(agnt) > 0) {
        if (AGNT_DIR_Y(agnt) < 0) {
          step = 0;
        } else if (!AGNT_DIR_Y(agnt)) {
          step = 1;
        } else {
          step = 2;
        }
      } else {
        if (AGNT_DIR_Y(agnt) < 0) {
          step = 5;
        } else if (!AGNT_DIR_Y(agnt)) {
          step = 4;
        } else {
          step = 3;
        }
      }
      switch ((agnt->timer + step) % 6) {
      case 0:
        facing = 0;
        frame = 2;
        break;
      case 1:
        facing = 0;
        frame = 0;
        break;
      case 2:
        facing = 0;
        frame = 1;
        break;
      case 3:
        facing = 1;
        frame = 1;
        break;
      case 4:
        facing = 1;
        frame = 0;
        break;
      case 5:
        facing = 1;
        frame = 2;
        break;
      }
    } else {
      switch (agnt->timer & 3) {
      case 0:
        facing = 0;
        frame = 4;
        break;
      case 1:
        facing = 1;
        frame = 5;
        break;
      case 2:
        facing = 1;
        frame = 4;
        break;
      case 3:
        facing = 0;
        frame = 5;
        break;
      }
    }
  } else if (agnt->combatState == 2) {
    if (sprite->frames[0x12] != 0) {
      frame = 0x12;
    } else if (!agnt->animVariant) {
      frame = 0;
    } else {
      frame = 4;
    }
  } else {
    if (AGNT_DIR_X(agnt) > 0) {
      facing = 0;
      if (AGNT_DIR_Y(agnt) > 0) {
        frame = 1;
      } else if (AGNT_DIR_Y(agnt) < 0) {
        frame = 2;
      } else if (slope > 7) {
        frame = 2;
      } else if (slope < -7) {
        frame = 1;
      } else {
        frame = 0;
      }
    } else if (AGNT_DIR_X(agnt) < 0) {
      facing = 1;
      if (AGNT_DIR_Y(agnt) > 0) {
        frame = 1;
      } else if (AGNT_DIR_Y(agnt) < 0) {
        frame = 2;
      } else if (slope > 7) {
        frame = 1;
      } else if (slope < -7) {
        frame = 2;
      } else {
        frame = 0;
      }
    } else {
      facing = agnt->level;
      if (AGNT_DIR_Y(agnt) > 0) {
        frame = 1;
      } else if (AGNT_DIR_Y(agnt) < 0) {
        frame = 2;
      } else if (!(agnt->flags & 0x100)) {
        frame = 1;
      } else {
        switch (randBelow(3)) {
        case 0:
          frame = 0;
          break;
        case 1:
          frame = 2;
          break;
        case 2:
          frame = 1;
          break;
        }
      }
    }
    if (agnt->animVariant != 0) {
      frame = 4;
      if (agnt->health == ACT_ATTACK) {
        frame = 0xF;
      } else if (agnt->health == ACT_BACK_OFF) {
        frame = 5;
      }
      if (sprite->frames[frame] == 0) {
        frame = 4;
      }
    } else if (agnt->health == ACT_ATTACK) {
      if (agnt->gindex == 1 && sprite->frames[7] != 0) {
        frame = 7;
      } else if (agnt->gindex == 2 && sprite->frames[0x14] != 0) {
        frame = 0x14;
      } else {
        frame = 3;
      }
    } else if (agnt->health == ACT_SPECIAL) {
      if (sprite->frames[7] == 0) {
        frame = 3;
      } else {
        frame = 7;
      }
    } else if (agnt->health == ACT_BACK_OFF) {
      if (sprite->frames[0x11] != 0) {
        frame = 0x11;
      }
    } else if (agnt->health == ACT_SPECIAL4) {
      if (sprite->frames[0x13] != 0) {
        frame = 0x13;
      }
    } else if (agnt->health == ACT_SPECIAL5 || agnt->health == ACT_SPECIAL6) {
      if (sprite->frames[0x15] != 0) {
        frame = 0x15;
      }
    }
  }
  if (sprite->frames[frame] == 0) {
    if (agnt->animVariant != 0) {
      frame = 4;
    } else {
      frame = 0;
    }
  }
  if (!agnt->animVariant && frame != 0x12 && !(char)agnt->health && !AGNT_DIR_Y(agnt) &&
      !AGNT_DIR_X(agnt)) {
    agnt->targetY = 0;
  }
  agnt->level = facing;
  agnt->frameIndex = frame;
  anim = sprite->anms[frame];
  if (anim->startFrame == 0xFF) {
    if (anim->nframes > (int)agnt->targetY + 1) {
      return frame;
    }
    if (agnt->gdata->flags3 & 4) {
      if (agnt->animFrame == 0xFF) {
        animBranchCode = 1;
        agnt_resetRecord(agnt);
      } else {
        agnt->health = ACT_IDLE;
      }
    } else {
      agnt->health = ACT_IDLE;
    }
    if (anim->nframes <= (int)agnt->targetY) {
      agnt->targetY = 0;
    }
  } else if (anim->nframes <= (int)agnt->targetY) {
    agnt->targetY = anim->startFrame;
  }
  return frame;
}


/* 8699:1e09 */

/* One battle frame: let every agent think, move it (stepping back from water, the field's
   edges and occupied cells), then draw it with its state effects, fire the event of its
   current action, fly its missile or spell, and finally remove the dead and the departed,
   release the charmed once a side is beaten and drop entities that no longer field anyone. */
void ovc49_stepAgents(void)
{
  char side0;               /* a free faction-0 agent is still fighting */
  char side1;               /* ... a faction-1 agent */
  char beaten;              /* one side has no free agent left */
  char released;            /* a charmed agent was released this frame */
  spr_t far *sprite;
  spr_t far *missileSprite;
  anm_t far *anim;
  char sides[2];            /* the factions on the field */
  frm_t far *gfx;
  int frameNo;
  unsigned char frame;
  unsigned char victim;
  char moved;
  unsigned char missileAnim;
  char onLand;              /* inside the field and not over water */
  char onField;             /* ... and up on the field */
  int i;
  int oldX;
  int oldY;
  int screenY;
  brect_t clip[1] = { { 12, 7, 222, 150, 0xA000 } };   /* the battle view (an array: the
                                                           original copies it with SCOPY) */
  register int screenX;
  register int e;

  AgentsChanged = 0;
  clip->seg = GSavedBlitSeg;
  GGameState = 0x2B;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  blitLoadRleGfx(SAVED_CUT_TOP, SCREEN_AT(clip->seg, 12, 7));
  blitLoadRleGfx(SAVED_CUT_BOTTOM, SCREEN_AT(clip->seg, 12, 78));
  GGameState = 0x2C;
  bldrec_drawCursorRow(clip);
  _fmemset(sides, 0, 2);
  for (i = 0; i < AgntCount; i++) {
    sides[Agnts[i].faction] = 1;
  }
  if (sides[0] != 0 && sides[1] != 0) {
    BothFactions = 1;
  } else {
    BothFactions = 0;
  }
  GGameState = 0x2D;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }

  /* think and move */
  for (i = 0; i < AgntCount; i++) {
    sprite = AGNT_SPRITE(&Agnts[i]);
    ovc49_fillGridCells(0, &Agnts[i]);
    ovc49_thinkAgent(&Agnts[i], i);
    oldX = Agnts[i].x;
    oldY = Agnts[i].y;
    frame = ovc49_pickAnimation(&Agnts[i]);
    anim = sprite->anms[frame];
    gfx = stash_copyPalette((cte_t far *)sprite->frames[frame], Agnts[i].targetY);
    if (AGNT_DIR_X(&Agnts[i]) > 0) {
      Agnts[i].x += (signed char)gfx->ow;
    } else if (AGNT_DIR_X(&Agnts[i]) < 0) {
      Agnts[i].x -= (signed char)gfx->ow;
    }
    moved = 1;
    if (AGNT_DIR_Y(&Agnts[i]) > 0) {
      Agnts[i].y += anim->maxDy;
    } else if (AGNT_DIR_Y(&Agnts[i]) < 0) {
      Agnts[i].y -= anim->maxDy;
    } else {
      moved = 0;
    }
    if (Agnts[i].y > FIELD_TOP_Y) {
      /* twice as fast off the field */
      if (AGNT_DIR_Y(&Agnts[i]) > 0) {
        Agnts[i].y += anim->maxDy;
      } else if (AGNT_DIR_Y(&Agnts[i]) < 0) {
        Agnts[i].y -= anim->maxDy;
      }
    }
    onLand = Agnts[i].x >= 0 && Agnts[i].x <= ARENA_MAX_X && Agnts[i].y >= 0 &&
             (Agnts[i].animVariant || !ovc49_isOverWater(Agnts[i].x));
    onField = onLand != 0 && Agnts[i].y <= FIELD_TOP_Y;
    if (Agnts[i].animVariant != 0) {
      screenY = columnScreenY[agnt_clampX(Agnts[i].x)] + Agnts[i].y + FLYER_Y_OFS;
    } else {
      screenY = columnScreenY[agnt_clampX(Agnts[i].x)] + Agnts[i].y + 3;
    }
    Agnts[i].screenY = screenY;
    if (Agnts[i].health == ACT_SPECIAL5 && Agnts[i].target != 0xFF) {
      ovc41_placeTargetOf(i);
    }

    if (ovc49_isFleeing(&Agnts[i]) && Agnts[i].y >= 0 &&
        (Agnts[i].x < 0 || Agnts[i].x > ARENA_MAX_X || Agnts[i].screenY - gfx->y >= 0x96)) {
      /* fled off the field */
      Agnts[i].moveState = 2;
    } else if (!Agnts[i].animVariant && ovc49_isOverWater(Agnts[i].x)) {
      /* walked into water: back off */
      Agnts[i].x = oldX;
      Agnts[i].y = oldY;
      if (!AGNT_DIR_X(&Agnts[i])) {
        AGNT_DIR_X(&Agnts[i]) = randBelow(3) - 1;
      } else {
        AGNT_DIR_X(&Agnts[i]) = -AGNT_DIR_X(&Agnts[i]);
      }
      if (ovc49_isFleeing(&Agnts[i])) {
        AGNT_DIR_Y(&Agnts[i]) = randBelow(2);
      } else {
        AGNT_DIR_Y(&Agnts[i]) = randBelow(3) - 1;
      }
      if (!AGNT_DIR_X(&Agnts[i])) {
        AGNT_DIR_Y(&Agnts[i]) = 0;
      }
      if ((AGNT_DIR_X(&Agnts[i]) > 0 && Agnts[i].level != 0) ||
          (AGNT_DIR_X(&Agnts[i]) < 0 && !(char)Agnts[i].level)) {
        Agnts[i].health = ACT_BACK_OFF;
      }
      moved = 0;
      Agnts[i].targetY = 0;
      ovc49_pickAnimation(&Agnts[i]);
    } else if (!onLand ||
               (!onField && AGNT_DIR_Y(&Agnts[i]) >= 0 && ovc49_isFleeing(&Agnts[i]) == 0)) {
      /* left the field without fleeing: turn round */
      if (Agnts[i].moveState != 2) {
        Agnts[i].x = oldX;
        Agnts[i].y = oldY;
        if (!(Agnts[i].flags & 0xBC0)) {
          if (AGNT_DIR_X(&Agnts[i]) != 0) {
            AGNT_DIR_X(&Agnts[i]) = -AGNT_DIR_X(&Agnts[i]);
          } else {
            AGNT_DIR_X(&Agnts[i]) = randBelow(2) * 2 - 1;
          }
          AGNT_DIR_Y(&Agnts[i]) = randBelow(3) - 1;
        }
        if ((AGNT_DIR_X(&Agnts[i]) > 0 && Agnts[i].level != 0) ||
            (AGNT_DIR_X(&Agnts[i]) < 0 && !(char)Agnts[i].level)) {
          Agnts[i].health = ACT_BACK_OFF;
        }
        moved = 0;
        Agnts[i].targetY = 0;
        ovc49_pickAnimation(&Agnts[i]);
      }
    } else if (ovc49_isSpotTaken(&Agnts[i])) {
      /* bumped into another agent */
      Agnts[i].x = oldX;
      Agnts[i].y = oldY;
      if (Agnts[i].animVariant != 0 && !AGNT_DIR_X(&Agnts[i])) {
        AGNT_DIR_X(&Agnts[i]) = randBelow(2) * 2 - 1;
      } else if (Agnts[i].animVariant != 0) {
        AGNT_DIR_X(&Agnts[i]) = -AGNT_DIR_X(&Agnts[i]);
      } else {
        AGNT_DIR_X(&Agnts[i]) = 0;
      }
      AGNT_DIR_Y(&Agnts[i]) = 0;
      Agnts[i].targetY = 0;
      if ((AGNT_DIR_X(&Agnts[i]) > 0 && Agnts[i].level != 0) ||
          (AGNT_DIR_X(&Agnts[i]) < 0 && !(char)Agnts[i].level)) {
        Agnts[i].health = ACT_BACK_OFF;
      }
      moved = 0;
      ovc49_pickAnimation(&Agnts[i]);
    }
    ovc49_fillGridCells(i + 1, &Agnts[i]);
    if (moved != 0 && agnt_sortByY(i)) {
      i--;
    }
  }
  GGameState = 0x2E;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }

  /* draw and act */
  for (i = 0; i < AgntCount; i++) {
    sprite = AGNT_SPRITE(&Agnts[i]);
    frameNo = Agnts[i].targetY;
    frame = Agnts[i].frameIndex;
    anim = sprite->anms[frame];
    GGameState = 0x37;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    gfx = stash_copyPalette((cte_t far *)sprite->frames[frame], Agnts[i].targetY);
    GGameState = 0x38;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    screenX = Agnts[i].x + 12;
    if (Agnts[i].animVariant != 0) {
      screenY = columnScreenY[agnt_clampX(Agnts[i].x)] + Agnts[i].y + Agnts[i].gdata->yOffset +
                FLYER_Y_OFS;
    } else {
      screenY = columnScreenY[agnt_clampX(Agnts[i].x)] + Agnts[i].y + 3;
    }
    Agnts[i].screenX = screenX;
    Agnts[i].screenY = screenY;

    if (Agnts[i].flags & 0x800) {
      /* drawn dissolving */
      gfxRlePrepare((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level,
                    0xFF, 0, 0);
    } else if (!Agnts[i].combatState) {
      GGameState = 0x32;
      blitGfxRect((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level);
      GGameState = 0x33;
      if (Agnts[i].flags & 0x64) {
        blitGfxRect((stgo_t far *)crossBlitType2[Agnts[i].timer-- & 3], screenX,
                    screenY - anim->y, clip, 0x10, Agnts[i].level);
      }
    } else if (Agnts[i].combatState == 1) {
      /* hit */
      if (Agnts[i].gdata->flags3 & 2) {
        blitGfxRect((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level);
        if (anim->nframes <= (int)Agnts[i].targetY + 1) {
          Agnts[i].combatState = 0;
        }
      } else {
        blitGfxRect((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level);
        blitGfxRect((stgo_t far *)crossBlitType2[Agnts[i].timer & 3], screenX,
                    screenY - anim->y, clip, 0x10, Agnts[i].level);
        if (Agnts[i].timer != 0) {
          Agnts[i].timer--;
        } else {
          Agnts[i].combatState = 0;
        }
      }
    } else if (Agnts[i].combatState == 2) {
      /* dying: fade out, or play the death animation */
      if (frame != 0x12) {
        gfxRlePrepare((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level,
                      1, Agnts[i].timer * 25, randBelow(0x100));
        if (Agnts[i].timer != 0) {
          Agnts[i].timer--;
        } else {
          Agnts[i].moveState = 2;
          ovc41_blastNearbyAgents(i);
        }
      } else {
        blitGfxRect((stgo_t far *)&gfx->type2, screenX, screenY, clip, 0x10, Agnts[i].level);
        if (anim->nframes <= (int)Agnts[i].targetY + 1) {
          Agnts[i].moveState = 2;
          ovc41_blastNearbyAgents(i);
        }
      }
    }
    if (AGNT_FIELD(&Agnts[i], state, 0) != 0) {
      agnt_drawSpriteFrame(i, clip);
    }

    if ((Agnts[i].flags & 8) && anim->eventFrame == Agnts[i].targetY) {
      ovc41_resolveSpecialAttack(&Agnts[i], Agnts[i].target);
    } else if (anim->eventFrame == Agnts[i].targetY && !Agnts[i].combatState &&
               Agnts[i].animFrame == 0xFF) {
      /* the event frame of the action: check the victim is still in reach */
      if (!Agnts[i].gindex) {
        if (ovc49_findEnemyInReach0(&Agnts[i], &victim)) {
          Agnts[i].target = victim - 1;
        } else {
          if (Agnts[i].frameIndex == 3 || Agnts[i].frameIndex == 0xF) {
            play_sfxU(0x33, 0, audio_panFromX(&Agnts[i].x));
          }
          animBranchCode = 9;
          agnt_advanceAnimFrame(&Agnts[i]);
        }
      } else if (Agnts[i].gindex == 1) {
        if (ovc49_findEnemyInReach1(&Agnts[i], &victim) &&
            ovc27_canAffectTarget(&Agnts[i], victim - 1)) {
          Agnts[i].target = victim - 1;
        } else {
          animBranchCode = 10;
          agnt_advanceAnimFrame(&Agnts[i]);
        }
      } else if (Agnts[i].gindex == 2 || Agnts[i].gindex == 4 || Agnts[i].gindex == 5) {
        if (agnt_computeFrameExtents(&Agnts[i], &victim)) {
          Agnts[i].target = victim - 1;
        } else {
          animBranchCode = 11;
          agnt_advanceAnimFrame(&Agnts[i]);
        }
      }
      victim = Agnts[i].target + 1;
      if (!victim || Agnts[victim - 1].combatState != 0 ||
          (Agnts[i].gindex != 6 &&
           (Agnts[i].y > FIELD_TOP_Y || Agnts[victim - 1].y > FIELD_TOP_Y))) {
        animBranchCode = 12;
        agnt_advanceAnimFrame(&Agnts[i]);
      } else if (Agnts[i].gindex == 1) {
        if (!ovc27_castSpell(i)) {
          animBranchCode = 15;
          agnt_advanceAnimFrame(&Agnts[i]);
        }
      } else if ((Agnts[i].gindex == 2 || Agnts[i].gindex == 4) && Agnts[i].animFrame == 0xFF) {
        /* launch a missile */
        play_sfxU(anim->sfxId, 0, audio_panFromX(&Agnts[i].x));
        Agnts[i].animFrame = 0;
        Agnts[i].variant = 0;
        MISSILE_Y(&Agnts[i]) = anim->missileDy + screenY;
        if (!(char)Agnts[i].level) {
          Agnts[i].destX = anim->missileDx + screenX;
        } else {
          Agnts[i].destX = screenX - anim->missileDx;
        }
        MISSILE_LEFT(&Agnts[i]) = Agnts[i].level;
      } else if (Agnts[i].gindex == 0 && !(Agnts[i].gdata->flags & 8)) {
        play_sfxU(anim->sfxId, 0, audio_panFromX(&Agnts[i].x));
        ovc41_resolveSpecialAttack(&Agnts[i], Agnts[i].target);
      } else if (Agnts[i].gindex == 3) {
        /* a deadly touch */
        if (agnt_compute12(&Agnts[i], &Agnts[victim - 1]) &&
            !(Agnts[victim - 1].flags & 0x800)) {
          if ((ENT_STATUS(&Agnts[victim - 1].entity->base) & 2) && !randBelow(2) &&
              (Agnts[i].flags & 0x800)) {
            play_sfxU(0x1B, 0, audio_panFromX(&Agnts[i].x));
            ovc41_killAgent(&Agnts[victim - 1]);
            Agnts[i].flags |= 0x800;
          } else {
            ovc41_killAgent(&Agnts[victim - 1]);
            Agnts[victim - 1].flags |= 0x800;
            play_sfxU(0x1B, 0, audio_panFromX(&Agnts[victim - 1].x));
          }
        }
        animBranchCode = 13;
        agnt_advanceAnimFrame(&Agnts[i]);
      } else if (Agnts[i].gindex == 5) {
        play_sfxU(anim->sfxId, 0, audio_panFromX(&Agnts[i].x));
        Agnts[i].animFrame = 0xF5;
        Agnts[i].variant = 1;
      } else if (Agnts[i].gindex == 6) {
        play_sfxU(anim->sfxId, 0, audio_panFromX(&Agnts[i].x));
        ovc41_resolveSpecialAttack(&Agnts[i], Agnts[i].target);
      } else {
        animBranchCode = 14;
        agnt_advanceAnimFrame(&Agnts[i]);
      }
    }
    GGameState = 0x39;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    Agnts[i].targetY++;

    /* the agent's missile or spell (animFrame is its frame, variant its spell) */
    if (Agnts[i].animFrame == 0xFF) {
      continue;
    }
    if (Agnts[i].target == 0xFF) {
      agnt_resetRecord(&Agnts[i]);
      animBranchCode = 7;
    } else if (Agnts[i].variant != 0 && !Spells[Agnts[i].variant - 1].missileAnim) {
      ovc27_drawSpell(i, clip);
    } else {
      frameNo = Agnts[i].animFrame;
      missileSprite = sprite;
      if (Agnts[i].variant != 0) {
        missileAnim = Spells[Agnts[i].variant - 1].missileAnim;
      } else {
        missileAnim = 6;
      }
      if (missileSprite->anms[missileAnim] == NULL) {
        missileSprite = FAR_T_AS(spr_t, SprProjectiles);
      }
      anim = missileSprite->anms[missileAnim];
      if (missileSprite->anms[missileAnim] == NULL) {
        stExit(0xF);
      }
      gfx = stash_copyPalette((cte_t far *)missileSprite->frames[missileAnim], frameNo);
      GGameState = 0x30;
      blitGfxRect((stgo_t far *)&gfx->type2, Agnts[i].destX, MISSILE_Y(&Agnts[i]), clip, 0x10,
                  MISSILE_LEFT(&Agnts[i]));
      GGameState = 0x31;
      if (anim->flags & 2) {
        agnt_setAnimation(&Agnts[i], anim, (unsigned char far *)gfx);
      } else {
        if (!(signed char)MISSILE_LEFT(&Agnts[i])) {
          Agnts[i].destX += (signed char)gfx->ow;
        } else {
          Agnts[i].destX -= (signed char)gfx->ow;
        }
        frameNo++;
        if (anim->eventFrame + 1 == frameNo) {
          ovc41_specialAttack(&Agnts[i], Agnts[i].target);
        }
        if (anim->nframes <= frameNo) {
          animBranchCode = 8;
          agnt_resetRecord(&Agnts[i]);
        } else {
          Agnts[i].animFrame = frameNo;
        }
      }
    }
  }
  GGameState = 0x3A;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  constr_blitRowObjects(clip);
  GGameState = 0x2F;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  if (AgentsChanged) {
    attact_markCursorEntities();
    AgentsChanged = 0;
  }

  /* is one side beaten? */
  side0 = 0;
  side1 = 0;
  for (i = AgntCount - 1; i >= 0; i--) {
    if (!(Agnts[i].flags & 0xAE4) && Agnts[i].moveState != 2) {
      if (Agnts[i].faction != 0) {
        side1 = 1;
      } else {
        side0 = 1;
      }
      if (side1 != 0 && side0 != 0) {
        break;
      }
    }
  }
  if (!side0 || !side1) {
    beaten = 1;
  } else {
    beaten = 0;
  }
  released = 0;
  for (i = AgntCount - 1; i >= 0; i--) {
    if (Agnts[i].moveState == 2) {
      ovc41_removeAgent(i, 0);
      AgentsChanged = 1;
    } else if (beaten != 0 && (Agnts[i].flags & 0xAE4)) {
      /* the charmed and held come free: back to their own side, or they die when it is gone */
      released = 1;
      AGNT_FIELD(&Agnts[i], state, 0) = 0;
      if ((Agnts[i].flags & 0x800) || (Agnts[i].gdata->ai != 0 && !side1) ||
          (!Agnts[i].gdata->ai && !side0)) {
        Agnts[i].flags &= 0xF51B;
        Agnts[i].strength = 0;
        Agnts[i].timer = 10;
        Agnts[i].combatState = 2;
        Agnts[i].targetY = 0;
      } else {
        Agnts[i].flags &= 0xF51B;
        Agnts[i].faction = Agnts[i].gdata->ai;
        ovc41_advanceAnimFrame(&Agnts[i]);
      }
      AgentsChanged = 1;
    }
  }
  if (AgentsChanged) {
    attact_markCursorEntities();
    AgentsChanged = 0;
  }
  if (released != 0) {
    play_sfxU(0x3B, 0, 0x80);
  }

  /* entities under the cursor columns that no longer field an agent leave the battle */
  for (e = EntityCount - 1; e >= 0; e--) {
    if (!Entities[e].base.animFrame && bldrec_isCursorCell(Entities[e].base.x, Entities[e].base.y)) {
      for (i = AgntCount - 1; i >= 0; i--) {
        if (Agnts[i].owner == e) {
          break;
        }
      }
      if (i < 0) {
        ovc15_removeEntity(e);
        constructionDirty = 1;
      }
    }
  }
  ovc41_debugDumpGrids();
}
