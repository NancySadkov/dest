/*
 * ovc33_stats.c - the unit statistics panel and the unit's action menu.
 * original: 6386:0000 - 6386:25c8 (25 functions)
 *
 * drawAgntStats fills the statistics panel of an agent: its portrait, status line, unit size,
 * loyalty, level and alignment, experience, hit points, weapon, armour class and armour, and
 * (outside a battle) the Ready / Home / Unassigned buttons.  stats_agentActionMenu is the
 * menu a click on a unit opens: Previous / Next unit of the same kind, Leader, Help, Done.
 *
 * An entity (the unit an agent belongs to) is an agnt_t followed by a tick and a direction; the
 * bytes listed below are entity fields the agnt_t layout does not name.
 */
#include "recovered.h"

#define SCREEN_SEG      0xA000
#define NO_PARTY        0xFF
#define NO_AGENT        0xFF

/* Entity fields the agnt_t layout does not name. */
#define ENT_EXP(e)      (*(long far *)&(e)->base.health)   /* +0x10: experience */
#define ENT_STATUS(e)   AGNT_WORD(&(e)->base, frames, 1)   /* +0x14: bit 1 = mirror image */
#define ENT_FLAGS(e)    AGNT_WORD(&(e)->base, frames, 3)   /* +0x16: bit 0 = second weapon/portrait */
#define ENT_PARTY(e)    AGNT_FIELD(&(e)->base, entity, 3)  /* +0x1a: owning leader */
#define ENT_ORDERS(e)   AGNT_FIELD(&(e)->base, flags32, 1) /* +0x33: ORDERS_* */
#define ENT_TROOPS(e)   ((e)->base.animFrame)              /* +0x0e: units in the group */
#define ENT_LEVEL(e)    ((e)->base.level)                  /* +0x0f */

#define ORDERS_READY    0x01    /* comes when the leader attracts units */
#define ORDERS_HOME     0x02    /* based at (targetX, targetY), stays home */
#define ORDERS_FIRST    0x04    /* the party's most recently readied unit */

#define ENT_STATUS_MIRROR 0x0002
#define ENT_FLAG_ALT      0x0001

/* agntG_t bytes read as small codes (see the shortName comment in st_types.h). */
#define G_ALIGNMENT(g)  ((g)->shortName[2])     /* +0x45: alignment of a party-less kind */
#define G_KIND(g)       ((unsigned char)(g)->shortName[3]) /* +0x46: 0xff = not a class */
#define G_BASE_AC(g)    ((g)->shortName[4])     /* +0x47: base armour class */

/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS    ((uint32_t (far *)[37])expThresholds)

#define CUT(ofsWord)    (*(void far * far *)&(ofsWord))
#define FONT(f)         FAR_T_AS(font_t, f)

#define CHECK_MARK      "\x7f"


/* 6386:0000 */

/* The rank letter a demi-human shows past its race's level limit ('A' at the limit). */
char stats_rankLetter(agnt_t far *agnt)
{
  if (G_KIND(agnt->gdata) == 4 && ENT_LEVEL(agnt->entity) >= 12) {
    return ENT_LEVEL(agnt->entity) + ('A' - 10);
  }
  if (G_KIND(agnt->gdata) == 5 && ENT_LEVEL(agnt->entity) >= 10) {
    return ENT_LEVEL(agnt->entity) + ('A' - 8);
  }
  if (G_KIND(agnt->gdata) == 6 && ENT_LEVEL(agnt->entity) >= 8) {
    return ENT_LEVEL(agnt->entity) + ('A' - 8);
  }
  return '0';
}


/* 6386:0088 */

/* The level to show: clamped to the race's level limit (12, 10 or 8) for kinds 4, 5 and 6. */
unsigned char stats_displayLevel(agnt_t far *agnt)
{
  if (G_KIND(agnt->gdata) == 4 && ENT_LEVEL(agnt->entity) > 12) {
    return 12;
  }
  if (G_KIND(agnt->gdata) == 5 && ENT_LEVEL(agnt->entity) > 10) {
    return 10;
  }
  if (G_KIND(agnt->gdata) == 6 && ENT_LEVEL(agnt->entity) > 8) {
    return 8;
  }
  return ENT_LEVEL(agnt->entity);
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
  if (G_KIND(agnt->gdata) == 4 && ENT_LEVEL(agnt->entity) >= 12) {
    return 1;
  }
  if (G_KIND(agnt->gdata) == 5 && ENT_LEVEL(agnt->entity) >= 10) {
    return 1;
  }
  if (G_KIND(agnt->gdata) == 6 && ENT_LEVEL(agnt->entity) >= 8) {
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
  register unsigned i;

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
char stats_armorClass(agnt_t far *unit)
{
  char ac;
  char bonus;
  unsigned char type;

  type = unit->gindex;
  if (G_KIND(&AgntGs[type]) == 0xFF) {
    return G_BASE_AC(&AgntGs[type]);
  }
  bonus = agnt_compute10((entity_t far *)unit);
  ac = G_BASE_AC(&AgntGs[type]) - bonus - agnt_abilityModifier(AGNT_FIELD(unit, entity, 3), 3);
  return ac;
}


/* 6386:065c */

/* `value` in decimal; from a million on, in thousands with a 'K'. */
char far *stats_formatThousands(char far *text, long value)
{
  register int len;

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
    printf("Exp %ld \r", ENT_EXP(agnt->entity));
  }
  variant = 0;
  if (ENT_FLAGS(agnt->entity) & ENT_FLAG_ALT) {
    portrait = 1;
    variant = 1;
  } else {
    portrait = 0;
  }
  if (ENT_LEVEL(agnt->entity) >= 4) {
    portrait += 4;
  }
  stats_drawPortrait(agnt->gdata, portrait, palette);
  TextBlitY = 10;
  TextBlitX = 0x87;
  blitLabel(agnt_statusText(agnt, text), FONT(Font02), 0xDE, 0xE0);

  if (!GameRunning && (!agnt->gdata->ai || DebugVerbose)) {
    TextBlitY = 0xB5;
    TextBlitX = 0x13;
    if (ENT_ORDERS(agnt->entity) & ORDERS_READY) {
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
    if (!stats_isBasedAtViewCentre(agnt->owner) && !(ENT_ORDERS(agnt->entity) & ORDERS_READY)) {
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
  blitLabel(stsprintf(text, "Unit of %d", ENT_TROOPS(agnt->entity)), FONT(Font02), 0xDE, 0xE0);

  TextBlitY = 0x1B;
  TextBlitX = 0x87;
  if (ENT_PARTY(agnt->entity) != NO_PARTY) {
    if ((unsigned)font_textWidth(GLeaderSheets[ENT_PARTY(agnt->entity)]->nameText, FONT(Font02)) < 0x30) {
      blitLabel(ovc45_fitText(text, stsprintf(line, "Loyal to %s",
                                               GLeaderSheets[ENT_PARTY(agnt->entity)]->nameText),
                               (char far *)FONT(Font02), 0x56, 3),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(ovc45_fitText(text, stsprintf(line, "L. to %s",
                                               GLeaderSheets[ENT_PARTY(agnt->entity)]->nameText),
                               (char far *)FONT(Font02), 0x56, 3),
                FONT(Font02), 0xDE, 0xE0);
    }
  }

  TextBlitY = 0x25;
  TextBlitX = 0x87;
  if (G_KIND(agnt->gdata) != 0xFF) {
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
  if (G_KIND(agnt->gdata) != 0xFF && ENT_PARTY(agnt->entity) != NO_PARTY) {
    blitLabel(GAlignmentsNames[GLeaderSheets[ENT_PARTY(agnt->entity)]->alignment],
              FONT(Font02), 0xDE, 0xE0);
  } else {
    blitLabel(GAlignmentsNames[G_ALIGNMENT(agnt->gdata)], FONT(Font02), 0xDE, 0xE0);
  }

  TextBlitY = 0x2F;
  TextBlitX = 0x87;
  if (G_KIND(agnt->gdata) != 0xFF && !agnt->gdata->ai) {
    blitLabel("Experience points", FONT(Font02), 0xDE, 0xE0);
    TextBlitY = 0x36;
    TextBlitX = 0x87;
    if (EXP_BY_CLASS[G_KIND(agnt->gdata)][ENT_LEVEL(agnt->entity)] != 0) {
      blitLabel(stsprintf(text, "%s/%s", stats_formatThousands(line, ENT_EXP(agnt->entity)),
                          stats_formatThousands(number,
                              EXP_BY_CLASS[G_KIND(agnt->gdata)][ENT_LEVEL(agnt->entity)])),
                FONT(Font02), 0xDE, 0xE0);
    } else {
      blitLabel(stsprintf(text, "%s", litoa10(line, ENT_EXP(agnt->entity))),
                FONT(Font02), 0xDE, 0xE0);
    }
  }
  if (agnt->gdata->ai) {
    blitLabel(stsprintf(text, "XP value %d", ovc41_xpValue(&agnt->entity->base)),
              FONT(Font02), 0xDE, 0xE0);
  }

  TextBlitY = 0x40;
  TextBlitX = 0x87;
  blitLabel(stsprintf(text, "Hit Points %d/%d", agnt->strength, agnt->strengthMax),
            FONT(Font02), 0xDE, 0xE0);

  TextBlitY = 0x4A;
  TextBlitX = 0x87;
  if (AgntGs[agnt->gdata->type].wpn_name != NULL) {
    bonus = agnt_compute9(agnt);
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
    bonus = agnt_compute11(agnt);
  } else {
    bonus = 0;
  }
  blitLabel(stsprintf(text, "Armor class %d", stats_armorClass(&agnt->entity->base)),
            FONT(Font02), 0xDE, 0xE0);
  if (!agnt->gdata->ai) {
    TextBlitY = 0x5E;
    TextBlitX = 0x87;
    blitLabel(stats_armorName(number, agnt->gdata->type, G_BASE_AC(agnt->gdata), bonus),
              FONT(Font02), 0xDE, 0xE0);
  } else {
    bonus = 0;
  }

  if (ENT_STATUS(agnt->entity) & ENT_STATUS_MIRROR) {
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
  if (!(ENT_ORDERS(Agnts[agntIndex].entity) & ORDERS_READY)) {
    return stsprintf(text, "  %s is not readied.",
                     ovc15_copyTextCapitalized(Agnts[agntIndex].gdata->name));
  }
  return stsprintf(text, "  %s is ready.",
                   ovc15_copyTextCapitalized(Agnts[agntIndex].gdata->name));
}


/* 6386:1353 */

/* Clear ORDERS_FIRST on every unit of party `party`. */
void stats_clearPartyFirst(register char party)
{
  register unsigned i;

  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i]) == party) {
      ENT_ORDERS(&Entities[i]) &= ~ORDERS_FIRST;
    }
  }
}


/* 6386:13a1 */

/* The Ready button: toggle whether agent `agntIndex`'s unit comes when attracted.  A readied
   unit becomes its party's first unit and stops being based at home. */
void stats_toggleReady(unsigned char agntIndex)
{
  int owner;
  unsigned char dirtyRows[6];
  char text[120];
  char status[80];

  ENT_ORDERS(Agnts[agntIndex].entity) = ENT_ORDERS(Agnts[agntIndex].entity) ^ ORDERS_READY;
  if (ENT_ORDERS(Agnts[agntIndex].entity) & ORDERS_READY) {
    stats_clearPartyFirst(ENT_PARTY(Agnts[agntIndex].entity));
    ENT_ORDERS(Agnts[agntIndex].entity) |= ORDERS_FIRST;
    owner = Agnts[agntIndex].owner;
    attact_initEntity(owner, 0, 0, dirtyRows);
  } else {
    ENT_ORDERS(Agnts[agntIndex].entity) &= ~ORDERS_FIRST;
  }
  ENT_ORDERS(Agnts[agntIndex].entity) = ENT_ORDERS(Agnts[agntIndex].entity) & ~ORDERS_HOME;
  drawAgntStats(&Agnts[agntIndex], NULL);
  if (!(ENT_ORDERS(Agnts[agntIndex].entity) & ORDERS_READY)) {
    drawString(stsprintf(text, "%s is no longer ready.",
                         ovc15_copyTextCapitalized(Agnts[agntIndex].gdata->name)));
  } else {
    drawString(stsprintf(text, "Ready characters are the first to come when attracted.%s",
                         stats_readyStatusText(agntIndex, status)));
  }
}


/* 6386:1572 */

/* Is unit `index` based at home, at the view centre, with nowhere else to go? */
unsigned char stats_isBasedAtViewCentre(int index)
{
  if (!(ENT_ORDERS(&Entities[index]) & ORDERS_HOME)) {
    return 0;
  }
  if (alignUp4(Entities[index].base.x) != alignUp4(GfxRndSeed)) {
    return 0;
  }
  if (Entities[index].base.y != GfxRndSeed2) {
    return 0;
  }
  if (alignUp4(Entities[index].base.targetX) != alignUp4(GfxRndSeed)) {
    return 0;
  }
  if (Entities[index].base.targetY != GfxRndSeed2) {
    return 0;
  }
  if (Entities[index].base.destX != 0) {
    return 0;
  }
  if (Entities[index].base.destY != 0) {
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
  register int owner;

  owner = Agnts[agntIndex].owner;
  g = Agnts[agntIndex].gdata;
  Entities[owner].base.x = bldrec_nearestDryColumn(GfxRndSeed, GfxRndSeed2);
  Entities[owner].base.y = GfxRndSeed2;
  Entities[owner].base.targetX = Entities[owner].base.x;
  Entities[owner].base.targetY = GfxRndSeed2;
  ENT_ORDERS(&Entities[owner]) |= ORDERS_HOME;
  ENT_ORDERS(&Entities[owner]) &= ~(ORDERS_READY | ORDERS_FIRST);
  attact_initEntity(owner, 0, 0, dirtyRows);
  drawString(stsprintf(text,
      "%s is now based at (%d, %d). This unit will remain home when attracted.",
      ovc15_copyTextCapitalized(g->name), alignUp4(GfxRndSeed), GfxRndSeed2));
  drawAgntStats(&Agnts[agntIndex], NULL);
}


/* 6386:1837 */

/* The Unassigned button: agent `agntIndex`'s unit is no longer based at home. */
void stats_clearAgentBase(unsigned char agntIndex)
{
  unsigned char dirtyRows[6];
  agntG_t far *g;
  char text[200];
  register int owner;

  owner = Agnts[agntIndex].owner;
  g = Agnts[agntIndex].gdata;
  Entities[owner].base.x = bldrec_nearestDryColumn(GfxRndSeed, GfxRndSeed2);
  Entities[owner].base.y = GfxRndSeed2;
  Entities[owner].base.targetX = Entities[owner].base.x;
  Entities[owner].base.targetY = GfxRndSeed2;
  ENT_ORDERS(&Entities[owner]) &= ~ORDERS_HOME;
  attact_initEntity(owner, 0, 0, dirtyRows);
  drawString(stsprintf(text, "%s can now be called away from home.",
                       ovc15_copyTextCapitalized(g->name)));
  drawAgntStats(&Agnts[agntIndex], NULL);
}


/* 6386:1997 */

/* The agent whose unit index follows agent `agntIndex`'s, NO_AGENT if none. */
unsigned char stats_nextAgentByOwner(unsigned char agntIndex)
{
  unsigned char found;
  register unsigned current;
  register unsigned best;
  register int i;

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
  register unsigned current;
  register int best;
  register int i;

  current = Agnts[agntIndex].owner;
  found = NO_AGENT;
  best = -1;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner < current && (int)Agnts[i].owner > best) {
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
  ovc15_splitEntity(Agnts[agntIndex].owner);
}


/* 6386:1abe */

/* Open the talk window on agent `agntIndex`'s statistics and play its kind's tune. */
void stats_openAgentDetail(int agntIndex)
{
  int owner;
  unsigned char type;

  owner = Agnts[agntIndex].owner;
  manage_openTalkWindow();
  ScreenMode = 2;
  drawAgntStats(&Agnts[agntIndex], NULL);
  drawString("");
  type = Entities[owner].base.gindex;
  if (AgntGs[type].ai) {
    if (AgntGs[type].flags3 & 0x0008) {
      CurMusicType = 0x59;
    } else {
      CurMusicType = 0x29;
    }
  } else if (G_KIND(&AgntGs[type]) == 0 || G_KIND(&AgntGs[type]) == 4) {
    CurMusicType = 0x43;
  } else if (G_KIND(&AgntGs[type]) == 2) {
    CurMusicType = 0x42;
  } else if (G_KIND(&AgntGs[type]) == 5 || G_KIND(&AgntGs[type]) == 1) {
    CurMusicType = 0x27;
  } else if (G_KIND(&AgntGs[type]) == 6) {
    CurMusicType = 0x28;
  } else if (G_KIND(&AgntGs[type]) == 3) {
    CurMusicType = 0x20;
  } else {
    CurMusicType = 0x0C;
  }
  if (!audio_isPlaying()) {
    play_sfx(CurMusicType, 0);
  }
}


/* 6386:1c9f */

/* menu codes of stats_agentActionMenu (uiInputText's own results are 0 and 0xfc..0xfe) */
#define ACT_NONE        0
#define ACT_READY       1
#define ACT_HOME        2
#define ACT_SPLIT       3
#define ACT_PREVIOUS    4
#define ACT_NEXT        5
#define ACT_DONE        6
#define ACT_LEADER      7
#define ACT_HOME2       8
#define ACT_HELP        9
#define ACT_BTN_READY   0xFC    /* the Ready button */
#define ACT_BTN_HOME    0xFD    /* the Home button */
#define ACT_BTN_UNASSIGNED 0xFE /* the Unassigned button */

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
  register int count;
  register int owner;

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
  CurMusicType = 0xFF;

  do {
    for (; GCharLevelsInc != 0; GCharLevelsInc--) {
      kind = G_KIND(Agnts[agntIndex].gdata);
      if (kind == 0xFF) {
        kind = 0;
      }
      if (EXP_BY_CLASS[kind][ENT_LEVEL(Agnts[agntIndex].entity)] != 0) {
        ENT_EXP(Agnts[agntIndex].entity) = EXP_BY_CLASS[kind][ENT_LEVEL(Agnts[agntIndex].entity)];
        ovc41_checkLevelUp(&Agnts[agntIndex].entity->base);
      }
    }
    owner = Agnts[agntIndex].owner;
    stats_openAgentDetail(agntIndex);
    if (Entities[owner].base.targetY == GfxRndSeed2 &&
        alignUp4(Entities[owner].base.targetX) == alignUp4(GfxRndSeed)) {
      ovc39_showAdvisorReport(ENT_PARTY(Agnts[agntIndex].entity));
    }

    do {
      count = 0;
      if (stats_prevAgentByOwner(agntIndex) != NO_AGENT) {
        codes[count] = ACT_PREVIOUS;
        items[count++] = "Previous";
      } else {
        codes[count] = ACT_PREVIOUS;
        items[count++] = NULL;
      }
      if (stats_nextAgentByOwner(agntIndex) != NO_AGENT) {
        codes[count] = ACT_NEXT;
        items[count++] = "Next";
      } else {
        codes[count] = ACT_NEXT;
        items[count++] = NULL;
      }
      codes[count] = ACT_LEADER;
      if (ENT_PARTY(Agnts[agntIndex].entity) != NO_PARTY) {
        items[count++] = "Leader";
      } else {
        items[count++] = NULL;
      }
      codes[count] = ACT_HELP;
      items[count++] = "Help";
      codes[count] = ACT_DONE;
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
      case ACT_READY:
      case ACT_BTN_READY:
        if (!(ENT_ORDERS(Agnts[agntIndex].entity) & ORDERS_READY)) {
          stats_toggleReady(agntIndex);
        }
        break;
      case ACT_HOME:
      case ACT_HOME2:
      case ACT_BTN_HOME:
        if (!stats_isBasedAtViewCentre(Agnts[agntIndex].owner)) {
          stats_setAgentBase(agntIndex);
        }
        break;
      case ACT_BTN_UNASSIGNED:
        if (ENT_ORDERS(Agnts[agntIndex].entity) & ORDERS_READY) {
          stats_toggleReady(agntIndex);
        }
        if (stats_isBasedAtViewCentre(Agnts[agntIndex].owner)) {
          stats_clearAgentBase(agntIndex);
        }
        break;
      case ACT_SPLIT:
        stats_splitUnit(agntIndex);
        redraw = 1;
        break;
      case ACT_PREVIOUS:
        agntIndex = stats_prevAgentByOwner(agntIndex);
        redraw = 1;
        break;
      case ACT_NEXT:
        agntIndex = stats_nextAgentByOwner(agntIndex);
        redraw = 1;
        break;
      case ACT_LEADER:
        if (ENT_PARTY(Agnts[agntIndex].entity) == NO_PARTY) {
          break;
        }
        stop_audio();
        CurMusicType = 0xFF;
        manage_settlementScreen(ENT_PARTY(Agnts[agntIndex].entity));
        if (Cancelled) {
          leave = 1;
          break;
        }
        owner = Agnts[agntIndex].owner;
        stats_openAgentDetail(agntIndex);
        if (Entities[owner].base.targetY == GfxRndSeed2 &&
            alignUp4(Entities[owner].base.targetX) == alignUp4(GfxRndSeed)) {
          ovc39_showAdvisorReport(ENT_PARTY(Agnts[agntIndex].entity));
        }
        break;
      case ACT_HELP:
        ovc50_runTextUi();
        redraw = 1;
        break;
      case ACT_NONE:
      case ACT_DONE:
        redraw = 1;
        leave = 1;
        break;
      }
    } while (!leave && !redraw);
  } while (!leave);

  if (!Cancelled) {
    stats_openCastlePanel();
    ovc41_closeMenu();
  }
}


/* 6386:22fd */

/* Open the action menu of the agent at screen (x, y); 0 when there is none. */
unsigned char stats_selectAgentAt(int x, int y)
{
  int index;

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
  register int row;

  MiceNeedsUpdate = 1;
  mem = stshAlloc(0xFA0FL);
  TextBlitDstSeg = FP_SEG(alignToSeg(mem));
  rect.y = 7;
  rect.h = 0xC2;
  rect.x = 8;
  rect.w = 0xE2;
  rect.seg = TextBlitDstSeg;
  driver_fillRect(rect.x, rect.y, rect.w, rect.h, 0, TextBlitDstSeg);
  blitGfx10(CUT(fullScreenGfxOfs), 0, 0, &rect, 0);
  blitGfxRect(CUT(nwpanel2Cut1Ofs), 0, 0, &rect, 0x10, 0);
  gfx = stshLoadGfx(FAR_T_AS(cte_t, Lbm_nwpanel1));
  calcSeasonPalette(gfx, palette);
  driver_fillRect(rect.x, rect.y, rect.w, rect.h, 0, SCREEN_SEG);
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
  CurMusicType = 0xFF;
  ScreenMode = 0;
}


/* 6386:24c2 */

/* Print `text` in the talk window, wrapping it over as many lines as it needs. */
void drawString(char far *text)
{
  brect_t rect;
  register unsigned shown;

  memcpy(&rect, &BlitRects[1], sizeof rect);
  if (ScreenMode == 1) {
    rect.y = 0x9C;
    rect.h = 0xBE;
  } else {
    rect.y = 0x75;
    if (GameRunning) {
      rect.h = 0x96;
    } else {
      rect.h = 0xB2;
    }
  }
  rect.x = 0x13;
  rect.w = 0xD7;
  TextBlitFlag = 1;
  TextBlitDstSeg = SCREEN_SEG;
  blitGfxRect(CUT(talkwin9Cut4Ofs), 0, 0, &rect, 0x10, 0);
  TextBlitX = 0x13;
  TextBlitY = rect.y;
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
