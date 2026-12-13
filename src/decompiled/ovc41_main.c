/*
 * ovc41_main.c - arena combat resolution (damage, special attacks, turning undead, healing,
 * experience), the arena agent list, the main screen redraw and the in-game menu entry/exit,
 * plus a few debug cheats.
 * original: 6a8f:0000 - 6a8f:2a73 (37 functions)
 *
 * An arena agent (Agnts[], agnt_t) stands for one unit of an entity (Entities[], entity_t);
 * agnt->entity points at that entity, whose `base` is laid out like an agent record but
 * holds the group's own data (see the ENT_* macros).
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define NO_CLASS            0xFF
#define NO_TARGET           0xFF
#define NO_SLOT             0xFF        /* MenuItemEnabled[]: the menu slot is empty */
#define FIRST_BUILDING_UNIT 0xF8        /* GUnits[] below this are not buildings */
#define BUILDING_TYPES      0xF8
#define AGENT_KINDS         42
#define ARENA_MAX_X         0xD2
#define MENU_ROWS           5
#define MENU_NONE           5           /* GMenuItem: no row selected */
#define MAP_COLS            0x94        /* GfxRndSeed (view column) range */
#define MAP_ROWS            0x3A        /* GfxRndSeed2 (view row) range */

/* agnt_t.flags */
#define AF_TURN_UNDEAD      0x0002      /* a turn-undead attempt is pending */
#define AF_TURNED           0x0004      /* turned (fleeing) undead */
#define AF_HEALER           0x0008      /* the next strike casts a cure spell */
#define AF_CHARMED          0x0020
#define AF_FIXED_STRENGTH   0x0080      /* any hit takes all of its strength */
#define AF_PARALYZED        0x0200
#define AF_STONED           0x0800
#define AF_NO_LOSS          0x0AE4      /* the entity does not lose a unit when this agent falls */
#define AF_NO_HEAL          (AF_CHARMED | AF_STONED)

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

/* agnt_t.gindex values tested here */
#define KIND_FIGHTER        0
#define KIND_ARCHER         2
#define KIND_DRAGON         4

#define SFX_HEAL            0x3B

/* Entity fields that the agnt_t layout does not name. */
#define ENT_UNITS(e)        ((e)->base.animFrame)               /* +0x0e: units left */
#define ENT_PARTY(e)        AGNT_FIELD(&(e)->base, entity, 3)   /* +0x1a: owning leader */
#define ENT_DISEASED(e)     AGNT_WORD(&(e)->base, frames, 1)    /* +0x14: bit 0 = blast spores */
#define ENT_EXP(e)          (*(unsigned long far *)&(e)->health) /* +0x10: experience */
#define ENT_HP(e)           AGNT_FIELD(e, state, 1)             /* +0x31 */
#define ENT_HP_MAX(e)       AGNT_FIELD(e, flags32, 0)           /* +0x32 */

/* Generic agent record bytes that agntG_t names shortName[]. */
#define GEN_CLASS(g)        ((uint8_t)(g)->shortName[3])        /* +0x46: NO_CLASS if none */
#define GEN_XP_VALUE(g)     (*(uint16_t far *)&(g)->shortName[5]) /* +0x48 */

/* An arena agent's facing: +0x0f, 0 = facing right. */
#define AGNT_FACES_LEFT(a)  ((signed char)(a)->level)

/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS        ((uint32_t (far *)[37])expThresholds)
#define CUT(ofsWord)        (*(stg_t far * far *)&(ofsWord))
#define BIOS_TICKS          (**(unsigned long far * far *)&BDA_DailyTimeCounter)

/* GUnitDescriptions: four 7-entry tables of class names. */
#define CLASS_PLURAL        7           /* "fighters", "mages", ... */
#define CLASS_SINGULAR      14          /* "fighter", "mage", ... */

#define SET_GAME_STATE(n) \
  GGameState = (n); \
  if (DebugVerbose) { \
    printf("%d \r", GGameState); \
  }


/* 6a8f:0000 */

char far *ovc41_pluralSuffix(int count)
{
  return count == 1 ? "" : "s";
}


/* 6a8f:0017 */

/* An identical copy of ovc41_pluralSuffix that nothing calls. */
char far *ovc41_pluralSuffixCopy(int count)
{
  return count == 1 ? "" : "s";
}


/* 6a8f:002e */

/* Raise entity `e` one level once its experience has reached the next threshold of its class
   (and roll the hit points the level adds).  A threshold of 0 (beyond the table) pins the
   experience just above the previous one. */
void ovc41_checkLevelUp(agnt_t far *e)
{
  agntG_t far *g;
  uint8_t cls;
  uint8_t hp;

  g = &AgntGs[e->gindex];
  cls = GEN_CLASS(g);
  if (cls == NO_CLASS) {
    cls = 0;
  }
  if (EXP_BY_CLASS[cls][e->level] == 0) {
    ENT_EXP(e) = EXP_BY_CLASS[cls][e->level - 1] + 1;
  } else if (EXP_BY_CLASS[cls][e->level] <= ENT_EXP(e)) {
    ENT_EXP(e) = EXP_BY_CLASS[cls][e->level] + 1;
    e->level++;
    hp = ovc15_rollLevelHitPoints(e);
    ENT_HP(e) += hp;
    ENT_HP_MAX(e) += hp;
  }
}


/* 6a8f:016b */

/* Credit entity `killer` (if it has a class) with the experience for `count` units of entity
   `victim`. */
void ovc41_awardKillXp(agnt_t far *victim, uint8_t count, agnt_t far *killer)
{
  uint8_t gindex;

  if (!count) {
    return;
  }
  gindex = killer->gindex;
  if (GEN_CLASS(&AgntGs[gindex]) != NO_CLASS) {
    ENT_EXP(killer) += ovc15_applyXpBonus(killer, ovc41_xpValue(victim) * (unsigned)count);
    ovc41_checkLevelUp(killer);
  }
}


/* 6a8f:01e7 */

/* The agent's entity loses one unit. */
void ovc41_markAgentDead(agnt_t far *agnt)
{
  if (DebugVerbose) {
    printf("kill 4\r");
  }
  if (ENT_UNITS(agnt->entity) != 0) {
    ENT_UNITS(agnt->entity)--;
  }
  AgentsChanged = 1;
}


/* 6a8f:0229 */

/* The agent's entity loses one unit, unless the agent is one that does not count. */
void ovc41_killAgent(agnt_t far *agnt)
{
  if ((agnt->flags & AF_NO_LOSS) == 0) {
    ovc41_markAgentDead(agnt);
  }
}


/* 6a8f:0246 */

/* The agent's entity regains one unit. */
void ovc41_advanceAnimFrame(agnt_t far *agnt)
{
  ENT_UNITS(agnt->entity)++;
}


/* 6a8f:0256 */

/* Remove arena agent `index`, renumbering the targets of the others.  With `notify`, when it
   was the last agent of its entity and that entity stands in the viewed square, the entity
   walks on. */
void ovc41_removeAgent(int index, int notify)
{
  bool sharedOwner;
  entity_t far *ent;
  int owner;
  int i;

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
  if (notify != 0 && !sharedOwner && ent->base.y == GfxRndSeed2 &&
      (int)GfxRndSeed - 2 <= (unsigned)ent->base.x && (int)GfxRndSeed - 2 <= (unsigned)ent->base.x) {
    ent->base.destX = ent->base.targetX;
    ent->base.destY = ent->base.targetY;
    attact_stepRandomDir(&ent->base, ent->base.target);
  }
}


/* 6a8f:0422 */

/* The class name of the leader in menu slot `slot`: singular for a count of 1, else plural. */
char far *ovc41_slotClassName(uint8_t slot, int count)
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

char far *ovc41_isAre(int count)
{
  return count != 1 ? "are" : "is";
}


/* 6a8f:04c0 */

/* Show the arena summary of the leader in menu slot `slot` in the text line. */
void ovc41_unitStatusText(uint8_t slot)
{
  uint8_t building;
  uint8_t training;
  uint8_t recruiting;
  char text[120];
  int count;
  unsigned i;

  if (MenuItemEnabled[slot] != NO_SLOT) {
    count = 0;
    for (i = 0; i < AgntCount; i++) {
      if (MenuItemEnabled[slot] == ENT_PARTY(Agnts[i].entity)) {
        count++;
      }
    }
    attact_cursorWeights(slot, &building, &training, &recruiting);
    drawTextAt(stsprintf(text,
                         "The %d unit%s loyal to %s %s %d%% recruiting, %d%% training, and %d%% building.",
                         count, ovc41_pluralSuffix(count),
                         GLeaderSheets[MenuItemEnabled[slot]]->nameText, ovc41_isAre(count),
                         recruiting, training, building),
               VGA_SEG);
  }
}


/* 6a8f:05ad */

/* Debug: draw the two arena occupancy grids at the bottom of the screen. */
void ovc41_debugDumpGrids(void)
{
  int row;
  int col;

  if (DebugVerbose) {
    for (row = 0; row < 10; row++) {
      for (col = 0; col < 0x69; col++) {
        ((char far *)MK_FP(VGA_SEG, row * 320))[col - 0x1280] = AgntArrayA[row][col] + '@';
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
bool ovc41_defeatAgent(agnt_t far *attacker, agnt_t far *victim)
{
  if (victim->combatState == COMBAT_FALLEN) {
    return 0;
  }
  if (attacker != NULL && attacker->gdata->ai == attacker->faction) {
    ovc41_awardKillXp(&victim->entity->base, 1, &attacker->entity->base);
  }
  if (!ENT_UNITS(victim->entity) || ENT_UNITS(victim->entity) % 16 == 1 ||
      (victim->flags & AF_NO_LOSS) != 0 || (victim->gdata->flags2 & G2_DIES_OUTRIGHT) != 0) {
    victim->strength = 0;
    victim->timer = 10;
    victim->combatState = COMBAT_FALLEN;
    victim->targetY = 0;
  } else {
    victim->strength = victim->gdata->strength;
    victim->timer = 6;
    victim->combatState = COMBAT_HIT;
    victim->targetY = 0;
  }
  agnt_resetRecord(victim);
  ovc25_attackingNotice(ENT_PARTY(&Entities[victim->owner]));
  if ((victim->flags & AF_NO_LOSS) == 0) {
    ovc41_markAgentDead(victim);
    return 1;
  }
  return 0;
}


/* 6a8f:076f */

/* Debug: turn the first agent that is not stone yet to stone. */
void ovc41_debugStoneAgent(void)
{
  int i;

  if (!AgntFlag1) {
    return;
  }
  for (i = 0; i < AgntCount; i++) {
    if ((Agnts[i].flags & AF_STONED) == 0) {
      ovc41_killAgent(&Agnts[i]);
      Agnts[i].flags |= AF_STONED;
      play_sfxU(0x1B, 0, audio_panFromX(&Agnts[i].x));
      attact_markCursorEntities();
      return;
    }
  }
}


/* 6a8f:0807 */

/* Agent `index`, if its kind explodes, deals 6d6 to every other agent within 50 columns
   (half on a successful save). */
void ovc41_blastNearbyAgents(int index)
{
  agnt_t far *agnt;
  int i;
  int damage;

  agnt = &Agnts[index];
  if (agnt->gdata->flags2 & G2_DIES_OUTRIGHT) {
    for (i = 0; i < AgntCount; i++) {
      if (i != index && abs(agnt->x - Agnts[i].x) < 50) {
        damage = manage_rollDice(6, 6);
        if (ovc27_rollToHitEntity(&Agnts[i], 1)) {
          damage >>= 1;
        }
        ovc41_applyDamage(agnt, &Agnts[i], damage);
      }
    }
  }
}


/* 6a8f:08c2 */

/* Place the target of agent `index` in front of it, at a distance that shrinks with the
   number of exchanges (targetY), clamped to the arena. */
void ovc41_placeTargetOf(int index)
{
  int distance[4] = { 0x36, 0x27, 0x1D, 0x10 };
  int step;
  int target;

  target = Agnts[index].target;
  step = Agnts[index].targetY;
  if (step >= 3) {
    step = 3;
  }
  if (!AGNT_FACES_LEFT(&Agnts[index])) {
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
  AGNT_FIELD(&Agnts[target], targetX, 1) = 0;
  AGNT_FIELD(&Agnts[target], targetX, 0) = 0;
}


/* 6a8f:0a45 */

/* The 2d6 roll a turner of `level` needs to turn undead of `rank`. */
uint8_t ovc41_turnUndeadTarget(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_compute14(level);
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
uint8_t ovc41_rollTurnedLevels(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_compute14(level);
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
bool ovc41_canDestroyUndead(uint8_t rank, uint8_t level)
{
  uint8_t base;

  base = agnt_compute14(level);
  if (rank + 4 <= base + 1) {
    return 1;
  }
  return 0;
}


/* 6a8f:0b39 */

/* Carry out the turn-undead attempt `agnt` has pending against its target's kind: every
   enemy undead of that rank or lower, up to the rolled number of levels, is turned or
   destroyed.  Returns 1 if the attempt was made (it takes the agent's turn). */
bool ovc41_turnUndead(agnt_t far *agnt)
{
  uint8_t units;
  bool destroy;
  uint8_t turned;
  uint8_t rank;
  agnt_t far *target;
  char text[80];
  char name[80];
  int i;
  int levels;

  if ((agnt->flags & AF_TURN_UNDEAD) == 0) {
    return 0;
  }
  agnt->health = 0;
  agnt->flags &= ~AF_TURN_UNDEAD;
  if (agnt->target == NO_TARGET) {
    return 0;
  }
  target = &Agnts[agnt->target];
  rank = target->gdata->rank;
  if (!rank) {
    return 0;
  }
  if (manage_rollDice(2, 6) < ovc41_turnUndeadTarget(target->gdata->rank, agnt->entity->base.level)) {
    uiNotify(stsprintf(text, "%s fails to turn.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
    agnt_resetRecord(agnt);
    return 1;
  }
  levels = ovc41_rollTurnedLevels(target->gdata->rank, agnt->entity->base.level);
  destroy = ovc41_canDestroyUndead(target->gdata->rank, agnt->entity->base.level);
  turned = 0;
  for (i = 0; i < AgntCount && levels != 0; i++) {
    /* an enemy undead, not turned or fighting yet, of the target's rank or lower (and,
       after the first, of no more levels than are left) */
    if (Agnts[i].gdata->rank != 0 && Agnts[i].faction != agnt->faction &&
        (Agnts[i].flags & AF_TURNED) == 0 && !Agnts[i].combatState &&
        (!turned || Agnts[i].entity->base.level <= levels) && Agnts[i].gdata->rank <= rank) {
      if (Agnts[i].flags & AF_NO_LOSS) {
        units = 1;
      } else {
        units = ENT_UNITS(Agnts[i].entity);
      }
      while (units != 0 && levels != 0) {
        if (destroy) {
          ovc41_defeatAgent(agnt, &Agnts[i]);
        } else {
          ovc41_killAgent(&Agnts[i]);
          AGNT_FIELD(&Agnts[i], targetX, 0) = 0;
          AGNT_FIELD(&Agnts[i], targetX, 1) = 0;
          Agnts[i].flags |= AF_TURNED;
          Agnts[i].combatState = COMBAT_HIT;
          Agnts[i].targetY = 0;
          Agnts[i].timer = 5;
          agnt_resetRecord(&Agnts[i]);
        }
        turned++;
        if (Agnts[i].entity->base.level <= levels) {
          levels -= Agnts[i].entity->base.level;
        } else {
          levels = 0;
        }
        units--;
      }
    }
  }
  if (!turned) {
    uiNotify(stsprintf(text, "%s cannot turn.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, name))),
             GSavedBlitSeg);
  } else {
    if (destroy) {
      uiNotify(stsprintf(text, "%s destroys %d undead.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, name)), turned),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s turns %d undead.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, name)), turned),
               GSavedBlitSeg);
    }
    play_sfxU(SFX_HEAL, 0, audio_panFromX(&agnt->x));
  }
  agnt_resetRecord(agnt);
  return 1;
}


/* 6a8f:0fc1 */

/* Debug: change the type of the building in the viewed square by `delta`. */
void ovc41_debugCycleBuilding(char delta)
{
  char text[80];
  uint8_t type;
  int unit;

  unit = (*(GUnitGrid + GfxRndSeed - 1))[GfxRndSeed2];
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
  unsigned i;

  for (i = 0; i < EntityCount; i++) {
    if ((int)GfxRndSeed - 2 <= (unsigned)Entities[i].base.x &&
        (int)GfxRndSeed + 1 >= (unsigned)Entities[i].base.x &&
        Entities[i].base.y == GfxRndSeed2) {
      Entities[i].base.gindex++;
      if (Entities[i].base.gindex >= AGENT_KINDS) {
        Entities[i].base.gindex = 0;
      }
      say(stsprintf(text, "Enemy %s.", AgntGs[Entities[i].base.gindex].name));
    }
  }
  TextBlitFlag = 0;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(1);
}


/* 6a8f:11d2 */

/* Redraw the whole game screen: the map (or the arena), the side panel and the toolbar. */
void ovc41_redrawGameScreen(char playSound)
{
  int row;

  draw_freeRingBuffers();
  stop_audio();
  if (playSound && CFG_Sfx != '1' && CFG_Sfx != '4') {
    play_sfx(6, 0);
  }
  unit_markVisibility();
  GOngoingBattle = GBattleMode;
  if (!GOngoingBattle) {
    if (!draw_textArena()) {
      GOngoingBattle = 1;
    }
  }
  ovc28_drawButtons();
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
  ovc18_showLeaderView();
  SET_GAME_STATE(16);
  ovc41_initIndexPerms();
  SET_GAME_STATE(17);
  if (!trianglesShown) {
    ovc41_removeIndexPerm(8);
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
void ovc41_enterLeaderView(void)
{
  int row;

  gfxInitRand();
  resetTextBlitCycle();
  agnt_clear();
  attact_findSquareRecord();
  TextBlitDstSeg = VGA_SEG;
  for (row = 0; row <= MENU_ROWS - 1; row++) {
    draw_menuRowPanel(row);
    draw_menuRowBar(row, VGA_SEG);
  }
  ovc18_showLeaderView();
  ovc41_initIndexPerms();
  if (!trianglesShown) {
    ovc41_removeIndexPerm(8);
  }
  GMenuItem = savedMenuItem;
  draw_toolbarLabels();
}


/* 6a8f:15a0 */

/* Scroll the map view one step in direction `dir` (0 up, 1 right, 2 down, 3 left): with
   `coarse` by eight rows or sixteen columns when there is room, else by one row or four
   columns.  A step that would leave the map does nothing; otherwise the screen is redrawn. */
void ovc41_scrollBackdrop(uint8_t dir, uint8_t coarse)
{
  blitLoadRleGfx(FAR_T_AS(stg_t, FontHandle), MK_FP(VGA_SEG, 0xC31D));
  if (coarse) {
    switch (dir) {
    case 0:
      if ((int)GfxRndSeed2 > 8) {
        bigcompFrame = 0;
        draw_toolbarLabels();
        attact_refreshAgentState();
        GfxRndSeed2 -= 8;
        dir = 0xFF;
      }
      break;
    case 1:
      if ((int)(GfxRndSeed + 0x11) < MAP_COLS) {
        bigcompFrame = 2;
        draw_toolbarLabels();
        attact_refreshAgentState();
        GfxRndSeed += 0x10;
        dir = 0xFF;
      }
      break;
    case 2:
      if ((int)(GfxRndSeed2 + 8) <= MAP_ROWS - 1) {
        bigcompFrame = 4;
        draw_toolbarLabels();
        attact_refreshAgentState();
        GfxRndSeed2 += 8;
        dir = 0xFF;
      }
      break;
    case 3:
      if ((int)GfxRndSeed - 0x11 >= 0) {
        bigcompFrame = 6;
        draw_toolbarLabels();
        attact_refreshAgentState();
        GfxRndSeed -= 0x10;
        dir = 0xFF;
      }
      break;
    }
  }
  switch (dir) {
  case 0:
    if ((int)GfxRndSeed2 <= 0) {
      return;
    }
    bigcompFrame = 0;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GfxRndSeed2--;
    break;
  case 1:
    if ((int)(GfxRndSeed + 5) >= MAP_COLS) {
      return;
    }
    bigcompFrame = 2;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GfxRndSeed += 4;
    break;
  case 2:
    if ((int)(GfxRndSeed2 + 1) > MAP_ROWS - 1) {
      return;
    }
    bigcompFrame = 4;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GfxRndSeed2++;
    break;
  case 3:
    if ((int)GfxRndSeed - 6 < 0) {
      return;
    }
    bigcompFrame = 6;
    draw_toolbarLabels();
    attact_refreshAgentState();
    GfxRndSeed -= 4;
    break;
  }
  if (TextBlitFlag) {
    say("");
  }
  TextBlitFlag = 0;
  AgntFlag1 = 0;
  SET_GAME_STATE(0x33);
  ovc41_redrawGameScreen(1);
  SET_GAME_STATE(0x35);
}


/* 6a8f:1847 */

/* Switch between the map and the arena view.  When the arena cannot be shown, say so and
   stay in the arena mode flag. */
void ovc41_toggleBattleMode(void)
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
void ovc41_closeMenu(void)
{
  draw_flushCrossBlit();
  GMenuItem = savedMenuItem;
  MenuMode = MenuModeSaved;
  ovc41_redrawGameScreen(0);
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
  ovc41_closeMenu();
}


/* The initial contents of the four index permutation tables. */
static uint8_t IndexPermDInit[12] = { 1, 2, 3, 3, 0, 5, 4, 7, 7, 8, 9, 0 };
static uint8_t IndexPermCInit[12] = { 4, 0, 1, 2, 6, 4, 6, 8, 9, 10, 10, 6 };
static uint8_t IndexPermBInit[12] = { 9, 8, 8, 7, 11, 7, 10, 7, 8, 9, 10, 10 };
static uint8_t IndexPermAInit[12] = { 0, 1, 2, 3, 4, 3, 6, 3, 2, 0, 6, 4 };


/* 6a8f:1a4c */

void ovc41_initIndexPerms(void)
{
  memcpy(IndexPermD, IndexPermDInit, sizeof(IndexPermDInit));
  memcpy(IndexPermC, IndexPermCInit, sizeof(IndexPermCInit));
  memcpy(IndexPermB, IndexPermBInit, sizeof(IndexPermBInit));
  memcpy(IndexPermA, IndexPermAInit, sizeof(IndexPermAInit));
}


/* 6a8f:1aa1 */

/* Make every entry of the four permutation tables that leads to `removed` lead where
   `removed` itself leads (or stay put if that is `removed` again). */
void ovc41_removeIndexPerm(int removed)
{
  int i;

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
void ovc41_redrawMenuRow(int row)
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
bool ovc41_applyDamage(agnt_t far *source, agnt_t far *victim, int damage)
{
  bool fell;
  char text[120];
  char victimName[80];
  char sourceName[80];

  fell = 0;
  if (victim->flags & AF_FIXED_STRENGTH) {
    damage = victim->strength;
  }
  if (victim->strength > damage) {
    victim->timer = 6;
    victim->combatState = COMBAT_HIT;
    victim->targetY = 0;
    agnt_resetRecord(victim);
    if (victim->animVariant == 0 && (victim->flags & AF_PARALYZED) == 0 &&
        (source->gdata->flags & GF_PARALYZES) != 0) {
      uiNotify(stsprintf(text, "%s is paralyzed by %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, victimName)),
                         agnt_statusText(source, sourceName)),
               GSavedBlitSeg);
      play_sfxU(3, 0, audio_panFromX(&victim->x));
      ovc41_killAgent(victim);
      victim->flags |= AF_PARALYZED;
      attact_drawAverageBar();
      return fell;
    }
    if (victim->animVariant == 0 && (victim->flags & AF_STONED) == 0 &&
        (source->gdata->flags3 & G3_STONES) != 0 && ovc27_rollToHitEntity(victim, 2) == 0) {
      uiNotify(stsprintf(text, "%s is stoned by %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, victimName)),
                         agnt_statusText(source, sourceName)),
               GSavedBlitSeg);
      victim->flags |= AF_STONED;
      play_sfxU(0x1B, 0, audio_panFromX(&victim->x));
      ovc41_killAgent(victim);
      attact_drawAverageBar();
      return fell;
    }
    victim->strength -= damage;
    if ((source->gdata->flags & GF_UNDEAD_SOUND) && (victim->gdata->flags & GF_UNDEAD_SOUND)) {
      play_sfxU(randBelow(2) + 0x14, 0, audio_panFromX(&victim->x));
    } else if (source->gdata->hitSound != 0) {
      if (source->gdata->hitSound == 0x15) {
        if (randBelow(2) == 0) {
          play_sfx(0x15, 0);
        } else {
          play_sfx(0x47, 0);
        }
      } else if (source->gdata->hitSound != 3) {
        play_sfx(source->gdata->hitSound, 0);
      } else {
        play_sfxU(randBelow(2) + 0x14, 0, audio_panFromX(&victim->x));
      }
    } else {
      play_sfxU(randBelow(2) + 0x3D, 0, audio_panFromX(&victim->x));
    }
    if (source->flags & AF_CHARMED) {
      source->flags &= ~AF_CHARMED;
      uiNotify(stsprintf(text, "%s is no longer charmed.",
                         ovc15_copyTextCapitalized(agnt_statusText(victim, victimName))),
               GSavedBlitSeg);
      source->faction = source->gdata->ai;
      ovc41_advanceAnimFrame(source);
      attact_drawAverageBar();
    }
  } else {
    if (victim->gdata->actSound != 0xFF) {
      play_sfxU(victim->gdata->actSound, 0, audio_panFromX(&victim->x));
    } else {
      play_sfxU(4, 0, audio_panFromX(&victim->x));
    }
    ovc41_defeatAgent(source, victim);
    fell = 1;
  }
  attact_drawAverageBar();
  return fell;
}


/* 6a8f:2084 */

/* Healer `caster` casts the cure spell of its level on agent `targetIndex`. */
void ovc41_castCureSpell(agnt_t far *caster, int targetIndex)
{
  uint8_t spell;
  int healed;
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
  if (caster->entity->base.level < 8) {
    spell = 0;
  } else if (caster->entity->base.level < 10) {
    spell = 1;
  } else if (caster->entity->base.level < 12) {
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
  play_sfxU(SFX_HEAL, 0, audio_panFromX(&caster->x));
  uiNotify(stsprintf(text, "%s casts %s on %s to heal %d hitpoint%s for a total of %d hitpoint%s.",
                     ovc15_copyTextCapitalized(agnt_statusText(caster, casterName)),
                     spellNames[spell], agnt_statusText(target, targetName),
                     target->strength - oldStrength,
                     ovc41_pluralSuffix(target->strength - oldStrength),
                     target->strength, ovc41_pluralSuffix(target->strength)),
           GSavedBlitSeg);
}


/* 6a8f:22cb */

/* Agent `agnt` strikes agent `targetIndex`: a pending turn-undead attempt, a cure spell or a
   missile come first; otherwise the damage roll, the target's immunities, and the poison,
   disease and level-drain attacks of the striker's kind. */
void ovc41_specialAttack(agnt_t far *agnt, int targetIndex)
{
  bool fell;
  agnt_t far *target;
  char text[120];
  char targetName[80];
  char agntName[80];
  int damage;

  if (ovc41_turnUndead(agnt)) {
    return;
  }
  if (targetIndex < 0 || targetIndex >= AgntCount) {
    return;
  }
  target = &Agnts[targetIndex];
  if (target->animVariant == 0) {
    AGNT_FIELD(target, targetX, 0) = 0;
    AGNT_FIELD(target, targetX, 1) = 0;
  }
  if (agnt->flags & AF_HEALER) {
    ovc41_castCureSpell(agnt, targetIndex);
    return;
  }
  if (agnt->variant != 0) {
    ovc27_textTakesHalfDamage3(agnt, targetIndex);
    return;
  }
  if (agnt->gindex == KIND_DRAGON && (agnt->gdata->flags2 & G2_BREATH)) {
    damage = agnt->strength;
    if (ovc27_breathHalfDamage(target)) {
      damage >>= 1;
    }
  } else {
    damage = manage_rollDice(agnt->gdata->dmgDice, agnt->gdata->dmgSides) + agnt->gdata->dmgBonus +
             agnt_compute9(agnt);
  }
  if (damage != 0 && (agnt->gdata->flags3 & G3_STRENGTH_BONUS)) {
    damage += agnt_abilityModifier(ENT_PARTY(agnt->entity), 0);
    if (damage < 1) {
      damage = 1;
    }
  }
  if ((target->gdata->flags2 & G2_MAGIC_WEAPONS) && agnt_compute9(agnt) <= 0) {
    uiNotify(stsprintf(text, "%s takes no damage from non-magical weapons.",
                       ovc15_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(0x16, 0, audio_panFromX(&target->x));
    return;
  }
  if ((target->gdata->flags3 & G3_PLUS2_WEAPONS) && agnt_compute9(agnt) <= 1) {
    uiNotify(stsprintf(text, "%s takes no damage from less than +2 weapons.",
                       ovc15_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(0x16, 0, audio_panFromX(&target->x));
    return;
  }
  if ((target->gdata->flags2 & G2_NO_MISSILES) && agnt->gindex == KIND_ARCHER) {
    uiNotify(stsprintf(text, "%s takes no damage from missile attacks.",
                       ovc15_copyTextCapitalized(agnt_statusText(target, targetName))),
             GSavedBlitSeg);
    play_sfxU(0x16, 0, audio_panFromX(&target->x));
    return;
  }
  fell = ovc41_applyDamage(agnt, target, damage);
  if (fell == 0 && agnt->gindex == KIND_FIGHTER && (agnt->gdata->flags2 & G2_POISONS) &&
      ovc27_rollToHitEntity(target, 0) == 0) {
    uiNotify(stsprintf(text, "%s poisons %s.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                       agnt_statusText(target, agntName)),
             GSavedBlitSeg);
    play_sfxU(0x55, 0, audio_panFromX(&agnt->x));
    ovc41_defeatAgent(agnt, target);
    fell = 1;
  }
  if (fell == 0 && (agnt->gdata->flags2 & G2_DIES_OUTRIGHT) &&
      ovc27_rollToHitEntity(target, 0) == 0 && (ENT_DISEASED(target->entity) & 1) == 0) {
    uiNotify(stsprintf(text, "%s infects %s with blast spore disease.",
                       ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                       agnt_statusText(target, agntName)),
             GSavedBlitSeg);
    play_sfxU(5, 0, audio_panFromX(&target->x));
    ENT_DISEASED(target->entity) |= 1;
  }
  if (fell == 0 && (agnt->gdata->flags2 & G2_DRAINS_LEVEL) &&
      randBelow(ENT_UNITS(agnt->entity)) == 0) {
    if (ovc27_applyDamageOrSettle(agnt, target, 1)) {
      uiNotify(stsprintf(text, "%s drains a level from %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s drains all energy from %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    }
  }
  if (fell == 0 && (agnt->gdata->flags2 & G2_DRAINS_TWO) &&
      randBelow(ENT_UNITS(agnt->entity)) == 0) {
    if (ovc27_applyDamageOrSettle(agnt, target, 2)) {
      uiNotify(stsprintf(text, "%s drains two levels from %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    } else {
      uiNotify(stsprintf(text, "%s drains all energy from %s.",
                         ovc15_copyTextCapitalized(agnt_statusText(agnt, targetName)),
                         agnt_statusText(target, agntName)),
               GSavedBlitSeg);
    }
  }
}


/* 6a8f:297d */

/* Agent `agnt` strikes agent `targetIndex`, then moves on to its next animation frame. */
void ovc41_resolveSpecialAttack(agnt_t far *agnt, int targetIndex)
{
  ovc41_specialAttack(agnt, targetIndex);
  agnt_advanceAnimFrame(agnt);
}


/* 6a8f:29a0 */

/* Debug: every computer-side agent in the arena falls. */
void ovc41_debugDefeatEnemies(void)
{
  int i;

  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].faction != 0) {
      ovc41_defeatAgent(NULL, &Agnts[i]);
    }
  }
}


/* 6a8f:29ea */

/* The experience one unit of entity `e` is worth: by level for classed kinds, else the
   kind's own value. */
unsigned long ovc41_xpValue(agnt_t far *e)
{
  unsigned byLevel[22] = {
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
  return level * 250 - 2750;
}
