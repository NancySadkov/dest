/*
 * palette.c, overlay 40 - palette fades and the full-screen backdrop announcements (promotion, the
 * player's stronghold destroyed, the "you lose" screen).
 * original: 69c8:0000 - 69c8:0c6f (8 functions)
 *
 * A backdrop screen is a parallax landscape (back, two middle and two front layers) that
 * scrolls in the 144-line upper part of the screen, above a marble text panel with three
 * centred caption rows.
 */
#include "recovered.h"

/* The resource handles are stored as separate offset/segment words; these views read them as
   the far record pointers they are. */
#define CUT(ofsWord)            (*(cte_t far * far *)&(ofsWord))
#define CUT_TABLE(ofsWord, i)   (((cte_t far * far *)&(ofsWord))[i])

/* The BIOS tick counter at 0040:006C, reached through BDA_DailyTimeCounter. */
#define BIOS_TICKS              (**(int32_t far * far *)&BDA_DailyTimeCounter)

#define FONT03                  (*(unsigned char far * far *)&Font03)

#define BACKDROP_YOU_LOSE       4
#define CAPTION_COLOUR          0xF2
#define SCROLL_STEPS            0x77

/* 69c8:0000 */

/* Draw caption row `row` of the text panel, centred; when `text` is wider than the screen,
   `altText` (if any) is drawn instead.  In game the caption goes through demo_drawCaption. */
void palette_drawLabelRow(char far *text, char far *altText, unsigned char row, unsigned char colour)
{
  int16_t width;

  TextBlitFlag = 1;
  TextBlitDstSeg = 0xA000;
  if (GameRunning) {
    demo_drawCaption(text, row);
  } else {
    TextBlitX = 0;
    TextBlitY = row * 11 + 0x98;
    width = font_textWidth(text, FONT03);
    if (altText == NULL || width < 320) {
      TextBlitX += (uint16_t)(320 - width) >> 1;
    } else {
      text = altText;
      width = font_textWidth(text, FONT03);
      if (width < 320) {
        TextBlitX += (uint16_t)(320 - width) >> 1;
      }
    }
    BlitLetterType = 1;
    blitLabel(text, FONT03, 319, colour);
    BlitLetterType = 0;
  }
}


/* 69c8:011e */

/* Fade the screen from `palette` down to black in ten steps, one per BIOS tick. */
void palette_fadePaletteToBlack(unsigned char far *palette)
{
  int32_t tick;
  unsigned char pal[0x300];
  int16_t i;
  int16_t level;

  tick = BIOS_TICKS;
  for (level = 10; level >= 0; level--) {
    for (i = 0; i < 0x300; i++) {
      pal[i] = (uint16_t)(palette[i] * level) / 10;
    }
    vgaSetPalette8bit(pal);
    while (BIOS_TICKS == tick) {
    }
    tick = BIOS_TICKS;
  }
}


/* 69c8:01ac */

/* Fade the screen in from black to `palette` in ten steps, one per BIOS tick. */
void setSeasonPalette(unsigned char far *palette)
{
  int32_t tick;
  unsigned char pal[0x300];
  uint16_t i;
  uint16_t level;

  tick = BIOS_TICKS;
  for (level = 0; level <= 10; level++) {
    for (i = 0; i < 0x300; i++) {
      pal[i] = (uint16_t)(palette[i] * level) / 10;
    }
    vgaSetPalette8bit(pal);
    while (BIOS_TICKS == tick) {
    }
    tick = BIOS_TICKS;
  }
}


/* 69c8:023a */

/* The palette of backdrop `backdrop` with colours 0xBB..0xFF (the text panel) replaced by the
   marble panel's, colours 0xF4..0xF7 of which come from the NWPANEL1 palette. */
unsigned char far *palette_loadBackdropPalette(unsigned char backdrop)
{
  unsigned char far *pal;
  unsigned char panel[0xCF];

  pal = stshLoadGfx(CUT(marbleCut1Ofs));
  _fmemmove(panel, pal + 0xBB * 3, sizeof(panel));
  pal = stshLoadGfx(*(cte_t far * far *)&Lbm_nwpanel1);
  _fmemmove(panel + (0xF4 - 0xBB) * 3, pal + 0xE4 * 3, 4 * 3);
  if (backdrop == BACKDROP_YOU_LOSE) {
    pal = stshLoadGfx(CUT(youlose1Cut1Ofs));
  } else {
    pal = stshLoadGfx(CUT_TABLE(back03Cut1Ofs, backdrop));
  }
  _fmemmove(pal + 0xBB * 3, panel, sizeof(panel));
  return pal;
}


/* 69c8:0317 */

/* Fade the screen in (fadeIn != 0) or out with the current season's NWPANEL1 palette. */
void palette_loadSeasonPalette(char fadeIn)
{
  unsigned char far *src;
  unsigned char pal[0x300];

  src = stshLoadGfx(*(cte_t far * far *)&Lbm_nwpanel1);
  calcSeasonPalette(src, pal);
  if (fadeIn) {
    setSeasonPalette(pal);
  } else {
    palette_fadePaletteToBlack(pal);
  }
}


/* 69c8:0373 */

/* Draw the parallax layers of backdrop `backdrop` into the buffer of `rect`, the middle layers
   scrolled by half of `scroll`, the front layers by all of it, then show it. */
void palette_drawBackdrop(unsigned char backdrop, int16_t scroll, brect_t far *rect)
{
  blitLoadRleGfx(CUT_TABLE(back03Cut2Ofs, backdrop), MK_FP(rect->seg, 0));
  blitGfx10(CUT_TABLE(midgrnd5Cut1Ofs, backdrop), -(scroll >> 1), 0, rect, 0);
  blitGfx10(CUT_TABLE(midgrnd5Cut2Ofs, backdrop), -(scroll >> 1) + 0xDC, 0, rect, 0);
  blitGfx10(CUT_TABLE(strong4Cut1Ofs, backdrop), -scroll, 0, rect, 0);
  blitGfx10(CUT_TABLE(strong4Cut2Ofs, backdrop), -scroll + 0x118, 0, rect, 0);
  blitRect(rect);
}


/* 69c8:047f */

/* Drain pending keyboard and mouse input, then clear the mouse-button latches. */
void palette_flushInput(void)
{
  char pending;

  do {
    pending = 0;
    if (biosKeyAvail()) {
      gameProcessKey();
      pending = 1;
    }
    if (miceButtonsStates()) {
      pending = 1;
    }
  } while (pending);
  rightButtonLatch = 0;
  middleButtonLatch = 0;
}


/* 69c8:04c6 */

/* Show backdrop screen `backdrop` with the captions of `format`:
     0, 1  the promotion announcement: `name` takes the rank `detail` (valor / city management);
     2, 3  the two "your desire to destroy him..." / "you will be promoted..." texts;
     4, 6  "<name> stronghold destroyed";
     5     "<name> stronghold destroyed" and the congratulations.
   The landscape scrolls for a while (backdrop 4, "you lose", is a still picture), then the
   screen waits for a click on the button or Enter.  Returns 2 when the player cancelled with
   Escape or the right button. */
unsigned char palette_showBackdropScreen(char backdrop, char far *name, char far *detail, unsigned char format)
{
  uint16_t mouseX;
  uint16_t mouseY;
  int32_t tick;
  char far *lines[15] = {
    "On this day it was declared to all the Realms",
    "that %s shall henceforth hold the rank of",
    "%s, in recognition of valor on the field of battle.",
    "%s, in recognition for city management.",
    "Your desire to destroy him and",
    "gain revenge inspires you to new heights",
    "You will be promoted to ever-greater ranks",
    "of nobility. You will truly be the master",
    "of your...",
    "Your desire to destroy him and gain revenge",
    "inspired you to seek a life of glory and",
    "adventure.",
    "%s stronghold destroyed",
    "Congratulations, you have achieved your objective.",
    "of adventure and glory."
  };
  /* shorter variants, used when the line does not fit the screen */
  char far *shortLines[4] = {
    "",
    "that %s shall hold the rank of",
    "%s, for valor in battle.",
    "%s, for city management."
  };
  /* the backdrop's off-screen buffer (an array, so initialised like the original) */
  brect_t rect[1] = { { 0, 0, 319, 143, 0xA000 } };
  void far *stashMem;
  unsigned char far *palette;
  unsigned char result;
  char countdown;
  char step;
  char line1[256];
  char line2[256];
  register uint16_t key;
  register int16_t scroll;

  result = 0;
  stop_audio();
  palette_flushInput();
  draw_freeRingBuffers();
  MiceUnkState = 0;
  stashMem = stshAlloc(0xFA0FL);
  rect->seg = FP_SEG(alignToSeg(stashMem));
  if (!GameRunning) {
    palette_loadSeasonPalette(0);
  }
  MiceNeedsUpdate = 1;
  driver_fillRect(0, 0, 319, 199, 0xEC, 0xA000);
  blitLoadRleGfx(CUT(marbleCut2Ofs), MK_FP(0xA000, 320 * 144));
  if (backdrop == 2) {
    step = 2;
  } else {
    step = -2;
  }
  if (backdrop == BACKDROP_YOU_LOSE) {
    blitLoadRleGfx(CUT(youlose1Cut2Ofs), MK_FP(0xA000, 0));
  } else if (step < 0) {
    palette_drawBackdrop(backdrop, 0xEF, rect);
  } else {
    palette_drawBackdrop(backdrop, 0, rect);
  }
  palette = palette_loadBackdropPalette(backdrop);
  if (format == 4) {
    CurMusicType = MUS_CUE16;
  } else if (format != 0 && format != 6) {
    CurMusicType = MUS_CUEX2B;
  } else {
    CurMusicType = MUS_CUE2;
  }
  play_sfx(CurMusicType, 0);
  setSeasonPalette(palette);

  if (format == 2) {
    palette_drawLabelRow(lines[4], lines[4], 0, CAPTION_COLOUR);
    palette_drawLabelRow(lines[5], lines[5], 1, CAPTION_COLOUR);
    palette_drawLabelRow(lines[14], lines[5], 2, CAPTION_COLOUR);
  } else if (format == 3) {
    palette_drawLabelRow(lines[6], lines[6], 0, CAPTION_COLOUR);
    palette_drawLabelRow(lines[7], lines[7], 1, CAPTION_COLOUR);
    palette_drawLabelRow(lines[8], lines[8], 2, CAPTION_COLOUR);
  } else if (format == 4 || format == 6) {
    sprite_capitalize(line2, name);
    palette_drawLabelRow(stsprintf(line1, lines[12], line2), NULL, 1, CAPTION_COLOUR);
  } else if (format == 5) {
    sprite_capitalize(line2, name);
    palette_drawLabelRow(stsprintf(line1, lines[12], line2), NULL, 0, CAPTION_COLOUR);
    palette_drawLabelRow(lines[13], NULL, 1, CAPTION_COLOUR);
  } else {
    palette_drawLabelRow(lines[0], lines[0], 0, CAPTION_COLOUR);
    palette_drawLabelRow(stsprintf(line1, lines[1], name),
                       stsprintf(line2, shortLines[1], name), 1, CAPTION_COLOUR);
    palette_drawLabelRow(stsprintf(line1, lines[format + 2], detail),
                       stsprintf(line2, shortLines[format + 2], detail), 2, CAPTION_COLOUR);
  }

  palette_flushInput();
  init2_clearButtonLatches();
  tick = BIOS_TICKS;
  if (backdrop == BACKDROP_YOU_LOSE) {
    if (inputUpdate(0xB4) >= 2) {
      result = 2;
    }
    goto done;
  }

  if (step < 0) {
    scroll = 0xEE;
  } else {
    scroll = 1;
  }
  countdown = SCROLL_STEPS;
  while (countdown--) {
    if (scroll == 100 && format == 2) {
      /* half way through, the second part of the text */
      blitLoadRleGfx(CUT(marbleCut2Ofs), MK_FP(0xA000, 320 * 144));
      palette_drawLabelRow(lines[9], lines[9], 0, CAPTION_COLOUR);
      palette_drawLabelRow(lines[10], lines[10], 1, CAPTION_COLOUR);
      palette_drawLabelRow(lines[11], lines[11], 2, CAPTION_COLOUR);
    }
    palette_drawBackdrop(backdrop, scroll, rect);
    if (biosKeyAvail()) {
      key = gameProcessKey();
      if (key == KEY_ESC) {
        result = 2;
        break;
      }
      if (key == KEY_ENTER) {
        break;
      }
    }
    if (init2_updateMouseButtons()) {
      break;
    }
    if (rightButtonLatch) {
      result = 2;
      break;
    }
    do {
      audio_scheduleAmbient();
    } while (BIOS_TICKS == tick);
    tick = BIOS_TICKS;
    scroll += step;
  }
  if (step > 0) {
    palette_drawBackdrop(backdrop, 0xEF, rect);
  } else {
    palette_drawBackdrop(backdrop, 0, rect);
  }
  palette_flushInput();
  rightButtonLatch = 0;
  if (format == 2 || format == 3) {
    TextBlitCycle = BIOS_TICKS;
    if (!result) {
      result = inputUpdate(0x48);
    }
    goto done;
  }

  /* wait for the OK button, Enter or Escape */
  blitLoadRleGfx(CUT(far_t_2000_d3e4), MK_FP(0xA000, 0xE908));
  MiceProcessed = 0;
  miceBlitRect(&BlitRects[1]);
  for (;;) {
    audio_scheduleAmbient();
    if (init2_pollMouse(&mouseX, &mouseY) && mouseX >= 0x88 && mouseY >= 0xBA &&
        mouseX <= 0xD5 && mouseY <= 0xC5) {
      break;
    }
    if (rightButtonLatch) {
      result = 2;
      break;
    }
    if (biosKeyAvail()) {
      key = gameProcessKey();
      if (key == KEY_ESC) {
        result = 2;
        break;
      }
      if (key == KEY_ENTER) {
        break;
      }
    }
  }

done:
  miceRestoreArea(&BlitRects[1]);
  clearMiceProcessed();
  stshFree(stashMem);
  palette = palette_loadBackdropPalette(backdrop);
  palette_fadePaletteToBlack(palette);
  stop_audio();
  CurMusicType = AUDIO_NONE;
  init_drawMenuScreen();
  if (!GameRunning) {
    palette_loadSeasonPalette(1);
  }
  ui_drawLeaderPanel();
  fight_closeMenu();
  miceBlitRect(&BlitRects[1]);
  return result;
}
