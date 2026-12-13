/*
 * ovc42_demo.c - the self-running demo shown from the title screen: the intro animation and
 * logos, a scripted tour of a small settlement with captions and unit stat pages, and the
 * closing credits.
 * original: 6d7a:0000 - 6d7a:2069 (12 functions)
 *
 * Every step can be cut short: Esc or the right button cancels the whole demo (the wait
 * helpers return INPUT_ESCAPE), Enter or the left button only skips the current pause.
 */
#include "recovered.h"

/* Results of the wait helpers (ovc42_waitKeyOrClick, ovc42_waitAnimated, inputUpdate and the
   FLI players). */
#define INPUT_TIMEOUT   0
#define INPUT_CONFIRM   1
#define INPUT_ESCAPE    2

/* ovc42_endDemo's `how`. */
#define DEMO_FINISHED   0       /* ran to the end: no message, no palette reload */
#define DEMO_CANCELLED  1       /* cancelled during the map tour: "Demo cancelled." */
#define DEMO_NO_FADE    2       /* cancelled on the backdrop screen: the palette is already out */
#define DEMO_QUIET      3       /* cancelled during an animation or picture: no message */

#define KEY_ESCAPE      0x011B
#define KEY_ENTER       0x1C0D

#define NO_PARTY        0xFF
#define NO_CLASS        0xFF
#define NO_LEADER       0xFF    /* setCellUnit: the cell belongs to nobody */
#define PALETTE_BYTES   0x300
#define TEXT_COLOUR     0xE0
#define FLI_DEMO_INTRO  0x184   /* stash file of the intro animation */
#define BACKDROP_DEMO   4

/* Map position of the demo settlement (cursor coordinates). */
#define TOWN_X          0x48
#define TOWN_Y          0x24

#define VGA_SEG         0xA000
#define SCREEN_PIXELS   0xFA00u
#define VGA_AT(x, y)    ((unsigned char far *)MK_FP(VGA_SEG, (y) * 320 + (x)))

#define BIOS_TICKS      (**(unsigned long far * far *)&BDA_DailyTimeCounter)
#define LAST_INPUT_TICK (*(unsigned long far *)&InputEventTime)
/* The resource handles are stored as separate offset/segment words. */
#define RES(ofsWord)    (*(void far * far *)&(ofsWord))

/* Entity record fields the struct cannot name (see ovc15_sprite.c). */
#define ENT_EXP(e)      (*(long far *)&(e)->health)     /* +0x10: experience */
#define ENT_FLAGS(e)    AGNT_WORD(e, frames, 3)          /* +0x16 */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)         /* +0x1a: owning leader */

/* The generic agent record's default level and class (see agntG_t.shortName). */
#define GDATA_LEVEL(g)  ((g)->shortName[0])
#define GDATA_CLASS(g)  ((unsigned char)(g)->shortName[3])
/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS    ((uint32_t (far *)[37])expThresholds)
/* BuildingTypes[t] byte +0x1e: added to the type to grow the building to its next stage. */
#define BLD_GROWTH(t)   BLD_FIELD(&BuildingTypes[t], halfWidth, 0)

/* Ends the demo the `how` way and reports it cancelled when `result` says Esc / right button. */
#define CANCEL_ON_ESCAPE(result, how, palette)                  \
  if ((unsigned char)(result) >= INPUT_ESCAPE) {                \
    ovc42_endDemo(how, palette);                                \
    return 1;                                                   \
  }


/* 6d7a:0000 */

/* Wait up to `timeout` ticks for a key or a click.  Returns INPUT_ESCAPE for Esc or the right
   button, INPUT_CONFIRM for Enter or the left button, INPUT_TIMEOUT otherwise. */
unsigned char ovc42_waitKeyOrClick(unsigned long timeout)
{
  unsigned long start;
  unsigned key;

  start = BIOS_TICKS;
  MiceNeedsUpdate = 1;
  do {
    if (biosKeyAvail()) {
      key = gameProcessKey();
      if (key == KEY_ESCAPE) {
        return INPUT_ESCAPE;
      }
      if (key == KEY_ENTER) {
        return INPUT_CONFIRM;
      }
    }
    if (init2_updateMouseButtons() || rightButtonLatch) {
      if (rightButtonLatch) {
        return INPUT_ESCAPE;
      }
      return INPUT_CONFIRM;
    }
  } while (attact_tickDelta(start) < timeout);
  return INPUT_TIMEOUT;
}


/* 6d7a:009b */

/* Let the map run for up to `ticks` ticks (redrawing it on every BIOS tick) or until a click or
   key confirms.  Returns the draw_pollConfirm result (INPUT_TIMEOUT on timeout). */
char ovc42_waitAnimated(unsigned char ticks)
{
  char miceShown;
  char confirm;

  TextBlitCycle = BIOS_TICKS;
  rightButtonLatch = 0;
  if (MiceNeedsUpdate) {
    miceBlitRect(&BlitRects[1]);
    miceShown = 1;
  } else {
    miceShown = 0;
  }
  while (draw_pollConfirm()) {
  }
  do {
    if (BIOS_TICKS != LAST_INPUT_TICK) {
      LAST_INPUT_TICK = BIOS_TICKS;
      draw_redrawAll();
    }
    confirm = draw_pollConfirm();
  } while (confirm == 0 && attact_tickDelta(TextBlitCycle) < ticks);
  if (miceShown) {
    miceRestoreArea(&BlitRects[1]);
  }
  return confirm;
}


/* 6d7a:0190 */

/* Ends the demo: reports a cancellation, fades out with `palette` (or reloads the season
   palette when there is none), restores the title screen and drops the demo game. */
void ovc42_endDemo(char how, unsigned char far *palette)
{
  if (how != DEMO_FINISHED && how != DEMO_QUIET) {
    ovc42_drawTextRow("Demo cancelled.", 0);
    inputUpdate(9);
  }
  if (how != DEMO_NO_FADE) {
    if (palette == NULL) {
      ovc40_loadSeasonPalette(0);
    } else {
      ovc40_fadePaletteToBlack(palette);
    }
  }
  miceRestoreArea(&BlitRects[1]);
  init_drawMenuScreen();
  GameRunning = 0;
  blitGfxRect(RES(nwpanel2Cut1Ofs), 0, 0, &BlitRects[1], 0x10, 0);
  blitLoadRleGfx(RES(GMenuGfxOfs), VGA_AT(239, 7));
  blitLoadRleGfx(RES(panel01Cut3Ofs), VGA_AT(221, 157));
  mapViewActive = 0;
  SaveAuto = 0;
  AgntFlag1 = 0;
  freeGameResources();
  CurMusicType = 0xff;
  CurSfxType3 = 0xff;
  stop_audio();
  if (how != DEMO_FINISHED) {
    ovc40_loadSeasonPalette(1);
  }
}


/* 6d7a:02ab */

/* Moves every computer-controlled entity that belongs to a leader off the map (to 0,0). */
void ovc42_clearDemoEntities(void)
{
  int i;

  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) != NO_PARTY && AgntGs[Entities[i].base.gindex].ai) {
      Entities[i].base.x = 0;
      Entities[i].base.y = 0;
    }
  }
}


/* 6d7a:033e */

/* Draws the stat page of a made-up unit of generic type `gindex` owned by leader `party`
   (`level` 0 = the type's default level; `flag` sets the entity's status bit 0), fading in with
   `palette`. */
void ovc42_showAgentStats(unsigned char gindex, unsigned char party, char flag,
                          unsigned char far *palette, unsigned char level)
{
  brect_t rect;
  agnt_t agnt;
  entity_t ent;

  draw_freeRingBuffers();
  memcpy(&rect, &BlitRects[1], sizeof rect);
  rect.h = 150;                 /* only the upper part of the talk window */
  blitGfxRect(RES(talkwin9Cut1Ofs), 0, 0, &rect, 0x10, 0);
  _fmemset(&agnt, 0, sizeof agnt);
  _fmemset(&ent, 0, sizeof ent);
  agnt.gdata = &AgntGs[gindex];
  agnt.entity = &ent;
  ent.base.gindex = gindex;
  ent.base.animFrame = 1;
  ENT_PARTY(&ent.base) = party;
  agnt.faction = AgntGs[gindex].ai;
  agnt.strength = AgntGs[gindex].strength;
  if (flag) {
    ENT_FLAGS(&ent.base) |= 1;
  }
  if (level) {
    ent.base.level = level;
    agnt.strength += level * 3;
  } else {
    ent.base.level = GDATA_LEVEL(&AgntGs[gindex]);
  }
  agnt.strengthMax = agnt.strength;
  if (GDATA_CLASS(&AgntGs[gindex]) == NO_CLASS) {
    ENT_EXP(&ent.base) = expThresholds[ent.base.level - 1];
  } else {
    ENT_EXP(&ent.base) = EXP_BY_CLASS[GDATA_CLASS(&AgntGs[gindex])][ent.base.level - 1];
  }
  if (ENT_EXP(&ent.base) == 0) {
    ENT_EXP(&ent.base) = 100;
  }
  drawAgntStats(&agnt, palette);
}


/* 6d7a:04f2 */

/* Scatters random buildings over the free cells around the cursor (thinning them out far to
   the left) and spawns an occasional unit of leader `party` there. */
void ovc42_populateArea(unsigned char party)
{
  int dx;
  int dy;
  unsigned char unitTypes[14] = {
    0x07, 0x28, 0x25, 0x34, 0x35, 0x01, 0x02, 0x03, 0x2E, 0x2F, 0x30, 0x1C, 0x1F, 0x71
  };
  unsigned char spawnTypes[8] = { 0x00, 0x01, 0x02, 0x03, 0x05, 0x08, 0x0A, 0x0B };
  int x;
  int y;

  for (dx = -20; dx <= 10; dx++) {
    for (dy = -20; dy <= 2; dy++) {
      x = GfxRndSeed + dx;
      y = GfxRndSeed2 + dy;
      if (dx >= -10 || !randBelow(3)) {
        if (y == TOWN_Y && alignUp4(x) == alignUp4(TOWN_X)) {
          continue;
        }
        if (GfxRndSeed2 == y && (int)GfxRndSeed - 1 <= x && (int)GfxRndSeed + 1 >= x) {
          continue;
        }
        if ((char)constr_checkPlacement(x, y)) {
          GUnitGrid[x][y] = unitTypes[randBelow(14)];
          if (!randBelow(5)) {
            ovc15_spawnEntity(x, y, x, y, spawnTypes[randBelow(8)], 1, party);
          }
        }
      }
    }
  }
}


/* 6d7a:0643 */

/* Grows every building around the cursor to its next stage. */
void ovc42_growBuildings(void)
{
  int unit;
  unsigned char bldType;
  int dy;
  int x;
  int y;
  int dx;

  for (dx = -10; dx <= 10; dx++) {
    for (dy = -20; dy <= 2; dy++) {
      x = GfxRndSeed + dx;
      y = GfxRndSeed2 + dy;
      if ((char)constr_checkPlacement(x, y)) {
        unit = GUnitGrid[x][y];
        bldType = GUnits[unit].bldType;
        if (BLD_GROWTH(bldType)) {
          GUnitGrid[x][y] = bldType + BLD_GROWTH(bldType);
        }
      }
    }
  }
}


/* 6d7a:0736 */

/* Copies palette entries 80..159 to 176..255 and moves the screen's pixels in 80..159 there,
   freeing the lower range for the next picture. */
void ovc42_shiftScreenColours(unsigned char far *palette)
{
  unsigned char px;
  unsigned i;

  _fmemmove(palette + 0x210, palette + 0xF0, 0xF0);
  for (i = 0; i < SCREEN_PIXELS; i++) {
    px = *(unsigned char far *)MK_FP(VGA_SEG, i);
    if (px >= 0x50 && px <= 0x9F) {
      *(unsigned char far *)MK_FP(VGA_SEG, i) = px + 0x60;
    }
  }
}


/* 6d7a:078f */

/* Draws caption row `row` of the demo text panel; row 0 first clears the panel. */
void ovc42_drawTextRow(char far *text, unsigned char row)
{
  void far *font;
  brect_t rect = { 0, 152, 319, 199, VGA_SEG };

  if (!row) {
    blitGfx10(RES(fullScreenGfxOfs), 0, 0, &rect, 0);
  }
  TextBlitY = row * 13 + 158;
  TextBlitX = 11;
  font = stshLoadGfx(RES(demfont1FontOfs));
  TextBlitDstSeg = VGA_SEG;
  blitLabel((unsigned char far *)text, font, 319, TEXT_COLOUR);
  TextBlitCycle = BIOS_TICKS;
}


/* 6d7a:0850 */

/* Draws caption row `row` of a backdrop screen in the demo font (ovc40_drawLabelRow while a
   game runs). */
void ovc42_drawCaption(char far *text, unsigned char row)
{
  void far *font;

  BlitLetterType = 1;
  TextBlitY = row * 13 + 156;
  TextBlitX = 11;
  font = stshLoadGfx(RES(demfont1FontOfs));
  blitLabel((unsigned char far *)text, font, 319, TEXT_COLOUR);
  TextBlitCycle = BIOS_TICKS;
  BlitLetterType = 0;
}


/* 6d7a:08df */

/* Runs the demo.  Returns 1 when the user cancelled it, 0 when it ran to the end. */
unsigned char run_demo(void)
{
  unsigned char mindark;
  unsigned char nasher;
  unsigned char fordor;
  unsigned char kaunas;
  unsigned char raider;
  void far *gfx;
  unsigned char palette[PALETTE_BYTES];
  int dx;
  int dy;

  srand8(100);
  MenuMode = 0;
  Difficulty = 0;
  worldIndex = 0;
  GameRunning = 1;
  init_resetGameState();
  GameRunning = 0;
  srand8(0xda);

  /* The demo settlement and its three good leaders. */
  demoCenterX = 0x58;
  demoCenterY = 0x24;
  nasher = ovc30_spawnLeaders(10, 1, 2, 100);
  GfxRndSeed = demoCenterX;
  GfxRndSeed2 = demoCenterY;
  strcpy(GLeaderSheets[nasher]->nameText, "Nasher");
  fordor = ovc30_spawnLeaders(10, 1, 2, 100);
  strcpy(GLeaderSheets[fordor]->nameText, "Fordor");
  kaunas = ovc30_spawnLeaders(10, 1, 2, 100);
  strcpy(GLeaderSheets[kaunas]->nameText, "Kaunas");
  ovc42_populateArea(nasher);
  for (dx = -2; dx <= 2; dx++) {
    for (dy = -1; dy <= 0; dy++) {
      setCellUnit(dx + TOWN_X, dy + TOWN_Y, 0, NO_LEADER);
    }
  }
  setCellUnit(0x49, 0x24, 0x40, NO_LEADER);
  setCellUnit(0x47, 0x23, 0x3e, NO_LEADER);
  setCellUnit(0x46, 0x23, 0x26, NO_LEADER);
  setCellUnit(GfxRndSeed, GfxRndSeed2, 0, NO_LEADER);
  setCellUnit(GfxRndSeed - 1, GfxRndSeed2, 0x8c, NO_LEADER);
  ovc30_spawnLeaders(4, 1, 1, 100);
  mindark = ovc30_spawnLeaders(0x1a, 1, 1, 100);
  strcpy(GLeaderSheets[mindark]->nameText, "Mindark");
  ovc15_spawnEntity(TOWN_X, TOWN_Y, TOWN_X, TOWN_Y, 1, 1, 1);
  ovc15_spawnEntity(TOWN_X, TOWN_Y, TOWN_X, TOWN_Y, 2, 1, 1);
  ovc15_spawnEntity(TOWN_X, TOWN_Y, TOWN_X, TOWN_Y, 2, 1, 1);
  ovc15_spawnEntity(TOWN_X, TOWN_Y, TOWN_X, TOWN_Y, 0xb, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 1, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 10, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 1, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 8, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 1, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 3, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 5, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 10, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 5, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 1, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 5, GfxRndSeed2, GfxRndSeed - 1, GfxRndSeed2, 0, 1, 1);
  GfxRndSeed -= 0x10;

  /* The intro animation and the logo. */
  _fmemset(palette, 0, PALETTE_BYTES);
  vgaSetPalette8bit(palette);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  fmFree();
  play_sfx(0x89, 0);
  CANCEL_ON_ESCAPE(ovc43_playArchiveFli(RES(l9Cut4Ofs), palette, 2), DEMO_QUIET, palette);
  CANCEL_ON_ESCAPE(ovc42_waitKeyOrClick(72), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);
  gfx = stshLoadGfx(RES(ssilogoCut1Ofs));
  memcpy(palette, gfx, PALETTE_BYTES);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  blitLoadRleGfx(RES(ssilogoCut2Ofs), VGA_AT(0, 0));
  setSeasonPalette(palette);
  CANCEL_ON_ESCAPE(ovc42_waitKeyOrClick(72), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);
  fmFree();
  play_sfx(0x2e, 3);
  GameRunning = 1;
  init_drawMenuScreen();
  gfx = stshLoadGfx(RES(Lbm_nwpanel1));
  calcSeasonPalette(gfx, palette);
  ovc42_shiftScreenColours(palette);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  CANCEL_ON_ESCAPE(ovc43_playFli(FLI_DEMO_INTRO, palette), DEMO_QUIET, palette);
  CANCEL_ON_ESCAPE(ovc42_waitKeyOrClick(16), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);

  /* The tour of the settlement. */
  init_drawMenuScreen();
  ui_drawLeaderPanel();
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  ovc42_placeDemoAgents();
  ovc42_drawTextRow("A new land lies before you. Choose carefully", 0);
  ovc42_drawTextRow("where you settle.", 1);
  ovc40_loadSeasonPalette(1);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  GfxRndSeed += 4;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  GfxRndSeed += 4;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  GfxRndSeed += 4;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  ovc42_drawTextRow("Your goal: Create a thriving community.", 0);
  ovc42_drawTextRow("Balance building, money, and food production", 1);
  ovc42_drawTextRow("to keep your people happy.", 2);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  GfxRndSeed += 4;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(75), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);

  /* The characters. */
  ovc40_loadSeasonPalette(0);
  ovc42_drawTextRow("Your world will be filled with a full range", 0);
  ovc42_drawTextRow("of official D&D@ game characters.", 1);
  ovc42_showAgentStats(0, nasher, 0, palette, 0);
  miceBlitRect(&BlitRects[1]);
  MiceUnkState = 0;
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(60), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  ovc42_showAgentStats(3, fordor, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  ovc42_showAgentStats(8, kaunas, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  ovc42_showAgentStats(1, kaunas, 0, palette, 12);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);

  /* The monsters. */
  ovc42_drawTextRow("You are not alone in this pristine land.", 0);
  ovc42_drawTextRow("Official D&D@ game monsters will fight to", 1);
  ovc42_drawTextRow("destroy your city.", 2);
  ovc42_showAgentStats(0x15, mindark, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  ovc42_showAgentStats(0x24, mindark, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  ovc42_showAgentStats(0xe, mindark, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(50), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);

  /* A battle at a castle. */
  ui_drawLeaderPanel();
  GfxRndSeed = 0x68;
  GfxRndSeed2 = 0x10;
  setCellUnit(GfxRndSeed, GfxRndSeed2, 0, NO_LEADER);
  setCellUnit(GfxRndSeed - 1, GfxRndSeed2, 0x86, NO_LEADER);
  ovc15_spawnEntity(GfxRndSeed - 2, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 0xd, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 2, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 0x21, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 2, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 0x16, 1, 1);
  ovc15_spawnEntity(GfxRndSeed - 2, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 7, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 1, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 1, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 0, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 0, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 3, 1, 1);
  ovc15_spawnEntity(GfxRndSeed + 1, GfxRndSeed2, GfxRndSeed, GfxRndSeed2, 5, 1, 1);
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  ovc42_drawTextRow("Force and fury meet magic spells as battles", 0);
  ovc42_drawTextRow("play out in the courtyards of mighty castles.", 1);
  ovc40_loadSeasonPalette(1);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(160), DEMO_CANCELLED, NULL);
  ovc40_loadSeasonPalette(0);
  miceRestoreArea(&BlitRects[1]);

  /* The town grows. */
  ovc42_clearDemoEntities();
  GfxRndSeed = 0x58;
  GfxRndSeed2 = 0x24;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  ovc42_drawTextRow("Your people will fight bravely and work", 0);
  ovc42_drawTextRow("hard. Your city will grow...", 1);
  ovc40_loadSeasonPalette(1);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  ovc42_growBuildings();
  ovc42_drawTextRow("and grow...", 2);
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(50), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  ovc42_growBuildings();
  ovc42_drawTextRow("                     and grow...", 2);
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(100), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);

  /* Mindark. */
  ovc40_loadSeasonPalette(0);
  ovc42_drawTextRow("But beware the evil Mindark, whose", 0);
  ovc42_drawTextRow("hordes destroyed your homeland long ago.", 1);
  ovc42_showAgentStats(0x29, mindark, 1, palette, 0);
  miceBlitRect(&BlitRects[1]);
  MiceUnkState = 0;
  CANCEL_ON_ESCAPE(inputUpdate(120), DEMO_CANCELLED, palette);
  miceRestoreArea(&BlitRects[1]);
  ovc40_fadePaletteToBlack(palette);
  CANCEL_ON_ESCAPE(ovc40_showBackdropScreen(BACKDROP_DEMO, "", "", 2), DEMO_NO_FADE, NULL);
  miceRestoreArea(&BlitRects[1]);

  /* The stronghold. */
  demoCenterX = 0x58;
  demoCenterY = 0x1e;
  raider = ovc30_spawnLeaders(0xb, 1, 2, 100);
  GfxRndSeed = demoCenterX;
  GfxRndSeed2 = demoCenterY + 2;
  ovc42_populateArea(nasher);
  setCellUnit(GfxRndSeed - 1, GfxRndSeed2 - 2, 0, raider);
  setCellUnit(GfxRndSeed, GfxRndSeed2 - 2, 0, raider);
  setCellUnit(GfxRndSeed + 1, GfxRndSeed2 - 2, 0, raider);
  setCellUnit(GfxRndSeed - 2, GfxRndSeed2 - 2, 0x8b, raider);
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  ovc40_loadSeasonPalette(1);
  ovc42_drawTextRow("If you lead with wisdom and cunning...", 0);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(60), DEMO_CANCELLED, NULL);
  GfxRndSeed2--;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceRestoreArea(&BlitRects[1]);
  ovc42_drawTextRow("If you fight with valor and guile...", 1);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(60), DEMO_CANCELLED, NULL);
  GfxRndSeed2--;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(0);
  miceRestoreArea(&BlitRects[1]);
  ovc42_drawTextRow("You will truly be master of your...", 2);
  miceBlitRect(&BlitRects[1]);
  CANCEL_ON_ESCAPE(ovc42_waitAnimated(60), DEMO_CANCELLED, NULL);
  miceRestoreArea(&BlitRects[1]);
  ovc40_loadSeasonPalette(0);

  /* The title animation and the credits. */
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  freeLeaderData();
  CANCEL_ON_ESCAPE(ovc43_playArchiveFli(RES(sky06FliOfs), palette, 4), DEMO_QUIET, palette);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(ovc42_waitKeyOrClick(48), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);
  gfx = stshLoadGfx(RES(cred01Cut1Ofs));
  memcpy(palette, gfx, PALETTE_BYTES);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  blitLoadRleGfx(RES(cred01Cut2Ofs), VGA_AT(0, 0));
  setSeasonPalette(palette);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(180), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);
  gfx = stshLoadGfx(RES(cred02Cut1Ofs));
  memcpy(palette, gfx, PALETTE_BYTES);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  blitLoadRleGfx(RES(cred02Cut2Ofs), VGA_AT(0, 0));
  setSeasonPalette(palette);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(180), DEMO_QUIET, palette);
  ovc40_fadePaletteToBlack(palette);
  gfx = stshLoadGfx(RES(cred03Cut1Ofs));
  memcpy(palette, gfx, PALETTE_BYTES);
  driver_fillRect(0, 0, 319, 199, 0, VGA_SEG);
  blitLoadRleGfx(RES(cred03Cut2Ofs), VGA_AT(0, 0));
  setSeasonPalette(palette);
  TextBlitCycle = BIOS_TICKS;
  CANCEL_ON_ESCAPE(inputUpdate(180), DEMO_QUIET, palette);
  ovc42_endDemo(DEMO_FINISHED, palette);
  GameRunning = 0;
  CurMusicType = 0xff;
  CurSfxType3 = 0xff;
  return 0;
}


/* 6d7a:1f25 */

/* Moves the leaders' agents to their demo positions (the first good leader's and the second's,
   then the class-1 and class-11 agents) and draws them. */
void ovc42_placeDemoAgents(void)
{
  unsigned char placed;
  int i;

  placed = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].gdata->type == 2) {
      if (!placed) {
        Agnts[i].x = 0x2b;
        Agnts[i].y = 2;
      } else {
        Agnts[i].x = 0x6e;
        Agnts[i].y = 0xb;
      }
      placed = 1;
    } else if (Agnts[i].gdata->type == 1) {
      Agnts[i].x = 0x3d;
      Agnts[i].y = 0x12;
    } else if (Agnts[i].gdata->type == 0xb) {
      Agnts[i].x = 0x56;
      Agnts[i].y = 0x14;
    }
  }
  agnt_drawCursorFrame();
  agnt_drawCursorFrame();
  agnt_drawCursorFrame();
  agnt_drawCursorFrame();
}
