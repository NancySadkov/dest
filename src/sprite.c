/*
 * sprite.c, overlay 15 - sprite sets, the agent arena of the viewed map square, and entity creation.
 * original: 4207:0000 - 4207:2f77 (29 functions)
 *
 * A sprite set (spr_t) holds, for each animation id, the animation definition and the chain of
 * its frames.  stshInitSprites builds (grab run) or looks up (load run) the sets of every
 * generic agent kind and its portraits.
 *
 * Entities are the units on the strategic map; each entity of the map square under view
 * (GViewMapX/GViewMapY) is shown in the arena by up to 24 agents (Agnts).
 */
#include "recovered.h"

#define MAX_SPRITE_SETS 0x4f
#define MAX_ENTITIES    600
#define MAX_AGENTS      0x18
#define AGENT_KINDS     42
#define ARENA_MAX_X     0xd2    /* the arena wraps from ARENA_MAX_X to 0 */
#define ARENA_MID_X     0x69
#define ARENA_FREE_Y    0x20    /* "no y chosen yet": placed on the ground by sprite_agentBaseY */
#define GRID_ROWS       10
#define GRID_COLS       0x69
#define PIC_WIDTH       320
#define PIC_HEIGHT      200
#define FRAME_MARK      0xfe    /* marker pixel giving a frame's x offset */

#define ENTFL_ALT_SPRITES 0x01  /* entity_t.flags: use the second row of sprite sets */
#define ENTO_STAY         0x02  /* entity_t.orders: stays where it is (ovc14 ENTF_STAY) */
#define ENTO_HELD         0x03  /* entity_t.orders bits that keep an entity from being evicted */

/* The class record's start level and class as unsigned values. */
#define GEN_START_LEVEL(g) ((uint8_t)(g)->level)     /* +0x43 */
#define GEN_CLASS(g)       ((uint8_t)(g)->cls)     /* +0x46: NO_CLASS if none */

/* The sprite set an agent's `frames` pointer addresses. */
#define SPRITE_SET(a)      ((spr_t far *)(a)->frames)


typedef struct {
  int16_t x[4];
} entry_cols_t;


/* 4207:0000 */

/* Cut the frames of up to `nanims` animations out of the 320x200 picture `pic` into a new
   sprite set.  The frames of an animation are fw x fh cells laid out in columns from (sx,sy);
   when an animation has flag bit 0 its per-frame x step is given by FRAME_MARK pixels in the
   row below the frames. */
spr_t far *stshRleAnims(uint8_t far *pic, anm_t far *anms, uint16_t nanims)
{
  uint16_t marks;
  uint16_t i;
  uint16_t sx;
  uint16_t sy;
  uint16_t ex;
  uint16_t ey;
  uint16_t markRow;
  int16_t height;
  uint8_t far *firstStep;
  uint16_t j;
  uint16_t markStart;
  uint16_t markEnd;
  uint16_t x;
  uint16_t id;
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
spr_t far *stshSprite(int16_t file_id, anm_t far *anms, uint16_t nanims, bool grab)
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
  StshSprites = stshAlloc((int32_t)MAX_SPRITE_SETS * sizeof(spr_t));
}


/* 4207:047b */

/* Build (grab run) or look up (load run) the projectile sprites and the sprite sets and portraits
   of every generic agent kind.  A missing sprite set or portrait inherits a neighbouring one. */
void stshInitSprites(bool grab)
{
  int16_t i;
  int16_t k;
  stg_tmp_t far *lbm;

  StshSprIndex = 0;
  FAR_T_AS(spr_t, SprProjectiles) = stshSprite(STASH_FIRE_LBM, ProjectileAnms, 9, grab);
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
            stshStoreFile(stshRleCutHotspot(FAR_T_AS(uint8_t, lbm->aptr), 0, 0, 0x72, 0x67, 0, 0));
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
void sprite_fillGridColumn(uint16_t x)
{
  uint16_t row;
  uint16_t col;

  col = x >> 1;
  if (col < GRID_COLS) {
    for (row = 0; row < GRID_ROWS; row++) {
      AgntArrayA[row][col] = 0xff;
    }
  }
}


/* 4207:0b88 */

void sprite_clearVisited(void)
{
  int16_t i;

  for (i = 0; i < AgntCount; i++) {
    Agnts[i].visited = 0;
  }
}


/* 4207:0bb7 */

/* Rebuild the arena from the entities of the viewed square: one agent per 16 units, alternating
   between computer- and player-controlled entities; agents left unvisited are removed. */
void sprite_refreshAgentGrid(void)
{
  int16_t list[MAX_ENTITIES];
  int16_t computerLines;
  int16_t playerLines;
  int16_t count;
  int16_t i;
  int16_t player;
  int16_t computer;

  sprite_clearVisited();
  count = 0;
  for (i = 0; i < EntityCount; i++) {
    if ((uint16_t)(GViewMapX - 2) <= (uint16_t)Entities[i].x && (uint16_t)Entities[i].x <= GViewMapX + 1 &&
        Entities[i].y == GViewMapY) {
      list[count++] = i;
    }
  }
  computer = 0;
  player = 0;
  while (player < count || computer < count) {
    while (computer < count && AgntGs[Entities[list[computer]].gindex].ai != SIDE_COMPUTER) {
      computer++;
    }
    while (player < count && AgntGs[Entities[list[player]].gindex].ai != SIDE_PLAYER) {
      player++;
    }
    if (computer < count) {
      computerLines = (Entities[list[computer]].troops + 15) / 16;
    } else {
      computerLines = 0;
    }
    if (player < count) {
      playerLines = (Entities[list[player]].troops + 15) / 16;
    } else {
      playerLines = 0;
    }
    while (computerLines != 0 || playerLines != 0) {
      if (computerLines != 0) {
        sprite_addEntityAgent(list[computer], 0, !AgntFlag1);
        computerLines--;
      }
      if (playerLines != 0) {
        sprite_addEntityAgent(list[player], 0, !AgntFlag1);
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
      fight_removeAgent(i--, 0);
    }
  }
  AgntFlag1 = 1;
}


/* 4207:0e17 */

/* Delete entity `index`: its agents retreat, later entities move down, and its square's unit
   count is updated. */
void sprite_removeEntity(uint16_t index)
{
  uint16_t i;
  uint16_t x;
  uint16_t y;
  uint8_t ai;
  uint8_t party;

  if (AgntFlag1) {
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].owner == index && Agnts[i].combatState != 2) {
        Agnts[i].combatState = 2;
        Agnts[i].actionFrame = 0;
      }
    }
  }
  x = Entities[index].destX;
  y = Entities[index].destY;
  ai = AgntGs[Entities[index].gindex].ai;
  party = Entities[index].party;
  if ((uint16_t)(EntityCount - 1) > (uint16_t)index) {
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
bool sprite_findEntityAt(int16_t x, uint16_t y)
{
  uint16_t i;

  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if ((Entities[i].orders & ENTO_STAY) && Entities[i].targetY == y &&
        alignUp4(Entities[i].targetX) == x && Entities[i].party != 0xff &&
        !GLeaderSheets[Entities[i].party]->faction) {
      return 1;
    }
  }
  return 0;
}


/* 4207:10a3 */

/* Create an entity of `count` units of kind `gindex` for leader `party` at (x,y), heading for
   (destX,destY).  When the table is nearly full an entity of the biggest leader is evicted. */
entity_t far *sprite_spawnEntity(uint16_t x, uint16_t y, uint16_t destX, uint16_t destY,
                                uint8_t gindex, uint8_t count, uint8_t party)
{
  uint16_t index;
  int16_t hp;

  if (EntityCount > MAX_ENTITIES) {
    stExit(0x26);
  }
  mapDirty = 1;
  if (PlayerIndex >= 2) {
    if (EntityCount >= MAX_ENTITIES) {
      sprite_removeEntity(sprite_pickBusyLeaderEntity());
      EntityCount--;
    }
  } else if (EntityCount >= 0x21c) {
    sprite_removeEntity(sprite_pickBusyLeaderEntity());
    EntityCount--;
  }
  _fsetmem(&Entities[EntityCount], sizeof(entity_t), 0);
  Entities[EntityCount].targetX = destX;
  Entities[EntityCount].targetY = destY;
  if (destX == x && destY == y) {
    Entities[EntityCount].destX = 0;
    Entities[EntityCount].destY = 0;
  } else {
    Entities[EntityCount].destX = destX;
    Entities[EntityCount].destY = destY;
  }
  Entities[EntityCount].x = x;
  Entities[EntityCount].y = y;
  Entities[EntityCount].target = 0xff;
  Entities[EntityCount].gindex = gindex;
  Entities[EntityCount].exp = 100;
  Entities[EntityCount].status = 0;
  Entities[EntityCount].troops = count;
  Entities[EntityCount].party = party;
  Entities[EntityCount].hp = AgntGs[gindex].strength;
  Entities[EntityCount].hpMax = AgntGs[gindex].strength;
  if (GLeaderSheets[party]->cls != NO_CLASS) {
    hp = AgntGs[gindex].strength + agnt_abilityModifier(party, 4);
    if (hp <= 0) {
      hp = 1;
    }
    Entities[EntityCount].hp = hp;
    Entities[EntityCount].hpMax = hp;
  }
  if (!AgntGs[gindex].ai) {
    if (!sprite_findEntityAt(destX, destY)) {
      Entities[EntityCount].orders = ENTO_STAY;
    }
  } else if (destX == x && destY == y) {
    Entities[EntityCount].orders = ENTO_STAY;
  }
  if (!(AgntGs[gindex].flags2 & 0x1000)) {
    if (AgntGs[gindex].flags2 & 0x2000) {
      Entities[EntityCount].flags |= ENTFL_ALT_SPRITES;
    } else if (random(2) == 0) {
      Entities[EntityCount].flags |= ENTFL_ALT_SPRITES;
    }
  }
  Entities[EntityCount].level = GEN_START_LEVEL(&AgntGs[gindex]);
  if ((GLeaderSheets[party]->flags5d & 0x10) && GEN_START_LEVEL(&AgntGs[gindex]) < 5 &&
      GEN_CLASS(&AgntGs[gindex]) != NO_CLASS) {
    while (Entities[EntityCount].level < 5) {
      hp = sprite_rollLevelHitPoints(&Entities[EntityCount]);
      Entities[EntityCount].hp += hp;
      Entities[EntityCount].hpMax += hp;
      Entities[EntityCount].level++;
    }
  }
  if (GEN_CLASS(&AgntGs[gindex]) == NO_CLASS) {
    Entities[EntityCount].exp = expThresholds[0][Entities[EntityCount].level - 1];
  } else {
    Entities[EntityCount].exp =
        expThresholds[GEN_CLASS(&AgntGs[gindex])][Entities[EntityCount].level - 1];
  }
  if (Entities[EntityCount].exp == 0) {
    Entities[EntityCount].exp = 100;
  }
  index = EntityCount++;
  attact_reportEngagements();
  if (AgntFlag1 && (uint16_t)(GViewMapX - 2) <= (uint16_t)Entities[index].x &&
      (uint16_t)Entities[index].x <= GViewMapX + 1 && Entities[index].y == GViewMapY) {
    sprite_addEntityAgent(index, 0, 0);
  }
  return &Entities[index];
}


/* 4207:16a5 */

/* Turn entity `index` into a fresh entity of kind `gindex` for leader `party`, and update the
   agents that show it in the arena. */
void sprite_spawnAgentFromUnit(int16_t index, uint8_t gindex, char party)
{
  entity_t far *ent;
  bool alt;
  int16_t i;

  if (party == -1) {
    return;
  }
  mapDirty = 1;
  ent = &Entities[index];
  ent->target = 0xff;
  ent->gindex = gindex;
  ent->level = GEN_START_LEVEL(&AgntGs[gindex]);
  ent->exp = 100;
  ent->status = 0;
  ent->flags = 0;
  ent->party = party;
  ent->hp = AgntGs[gindex].strength;
  ent->hpMax = AgntGs[gindex].strength;
  if (random(2) == 0) {
    ent->flags |= ENTFL_ALT_SPRITES;
  }
  attact_reportEngagements();
  if (AgntFlag1 && (uint16_t)(GViewMapX - 2) <= (uint16_t)Entities[index].x &&
      (uint16_t)Entities[index].x <= GViewMapX + 1 && Entities[index].y == GViewMapY) {
    for (i = 0; i < AgntCount; i++) {
      if (Agnts[i].owner != index) {
        continue;
      }
      Agnts[i].target = 0xff;
      Agnts[i].gdata = &AgntGs[ent->gindex];
      Agnts[i].strength = ent->hp;
      Agnts[i].strengthMax = ent->hpMax;
      if (ent->flags & ENTFL_ALT_SPRITES) {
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
      play_sfxU(SFX_MAGIC, 0, audio_panFromX(&Agnts[i].x));
    }
  }
}


/* 4207:1aae */

/* Split entity `index` in two halves; half of its arena agents follow the new entity. */
void sprite_splitEntity(int16_t index)
{
  uint16_t newIndex;
  bool toggle;
  int16_t i;
  uint16_t remaining;

  if (EntityCount > MAX_ENTITIES) {
    stExit(0x26);
  }
  if (EntityCount == MAX_ENTITIES) {
    return;
  }
  memcpy(&Entities[EntityCount], &Entities[index], sizeof(entity_t));
  Entities[EntityCount].troops = Entities[index].troops >> 1;
  Entities[index].troops -= Entities[EntityCount].troops;
  remaining = Entities[EntityCount].troops;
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
char far *sprite_copyTextCapitalized(char far *text)
{
  upperTextOfs = stshRealloc(upperTextOfs, strlen(text) + 1);
  strcpy(upperTextOfs, text);
  *upperTextOfs = toupper(*(char far *)upperTextOfs);
  return upperTextOfs;
}


/* 4207:1c79 */

/* Copy `src` to `dst` with its first letter capitalised. */
char far *sprite_capitalize(char far *dst, char far *src)
{
  strcpy(dst, src);
  *dst = toupper(*dst);
  return dst;
}


/* 4207:1cae */

/* Store every frame of the sprite set in the stash; each animation keeps the handle of its
   first frame. */
void stshStoreSprite(spr_t far *spr, anm_t far *anms, int16_t nanims)
{
  bool first;
  frm_t far *frm;
  frm_t far *next;
  uint16_t id;
  int16_t i;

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
bool sprite_ownsFullRow(uint8_t index)
{
  int16_t row;
  int16_t left;
  spr_t far *spr;
  anm_t far *anm;
  agnt_t far *a;
  int16_t x;
  int16_t right;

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
uint8_t sprite_agentBaseY(agnt_t far *a)
{
  int16_t y;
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
bool sprite_tryRandomMove(agnt_t far *a, int16_t side, bool keepPos, bool randomY)
{
  entry_cols_t cols;
  int16_t dir;
  int16_t i;
  int16_t j;
  int16_t pos;

  cols = *(entry_cols_t *)arenaEntryX;
  if (!keepPos) {
    if (side < 0) {
      a->x = 0;
      a->y = (uint8_t)randBelow(20);
    } else if (side > 0) {
      a->x = ARENA_MAX_X;
      a->y = (uint8_t)randBelow(20);
    } else {
      pos = a->entity->x - GViewMapX + 2;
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
  agentai_pickAnimation(a);
  while ((!a->animVariant && agentai_isOverWater(a->x)) || agentai_isSpotTaken(a)) {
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
    agentai_pickAnimation(a);
  }
  if (a->y == ARENA_FREE_Y) {
    a->y = sprite_agentBaseY(a);
  }
  for (i = 0; i < AgntCount && Agnts[i].y < a->y; i++) {
  }
  if (i < AgntCount) {
    _fmemmove(&Agnts[i + 1], &Agnts[i], (AgntCount - i) * sizeof(agnt_t));
  }
  a->visited = 1;
  memcpy(&Agnts[i], a, sizeof(agnt_t));
  agnt_shiftGridIndices(i + 1);
  agentai_fillGridCells(i + 1, &Agnts[i]);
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
bool sprite_addEntityAgent(int16_t owner, int16_t side, bool randomY)
{
  entity_t far *ent;
  int16_t i;
  bool alt;
  agnt_t a;

  if (AgntFlag1) {
    for (i = 0; i < AgntCount; i++) {
      if (!Agnts[i].visited && Agnts[i].owner == owner && !(Agnts[i].flags & AF_INACTIVE)) {
        Agnts[i].visited = 1;
        if ((Agnts[i].animVariant || !agentai_isOverWater(Agnts[i].x)) &&
            sprite_ownsFullRow(i)) {
          return 1;
        }
        _fmemmove(&a, &Agnts[i], sizeof(agnt_t));
        a.target = 0xff;
        fight_removeAgent(i, 0);
        return sprite_tryRandomMove(&a, side, 1, randomY);
      }
    }
  }
  if (AgntCount >= MAX_AGENTS) {
    return 0;
  }
  ent = &Entities[owner];
  _fmemset(&a, 0, sizeof(agnt_t));
  a.target = 0xff;
  a.entity = ent;
  a.owner = owner;
  a.gdata = &AgntGs[ent->gindex];
  if (!sprite_cellWindowFlagged()) {
    ent->hp = ent->hpMax;
  }
  a.strengthMax = ent->hpMax;
  a.strength = ent->hp;
  if (ent->flags & ENTFL_ALT_SPRITES) {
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
  a.dirX = randBelow(2) * 2 - 1;
  if (a.dirX > 0) {
    a.facing = 0;
  } else if (a.dirX < 0) {
    a.facing = 1;
  } else {
    a.facing = randBelow(2);
  }
  return sprite_tryRandomMove(&a, side, 0, randomY);
}


/* 4207:25dd */

/* Hit points gained by entity `e` for one level: the class hit die plus the leader's ability
   modifier, or a fixed amount above level 9; at least 1. */
uint8_t sprite_rollLevelHitPoints(entity_t far *e)
{
  int16_t hp;
  uint8_t cls;
  uint8_t fixed;
  uint8_t sides;

  cls = GEN_CLASS(&AgntGs[e->gindex]);
  if (cls == NO_CLASS) {
    cls = CLASS_FIGHTER;
  }
  switch (cls) {
  default:
    fixed = 2;
    sides = 8;
    break;
  case CLASS_MAGE:
    sides = 4;
    fixed = 1;
    break;
  case CLASS_CLERIC:
    sides = 6;
    fixed = 1;
    break;
  case CLASS_THIEF:
    sides = 4;
    fixed = 2;
    break;
  case CLASS_DWARF:
    sides = 8;
    fixed = 3;
    break;
  case CLASS_ELF:
    sides = 6;
    fixed = 1;
    break;
  case CLASS_HALFLING:
    sides = 6;
    fixed = 1;
    break;
  }
  if (e->level <= 9) {
    hp = (uint8_t)manage_rollDice(1, sides) + agnt_abilityModifier(e->party, 4);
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
int32_t sprite_applyXpBonus(entity_t far *e, int32_t xp)
{
  char_sheet_t far *sheet;
  uint8_t cls;
  int16_t bonus;

  sheet = PARTY_SHEET(e->party);
  cls = GEN_CLASS(&AgntGs[e->gindex]);
  if (cls == NO_CLASS) {
    cls = CLASS_FIGHTER;
  }
  bonus = 0;
  switch (cls) {
  case CLASS_FIGHTER:
    if (sheet->stats[0] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_MAGE:
    if (sheet->stats[1] >= 16) {
      bonus = 10;
    } else if (sheet->stats[1] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_CLERIC:
    if (sheet->stats[2] >= 16) {
      bonus = 10;
    } else if (sheet->stats[2] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_THIEF:
    if (sheet->stats[3] >= 16) {
      bonus = 10;
    } else if (sheet->stats[3] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_DWARF:
    if (sheet->stats[0] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_ELF:
    if (sheet->stats[0] >= 13 && sheet->stats[1] >= 16) {
      bonus = 10;
    } else if (sheet->stats[0] >= 13 && sheet->stats[1] >= 13) {
      bonus = 5;
    }
    break;
  case CLASS_HALFLING:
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
bool sprite_cellWindowFlagged(void)
{
  uint8_t k;
  uint16_t flags;
  uint16_t x;

  flags = 0;
  x = alignUp4(GViewMapX);
  for (k = 0; k < 4; k++) {
    flags |= GMapFlags[GViewMapY][x + k - 2] & 0x3000;
  }
  if (flags == 0x3000) {
    return 1;
  }
  return 0;
}


/* 4207:28fa */

/* Put the crosshair over the selected agent. */
void sprite_positionCrosshair(void)
{
  if (SelectedAgent < AgntCount) {
    CrossBlitX = Agnts[SelectedAgent].screenX;
    CrossBlitY = Agnts[SelectedAgent].screenY - 16;
  }
}


/* 4207:2961 */

/* Select the agent with the smallest screen position (x, then y). */
bool sprite_selectLeftmostAgent(void)
{
  char best;
  uint16_t bestX;
  uint16_t bestY;
  int16_t i;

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
bool sprite_selectRightmostAgent(void)
{
  char best;
  uint16_t bestX;
  uint16_t bestY;
  int16_t i;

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
bool sprite_selectNextAgent(void)
{
  char best;
  uint16_t bestX;
  uint16_t bestY;
  int16_t i;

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
bool sprite_selectPrevAgent(void)
{
  char best;
  uint16_t bestX;
  uint16_t bestY;
  int16_t i;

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
uint16_t sprite_pickBusyLeaderEntity(void)
{
  uint16_t bestOwn;
  uint16_t bestEnemy;
  uint8_t leader;
  uint8_t ownLeader;
  uint8_t enemyLeader;
  uint16_t i;
  uint16_t start;

  bestOwn = 0;
  ownLeader = 0xff;
  bestEnemy = 0;
  enemyLeader = 0xff;
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (!GLeaderSheets[leader]->faction && GLeaderSheets[leader]->unitCount > bestOwn) {
      ownLeader = leader;
      bestOwn = GLeaderSheets[leader]->unitCount;
    }
    if (GLeaderSheets[leader]->faction != SIDE_PLAYER && GLeaderSheets[leader]->unitCount > bestEnemy) {
      enemyLeader = leader;
      bestEnemy = GLeaderSheets[leader]->unitCount;
    }
  }
  if (enemyLeader != 0xff && bestEnemy >= 15) {
    start = (uint8_t)randBelow(EntityCount);
    i = start;
    do {
      if (Entities[i].party == enemyLeader &&
          !bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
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
      if (Entities[i].party == ownLeader &&
          !bldrec_isCursorCell(Entities[i].x, Entities[i].y) &&
          (Entities[i].orders & ENTO_HELD) == 0) {
        return i;
      }
      if (++i >= EntityCount) {
        i = 0;
      }
    } while (i != start);
  }
  return (uint8_t)randBelow(EntityCount);
}
