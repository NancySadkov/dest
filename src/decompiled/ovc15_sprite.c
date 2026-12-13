/*
 * ovc15_sprite.c - sprite sets, the agent arena of the viewed map square, and entity creation.
 * original: 4207:0000 - 4207:2f77 (29 functions)
 *
 * A sprite set (spr_t) holds, for each animation id, the animation definition and the chain of
 * its frames.  stshInitSprites builds (grab run) or looks up (load run) the sets of every
 * generic agent kind and its portraits.
 *
 * Entities are the units on the strategic map; each entity of the map square under view
 * (GfxRndSeed/GfxRndSeed2) is shown in the arena by up to 24 agents (Agnts).  An entity reuses
 * the agnt_t layout with entity-specific meanings for some fields; the ENT_* macros below name
 * them (they take the agnt_t record of the entity, as in ovc14_attact.c).
 */
#include "recovered.h"

#define MAX_SPRITE_SETS 0x4f
#define MAX_ENTITIES    600
#define MAX_AGENTS      0x18
#define AGENT_KINDS     42
#define ARENA_MAX_X     0xd2    /* the arena wraps from ARENA_MAX_X to 0 */
#define ARENA_MID_X     0x69
#define ARENA_FREE_Y    0x20    /* "no y chosen yet": placed on the ground by ovc15_agentBaseY */
#define GRID_ROWS       10
#define GRID_COLS       0x69
#define PIC_WIDTH       320
#define PIC_HEIGHT      200
#define FRAME_MARK      0xfe    /* marker pixel giving a frame's x offset */
#define NO_CLASS        0xff

/* Entity fields that the agnt_t layout does not name. */
#define ENT_EXP(e)        (*(long far *)&(e)->health)        /* +0x10: experience */
#define ENT_FLAGS14(e)    AGNT_WORD(e, frames, 1)            /* +0x14 */
#define ENT_FLAGS(e)      AGNT_WORD(e, frames, 3)            /* +0x16 */
#define ENT_PARTY(e)      AGNT_FIELD(e, entity, 3)           /* +0x1a: owning leader */
#define ENT_HP(e)         AGNT_FIELD(e, state, 1)            /* +0x31: copied to agnt strength */
#define ENT_HP_MAX(e)     AGNT_FIELD(e, flags32, 0)          /* +0x32: copied to strengthMax */
#define ENT_ORDERS(e)     AGNT_FIELD(e, flags32, 1)          /* +0x33 */

#define ENTFL_ALT_SPRITES 0x01  /* ENT_FLAGS: use the second row of sprite sets */
#define ENTO_STAY         0x02  /* ENT_ORDERS: stays where it is (see ovc14 ENTF_STAY) */
#define ENTO_HELD         0x03  /* ENT_ORDERS bits that keep an entity from being evicted */

/* Generic agent record bytes that agntG_t names shortName[]. */
#define GEN_START_LEVEL(g) ((uint8_t)(g)->shortName[0])     /* +0x43 */
#define GEN_CLASS(g)       ((uint8_t)(g)->shortName[3])     /* +0x46: NO_CLASS if none */

/* An arena agent's facing: the low byte of targetX, -1 or +1. */
#define AGNT_FACING(a)     (*(signed char *)&(a)->targetX)

/* The sprite set an agent's `frames` pointer addresses. */
#define SPRITE_SET(a)      ((spr_t far *)(a)->frames)

/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS       ((uint32_t (far *)[37])expThresholds)

typedef struct {
  int x[4];
} entry_cols_t;


/* 4207:0000 */

/* Cut the frames of up to `nanims` animations out of the 320x200 picture `pic` into a new
   sprite set.  The frames of an animation are fw x fh cells laid out in columns from (sx,sy);
   when an animation has flag bit 0 its per-frame x step is given by FRAME_MARK pixels in the
   row below the frames. */
spr_t far *stshRleAnims(uint8_t far *pic, anm_t far *anms, unsigned nanims)
{
  unsigned marks;
  unsigned i;
  unsigned sx;
  unsigned sy;
  unsigned ex;
  unsigned ey;
  unsigned markRow;
  int height;
  uint8_t far *firstStep;
  unsigned j;
  unsigned markStart;
  unsigned markEnd;
  unsigned x;
  unsigned id;
  frm_t far *frm;
  frm_t far * far *link;
  spr_t far *spr;

  if (StshSprIndex < MAX_SPRITE_SETS) {
    spr = mkp(StshSprites + StshSprIndex++);
  } else {
    stExit(0x36);
  }
  _fsetmem(spr, sizeof(spr_t), 0);
  for (i = 0; i < nanims; i++) {
    if (!anms[i].nframes) {
      break;
    }
    id = anms[i].frmid;
    link = &spr->frames[id];
    spr->anms[id] = &anms[i];
    sx = anms[i].sx;
    sy = anms[i].sy;
    ex = anms[i].ex;
    ey = anms[i].ey;
    height = ey - sy;
    if (height < 0) {
      stExit(0x33);
    }
    firstStep = 0;
    for (j = 0; j < anms[i].nframes; j++) {
      frm = stshRleSub(pic, sx, sy, ex, ey, 0x15);
      frm->type2 = 2;
      frm->x = anms[i].x;
      frm->y = anms[i].y;
      *link = frm;
      link = &frm->next;
      if (anms[i].flags & 1) {
        markRow = ey * PIC_WIDTH + PIC_WIDTH;
        if (j == 0) {
          marks = 0;
          for (x = sx; marks < 2; x++) {
            if (ex + markRow < x) {
              stExit(9);
            }
            if (pic[x + markRow] == FRAME_MARK) {
              if (marks == 0) {
                markStart = x;
              } else {
                markEnd = x;
              }
              marks++;
            }
          }
          firstStep = &frm->ow;
        } else {
          marks = 0;
          for (x = sx; pic[x + markRow] != FRAME_MARK; x++) {
            if (ex + markRow < x) {
              stExit(9);
            }
          }
          frm->ow = markEnd - x;
          markEnd = x;
        }
      } else {
        frm->ow = anms[i].maxDx;
      }
      frm->type4 = 4;
      frm->next = 0;
      sy += anms[i].fh;
      ey += anms[i].fh;
      if (ey >= PIC_HEIGHT) {
        sy = anms[i].sy % anms[i].fh;
        ey = sy + height;
        sx += anms[i].fw;
        ex += anms[i].fw;
        markStart += anms[i].fw;
        markEnd += anms[i].fw;
      }
    }
    if (firstStep != 0) {
      *firstStep = markEnd - markStart;
    }
  }
  return spr;
}


/* 4207:03ac */

/* The sprite set of LBM `file_id`: looked up in the stash on a load run, cut from the LBM and
   stored on a grab run. */
spr_t far *stshSprite(int file_id, anm_t far *anms, unsigned nanims, bool grab)
{
  stg_tmp_t far *lbm;
  spr_t far *spr;

  if (!grab) {
    return stshSpriteStub(anms, nanims);
  }
  lbm = grabLbm(file_id, 0, 0);
  grabRemap(lbm->aptr, 0xff, 0);
  spr = stshRleAnims(FAR_T_AS(uint8_t, lbm->aptr), anms, nanims);
  stshFree(FAR_T_AS(void, lbm->bptr));
  stshFree(lbm);
  stshStoreSprite(spr, anms, nanims);
  return spr;
}


/* 4207:0462 */

void allocSprSeqs(void)
{
  StshSprites = stshAlloc((long)MAX_SPRITE_SETS * sizeof(spr_t));
}


/* 4207:047b */

/* Build (grab run) or look up (load run) the projectile sprites and the sprite sets and portraits
   of every generic agent kind.  A missing sprite set or portrait inherits a neighbouring one. */
void stshInitSprites(bool grab)
{
  int i;
  int k;
  stg_tmp_t far *lbm;

  StshSprIndex = 0;
  FAR_T_AS(spr_t, SprProjectiles) = stshSprite(0x25, ProjectileAnms, 9, grab);
  for (i = 0; i < AGENT_KINDS; i++) {
    AgntGs[i].sprs[0] = stshSprite(AgntGs[i].sprfls[0], AgntGs[i].anms, AgntGs[i].nanims, grab);
    if (AgntGs[i].sprfls[1] != 0) {
      AgntGs[i].sprs[1] = stshSprite(AgntGs[i].sprfls[1], AgntGs[i].anms, AgntGs[i].nanims, grab);
    } else {
      AgntGs[i].sprs[1] = AgntGs[i].sprs[0];
    }
    if (AgntGs[i].sprfls[2] != 0) {
      AgntGs[i].sprs[2] = stshSprite(AgntGs[i].sprfls[2], AgntGs[i].anms, AgntGs[i].nanims, grab);
    } else {
      AgntGs[i].sprs[2] = AgntGs[i].sprs[1];
    }
    for (k = 0; k <= 2; k++) {
      if (AgntGs[i].sprfls[3 + k] != 0) {
        AgntGs[i].sprs[3 + k] =
            stshSprite(AgntGs[i].sprfls[3 + k], AgntGs[i].anms, AgntGs[i].nanims, grab);
      } else {
        AgntGs[i].sprs[3 + k] = AgntGs[i].sprs[k];
      }
    }
    for (k = 0; k < 6; k++) {
      if (AgntGs[i].prtfls[k] == 0) {
        continue;
      }
      if (grab) {
        lbm = grabLbm(AgntGs[i].prtfls[k], 0, 0);
        stshUniqueColorsRemap(lbm);
        FAR_T_AS(void, AgntGs[i].prts[k]) =
            stshStoreFile(stshRleType2(FAR_T_AS(uint8_t, lbm->aptr), 0, 0, 0x72, 0x67, 0, 0));
        FAR_T_AS(void, AgntGs[i].prtpals[k]) = stshWrite(lbm, sizeof(lbm->cmap));
        stgFreeTmp(lbm);
      } else {
        FAR_T_AS(void, AgntGs[i].prts[k]) = stshAllocStub();
        FAR_T_AS(void, AgntGs[i].prtpals[k]) = stshAllocStub();
      }
    }
    if (FAR_T_AS(void, AgntGs[i].prts[1]) == 0 && FAR_T_AS(void, AgntGs[i].prts[0]) != 0) {
      FAR_T_AS(void, AgntGs[i].prts[1]) = FAR_T_AS(void, AgntGs[i].prts[0]);
      FAR_T_AS(void, AgntGs[i].prtpals[1]) = FAR_T_AS(void, AgntGs[i].prtpals[0]);
    }
    for (k = 2; k < 6; k += 2) {
      if (FAR_T_AS(void, AgntGs[i].prts[k + 1]) == 0 &&
          FAR_T_AS(void, AgntGs[i].prts[k - 1]) != 0) {
        FAR_T_AS(void, AgntGs[i].prts[k + 1]) = FAR_T_AS(void, AgntGs[i].prts[k - 1]);
        FAR_T_AS(void, AgntGs[i].prtpals[k + 1]) = FAR_T_AS(void, AgntGs[i].prtpals[k - 1]);
      }
      if (FAR_T_AS(void, AgntGs[i].prts[k]) == 0 &&
          FAR_T_AS(void, AgntGs[i].prts[k - 2]) != 0) {
        FAR_T_AS(void, AgntGs[i].prts[k]) = FAR_T_AS(void, AgntGs[i].prts[k - 2]);
        FAR_T_AS(void, AgntGs[i].prtpals[k]) = FAR_T_AS(void, AgntGs[i].prtpals[k - 2]);
      }
    }
  }
}


/* 4207:0b05 */

/* Empty the arena (unless it is already shown) and mark it for a rebuild. */
void agnt_clear(void)
{
  if (!AgntFlag1) {
    AgntCount = 0;
    _fsetmem(AgntArrayA, sizeof(AgntArrayA), 0);
    _fsetmem(AgntArrayB, sizeof(AgntArrayB), 0);
  }
  AgntFlag2 = 1;
}


/* 4207:0b55 */

/* Fill the column of the agent grid that holds arena x `x` with 0xff. */
void ovc15_fillGridColumn(unsigned x)
{
  unsigned row;
  unsigned col;

  col = x >> 1;
  if (col < GRID_COLS) {
    for (row = 0; row < GRID_ROWS; row++) {
      AgntArrayA[row][col] = 0xff;
    }
  }
}


/* 4207:0b88 */

void ovc15_clearVisited(void)
{
  int i;

  for (i = 0; i < AgntCount; i++) {
    Agnts[i].visited = 0;
  }
}


/* 4207:0bb7 */

/* Rebuild the arena from the entities of the viewed square: one agent per 16 units, alternating
   between computer- and player-controlled entities; agents left unvisited are removed. */
void ovc15_refreshAgentGrid(void)
{
  int list[MAX_ENTITIES];
  int computerLines;
  int playerLines;
  int count;
  int i;
  int player;
  int computer;

  ovc15_clearVisited();
  count = 0;
  for (i = 0; i < EntityCount; i++) {
    if (GfxRndSeed - 2 <= Entities[i].base.x && Entities[i].base.x <= GfxRndSeed + 1 &&
        Entities[i].base.y == GfxRndSeed2) {
      list[count++] = i;
    }
  }
  computer = 0;
  player = 0;
  while (player < count || computer < count) {
    while (computer < count && AgntGs[Entities[list[computer]].base.gindex].ai != 1) {
      computer++;
    }
    while (player < count && AgntGs[Entities[list[player]].base.gindex].ai != 0) {
      player++;
    }
    if (computer < count) {
      computerLines = (Entities[list[computer]].base.animFrame + 15) / 16;
    } else {
      computerLines = 0;
    }
    if (player < count) {
      playerLines = (Entities[list[player]].base.animFrame + 15) / 16;
    } else {
      playerLines = 0;
    }
    while (computerLines != 0 || playerLines != 0) {
      if (computerLines != 0) {
        ovc15_addEntityAgent(list[computer], 0, !AgntFlag1);
        computerLines--;
      }
      if (playerLines != 0) {
        ovc15_addEntityAgent(list[player], 0, !AgntFlag1);
        playerLines--;
      }
    }
    if (computer < count) {
      computer++;
    }
    if (player < count) {
      player++;
    }
  }
  for (i = 0; i < AgntCount; i++) {
    if (!Agnts[i].visited) {
      ovc41_removeAgent(i--, 0);
    }
  }
  AgntFlag1 = 1;
}


/* 4207:0e17 */

/* Delete entity `index`: its agents retreat, later entities move down, and its square's unit
   count is updated. */
void ovc15_removeEntity(unsigned index)
{
  unsigned i;
  unsigned x;
  unsigned y;
  uint8_t ai;
  uint8_t party;

  if (AgntFlag1) {
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].owner == index && Agnts[i].combatState != 2) {
        Agnts[i].combatState = 2;
        Agnts[i].targetY = 0;
      }
    }
  }
  x = Entities[index].base.destX;
  y = Entities[index].base.destY;
  ai = AgntGs[Entities[index].base.gindex].ai;
  party = ENT_PARTY(&Entities[index].base);
  if (EntityCount - 1 > index) {
    _fmemmove(&Entities[index], &Entities[index + 1],
              (EntityCount - 1 - index) * sizeof(entity_t));
  }
  if (AgntFlag1) {
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].owner > index) {
        Agnts[i].owner--;
        Agnts[i].entity = &Entities[Agnts[i].owner];
      }
    }
  }
  EntityCount--;
  if (!ai && (x != 0 || y != 0)) {
    attact_updateSquareCount(x, y, party, 0);
  }
  attact_reportEngagements();
}


/* 4207:0ff0 */

/* Whether a player-side entity already stays on the square whose target is (x,y). */
bool ovc15_findEntityAt(int x, unsigned y)
{
  unsigned i;

  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if ((ENT_ORDERS(&Entities[i].base) & ENTO_STAY) && Entities[i].base.targetY == y &&
        alignUp4(Entities[i].base.targetX) == x && ENT_PARTY(&Entities[i].base) != 0xff &&
        !GLeaderSheets[ENT_PARTY(&Entities[i].base)]->faction) {
      return 1;
    }
  }
  return 0;
}


/* 4207:10a3 */

/* Create an entity of `count` units of kind `gindex` for leader `party` at (x,y), heading for
   (destX,destY).  When the table is nearly full an entity of the biggest leader is evicted. */
entity_t far *ovc15_spawnEntity(unsigned x, unsigned y, unsigned destX, unsigned destY,
                                uint8_t gindex, uint8_t count, uint8_t party)
{
  unsigned index;
  int hp;

  if (EntityCount > MAX_ENTITIES) {
    stExit(0x26);
  }
  mapDirty = 1;
  if (PlayerIndex >= 2) {
    if (EntityCount >= MAX_ENTITIES) {
      ovc15_removeEntity(ovc15_pickBusyLeaderEntity());
      EntityCount--;
    }
  } else if (EntityCount >= 0x21c) {
    ovc15_removeEntity(ovc15_pickBusyLeaderEntity());
    EntityCount--;
  }
  _fsetmem(&Entities[EntityCount], sizeof(entity_t), 0);
  Entities[EntityCount].base.targetX = destX;
  Entities[EntityCount].base.targetY = destY;
  if (destX == x && destY == y) {
    Entities[EntityCount].base.destX = 0;
    Entities[EntityCount].base.destY = 0;
  } else {
    Entities[EntityCount].base.destX = destX;
    Entities[EntityCount].base.destY = destY;
  }
  Entities[EntityCount].base.x = x;
  Entities[EntityCount].base.y = y;
  Entities[EntityCount].base.target = 0xff;
  Entities[EntityCount].base.gindex = gindex;
  ENT_EXP(&Entities[EntityCount].base) = 100;
  ENT_FLAGS14(&Entities[EntityCount].base) = 0;
  Entities[EntityCount].base.animFrame = count;
  ENT_PARTY(&Entities[EntityCount].base) = party;
  ENT_HP(&Entities[EntityCount].base) = AgntGs[gindex].strength;
  ENT_HP_MAX(&Entities[EntityCount].base) = AgntGs[gindex].strength;
  if (GLeaderSheets[party]->cls != NO_CLASS) {
    hp = AgntGs[gindex].strength + agnt_abilityModifier(party, 4);
    if (hp <= 0) {
      hp = 1;
    }
    ENT_HP(&Entities[EntityCount].base) = hp;
    ENT_HP_MAX(&Entities[EntityCount].base) = hp;
  }
  if (!AgntGs[gindex].ai) {
    if (!ovc15_findEntityAt(destX, destY)) {
      ENT_ORDERS(&Entities[EntityCount].base) = ENTO_STAY;
    }
  } else if (destX == x && destY == y) {
    ENT_ORDERS(&Entities[EntityCount].base) = ENTO_STAY;
  }
  if (!(AgntGs[gindex].flags2 & 0x1000)) {
    if (AgntGs[gindex].flags2 & 0x2000) {
      ENT_FLAGS(&Entities[EntityCount].base) |= ENTFL_ALT_SPRITES;
    } else if (random(2) == 0) {
      ENT_FLAGS(&Entities[EntityCount].base) |= ENTFL_ALT_SPRITES;
    }
  }
  Entities[EntityCount].base.level = GEN_START_LEVEL(&AgntGs[gindex]);
  if ((GLeaderSheets[party]->flags5d & 0x10) && GEN_START_LEVEL(&AgntGs[gindex]) < 5 &&
      GEN_CLASS(&AgntGs[gindex]) != NO_CLASS) {
    while (Entities[EntityCount].base.level < 5) {
      hp = ovc15_rollLevelHitPoints(&Entities[EntityCount].base);
      ENT_HP(&Entities[EntityCount].base) += hp;
      ENT_HP_MAX(&Entities[EntityCount].base) += hp;
      Entities[EntityCount].base.level++;
    }
  }
  if (GEN_CLASS(&AgntGs[gindex]) == NO_CLASS) {
    ENT_EXP(&Entities[EntityCount].base) = expThresholds[Entities[EntityCount].base.level - 1];
  } else {
    ENT_EXP(&Entities[EntityCount].base) =
        EXP_BY_CLASS[GEN_CLASS(&AgntGs[gindex])][Entities[EntityCount].base.level - 1];
  }
  if (ENT_EXP(&Entities[EntityCount].base) == 0) {
    ENT_EXP(&Entities[EntityCount].base) = 100;
  }
  index = EntityCount++;
  attact_reportEngagements();
  if (AgntFlag1 && GfxRndSeed - 2 <= Entities[index].base.x &&
      Entities[index].base.x <= GfxRndSeed + 1 && Entities[index].base.y == GfxRndSeed2) {
    ovc15_addEntityAgent(index, 0, 0);
  }
  return &Entities[index];
}


/* 4207:16a5 */

/* Turn entity `index` into a fresh entity of kind `gindex` for leader `party`, and update the
   agents that show it in the arena. */
void ovc15_spawnAgentFromUnit(int index, uint8_t gindex, char party)
{
  agnt_t far *ent;
  bool alt;
  int i;

  if (party == -1) {
    return;
  }
  mapDirty = 1;
  ent = &Entities[index].base;
  ent->target = 0xff;
  ent->gindex = gindex;
  ent->level = GEN_START_LEVEL(&AgntGs[gindex]);
  ENT_EXP(ent) = 100;
  ENT_FLAGS14(ent) = 0;
  ENT_FLAGS(ent) = 0;
  ENT_PARTY(ent) = party;
  ENT_HP(ent) = AgntGs[gindex].strength;
  ENT_HP_MAX(ent) = AgntGs[gindex].strength;
  if (random(2) == 0) {
    ENT_FLAGS(ent) |= ENTFL_ALT_SPRITES;
  }
  attact_reportEngagements();
  if (AgntFlag1 && GfxRndSeed - 2 <= Entities[index].base.x &&
      Entities[index].base.x <= GfxRndSeed + 1 && Entities[index].base.y == GfxRndSeed2) {
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].owner != index) {
        continue;
      }
      Agnts[i].target = 0xff;
      Agnts[i].gdata = &AgntGs[ent->gindex];
      Agnts[i].strength = ENT_HP(ent);
      Agnts[i].strengthMax = ENT_HP_MAX(ent);
      if (ENT_FLAGS(ent) & ENTFL_ALT_SPRITES) {
        alt = 1;
      } else {
        alt = 0;
      }
      if (ent->level >= 10) {
        Agnts[i].frames = (far_t far *)Agnts[i].gdata->sprs[alt * 3 + 2];
      } else if (ent->level >= 4) {
        Agnts[i].frames = (far_t far *)Agnts[i].gdata->sprs[alt * 3 + 1];
      } else {
        Agnts[i].frames = (far_t far *)Agnts[i].gdata->sprs[alt * 3];
      }
      Agnts[i].animFrame = 0xff;
      Agnts[i].faction = Agnts[i].gdata->ai;
      if (SPRITE_SET(&Agnts[i])->frames[4] != 0 && SPRITE_SET(&Agnts[i])->frames[0] != 0) {
        Agnts[i].animVariant = randBelow(2);
      } else if (SPRITE_SET(&Agnts[i])->frames[4] != 0) {
        Agnts[i].animVariant = 1;
      } else {
        Agnts[i].animVariant = 0;
      }
      play_sfxU(0x1b, 0, audio_panFromX(&Agnts[i].x));
    }
  }
}


/* 4207:1aae */

/* Split entity `index` in two halves; half of its arena agents follow the new entity. */
void ovc15_splitEntity(int index)
{
  unsigned newIndex;
  bool toggle;
  int i;
  unsigned remaining;

  if (EntityCount > MAX_ENTITIES) {
    stExit(0x26);
  }
  if (EntityCount == MAX_ENTITIES) {
    return;
  }
  memcpy(&Entities[EntityCount], &Entities[index], sizeof(entity_t));
  Entities[EntityCount].base.animFrame = Entities[index].base.animFrame >> 1;
  Entities[index].base.animFrame -= Entities[EntityCount].base.animFrame;
  remaining = Entities[EntityCount].base.animFrame;
  newIndex = EntityCount++;
  attact_reportEngagements();
  if (AgntFlag1) {
    toggle = 0;
    for (i = 0; i < AgntCount && remaining != 0; i++) {
      if (Agnts[i].owner == index) {
        if (!toggle) {
          Agnts[i].owner = newIndex;
          Agnts[i].entity = &Entities[newIndex];
          remaining--;
        }
        toggle = !toggle;
      }
    }
  }
}


/* 4207:1c16 */

/* A copy of `text` with its first letter capitalised, in the shared buffer upperTextOfs. */
char far *ovc15_copyTextCapitalized(char far *text)
{
  upperTextOfs = stshRealloc(upperTextOfs, strlen(text) + 1);
  strcpy(upperTextOfs, text);
  *upperTextOfs = toupper(*(char far *)upperTextOfs);
  return upperTextOfs;
}


/* 4207:1c79 */

/* Copy `src` to `dst` with its first letter capitalised. */
char far *ovc15_capitalize(char far *dst, char far *src)
{
  strcpy(dst, src);
  *dst = toupper(*dst);
  return dst;
}


/* 4207:1cae */

/* Store every frame of the sprite set in the stash; each animation keeps the handle of its
   first frame. */
void stshStoreSprite(spr_t far *spr, anm_t far *anms, int nanims)
{
  bool first;
  frm_t far *frm;
  frm_t far *next;
  unsigned id;
  int i;

  for (i = 0; i < nanims; i++) {
    id = anms[i].frmid;
    if (spr->frames[id] == 0) {
      continue;
    }
    frm = spr->frames[id];
    first = 1;
    while (frm != 0) {
      next = frm->next;
      frm->next = 0;
      if (first) {
        spr->frames[id] = stshStoreFile(frm);
      } else {
        stshStoreFile(frm);
      }
      first = 0;
      frm = next;
    }
  }
}


/* 4207:1d87 */

/* Whether agent `index` (on the ground and inside the arena) still owns every grid cell under
   it, in both grid rows of its position.  Agents in the air or outside count as owning. */
bool ovc15_ownsFullRow(uint8_t index)
{
  int row;
  int left;
  spr_t far *spr;
  anm_t far *anm;
  agnt_t far *a;
  int x;
  int right;

  a = &Agnts[index];
  if ((a->y >= 20 && a->moveState != 1) || a->x > ARENA_MAX_X || a->x < 0) {
    return 1;
  }
  spr = SPRITE_SET(a);
  anm = spr->anms[a->frameIndex];
  row = a->y >> 1;
  if (row < 0) {
    row = 0;
  }
  if (row >= GRID_ROWS - 1) {
    row = GRID_ROWS - 2;
  }
  left = (a->x - anm->halfWidth) >> 1;
  right = (a->x + anm->halfWidth) >> 1;
  if (left < 0) {
    left = 0;
  }
  if (right < 0) {
    right = 0;
  }
  if (left >= GRID_COLS) {
    left = GRID_COLS - 1;
  }
  if (right >= GRID_COLS) {
    right = GRID_COLS - 1;
  }
  if (right < left) {
    stExit(0x25);
  }
  if (!a->animVariant) {
    for (x = left; x <= right; x++) {
      if (index + 1 != AgntArrayA[row][x]) {
        return 0;
      }
    }
    for (x = left; x <= right; x++) {
      if (index + 1 != AgntArrayA[row + 1][x]) {
        return 0;
      }
    }
  } else {
    for (x = left; x <= right; x++) {
      if (index + 1 != AgntArrayB[row][x]) {
        return 0;
      }
    }
    for (x = left; x <= right; x++) {
      if (index + 1 != AgntArrayB[row + 1][x]) {
        return 0;
      }
    }
  }
  return 1;
}


/* 4207:1f5b */

/* The y at which agent `a` stands on the arena ground at its x. */
uint8_t ovc15_agentBaseY(agnt_t far *a)
{
  int y;
  anm_t far *anm;
  spr_t far *spr;

  spr = SPRITE_SET(a);
  if (a->animVariant != 0) {
    anm = spr->anms[4];
    y = anm->y + 150 - columnScreenY[agnt_clampX(a->x)] + 22;
  } else {
    anm = spr->anms[0];
    y = anm->y + 150 - columnScreenY[agnt_clampX(a->x)] - 3;
  }
  return y;
}


/* 4207:1ffe */

/* Put agent `a` into the arena: entering from the left (side < 0), the right (side > 0) or the
   column of its entity (side == 0) unless `keepPos`, then walking along x until a free spot is
   found.  The agent is inserted into Agnts sorted by y.  Fails when the whole width is full. */
bool ovc15_tryRandomMove(agnt_t far *a, int side, bool keepPos, bool randomY)
{
  entry_cols_t cols;
  int dir;
  int i;
  int j;
  int pos;

  cols = *(entry_cols_t *)arenaEntryX;
  if (!keepPos) {
    if (side < 0) {
      a->x = 0;
      a->y = (uint8_t)randBelow(20);
    } else if (side > 0) {
      a->x = ARENA_MAX_X;
      a->y = (uint8_t)randBelow(20);
    } else {
      pos = a->entity->base.x - GfxRndSeed + 2;
      if (pos < 0) {
        pos = 0;
      }
      if (pos > 3) {
        pos = 3;
      }
      a->x = cols.x[pos];
      if (randomY) {
        a->y = (uint8_t)randBelow(20);
      } else {
        a->y = ARENA_FREE_Y;
      }
    }
  }
  pos = a->x;
  if (pos > ARENA_MID_X) {
    dir = -1;
  } else {
    dir = 1;
  }
  ovc49_pickAnimation(a);
  while ((!a->animVariant && ovc49_isOverWater(a->x)) || ovc49_isSpotTaken(a)) {
    if (dir < 0) {
      if (a->x == 0) {
        a->x = ARENA_MAX_X;
      } else {
        a->x--;
      }
    } else if (a->x == ARENA_MAX_X) {
      a->x = 0;
    } else {
      a->x++;
    }
    if (a->x == pos) {
      return 0;
    }
    if (side != 0 || randomY) {
      a->y = (uint8_t)randBelow(20);
    } else {
      a->y = ARENA_FREE_Y;
    }
    ovc49_pickAnimation(a);
  }
  if (a->y == ARENA_FREE_Y) {
    a->y = ovc15_agentBaseY(a);
  }
  for (i = 0; i < AgntCount && Agnts[i].y < a->y; i++) {
  }
  if (i < AgntCount) {
    _fmemmove(&Agnts[i + 1], &Agnts[i], (AgntCount - i) * sizeof(agnt_t));
  }
  a->visited = 1;
  memcpy(&Agnts[i], a, sizeof(agnt_t));
  agnt_shiftGridIndices(i + 1);
  ovc49_fillGridCells(i + 1, &Agnts[i]);
  AgntCount++;
  for (j = 0; j < AgntCount; j++) {
    if (Agnts[j].target != 0xff && Agnts[j].target >= i) {
      Agnts[j].target++;
    }
  }
  return 1;
}


/* 4207:2301 */

/* Show one more agent of entity `owner` in the arena.  An unvisited agent of the entity is
   reused (moved to a free spot unless it already stands clear); otherwise a new agent is made
   if there is room. */
bool ovc15_addEntityAgent(int owner, int side, bool randomY)
{
  agnt_t far *ent;
  int i;
  bool alt;
  agnt_t a;

  if (AgntFlag1) {
    for (i = 0; i < AgntCount; i++) {
      if (!Agnts[i].visited && Agnts[i].owner == owner && !(Agnts[i].flags & 0xae4)) {
        Agnts[i].visited = 1;
        if ((Agnts[i].animVariant || !ovc49_isOverWater(Agnts[i].x)) &&
            ovc15_ownsFullRow(i)) {
          return 1;
        }
        _fmemmove(&a, &Agnts[i], sizeof(agnt_t));
        a.target = 0xff;
        ovc41_removeAgent(i, 0);
        return ovc15_tryRandomMove(&a, side, 1, randomY);
      }
    }
  }
  if (AgntCount >= MAX_AGENTS) {
    return 0;
  }
  ent = &Entities[owner].base;
  _fmemset(&a, 0, sizeof(agnt_t));
  a.target = 0xff;
  a.entity = (entity_t far *)ent;
  a.owner = owner;
  a.gdata = &AgntGs[ent->gindex];
  if (!ovc15_cellWindowFlagged()) {
    ENT_HP(ent) = ENT_HP_MAX(ent);
  }
  a.strengthMax = ENT_HP_MAX(ent);
  a.strength = ENT_HP(ent);
  if (ENT_FLAGS(ent) & ENTFL_ALT_SPRITES) {
    alt = 1;
  } else {
    alt = 0;
  }
  if (ent->level >= 10) {
    a.frames = (far_t far *)a.gdata->sprs[alt * 3 + 2];
  } else if (ent->level >= 4) {
    a.frames = (far_t far *)a.gdata->sprs[alt * 3 + 1];
  } else {
    a.frames = (far_t far *)a.gdata->sprs[alt * 3];
  }
  a.animFrame = 0xff;
  a.faction = a.gdata->ai;
  if (SPRITE_SET(&a)->frames[4] != 0 && SPRITE_SET(&a)->frames[0] != 0) {
    a.animVariant = randBelow(2);
  } else if (SPRITE_SET(&a)->frames[4] != 0) {
    a.animVariant = 1;
  }
  AGNT_FACING(&a) = randBelow(2) * 2 - 1;
  if (AGNT_FACING(&a) > 0) {
    a.level = 0;
  } else if (AGNT_FACING(&a) < 0) {
    a.level = 1;
  } else {
    a.level = randBelow(2);
  }
  return ovc15_tryRandomMove(&a, side, 0, randomY);
}


/* 4207:25dd */

/* Hit points gained by entity `e` for one level: the class hit die plus the leader's ability
   modifier, or a fixed amount above level 9; at least 1. */
uint8_t ovc15_rollLevelHitPoints(agnt_t far *e)
{
  int hp;
  uint8_t cls;
  uint8_t fixed;
  uint8_t sides;

  cls = GEN_CLASS(&AgntGs[e->gindex]);
  if (cls == NO_CLASS) {
    cls = 0;
  }
  switch (cls) {
  default:
    fixed = 2;
    sides = 8;
    break;
  case 1:
    sides = 4;
    fixed = 1;
    break;
  case 2:
    sides = 6;
    fixed = 1;
    break;
  case 3:
    sides = 4;
    fixed = 2;
    break;
  case 4:
    sides = 8;
    fixed = 3;
    break;
  case 5:
    sides = 6;
    fixed = 1;
    break;
  case 6:
    sides = 6;
    fixed = 1;
    break;
  }
  if (e->level <= 9) {
    hp = (uint8_t)manage_rollDice(1, sides) + agnt_abilityModifier(ENT_PARTY(e), 4);
  } else {
    hp = fixed;
  }
  if (hp < 1) {
    hp = 1;
  }
  return hp;
}


/* 4207:26bc */

/* `xp` raised by the prime-requisite bonus of entity `e`'s class (0, 5 or 10 percent from its
   leader's ability scores). */
long ovc15_applyXpBonus(agnt_t far *e, long xp)
{
  char_sheet_t far *sheet;
  uint8_t cls;
  int bonus;

  sheet = GLeaderSheets[ENT_PARTY(e)];
  cls = GEN_CLASS(&AgntGs[e->gindex]);
  if (cls == NO_CLASS) {
    cls = 0;
  }
  bonus = 0;
  switch (cls) {
  case 0:
    if (sheet->stats[0] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13) {
      bonus = 5;
    }
    break;
  case 1:
    if (sheet->stats[1] >= 16) {
      bonus = 10;
    } else if (sheet->stats[1] >= 13) {
      bonus = 5;
    }
    break;
  case 2:
    if (sheet->stats[2] >= 16) {
      bonus = 10;
    } else if (sheet->stats[2] >= 13) {
      bonus = 5;
    }
    break;
  case 3:
    if (sheet->stats[3] >= 16) {
      bonus = 10;
    } else if (sheet->stats[3] >= 13) {
      bonus = 5;
    }
    break;
  case 4:
    if (sheet->stats[0] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13) {
      bonus = 5;
    }
    break;
  case 5:
    if (sheet->stats[0] >= 13 && sheet->stats[1] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13 && sheet->stats[1] >= 13) {
      bonus = 5;
    }
    break;
  case 6:
    if (sheet->stats[0] >= 13 && sheet->stats[3] >= 13) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13 || sheet->stats[3] >= 13) {
      bonus = 5;
    }
    break;
  }
  if (xp != 0) {
    xp = xp * (bonus + 100L) / 100;
  }
  return xp;
}


/* 4207:288b */

/* Whether the four cells around the viewed square together carry both side-occupation bits
   (0x1000 player, 0x2000 computer), i.e. both sides are present. */
bool ovc15_cellWindowFlagged(void)
{
  uint8_t k;
  unsigned flags;
  unsigned x;

  flags = 0;
  x = alignUp4(GfxRndSeed);
  for (k = 0; k < 4; k++) {
    flags |= GMapFlags[GfxRndSeed2][x + k - 2] & 0x3000;
  }
  if (flags == 0x3000) {
    return 1;
  }
  return 0;
}


/* 4207:28fa */

/* Put the crosshair over the selected agent. */
void ovc15_positionCrosshair(void)
{
  if (SelectedAgent < AgntCount) {
    CrossBlitX = Agnts[SelectedAgent].screenX;
    CrossBlitY = Agnts[SelectedAgent].screenY - 16;
  }
}


/* 4207:2961 */

/* Select the agent with the smallest screen position (x, then y). */
bool ovc15_selectLeftmostAgent(void)
{
  char best;
  unsigned bestX;
  unsigned bestY;
  int i;

  best = -1;
  bestX = 0x7fff;
  bestY = 0x7fff;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].screenX < bestX || (Agnts[i].screenX == bestX && Agnts[i].screenY < bestY)) {
      best = i;
      bestX = Agnts[i].screenX;
      bestY = Agnts[i].screenY;
    }
  }
  if (best != -1) {
    SelectedAgent = best;
    return 1;
  }
  return 0;
}


/* 4207:2a0e */

/* Select the agent with the largest screen position (x, then y). */
bool ovc15_selectRightmostAgent(void)
{
  char best;
  unsigned bestX;
  unsigned bestY;
  int i;

  best = -1;
  bestX = 0;
  bestY = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].screenX > bestX || (Agnts[i].screenX == bestX && Agnts[i].screenY > bestY)) {
      best = i;
      bestX = Agnts[i].screenX;
      bestY = Agnts[i].screenY;
    }
  }
  if (best != -1) {
    SelectedAgent = best;
    return 1;
  }
  return 0;
}


/* 4207:2ab9 */

/* Select the agent following the selected one in screen order (x, then y). */
bool ovc15_selectNextAgent(void)
{
  char best;
  unsigned bestX;
  unsigned bestY;
  int i;

  best = -1;
  bestX = 0x7fff;
  bestY = 0x7fff;
  for (i = 0; i < AgntCount; i++) {
    if (SelectedAgent != i &&
        (Agnts[SelectedAgent].screenX < Agnts[i].screenX ||
         (Agnts[SelectedAgent].screenX == Agnts[i].screenX &&
          Agnts[SelectedAgent].screenY < Agnts[i].screenY)) &&
        (Agnts[i].screenX < bestX || (Agnts[i].screenX == bestX && Agnts[i].screenY < bestY))) {
      best = i;
      bestX = Agnts[i].screenX;
      bestY = Agnts[i].screenY;
    }
  }
  if (best != -1) {
    SelectedAgent = best;
    return 1;
  }
  return 0;
}


/* 4207:2c18 */

/* Select the agent preceding the selected one in screen order (x, then y). */
bool ovc15_selectPrevAgent(void)
{
  char best;
  unsigned bestX;
  unsigned bestY;
  int i;

  best = -1;
  bestX = 0;
  bestY = 0;
  for (i = 0; i < AgntCount; i++) {
    if (SelectedAgent != i &&
        (Agnts[SelectedAgent].screenX > Agnts[i].screenX ||
         (Agnts[SelectedAgent].screenX == Agnts[i].screenX &&
          Agnts[SelectedAgent].screenY > Agnts[i].screenY)) &&
        (Agnts[i].screenX > bestX || (Agnts[i].screenX == bestX && Agnts[i].screenY > bestY))) {
      best = i;
      bestX = Agnts[i].screenX;
      bestY = Agnts[i].screenY;
    }
  }
  if (best != -1) {
    SelectedAgent = best;
    return 1;
  }
  return 0;
}


/* 4207:2d75 */

/* The entity to evict when the entity table is full: a random entity, not under the cursor, of
   the computer leader with the most units (if more than 14), else of the player-side leader
   with the most units (if more than 29, and not held by orders), else any random entity. */
unsigned ovc15_pickBusyLeaderEntity(void)
{
  unsigned bestOwn;
  unsigned bestEnemy;
  uint8_t leader;
  uint8_t ownLeader;
  uint8_t enemyLeader;
  unsigned i;
  unsigned start;

  bestOwn = 0;
  ownLeader = 0xff;
  bestEnemy = 0;
  enemyLeader = 0xff;
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (!GLeaderSheets[leader]->faction && GLeaderSheets[leader]->unitCount > bestOwn) {
      ownLeader = leader;
      bestOwn = GLeaderSheets[leader]->unitCount;
    }
    if (GLeaderSheets[leader]->faction != 0 && GLeaderSheets[leader]->unitCount > bestEnemy) {
      enemyLeader = leader;
      bestEnemy = GLeaderSheets[leader]->unitCount;
    }
  }
  if (enemyLeader != 0xff && bestEnemy >= 15) {
    start = (uint8_t)randBelow(EntityCount);
    i = start;
    do {
      if (ENT_PARTY(&Entities[i].base) == enemyLeader &&
          !bldrec_isCursorCell(Entities[i].base.x, Entities[i].base.y)) {
        return i;
      }
      if (++i >= EntityCount) {
        i = 0;
      }
    } while (i != start);
  }
  if (ownLeader != 0xff && bestOwn >= 30) {
    start = (uint8_t)randBelow(EntityCount);
    i = start;
    do {
      if (ENT_PARTY(&Entities[i].base) == ownLeader &&
          !bldrec_isCursorCell(Entities[i].base.x, Entities[i].base.y) &&
          (ENT_ORDERS(&Entities[i].base) & ENTO_HELD) == 0) {
        return i;
      }
      if (++i >= EntityCount) {
        i = 0;
      }
    } while (i != start);
  }
  return (uint8_t)randBelow(EntityCount);
}
