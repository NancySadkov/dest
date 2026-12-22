/*
 * font.c, overlay 03 - proportional fonts: building them from LBM sheets, drawing text into the
 * 320x200 buffer at TextBlitX/TextBlitY, and the message box with its input wait.
 * original: 302d:0000 - 302d:0aef (15 functions)
 *
 * A font sheet holds the 96 glyphs of 0x20..0x7f in rows separated by 0xFF marker pixels:
 * row 1 of the sheet is a column of markers whose length gives the glyph height, and in each
 * glyph row a marker pixel ends every glyph.
 */
#include "recovered.h"

#define SCREEN_W        320
#define SCREEN_H        200
#define VGA_SEG         0xA000
#define MARK            0xFF    /* separator pixel of a font sheet */
#define SHEET_SIZE      64000u

/* Borland's MK_FP: a _seg pointer plus a near offset (st_compat.h replaces MK_FP) */
#define SEG_OFS(seg, ofs)   ((char _seg *)(seg) + (char near *)(ofs))

/* the BIOS tick counter (0040:006C) and the last tick the input loops reacted to */
#define BIOS_TICKS          (*FAR_T_AS(uint32_t, BDA_DailyTimeCounter))
#define LAST_INPUT_TICK     (*(uint32_t far *)&InputEventTime)

/* message box: text area of the panel at the bottom left of the screen */
#define MSG_LEFT        0x1D
#define MSG_TOP         0x9C
#define MSG_RIGHT       0xCF
#define MSG_BOTTOM      199
#define MSG_LINE_H      11
#define MSG_COLOUR      0xED


/* 302d:0000 */

/* Copy one glyph of `height` rows, `width` bytes each, from the sheet into the packed font. */
void stshCopyFontChar(char far *src, char far *dst, uint16_t width, int16_t height)
{
  while (height--) {
    memcpy(dst, src, width);
    dst += width;
    src += SCREEN_W;
  }
}


/* 302d:0035 */

/* Cut the 96 glyphs out of a font sheet into a newly allocated font_t. */
font_t far *stshProcessFontSub(unsigned char far *sheet)
{
  font_t far *font;
  uint16_t ch;
  uint16_t width;
  uint16_t height;
  uint16_t dataSize;
  uint16_t rowStart;        /* sheet offset of the current glyph row */
  uint16_t glyphOfs[FONT_CHARS];   /* sheet offset of each glyph */
  uint16_t dataOfs[FONT_CHARS];    /* offset of each glyph in font->data */
  unsigned char widths[FONT_CHARS];
  uint16_t pos;
  uint16_t col;

  for (pos = SCREEN_W, height = 0; sheet[pos] != MARK; pos += SCREEN_W) {
    if (height == SCREEN_H) {
      stExit(1);
    }
    height++;
  }
  if (height == 0) {
    stExit(1);
  }

  pos = 0;
  dataSize = 0;
  rowStart = 0;
  col = 0;
  for (ch = 0; ch < FONT_CHARS; ch++) {
    /* find the next glyph: skip to its marker, moving down a row at the right edge */
    do {
      if (col >= SCREEN_W) {
        col = 0;
        for (pos = height * SCREEN_W + rowStart + 2 * SCREEN_W; sheet[pos] != MARK;
             pos += SCREEN_W) {
          if (pos > SHEET_SIZE) {
            stExit(2);
          }
        }
        rowStart = pos;
      }
      while (sheet[pos] != MARK && col < SCREEN_W) {
        col++;
        pos++;
      }
    } while (col >= SCREEN_W);
    glyphOfs[ch] = pos + SCREEN_W;
    dataOfs[ch] = dataSize;
    col++;
    pos++;
    /* the glyph runs to the next marker */
    for (width = 2; sheet[pos] != MARK; width++) {
      col++;
      pos++;
    }
    if (col >= SCREEN_W) {
      stExit(3);
    }
    widths[ch] = width;
    dataSize += width * height;
    col++;
    pos++;
  }

  FontSize = dataSize + sizeof(font_t) - 1;
  font = stshAlloc(FontSize);
  font->height = height;
  for (ch = 0; ch < FONT_CHARS; ch++) {
    stshCopyFontChar(sheet + glyphOfs[ch], &font->data[dataOfs[ch]], widths[ch], height);
    font->ofs[ch] = dataOfs[ch];
    font->widths[ch] = widths[ch];
  }
  return font;
}


/* 302d:021a */

/* Load the font sheet `file_id` and build the font from it. */
font_t far *stshProcessFont(int16_t file_id)
{
  font_t far *font;
  stg_tmp_t far *lbm;

  lbm = grabLbm(file_id, 0, 0);
  if (lbm == NULL) {
    stExit(6);
  }
  font = stshProcessFontSub(FAR_T_AS(unsigned char, lbm->aptr));
  stshFree(FAR_T_AS(void, lbm->bptr));
  stshFree(lbm);
  return font;
}


/* 302d:028c */

/* Draw one character at TextBlitX/TextBlitY and advance TextBlitX.  CR, LF and ^Z draw
   nothing; 0x7F is the button icon.  Glyph pixel 0 is transparent; BlitLetterType 2 turns the
   0x9F/0x9B shading into 0x92, the other types draw pixel 1 as 0xEC and 0x0E in `colour`,
   and type 1 also lifts 0xE4..0xE7 by 0x10. */
void blitLetter(unsigned char ch, font_t far *font, unsigned char colour)
{
  unsigned char far *dst;
  unsigned char far *src;
  uint16_t rows;
  uint16_t row;
  int16_t width;
  int16_t col;

  if (ch != '\r' && ch != '\n' && ch != 0x1A) {
    if (ch == 0x7F) {
      blitLoadRleGfx(FAR_T_AS(cte_t, LbxButton2),
                     SEG_OFS(TextBlitDstSeg, TextBlitY * SCREEN_W + TextBlitX + SCREEN_W));
    } else {
      ch -= ' ';
      if (ch > FONT_CHARS) {
        printf("Error 4 %d \r", ch);
        biosReadKey();
      } else {
        rows = font->height;
        width = font->widths[ch];
        dst = SEG_OFS(TextBlitDstSeg, TextBlitX + TextBlitY * SCREEN_W);
        src = font->data + font->ofs[ch];
        if (BlitLetterType == 2) {
          for (row = 0; row < rows; row++) {
            for (col = 0; col < width; col++) {
              if (*src == 0x9F || *src == 0x9B) {
                *dst = 0x92;
              } else if (*src != 0) {
                *dst = *src;
              }
              dst++;
              src++;
            }
            dst += SCREEN_W - width;
          }
        } else if (BlitLetterType != 0) {
          for (row = 0; row < rows; row++) {
            for (col = 0; col < width; col++) {
              if (*src == 1) {
                *dst = 0xEC;
              } else if (*src == 0x0E) {
                *dst = colour;
              } else if (*src >= 0xE4 && *src <= 0xE7) {
                *dst = *src | 0x10;
              } else if (*src != 0) {
                *dst = *src;
              }
              dst++;
              src++;
            }
            dst += SCREEN_W - width;
          }
        } else {
          for (row = 0; row < rows; row++) {
            for (col = 0; col < width; col++) {
              if (*src == 1) {
                *dst = 0xEC;
              } else if (*src == 0x0E) {
                *dst = colour;
              } else if (*src != 0) {
                *dst = *src;
              }
              dst++;
              src++;
            }
            dst += SCREEN_W - width;
          }
        }
        TextBlitX += width;
      }
    }
  }
}


/* 302d:04eb */

/* Width of `ch` in `font`; 0 for control characters. */
unsigned char fontChWidth(font_t far *font, unsigned char ch)
{
  return ch >= ' ' ? font->widths[ch - ' '] : 0;
}


/* 302d:050a */

/* Draw as many words of `text` as fit between TextBlitX and `right` (a single word that
   does not fit is cut).  Returns the number of characters consumed, including the CRs, the
   LF or the spaces after the break and any ^Z. */
uint16_t blitText(unsigned char far *text, font_t far *font, uint16_t right, unsigned char colour)
{
  uint16_t fit;             /* characters that fit */
  uint16_t x;
  uint16_t count;
  uint16_t i;

  if (!*text) {
    return 0;
  }
  count = 0;
  fit = 0;
  x = TextBlitX;
  for (i = 0; text[i] && text[i] != '\n' && text[i] != 0x1A &&
              x + fontChWidth(font, text[i]) <= right + 1; ) {
    if (text[i] == ' ') {
      count = i + 1;
    }
    fit = i + 1;
    x += fontChWidth(font, text[i++]);
  }
  if (!text[i] || text[i] == '\n' || text[i] == ' ' || text[i] == 0x1A) {
    count = i;
  }
  if (count == 0) {
    count = fit;
  }
  for (i = 0; i < count; i++) {
    blitLetter(text[i], font, colour);
  }
  for (; text[count] == '\r'; count++) {
  }
  if (text[count] == '\n') {
    count++;
  } else {
    for (; text[count] == ' '; count++) {
    }
  }
  for (; text[count] == 0x1A; count++) {
  }
  return count;
}


/* 302d:0634 */

/* Draw the characters of `text` that fit between TextBlitX and `right`, without word
   wrapping; returns how many were drawn. */
uint16_t blitLabel(unsigned char far *text, font_t far *font, uint16_t right, unsigned char colour)
{
  uint16_t count;
  uint16_t fit;
  uint16_t x;
  uint16_t i;

  if (!*text) {
    return 0;
  }
  count = 0;
  fit = 0;
  x = TextBlitX;
  for (i = 0; text[i] && text[i] != '\n' &&
              x + font->widths[text[i] - ' '] <= right + 1; ) {
    fit = i + 1;
    x += font->widths[text[i++] - ' '];
  }
  count = fit;
  for (i = 0; i < count; i++) {
    blitLetter(text[i], font, colour);
  }
  return count;
}


/* 302d:06ea */

/* Pixel width of `text` in `font`. */
uint16_t font_textWidth(unsigned char far *text, font_t far *font)
{
  int16_t total;
  int16_t i;

  if (text == NULL) {
    return 0;
  }
  total = 0;
  for (i = 0; text[i] != 0; ) {
    total += font->widths[text[i++] - ' '];
  }
  return total;
}


/* 302d:072b */

/* Wait until a key/click confirms or `delay` ticks have passed since TextBlitCycle, keeping
   the cursor animated.  Returns the draw_pollConfirm result (0 on timeout). */
unsigned char inputUpdate(uint32_t delay)
{
  char savedDebug;
  char miceShown;
  char confirm;

  rightButtonLatch = 0;
  if (MiceNeedsUpdate) {
    miceBlitRect(&BlitRects[1]);
    miceShown = 1;
  } else {
    miceShown = 0;
  }
  savedDebug = GDebug;
  GDebug = 0;
  do {
  } while (draw_pollConfirm());
  do {
    if (BIOS_TICKS != LAST_INPUT_TICK) {
      LAST_INPUT_TICK = BIOS_TICKS;
      draw_crossBlitUnderMouse();
    }
    confirm = draw_pollConfirm();
  } while (confirm == 0 && attact_tickDelta(TextBlitCycle) < delay);
  if (miceShown) {
    miceRestoreArea(&BlitRects[1]);
  }
  GDebug = savedDebug;
  return confirm;
}


/* 302d:080b */

/* Wait for a confirm while the music plays, or `delay` ticks when there is none. */
char font_waitMessage(unsigned char delay)
{
  char confirm;
  char miceShown;

  rightButtonLatch = 0;
  if (!audio_isMusicPlaying()) {
    TextBlitCycle = BIOS_TICKS;
    inputUpdate(delay);
    return 0;
  }
  if (MiceNeedsUpdate) {
    miceBlitRect(&BlitRects[1]);
    miceShown = 1;
  } else {
    miceShown = 0;
  }
  while (draw_pollConfirm()) {
  }
  while (audio_isMusicPlaying()) {
    if (BIOS_TICKS != LAST_INPUT_TICK) {
      LAST_INPUT_TICK = BIOS_TICKS;
      draw_crossBlitUnderMouse();
    }
    confirm = draw_pollConfirm();
    if (confirm != 0) {
      break;
    }
  }
  if (miceShown) {
    miceRestoreArea(&BlitRects[1]);
  }
  return confirm;
}


/* 302d:08ef */

/* Show `text` in the message box of the screen buffer `dstSeg`.  During the game the box is
   only copied from the screen to `dstSeg`. */
void drawTextAt(char far *text, uint16_t dstSeg)
{
  uint16_t drawn;

  if (GameRunning) {
    if (dstSeg != VGA_SEG) {
      blitRaw(MSG_LEFT, MSG_TOP, MSG_RIGHT, MSG_BOTTOM, VGA_SEG, dstSeg);
    }
    return;
  }
  TextBlitFlag = 1;
  TextBlitDstSeg = dstSeg;
  TextBlitCycle = BIOS_TICKS;
  blitLoadRleGfx(FAR_T_AS(cte_t, FontHandle), SEG_OFS(dstSeg, MSG_TOP * SCREEN_W + MSG_LEFT));
  for (TextBlitX = MSG_LEFT, TextBlitY = MSG_TOP; TextBlitY + 9 <= MSG_BOTTOM;
       TextBlitX = MSG_LEFT, TextBlitY += MSG_LINE_H) {
    drawn = blitText(text, FAR_T_AS(font_t, Font03), MSG_RIGHT, MSG_COLOUR);
    if (strlen(text) <= drawn) {
      clean_ring_buffer();
      return;
    }
    text += drawn;
  }
}


/* 302d:09f5 */

/* Wait out the previous message, then show `text`. */
void drawAnimTextAt(char far *text, uint16_t dstSeg)
{
  inputUpdate(MessageDelay * 2);
  drawTextAt(text, dstSeg);
}


/* 302d:0a1b */

void say(char far *msg)
{
  drawAnimTextAt(msg, VGA_SEG);
}


/* 302d:0a30 */

void resetTextBlitCycle(void)
{
  TextBlitCycle = 0;
}


/* 302d:0a41 */

/* Wait out the previous message, then show `msg` in the buffer `dstSeg` and on screen. */
void uiNotify(char far *msg, uint16_t dstSeg)
{
  char miceHidden;

  inputUpdate(MessageDelay * 2);
  TextBlitCycle = BIOS_TICKS;
  BlitRects[4].seg = dstSeg;
  if (!MiceNeedsUpdate) {
    miceHidden = 1;
    miceRestoreArea(&BlitRects[4]);
  } else {
    miceHidden = 0;
  }
  drawTextAt(msg, dstSeg);
  if (miceHidden) {
    miceBlitRect(&BlitRects[4]);
  }
  if (dstSeg != VGA_SEG) {
    blitRect(&BlitRects[4]);
    miceUpdate();
  }
  BlitRects[4].seg = VGA_SEG;
}
