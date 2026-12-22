/*
 * stats.c, overlay 33 - the unit statistics panel and the unit's action menu.
 * original: 6386:0000 - 6386:25c8 (25 functions)
 *
 * drawAgntStats fills the statistics panel of an agent: its portrait, status line, unit size,
 * loyalty, level and alignment, experience, hit points, weapon, armour class and armour, and
 * (outside a battle) the Ready / Home / Unassigned buttons.  stats_agentActionMenu is the
 * menu a click on a unit opens: Previous / Next unit of the same kind, Leader, Help, Done.
 */
#include "recovered.h"

#define SCREEN_SEG      0xA000
#define NO_AGENT        0xFF

#define ORDERS_READY    0x01    /* comes when the leader attracts units */
#define ORDERS_HOME     0x02    /* based at (targetX, targetY), stays home */
#define ORDERS_FIRST    0x04    /* the party's most recently readied unit */

#define ENT_STATUS_MIRROR 0x0002
#define ENT_FLAG_ALT      0x0001

/* agntG_t class-record bytes, read as small codes. */
#define G_ALIGNMENT(g)  ((unsigned char)(g)->alignment) /* +0x45: alignment, no party */
#define G_KIND(g)       ((unsigned char)(g)->cls) /* +0x46: 0xff = not a class */
#define G_BASE_AC(g)    ((g)->baseAc)     /* +0x47: base armour class */


#define CUT(ofsWord)    (*(void far * far *)&(ofsWord))
#define FONT(f)         FAR_T_AS(font_t, f)

#define CHECK_MARK      "\x7f"


/* 6386:0000 */

/* The rank letter a demi-human shows past its race's level limit ('A' at the limit). */
char stats_rankLetter(agnt_t far *agnt)
{
  if (G_KIND(agnt->gdata) == CLASS_DWARF && agnt->entity->level >= 12) {
    return agnt->entity->level + ('A' - 10);
  }
  if (G_KIND(agnt->gdata) == CLASS_ELF && agnt->entity->level >= 10) {
    return agnt->entity->level + ('A' - 8);
  }
  if (G_KIND(agnt->gdata) == CLASS_HALFLING && agnt->entity->level >= 8) {
    return agnt->entity->level + ('A' - 8);
  }
  return '0';
}


/* 6386:0088 */

/* The level to show: clamped to the race's level limit (12, 10 or 8) for kinds 4, 5 and 6. */
unsigned char stats_displayLevel(agnt_t far *agnt)
{
  if (G_KIND(agnt->gdata) == CLASS_DWARF && agnt->entity->level > 12) {
    return 12;
  }
  if (G_KIND(agnt->gdata) == CLASS_ELF && agnt->entity->level > 10) {
    return 10;
  }
  if (G_KIND(agnt->gdata) == CLASS_HALFLING && agnt->entity->level > 8) {
    return 8;
  }
  return agnt->entity->level;
}


/* 6386:00f8 */

/* Blit the full-screen stats background and the panel frame. */
void stats_drawStatsPanel(void)
{
  blitGfx10(CUT(fullScreenGfxOfs), 0, 0, &menuBarRect, 0);
  blitLoadRleGfx(CUT(nwpanel1Cut3Ofs), MK_FP(SCREEN_SEG, 0xADF));
}


/* 6386:013d */

/* Has the agent reached its race's level limit (kinds 4, 5 and 6)? */
char stats_isPastLevelCap(agnt_t far *agnt)
{
  if (G_KIND(agnt->gdata) == CLASS_DWARF && agnt->entity->level >= 12) {
    return 1;
  }
  if (G_KIND(agnt->gdata) == CLASS_ELF && agnt->entity->level >= 10) {
    return 1;
  }
  if (G_KIND(agnt->gdata) == CLASS_HALFLING && agnt->entity->level >= 8) {
    return 1;
  }
  return 0;
}


/* 6386:01a4 */

/* Build `palette` (the season palette with portrait `index`'s colours) and draw the portrait. */
void stats_drawPortrait(agntG_t far *g, unsigned char index, unsigned char far *palette)
{
  void far *gfx;

  gfx = stshLoadGfx(CUT(talkwin9Cut5Ofs));
  calcSeasonPalette(gfx, palette);
  if (FAR_T_AS(void, g->prts[index]) != NULL && FAR_T_AS(void, g->prtpals[index]) != NULL) {
    gfx = stshLoadGfx(FAR_T_AS(cte_t, g->prtpals[index]));
    memcpy(palette + 3, (unsigned char far *)gfx + 3, 0xED);
    memcpy(palette + 0x1E0, (unsigned char far *)gfx + 0x1E0, 0x90);
  }
  if (!GameRunning) {
    vgaSetPalette8bit(palette);
  }
  if (FAR_T_AS(void, g->prts[index]) != NULL) {
    driver_fillRect(0x0F, 9, 0x83, 0x72, 0xEC, SCREEN_SEG);
    blitGfxRect(FAR_T_AS(stgo_t, g->prts[index]), 0x10, 10, &BlitRects[1], 0x10, 0);
  }
}


/* 6386:02db */

/* Copy field `index` of the comma separated list `src` to `dst` (all of `src` when there is no
   such field).  Returns the end of the copied field, or `dst` after a whole-list copy. */
char far *agntCopyNthField(unsigned char index, char far *dst, char far *src)
{
  unsigned char field;
  unsigned char copied;
  register uint16_t i;

  field = 0;
  copied = 0;
  for (i = 0; i < strlen(src); i++) {
    if (src[i] == ',') {
      field++;
      if (copied) {
        break;
      }
    } else if (field == index) {
      *dst++ = src[i];
      copied = 1;
    }
  }
  if (!copied) {
    strcpy(dst, src);
    return dst;
  }
  *dst = '\0';
  return dst;
}


/* 6386:0367 */

/* The weapon name of agent type `type`: entry `variant` of its weapon list, or a generic name
   ("normal weaponry" when `bonus` is 0). */
char far *agntGetWeaponName(char far *dst, unsigned char type, unsigned char bonus,
                            unsigned char variant, agnt_t far *agnt)
{
  if (AgntGs[type].wpn_name != NULL) {
    if (agnt->gdata->flags3 & 0x4000) {
      strcpy(dst, "short sword");
    } else {
      agntCopyNthField(variant, dst, AgntGs[type].wpn_name);
    }
  } else if (!bonus) {
    strcpy(dst, "normal weaponry");
  } else {
    strcpy(dst, "weaponry");
  }
  return dst;
}


/* 6386:0411 */

/* The armour name for armour class `ac` (improved by `bonus`); type 1 wears a ring of
   protection, type 3 leather armour at most. */
char far *stats_armorName(char far *dst, unsigned char type, char ac, char bonus)
{
  if (type == 1) {
    if (!bonus) {
      strcpy(dst, "");
    } else if (bonus > 0) {
      stsprintf(dst, "+%d ring of prot.", bonus);
    }
    return dst;
  }
  ac -= bonus;
  if (type == 3) {
    switch (ac) {
    case 8:
    case 9:
    case 10:
      strcpy(dst, "no armor");
      break;
    case 7:
      strcpy(dst, "leather armor");
      break;
    case 6:
      strcpy(dst, "+1 leather armor");
      break;
    default:
      strcpy(dst, "+2 leather armor");
      break;
    }
    return dst;
  }
  switch (ac) {
  default:
    strcpy(dst, "no armor");
    break;
  case 8:
    strcpy(dst, "shield");
    break;
  case 7:
    strcpy(dst, "leather armor");
    break;
  case 6:
    strcpy(dst, "scale armor");
    break;
  case 5:
    strcpy(dst, "chain mail");
    break;
  case 4:
    strcpy(dst, "banded armor");
    break;
  case 3:
    strcpy(dst, "plate mail");
    break;
  case 2:
    strcpy(dst, "plate and shield");
    break;
  case 1:
    strcpy(dst, "plate and shield +1");
    break;
  case 0:
    strcpy(dst, "suit armor");
    break;
  }
  return dst;
}


/* 6386:05d3 */

/* The armour class of unit `unit`: its kind's base class, less the armour bonus and the
   leader's dexterity modifier. */
char stats_armorClass(entity_t far *unit)
{
  char ac;
  char bonus;
  unsigned char type;

  type = unit->gindex;
  if (G_KIND(&AgntGs[type]) == NO_CLASS) {
    return G_BASE_AC(&AgntGs[type]);
  }
  bonus = agnt_entityArmorBonus(unit);
  ac = G_BASE_AC(&AgntGs[type]) - bonus - agnt_abilityModifier(unit->party, 3);
  return ac;
}


/* 6386:065c */

/* `value` in decimal; from a million on, in thousands with a 'K'. */
char far *stats_formatThousands(char far *text, int32_t value)
{
  register int16_t len;

  if (value < 1000000L) {
    return litoa10(text, value);
  }
  litoa10(text, value / 1000);
  len = strlen(text);
  text[len] = 'K';
  text[len + 1] = '\0';
  return text;
}


/* 6386:06cd */

/* Draw the statistics panel of `agnt`; its palette is built in `palette` (or a local buffer). */
void drawAgntStats(agnt_t far *agnt, unsigned char far *palette)
{
  char bonus;
  unsigned char portrait;
  unsigned char variant;
  char text[120];
  char line[120];
  char number[80];
  unsigned char ownPalette[768];

  TextBlitDstSeg = SCREEN_SEG;
  if (palette == NULL) {
    palette = ownPalette;
  }
  if (!GameRunning) {
    stats_drawStatsPanel();
  }
  if (DebugVerbose) {
    printf("Exp %ld \r", agnt->entity->exp);
  }
  variant = 0;
  if (agnt->entity->flags & ENT_FLAG_ALT) {
    portrait = 1;
    variant = 1;
  } else {
    portrait = 0;
  }
  if (agnt->entity->level >= 4) {
    portrait += 4;
  }
  stats_drawPortrait(agnt->gdata, portrait, palette);
  TextBlitY = 10;
  TextBlitX = 0x87;
  blitLabel(agnt_statusText(agnt, text), FONT(Font02), 0xDE, 0xE0);

  if (!GameRunning && (!agnt->gdata->ai || DebugVerbose)) {
    TextBlitY = 0xB5;
    TextBlitX = 0x13;
    if (agnt->entity->orders & ORDERS_READY) {
      blitGfxRect(CUT(butt01Cut4Ofs), 0x10, 0xB3, &BlitRects[1], 0x10, 0);
      TextBlitX = 0x47;
      blitLabel(CHECK_MARK, FONT(Font01), 0xDE, 0xE0);
      TextBlitX = 0x13;
    } else {
      blitGfxRect(CUT(butt01Cut3Ofs), 0x10, 0xB3, &BlitRects[1], 0x10, 0);
    }
    blitLabel("Ready", FONT(Font01), 0xDE, 0xE0);

    TextBlitY = 0xB5;
    TextBlitX = 0x57;
    if (stats_isBasedAtViewCentre(agnt->owner)) {
      blitGfxRect(CUT(butt01Cut4Ofs), 0x54, 0xB3, &BlitRects[1], 0x10, 0);
      TextBlitX = 0x8B;
      blitLabel(CHECK_MARK, FONT(Font01), 0xDE, 0xE0);
      TextBlitX = 0x57;
    } else {
      blitGfxRect(CUT(butt01Cut3Ofs), 0x54, 0xB3, &BlitRects[1], 0x10, 0);
    }
    blitLabel("Home", FONT(FontMain), 0xDE, 0xE0);

    TextBlitY = 0xB5;
    TextBlitX = 0x9B;
    if (!stats_isBasedAtViewCentre(agnt->owner) && !(agnt->entity->orders & ORDERS_READY)) {
      blitGfxRect(CUT(butt01Cut4Ofs), 0x98, 0xB3, &BlitRects[1], 0x10, 0);
      TextBlitX = 0xCF;
      blitLabel(CHECK_MARK, FONT(Font01), 0xDE, 0xE0);
      TextBlitX = 0x9B;
    } else {
      blitGfxRect(CUT(butt01Cut3Ofs), 0x98, 0xB3, &BlitRects[1], 0x10, 0);
    }
    blitLabel("Unassigned", FONT(FontMain), 0xDE, 0xE0);
  }

  TextBlitY = 0x11;
  TextBlitX = 0x87;
  blitLabel(stsprintf(text, "Unit of %d", agnt->entity->troops), FONT(Font02), 0xDE, 0xE0);

  TextBlitY = 0x1B;
  TextBlitX = 0x87;
  if (agnt->entity->party != NO_PARTY) {
    if ((uint16_t)font_textWidth(GLeaderSheets[agnt->entity->party]->nameText, FONT(Font02)) < 0x30) {
      blitLabel(land_fitText(text, stsprintf(line, "Loyal to %s",
                                               GLeaderSheets[agnt->entity->party]->nameText),
                               (char far *)FONT(Font02), 0x56, 3),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(land_fitText(text, stsprintf(line, "L. to %s",
                                               GLeaderSheets[agnt->entity->party]->nameText),
                               (char far *)FONT(Font02), 0x56, 3),
                FONT(Font02), 0xDE, 0xE0);
    }
  }

  TextBlitY = 0x25;
  TextBlitX = 0x87;
  if (G_KIND(agnt->gdata) != NO_CLASS) {
    if (stats_isPastLevelCap(agnt)) {
      blitLabel(stsprintf(text, "%d%s lv rn %c, ", stats_displayLevel(agnt),
                          manage_ordinalSuffix(stats_displayLevel(agnt)), stats_rankLetter(agnt)),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(stsprintf(text, "%d%s level, ", stats_displayLevel(agnt),
                          manage_ordinalSuffix(stats_displayLevel(agnt))),
                FONT(Font02), 0xDE, 0xE0);
    }
  }
  if (G_KIND(agnt->gdata) != NO_CLASS && agnt->entity->party != NO_PARTY) {
    blitLabel(GAlignmentsNames[GLeaderSheets[agnt->entity->party]->alignment],
              FONT(Font02), 0xDE, 0xE0);
  } else {
    blitLabel(GAlignmentsNames[G_ALIGNMENT(agnt->gdata)], FONT(Font02), 0xDE, 0xE0);
  }

  TextBlitY = 0x2F;
  TextBlitX = 0x87;
  if (G_KIND(agnt->gdata) != NO_CLASS && !agnt->gdata->ai) {
    blitLabel("Experience points", FONT(Font02), 0xDE, 0xE0);
    TextBlitY = 0x36;
    TextBlitX = 0x87;
    if (expThresholds[G_KIND(agnt->gdata)][agnt->entity->level] != 0) {
      blitLabel(stsprintf(text, "%s/%s", stats_formatThousands(line, agnt->entity->exp),
                          stats_formatThousands(number,
                              expThresholds[G_KIND(agnt->gdata)][agnt->entity->level])),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(stsprintf(text, "%s", litoa10(line, agnt->entity->exp)),
                FONT(Font02), 0xDE, 0xE0);
    }
  }
  if (agnt->gdata->ai) {
    blitLabel(stsprintf(text, "XP value %d", fight_xpValue(agnt->entity)),
              FONT(Font02), 0xDE, 0xE0);
  }

  TextBlitY = 0x40;
  TextBlitX = 0x87;
  blitLabel(stsprintf(text, "Hit Points %d/%d", agnt->strength, agnt->strengthMax),
            FONT(Font02), 0xDE, 0xE0);

  TextBlitY = 0x4A;
  TextBlitX = 0x87;
  if (AgntGs[agnt->gdata->type].wpn_name != NULL) {
    bonus = agnt_weaponBonus(agnt);
    if (!bonus) {
      blitLabel(agntGetWeaponName(number, agnt->gdata->type, bonus, variant, agnt),
                FONT(Font02), 0xDE, 0xE0);
    } else if (bonus < 0) {
      blitLabel(stsprintf(text, "damaged %s",
                          agntGetWeaponName(number, agnt->gdata->type, bonus, variant, agnt)),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(stsprintf(text, "+%d %s", bonus,
                          agntGetWeaponName(number, agnt->gdata->type, bonus, variant, agnt)),
                FONT(Font02), 0xDE, 0xE0);
    }
  } else {
    bonus = 0;
  }

  TextBlitY = 0x54;
  TextBlitX = 0x87;
  if (!agnt->gdata->ai) {
    bonus = agnt_armorBonus(agnt);
  } else {
    bonus = 0;
  }
  blitLabel(stsprintf(text, "Armor class %d", stats_armorClass(agnt->entity)),
            FONT(Font02), 0xDE, 0xE0);
  if (!agnt->gdata->ai) {
    TextBlitY = 0x5E;
    TextBlitX = 0x87;
    blitLabel(stats_armorName(number, agnt->gdata->type, G_BASE_AC(agnt->gdata), bonus),
              FONT(Font02), 0xDE, 0xE0);
  } else {
    bonus = 0;
  }

  if (agnt->entity->status & ENT_STATUS_MIRROR) {
    TextBlitY = 0x68;
    TextBlitX = 0x87;
    blitLabel("Mirror", FONT(Font02), 0xDE, 0xE0);
  }
  if (GameRunning) {
    setSeasonPalette(palette);
  }
}


/* 6386:12b7 */

/* "  <name> is ready." or "  <name> is not readied." for agent `agntIndex`, in `text`. */
char far *stats_readyStatusText(unsigned char agntIndex, char far *text)
{
  if (!(Agnts[agntIndex].entity->orders & ORDERS_READY)) {
    return stsprintf(text, "  %s is not readied.",
                     sprite_copyTextCapitalized(Agnts[agntIndex].gdata->name));
  }
  return stsprintf(text, "  %s is ready.",
                   sprite_copyTextCapitalized(Agnts[agntIndex].gdata->name));
}


/* 6386:1353 */

/* Clear ORDERS_FIRST on every unit of party `party`. */
void stats_clearPartyFirst(char party)
{
  uint16_t i;

  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == party) {
      Entities[i].orders &= ~ORDERS_FIRST;
    }
  }
}


/* 6386:13a1 */

/* The Ready button: toggle whether agent `agntIndex`'s unit comes when attracted.  A readied
   unit becomes its party's first unit and stops being based at home. */
void stats_toggleReady(unsigned char agntIndex)
{
  int16_t owner;
  unsigned char dirtyRows[6];
  char text[120];
  char status[80];

  Agnts[agntIndex].entity->orders = Agnts[agntIndex].entity->orders ^ ORDERS_READY;
  if (Agnts[agntIndex].entity->orders & ORDERS_READY) {
    stats_clearPartyFirst(Agnts[agntIndex].entity->party);
    Agnts[agntIndex].entity->orders |= ORDERS_FIRST;
    owner = Agnts[agntIndex].owner;
    attact_initEntity(owner, 0, 0, dirtyRows);
  } else {
    Agnts[agntIndex].entity->orders &= ~ORDERS_FIRST;
  }
  Agnts[agntIndex].entity->orders = Agnts[agntIndex].entity->orders & ~ORDERS_HOME;
  drawAgntStats(&Agnts[agntIndex], NULL);
  if (!(Agnts[agntIndex].entity->orders & ORDERS_READY)) {
    drawString(stsprintf(text, "%s is no longer ready.",
                         sprite_copyTextCapitalized(Agnts[agntIndex].gdata->name)));
  } else {
    drawString(stsprintf(text, "Ready characters are the first to come when attracted.%s",
                         stats_readyStatusText(agntIndex, status)));
  }
}


/* 6386:1572 */

/* Is unit `index` based at home, at the view centre, with nowhere else to go? */
unsigned char stats_isBasedAtViewCentre(int16_t index)
{
  if (!(Entities[index].orders & ORDERS_HOME)) {
    return 0;
  }
  if (alignUp4(Entities[index].x) != alignUp4(GViewMapX)) {
    return 0;
  }
  if (Entities[index].y != GViewMapY) {
    return 0;
  }
  if (alignUp4(Entities[index].targetX) != alignUp4(GViewMapX)) {
    return 0;
  }
  if (Entities[index].targetY != GViewMapY) {
    return 0;
  }
  if (Entities[index].destX != 0) {
    return 0;
  }
  if (Entities[index].destY != 0) {
    return 0;
  }
  return 1;
}


/* 6386:16a2 */

/* The Home button: base agent `agntIndex`'s unit at the view centre. */
void stats_setAgentBase(unsigned char agntIndex)
{
  unsigned char dirtyRows[6];
  agntG_t far *g;
  char text[200];
  register int16_t owner;

  owner = Agnts[agntIndex].owner;
  g = Agnts[agntIndex].gdata;
  Entities[owner].x = bldrec_nearestDryColumn(GViewMapX, GViewMapY);
  Entities[owner].y = GViewMapY;
  Entities[owner].targetX = Entities[owner].x;
  Entities[owner].targetY = GViewMapY;
  Entities[owner].orders |= ORDERS_HOME;
  Entities[owner].orders &= ~(ORDERS_READY | ORDERS_FIRST);
  attact_initEntity(owner, 0, 0, dirtyRows);
  drawString(stsprintf(text,
      "%s is now based at (%d, %d). This unit will remain home when attracted.",
      sprite_copyTextCapitalized(g->name), alignUp4(GViewMapX), GViewMapY));
  drawAgntStats(&Agnts[agntIndex], NULL);
}


/* 6386:1837 */

/* The Unassigned button: agent `agntIndex`'s unit is no longer based at home. */
void stats_clearAgentBase(unsigned char agntIndex)
{
  unsigned char dirtyRows[6];
  agntG_t far *g;
  char text[200];
  register int16_t owner;

  owner = Agnts[agntIndex].owner;
  g = Agnts[agntIndex].gdata;
  Entities[owner].x = bldrec_nearestDryColumn(GViewMapX, GViewMapY);
  Entities[owner].y = GViewMapY;
  Entities[owner].targetX = Entities[owner].x;
  Entities[owner].targetY = GViewMapY;
  Entities[owner].orders &= ~ORDERS_HOME;
  attact_initEntity(owner, 0, 0, dirtyRows);
  drawString(stsprintf(text, "%s can now be called away from home.",
                       sprite_copyTextCapitalized(g->name)));
  drawAgntStats(&Agnts[agntIndex], NULL);
}


/* 6386:1997 */

/* The agent whose unit index follows agent `agntIndex`'s, NO_AGENT if none. */
unsigned char stats_nextAgentByOwner(unsigned char agntIndex)
{
  unsigned char found;
  register uint16_t current;
  register uint16_t best;
  register int16_t i;

  current = Agnts[agntIndex].owner;
  found = NO_AGENT;
  best = 0x7FFF;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner > current && Agnts[i].owner < best) {
      best = Agnts[i].owner;
      found = i;
    }
  }
  return found;
}


/* 6386:1a19 */

/* The agent whose unit index precedes agent `agntIndex`'s, NO_AGENT if none. */
unsigned char stats_prevAgentByOwner(unsigned char agntIndex)
{
  unsigned char found;
  register uint16_t current;
  register int16_t best;
  register int16_t i;

  current = Agnts[agntIndex].owner;
  found = NO_AGENT;
  best = -1;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner < current && (int16_t)Agnts[i].owner > best) {
      best = Agnts[i].owner;
      found = i;
    }
  }
  return found;
}


/* 6386:1a9b */

/* Split agent `agntIndex`'s unit. */
void stats_splitUnit(unsigned char agntIndex)
{
  sprite_splitEntity(Agnts[agntIndex].owner);
}


/* 6386:1abe */

/* Open the talk window on agent `agntIndex`'s statistics and play its kind's tune. */
void stats_openAgentDetail(int16_t agntIndex)
{
  int16_t owner;
  unsigned char type;

  owner = Agnts[agntIndex].owner;
  manage_openTalkWindow();
  ScreenMode = 2;
  drawAgntStats(&Agnts[agntIndex], NULL);
  drawString("");
  type = Entities[owner].gindex;
  if (AgntGs[type].ai) {
    if (AgntGs[type].flags3 & 0x0008) {
      CurMusicType = MUS_14A;
    } else {
      CurMusicType = MUS_CUE12;
    }
  } else if (G_KIND(&AgntGs[type]) == CLASS_FIGHTER || G_KIND(&AgntGs[type]) == CLASS_DWARF) {
    CurMusicType = MUS_CUE9B;
  } else if (G_KIND(&AgntGs[type]) == CLASS_CLERIC) {
    CurMusicType = MUS_CUE11;
  } else if (G_KIND(&AgntGs[type]) == CLASS_ELF || G_KIND(&AgntGs[type]) == CLASS_MAGE) {
    CurMusicType = MUS_CUE8;
  } else if (G_KIND(&AgntGs[type]) == CLASS_HALFLING) {
    CurMusicType = MUS_CUE10;
  } else if (G_KIND(&AgntGs[type]) == CLASS_THIEF) {
    CurMusicType = MUS_CUE13;
  } else {
    CurMusicType = MUS_ADD;
  }
  if (!audio_isPlaying()) {
    play_sfx(CurMusicType, 0);
  }
}


/* 6386:1c9f */

/* menu codes of stats_agentActionMenu (uiInputText's own results are 0 and 0xfc..0xfe) */
#define STATMENU_NONE        0
#define STATMENU_READY       1
#define STATMENU_HOME        2
#define STATMENU_SPLIT       3
#define STATMENU_PREVIOUS    4
#define STATMENU_NEXT        5
#define STATMENU_DONE        6
#define STATMENU_LEADER      7
#define STATMENU_HOME2       8
#define STATMENU_HELP        9
#define STATMENU_BTN_READY   0xFC    /* the Ready button */
#define STATMENU_BTN_HOME    0xFD    /* the Home button */
#define STATMENU_BTN_UNASSIGNED 0xFE /* the Unassigned button */

/* The action menu of agent `agntIndex`: apply pending level-ups, show the agent and let the
   player step through the units, open the leader's settlement screen or the help. */
void stats_agentActionMenu(unsigned char agntIndex)
{
  unsigned char kind;
  unsigned char choice;
  unsigned char leave;
  unsigned char redraw;
  unsigned char codes[10];
  char far *items[10];
  register int16_t count;
  register int16_t owner;

  if (agntIndex >= AgntCount) {
    return;
  }
  blitLoadRleGfx(FAR_T_AS(stg_t, FontHandle), MK_FP(SCREEN_SEG, 0xC31D));
  Cancelled = 0;
  attact_refreshAgentState();
  draw_freeRingBuffers();
  stop_audio();
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  CurMusicType = AUDIO_NONE;

  do {
    for (; GCharLevelsInc != 0; GCharLevelsInc--) {
      kind = G_KIND(Agnts[agntIndex].gdata);
      if (kind == 0xFF) {
        kind = 0;
      }
      if (expThresholds[kind][Agnts[agntIndex].entity->level] != 0) {
        Agnts[agntIndex].entity->exp = expThresholds[kind][Agnts[agntIndex].entity->level];
        fight_checkLevelUp(Agnts[agntIndex].entity);
      }
    }
    owner = Agnts[agntIndex].owner;
    stats_openAgentDetail(agntIndex);
    if (Entities[owner].targetY == GViewMapY &&
        alignUp4(Entities[owner].targetX) == alignUp4(GViewMapX)) {
      advisor_showAdvisorReport(Agnts[agntIndex].entity->party);
    }

    do {
      count = 0;
      if (stats_prevAgentByOwner(agntIndex) != NO_AGENT) {
        codes[count] = STATMENU_PREVIOUS;
        items[count++] = "Previous";
      } else {
        codes[count] = STATMENU_PREVIOUS;
        items[count++] = NULL;
      }
      if (stats_nextAgentByOwner(agntIndex) != NO_AGENT) {
        codes[count] = STATMENU_NEXT;
        items[count++] = "Next";
      } else {
        codes[count] = STATMENU_NEXT;
        items[count++] = NULL;
      }
      codes[count] = STATMENU_LEADER;
      if (Agnts[agntIndex].entity->party != NO_PARTY) {
        items[count++] = "Leader";
      } else {
        items[count++] = NULL;
      }
      codes[count] = STATMENU_HELP;
      items[count++] = "Help";
      codes[count] = STATMENU_DONE;
      items[count++] = "Done";
      if (!Agnts[agntIndex].gdata->ai) {
        menuBarShown = 1;
      }
      choice = uiInputText(items, count, NULL, 0);
      menuBarShown = 0;
      if (choice > 0 && choice < 10) {
        choice = codes[choice - 1];
      }
      leave = 0;
      redraw = 0;
      switch (choice) {
      case STATMENU_READY:
      case STATMENU_BTN_READY:
        if (!(Agnts[agntIndex].entity->orders & ORDERS_READY)) {
          stats_toggleReady(agntIndex);
        }
        break;
      case STATMENU_HOME:
      case STATMENU_HOME2:
      case STATMENU_BTN_HOME:
        if (!stats_isBasedAtViewCentre(Agnts[agntIndex].owner)) {
          stats_setAgentBase(agntIndex);
        }
        break;
      case STATMENU_BTN_UNASSIGNED:
        if (Agnts[agntIndex].entity->orders & ORDERS_READY) {
          stats_toggleReady(agntIndex);
        }
        if (stats_isBasedAtViewCentre(Agnts[agntIndex].owner)) {
          stats_clearAgentBase(agntIndex);
        }
        break;
      case STATMENU_SPLIT:
        stats_splitUnit(agntIndex);
        redraw = 1;
        break;
      case STATMENU_PREVIOUS:
        agntIndex = stats_prevAgentByOwner(agntIndex);
        redraw = 1;
        break;
      case STATMENU_NEXT:
        agntIndex = stats_nextAgentByOwner(agntIndex);
        redraw = 1;
        break;
      case STATMENU_LEADER:
        if (Agnts[agntIndex].entity->party == NO_PARTY) {
          break;
        }
        stop_audio();
        CurMusicType = AUDIO_NONE;
        manage_settlementScreen(Agnts[agntIndex].entity->party);
        if (Cancelled) {
          leave = 1;
          break;
        }
        owner = Agnts[agntIndex].owner;
        stats_openAgentDetail(agntIndex);
        if (Entities[owner].targetY == GViewMapY &&
            alignUp4(Entities[owner].targetX) == alignUp4(GViewMapX)) {
          advisor_showAdvisorReport(Agnts[agntIndex].entity->party);
        }
        break;
      case STATMENU_HELP:
        textui_runTextUi();
        redraw = 1;
        break;
      case STATMENU_NONE:
      case STATMENU_DONE:
        redraw = 1;
        leave = 1;
        break;
      }
    } while (!leave && !redraw);
  } while (!leave);

  if (!Cancelled) {
    stats_openCastlePanel();
    fight_closeMenu();
  }
}


/* 6386:22fd */

/* Open the action menu of the agent at screen (x, y); 0 when there is none. */
unsigned char stats_selectAgentAt(int16_t x, int16_t y)
{
  int16_t index;

  index = video_findAgentAt(x, y);
  if (index != -1) {
    stats_agentActionMenu(index);
    return 1;
  }
  return 0;
}


/* 6386:232d */

/* Return from a talk window to the castle screen: redraw the panel, the leader panel and the
   menu rows with the season palette. */
void stats_openCastlePanel(void)
{
  void far *mem;
  brect_t rect;
  void far *gfx;
  unsigned char palette[768];
  register int16_t row;

  MiceNeedsUpdate = 1;
  mem = stshAlloc(0xFA0FL);
  TextBlitDstSeg = FP_SEG(alignToSeg(mem));
  rect.y1 = 7;
  rect.y2 = 0xC2;
  rect.x1 = 8;
  rect.x2 = 0xE2;
  rect.seg = TextBlitDstSeg;
  driver_fillRect(rect.x1, rect.y1, rect.x2, rect.y2, 0, TextBlitDstSeg);
  blitGfx10(CUT(fullScreenGfxOfs), 0, 0, &rect, 0);
  blitGfxRect(CUT(nwpanel2Cut1Ofs), 0, 0, &rect, 0x10, 0);
  gfx = stshLoadGfx(FAR_T_AS(cte_t, Lbm_nwpanel1));
  calcSeasonPalette(gfx, palette);
  driver_fillRect(rect.x1, rect.y1, rect.x2, rect.y2, 0, SCREEN_SEG);
  vgaSetPalette8bit(palette);
  blitRect(&rect);
  TextBlitDstSeg = SCREEN_SEG;
  ui_drawLeaderPanel();
  for (row = 0; row <= 4; row++) {
    draw_menuRowPanel(row);
    draw_menuRowBar(row, SCREEN_SEG);
  }
  mapViewActive = 0xFF;
  attact_drawAverageBar();
  stshFree(mem);
  stop_audio();
  CurMusicType = AUDIO_NONE;
  ScreenMode = 0;
}


/* 6386:24c2 */

/* Print `text` in the talk window, wrapping it over as many lines as it needs. */
void drawString(char far *text)
{
  brect_t rect;
  register uint16_t shown;

  memcpy(&rect, &BlitRects[1], sizeof rect);
  if (ScreenMode == 1) {
    rect.y1 = 0x9C;
    rect.y2 = 0xBE;
  } else {
    rect.y1 = 0x75;
    if (GameRunning) {
      rect.y2 = 0x96;
    } else {
      rect.y2 = 0xB2;
    }
  }
  rect.x1 = 0x13;
  rect.x2 = 0xD7;
  TextBlitFlag = 1;
  TextBlitDstSeg = SCREEN_SEG;
  blitGfxRect(CUT(talkwin9Cut4Ofs), 0, 0, &rect, 0x10, 0);
  TextBlitX = 0x13;
  TextBlitY = rect.y1;
  for (;;) {
    shown = blitText(text, FONT(Font03), 0xD7, 0xED);
    if (strlen(text) <= shown) {
      clean_ring_buffer();
      return;
    }
    text += shown;
    TextBlitX = 0x13;
    TextBlitY += 11;
  }
}
