/*
 * main.c - program entry and the main-screen keyboard loop.
 * original: 1301:000c - 1301:08d1 (1 function)
 */
#include "recovered.h"


/* 2410:0094: the first byte of MAIN.C's data, the empty string GExeArg points to when the
   game is started without an argument.  It must stay here: with it MAIN.C's initialised data
   is 67 bytes (this byte + the three literals below), which TLINK pads to the original 68;
   without it everything from bigcompFrame (0x00d8) starts two bytes early. */
char s__2410_0094[1] = { 0x00 };

/* GGameState values traced while the loop runs (printed with the "debug" argument) */
#define STATE_INPUT         0x21    /* a key was read */
#define STATE_DISPATCH      0x16    /* handling it */
#define STATE_IDLE          0x17    /* done */

#define KEY_PAUSE_MENU      0xffff  /* draw_waitForInput: the pause button was clicked */

/* BIOS keys (scan code << 8 | ASCII) */
#define KEY_ESC             0x011b
#define KEY_1               0x0231
#define KEY_2               0x0332
#define KEY_3               0x0433
#define KEY_4               0x0534
#define KEY_5               0x0635
#define KEY_MINUS           0x0c2d
#define KEY_PLUS            0x0d2b
#define KEY_SEMI_EQUALS     0x0d3b  /* ';' with the '=' scan code, kept as in the original */
#define KEY_EQUALS          0x0d3d
#define KEY_SHIFT_TAB       0x0f00
#define KEY_TAB             0x0f09
#define KEY_R               0x1352
#define KEY_r               0x1372
#define KEY_T               0x1454
#define KEY_t               0x1474
#define KEY_O               0x184f
#define KEY_o               0x186f
#define KEY_P               0x1950
#define KEY_p               0x1970
#define KEY_ENTER           0x1c0d
#define KEY_A               0x1e41
#define KEY_a               0x1e61
#define KEY_G               0x2247
#define KEY_g               0x2267
#define KEY_L               0x2646
#define KEY_l               0x266c
#define KEY_C               0x2e43
#define KEY_c               0x2e63
#define KEY_V               0x2f56
#define KEY_v               0x2f76
#define KEY_B               0x3042
#define KEY_b               0x3062
#define KEY_COMMA           0x332c
#define KEY_LESS            0x333c
#define KEY_PERIOD          0x342e
#define KEY_GREATER         0x343e
#define KEY_SPACE           0x3920
#define KEY_F1              0x3b00
#define KEY_F5              0x3f00
#define KEY_F6              0x4000
#define KEY_F7              0x4100
#define KEY_F8              0x4200
#define KEY_HOME            0x4700
#define KEY_UP              0x4800
#define KEY_PGUP            0x4900
#define KEY_PAD_MINUS_9     0x492d  /* '-' with the PgUp scan code */
#define KEY_PAD_MINUS       0x4a2d
#define KEY_LEFT            0x4b00
#define KEY_PAD_4           0x4b34
#define KEY_PAD_5           0x4c35
#define KEY_RIGHT           0x4d00
#define KEY_PAD_PLUS        0x4e2b
#define KEY_END             0x4f00
#define KEY_PAD_1           0x4f31
#define KEY_DOWN            0x5000
#define KEY_PAD_2           0x5032
#define KEY_PGDN            0x5100
#define KEY_PAD_3           0x5133

/* ovc41_scrollBackdrop directions */
#define SCROLL_UP           0
#define SCROLL_RIGHT        1
#define SCROLL_DOWN         2
#define SCROLL_LEFT         3

#define MENU_ITEM_COUNT     6       /* GMenuItem 0..4 are the party slots, 5 the "general" item */
#define LAST_SLOT_ITEM      4
#define MENU_ITEM_NONE      5
#define MENU_ITEM_DISABLED  0xff

/* MenuMode */
#define MENU_MODE_BROWSE    0
#define MENU_MODE_STATUS    1
#define MENU_MODE_ORDERS    2

#define SCREEN_SEG          0xa000

/* timePassing is declared as a word, but this flag is its low byte only */
#define TIME_PASSING_FLAG   (*(unsigned char far *)&timePassing)

/* Mark the selected party slot's cursor at (x, y) of the square view and show its status. */
#define PLACE_SLOT_CURSOR(x, y)                 \
  if (GMenuItem <= LAST_SLOT_ITEM) {            \
    draw_menuCursor((x), (y));                  \
    ovc41_unitStatusText(GMenuItem);            \
    MenuMode = MENU_MODE_STATUS;                \
  }

/* Change the number of units the selected slot orders to the square by `delta`. */
#define CHANGE_SLOT_COUNT(delta)                                                     \
  if (GMenuItem <= LAST_SLOT_ITEM) {                                                 \
    MenuMode = MENU_MODE_ORDERS;                                                     \
    draw_updateRowBar(CurSquareRec.count[GMenuItem] delta, SCREEN_SEG);              \
    attact_updateAttractEntry(GMenuItem, 1);                                         \
    draw_textTalkwin9Lbm();                                                          \
  }


/* 1301:000c */

void main(int argc, char far * far *argv)
{
  unsigned char item;
  unsigned key;

  FAR_T_AS(char, GGameExe) = argv[0];
  if (argc >= 2) {
    FAR_T_AS(char, GExeArg) = argv[1];
  } else {
    FAR_T_AS(char, GExeArg) = s__2410_0094;
  }
  init_game();
  while (!(unsigned char)run_demo()) {
  }
  suppressLoadError = 1;
  save_loadGameFile(0);
  suppressLoadError = 0;
  GOngoingBattle = 0;
  GBattleMode = 0;
  GMenuItem = MENU_ITEM_NONE;
  MenuMode = MENU_MODE_STATUS;
  menuEnteredFlag = 1;
  uiMainMenu();
  play_sfx(7, 0);

  while (1) {
    MiceUnkState = 1;
    key = draw_waitForInput();
    TextBlitDstSeg = SCREEN_SEG;
    GGameState = STATE_INPUT;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    if (key == KEY_PAUSE_MENU) {
      draw_pauseMenu();
    }
    GGameState = STATE_DISPATCH;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }

    switch (key) {
    case KEY_TAB:
    case KEY_SHIFT_TAB:         /* previous enabled menu item */
      do {
        if (GMenuItem != 0) {
          GMenuItem--;
        } else {
          GMenuItem = MENU_ITEM_NONE;
        }
      } while (GMenuItem != MENU_ITEM_NONE && MenuItemEnabled[GMenuItem] == MENU_ITEM_DISABLED);
      MenuMode = MENU_MODE_BROWSE;
      draw_toolbarLabels();
      draw_textTalkwin9Lbm();
      break;

    case KEY_ENTER:             /* next enabled menu item */
      do {
        GMenuItem++;
        if (GMenuItem >= MENU_ITEM_COUNT) {
          GMenuItem = 0;
        }
      } while (GMenuItem != MENU_ITEM_NONE && MenuItemEnabled[GMenuItem] == MENU_ITEM_DISABLED);
      MenuMode = MENU_MODE_BROWSE;
      draw_toolbarLabels();
      draw_textTalkwin9Lbm();
      break;

    case KEY_UP:    ovc41_scrollBackdrop(SCROLL_UP, 0);    break;
    case KEY_LEFT:  ovc41_scrollBackdrop(SCROLL_LEFT, 0);  break;
    case KEY_DOWN:  ovc41_scrollBackdrop(SCROLL_DOWN, 0);  break;
    case KEY_RIGHT: ovc41_scrollBackdrop(SCROLL_RIGHT, 0); break;
    case KEY_PGUP:  ovc41_scrollBackdrop(SCROLL_UP, 1);    break;
    case KEY_HOME:  ovc41_scrollBackdrop(SCROLL_LEFT, 1);  break;
    case KEY_PGDN:  ovc41_scrollBackdrop(SCROLL_DOWN, 1);  break;
    case KEY_END:   ovc41_scrollBackdrop(SCROLL_RIGHT, 1); break;

    case KEY_F5: land_info(0); break;
    case KEY_F6: land_info(1); break;
    case KEY_F7: land_info(2); break;
    case KEY_F8: land_info(3); break;

    case KEY_G:
    case KEY_g:                 /* select the general item */
      GMenuItem = MENU_ITEM_NONE;
      MenuMode = MENU_MODE_STATUS;
      draw_toolbarLabels();
      draw_textTalkwin9Lbm();
      break;

    case KEY_P:
    case KEY_p:
      toggle_pause();
      break;

    case KEY_V:
    case KEY_v:
      ovc41_cannotSeeTerrainNotice();
      break;

    case KEY_ESC:
    case KEY_F1:
      attact_refreshAgentState();
      uiMainMenu();
      break;

    case KEY_1:
    case KEY_2:
    case KEY_3:
    case KEY_4:
    case KEY_5:
    case KEY_PAD_1:
    case KEY_PAD_2:
    case KEY_PAD_3:
    case KEY_PAD_4:
    case KEY_PAD_5:             /* select party slot 1..5; again toggles its orders mode */
      item = (key & 0xf) - 1;
      if (MenuItemEnabled[item] == MENU_ITEM_DISABLED) {
        break;
      }
      if (GMenuItem == item && MenuMode == MENU_MODE_STATUS) {
        MenuMode = MENU_MODE_ORDERS;
      } else {
        MenuMode = MENU_MODE_STATUS;
      }
      GMenuItem = item;
      if (MenuMode == MENU_MODE_ORDERS) {
        attact_updateAttractEntry(GMenuItem, 1);
      }
      draw_toolbarLabels();
      draw_textTalkwin9Lbm();
      if (MenuMode == MENU_MODE_STATUS) {
        ovc41_unitStatusText(GMenuItem);
      }
      break;

    case KEY_SPACE:             /* let time pass */
      if (!GOngoingBattle && ovc15_cellWindowFlagged()) {
        drawTextAt("Sorry, you may not pass time during a battle.", SCREEN_SEG);
        break;
      }
      TIME_PASSING_FLAG = 1;
      drawTextAt("Time passes...", SCREEN_SEG);
      if (GPaused) {
        GPaused = 0;
        update_pause_button();
        ovc28_waitTicks(3);
        GPaused = 1;
        update_pause_button();
      }
      break;

    case KEY_A:
    case KEY_a:
      if (GMenuItem <= LAST_SLOT_ITEM) {
        if (!GOngoingBattle) {
          ovc41_cannotSeeTerrainNotice();
        }
        ui_textDefineRegionCommand(GMenuItem);
      }
      break;

    case KEY_O:
    case KEY_o:
      if (trianglesShown) {
        manage_textHalflingCastle();
      }
      break;

    case KEY_C:
    case KEY_c:
      PLACE_SLOT_CURSOR(0x1c, 0xe)
      break;

    case KEY_T:
    case KEY_t:
    case KEY_COMMA:
      PLACE_SLOT_CURSOR(0, 0x1c)
      break;

    case KEY_R:
    case KEY_r:
    case KEY_PERIOD:
      PLACE_SLOT_CURSOR(0x38, 0x1c)
      break;

    case KEY_L:
    case KEY_l:
    case KEY_B:
    case KEY_b:
      PLACE_SLOT_CURSOR(0x1c, 0)
      break;

    case KEY_MINUS:
    case KEY_LESS:
    case KEY_PAD_MINUS_9:
    case KEY_PAD_MINUS:
      CHANGE_SLOT_COUNT(- 1)
      break;

    case KEY_PLUS:
    case KEY_SEMI_EQUALS:
    case KEY_EQUALS:
    case KEY_GREATER:
    case KEY_PAD_PLUS:
      CHANGE_SLOT_COUNT(+ 1)
      break;
    }

    if (GGameInProgress) {
      uiMainMenu();
    }
    GGameState = STATE_IDLE;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
  }
}
