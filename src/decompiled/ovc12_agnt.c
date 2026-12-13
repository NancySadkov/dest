/*
 * ovc12_agnt.c - battle agents: the two 10x105 occupancy grids, target and melee-partner
 * searches, the missile flight, sprite drawing, keeping Agnts[] sorted by y, and the battle
 * view refresh.
 * original: 3b1d:0000 - 3b1d:1e03 (34 functions; 1e04..1f8f is data)
 *
 * AgntArrayA/AgntArrayB hold, per grid cell (row = y / 2, column = x / 2), the 1-based index
 * of the agent standing there (0 = empty).
 */
#include "recovered.h"

#define GRID_ROWS       10
#define GRID_COLS       0x69

/* An agent's `frames` pointer addresses one of its kind's sprite sets: an animation definition
   and a graphics record per animation state. */
typedef struct {
  anm_t far *anim[22];
  cte_t far *gfx[22];
} agnt_sprite_t;

#define AGNT_SPRITE(a)  ((agnt_sprite_t far *)(a)->frames)

/* The agent record's state byte (+0x30) and its frame counter (+0x31). */
#define AGNT_STATE(a)        AGNT_FIELD(a, state, 0)
#define AGNT_STATE_FRAME(a)  AGNT_FIELD(a, state, 1)

/* A missile reuses its record: destX is its screen x, the low byte of destY its height above
   the ground and the high byte its facing (non-zero = flying left). */
#define MISSILE_Y(a)         AGNT_FIELD(a, destY, 0)
#define MISSILE_LEFT(a)      ((char)AGNT_FIELD(a, destY, 1))


/* 3b1d:0000 */

/* Is anything still moving on the battle field? */
unsigned char agnt_isAnimating(void)
{
  if (AgntCount != 0 || cursorRecordFound != 0 || GAnimPlaying != 0) {
    return 1;
  }
  return 0;
}


/* Far pointers kept as offset/segment word pairs. */
#define SAVED_CUT_TOP       (*(void far * far *)&audioSaveCut1Ofs)
#define SAVED_CUT_BOTTOM    (*(void far * far *)&audioSaveCut2Ofs)
#define TEMP_SCREEN         (*(void far * far *)&tempScreenOfs)


/* 3b1d:0032 */

/* The screen y of the ground at screen column `x` (clamped to 12..222). */
unsigned agnt_compute1(register int x)
{
  if (x < 12) {
    x = 12;
  }
  if (x > 0xDE) {
    x = 0xDE;
  }
  return columnScreenY[x - 12];
}


/* 3b1d:005e */

int agnt_clampX(register int x)
{
  if (x < 0) {
    x = 0;
  }
  if (x > 0xD2) {
    x = 0xD2;
  }
  return x;
}


/* 3b1d:0079 */

/* 1 when the agent is off the field (or still above it); otherwise whether ovc49_findFreeCell
   finds it a cell. */
char agnt_compute3(agnt_t far *agnt)
{
  if ((agnt->y > 20 && agnt->moveState != 1) || agnt->x > 0xD2 || agnt->x < 0) {
    return 1;
  }
  return ovc49_findFreeCell(agnt);
}


/* 3b1d:00b7 */

char agnt_compute4(unsigned char far *cell)
{
  if (!*cell) {
    return 0;
  }
  return 1;
}


/* 3b1d:00ce */

/* Look for an enemy that can be fought, in the grid cells in front of the agent (the reach of
   its kind's extents[2]).  Stores the enemy's 1-based index in *found and returns it, or 0. */
char agnt_computeFrameExtents(agnt_t far *agnt, unsigned char far *found)
{
  unsigned char faction;
  int baseRow;
  int lane;
  int colStart;
  int colEnd;
  char colStep;
  char laneStep;
  agnt_sprite_t far *sprite;
  anm_t far *anim;
  int row;
  int col;

  if (agnt->y > 20) {
    *found = 0;
    return 0;
  }
  faction = agnt->faction;
  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anim[agnt->frameIndex];
  baseRow = agnt->y >> 1;
  if (baseRow < 0) {
    baseRow = 0;
  }
  if (baseRow > 9) {
    baseRow = 9;
  }
  if (!(char)agnt->level) {
    colStep = 1;
    colStart = ((agnt->gdata->extents[2][0] + anim->halfWidth + agnt->x) >> 1) - 1;
    colEnd = colStart + ((agnt->gdata->extents[2][1] - agnt->gdata->extents[2][0]) >> 1);
  } else {
    colStep = -1;
    colStart = ((-agnt->gdata->extents[2][0] - anim->halfWidth + agnt->x) >> 1) + 1;
    colEnd = colStart - ((agnt->gdata->extents[2][1] - agnt->gdata->extents[2][0]) >> 1);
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
  col = colStart;
  for (;;) {
    for (lane = 0; lane <= agnt->gdata->extents[2][2] >> 1; lane++) {
      for (laneStep = -1; (laneStep <= 1 && lane != 0) || (laneStep == -1 && lane == 0);
           laneStep += 2) {
        row = baseRow + laneStep * lane;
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
    if (col == colEnd) {
      break;
    }
    col += colStep;
  }
  *found = 0;
  return 0;
}


/* 3b1d:0426 */

/* Look for a weakened computer-side friend to stand by, in the cells within the reach of the
   agent's extents[0].  An agent that is itself weakened (and not charmed/stoned) stays put:
   *found = prev + 1 and 1 is returned.  Otherwise the friend's 1-based index is stored in *found
   and returned, or 0. */
char agnt_findPlacementCell(agnt_t far *agnt, unsigned char far *found, unsigned char prev)
{
  unsigned char faction;
  int baseRow;
  int lane;
  int colStart;
  int colEnd;
  char colStep;
  char laneStep;
  agnt_sprite_t far *sprite;
  anm_t far *anim;
  int row;
  int col;

  if (agnt->strength < agnt->strengthMax && !(agnt->flags & 0x820) &&
      !(agnt->gdata->flags & 0x20)) {
    *found = prev + 1;
    return 1;
  }
  faction = agnt->faction;
  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anim[agnt->frameIndex];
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
        row = baseRow + laneStep * lane;
        if (row >= 0 && row < GRID_ROWS) {
          if (AgntArrayA[row][col] != 0 && AgntArrayA[row][col] <= AgntCount &&
              Agnts[AgntArrayA[row][col] - 1].strength <
                  Agnts[AgntArrayA[row][col] - 1].strengthMax &&
              Agnts[AgntArrayA[row][col] - 1].faction == faction &&
              Agnts[AgntArrayA[row][col] - 1].gdata->ai == faction &&
              !(Agnts[AgntArrayA[row][col] - 1].gdata->flags & 0x20)) {
            *found = AgntArrayA[row][col];
            if (agnt_compute4(found) &&
                Agnts[*found - 1].strength < Agnts[*found - 1].strengthMax &&
                !(Agnts[*found - 1].flags & 0x820)) {
              return AgntArrayA[row][col];
            }
          }
          if (AgntArrayB[row][col] != 0 && AgntArrayB[row][col] <= AgntCount &&
              Agnts[AgntArrayB[row][col] - 1].strength <
                  Agnts[AgntArrayB[row][col] - 1].strengthMax &&
              Agnts[AgntArrayB[row][col] - 1].faction == faction &&
              Agnts[AgntArrayB[row][col] - 1].gdata->ai == faction &&
              !(Agnts[AgntArrayB[row][col] - 1].gdata->flags & 0x20)) {
            *found = AgntArrayB[row][col];
            return AgntArrayB[row][col];
          }
        }
      }
    }
  }
  *found = 0;
  return 0;
}


/* 3b1d:093e */

/* Direction (signs) towards the nearest enemy by Manhattan distance, which is stored in
   *distance (0xFFFF and 0 returned when there is none). */
char agnt_directionTo(agnt_t far *agnt, int far *xDir, int far *yDir, unsigned far *distance)
{
  unsigned char faction;
  unsigned char i;
  unsigned dist;

  faction = agnt->faction;
  *distance = 0xFFFF;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].faction != faction) {
      dist = abs(Agnts[i].x - agnt->x) + abs(Agnts[i].y - agnt->y);
      if (*distance > dist) {
        *distance = dist;
        *xDir = ovc07_signum(Agnts[i].x - agnt->x);
        *yDir = ovc07_signum(Agnts[i].y - agnt->y);
      }
    }
  }
  if (*distance == 0xFFFF) {
    return 0;
  }
  return 1;
}


/* 3b1d:0a53 */

/* End the agent's current action (animation, target, missile). */
void agnt_resetRecord(agnt_t far *agnt)
{
  agnt->animFrame = 0xFF;
  agnt->target = 0xFF;
  agnt->health = 0;
  agnt->gindex = 0;
  agnt->flags &= 0xFFF5;
  agnt->variant = 0;
  animBranchCode = 0;
}


/* 3b1d:0a8d */

void agnt_compute5(agnt_t far *agnt)
{
  agnt->health = 0;
  animBranchCode = 0;
}


/* 3b1d:0a9f */

/* End the agent's action unless its kind keeps acting (flags3 bit 2). */
void agnt_advanceAnimFrame(agnt_t far *agnt)
{
  if (!(agnt->gdata->flags3 & 4)) {
    agnt_resetRecord(agnt);
  }
}


/* 3b1d:0ac0 */

/* The agent's name, prefixed by its worst condition (formatted into `buf`). */
char far *agnt_statusText(agnt_t far *agnt, char far *buf)
{
  if (agnt->flags & 0x20) {
    return stsprintf(buf, "charmed %s", agnt->gdata->name);
  }
  if (agnt->flags & 4) {
    return stsprintf(buf, "turned %s", agnt->gdata->name);
  }
  if (agnt->flags & 0x800) {
    return stsprintf(buf, "stoned %s", agnt->gdata->name);
  }
  if (AGNT_WORD(&agnt->entity->base, frames, 1) & 1) {
    return stsprintf(buf, "diseased %s", agnt->gdata->name);
  }
  if (agnt->flags & 0x200) {
    return stsprintf(buf, "paralyzed %s", agnt->gdata->name);
  }
  if (agnt->flags & 0x80) {
    return stsprintf(buf, "sleeping %s", agnt->gdata->name);
  }
  if (agnt->flags & 0x40) {
    return stsprintf(buf, "held %s", agnt->gdata->name);
  }
  return agnt->gdata->name;
}


/* 3b1d:0c1e */

/* The AD&D modifier (-3..+3) of ability `ability` of leader `leader`. */
char agnt_abilityModifier(unsigned char leader, unsigned char ability)
{
  unsigned char score;

  score = GLeaderSheets[leader]->stats[ability];
  if (score <= 3) {
    return -3;
  }
  if (score <= 5) {
    return -2;
  }
  if (score <= 8) {
    return -1;
  }
  if (score <= 12) {
    return 0;
  }
  if (score <= 15) {
    return 1;
  }
  if (score <= 17) {
    return 2;
  }
  return 3;
}


/* 3b1d:0c7c */

/* The entity's direction (mod 6) as a signed step -2..3. */
char agnt_compute8(entity_t far *entity)
{
  char step;

  step = entity->dir % 6;
  if (step >= 4) {
    step -= 6;
  }
  return step;
}


/* 3b1d:0c9f */

/* agnt_compute8 for the agent's entity. */
char agnt_compute9(agnt_t far *agnt)
{
  char step;

  step = agnt->entity->dir % 6;
  if (step >= 4) {
    step -= 6;
  }
  return step;
}


/* 3b1d:0cc6 */

/* The entity's direction / 6 (mod 6) as a signed step -1..4. */
char agnt_compute10(entity_t far *entity)
{
  char step;

  step = entity->dir / 6 % 6;
  if (step >= 5) {
    step -= 6;
  }
  return step;
}


/* 3b1d:0cef */

/* agnt_compute10 for the agent's entity. */
char agnt_compute11(agnt_t far *agnt)
{
  char step;

  step = agnt->entity->dir / 6 % 6;
  if (step >= 5) {
    step -= 6;
  }
  return step;
}


/* 3b1d:0d1c */

/* Is the agent idle (no animation, no action in progress)? */
char agnt_canAct(agnt_t far *agnt)
{
  if (agnt->animFrame != 0xFF) {
    return 0;
  }
  if ((char)agnt->health < 2) {
    return 1;
  }
  if (agnt->health == 4) {
    return 1;
  }
  return 0;
}


/* 3b1d:0d4d */

/* Does `other` face `agnt`? */
char agnt_compute12(agnt_t far *agnt, agnt_t far *other)
{
  if (agnt->x < other->x) {
    if (other->level) {
      return 1;
    }
  } else {
    if (!(char)other->level) {
      return 1;
    }
  }
  return 0;
}


/* 3b1d:0d82 */

/* Move the missile `agnt` (animation `anim`, current frame graphic `frame`) one step towards its
   target, within the animation's maximum steps; it hits when it gets within 4 pixels, and is
   dropped when it leaves the field or its animation ends. */
void agnt_setAnimation(agnt_t far *agnt, anm_t far *anim, unsigned char far *frame)
{
  anm_t far *targetAnim;
  agnt_t far *target;
  agnt_sprite_t far *sprite;
  int dy;
  int dx;

  target = &Agnts[agnt->target];
  sprite = AGNT_SPRITE(target);
  targetAnim = sprite->anim[target->frameIndex];
  if (targetAnim == NULL) {
    stExit(0x12);
  }
  dx = target->screenX - agnt->destX;
  dy = target->screenY - MISSILE_Y(agnt) - (targetAnim->y >> 1);
  if (abs(dx) < 4 && abs(dy) < 4) {
    ovc41_resolveSpecialAttack(agnt, agnt->target);
    animBranchCode = 3;
    agnt_resetRecord(agnt);
    return;
  }

  if (-anim->maxDy > dy) {
    dy = -anim->maxDy;
  } else if (anim->maxDy < dy) {
    dy = anim->maxDy;
  }
  if (frame[5]) {
    MISSILE_Y(agnt) += dy;
  }
  dy = target->screenY - MISSILE_Y(agnt) - (targetAnim->y >> 1);
  if (anim->maxDx < dx) {
    dx = anim->maxDx;
  } else if (-anim->maxDx > dx) {
    dx = -anim->maxDx;
  }
  if (!(anim->flags & 4)) {
    /* a missile that cannot steer keeps flying straight on */
    if (dy != 0 || (!MISSILE_LEFT(agnt) && dx < 0) || (MISSILE_LEFT(agnt) != 0 && dx > 0)) {
      if (MISSILE_LEFT(agnt) != 0) {
        dx = -anim->maxDx;
      } else {
        dx = anim->maxDx;
      }
    }
  }
  if (frame[5]) {
    agnt->destX += dx;
  }
  dx = target->screenX - agnt->destX;
  dy = target->screenY - MISSILE_Y(agnt) - (targetAnim->y >> 1);
  if (abs(dx) < 4 && abs(dy) < 4) {
    ovc41_resolveSpecialAttack(agnt, agnt->target);
    animBranchCode = 5;
    agnt_resetRecord(agnt);
  } else if ((int)agnt->destX < -14 || (int)agnt->destX > 0xE0) {
    animBranchCode = 4;
    agnt_resetRecord(agnt);
  } else {
    agnt->animFrame++;
    if (agnt->animFrame >= anim->nframes) {
      if (anim->startFrame != 0xFF) {
        agnt->animFrame = anim->startFrame;
      } else {
        agnt_resetRecord(agnt);
        animBranchCode = 6;
      }
    }
  }
}


/* 3b1d:1035 */

/* Draw the current frame of agent `index`'s state animation into `rect` and advance it. */
void agnt_drawSpriteFrame(unsigned char index, brect_t far *rect)
{
  agnt_t far *agnt;
  unsigned char far *gfx;
  agnt_sprite_t far *sprite;
  anm_t far *anim;
  anm_t far *stateAnim;
  int y;

  agnt = &Agnts[index];
  sprite = AGNT_SPRITE(agnt);
  anim = sprite->anim[agnt->frameIndex];
  if (sprite->anim[AGNT_STATE(agnt)] == NULL) {
    sprite = *(agnt_sprite_t far * far *)&SprProjectiles;
  }
  stateAnim = sprite->anim[AGNT_STATE(agnt)];
  gfx = stash_copyPalette(sprite->gfx[AGNT_STATE(agnt)], AGNT_STATE_FRAME(&Agnts[index]));
  if (AGNT_STATE(agnt) == 0xD) {
    y = agnt->screenY;
  } else if (AGNT_STATE(agnt) == 0xC) {
    y = agnt->screenY - anim->y;
  } else {
    y = agnt->screenY - (anim->y >> 1);
  }
  blitGfxRect((cte_t far *)(gfx + 6), agnt->screenX, y, rect, 0x10, AGNT_FIELD(agnt, flags32, 1));
  AGNT_STATE_FRAME(agnt)++;
  if (AGNT_STATE_FRAME(agnt) >= stateAnim->nframes) {
    if (stateAnim->startFrame == 0xFF) {
      AGNT_STATE(agnt) = 0;
    } else {
      AGNT_STATE_FRAME(agnt) = stateAnim->startFrame;
    }
  }
  agnt_compute13(agnt);
}


/* 3b1d:11c1 */

/* Start the held (0xD) or sleeping (0xC) state animation when no other one runs. */
void agnt_compute13(agnt_t far *agnt)
{
  if (!AGNT_STATE(agnt)) {
    if (agnt->flags & 0x100) {
      AGNT_STATE(agnt) = 0xD;
      AGNT_STATE_FRAME(agnt) = 5;
    } else if (agnt->flags & 0x80) {
      AGNT_STATE(agnt) = 0xC;
      AGNT_STATE_FRAME(agnt) = 0;
    }
  }
}


/* 3b1d:120b */

/* Agent record `from` moved to `to` (the ones in between shifted by one): renumber the grids
   and the agents' targets. */
void agnt_remapGridRefs(int from, int to)
{
  int i;
  register int col;
  register int row;

  if (from < to) {
    for (row = 0; row < GRID_ROWS; row++) {
      for (col = 0; col < GRID_COLS; col++) {
        if (AgntArrayA[row][col] > from + 1 && AgntArrayA[row][col] <= to + 1) {
          AgntArrayA[row][col]--;
        } else if (AgntArrayA[row][col] == from + 1) {
          AgntArrayA[row][col] = to + 1;
        }
        if (AgntArrayB[row][col] > from + 1 && AgntArrayB[row][col] <= to + 1) {
          AgntArrayB[row][col]--;
        } else if (AgntArrayB[row][col] == from + 1) {
          AgntArrayB[row][col] = to + 1;
        }
      }
    }
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].target != 0xFF) {
        if (Agnts[i].target > from && Agnts[i].target <= to) {
          Agnts[i].target--;
        } else if (Agnts[i].target == from) {
          Agnts[i].target = to;
        }
      }
    }
  } else {
    for (row = 0; row < GRID_ROWS; row++) {
      for (col = 0; col < GRID_COLS; col++) {
        if (AgntArrayA[row][col] >= to + 1 && AgntArrayA[row][col] < from + 1) {
          AgntArrayA[row][col]++;
        } else if (AgntArrayA[row][col] == from + 1) {
          AgntArrayA[row][col] = to + 1;
        }
        if (AgntArrayB[row][col] >= to + 1 && AgntArrayB[row][col] < from + 1) {
          AgntArrayB[row][col]++;
        } else if (AgntArrayB[row][col] == from + 1) {
          AgntArrayB[row][col] = to + 1;
        }
      }
    }
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].target != 0xFF) {
        if (Agnts[i].target >= to && Agnts[i].target < from) {
          Agnts[i].target++;
        } else if (Agnts[i].target == from) {
          Agnts[i].target = to;
        }
      }
    }
  }
}


/* 3b1d:15bd */

/* Agent `index` (1-based) is gone: clear its cells and renumber the ones above it. */
void agnt_removeFromGrid(int index)
{
  register int col;
  register int row;

  for (row = 0; row < GRID_ROWS; row++) {
    for (col = 0; col < GRID_COLS; col++) {
      if (AgntArrayA[row][col] <= AgntCount && AgntArrayA[row][col] > index) {
        AgntArrayA[row][col]--;
      } else if (AgntArrayA[row][col] == index) {
        AgntArrayA[row][col] = 0;
      }
      if (AgntArrayB[row][col] <= AgntCount && AgntArrayB[row][col] > index) {
        AgntArrayB[row][col]--;
      } else if (AgntArrayB[row][col] == index) {
        AgntArrayB[row][col] = 0;
      }
    }
  }
}


/* 3b1d:16cd */

/* An agent was inserted at `index` (1-based): renumber the cells from there on. */
void agnt_shiftGridIndices(int index)
{
  register int col;
  register int row;

  for (row = 0; row < GRID_ROWS; row++) {
    for (col = 0; col < GRID_COLS; col++) {
      if (AgntArrayA[row][col] <= AgntCount && AgntArrayA[row][col] >= index) {
        AgntArrayA[row][col]++;
      }
      if (AgntArrayB[row][col] <= AgntCount && AgntArrayB[row][col] >= index) {
        AgntArrayB[row][col]++;
      }
    }
  }
}


/* 3b1d:177f */

/* Move agent `index` to its place in Agnts[], which is kept sorted by y.  Returns 1 when it
   moved towards the end. */
char agnt_sortByY(int index)
{
  agnt_t saved;
  int to;

  if (index > 0 && Agnts[index - 1].y > Agnts[index].y) {
    for (to = index - 1; to > 0 && Agnts[to - 1].y > Agnts[index].y; to--) {
    }
    memcpy(&saved, &Agnts[index], sizeof(agnt_t));
    _fmemmove(&Agnts[to + 1], &Agnts[to], (index - to) * sizeof(agnt_t));
    memcpy(&Agnts[to], &saved, sizeof(agnt_t));
    agnt_remapGridRefs(index, to);
    return 0;
  }
  if (AgntCount > index + 1 && Agnts[index].y > Agnts[index + 1].y) {
    for (to = index + 1; AgntCount > to + 1 && Agnts[index].y > Agnts[to + 1].y; to++) {
    }
    memcpy(&saved, &Agnts[index], sizeof(agnt_t));
    _fmemmove(&Agnts[index], &Agnts[index + 1], (to - index) * sizeof(agnt_t));
    memcpy(&Agnts[to], &saved, sizeof(agnt_t));
    agnt_remapGridRefs(index, to);
    return 1;
  }
  return 0;
}


/* 3b1d:196b */

/* Entity `entity` is gone: its agents stop moving towards it. */
void agnt_releaseEntity(entity_t far *entity)
{
  int i;

  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].entity == entity) {
      if (Agnts[i].moveState < 2) {
        Agnts[i].moveState = 1;
      }
      AGNT_FIELD(&Agnts[i], targetX, 0) = 0;
    }
  }
}


/* 3b1d:19e0 */

/* Grab the battle view's background (the two halves of BlitRects[0]'s buffer) for redrawing,
   then draw the agents into it. */
void agnt_freeAudioCuts(void)
{
  if (SAVED_CUT_TOP != NULL) {
    stshFree(SAVED_CUT_TOP);
  }
  if (SAVED_CUT_BOTTOM != NULL) {
    stshFree(SAVED_CUT_BOTTOM);
  }
  GGameState = 0x28;
  if (!GameRunning) {
    fmFreeAudio(1);
  } else {
    fmFreeAudio(0);
  }
  SAVED_CUT_TOP = stshRleCut(MK_FP(BlitRects[0].seg, 0), 12, 7, 222, 77);
  SAVED_CUT_BOTTOM = stshRleCut(MK_FP(BlitRects[0].seg, 0), 12, 78, 222, 150);
  GGameState = 0x29;
  if (AgntFlag2) {
    ovc15_refreshAgentGrid();
  }
  AgntFlag2 = 0;
  GSavedBlitSeg = BlitRects[0].seg;
  GGameState = 0x2A;
  ovc49_drawAgents();
  if (agnt_isAnimating()) {
    AnimActive = 1;
  }
}


/* 3b1d:1ad8 */

/* Every third call while agents move (and no battle is being resolved): redraw them into a
   scratch screen and copy the battle view to the display. */
void agnt_drawCursorFrame(void)
{
  /* the battle view (an array, so initialised like the original) */
  brect_t view[1] = { { 12, 7, 222, 150, 0xA000 } };

  constructionDirty = 0;
  if (agnt_isAnimating()) {
    AnimActive = 1;
  }
  if (!AnimActive) {
    return;
  }
  if (GOngoingBattle) {
    return;
  }
  BattleDelay++;
  if (BattleDelay < 3) {
    return;
  }
  TEMP_SCREEN = stshAlloc(0xFA0FL);
  GSavedBlitSeg = FP_SEG(alignToSeg(TEMP_SCREEN));
  view->seg = GSavedBlitSeg;
  if (!agnt_isAnimating()) {
    AnimActive = 0;
  }
  ovc49_drawAgents();
  BattleDelay = 0;
  agnt_blitCrossFrame();
  miceBlitRect(view);
  blitRaw(12, 7, 222, 150, GSavedBlitSeg, 0xA000);
  miceUpdate();
  stshFree(TEMP_SCREEN);
  if (constructionDirty) {
    constr_redrawBattleView();
  }
}


/* 3b1d:1bc1 */

/* The rank band of a level: 1..8 as is, 9..16 two levels a step, above four a step. */
unsigned char agnt_compute14(unsigned char level)
{
  if (level <= 8) {
    return level;
  }
  if (level >= 9 && level <= 16) {
    return ((level - 9) >> 1) + 9;
  }
  return ((level - 17) >> 2) + 13;
}


/* 3b1d:1bf5 */

/* May a leader of `level` face a creature of `rank`? */
char agnt_compute15(unsigned char rank, unsigned char level)
{
  if (!rank) {
    return 0;
  }
  if (agnt_compute14(level) + 2 < rank) {
    return 0;
  }
  return 1;
}


/* 3b1d:1c26 */

/* Pick the first enemy the agent may fight; stores its 1-based index in *found, marks the agent
   engaged and plays the challenge sound. */
char agnt_acquireTarget(agnt_t far *agnt, unsigned char far *found)
{
  int i;

  if (agnt->flags & 1) {
    return 0;
  }
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].faction != agnt->faction && !(Agnts[i].flags & 0xAE4) &&
        !Agnts[i].combatState &&
        agnt_compute15(Agnts[i].gdata->rank, agnt->entity->base.level)) {
      agnt->flags |= 3;
      *found = i + 1;
      play_sfxU(0x3B, 0, audio_panFromX(&agnt->x));
      return 1;
    }
  }
  return 0;
}


/* 3b1d:1d0c */

/* Draw the next frame (CrossBlitGfx[0..3] for counts 1..4) of the cross-hair animation into the
   scratch screen. */
void agnt_blitCrossFrame(void)
{
  if (!CrossBlitFlag) {
    return;
  }
  if (CrossBlitCount != 0 && CrossBlitCount <= 4) {
    blitLoadRleGfx(((cte_t far * far *)&CrossBlitGfx)[CrossBlitCount - 1],
                   MK_FP(GSavedBlitSeg, CrossBlitY * 320 + CrossBlitX));
    CrossBlitCount++;
    if (CrossBlitCount > 4) {
      CrossBlitCount = 0;
    }
  }
}


/* 3b1d:1da5 */

/* May `agnt` attack `other` from the direction its entity faces? */
char agnt_compute16(agnt_t far *agnt, agnt_t far *other)
{
  char step;

  if (!(agnt->gdata->flags & 2)) {
    return 1;
  }
  step = agnt_compute9(agnt);
  if ((other->gdata->flags3 & 0x40) && step < 2) {
    return 0;
  }
  if ((other->gdata->flags2 & 8) && step < 1) {
    return 0;
  }
  return 1;
}
