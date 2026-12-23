/*
 * menu.c, overlay 16 - the side-panel menus: the generic menu and text/number entry widgets, the
 * main (options) menu with new game / save / load / delete / quit, the message-delay dialog,
 * the new-world dialog and the "<workdir>saves.txt" list of save names.
 * original: 4528:0000 - 4528:1fa0 (22 functions; 1fa1..221f is the overlay trailer)
 *
 * A menu shows up to 8 rows at (0x16, 0x1a + 15 * row) on the panel; with more than 8 items
 * it pages 7 at a time and the 8th row is "More".  Menu items are numbered from 1, 0 meaning
 * none / cancelled.
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define SCREEN_W            320u

#define ROW_H               15          /* height of a menu row */
#define ROW_X               0x16        /* left edge of the rows */
#define ROW_TOP             0x1Au       /* top of row 0 */
#define ROW_TEXT_X          0x2A        /* where a row's text starts */
#define ROW_TEXT_Y          0x1D        /* text y of row 0 */
#define ROW_RIGHT           0xDE        /* right edge of the rows */
#define TITLE_X             0x16
#define TITLE_Y             0x0B

#define MENU_ROWS           8           /* rows on screen */
#define MENU_PAGE           7           /* items per page when paging */
#define MENU_NONE           0xFF        /* saveui_hitTestRow: no row hit */

#define INPUT_MAX           0x4F        /* longest string uiReadString accepts */
#define NUMBER_MAX          2           /* digits saveui_readNumberPrompt accepts */

#define SAVE_SLOTS          100         /* entries of the save-name list */
#define MAX_MESSAGE_DELAY   40
#define MAX_ENEMIES         60

/* Keys as returned by uiWaitKeyOrMouse (BIOS scan code << 8 | ASCII). */
#define KEY_RIGHT_CLICK     0xFFFE      /* uiWaitKeyOrMouse: the right button */
#define KEY_MOUSE           0xFFFF      /* uiWaitKeyOrMouse: the mouse moved or clicked */

/* A cut or picture stored as a far_t, or as an offset word followed by its segment word. */
#define CUT(v)              (*(stg_t far * far *)&(v))
#define FONT03              (*(font_t far * far *)&Font03)
#define CROSS_PTR           (*(stg_t far * far *)&CrossBlitPtr)
#define BIOS_TICKS          (**(uint32_t far * far *)&BDA_DailyTimeCounter)

/* A pointer into the VGA frame buffer (<dos.h>'s own MK_FP form: a _seg base plus a near
   offset, which evaluates the segment first). */
#define VGA_PTR(ofs)        SEGPTR(void, VGA_SEG, ofs)
#define ROW_TRIANGLE(row)   VGA_PTR((row) * ROW_H * SCREEN_W + (ROW_TOP * SCREEN_W + ROW_X))

/* The "Cancel" button left of the panel's bottom row.  The original's y test reads
   `MouseY <= 0xB5 | 0x0E`, which C parses as `(MouseY <= 0xB5) | 0x0E` - always true, so
   any y from 0xB5 down counts. */
/* uiMainMenu items */
#define MAINMENU_NEW_GAME       1
#define MAINMENU_SAVE_GAME      2
#define MAINMENU_LOAD_GAME      3
#define MAINMENU_DELETE_GAME    4
#define MAINMENU_QUIT_GAME      5
#define MAINMENU_MESSAGE_DELAY  6
#define MAINMENU_ACHIEVEMENTS   7
#define MAINMENU_BEGIN_PLAY     8

/* "Change message delay:" items */
#define MSGDELAY_DECREASE       1
#define MSGDELAY_INCREASE       2
#define MSGDELAY_TEST           3
#define MSGDELAY_DONE           4

/* "Which new world:" items: 1 First City, 2..6 Worlds 1..5 (fixed seeds), 7 Random, 8 Return.
   The menu is offered with 7 items, so "Return" cannot be picked; only Esc leaves it. */
#define WORLD_FIRST_CITY        1
#define WORLD_RANDOM            7
#define WORLD_MENU_RETURN       8

/* "Hostility level:" item 5 (DIFF_* are items 1..4) */
#define HOSTILITY_MENU_RETURN   5

#define CANCEL_HIT() \
  (MouseMoved == 0 && MouseX >= 9 && MouseX <= 0x18 && MouseY >= 0xB5 && \
   (MouseY <= 0xB5 | 0x0E))

/* Draw a menu/prompt title on the panel's top line. */
#define DRAW_TITLE(title) \
  if (title != NULL) { \
    TextBlitX = TITLE_X; \
    TextBlitY = TITLE_Y; \
    blitText(title, FONT03, ROW_RIGHT, 7); \
  }


/* 4528:0000 */

/* Wait for a key or a mouse action while animating the cross marker and the palette.
   Returns the key, KEY_MOUSE when the mouse moved or a button was pressed again, or
   KEY_RIGHT_CLICK for the right button. */
uint16_t uiWaitKeyOrMouse(void)
{
  unsigned char released;
  uint32_t lastTick;
  int16_t startX;
  int16_t startY;

  MiceUnkState = 0;
  init2_clearButtonLatches();
  MiceProcessed = 0;
  miceBlitRect(&BlitRects[1]);
  released = 0;
  startX = MouseX;
  startY = MouseY;
  MouseMoved = 0;
  for (;;) {
    if (BIOS_TICKS != lastTick) {
      lastTick = BIOS_TICKS;
      draw_crossBlitUnderMouse();
      minimap_flashPalette();
    }
    if (biosKeyAvail()) {
      miceRestoreArea(&BlitRects[1]);
      draw_flushCrossBlit();
      resetTextBlitCycle();
      return gameProcessKey();
    }
    if (init2_pollMouse(&MouseX, &MouseY) != 0) {
      if (released || MouseX != startX || MouseY != startY) {
        if (!released) {
          MouseMoved = 1;
        }
        miceRestoreArea(&BlitRects[1]);
        MouseBkgPixel = *(unsigned char far *)MK_FP(VGA_SEG, MouseY * SCREEN_W + MouseX);
        draw_flushCrossBlit();
        resetTextBlitCycle();
        return KEY_MOUSE;
      }
    } else {
      released = 1;
    }
    if (rightButtonLatch) {
      miceRestoreArea(&BlitRects[1]);
      MouseBkgPixel = *(unsigned char far *)MK_FP(VGA_SEG, MouseY * SCREEN_W + MouseX);
      draw_flushCrossBlit();
      resetTextBlitCycle();
      return KEY_RIGHT_CLICK;
    }
  }
}


/* 4528:01b2 */

/* Move the blinking cross marker to the selected menu row (row 0: the Cancel button). */
void saveui_startCrossBlit(void)
{
  CrossBlitFlag = 0;
  CrossBlitCount2 = 0;
  CrossBlitCount = 1;
  if (GMenuItem == 0) {
    CrossBlitX = 3;
    CrossBlitY = 0xB0;
  } else {
    CrossBlitX = ROW_X;
    CrossBlitY = (GMenuItem - 1) * ROW_H + ROW_TOP;
  }
  if (CROSS_PTR != NULL) {
    stshFree(CROSS_PTR);
  }
  CROSS_PTR = stshRleCut(MK_FP(VGA_SEG, 0), CrossBlitX, CrossBlitY, CrossBlitX + 0xD,
                         CrossBlitY + 9);
  blitLoadRleGfx(CUT(CrossBlitGfx), VGA_PTR(CrossBlitX + CrossBlitY * SCREEN_W));
  if (MouseMoved == 0) {
    play_sfxU(MUS_PING, 1, draw_sfxPan(CrossBlitX));
  }
}


/* 4528:02fb */

/* Flash menu row `row` (item rows[row + itemOffset]): highlighted triangle and text, then
   back to normal. */
void saveui_drawRowPanel(char far * far *rows, int16_t row, int16_t itemOffset)
{
  blitLoadRleGfx(CUT(trianglsCut3Ofs), ROW_TRIANGLE(row));
  TextBlitX = ROW_TEXT_X;
  TextBlitY = row * ROW_H + ROW_TEXT_Y;
  blitText(rows[row + itemOffset], FONT03, ROW_RIGHT, 8);
  ui_waitTicks(3);
  blitLoadRleGfx(CUT(trianglsCut4Ofs), ROW_TRIANGLE(row));
  TextBlitX = ROW_TEXT_X;
  TextBlitY = row * ROW_H + ROW_TEXT_Y;
  blitText(rows[row + itemOffset], FONT03, ROW_RIGHT, 0xF);
}


/* 4528:0404 */

/* Which menu item the mouse clicked: 0 for the Cancel button, 1..count for a non-empty row
   (flashed, and made GMenuItem), MENU_NONE for nothing. */
unsigned char saveui_hitTestRow(char far * far *rows, int16_t count, int16_t itemOffset)
{
  uint16_t row;

  if (CANCEL_HIT()) {
    return 0;
  }
  if (MouseMoved == 0 && MouseX >= 0x16 && MouseX <= 0x25 && MouseY >= 0x1A &&
      MouseY <= (count - 1) * ROW_H + 0x28u) {
    row = (uint16_t)(MouseY - 0x1A) / ROW_H;
    if ((uint16_t)(MouseY - (row * ROW_H + 0x1A)) <= 0xE && rows[row + itemOffset] != NULL) {
      saveui_drawRowPanel(rows, row, itemOffset);
      GMenuItem = row + 1;
      return GMenuItem;
    }
  }
  return MENU_NONE;
}


/* 4528:0533 */

/* Clear the side panel. */
void saveui_blitPanel(void)
{
  leader_blitPanelIfNotRunning();
  blitGfxRect(*(stgo_t far * far *)&nwpanel2Cut1Ofs, 0, 0, &BlitRects[1], 0x10, 0);
}


/* 4528:055b */

/* Redraw the text-entry row `row`: restore the background `bg` from the old text's end
   (*clearX) on, draw `text` and the "_" cursor.  *clearX becomes the new text's end. */
void saveui_blitRow(stg_t far *bg, char far *text, uint16_t far *clearX, int16_t row)
{
  brect_t rect = { ROW_X, ROW_TEXT_Y, ROW_RIGHT, 0x27, VGA_SEG };

  rect.x1 = *clearX;
  rect.y1 = row * ROW_H + ROW_TEXT_Y;
  rect.y2 = rect.y1 + 0xB;
  blitGfx10(bg, ROW_X, row * ROW_H + ROW_TEXT_Y, &rect, 0);
  TextBlitX = ROW_TEXT_X;
  TextBlitY = row * ROW_H + ROW_TEXT_Y;
  blitText(text, FONT03, ROW_RIGHT, 0xF);
  if (TextBlitX < *clearX) {
    rect.x1 = TextBlitX;
    blitGfx10(bg, ROW_X, row * ROW_H + ROW_TEXT_Y, &rect, 0);
  }
  *clearX = TextBlitX;
  blitLetter('_', FONT03, 0xF);
}


/* 4528:0664 */

/* Draw the non-empty rows of `rows[0..count-1]`. */
void saveui_blitEntries(char far * far *rows, int16_t count)
{
  int16_t i;

  for (i = 0; i < count; i++) {
    if (rows[i] != NULL) {
      blitLoadRleGfx(CUT(trianglsCut4Ofs), ROW_TRIANGLE(i));
      TextBlitX = ROW_TEXT_X;
      TextBlitY = i * ROW_H + ROW_TEXT_Y;
      blitText(rows[i], FONT03, ROW_RIGHT, 0xF);
    }
  }
}


/* Fill the 7 item rows with the page of `items` starting at scrollOfs and redraw the menu
   (the 8th row keeps "More"). */
#define MENU_SHOW_PAGE() \
  _fsetmem(rows, MENU_PAGE * sizeof(rows[0]), 0); \
  for (i = 0; i < MENU_PAGE && i + scrollOfs < nitems; i++) { \
    rows[i] = items[i + scrollOfs]; \
  } \
  saveui_blitPanel(); \
  DRAW_TITLE(title) \
  saveui_blitEntries(rows, MENU_ROWS);

/* 4528:0706 */

/* Run a menu of `nitems` items (NULL items are shown empty and skipped), starting at item
   `defopt`.  Returns the chosen item (1-based, counting from items[0]) or 0 if cancelled. */
unsigned char uiMenuSub(char far *title, char far * far *items, int16_t nitems, unsigned char defopt)
{
  unsigned char hit;
  unsigned char i;
  int16_t scrollOfs;
  int16_t shown;
  char far *rows[MENU_ROWS];
  uint16_t key;

  TextBlitDstSeg = VGA_SEG;
  DRAW_TITLE(title)
  scrollOfs = 0;
  if (nitems > MENU_ROWS) {
    shown = MENU_ROWS;
  } else {
    shown = nitems;
  }
  for (i = 0; i < shown; i++) {
    rows[i] = items[i];
  }
  if (nitems > MENU_ROWS) {
    rows[MENU_ROWS - 1] = "More";
  }
  saveui_blitEntries(rows, shown);
  for (GMenuItem = defopt; GMenuItem <= shown && rows[GMenuItem - 1] == NULL; GMenuItem++) {
  }
  if (GMenuItem > shown) {
    GMenuItem = 0;
  }
  saveui_startCrossBlit();
  palette_flushInput();
  GMenuFlag = 1;
  for (;;) {
    key = uiWaitKeyOrMouse();
    switch (key) {
    case KEY_UP:
    case KEY_PAD8:
      do {
        GMenuItem--;
        if (GMenuItem == 0xFF) {
          GMenuItem = shown;
        }
      } while (GMenuItem != 0 && rows[GMenuItem - 1] == NULL);
      saveui_startCrossBlit();
      break;
    case KEY_DOWN:
    case KEY_PAD2:
      do {
        GMenuItem++;
        if (GMenuItem > shown) {
          GMenuItem = 0;
        }
      } while (GMenuItem != 0 && rows[GMenuItem - 1] == NULL);
      saveui_startCrossBlit();
      break;
    case KEY_PGUP:
    case KEY_PAD9:
      if (nitems > MENU_ROWS) {
        if (scrollOfs == 0) {
          scrollOfs = (nitems - 1) / MENU_PAGE * MENU_PAGE;
        } else {
          scrollOfs -= MENU_PAGE;
        }
        MENU_SHOW_PAGE()
        GMenuItem = MENU_ROWS;
        saveui_startCrossBlit();
      }
      break;
    case KEY_PGDN:
    case KEY_PAD3:
      if (nitems > MENU_ROWS) {
        if (scrollOfs + MENU_PAGE >= nitems) {
          scrollOfs = 0;
        } else {
          scrollOfs += MENU_PAGE;
        }
        MENU_SHOW_PAGE()
        GMenuItem = MENU_ROWS;
        saveui_startCrossBlit();
      }
      break;
    case KEY_MOUSE:
      hit = saveui_hitTestRow(rows, shown, 0);
      if (hit == MENU_NONE) {
        break;
      }
      GMenuItem = hit;
      /* fall through: a click selects */
    case KEY_ENTER:
      if (GMenuItem > 0) {
        saveui_drawRowPanel(rows, GMenuItem - 1, 0);
      }
      if (nitems > MENU_ROWS && GMenuItem == MENU_ROWS) {
        /* "More": the next page */
        if (scrollOfs + MENU_PAGE >= nitems) {
          scrollOfs = 0;
        } else {
          scrollOfs += MENU_PAGE;
        }
        MENU_SHOW_PAGE()
        saveui_startCrossBlit();
        break;
      }
      if (GMenuItem != 0) {
        GMenuFlag = 0;
        return GMenuItem + scrollOfs;
      }
      GMenuFlag = 0;
      return 0;
    case KEY_ESC:
    case KEY_RIGHT_CLICK:
      GMenuFlag = 0;
      return 0;
    }
  }
}


/* 4528:0c98 */

/* Edit a string on menu row `row`, starting from `initial` (a stshAlloc block or NULL, which
   this function takes over).  Returns the new string in a stshAlloc block, or NULL when it
   is empty or the entry was cancelled (inputCancelled; Esc also sets UserWantsExit). */
char far *uiReadString(char far *prompt, int16_t row, char far *initial)
{
  uint16_t key;
  unsigned char len;
  uint16_t clearX;
  stg_t far *bg;
  char buf[INPUT_MAX + 1];

  UserWantsExit = 0;
  inputCancelled = 0;
  DRAW_TITLE(prompt)
  if (initial != NULL) {
    strcpy(buf, initial);
  } else {
    buf[0] = '\0';
  }
  len = strlen(buf);
  bg = stshRleCut(MK_FP(VGA_SEG, 0), ROW_X, row * ROW_H + ROW_TEXT_Y, ROW_RIGHT,
                  row * ROW_H + 0x29);
  TextBlitX = ROW_TEXT_X;
  TextBlitY = row * ROW_H + ROW_TEXT_Y;
  clearX = 0;
  saveui_blitRow(bg, buf, &clearX, row);
  blitLoadRleGfx(CUT(trianglsCut4Ofs), ROW_TRIANGLE(row));
  palette_flushInput();
  for (;;) {
    GMenuFlag = 1;
    key = uiWaitKeyOrMouse();
    if ((key & 0xFF) >= ' ' && (key & 0xFF) <= '~' && len < INPUT_MAX && (key & 0xFF) != '@') {
      buf[len] = key;
      buf[len + 1] = '\0';
      if (font_textWidth(buf, FONT03) + font_textWidth("_", FONT03) + ROW_TEXT_X <= ROW_RIGHT + 1) {
        len++;
      }
      buf[len] = '\0';
      saveui_blitRow(bg, buf, &clearX, row);
      continue;
    }
    switch (key) {
    case KEY_LEFT:
    case KEY_BACKSPACE:
    case KEY_PAD4:
      if (len != 0) {
        len--;
        buf[len] = '\0';
        saveui_blitRow(bg, buf, &clearX, row);
      }
      break;
    case KEY_MOUSE:
      if (CANCEL_HIT()) {
        inputCancelled = 1;
        stshFree(bg);
        if (initial != NULL) {
          stshFree(initial);
        }
        GMenuFlag = 0;
        return NULL;
      }
      if (MouseMoved != 0 || MouseX < 0x16 || MouseX > 0x25 ||
          MouseY < row * ROW_H + 0x1A || MouseY > row * ROW_H + 0x28) {
        break;
      }
      /* fall through: a click on the row accepts */
    case KEY_ENTER:
      stshFree(bg);
      GMenuFlag = 0;
      if (!len) {
        if (initial != NULL) {
          stshFree(initial);
        }
        return NULL;
      }
      return strcpy(stshRealloc(initial, len + 1), buf);
    case KEY_ESC:
      UserWantsExit = 1;
      /* fall through */
    case KEY_RIGHT_CLICK:
      inputCancelled = 1;
      stshFree(bg);
      if (initial != NULL) {
        stshFree(initial);
      }
      GMenuFlag = 0;
      return NULL;
    }
  }
}


/* 4528:10a8 */

/* A menu starting at item 1. */
unsigned char uiMenu(char far *title, char far * far *items, int16_t nitems)
{
  return uiMenuSub(title, items, nitems, 1);
}


/* 4528:10c5 */

/* Write `text` (NULL: an empty line) and CR LF to `fd`. */
void saveui_writeLine(int16_t fd, char far *text)
{
  if (text != NULL) {
    write(fd, text, strlen(text));
  }
  write(fd, "\r\n", 2);
}


/* 4528:1104 */

/* Read a line (up to 79 characters, CRs dropped) from `fd` into a new stshAlloc block.
   Returns NULL for an empty line or at the end of the file (^Z). */
char far *saveui_readLine(int16_t fd)
{
  char buf[80];
  int16_t n;

  for (n = 0; n < 0x4F; ) {
    if (read(fd, buf + n, 1) != 1 || buf[n] == '\n') {
      break;
    }
    if (buf[n] != '\r') {
      n++;
    }
  }
  if (buf[0] == 0x1A) {
    n = 0;
  }
  buf[n] = '\0';
  if (n != 0) {
    return strcpy(stshAlloc(n + 1), buf);
  }
  return NULL;
}


/* 4528:1175 */

/* Read saves.txt (a count line, then one name per slot) into `names`.  Returns the count,
   0 if there is no file. */
uint16_t saveui_readSavesList(char far * far *names)
{
  uint16_t count;
  char far *line;
  int16_t fd;
  uint16_t i;

  count = 0;
  fd = open_wait_unlock_and_disk(fmVsprintf("%ssaves.txt", GWorkDir));
  if (fd >= 0) {
    line = saveui_readLine(fd);
    count = atol(line);
    stshFree(line);
    for (i = 0; i < count; i++) {
      names[i] = saveui_readLine(fd);
    }
    close(fd);
  }
  return count;
}


/* 4528:120d */

/* Write `count` save names to saves.txt. */
void saveui_writeSavesList(char far * far *names, uint16_t count)
{
  char line[20];
  uint16_t i;
  int16_t fd;

  fd = creat_wait_unlock_and_disk(fmVsprintf("%ssaves.txt", GWorkDir));
  if (fd >= 0) {
    sprintf(line, "%u", count);
    saveui_writeLine(fd, line);
    for (i = 0; i < count; i++) {
      saveui_writeLine(fd, names[i]);
    }
    close(fd);
  }
}


/* 4528:1288 */

/* Free the save names (except the shared "<Empty>" placeholder) and clear the list. */
void saveui_freeLines(char far * far *names, uint16_t count)
{
  uint16_t i;

  for (i = 0; i < count; i++) {
    if (names[i] != NULL && strcmp(names[i], GSPEmpty) != 0) {
      stshFree(names[i]);
    }
    names[i] = NULL;
  }
}


/* 4528:1303 */

/* The "Change message delay" dialog. */
void saveui_configureMessageDelay(void)
{
  unsigned char done;
  unsigned char choice;
  char far *items[4];

  done = 0;
  GMenuItem = 1;
  do {
    resetTextBlitCycle();
    saveui_blitPanel();
    say(fmVsprintf("Message delay is now %d.", MessageDelay));
    if (MessageDelay != 0) {
      items[0] = "Decrease message delay";
    } else {
      items[0] = NULL;
    }
    if (MessageDelay < MAX_MESSAGE_DELAY) {
      items[1] = "Increase message delay";
    } else {
      items[1] = NULL;
    }
    items[2] = "Test";
    items[3] = "Done";
    choice = uiMenuSub("Change message delay:", items, 4, GMenuItem);
    switch (choice) {
    case MSGDELAY_DECREASE:
      if (MessageDelay != 0) {
        MessageDelay--;
      }
      break;
    case MSGDELAY_INCREASE:
      if (MessageDelay < MAX_MESSAGE_DELAY) {
        MessageDelay++;
      }
      break;
    case MSGDELAY_TEST:
      resetTextBlitCycle();
      say(fmVsprintf("This message appears at the message delay of %d.", MessageDelay));
      say("");
      break;
    case 0:
    case MSGDELAY_DONE:
      done = 1;
      break;
    }
  } while (!done);
}


/* 4528:144e */

/* Draw the (empty) button left of the panel's bottom row. */
void saveui_drawFontHandle(void)
{
  blitLoadRleGfx(CUT(FontHandle), MK_FP(VGA_SEG, 0xC31D));
}


/* 4528:1470 */

/* Draw the "Cancel" button. */
void saveui_drawCancel(void)
{
  saveui_drawFontHandle();
  TextBlitX = 0x1D;
  TextBlitY = 0xB7;
  blitText("Cancel", FONT03, 0xCF, 0xF);
}


/* 4528:14b1 */

/* The options menu, until "Begin Play" (or cancel) with a game loaded. */
void uiMainMenuLoop(void)
{
  unsigned char confirmed;
  unsigned char resume;
  char far * far *saves;
  unsigned char slot;
  char far *yesNo[2] = { "Yes", "No" };
  unsigned char choice;
  char far *menu[8] = { "New Game", "Save Game", "Load Game", "Delete Game", "Quit Game",
                        "Message Delay", "Great Achievements", "Begin Play" };
  uint16_t count;
  uint16_t i;

  say("Stronghold V 1.00");
  blitLoadRleGfx(CUT(GMenuGfxOfs), MK_FP(VGA_SEG, 0x9AF));
  stats_drawStatsPanel();
  saveui_blitPanel();
  saves = stshAlloc(SAVE_SLOTS * sizeof(char far *));
  _fsetmem(saves, SAVE_SLOTS * sizeof(char far *), 0);
  count = 0;
  resume = 0;
  do {
    if (SaveAuto) {
      menu[1] = "Save Game";
    } else {
      menu[1] = NULL;
    }
    if (!GGameInProgress && SaveAuto) {
      menu[7] = "Begin Play";
    } else {
      menu[7] = NULL;
    }
    choice = uiMenu("Select an option:", menu, 8);
    say("");
    switch (choice) {
    case MAINMENU_NEW_GAME:     /* New Game */
      saveui_blitPanel();
      confirmed = 0;
      if (SaveAuto && GWantsExit2) {
        if (uiMenu("Game not saved: Are you sure?", yesNo, 2) == ANSWER_YES) {
          confirmed = 1;
        }
      } else {
        confirmed = 1;
      }
      saveui_blitPanel();
      if (confirmed) {
        copyProtectionCheck();
        saveui_configureNewWorld();
      }
      break;

    case MAINMENU_SAVE_GAME:     /* Save Game: pick a slot (or the "<Empty>" one past the end), name it */
      saveui_blitPanel();
      saveui_freeLines(saves, count);
      count = saveui_readSavesList(saves);
      for (i = 0; i < count; i++) {
        if (saves[i] == NULL) {
          saves[i] = GSPEmpty;
        }
      }
      if (count < SAVE_SLOTS) {
        saves[count] = GSPEmpty;
      }
      count++;
      saveui_drawCancel();
      slot = uiMenu("Save Game:", saves, count);
      saveui_drawFontHandle();
      if (slot != 0) {
        if (strcmp(saves[slot - 1], GSPEmpty) == 0) {
          saveui_blitPanel();
          saveui_drawCancel();
          saves[slot - 1] = uiReadString("Name this save:  (Esc to cancel)", 0, NULL);
          saveui_drawFontHandle();
        } else {
          saveui_blitPanel();
          saveui_drawCancel();
          saves[slot - 1] = uiReadString("Name for this save:  (Esc to cancel)", 0,
                                         saves[slot - 1]);
          saveui_drawFontHandle();
        }
        if (saves[slot - 1] != NULL && strcmp(saves[slot - 1], GSPEmpty) == 0) {
          stshFree(saves[slot - 1]);
          saves[slot - 1] = NULL;
        }
        if (saves[slot - 1] != NULL) {
          if (stSave(slot)) {
            GWantsExit2 = 0;
          } else {
            saves[slot - 1] = NULL;
          }
          for (i = 0; i < count; i++) {
            if (strcmp(saves[i], GSPEmpty) == 0) {
              saves[i] = NULL;
            }
          }
          while (count != 0 && saves[count - 1] == NULL) {
            count--;
          }
          saveui_writeSavesList(saves, count);
        }
      }
      saveui_blitPanel();
      break;

    case MAINMENU_LOAD_GAME:     /* Load Game */
      saveui_blitPanel();
      saveui_freeLines(saves, count);
      count = saveui_readSavesList(saves);
      saveui_drawCancel();
      slot = uiMenu("Load Game:", saves, count);
      saveui_drawFontHandle();
      if (slot != 0) {
        confirmed = 0;
        if (SaveAuto && GWantsExit2) {
          saveui_blitPanel();
          if (uiMenu("Game not saved: Are you sure?", yesNo, 2) == ANSWER_YES) {
            confirmed = 1;
          }
        } else {
          confirmed = 1;
        }
        saveui_blitPanel();
        if (confirmed) {
          save_loadGameFile(slot);
          GWantsExit2 = 0;
        }
      }
      saveui_blitPanel();
      break;

    case MAINMENU_DELETE_GAME:     /* Delete Game */
      saveui_blitPanel();
      saveui_freeLines(saves, count);
      count = saveui_readSavesList(saves);
      saveui_drawCancel();
      slot = uiMenu("Delete Game:", saves, count);
      saveui_drawFontHandle();
      if (slot != 0) {
        saveui_blitPanel();
        if (uiMenu(fmVsprintf("Delete %s: Are you sure?", saves[slot - 1]), yesNo, 2) == ANSWER_YES) {
          save_deleteGameFile(slot);
          stshFree(saves[slot - 1]);
          saves[slot - 1] = NULL;
          while (count != 0 && saves[count - 1] == NULL) {
            count--;
          }
        }
      }
      saveui_writeSavesList(saves, count);
      saveui_blitPanel();
      break;

    case MAINMENU_QUIT_GAME:     /* Quit Game: autosave to slot 0 */
      saveui_blitPanel();
      if (SaveAuto) {
        stSave(0);
      }
      stExit(0);
      break;

    case MAINMENU_MESSAGE_DELAY:
      saveui_configureMessageDelay();
      saveui_blitPanel();
      break;

    case MAINMENU_ACHIEVEMENTS:
      scores_showAchievements();
      break;

    case UIMENU_CANCEL:
    case MAINMENU_BEGIN_PLAY:     /* Begin Play (or cancel) */
      if (!GGameInProgress && SaveAuto) {
        resume = 1;
      }
      break;
    }
  } while (!SaveAuto || !resume);
  saveui_freeLines(saves, count);
  stshFree(saves);
  ui_drawLeaderPanel();
}


/* 4528:1ae8 */

/* The new-world dialog: pick the world (its map seed; 1 loads the demo save from STRONG.DAT,
   7 seeds from the clock) and the hostility level (4: custom enemy counts), then reset the
   game. */
void saveui_configureNewWorld(void)
{
  int16_t wave;
  int16_t high;
  int16_t medium;
  int16_t low;
  unsigned char choice;
  unsigned char world;
  int32_t seeds[5] = { 100, 200, 300, 400, 1026093L };
  char far *levels[5] = { "Peaceful", "Aggressive", "Hostile", "Custom", "Return" };
  char far *worlds[8] = { "First City", "World 1", "World 2", "World 3", "World 4", "World 5",
                          "Random", "Return" };

  choice = uiMenu("Which new world:", worlds, 7);
  saveui_blitPanel();
  if (choice == WORLD_MENU_RETURN || !choice) {
    return;
  }
  if (choice == WORLD_RANDOM) {
    GSeed = BIOS_TICKS;
  } else if (choice == WORLD_FIRST_CITY) {
    save_loadArchiveGame();
    return;
  } else {
    GSeed = seeds[choice - 2];
  }
  srand8(GSeed);
  world = choice - 1;
  choice = uiMenu("Hostility level:", levels, 5);
  saveui_blitPanel();
  if (choice == HOSTILITY_MENU_RETURN || !choice) {
    return;
  }
  if (choice == DIFF_CUSTOM) {
    low = saveui_readNumberPrompt("Low intelligence enemies:", 6);
    saveui_blitPanel();
    if (low < 0) {
      if (inputCancelled) {
        return;
      }
      low = 0;
    }
    medium = saveui_readNumberPrompt("Medium intelligence enemies:", 6);
    saveui_blitPanel();
    if (medium < 0) {
      if (inputCancelled) {
        return;
      }
      medium = 0;
    }
    high = saveui_readNumberPrompt("High intelligence enemies:", 6);
    saveui_blitPanel();
    if (high < 0) {
      if (inputCancelled) {
        return;
      }
      high = 0;
    }
    wave = saveui_readNumberPrompt("Size of second wave:", 6);
    saveui_blitPanel();
    if (wave < 0) {
      if (inputCancelled) {
        return;
      }
      wave = 0;
    }
    if (low + medium + high + wave > MAX_ENEMIES) {
      say("Too many enemies. 60 enemies maximum.");
      return;
    }
    lowIntelEnemies[0] = low;
    medIntelEnemies[0] = medium;
    highIntelEnemies[0] = high;
    secondWaveSize[0] = wave;
  }
  Difficulty = choice;
  worldIndex = world;
  say("Resetting game...");
  init_resetGameState();
  say("New world complete.");
}


/* 4528:1d0f */

/* The value of the decimal digits in `str` (other characters are skipped). */
int16_t saveui_parseNumber(char far *str)
{
  int16_t n;

  for (n = 0; *str != '\0'; str++) {
    if (isdigit(*str)) {
      n = n * 10 + *str - '0';
    }
  }
  return n;
}


/* 4528:1d55 */

/* Read a number of up to 2 digits on menu row `row`.  Returns it, or -1 if nothing was
   entered or the entry was cancelled (inputCancelled). */
int16_t saveui_readNumberPrompt(char far *prompt, int16_t row)
{
  uint16_t key;
  unsigned char len;
  uint16_t clearX;
  stg_t far *bg;
  char buf[INPUT_MAX + 1];

  inputCancelled = 0;
  DRAW_TITLE(prompt)
  len = 0;
  buf[0] = '\0';
  bg = stshRleCut(MK_FP(VGA_SEG, 0), ROW_X, row * ROW_H + ROW_TEXT_Y, ROW_RIGHT,
                  row * ROW_H + 0x27);
  TextBlitX = ROW_TEXT_X;
  TextBlitY = row * ROW_H + ROW_TEXT_Y;
  clearX = 0;
  saveui_blitRow(bg, buf, &clearX, row);
  palette_flushInput();
  for (;;) {
    key = uiWaitKeyOrMouse();
    if (isdigit(key & 0xFF) && len < NUMBER_MAX) {
      buf[len] = key;
      buf[len + 1] = '\0';
      if (font_textWidth(buf, FONT03) + font_textWidth("_", FONT03) + ROW_TEXT_X <= ROW_RIGHT + 1) {
        len++;
      }
      buf[len] = '\0';
      saveui_blitRow(bg, buf, &clearX, row);
      continue;
    }
    switch (key) {
    case KEY_LEFT:
    case KEY_BACKSPACE:
    case KEY_PAD4:
      if (len != 0) {
        len--;
        buf[len] = '\0';
        saveui_blitRow(bg, buf, &clearX, row);
      }
      break;
    case KEY_MOUSE:
      if (MouseMoved != 0) {
        break;
      }
      /* fall through: a click accepts */
    case KEY_ENTER:
      stshFree(bg);
      if (!len) {
        return -1;
      }
      return saveui_parseNumber(buf);
    case KEY_ESC:
    case KEY_RIGHT_CLICK:
      inputCancelled = 1;
      stshFree(bg);
      return -1;
    }
  }
}
