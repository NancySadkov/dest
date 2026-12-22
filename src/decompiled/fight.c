/*
 * fight.c, overlay 41 - arena combat resolution (damage, special attacks, turning undead, healing,
 * experience), the arena agent list, the main screen redraw and the in-game menu entry/exit,
 * plus a few debug cheats.
 * original: 6a8f:0000 - 6a8f:2a73 (37 functions)
 *
 * An arena agent (Agnts[], agnt_t) stands for one unit of an entity (Entities[], entity_t);
 * agnt->entity points at that entity.
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define NO_TARGET           0xFF
#define NO_SLOT             0xFF        /* MenuItemEnabled[]: the menu slot is empty */
#define FIRST_BUILDING_UNIT 0xF8        /* GUnits[] below this are not buildings */
#define BUILDING_TYPES      0xF8
#define AGENT_KINDS         42
#define ARENA_MAX_X         0xD2
#define MENU_ROWS           5
#define MENU_NONE           5           /* GMenuItem: no row selected */
#define MAP_COLS            0x94        /* GViewMapX (view column) range */
#define MAP_ROWS            0x3A        /* GViewMapY (view row) range */

/* agnt_t.flags */

/* agntG_t.flags / flags2 / flags3 */
#define GF_PARALYZES        0x0040
#define GF_UNDEAD_SOUND     0x8000
#define G2_POISONS          0x0002
#define G2_DIES_OUTRIGHT    0x0004      /* also: blasts the agents around it, infects */
#define G2_MAGIC_WEAPONS    0x0008      /* hit only by magical weapons */
#define G2_NO_MISSILES      0x0010
#define G2_BREATH           0x0200
#define G2_DRAINS_LEVEL     0x0400
#define G2_DRAINS_TWO       0x0800
#define G3_STRENGTH_BONUS   0x0008
#define G3_PLUS2_WEAPONS    0x0040
#define G3_STONES           0x0100

/* agnt_t.combatState */
#define COMBAT_HIT          1
#define COMBAT_FALLEN       2

/* agnt_t.attack: how the agent attacks */
#define ATK_MELEE           0       /* agnt_t.attack: hand-to-hand */
#define ATK_MISSILE         2       /* agnt_t.attack: shoots missiles */
#define ATK_BREATH          4       /* agnt_t.attack: breath weapon */


/* The class record's class (unsigned) and kill experience. */
#define GEN_CLASS(g)        ((uint8_t)(g)->cls)        /* +0x46: NO_CLASS if none */
#define GEN_XP_VALUE(g)     ((g)->xpValue)       /* +0x48 */

#define CUT(ofsWord)        (*(stg_t far * far *)&(ofsWord))
#define BIOS_TICKS          (**(uint32_t far * far *)&BDA_DailyTimeCounter)


#define SET_GAME_STATE(n) \
  GGameState = (n); \
  if (DebugVerbose) { \
    printf("%d \r", GGameState); \
  }


/* 6a8f:0000 */

char far *fight_pluralSuffix(int16_t count)
{
  return count == 1 ? "" : "s";
}


/* 6a8f:0017 */

/* An identical copy of fight_pluralSuffix that nothing calls. */
char far *fight_pluralSuffixCopy(int16_t count)
{
  return count == 1 ? "" : "s";
}


/* 6a8f:002e */

/* Raise entity `e` one level once its experience has reached the next threshold of its class
   (and roll the hit points the level adds).  A threshold of 0 (beyond the table) pins the
   experience just above the previous one. */
void fight_checkLevelUp(entity_t far *e)
{
  agntG_t far *g;
  uint8_t cls;
  uint8_t hp;

  g = &AgntGs[e->gindex];
  cls = GEN_CLASS(g);
  if (cls == NO_CLASS) {
    cls = CLASS_FIGHTER;
  }
  if (expThresholds[cls][e->level] == 0) {
    e->exp = expThresholds[cls][e->level - 1] + 1;
  } else if (expThresholds[cls][e->level] <= (uint32_t)e->exp) {
    e->exp = expThresholds[cls][e->level] + 1;
    e->level++;
    hp = sprite_rollLevelHitPoints(e);
    e->hp += hp;
    e->hpMax += hp;
  }
}


/* 6a8f:016b */

/* Credit entity `killer` (if it has a class) with the experience for `count` units of entity
   `victim`. */
void fight_awardKillXp(entity_t far *victim, uint8_t count, entity_t far *killer)
{
  uint8_t gindex;

  if (!count) {
    return;
  }
  gindex = killer->gindex;
  if (GEN_CLASS(&AgntGs[gindex]) != NO_CLASS) {
    killer->exp += sprite_applyXpBonus(killer, fight_xpValue(victim) * (uint16_t)count);
    fight_checkLevelUp(killer);
  }
}


/* 6a8f:01e7 */

/* The agent's entity loses one unit. */
void fight_markAgentDead(agnt_t far *agnt)
{
  if (DebugVerbose) {
    printf("kill 4\r");
  }
  if (agnt->entity->troops != 0) {
    agnt->entity->troops--;
  }
  AgentsChanged = 1;
}


/* 6a8f:0229 */

/* The agent's entity loses one unit, unless the agent is one that does not count. */
void fight_killAgent(agnt_t far *agnt)
{
  if ((agnt->flags & AF_INACTIVE) == 0) {
    fight_markAgentDead(agnt);
  }
}


/* 6a8f:0246 */

/* The agent's entity regains one unit. */
void fight_advanceAnimFrame(agnt_t far *agnt)
{
  agnt->entity->troops++;
}


/* 6a8f:0256 */

/* Remove arena agent `index`, renumbering the targets of the others.  With `notify`, when it
   was the last agent of its entity and that entity stands in the viewed square, the entity
   walks on. */
void fight_removeAgent(int16_t index, int16_t notify)
{
  bool sharedOwner;
  entity_t far *ent;
  int16_t owner;
  int16_t i;

  ent = Agnts[index].entity;
  owner = Agnts[index].owner;
  agnt_removeFromGrid(index + 1);
  sharedOwner = 0;
  for (i = 0; i < AgntCount; i++) {
    if (i != index && Agnts[i].owner == owner) {
      sharedOwner = 1;
    }
    if (Agnts[i].target != NO_TARGET) {
      if (Agnts[i].target > index) {
        Agnts[i].target--;
      } else if (Agnts[i].target == index) {
        Agnts[i].target = NO_TARGET;
      }
    }
  }
  if (index + 1 < AgntCount) {
    _fmemmove(&Agnts[index], &Agnts[index + 1], (AgntCount - index - 1) * sizeof(agnt_t));
  }
  AgntCount--;
  /* The original compares the left edge twice; the right edge is never checked. */
  if (notify != 0 && !sharedOwner && ent->y == GViewMapY &&
      (int16_t)GViewMapX - 2 <= (uint16_t)ent->x && (int16_t)GViewMapX - 2 <= (uint16_t)ent->x) {
    ent->destX = ent->targetX;
    ent->destY = ent->targetY;
    attact_stepRandomDir(ent, ent->target);
  }
}


/* 6a8f:0422 */

/* The class name of the leader in menu slot `slot`: singular for a count of 1, else plural. */
char far *fight_slotClassName(uint8_t slot, int16_t count)
{
  uint8_t cls;

  if (MenuItemEnabled[slot] == NO_SLOT) {
    return "";
  }
  cls = GLeaderSheets[MenuItemEnabled[slot]]->cls;
  if (count == 1) {
    return GUnitDescriptions[CLASS_SINGULAR + cls];
  }
  return GUnitDescriptions[CLASS_PLURAL + cls];
}


/* 6a8f:04a9 */

char far *fight_isAre(int16_t count)
{
  return count != 1 ? "are" : "is";
}


/* 6a8f:04c0 */

/* Show the arena summary of the leader in menu slot `slot` in the text line. */
void fight_unitStatusText(uint8_t slot)
{
  uint8_t building;
  uint8_t training;
  uint8_t recruiting;
  char text[120];
  int16_t count;
  uint16_t i;

  if (MenuItemEnabled[slot] != NO_SLOT) {
    count = 0;
    for (i = 0; i < AgntCount; i++) {
      if (MenuItemEnabled[slot] == Agnts[i].entity->party) {
        count++;
      }
    }
    attact_cursorWeights(slot, &building, &training, &recruiting);
    drawTextAt(stsprintf(text,
                         "The %d unit%s loyal to %s %s %d%% recruiting, %d%% training, and %d%% building.",
                         count, fight_pluralSuffix(count),
                         GLeaderSheets[MenuItemEnabled[slot]]->nameText, fight_isAre(count),
                         recruiting, training, building),
               VGA_SEG);
  }
}


/* 6a8f:05ad */

/* Debug: draw the two arena occupancy grids at the bottom of the screen. */
void fight_debugDumpGrids(void)
{
  int16_t row;
  int16_t col;

  if (DebugVerbose) {
    for (row = 0; row < 10; row++) {
      for (col = 0; col < 0x69; col++) {
        /* the original indexes A000:row*320 by col - 0x1280: the offset wraps within the
           segment to row 190 + row (0x10000 - 0x1280 = 190 * 320), beside the second grid */
        ((char far *)MK_FP(VGA_SEG, (row + 190) * 320))[col] = AgntArrayA[row][col] + '@';
      }
    }
    for (row = 0; row < 10; row++) {
      for (col = 0; col < 0x69; col++) {
        ((char far *)MK_FP(VGA_SEG, row * 320 + 190 * 320))[col + 115] = AgntArrayB[row][col] + '@';
      }
    }
  }
}


/* 6a8f:063f */

/* Agent `victim` falls (by the hand of `attacker`, which may be NULL): the attacker's entity
   gets the experience, the victim goes down (for good when it was its entity's last unit or
   its kind dies outright, else only knocked down) and its entity loses a unit.  Returns
   whether the entity lost a unit; 0 if the victim had already fallen. */
bool fight_defeatAgent(agnt_t far *attacker, agnt_t far *victim)
{
  if (victim->combatState == COMBAT_FALLEN) {
    return 0;
  }
  if (attacker != NULL && attacker->gdata->ai == attacker->faction) {
    fight_awardKillXp(victim->entity, 1, attacker->entity);
  }
  if (!victim->entity->troops || victim->entity->troops % 16 == 1 ||
      (victim->flags & AF_INACTIVE) != 0 || (victim->gdata->flags2 & G2_DIES_OUTRIGHT) != 0) {
    victim->strength = 0;
    victim->timer = 10;
    victim->combatState = COMBAT_FALLEN;
    victim->actionFrame = 0;
  } else {
    victim->strength = victim->gdata->strength;
    victim->timer = 6;
    victim->combatState = COMBAT_HIT;
    victim->actionFrame = 0;
  }
  agnt_resetRecord(victim);
  intel_attackingNotice(Entities[victim->owner].party);
  if ((victim->flags & AF_INACTIVE) == 0) {
    fight_markAgentDead(victim);
    return 1;
  }
  return 0;
}


/* 6a8f:076f */

/* Debug: turn the first agent that is not stone yet to stone. */
void fight_debugStoneAgent(void)
{
  int16_t i;

  if (!AgntFlag1) {
    return;
  }
  for (i = 0; i < AgntCount; i++) {
    if ((Agnts[i].flags & AF_STONED) == 0) {
      fight_killAgent(&Agnts[i]);
      Agnts[i].flags |= AF_STONED;
      play_sfxU(SFX_MAGIC, 0, audio_panFromX(&Agnts[i].x));
      attact_markCursorEntities();
      return;
    }
  }
}


/* 6a8f:0807 */

/* Agent `index`, if its kind explodes, deals 6d6 to every other agent within 50 columns
   (half on a successful save). */
void fight_blastNearbyAgents(int16_t index)
{
  agnt_t far *agnt;
  int16_t i;
  int16_t damage;

  agnt = &Agnts[index];
  if (agnt->gdata->flags2 & G2_DIES_OUTRIGHT) {
    for (i = 0; i < AgntCount; i++) {
      if (i != index && abs(agnt->x - Agnts[i].x) < 50) {
        damage = manage_rollDice(6, 6);
        if (spells_savingThrow(&Agnts[i], 1)) {
          damage >>= 1;
        }
        fight_applyDamage(agnt, &Agnts[i], damage);
      }
    }
  }
}


/* 6a8f:08c2 */

/* Place the target of agent `index` in front of it, at a distance that shrinks with the
   number of exchanges (targetY), clamped to the arena. */
void fight_placeTargetOf(int16_t index)
{
  int16_t distance[4] = { 0x36, 0x27, 0x1D, 0x10 };
  int16_t step;
  int16_t target;

  target = Agnts[index].target;
  step = Agnts[index].actionFrame;
  if (step >= 3) {
    step = 3;
  }
  if (!(signed char)Agnts[index].facing) {         /* facing right */
    Agnts[target].x = Agnts[index].x + distance[step];
  } else {
    Agnts[target].x = Agnts[index].x - distance[step];
  }
  if (Agnts[target].x > ARENA_MAX_X) {
    Agnts[target].x = ARENA_MAX_X;
  }
  if (Agnts[target].x < 0) {
    Agnts[target].x = 0;
  }
  Agnts[target].y = Agnts[index].y;
  Agnts[target].dirY = 0;
  Agnts[target].dirX = 0;
}


/* 6a8f:0a45 */

/* The 2d6 roll a turner of `level` needs to turn undead of `rank`. */
uint8_t fight_turnUndeadTarget(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_rankBand(level);
  if (base + 2 < rank) {
    return 13;
  }
  if (base + 2 == rank) {
    return 11;
  }
  if (base + 1 == rank) {
    return 9;
  }
  if (base == rank) {
    return 7;
  }
  return 2;
}


/* 6a8f:0aa7 */

/* Roll how many levels of undead of `rank` a turner of `level` turns: 2d6, 3d6 or 4d6 the
   further the turner is above the undead. */
uint8_t fight_rollTurnedLevels(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_rankBand(level);
  if (rank + 15 <= base + 1) {
    return manage_rollDice(4, 6);
  }
  if (rank + 10 <= base + 1) {
    return manage_rollDice(3, 6);
  }
  return manage_rollDice(2, 6);
}


/* 6a8f:0b0a */

/* Whether a turner of `level` destroys (rather than turns) undead of `rank`. */
bool fight_canDestroyUndead(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_rankBand(level);
  if (rank + 4 <= base + 1) {
    return 1;
  }
  return 0;
}


/* 6a8f:0b39 */

/* Carry out the turn-undead attempt `agnt` has pending against its target's kind: every
   enemy undead of that rank or lower, up to the rolled number of levels, is turned or
   destroyed.  Returns 1 if the attempt was made (it takes the agent's turn). */
bool fight_turnUndead(agnt_t far *agnt)
{
  uint8_t units;
  bool destroy;
  uint8_t turned;
  uint8_t rank;
  agnt_t far *target;
  char text[80];
  char name[80];
  int16_t i;
  int16_t levels;

  if ((agnt->flags & AF_TURN_UNDEAD) == 0) {
    return 0;
  }
  agnt->action = 0;
  agnt->flags &= ~AF_TURN_UNDEAD;
  if (agnt->target == NO_TARGET) {
    return 0;
  }
  target = &Agnts[agnt->target];
  rank = target->gdata->rank;
  if (!rank) {
    return 0;
  }
  if (manage_rollDice(2, 6) < fight_turnUndeadTarget(target->gdata->rank, agnt->entity->level)) {
    uiNotify(stsprintf(text, "%s fails to turn.",
                       sprite_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    agnt_resetRecord(agnt);
    return 1;
  }
  levels = fight_rollTurnedLevels(target->gdata->rank, agnt->entity->level);
  destroy = fight_canDestroyUndead(target->gdata->rank, agnt->entity->level);
  turned = 0;
  for (i = 0; i < AgntCount && levels != 0; i++) {
    /* an enemy undead, not turned or fighting yet, of the target's rank or lower (and,
       after the first, of no more levels than are left) */
    if (Agnts[i].gdata->rank != 0 && Agnts[i].faction != agnt->faction &&
        (Agnts[i].flags & AF_TURNED) == 0 && !Agnts[i].combatState &&
        (!turned || Agnts[i].entity->level <= levels) && Agnts[i].gdata->rank <= rank) {
      if (Agnts[i].flags & AF_INACTIVE) {
        units = 1;
      } else {
        units = Agnts[i].entity->troops;
      }
      while (units != 0 && levels != 0) {
        if (destroy) {
          fight_defeatAgent(agnt, &Agnts[i]);
        } else {
          fight_killAgent(&Agnts[i]);
          Agnts[i].dirX = 0;
          Agnts[i].dirY = 0;
          Agnts[i].flags |= AF_TURNED;
          Agnts[i].combatState = COMBAT_HIT;
          Agnts[i].actionFrame = 0;
          Agnts[i].timer = 5;
          agnt_resetRecord(&Agnts[i]);
        }
        turned++;
        if (Agnts[i].entity->level <= levels) {
          levels -= Agnts[i].entity->level;
        } else {
          levels = 0;
        }
        units--;
      }
    }
  }
  if (!turned) {
    uiNotify(stsprintf(text, "%s cannot turn.",
                       sprite_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
  } else {
    if (destroy) {
      uiNotify(stsprintf(text, "%s destroys %d undead.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, name)), turned),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s turns %d undead.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, name)), turned),
               GSavedBlitSeg);
    }
    play_sfxU(SFX_CLERIC, 0, audio_panFromX(&agnt->x));
  }
  agnt_resetRecord(agnt);
  return 1;
}


/* 6a8f:0fc1 */

/* Debug: change the type of the building in the viewed square by `delta`. */
void fight_debugCycleBuilding(char delta)
{
  char text[80];
  uint8_t type;
  int16_t unit;

  unit = GUnitGrid[GViewMapX - 1][GViewMapY];
  if (unit >= FIRST_BUILDING_UNIT) {
    type = GUnits[unit].bldType;
    type += delta;
    if (type >= BUILDING_TYPES) {
      type = 0;
    }
    GUnits[unit].bldType = type;
    constr_flushDirtyRects();
    say(stsprintf(text, "Building %d %s.", type, BuildingTypes[type].name));
  }
}


/* 6a8f:108a */

/* Debug: change the kind of every entity in the viewed square to the next one. */
void dbgCycleEntityKind(void)
{
  char text[80];
  uint16_t i;

  for (i = 0; i < EntityCount; i++) {
    if ((int16_t)GViewMapX - 2 <= (uint16_t)Entities[i].x &&
        (int16_t)GViewMapX + 1 >= (uint16_t)Entities[i].x &&
        Entities[i].y == GViewMapY) {
      Entities[i].gindex++;
      if (Entities[i].gindex >= AGENT_KINDS) {
        Entities[i].gindex = 0;
      }
      say(stsprintf(text, "Enemy %s.", AgntGs[Entities[i].gindex].name));
    }
  }
  TextBlitFlag = 0;
  AgntFlag1 = 0;
  fight_redrawGameScreen(1);
}


/* 6a8f:11d2 */

/* Redraw the whole game screen: the map (or the arena), the side panel and the toolbar. */
void fight_redrawGameScreen(char playSound)
{
  int16_t row;

  draw_freeRingBuffers();
  stop_audio();
  if (playSound && CFG_Sfx != '1' && CFG_Sfx != '4') {
    play_sfx(SFX_THUD2, 0);
  }
  unit_markVisibility();
  GOngoingBattle = GBattleMode;
  if (!GOngoingBattle) {
    if (!draw_textArena()) {
      GOngoingBattle = 1;
    }
  }
  ui_drawButtons();
  gfxInitRand();
  SET_GAME_STATE(9);
  resetTextBlitCycle();
  SET_GAME_STATE(10);
  agnt_clear();
  SET_GAME_STATE(11);
  constr_drawBuildScreen();
  SET_GAME_STATE(12);
  attact_findSquareRecord();
  SET_GAME_STATE(13);
  TextBlitDstSeg = VGA_SEG;
  if (!GameRunning) {
    for (row = 0; row <= MENU_ROWS - 1; row++) {
      draw_menuRowPanel(row);
      draw_menuRowBar(row, VGA_SEG);
    }
    SET_GAME_STATE(14);
  }
  SET_GAME_STATE(15);
  leader_showLeaderView();
  SET_GAME_STATE(16);
  fight_initIndexPerms();
  SET_GAME_STATE(17);
  if (!trianglesShown) {
    fight_removeIndexPerm(8);
  }
  SET_GAME_STATE(18);
  SET_GAME_STATE(19);
  draw_toolbarLabels();
  SET_GAME_STATE(20);
  if (GPaused && !GOngoingBattle) {
    update_pause_button();
  }
}


/* 6a8f:1520 */

/* Redraw the side panel and the leader view, and restore the saved menu row. */
void fight_enterLeaderView(void)
{
  int16_t row;

  gfxInitRand();
  resetTextBlitCycle();
  agnt_clear();
  attact_findSquareRecord();
  TextBlitDstSeg = VGA_SEG;
  for (row = 0; row <= MENU_ROWS - 1; row++) {
    draw_menuRowPanel(row);
    draw_menuRowBar(row, VGA_SEG);
  }
  leader_showLeaderView();
  fight_initIndexPerms();
  if (!trianglesShown) {
    fight_removeIndexPerm(8);
  }
  GMenuItem = savedMenuItem;
  draw_toolbarLabels();
}


/* 6a8f:15a0 */

/* Scroll the map view one step in direction `dir` (0 up, 1 right, 2 down, 3 left): with
   `coarse` by eight rows or sixteen columns when there is room, else by one row or four
   columns.  A step that would leave the map does nothing; otherwise the screen is redrawn. */
void fight_scrollBackdrop(uint8_t dir, uint8_t coarse)
{
  blitLoadRleGfx(FAR_T_AS(stg_t, FontHandle), MK_FP(VGA_SEG, 0xC31D));
  if (coarse) {
    switch (dir) {
    case DIR_NORTH:
      if ((int16_t)GViewMapY <= 8) {
        break;
      }
      bigcompFrame = BIGCOMP_NORTH;
      draw_toolbarLabels();
      attact_refreshAgentState();
      GViewMapY -= 8;
      dir = DIR_NONE;
      break;
    case DIR_EAST:
      if ((int16_t)(GViewMapX + 0x11) >= MAP_COLS) {
        break;
      }
      bigcompFrame = BIGCOMP_EAST;
      draw_toolbarLabels();
      attact_refreshAgentState();
      GViewMapX += 0x10;
      dir = DIR_NONE;
      break;
    case DIR_SOUTH:
      if ((int16_t)(GViewMapY + 8) > MAP_ROWS - 1) {
        break;
      }
      bigcompFrame = BIGCOMP_SOUTH;
      draw_toolbarLabels();
      attact_refreshAgentState();
      GViewMapY += 8;
      dir = DIR_NONE;
      break;
    case DIR_WEST:
      if ((int16_t)GViewMapX - 0x11 >= 0) {
        bigcompFrame = BIGCOMP_WEST;
        draw_toolbarLabels();
        attact_refreshAgentState();
        GViewMapX -= 0x10;
        dir = DIR_NONE;
      }
      break;
    }
  }
  switch (dir) {
  case DIR_NORTH:
    if ((int16_t)GViewMapY <= 0) {
      return;
    }
    bigcompFrame = BIGCOMP_NORTH;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GViewMapY--;
    break;
  case DIR_EAST:
    if ((int16_t)(GViewMapX + 5) >= MAP_COLS) {
      return;
    }
    bigcompFrame = BIGCOMP_EAST;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GViewMapX += 4;
    break;
  case DIR_SOUTH:
    if ((int16_t)(GViewMapY + 1) > MAP_ROWS - 1) {
      return;
    }
    bigcompFrame = BIGCOMP_SOUTH;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GViewMapY++;
    break;
  case DIR_WEST:
    if ((int16_t)GViewMapX - 6 < 0) {
      return;
    }
    bigcompFrame = BIGCOMP_WEST;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GViewMapX -= 4;
    break;
  default:
    break;
  }
  if (TextBlitFlag) {
    say("");
  }
  TextBlitFlag = 0;
  AgntFlag1 = 0;
  SET_GAME_STATE(0x33);
  fight_redrawGameScreen(1);
  SET_GAME_STATE(0x35);
}


/* 6a8f:1847 */

/* Switch between the map and the arena view.  When the arena cannot be shown, say so and
   stay in the arena mode flag. */
void fight_toggleBattleMode(void)
{
  GBattleMode = !GBattleMode;
  GOngoingBattle = GBattleMode;
  ui_flashArenaButton();
  if (!draw_textArena()) {
    GOngoingBattle = 1;
    say("You cannot see the terrain here.");
    stop_audio();
  } else {
    agnt_clear();
    constr_drawBuildScreen();
    if (GOngoingBattle) {
      stop_audio();
    }
    update_pause_button();
  }
}


/* 6a8f:18c6 */

/* Leave the in-game menu: restore the menu row and mode, redraw the screen and move the
   menu cursor off empty rows. */
void fight_closeMenu(void)
{
  draw_flushCrossBlit();
  GMenuItem = savedMenuItem;
  MenuMode = MenuModeSaved;
  fight_redrawGameScreen(0);
  if (GMenuItem > MENU_NONE) {
    GMenuItem = MENU_NONE;
  }
  while (GMenuItem != MENU_NONE && MenuItemEnabled[GMenuItem] == NO_SLOT) {
    if (GMenuItem != 0) {
      GMenuItem--;
    } else {
      GMenuItem = MENU_NONE;
    }
  }
  if (!GameRunning) {
    draw_toolbarLabels();
  }
  draw_textTalkwin9Lbm();
  GDailyTimeCounter = BIOS_TICKS;
}


/* 6a8f:199c */

/* The in-game menu (Esc). */
void uiMainMenu(void)
{
  draw_freeRingBuffers();
  stop_audio();
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  blitLoadRleGfx(CUT(nwpanel1Cut2Ofs), MK_FP(VGA_SEG, 0xE249));
  blitLoadRleGfx(CUT(trianglsCut6Ofs), MK_FP(VGA_SEG, 0xE249));
  uiMainMenuLoop();
  blitLoadRleGfx(CUT(nwpanel1Cut2Ofs), MK_FP(VGA_SEG, 0xE249));
  blitLoadRleGfx(CUT(trianglsCut5Ofs), MK_FP(VGA_SEG, 0xE249));
  fight_closeMenu();
}


/* The initial contents of the four index permutation tables. */
static uint8_t IndexPermDInit[12] = { 1, 2, 3, 3, 0, 5, 4, 7, 7, 8, 9, 0 };
static uint8_t IndexPermCInit[12] = { 4, 0, 1, 2, 6, 4, 6, 8, 9, 10, 10, 6 };
static uint8_t IndexPermBInit[12] = { 9, 8, 8, 7, 11, 7, 10, 7, 8, 9, 10, 10 };
static uint8_t IndexPermAInit[12] = { 0, 1, 2, 3, 4, 3, 6, 3, 2, 0, 6, 4 };


/* 6a8f:1a4c */

void fight_initIndexPerms(void)
{
  memcpy(IndexPermD, IndexPermDInit, sizeof(IndexPermDInit));
  memcpy(IndexPermC, IndexPermCInit, sizeof(IndexPermCInit));
  memcpy(IndexPermB, IndexPermBInit, sizeof(IndexPermBInit));
  memcpy(IndexPermA, IndexPermAInit, sizeof(IndexPermAInit));
}


/* 6a8f:1aa1 */

/* Make every entry of the four permutation tables that leads to `removed` lead where
   `removed` itself leads (or stay put if that is `removed` again). */
void fight_removeIndexPerm(int16_t removed)
{
  int16_t i;

  for (i = 0; i < 12; i++) {
    if (i == removed) continue;
    if (IndexPermD[i] == removed) {
      if (IndexPermD[removed] == removed) {
        IndexPermD[i] = (uint8_t)i;
      } else {
        IndexPermD[i] = IndexPermD[removed];
      }
    }
    if (IndexPermC[i] == removed) {
      if (IndexPermC[removed] == removed) {
        IndexPermC[i] = (uint8_t)i;
      } else {
        IndexPermC[i] = IndexPermC[removed];
      }
    }
    if (IndexPermB[i] == removed) {
      if (IndexPermB[removed] == removed) {
        IndexPermB[i] = (uint8_t)i;
      } else {
        IndexPermB[i] = IndexPermB[removed];
      }
    }
    if (IndexPermA[i] == removed) {
      if (IndexPermA[removed] == removed) {
        IndexPermA[i] = (uint8_t)i;
      } else {
        IndexPermA[i] = IndexPermA[removed];
      }
    }
  }
}


/* 6a8f:1be0 */

/* Redraw the bar of side-panel row `row` (hiding the mouse while drawing). */
void fight_redrawMenuRow(int16_t row)
{
  bool hideMouse;

  if (!MiceNeedsUpdate) {
    miceRestoreArea(&BlitRects[1]);
    hideMouse = 1;
  } else {
    hideMouse = 0;
  }
  TextBlitDstSeg = VGA_SEG;
  if (GMenuItem == row) {
    draw_updateRowBar(CurSquareRec.count[GMenuItem], VGA_SEG);
  }
  draw_menuRowBar(row, VGA_SEG);
  if (hideMouse) {
    miceBlitRect(&BlitRects[1]);
  }
}


/* 6a8f:1c74 */

/* `source` hits `victim` for `damage` points: paralysis and petrification attacks, the hit
   sound, and the end of the source's charm.  When the damage reaches the victim's strength
   the victim falls instead; returns whether it did. */
bool fight_applyDamage(agnt_t far *source, agnt_t far *victim, int16_t damage)
{
  bool fell;
  char text[120];
  char victimName[80];
  char sourceName[80];

  fell = 0;
  if (victim->flags & AF_ASLEEP) {
    damage = victim->strength;
  }
  if (victim->strength > damage) {
    victim->timer = 6;
    victim->combatState = COMBAT_HIT;
    victim->actionFrame = 0;
    agnt_resetRecord(victim);
    if (!victim->animVariant && (victim->flags & AF_PARALYZED) == 0 &&
        (source->gdata->flags & GF_PARALYZES) != 0) {
      uiNotify(stsprintf(text, "%s is paralyzed by %s.",
                         sprite_copyTextCapitalized(agnt_statusText(victim, victimName)),
                         agnt_statusText(source, sourceName)),
               GSavedBlitSeg);
      play_sfxU(SFX_ZOUND006, 0, audio_panFromX(&victim->x));
      fight_killAgent(victim);
      victim->flags |= AF_PARALYZED;
      attact_drawAverageBar();
      return fell;
    }
    if (!victim->animVariant && (victim->flags & AF_STONED) == 0 &&
        (source->gdata->flags3 & G3_STONES) != 0 && !spells_savingThrow(victim, 2)) {
      uiNotify(stsprintf(text, "%s is stoned by %s.",
                         sprite_copyTextCapitalized(agnt_statusText(victim, victimName)),
                         agnt_statusText(source, sourceName)),
               GSavedBlitSeg);
      victim->flags |= AF_STONED;
      play_sfxU(SFX_MAGIC, 0, audio_panFromX(&victim->x));
      fight_killAgent(victim);
      attact_drawAverageBar();
      return fell;
    }
    victim->strength -= damage;
    if ((source->gdata->flags & GF_UNDEAD_SOUND) && (victim->gdata->flags & GF_UNDEAD_SOUND)) {
      play_sfxU(randBelow(2) + SFX_CLANK, 0, audio_panFromX(&victim->x));
    } else if (source->gdata->hitSound != 0) {
      if (source->gdata->hitSound == SFX_SWORD4) {
        if (!randBelow(2)) {
          play_sfx(SFX_SWORD4, 0);
        } else {
          play_sfx(SFX_SWORD5, 0);
        }
      } else if (source->gdata->hitSound != 3) {
        play_sfx(source->gdata->hitSound, 0);
      } else {
        play_sfxU(randBelow(2) + SFX_CLANK, 0, audio_panFromX(&victim->x));
      }
    } else {
      play_sfxU(randBelow(2) + SFX_HIT1, 0, audio_panFromX(&victim->x));
    }
    if (source->flags & AF_CHARMED) {
      source->flags &= ~AF_CHARMED;
      uiNotify(stsprintf(text, "%s is no longer charmed.",
                         sprite_copyTextCapitalized(agnt_statusText(victim, victimName))),
               GSavedBlitSeg);
      source->faction = source->gdata->ai;
      fight_advanceAnimFrame(source);
      attact_drawAverageBar();
    }
  } else {
    if (victim->gdata->actSound != 0xFF) {
      play_sfxU(victim->gdata->actSound, 0, audio_panFromX(&victim->x));
    } else {
      play_sfxU(SFX_ZOUND001, 0, audio_panFromX(&victim->x));
    }
    fight_defeatAgent(source, victim);
    fell = 1;
  }
  attact_drawAverageBar();
  return fell;
}


/* 6a8f:2084 */

/* Healer `caster` casts the cure spell of its level on agent `targetIndex`. */
void fight_castCureSpell(agnt_t far *caster, int16_t targetIndex)
{
  uint8_t spell;
  int16_t healed;
  uint8_t oldStrength;
  agnt_t far *target;
  char far *spellNames[4] = {
    "cure light wounds", "cure serious wounds", "cure critical wounds", "cure all"
  };
  char text[120];
  char casterName[80];
  char targetName[80];

  target = &Agnts[targetIndex];
  if (target->flags & AF_NO_HEAL) {
    return;
  }
  caster->flags &= ~AF_HEALER;
  if (caster->entity->level < 8) {
    spell = 0;
  } else if (caster->entity->level < 10) {
    spell = 1;
  } else if (caster->entity->level < 12) {
    spell = 2;
  } else {
    spell = 3;
  }
  switch (spell) {
  case 0:
    healed = manage_rollDice(1, 6) + 1;
    break;
  case 1:
    healed = manage_rollDice(2, 6) + 2;
    break;
  case 2:
    healed = manage_rollDice(3, 6) + 3;
    break;
  case 3:
    healed = (target->strengthMax - target->strength) - manage_rollDice(1, 6);
    if (healed < 6) {
      healed = manage_rollDice(3, 6) + 3;
      spell = 2;
    }
    break;
  }
  oldStrength = target->strength;
  target->strength += healed;
  if (target->strength > target->strengthMax) {
    target->strength = target->strengthMax;
  }
  if (target->strength == oldStrength) {
    return;
  }
  play_sfxU(SFX_CLERIC, 0, audio_panFromX(&caster->x));
  uiNotify(stsprintf(text, "%s casts %s on %s to heal %d hitpoint%s for a total of %d hitpoint%s.",
                     sprite_copyTextCapitalized(agnt_statusText(caster, casterName)),
                     spellNames[spell], agnt_statusText(target, targetName),
                     target->strength - oldStrength,
                     fight_pluralSuffix(target->strength - oldStrength),
                     target->strength, fight_pluralSuffix(target->strength)),
           GSavedBlitSeg);
}


/* 6a8f:22cb */

/* Agent `agnt` strikes agent `targetIndex`: a pending turn-undead attempt, a cure spell or a
   missile come first; otherwise the damage roll, the target's immunities, and the poison,
   disease and level-drain attacks of the striker's kind. */
void fight_specialAttack(agnt_t far *agnt, int16_t targetIndex)
{
  bool fell;
  agnt_t far *target;
  char text[120];
  char targetName[80];
  char agntName[80];
  int16_t damage;

  if (fight_turnUndead(agnt)) {
    return;
  }
  if (targetIndex < 0 || targetIndex >= AgntCount) {
    return;
  }
  target = &Agnts[targetIndex];
  if (!target->animVariant) {
    target->dirX = 0;
    target->dirY = 0;
  }
  if (agnt->flags & AF_HEALER) {
    fight_castCureSpell(agnt, targetIndex);
    return;
  }
  if (agnt->variant != 0) {
    spells_applySpellEffect(agnt, targetIndex);
    return;
  }
  if (agnt->attack == ATK_BREATH && (agnt->gdata->flags2 & G2_BREATH)) {
    damage = agnt->strength;
    if (spells_resistsBreath(target)) {
      damage >>= 1;
    }
  } else {
    damage = manage_rollDice(agnt->gdata->dmgDice, agnt->gdata->dmgSides) + agnt->gdata->dmgBonus +
             agnt_weaponBonus(agnt);
  }
  if (damage != 0 && (agnt->gdata->flags3 & G3_STRENGTH_BONUS)) {
    damage += agnt_abilityModifier(agnt->entity->party, 0);
    if (damage < 1) {
      damage = 1;
    }
  }
  if ((target->gdata->flags2 & G2_MAGIC_WEAPONS) && agnt_weaponBonus(agnt) <= 0) {
    uiNotify(stsprintf(text, "%s takes no damage from non-magical weapons.",
                       sprite_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(SFX_FOOTS, 0, audio_panFromX(&target->x));
    return;
  }
  if ((target->gdata->flags3 & G3_PLUS2_WEAPONS) && agnt_weaponBonus(agnt) <= 1) {
    uiNotify(stsprintf(text, "%s takes no damage from less than +2 weapons.",
                       sprite_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(SFX_FOOTS, 0, audio_panFromX(&target->x));
    return;
  }
  if ((target->gdata->flags2 & G2_NO_MISSILES) && agnt->attack == ATK_MISSILE) {
    uiNotify(stsprintf(text, "%s takes no damage from missile attacks.",
                       sprite_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(SFX_FOOTS, 0, audio_panFromX(&target->x));
    return;
  }
  fell = fight_applyDamage(agnt, target, damage);
  if (!fell && !agnt->attack /* ATK_MELEE */ && (agnt->gdata->flags2 & G2_POISONS) &&
      !spells_savingThrow(target, 0)) {
    uiNotify(stsprintf(text, "%s poisons %s.",
                       sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                       agnt_statusText(target, agntName)),
             GSavedBlitSeg);
    play_sfxU(SFX_POISON, 0, audio_panFromX(&agnt->x));
    fight_defeatAgent(agnt, target);
    fell = 1;
  }
  if (!fell && (agnt->gdata->flags2 & G2_DIES_OUTRIGHT) &&
      !spells_savingThrow(target, 0) && (target->entity->status & 1) == 0) {
    uiNotify(stsprintf(text, "%s infects %s with blast spore disease.",
                       sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                       agnt_statusText(target, agntName)),
             GSavedBlitSeg);
    play_sfxU(SFX_ZOUND005, 0, audio_panFromX(&target->x));
    target->entity->status |= 1;
  }
  if (!fell && (agnt->gdata->flags2 & G2_DRAINS_LEVEL) &&
      !randBelow(agnt->entity->troops)) {
    if (spells_energyDrain(agnt, target, 1)) {
      uiNotify(stsprintf(text, "%s drains a level from %s.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s drains all energy from %s.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    }
  }
  if (!fell && (agnt->gdata->flags2 & G2_DRAINS_TWO) &&
      !randBelow(agnt->entity->troops)) {
    if (spells_energyDrain(agnt, target, 2)) {
      uiNotify(stsprintf(text, "%s drains two levels from %s.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s drains all energy from %s.",
                         sprite_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    }
  }
}


/* 6a8f:297d */

/* Agent `agnt` strikes agent `targetIndex`, then moves on to its next animation frame. */
void fight_resolveSpecialAttack(agnt_t far *agnt, int16_t targetIndex)
{
  fight_specialAttack(agnt, targetIndex);
  agnt_advanceAnimFrame(agnt);
}


/* 6a8f:29a0 */

/* Debug: every computer-side agent in the arena falls. */
void fight_debugDefeatEnemies(void)
{
  int16_t i;

  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].faction != SIDE_PLAYER) {
      fight_defeatAgent(NULL, &Agnts[i]);
    }
  }
}


/* 6a8f:29ea */

/* The experience one unit of entity `e` is worth: by level for classed kinds, else the
   kind's own value. */
uint32_t fight_xpValue(entity_t far *e)
{
  uint16_t byLevel[22] = {
    5, 10, 20, 35, 75, 175, 275, 450, 650, 900, 1000,
    1100, 1250, 1350, 1500, 1650, 1850, 2000, 2125, 2250, 2375, 2500
  };
  uint8_t gindex;
  uint8_t level;

  gindex = e->gindex;
  if (GEN_CLASS(&AgntGs[gindex]) == NO_CLASS) {
    return GEN_XP_VALUE(&AgntGs[gindex]);
  }
  level = e->level;
  if (level <= 21) {
    return byLevel[level];
  }
  return (int16_t)(level * 250 - 2750);
}
