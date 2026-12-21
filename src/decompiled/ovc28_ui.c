/*
 * ovc28_ui.c - the side menu: the leader panel, the pause/arena buttons, the button list and
 * its keyboard/mouse selection loop (uiInputText) with paging for long lists.
 * original: 6018:0000 - 6018:154d (16 functions; 154e.. is data)
 *
 * A menu is an array of far string pointers; a NULL entry leaves its row empty.  A label that
 * starts with '%' is drawn in the alternative letter type, one starting with '@' just loses the
 * marker.  GMenuItem holds the selected row, 1-based (0 = none); with the menu bar shown,
 * 0xFC..0xFE select one of its three buttons.
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define SCREEN_W            320
#define VGA(x, y)           ((unsigned char far *)MK_FP(VGA_SEG, (y) * SCREEN_W + (x)))

#define LEADER_ROWS         5           /* rows of MenuItemEnabled */
#define ROW_DISABLED        0xFF        /* MenuItemEnabled[] value of an unused row */
#define CLASS_NONE          0xFF        /* char_sheet_t.cls of a leader without a class */

#define MENU_X              0xEB        /* the button list */
#define MENU_Y              0x3C
#define MENU_ROW_H          14
#define MENU_BAR_Y          0xB0        /* the three-button bar under the list */
#define MENU_BAR_W          0x44

#define ITEM_BAR_FIRST      0xFC        /* GMenuItem of the first menu bar button */
#define ITEM_BAR_LAST       0xFE
#define HIT_NONE            0xFF        /* ovc28_hitTestMenu: the click hit nothing */
#define HIT_MAP             0xFE        /* ovc28_hitTestMenu: the click moved the map */

#define KEY_ESC             0x011B
#define KEY_R               0x1352
#define KEY_r               0x1372
#define KEY_U               0x1655
#define KEY_u               0x1675
#define KEY_ENTER           0x1C0D
#define KEY_H               0x2348
#define KEY_h               0x2368
#define KEY_UP              0x4800
#define KEY_PAD8            0x4838
#define KEY_PGUP            0x4900
#define KEY_PAD9            0x4939
#define KEY_DOWN            0x5000
#define KEY_PAD2            0x5032
#define KEY_PGDN            0x5100
#define KEY_PAD3            0x5133
#define KEY_CANCEL          0xFFFE      /* uiWaitKeyOrMouse: right button */
#define KEY_CLICK           0xFFFF      /* uiWaitKeyOrMouse: left button */

#define MENU_PGUP           0x01        /* uiInputText flags: PgUp answers 1 */
#define MENU_PGDN           0x02        /* uiInputText flags: PgDn answers `count` */

#define PAGE_SIZE           8           /* list entries per middle page of a paged menu */

/* A graphic or font held in two 16-bit globals (offset word first) or a far_t. */
#define GFX(ofsWord)        FAR_T_AS(stg_t, ofsWord)
#define GFXO(ofsWord)       FAR_T_AS(stgo_t, ofsWord)
#define FONT(f)             FAR_T_AS(font_t, f)
#define BIOS_TICKS          (*FAR_T_AS(uint32_t, BDA_DailyTimeCounter))


/* 6018:0000 */

/* Busy-wait for `ticks` BIOS timer ticks. */
void ovc28_waitTicks(register int16_t ticks)
{
  uint32_t start;

  while (ticks-- != 0) {
    start = BIOS_TICKS;
    while (BIOS_TICKS == start)
      ;
  }
}


/* 6018:0048 */

/* Redraw the message panel under the map. */
void ovc28_redrawPanel(void)
{
  if (!ScreenMode) {
    ovc18_blitPanelIfNotRunning();
    blitLoadRleGfx(GFX(FontHandle), VGA(29, 156));
  }
}


/* 6018:007e */

/* Draw the Pause button, or the Resume button while the game is paused. */
void update_pause_button(void)
{
  TextBlitDstSeg = VGA_SEG;
  if (!GPaused || (ovc15_cellWindowFlagged() && !GOngoingBattle)) {
    blitGfxRect(GFXO(butt01Cut1Ofs), 0xEB, 0x74, &BlitRects[1], 0x10, 0);
    TextBlitY = 0x76;
    TextBlitX = 0xF0;
    blitLabel("Pause", FONT(Font01), 0x13F, 0xE0);
  } else {
    blitGfxRect(GFXO(butt01Cut2Ofs), 0xEB, 0x74, &BlitRects[1], 0x10, 0);
    TextBlitY = 0x76;
    TextBlitX = 0xF1;
    blitLabel("Resume", FONT(FontMain), 0x13F, 0xE0);
  }
}


/* 6018:0176 */

/* Flash the arena button: show it pressed for three ticks, then redraw it. */
void ui_flashArenaButton(void)
{
  blitGfxRect(GFXO(button1Cut3Ofs), 0xDF, 8, &BlitRects[1], 0x10, 0);
  ovc28_waitTicks(3);
  ovc28_drawButtons();
}


/* 6018:01af */

/* Draw the arena button: greyed out unless an arena is available and no game is running. */
void ovc28_drawButtons(void)
{
  if (!draw_textArena() || GameRunning) {
    blitGfxRect(GFXO(button1Cut3Ofs), 0xDF, 8, &BlitRects[1], 0x10, 0);
  } else if (!GOngoingBattle) {
    blitGfxRect(GFXO(button1Cut1Ofs), 0xDF, 8, &BlitRects[1], 0x10, 0);
  } else {
    blitGfxRect(GFXO(button1Cut2Ofs), 0xDF, 8, &BlitRects[1], 0x10, 0);
  }
}


/* 6018:0251 */

/* Redraw the side panel with the leader list ("name-C", C the class initial) and the
   pause and arena buttons. */
void ui_drawLeaderPanel(void)
{
  unsigned char cls;
  char initial;
  char name[128];
  char line[128];
  int16_t row;

  ovc18_blitPanelIfNotRunning();
  blitGfx10(GFX(fullScreenGfxOfs), 0, 0, &menuBarRect, 0);
  if (!GameRunning) {
    blitLoadRleGfx(GFX(panel01Cut2Ofs), VGA(292, 114));
    blitLoadRleGfx(GFX(trianglsCut5Ofs), VGA(9, 181));
    for (row = 0; row <= LEADER_ROWS - 1; row++) {
      if (MenuItemEnabled[row] != ROW_DISABLED) {
        TextBlitX = 0xEA;
        TextBlitY = row * 13 + 0x87;
        cls = GLeaderSheets[MenuItemEnabled[row]]->cls;
        if (cls == CLASS_NONE) {
          initial = 'F';
        } else {
          initial = *GUnitDescriptions[cls];
        }
        blitText(stsprintf(line, "%s-%c",
                           ovc45_fitText(name, GLeaderSheets[MenuItemEnabled[row]]->nameText,
                                          (char far *)FONT(Font03), 0x2A, 3),
                           initial),
                 FONT(Font03), 0x13F, 0x0E);
      }
    }
    update_pause_button();
    ovc28_drawButtons();
  }
}


/* 6018:03d3 */

/* The Pause/Resume button: toggle GPaused, which is not allowed during a battle. */
void toggle_pause(void)
{
  if (ovc15_cellWindowFlagged() && !GOngoingBattle) {
    drawTextAt("Sorry, you may not pause during a battle.", VGA_SEG);
    GPaused = 0;
  } else {
    GPaused = !GPaused;
    if (GPaused) {
      drawTextAt("Pause. Select 'Resume' to enable game events. Press SPACE for a single game event.",
                 VGA_SEG);
    } else {
      drawTextAt("Resume. Game events will now occur normally.", VGA_SEG);
    }
    update_pause_button();
  }
}


/* 6018:0456 */

/* Draw the button list: one button per non-NULL entry, then the gold panel. */
void ovc28_drawMenuList(char far * far *items, int16_t count)
{
  char far *label;
  int16_t x;
  char text[120];
  int16_t i;
  int16_t y;

  blitGfx10(GFX(fullScreenGfxOfs), 0, 0, &menuBarRect, 0);
  x = MENU_X;
  y = MENU_Y;
  for (i = 0; i < count; i++) {
    if (items[i] != NULL) {
      blitLoadRleGfx(GFX(butt01Cut5Ofs), MK_FP(VGA_SEG, x + y * SCREEN_W));
      TextBlitDstSeg = VGA_SEG;
      TextBlitX = x + 6;
      TextBlitY = y + 2;
      label = items[i];
      if (*label == '%') {
        BlitLetterType = 2;
        blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(FontMain), 0x45, 3),
                  FONT(FontMain), 0x13F, 0x0F);
        BlitLetterType = 0;
      } else if (*label == '@') {
        blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(FontMain), 0x45, 3),
                  FONT(FontMain), 0x13F, 0x0F);
      } else {
        blitLabel(ovc45_fitText(text, items[i], (char far *)FONT(FontMain), 0x45, 3),
                  FONT(FontMain), 0x13F, 0x0F);
      }
    }
    y += MENU_ROW_H;
  }
  if (goldPartyIndex != 0xFF) {
    ovc28_drawGold(goldPartyIndex);
  }
}


/* 6018:0634 */

/* Show the party's gold, and its fund when it has one, centred under the button list. */
void ovc28_drawGold(unsigned char party)
{
  char text[80];

  TextBlitX = 0x10E - ((uint16_t)font_textWidth("Gold", FONT(Font03)) >> 1);
  TextBlitY = 0x9C;
  blitText("Gold", FONT(Font03), 0x13F, 0xED);
  litoa10(text, GLeaderSheets[party]->gold);
  TextBlitX = 0x10E - ((uint16_t)font_textWidth(text, FONT(Font03)) >> 1);
  TextBlitY = 0xA7;
  blitText(text, FONT(Font03), 0x13F, 0xED);
  if (ovc45_fundShare(party) != 0) {
    TextBlitX = 0x10E - ((uint16_t)font_textWidth("Fund", FONT(Font03)) >> 1);
    TextBlitY = 0xB2;
    blitText("Fund", FONT(Font03), 0x13F, 0xED);
    litoa10(text, ovc45_fundShare(party));
    TextBlitX = 0x10E - ((uint16_t)font_textWidth(text, FONT(Font03)) >> 1);
    TextBlitY = 0xBD;
    blitText(litoa10(text, ovc45_fundShare(party)), FONT(Font03), 0x13F, 0xED);
  }
}


/* 6018:0813 */

/* Show the button at (x, y) pressed for three ticks with its label, then released. */
void ovc28_drawButton(int16_t x, int16_t y, char far *label)
{
  char text[80];

  blitLoadRleGfx(GFX(butt01Cut6Ofs), MK_FP(VGA_SEG, x + y * SCREEN_W));
  TextBlitX = x + 6;
  TextBlitY = y + 2;
  if (*label == '%') {
    BlitLetterType = 2;
    blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(Font01), 0x45, 3),
              FONT(Font01), 0x13F, 8);
    BlitLetterType = 0;
  } else if (*label == '@') {
    blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(Font01), 0x45, 3),
              FONT(Font01), 0x13F, 8);
  } else {
    blitText(ovc45_fitText(text, label, (char far *)FONT(FontMain), 0x45, 3),
             FONT(Font01), 0x13F, 8);
  }
  ovc28_waitTicks(3);
  blitLoadRleGfx(GFX(butt01Cut5Ofs), MK_FP(VGA_SEG, x + y * SCREEN_W));
  TextBlitX = x + 6;
  TextBlitY = y + 2;
  if (*label == '%') {
    BlitLetterType = 2;
    blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(FontMain), 0x45, 3),
              FONT(FontMain), 0x13F, 8);
    BlitLetterType = 0;
  } else if (*label == '@') {
    blitLabel(ovc45_fitText(text, label + 1, (char far *)FONT(FontMain), 0x45, 3),
              FONT(FontMain), 0x13F, 8);
  } else {
    blitText(ovc45_fitText(text, label, (char far *)FONT(FontMain), 0x45, 3),
             FONT(FontMain), 0x13F, 8);
  }
}


/* 6018:0aac */

/* Flash the button of list entry `index`. */
void ovc28_blitMenuEntry(char far * far *items, int16_t index)
{
  int16_t x;
  int16_t y;

  if (index < 0xFA) {
    x = MENU_X;
    y = index * MENU_ROW_H + MENU_Y;
    ovc28_drawButton(x, y, items[index]);
  }
}


/* 6018:0aef */

/* Move the blinking cross marker to the selected item: save the screen under it and draw it. */
void ovc28_startCrossBlit(void)
{
  CrossBlitFlag = 0;
  CrossBlitCount2 = 0;
  CrossBlitCount = 1;
  if (GMenuItem == 0) {
    CrossBlitX = 3;
    CrossBlitY = MENU_BAR_Y;
  } else if (GMenuItem >= 0x7F && menuBarShown) {
    CrossBlitX = (uint16_t)(GMenuItem - ITEM_BAR_FIRST) * MENU_BAR_W + 10;
    CrossBlitY = MENU_BAR_Y;
  } else {
    CrossBlitX = 0xE7;
    CrossBlitY = GMenuItem * MENU_ROW_H + 0x2B;
  }
  if (FAR_T_AS(stg_t, CrossBlitPtr) != NULL) {
    stshFree(FAR_T_AS(stg_t, CrossBlitPtr));
  }
  FAR_T_AS(stg_t, CrossBlitPtr) = stshRleCut(MK_FP(VGA_SEG, 0), CrossBlitX, CrossBlitY,
                                              CrossBlitX + 13, CrossBlitY + 9);
  blitLoadRleGfx(GFX(CrossBlitGfx), MK_FP(VGA_SEG, CrossBlitX + CrossBlitY * SCREEN_W));
  if (MouseMoved == 0) {
    play_sfxU(0, 1, draw_sfxPan(CrossBlitX));
  }
}


/* 6018:0c76 */

/* Map a mouse click onto the menu: a list row (answers and selects it, 1-based), a menu bar
   button (0xFC..0xFE), the map or the overview map (recentres it, HIT_MAP), the corner button
   (0) or nothing (HIT_NONE). */
unsigned char ovc28_hitTestMenu(char far * far *items, uint16_t count)
{
  uint16_t row;
  uint16_t rowOfs;
  uint16_t button;
  uint16_t buttonOfs;

  /* The last test is always true: the original ORs a constant into the comparison. */
  if (!ScreenMode && MouseMoved == 0 && MouseX >= 9 && MouseX <= 0x18 && MouseY >= 0xB5 &&
      ((MouseY <= 0xB5) | 0x0E)) {
    return 0;
  }
  if (MouseMoved == 0 && MouseX >= MENU_X && MouseY >= MENU_Y && MouseX <= 0x138) {
    row = (MouseY - MENU_Y) / MENU_ROW_H;
    rowOfs = (MouseY - MENU_Y) % MENU_ROW_H;
    if (row < count && rowOfs <= 0x0B && items[row] != NULL) {
      ovc28_blitMenuEntry(items, row);
      GMenuItem = row + 1;
      return GMenuItem;
    }
  }
  if (MouseMoved == 0 && menuBarShown && MouseX >= 0x10 && MouseY >= 0xB3 && MouseY <= 0xBE) {
    button = (MouseX - 0x10) / MENU_BAR_W;
    buttonOfs = (MouseX - 0x10) % MENU_BAR_W;
    if (button < 3 && buttonOfs <= 0x42) {
      GMenuItem = button + ITEM_BAR_FIRST;
      return GMenuItem;
    }
  }
  if (keyboardInputMode && MouseMoved == 0 && MouseX >= 0x0C && MouseX <= 0xDE &&
      MouseY >= 7 && MouseY <= 0x96 && MouseMoved == 0) {
    ui_drawLeaderPanel();
    ovc13_setGridOriginWindow((MouseX - 0x0C) >> 1, MouseY - 7, 1);
    return HIT_MAP;
  }
  if (keyboardInputMode && MouseMoved == 0 && MouseX >= 0xEF && MouseX <= 0x134 &&
      MouseY >= 7 && MouseY <= 0x36) {
    ui_drawLeaderPanel();
    ovc13_setGridOrigin((MouseX - 0xEF) >> 1, MouseY - 7, 1);
    return HIT_MAP;
  }
  return HIT_NONE;
}


/* 6018:0f29 */

/* Show `prompt` (if any) and the button list `items`, and let the player pick an entry with
   the cursor keys, Enter or the mouse.  Answers the 1-based entry, 0 for Esc (UserWantsExit
   set) or the right button, 0xFC/0xFD/0xFE for R/H/U while the menu bar is shown, and 1 or
   `count` for PgUp/PgDn when `flags` allows them. */
unsigned char uiInputText(char far * far *items, int16_t count, char far *prompt, unsigned char flags)
{
  unsigned char hit;
  uint16_t key;

  UserWantsExit = 0;
  if (prompt != NULL) {
    if (ScreenMode != 0) {
      drawString(prompt);
    } else {
      drawTextAt(prompt, VGA_SEG);
    }
  }
  ovc28_drawMenuList(items, count);
  for (GMenuItem = 1; GMenuItem <= count && items[GMenuItem - 1] == NULL; GMenuItem++)
    ;
  if (GMenuItem > count) {
    GMenuItem = 0;
  }
  ovc40_flushInput();
  if (SfxPending) {
    play_sfx(SfxPending, 0);
    SfxPending = 0;
  }
  GMenuFlag = 1;
  for (;;) {
    key = uiWaitKeyOrMouse();
    switch (key) {
    case KEY_R:
    case KEY_r:
      if (menuBarShown) {
        GMenuFlag = 0;
        return 0xFC;
      }
      break;
    case KEY_H:
    case KEY_h:
      if (menuBarShown) {
        GMenuFlag = 0;
        return 0xFD;
      }
      break;
    case KEY_U:
    case KEY_u:
      if (menuBarShown) {
        GMenuFlag = 0;
        return 0xFE;
      }
      break;
    case KEY_UP:
    case KEY_PAD8:
      do {
        if (menuBarShown) {
          if (GMenuItem == ITEM_BAR_FIRST) {
            GMenuItem = count;
          } else if (GMenuItem <= 1) {
            GMenuItem = ITEM_BAR_LAST;
          } else {
            GMenuItem--;
          }
        } else if (ScreenMode >= 1) {
          if (GMenuItem <= 1) {
            GMenuItem = count;
          } else {
            GMenuItem--;
          }
        } else {
          if (GMenuItem == 0) {
            GMenuItem = count;
          } else {
            GMenuItem--;
          }
        }
      } while (GMenuItem != 0 && items[GMenuItem - 1] == NULL);
      ovc28_startCrossBlit();
      break;
    case KEY_DOWN:
    case KEY_PAD2:
      do {
        if (menuBarShown) {
          if (GMenuItem == ITEM_BAR_LAST) {
            GMenuItem = 1;
          } else if (GMenuItem == count) {
            GMenuItem = ITEM_BAR_FIRST;
          } else {
            GMenuItem++;
          }
        } else if (ScreenMode >= 1) {
          if (GMenuItem >= count) {
            GMenuItem = 1;
          } else {
            GMenuItem++;
          }
        } else {
          if (GMenuItem >= count) {
            GMenuItem = 0;
          } else {
            GMenuItem++;
          }
        }
      } while (GMenuItem != 0 && items[GMenuItem - 1] == NULL);
      ovc28_startCrossBlit();
      break;
    case KEY_CLICK:
      hit = ovc28_hitTestMenu(items, count);
      if (hit != HIT_NONE) {
        ovc28_redrawPanel();
        GMenuFlag = 0;
        return hit;
      }
      break;
    case KEY_ENTER:
      if (GMenuItem > 0) {
        ovc28_blitMenuEntry(items, GMenuItem - 1);
      }
      ovc28_redrawPanel();
      GMenuFlag = 0;
      return GMenuItem;
    case KEY_ESC:
      UserWantsExit = 1;
      /* fall through */
    case KEY_CANCEL:
      ovc28_redrawPanel();
      GMenuFlag = 0;
      return 0;
    case KEY_PGUP:
    case KEY_PAD9:
      if (flags & MENU_PGUP) {
        GMenuFlag = 0;
        return 1;
      }
      break;
    case KEY_PGDN:
    case KEY_PAD3:
      if (flags & MENU_PGDN) {
        GMenuFlag = 0;
        return count;
      }
      break;
    }
  }
}


/* 6018:1398 */

/* uiInputText for a list that may be longer than the 10 rows of the menu: lists of 10 or more
   entries are shown a page at a time, with "Previous"/"Next" rows, starting at page *page.
   Answers the 1-based entry of `items`, 0 or 0xFE as uiInputText. */
unsigned char ovc28_choosePagedEntry(char far * far *items, int16_t count, char far *prompt,
                                     unsigned char far *page)
{
  unsigned char choice;
  unsigned char pageBase;
  unsigned char pageLen;
  unsigned char first;
  unsigned char i;
  unsigned char flags;
  unsigned char menuLen;
  char far *text;
  char far *menu[10];

  text = prompt;
  if (count < 10) {
    choice = uiInputText(items, count, text, 0);
    return choice;
  }
  for (;;) {
    menu[0] = "Previous";
    menu[9] = "Next";
    if (!*page) {
      pageBase = 0;
      first = 0;
      pageLen = 9;
      flags = MENU_PGDN;
      menuLen = 10;
    } else if (*page * PAGE_SIZE + PAGE_SIZE < count) {
      pageBase = 1;
      first = *page * PAGE_SIZE + 1;
      pageLen = PAGE_SIZE;
      flags = MENU_PGUP | MENU_PGDN;
      menuLen = 10;
    } else {
      pageBase = 1;
      first = *page * PAGE_SIZE + 1;
      pageLen = count - first;
      menuLen = pageLen + 1;
      flags = MENU_PGUP;
    }
    for (i = 0; i < pageLen; i++) {
      menu[pageBase + i] = items[first + i];
    }
    choice = uiInputText(menu, menuLen, text, flags);
    if (!choice) {
      return 0;
    }
    if (choice == 0xFE) {
      return 0xFE;
    }
    if (choice >= pageBase + 1 && pageBase + pageLen + 1 > choice) {
      return first + choice - pageBase;
    }
    if (choice == 1) {
      (*page)--;
    } else {
      (*page)++;
    }
  }
}


/* 6018:1527 */

/* Let the player pick an entry of `items` (paged from the first page); see
   ovc28_choosePagedEntry. */
unsigned char ui_chooseFromList(char far * far *items, int16_t count, char far *prompt)
{
  unsigned char page;

  page = 0;
  return ovc28_choosePagedEntry(items, count, prompt, &page);
}
