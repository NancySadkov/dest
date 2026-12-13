/*
 * ovc24_entities.c - battles between map entities, disease, and the stronghold checks.
 * original: 5943:000e - 5943:222f (10 functions; alignUp4 at 5943:0000 is listed with ovc23)
 *
 * Entities of the two sides (AgntGs[gindex].ai: 0 player, 1 computer) that stand on the same
 * map square - the same y and the same alignUp4(x) column - are engaged.  Every turn
 * ovc24_runBattles resolves one round of each such battle (ovc24_resolveBattle), lets diseases
 * spread or heal (ovc24_updateDisease) and removes the entities that have lost all their
 * troops.  ovc24_checkStrongholds destroys the strongholds whose square was taken.
 */
#include "recovered.h"

#define SIDE_PLAYER     0               /* AgntGs[].ai of the player's units */
#define SIDE_COMPUTER   1
#define NO_LEADER       0xFF
#define FIRST_FREE_UNIT 0xF8            /* GUnits[0 .. 0xF7] are the building-type templates */
#define VGA_SEG         0xA000          /* uiNotify draws into video memory */

/* AgntGs[].flags */
#define AGF_HEALER      0x0001          /* a level 6+ unit of this class cures disease */
#define AGF_FEARLESS    0x0002          /* the side's morale is at least 2 */
#define AGF_NO_MORALE   0x0008          /* does not count for its side's morale */
#define AGF_FIDGETS     0x2000          /* turns around at random while fighting */
/* AgntGs[].flags2 */
#define AGF2_DISEASE    0x0004          /* its attacks infect; it also spawns from blast spores */
#define AGF2_SHY        0x0008          /* only targeted while the enemy morale is >= 1 */
#define AGF2_TIMID      0x0010          /* only targeted while the enemy fighting morale is >= 0 */
#define AGF2_NO_FIGHT   0x0020          /* does not count for its side's fighting morale */
#define AGF2_DRAIN      0x0C00          /* its attacks drain energy */
#define AGF2_DRAIN2     0x0800          /* ... in drain mode 2 */
/* AgntGs[].flags3 */
#define AGF3_ELUSIVE    0x0040          /* only targeted while the enemy morale is >= 2 */
#define AGF3_MINDARK    0x0800          /* the leader class whose stronghold is Mindark's keep */

/* BuildingTypes[].flags2 */
#define BLDF2_STRONGHOLD 0x0004         /* the leader's stronghold building */
#define BLDF2_CURES     0x0100          /* cures diseased units next to it */

/* Agnts[].flags that keep an agent out of the fight */
#define AF_INACTIVE     0x0AE4

#define ENT_STATUS_DISEASED 0x0001

/* Entity fields that the agnt_t layout does not name. */
#define ENT_TROOPS(e)   ((e)->animFrame)             /* +0x0e: troops left */
#define ENT_STATUS(e)   AGNT_WORD(e, frames, 1)      /* +0x14: ENT_STATUS_* */
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)     /* +0x18: shares its square with an enemy */
#define ENT_IN_BATTLE(e) AGNT_FIELD(e, entity, 2)    /* +0x19: its battle was resolved this turn */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)     /* +0x1a: owning leader */

/* The class record's level bonus: AgntGs[].shortName[1] (+0x44), see the agntG_t notes. */
#define CLASS_LEVEL_BONUS(g) (AgntGs[g].shortName[1])


/* 5943:000e */

/* Set ENT_ENGAGED on every pair of entities of different sides that share a map square. */
void ovc24_markEngagedEntities(void)
{
  unsigned col;
  int y;
  char side;
  unsigned i;
  unsigned j;

  for (i = 0; i < EntityCount; i++) {
    ENT_ENGAGED(&Entities[i].base) = 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (!ENT_ENGAGED(&Entities[i].base)) {
      side = AgntGs[Entities[i].base.gindex].ai;
      col = alignUp4(Entities[i].base.x);
      y = Entities[i].base.y;
      for (j = 0; j < EntityCount; j++) {
        if (Entities[j].base.y == y && AgntGs[Entities[j].base.gindex].ai != side &&
            alignUp4(Entities[j].base.x) == col) {
          ENT_ENGAGED(&Entities[i].base) = 1;
          ENT_ENGAGED(&Entities[j].base) = 1;
          break;
        }
      }
    }
  }
}


/* 5943:0196 */

/* The fighting level of entity `index`: its level and rank bonuses, less its stats penalty,
   never below 0. */
char ovc24_combatLevel(int index)
{
  char level;

  level = Entities[index].base.level + agnt_compute8(&Entities[index]) +
          AgntGs[Entities[index].base.gindex].rank +
          CLASS_LEVEL_BONUS(Entities[index].base.gindex) + 9 -
          stats_compute4(&Entities[index].base);
  if (level < 0) {
    level = 0;
  }
  return level;
}


/* 5943:026e */

/* Fight one round of the battle on the square of entity `index` (the first entity there).
   Each side's power is the sum of level^2 * troops of its entities; the side that wins the
   power roll picks its highest-level entity to strike the loser's lowest-level one that it may
   target.  When the loser has nothing it may target, the striker withdraws instead. */
void ovc24_resolveBattle(int index)
{
  unsigned hitA;
  unsigned hitB;
  unsigned damage;
  int attacker;
  unsigned rollA;
  unsigned rollB;
  uint8_t side;
  uint8_t loserSide;
  uint8_t level;
  char drainMode;
  uint8_t gindex;
  long maxPower;
  int first;
  int last;
  unsigned col;
  int y;
  char morale[2];               /* best agnt_compute8 per side */
  char fightMorale[2];          /* the same, of the units that fight */
  long power[2];
  uint8_t victimLevel;
  uint8_t attackerLevel;
  int victim;

  y = Entities[index].base.y;
  col = alignUp4(Entities[index].base.x);
  _fmemset(power, 0, sizeof power);
  first = index;
  _fmemset(morale, -127, sizeof morale);
  _fmemset(fightMorale, -127, sizeof fightMorale);
  do {
    gindex = Entities[index].base.gindex;
    ENT_IN_BATTLE(&Entities[index].base) = 1;
    side = AgntGs[gindex].ai;
    level = ovc24_combatLevel(index);
    power[side] += level * level * ENT_TROOPS(&Entities[index].base);
    if (!(AgntGs[gindex].flags & AGF_NO_MORALE) && !(AgntGs[gindex].flags2 & AGF2_NO_FIGHT) &&
        fightMorale[side] < agnt_compute8(&Entities[index])) {
      fightMorale[side] = agnt_compute8(&Entities[index]);
    }
    if (!(AgntGs[gindex].flags & AGF_NO_MORALE) && morale[side] < agnt_compute8(&Entities[index])) {
      morale[side] = agnt_compute8(&Entities[index]);
    }
    if (morale[side] < 2 && (AgntGs[gindex].flags & AGF_FEARLESS)) {
      morale[side] = 2;
    }
    if (fightMorale[side] < 2 && (AgntGs[gindex].flags & AGF_FEARLESS) &&
        Entities[index].base.level >= 5) {
      fightMorale[side] = 2;
    }
    last = index;
    for (index++; index < EntityCount &&
         (Entities[index].base.y != y || alignUp4(Entities[index].base.x) != col); index++) {
    }
  } while (index < EntityCount);

  /* scale both powers to 20..220 */
  maxPower = 200;
  if (power[0] > maxPower) {
    maxPower = power[0];
  }
  if (power[1] > maxPower) {
    maxPower = power[1];
  }
  power[0] = power[0] * 200 / maxPower + 20;
  power[1] = power[1] * 200 / maxPower + 20;
  rollA = randBelow((int)power[0]);
  rollB = randBelow((int)power[1]);
  hitA = randBelow((int)power[0]);
  hitB = randBelow((int)power[1]);
  if (rollA > rollB) {
    damage = hitA / (hitB + 1) + 1;
    loserSide = SIDE_COMPUTER;
  } else if (hitA < hitB) {
    damage = hitB / (hitA + 1) + 1;
    loserSide = SIDE_PLAYER;
  } else {
    return;
  }
  if (damage > 2) {
    damage = 2;
  }

  victimLevel = 0xFF;
  attackerLevel = 0;
  victim = -1;
  attacker = -1;
  for (index = first; index <= last; index++) {
    if (Entities[index].base.y != y) {
      continue;
    }
    if (alignUp4(Entities[index].base.x) != col) {
      continue;
    }
    if (AgntGs[Entities[index].base.gindex].ai == loserSide) {
      if (Entities[index].base.level < victimLevel ||
          (Entities[index].base.level == victimLevel && !randBelow(3))) {
        gindex = Entities[index].base.gindex;
        if ((AgntGs[gindex].flags3 & AGF3_ELUSIVE) && morale[loserSide ^ 1] < 2) {
          continue;
        }
        if ((AgntGs[gindex].flags2 & AGF2_SHY) && morale[loserSide ^ 1] < 1) {
          continue;
        }
        if ((AgntGs[gindex].flags2 & AGF2_TIMID) && fightMorale[loserSide ^ 1] < 0) {
          continue;
        }
        victim = index;
        victimLevel = Entities[index].base.level;
      }
    } else {
      if (Entities[index].base.level > attackerLevel ||
          (Entities[index].base.level == attackerLevel && !randBelow(3))) {
        attacker = index;
        attackerLevel = Entities[index].base.level;
      }
    }
  }
  if (attacker == -1) {
    return;
  }

  /* NB: the reports below give the position of Entities[index], the entity after the
     battle's last one, as the original does. */
  if (victim == -1) {
    attact_stepRandomDir(&Entities[attacker].base, Entities[attacker].base.target);
    attact_initEntity(attacker, 0, 0, NULL);
    gindex = Entities[attacker].base.gindex;
    side = AgntGs[gindex].ai;
    if (!side) {
      uiNotify(fmVsprintf("Intelligence reports %s unit fleeing from battle. (%d, %d)",
                          AgntGs[gindex].name, alignUp4(Entities[index].base.x),
                          Entities[index].base.y), VGA_SEG);
    }
  } else {
    if (ENT_TROOPS(&Entities[victim].base) <= damage) {
      damage = ENT_TROOPS(&Entities[victim].base);
    }
    ENT_TROOPS(&Entities[victim].base) -= damage;
    ovc41_compute4(&Entities[victim].base, damage, &Entities[attacker].base);
    ovc25_attackingNotice(ENT_PARTY(&Entities[victim].base));
    if (ENT_TROOPS(&Entities[victim].base) == 0) {
      return;
    }
    ovc24_turnEntity(victim);
    if ((AgntGs[Entities[attacker].base.gindex].flags2 & AGF2_DISEASE) &&
        !(ENT_STATUS(&Entities[victim].base) & ENT_STATUS_DISEASED) &&
        !ovc27_rollToHitAgent(&Entities[victim].base, 0)) {
      ENT_STATUS(&Entities[victim].base) |= ENT_STATUS_DISEASED;
      uiNotify(fmVsprintf("Intelligence reports %s unit infected with disease. (%d, %d)",
                          AgntGs[Entities[victim].base.gindex].name,
                          alignUp4(Entities[index].base.x), Entities[index].base.y), VGA_SEG);
    }
    if ((AgntGs[Entities[attacker].base.gindex].flags2 & AGF2_DRAIN) &&
        !ovc27_rollToHitAgent(&Entities[victim].base, 3)) {
      if (AgntGs[Entities[attacker].base.gindex].flags2 & AGF2_DRAIN2) {
        drainMode = 2;
      } else {
        drainMode = 1;
      }
      if (ovc27_compute3(&Entities[victim].base, drainMode)) {
        if (DebugVerbose) {
          printf("kill 3\r");
        }
        if (ENT_TROOPS(&Entities[victim].base) != 0) {
          ENT_TROOPS(&Entities[victim].base)--;
        }
      }
      uiNotify(fmVsprintf("Intelligence reports %s unit drained of energy. (%d, %d)",
                          AgntGs[Entities[victim].base.gindex].name,
                          alignUp4(Entities[index].base.x), Entities[index].base.y), VGA_SEG);
    }
  }
}


/* 5943:0d5a */

/* One turn of fighting: resolve every battle (except the one shown in the battle view), update
   diseases, then remove the entities that have no troops left.  *changed is set when an
   entity was removed. */
void ovc24_runBattles(uint8_t far *changed)
{
  int i;
  int a;

  if (GameRunning) {
    return;
  }
  for (i = 0; i < EntityCount; i++) {
    ENT_IN_BATTLE(&Entities[i].base) = 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (ENT_ENGAGED(&Entities[i].base) != 0 && !ENT_IN_BATTLE(&Entities[i].base) &&
        !(!GOngoingBattle && Entities[i].base.y == GfxRndSeed2 &&
          alignUp4(Entities[i].base.x) == alignUp4(GfxRndSeed))) {
      ovc24_resolveBattle(i);
    }
    ovc24_updateDisease(i);
  }
  GGameState = 0x20;
  for (i = EntityCount - 1; i >= 0; i--) {
    if (!ENT_TROOPS(&Entities[i].base)) {
      if (!GOngoingBattle && bldrec_isCursorCell(Entities[i].base.x, Entities[i].base.y)) {
        /* the battle view's entity goes once none of its agents is left */
        for (a = AgntCount - 1; a >= 0; a--) {
          if (Agnts[a].owner == i) {
            break;
          }
        }
        if (a < 0) {
          if (AgntGs[Entities[i].base.gindex].ai) {
            play_sfx(0x0B, 0);
          } else {
            play_sfx(0x08, 0);
          }
          ovc15_removeEntity(i);
        }
      } else {
        uiNotify(fmVsprintf("Intelligence reports %s unit destroyed. (%d, %d)",
                            AgntGs[Entities[i].base.gindex].name, alignUp4(Entities[i].base.x),
                            Entities[i].base.y), VGA_SEG);
        ovc15_removeEntity(i);
      }
      *changed = 1;
    }
  }
}


/* 5943:1007 */

/* Whether leader `leader`'s stronghold building is gone (or no longer its own, or empty). */
bool ovc24_strongholdLost(uint8_t leader)
{
  unsigned x;
  unsigned y;
  uint8_t firstLeader;
  uint8_t bldType;
  int unit;

  x = GLeaderSheets[leader]->x;
  y = GLeaderSheets[leader]->y;
  firstLeader = manage_findFirstLeader();
  if (leader != firstLeader) {
    unit = GUnitGrid[x - 1][y];
  } else {
    unit = GUnitGrid[x - 2][y];
  }
  bldType = GUnits[unit].bldType;
  if (GUnits[unit].unitType != leader) {
    return 1;
  }
  if (!(BuildingTypes[bldType].flags2 & BLDF2_STRONGHOLD)) {
    return 1;
  }
  if (!GLeaderSheets[leader]->faction && !GUnits[unit].level) {
    return 1;
  }
  return 0;
}


/* 5943:112e */

/* Destroy every stronghold whose square is held by the enemy (or that a debug latch marks),
   tell the player, hand the leader's units on and check for the end of the game. */
void ovc24_checkStrongholds(void)
{
  uint8_t firstLeader;
  uint8_t noScore;              /* the victory does not count for the high scores */
  int leader;
  uint8_t faction;
  uint8_t ownMask;
  uint8_t gindex;
  uint8_t enemyDestroyed;
  unsigned enemyMask;
  unsigned col;
  unsigned mapFlags;
  uint8_t alive[2];             /* per faction: some leader is still active */
  uint8_t placed;
  uint8_t anyDestroyed;
  char msg[120];
  char name[80];
  register int i;
  register int y;

  strongholdCheckPending = 0;
  noScore = 0;
  if (GameRunning) {
    return;
  }
  enemyDestroyed = 0;
  anyDestroyed = 0;
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (GLeaderSheets[leader]->active == 0) {
      continue;
    }
    gindex = GLeaderSheets[leader]->classStr;
    faction = GLeaderSheets[leader]->faction;
    enemyMask = 0x1000 << !faction;
    ownMask = 0x1000 << faction;        /* truncated to a byte: always 0 */
    col = alignUp4(GLeaderSheets[leader]->x);
    y = GLeaderSheets[leader]->y;
    mapFlags = 0;
    for (i = -2; i < 2; i++) {
      mapFlags |= GMapFlags[y][col + i];
    }
    if ((!(mapFlags & ownMask) && (mapFlags & enemyMask) && ovc24_strongholdLost(leader) &&
         !ovc24_cursorBattleHasFaction(col, y, faction)) ||
        (destroyLatchSide1 && faction != 0) || (destroyLatchSide0 && !faction)) {
      stop_audio();
      destroyLatchSide1 = 0;
      destroyLatchSide0 = 0;
      firstLeader = manage_findFirstLeader();
      if (faction != 0) {
        play_sfx(0x2C, 0);
        strongholdsDestroyed++;
        enemyDestroyed = 1;
      } else {
        play_sfx(0x44, 0);
      }
      if (AgntGs[gindex].flags3 & AGF3_MINDARK) {
        uiNotify(stsprintf(msg, "Mindark's keep destroyed. (%d, %d)",
                           alignUp4(GLeaderSheets[leader]->x), y), VGA_SEG);
      } else {
        uiNotify(stsprintf(msg, "%s stronghold destroyed. (%d, %d)",
                           ovc15_capitalize(name, AgntGs[gindex].name),
                           alignUp4(GLeaderSheets[leader]->x), y), VGA_SEG);
      }
      if (firstLeader != leader) {
        createConstructionRecordFar(0, GLeaderSheets[leader]->x - 1, y, &placed, NO_LEADER);
      } else {
        createConstructionRecordFar(0, GLeaderSheets[leader]->x - 2, y, &placed, NO_LEADER);
      }
      CurSfxType3 = 0xFF;
      GLeaderSheets[leader]->active = 0;
      anyDestroyed = 1;
      manage_mapPartySlots();
      font_waitMessage(0x5A);
      _fmemset(alive, 0, sizeof alive);
      if (faction != 0) {
        if (!(uint8_t)season_checkEndGame(leader)) {  /* tested as unsigned here */
          for (i = 0; i < GLeaderCount; i++) {
            if (GLeaderSheets[i]->active != 0) {
              alive[GLeaderSheets[i]->faction] = 1;
            }
          }
          if (!alive[1] && PlayerIndex >= 2 && !GHighScoreSaved &&
              (GLeaderSheets[firstLeader]->alignment == 2 ||
               (GLeaderSheets[firstLeader]->alignment == 1 &&
                GLeaderSheets[firstLeader]->titleIndex >= 9))) {
            noScore = 1;
          }
          if (noScore != 0) {
            ovc40_showBackdropScreen(2, AgntGs[GLeaderSheets[leader]->classStr].name, NULL, 5);
          } else {
            ovc40_showBackdropScreen(3, AgntGs[GLeaderSheets[leader]->classStr].name, NULL, 6);
          }
        }
      } else {
        ovc40_showBackdropScreen(1, AgntGs[GLeaderSheets[leader]->classStr].name, NULL, 4);
      }
      ovc24_reassignLeaderUnits(leader);
    }
  }
  if (anyDestroyed == 0) {
    return;
  }

  firstLeader = manage_findFirstLeader();
  _fmemset(alive, 0, sizeof alive);
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (GLeaderSheets[leader]->active != 0) {
      alive[GLeaderSheets[leader]->faction] = 1;
    }
  }
  if (firstLeader == NO_LEADER || !GLeaderSheets[firstLeader]->active) {
    play_sfx(0x44, 0);
    CurMusicType = 0x44;
    uiNotify("Your main stronghold has been destroyed. Game over.", VGA_SEG);
    GGameInProgress = 1;
    ovc38_storeScoreEntry();
    miceRestoreArea(&BlitRects[1]);
    stats_drawStatsPanel();
    ovc38_showAchievements();
    clearMiceProcessed();
    miceBlitRect(&BlitRects[1]);
    stop_audio();
    CurMusicType = 0xFF;
    return;
  }
  if (!alive[1] && PlayerIndex == 1) {
    ovc30_nextWave(1);
    return;
  }
  if (enemyDestroyed != 0 && !alive[1] && PlayerIndex >= 2) {
    stop_audio();
    CurMusicType = 0x54;
    play_sfx(0x54, 0);
    uiNotify("You have defeated all enemies.", VGA_SEG);
    font_waitMessage(messageDelayTicks << 4);
    if (noScore != 0) {
      ovc38_storeScoreEntry();
      miceRestoreArea(&BlitRects[1]);
      stats_drawStatsPanel();
      uiNotify("You may continue playing, but your score will not be recorded.", VGA_SEG);
      ovc38_showAchievements();
      clearMiceProcessed();
      ui_drawLeaderPanel();
      ovc41_closeMenu();
      miceBlitRect(&BlitRects[1]);
    } else {
      inputUpdate(messageDelayTicks << 4);
    }
    CurMusicType = 0xFF;
    stop_audio();
  }
}


/* 5943:181d */

/* Now and then turn a fidgety entity to a new facing. */
void ovc24_turnEntity(int index)
{
  char turn;

  if (random(8) == 0 && (AgntGs[Entities[index].base.gindex].flags & AGF_FIDGETS)) {
    turn = agnt_compute8(&Entities[index]);
    if (turn >= 0) {
      turn--;
      Entities[index].dir = Entities[index].dir - Entities[index].dir % 6 +
                            ovc22_wrapDirection(turn);
    }
  }
}


/* 5943:190b */

/* Leader `leader` has fallen: its entities pass to the nearest active leader of its faction
   (computer leaders' entities head for the nearest player leader instead) and its buildings
   lose their owner. */
void ovc24_reassignLeaderUnits(uint8_t leader)
{
  unsigned unit;
  uint8_t heir;
  uint8_t target;
  unsigned bestDist;
  unsigned bestTargetDist;
  uint8_t l;
  unsigned dist;
  unsigned i;

  bestDist = 0xFFFF;
  bestTargetDist = 0xFFFF;
  heir = NO_LEADER;
  target = NO_LEADER;
  if (!GLeaderSheets[leader]->faction) {
    for (l = 0; l < GLeaderCount; l++) {
      if (GLeaderSheets[l]->active != 0 &&
          GLeaderSheets[l]->faction == GLeaderSheets[leader]->faction) {
        dist = abs(GLeaderSheets[l]->x - GLeaderSheets[leader]->x) +
               abs(GLeaderSheets[l]->y - GLeaderSheets[leader]->y);
        if (dist < bestDist) {
          bestDist = dist;
          heir = l;
        }
      }
    }
  } else {
    for (l = 0; l < GLeaderCount; l++) {
      if (GLeaderSheets[l]->active != 0 && !GLeaderSheets[l]->faction) {
        dist = abs(GLeaderSheets[l]->x - GLeaderSheets[leader]->x) +
               abs(GLeaderSheets[l]->y - GLeaderSheets[leader]->y) * 2;
        if (dist < bestTargetDist) {
          bestTargetDist = dist;
          target = l;
        }
      }
    }
  }
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) == leader) {
      ENT_PARTY(&Entities[i].base) = heir;
      if (target != NO_LEADER) {
        Entities[i].base.destX = GLeaderSheets[target]->x;
        Entities[i].base.destY = GLeaderSheets[target]->y;
      }
    }
  }
  for (unit = FIRST_FREE_UNIT; unit < GUnitCount; unit++) {
    if (GUnits[unit].unitType == leader) {
      GUnits[unit].unitType = NO_LEADER;
    }
  }
}


/* 5943:1bff */

/* A diseased entity out of battle is cured when a healer of level 6+ exists or a curing
   building stands next to it; otherwise there is a 1 in 40 chance of a blast spore unit
   rising from it. */
void ovc24_updateDisease(int index)
{
  int col;
  int y;
  uint8_t cured;
  uint8_t bldType;
  int i;

  if (!(ENT_STATUS(&Entities[index].base) & ENT_STATUS_DISEASED)) {
    return;
  }
  col = alignUp4(Entities[index].base.x);
  y = Entities[index].base.y;
  if (!ENT_ENGAGED(&Entities[index].base)) {
    cured = 0;
    for (i = 0; i < EntityCount; i++) {
      if ((AgntGs[Entities[i].base.gindex].flags & AGF_HEALER) && Entities[i].base.level >= 6) {
        cured = 1;
        break;
      }
    }
    if (!cured) {
      for (i = 0; i < 4; i++) {
        bldType = ovc45_getUnitType(col + i - 2, y);
        if (BuildingTypes[bldType].flags2 & BLDF2_CURES) {
          cured = 1;
          break;
        }
      }
    }
    if (cured != 0) {
      ENT_STATUS(&Entities[index].base) &= ~ENT_STATUS_DISEASED;
      uiNotify(fmVsprintf("Intelligence reports %s unit cured of disease. (%d, %d)",
                          AgntGs[Entities[index].base.gindex].name,
                          alignUp4(Entities[index].base.x), Entities[index].base.y), VGA_SEG);
      return;
    }
  }
  if (!randBelow(40)) {
    for (i = 0; i < EntityCount; i++) {
      if (AgntGs[Entities[i].base.gindex].flags2 & AGF2_DISEASE) {
        break;
      }
    }
    if (i < EntityCount) {
      uiNotify(fmVsprintf("Intelligence reports %s unit succombs to blast spore disease. (%d, %d)",
                          AgntGs[Entities[index].base.gindex].name,
                          alignUp4(Entities[index].base.x), Entities[index].base.y), VGA_SEG);
      ovc15_spawnAgentFromUnit(index, Entities[i].base.gindex, ENT_PARTY(&Entities[i].base));
    }
  }
}


/* 5943:1eeb */

/* Whether the battle shown in the battle view is on square (x, y) and still has an active
   agent of `faction`. */
bool ovc24_cursorBattleHasFaction(unsigned x, int y, uint8_t faction)
{
  int i;

  if (GOngoingBattle) {
    return 0;
  }
  if (GfxRndSeed2 != y || alignUp4(x) != alignUp4(GfxRndSeed)) {
    return 0;
  }
  for (i = 0; i < AgntCount; i++) {
    if (!(Agnts[i].flags & AF_INACTIVE) && Agnts[i].faction == faction) {
      return 1;
    }
  }
  return 0;
}
