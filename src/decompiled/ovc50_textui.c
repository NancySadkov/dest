/*
 * ovc50_textui.c - the paged help/info text viewer opened from the stats tabs.
 * original: 8adb:0000 - 8adb:017f (3 functions)
 */
#include "recovered.h"

#define STATS_TABS      9       /* entries of the tab menu, StatsTabPtrs */
#define TAB_DONE        9       /* menu item "Done" */
#define TEXT_LEFT       0x13    /* left margin of every text line */
#define TEXT_TOP        0xc
#define TEXT_LINE_H     0xb
#define TEXT_GLYPH_H    9
#define TEXT_BOTTOM     199     /* last screen row */
#define TEXT_WIDTH      0xd7    /* wrap width in pixels */
#define TEXT_COLOR      0xed

typedef struct {
  char far *label[STATS_TABS];
} stats_tabs_t;


/* 8adb:0000 */

/* Print `text` in Font03, word-wrapped to TEXT_WIDTH, one line under the other until it is
   used up or the screen is full. */
void ovc50_blitWrappedText(char far *text)
{
  unsigned shown;

  TextBlitX = TEXT_LEFT;
  TextBlitY = TEXT_TOP;
  while (TextBlitY + TEXT_GLYPH_H <= TEXT_BOTTOM) {
    shown = blitText(text, FAR_T_AS(unsigned char, Font03), TEXT_WIDTH, TEXT_COLOR);
    if (strlen(text) <= shown) {
      break;
    }
    text += shown;
    TextBlitX = TEXT_LEFT;
    TextBlitY += TEXT_LINE_H;
  }
}


/* 8adb:0083 */

/* Load text file `page` and print it; the last byte of the file is replaced by the
   terminating NUL. */
void ovc50_loadTextGfx(unsigned char page)
{
  char far *text;
  void far *data;
  int len;

  data = stshLoadGfx(GTxtHandles[page]);
  len = (int)GTxtHandles[page]->sz;
  text = data;
  if (len != 0) {
    text[len - 1] = '\0';
    ovc50_blitWrappedText(text);
  }
}


/* 8adb:00f1 */

/* Show text page after page in the talk window; the tab menu picks the next page until
   "Done" (or Escape) is chosen. */
void ovc50_runTextUi(void)
{
  stats_tabs_t tabs;
  unsigned char choice;
  unsigned char done;
  unsigned char page;

  tabs = *(stats_tabs_t *)StatsTabPtrs;
  page = 0;
  do {
    manage_openTalkWindow();
    ovc50_loadTextGfx(page);
    choice = uiInputText(tabs.label, STATS_TABS, 0, 0);
    if (choice == TAB_DONE || !choice) {
      done = 1;
    } else {
      done = 0;
      page = choice - 1;
    }
  } while (!done);
}
