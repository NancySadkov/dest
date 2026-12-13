/*
 * ovc34_unit.c - the player's field of view on the map, and the battle-time region command:
 * drag a rectangle over the map and set the triangles of, ready, unassign or send home every
 * unit of one leader inside it.
 * original: 6616:0000 - 6616:13e2 (6 functions; 13e3.. is data)
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define SCREEN_W            320

#define MAP_W               148         /* map columns */
#define MAP_H               60          /* map rows */
#define MAPF_VISIBLE        0x08        /* GMapFlags: seen by one of the player's units */
#define FIRST_BUILDING      0xF8        /* GUnits[0 .. 0xF7] are the building-type templates */
#define NO_OWNER            0xFF
#define LEADER_FLAG_SIGHT   0x08        /* char_sheet_t.flags5d: +5 sight for the leader's buildings */

/* The map window on the screen: map column c is drawn at x = (c - MapOriginX) * 2 + 12,
   map row r at y = (r - MapOriginY) * 3 + 7. */
#define WIN_LEFT            0x0C
#define WIN_TOP             7
#define WIN_RIGHT           0xDE
#define WIN_BOTTOM          0x96
#define WIN_OFS             (WIN_TOP * SCREEN_W + WIN_LEFT)

/* <dos.h>'s far pointer construction (a _seg pointer plus a near offset). */
#define SEG_OFS(seg, ofs)   ((unsigned char _seg *)(seg) + (unsigned char near *)(ofs))
#define SCREEN_TO_ROW(y)    (((y) - 9) / 3 + MapOriginY)
#define SCREEN_TO_COL(x)    ((MapOriginX + (((unsigned)(x) - WIN_LEFT) >> 1) + 2) & 0xFFFC)

/* GUnitDescriptions holds four 7-entry tables of class names. */
#define CLASS_PLURAL        7           /* "fighters", "mages", ... */
#define CLASS_NOUN          21          /* "fighter", "mage", ... */

/* Orders picked in the region command (keyprocessor_handleCursorKeys / mouse buttons). */
#define ORDER_NONE          0
#define ORDER_TRIANGLES     1           /* Enter / left click: set the triangles */
#define ORDER_UNASSIGN      2           /* U */
#define ORDER_READY         3           /* R */
#define ORDER_HOME          4           /* H */

#define ORDERS_READY        0x01        /* ENT_ORDERS bits */
#define ORDERS_HOME         0x02
#define ORDERS_MASK         0x07

#define MAX_SQUARE_RECS     300
#define PARTY_SLOTS         5

#define KEY_R               0x1352
#define KEY_r               0x1372
#define KEY_U               0x1655
#define KEY_u               0x1675
#define KEY_ENTER           0x1C0D
#define KEY_H               0x2348
#define KEY_h               0x2368
#define KEY_HOME            0x4700
#define KEY_PAD7            0x4737
#define KEY_UP              0x4800
#define KEY_PAD8            0x4838
#define KEY_PGUP            0x4900
#define KEY_PAD9            0x4939
#define KEY_LEFT            0x4B00
#define KEY_PAD4            0x4B34
#define KEY_RIGHT           0x4D00
#define KEY_PAD6            0x4D36
#define KEY_END             0x4F00
#define KEY_PAD1            0x4F31
#define KEY_DOWN            0x5000
#define KEY_PAD2            0x5032
#define KEY_PGDN            0x5100
#define KEY_PAD3            0x5133

/* Entity fields that the agnt_t layout does not name. */
#define ENT_PARTY(e)        AGNT_FIELD(e, entity, 3)    /* +0x1a: owning leader */
#define ENT_ORDERS(e)       AGNT_FIELD(e, flags32, 1)   /* +0x33: ORDERS_* bits */


/* 6616:0000 */

/* How far around building GUnits[unit] the player can see: the building type's sight,
   x1.5 on a quality-3 spot and x2 on a quality-4 spot, +5 for an owner with
   LEADER_FLAG_SIGHT. */
int unit_sightRadius(int unit)
{
  unsigned char owner;
  int x;
  int y;
  int radius;

  x = GUnits[unit].x;
  y = GUnits[unit].y;
  radius = BuildingTypes[GUnits[unit].bldType].sight;
  switch ((unsigned char)constr_placementQuality(x, y)) {
  case 3:
    radius = (radius + radius + radius) >> 1;
    break;
  case 4:
    radius <<= 1;
    break;
  }
  owner = GUnits[unit].unitType;
  if (owner != NO_OWNER && (GLeaderSheets[owner]->flags5d & LEADER_FLAG_SIGHT)) {
    radius += 5;
  }
  return radius;
}


/* 6616:00d8 */

/* When mapDirty is set, recompute MAPF_VISIBLE: the squares around the player's agents and
   around the buildings of the player's side. */
void unit_markVisibility(void)
{
  unsigned char owner;
  unsigned gindex;
  int x;
  int y;
  unsigned i;
  int left;
  int right;
  int top;
  int bottom;
  int radius;

  if (!mapDirty) {
    return;
  }
  mapDirty = 0;
  driver_clearMapFlagsRect((uint32_t)GMapFlags, 0, 0, MAP_W - 1, MAP_H - 1, ~MAPF_VISIBLE);
  for (i = 0; i < EntityCount; i++) {
    gindex = Entities[i].base.gindex;
    if (!AgntGs[gindex].ai) {
      if (gindex == 3) {
        radius = 15;
      } else if (gindex == 11) {
        radius = 8;
      } else {
        radius = 5;
      }
      x = Entities[i].base.x;
      y = Entities[i].base.y;
      left = alignUp4(x - radius * 2) - 2;
      right = alignUp4(x + radius * 2) + 1;
      if (left < 0) {
        left = 0;
      }
      if (right >= MAP_W) {
        right = MAP_W - 1;
      }
      top = y - radius;
      bottom = y + radius;
      if (top < 0) {
        top = 0;
      }
      if (bottom >= MAP_H) {
        bottom = MAP_H - 1;
      }
      driver_setMapFlagsRect((uint32_t)GMapFlags, left, top, right, bottom, MAPF_VISIBLE);
    }
  }
  for (i = FIRST_BUILDING; i < GUnitCount; i++) {
    if (BuildingTypes[GUnits[i].bldType].sight != 0) {
      owner = GUnits[i].unitType;
      if (owner != NO_OWNER && !GLeaderSheets[owner]->faction) {
        radius = unit_sightRadius(i);
        x = GUnits[i].x;
        y = GUnits[i].y;
        left = alignUp4(x - radius * 2) - 2;
        right = alignUp4(x + radius * 2) + 1;
        if (left < 0) {
          left = 0;
        }
        if (right >= MAP_W) {
          right = MAP_W - 1;
        }
        top = y - radius;
        bottom = y + radius;
        if (top < 0) {
          top = 0;
        }
        if (bottom >= MAP_H) {
          bottom = MAP_H - 1;
        }
        driver_setMapFlagsRect((uint32_t)GMapFlags, left, top, right, bottom, MAPF_VISIBLE);
      }
    }
  }
}


/* 6616:03bd */

/* Drain the keyboard and apply the last key to the region cursor (screen position *x, *y,
   kept inside the map window on the map's 8x3 pixel grid) or to *order.  Answers 1 for a key
   that has no meaning here (the caller aborts), else 0. */
unsigned char keyprocessor_handleCursorKeys(int far *x, int far *y, unsigned char far *order)
{
  unsigned key;

  ovc13_flashPalette();
  if (biosKeyAvail()) {
    key = gameProcessKey();
    while (biosKeyAvail()) {
      key = gameProcessKey();
    }
    switch (key) {
    case KEY_ENTER:
      *order = ORDER_TRIANGLES;
      break;
    case KEY_UP:
    case KEY_PAD8:
      if (*y > 10) {
        *y -= 3;
      } else {
        *y = ((unsigned)*y - WIN_TOP) % 3 + WIN_TOP;
      }
      break;
    case KEY_LEFT:
    case KEY_PAD4:
      if (*x > 0x14) {
        *x -= 8;
      } else {
        *x = (((unsigned)*x - WIN_LEFT) & 7) + WIN_LEFT;
      }
      break;
    case KEY_DOWN:
    case KEY_PAD2:
      if (*y + 3 < WIN_BOTTOM) {
        *y += 3;
      } else {
        *y = WIN_BOTTOM - (WIN_BOTTOM - *y) % 3u;
      }
      break;
    case KEY_RIGHT:
    case KEY_PAD6:
      if (*x + 8 < WIN_RIGHT) {
        *x += 8;
      } else {
        *x = WIN_RIGHT - ((WIN_RIGHT - *x) & 7);
      }
      break;
    case KEY_PGUP:
    case KEY_PAD9:
      if (*y > 0x1F) {
        *y -= 0x18;
      } else {
        *y = ((unsigned)*y - WIN_TOP) % 3 + WIN_TOP;
      }
      break;
    case KEY_HOME:
    case KEY_PAD7:
      if (*x > 0x2C) {
        *x -= 0x20;
      } else {
        *x = (((unsigned)*x - WIN_LEFT) & 7) + WIN_LEFT;
      }
      break;
    case KEY_PGDN:
    case KEY_PAD3:
      if (*y + 0x18 < WIN_BOTTOM) {
        *y += 0x18;
      } else {
        *y = WIN_BOTTOM - (WIN_BOTTOM - *y) % 3u;
      }
      break;
    case KEY_END:
    case KEY_PAD1:
      if (*x + 0x20 < WIN_RIGHT) {
        *x += 0x20;
      } else {
        *x = WIN_RIGHT - ((WIN_RIGHT - *x) & 7);
      }
      break;
    case KEY_R:
    case KEY_r:
      *order = ORDER_READY;
      break;
    case KEY_H:
    case KEY_h:
      *order = ORDER_HOME;
      break;
    case KEY_U:
    case KEY_u:
      *order = ORDER_UNASSIGN;
      break;
    default:
      return 1;
    }
  }
  return 0;
}


/* 6616:0689 */

/* During a battle: let the player drag a rectangle over the map window and apply an order
   to every unit of the leader in party slot `slot` inside it.  Left click / Enter sets their
   squares' triangles to the slot's, R readies, U unassigns and H sends them home; the right
   button or any other key aborts. */
void unit_defineRegionCommand(unsigned char slot)
{
  void far *buf;
  unsigned bufSeg;
  int count;
  int tmp;
  brect_t rect;
  stg_t far *bg;
  int startX;
  int startY;
  int endX;
  int endY;
  int x0;
  int y0;
  int x1;
  int y1;
  int prevMouseX;
  int prevMouseY;
  int mouseX;
  int mouseY;
  int prevCursorX;
  int prevCursorY;
  int cursorX;
  int cursorY;
  int row;
  unsigned char order;
  unsigned char party;
  unsigned char cls;
  unsigned char dirtyRows[PARTY_SLOTS];
  char msg[240];
  char name[120];
  unsigned i;

  if (!GOngoingBattle) {
    return;
  }
  miceBlitRect(&BlitRects[1]);
  party = MenuItemEnabled[slot];
  if (party == NO_OWNER) {
    return;
  }
  cls = GLeaderSheets[party]->cls;
  if (cls == NO_OWNER) {
    return;
  }
  say(stsprintf(msg, "Define region to command %s loyal to %s.",
                GUnitDescriptions[CLASS_PLURAL + cls], GLeaderSheets[party]->nameText));
  while (init2_pollMouse(&mouseX, &mouseY))
    ;
  while (biosKeyAvail()) {
    gameProcessKey();
  }

  /* Save the map window; the frames are composed off screen, in the aligned buffer. */
  memcpy(&rect, &BlitRects[0], sizeof(rect));
  rect.seg = VGA_SEG;
  miceRestoreArea(&rect);
  bg = stshRleCut(MK_FP(VGA_SEG, 0), WIN_LEFT, WIN_TOP, WIN_RIGHT, WIN_BOTTOM);
  miceBlitRect(&rect);
  buf = stshAlloc(64000L + 15);
  bufSeg = FP_SEG(alignToSeg(buf));

  /* First corner. */
  prevMouseX = mouseX;
  prevMouseY = mouseY;
  cursorX = (GfxRndSeed - MapOriginX) * 2 + WIN_LEFT - 5;
  cursorY = (GfxRndSeed2 - MapOriginY) * 3 + WIN_TOP - 1 + 2;
  prevCursorX = -1;
  prevCursorY = -1;
  order = ORDER_NONE;
  rightButtonLatch = 0;
  do {
    if (keyprocessor_handleCursorKeys(&cursorX, &cursorY, &order)) {
      goto aborted;
    }
    if (cursorX != prevCursorX || cursorY != prevCursorY) {
      prevCursorX = cursorX;
      startX = cursorX;
      prevCursorY = cursorY;
      startY = cursorY;
      rect.seg = bufSeg;
      blitLoadRleGfx(bg, SEG_OFS(bufSeg, WIN_OFS));
      blitGfx10(FAR_T_AS(stg_t, MiceCursors[3]), cursorX - 6, cursorY - 5, &rect, 0);
      miceBlitRect(&rect);
      blitRect(&rect);
      miceUpdate();
    }
    if (!order) {
      order = init2_pollMouse(&mouseX, &mouseY);
    }
    if (rightButtonLatch) {
      goto aborted;
    }
    if (mouseX != prevMouseX || mouseY != prevMouseY) {
      prevMouseX = mouseX;
      startX = mouseX;
      prevMouseY = mouseY;
      startY = mouseY;
    }
  } while (!order);
  if (startX < WIN_LEFT || startX > WIN_RIGHT || startY < WIN_TOP || startY > WIN_BOTTOM) {
    goto aborted;
  }

  /* Second corner: rubber-band the rectangle and report how many units it holds. */
  while (init2_pollMouse(&mouseX, &mouseY))
    ;
  x1 = -1;
  y1 = -1;
  endX = startX;
  endY = startY;
  order = ORDER_NONE;
  do {
    if (keyprocessor_handleCursorKeys(&cursorX, &cursorY, &order)) {
      goto aborted;
    }
    if (cursorX != prevCursorX || cursorY != prevCursorY) {
      prevCursorX = cursorX;
      endX = cursorX;
      prevCursorY = cursorY;
      endY = cursorY;
    }
    if (endX < WIN_LEFT) {
      endX = WIN_LEFT;
    }
    if (endX > WIN_RIGHT) {
      endX = WIN_RIGHT;
    }
    if (endY < WIN_TOP) {
      endY = WIN_TOP;
    }
    if (endY > WIN_BOTTOM) {
      endY = WIN_BOTTOM;
    }
    /* x1, y1 hold the corner drawn last until they are reused for the map rectangle. */
    if (x1 != endX || y1 != endY) {
      rect.seg = bufSeg;
      blitLoadRleGfx(bg, SEG_OFS(bufSeg, WIN_OFS));
      driver_drawLine(startX, startY, endX, startY, 0xFF, bufSeg);
      driver_drawLine(startX, startY, startX, endY, 0xFF, bufSeg);
      driver_drawLine(endX, startY, endX, endY, 0xFF, bufSeg);
      driver_drawLine(startX, endY, endX, endY, 0xFF, bufSeg);
      miceBlitRect(&rect);
      blitRect(&rect);
      miceUpdate();
      y1 = SCREEN_TO_ROW(endY);
      x1 = SCREEN_TO_COL(endX);
      y0 = SCREEN_TO_ROW(startY);
      x0 = SCREEN_TO_COL(startX);
      if (x1 < x0) {
        tmp = x1;
        x1 = x0;
        x0 = tmp;
      }
      if (y1 < y0) {
        tmp = y1;
        y1 = y0;
        y0 = tmp;
      }
      count = 0;
      for (i = 0; i < EntityCount; i++) {
        if (ENT_PARTY(&Entities[i].base) == party &&
            (unsigned)Entities[i].base.x >= x0 && (unsigned)Entities[i].base.x <= x1 &&
            (unsigned)Entities[i].base.y >= y0 && (unsigned)Entities[i].base.y <= y1) {
          count++;
        }
      }
      resetTextBlitCycle();
      uiNotify(stsprintf(msg, "%d %s%s loyal to %s found. Left click: set triangles. "
                              "R: ready. U: unassign. H: home. Right click: abort.",
                         count, GUnitDescriptions[CLASS_NOUN + cls], ovc41_pluralSuffix(count),
                         ovc45_compute9(name, GLeaderSheets[party]->nameText,
                                        (char far *)FAR_T_AS(font_t, Font03), 0x43, 3)),
               VGA_SEG);
    }
    x1 = endX;
    y1 = endY;
    if (!order) {
      order = init2_pollMouse(&mouseX, &mouseY);
    }
    if (rightButtonLatch) {
      goto aborted;
    }
    if (mouseX != prevMouseX || mouseY != prevMouseY) {
      prevMouseX = mouseX;
      endX = mouseX;
      prevMouseY = mouseY;
      endY = mouseY;
    }
  } while (!order);
  miceRestoreArea(&BlitRects[1]);
  if (endX < WIN_LEFT || endX > WIN_RIGHT || endY < WIN_TOP || endY > WIN_BOTTOM) {
    goto aborted;
  }

  /* Apply the order. */
  y1 = SCREEN_TO_ROW(endY);
  x1 = SCREEN_TO_COL(endX);
  y0 = SCREEN_TO_ROW(startY);
  x0 = SCREEN_TO_COL(startX);
  if (x0 > x1) {
    tmp = x0;
    x0 = x1;
    x1 = tmp;
  }
  if (y0 > y1) {
    tmp = y0;
    y0 = y1;
    y1 = tmp;
  }
  _fmemset(dirtyRows, 0, PARTY_SLOTS);
  count = 0;
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) == party &&
        (unsigned)Entities[i].base.x >= x0 && (unsigned)Entities[i].base.x <= x1 &&
        (unsigned)Entities[i].base.y >= y0 && (unsigned)Entities[i].base.y <= y1) {
      if (order >= ORDER_UNASSIGN) {
        unit_setEntityOrders(order, i, dirtyRows);
      } else {
        unit_setSquareTriangle(slot, Entities[i].base.x, Entities[i].base.y);
      }
      count++;
    }
  }
  for (row = 0; row <= PARTY_SLOTS - 1; row++) {
    if (dirtyRows[row]) {
      ovc41_redrawMenuRow(row);
    }
  }
  constr_flushDirtyRects();
  resetTextBlitCycle();
  if (order == ORDER_TRIANGLES) {
    say(stsprintf(msg, "Priorities adjusted for %d %s%s.", count,
                  GUnitDescriptions[CLASS_NOUN + cls], ovc41_pluralSuffix(count)));
  } else if (order == ORDER_UNASSIGN) {
    say(stsprintf(msg, "%d %s%s unassigned.", count,
                  GUnitDescriptions[CLASS_NOUN + cls], ovc41_pluralSuffix(count)));
  } else if (order == ORDER_READY) {
    say(stsprintf(msg, "%d %s%s readied.", count,
                  GUnitDescriptions[CLASS_NOUN + cls], ovc41_pluralSuffix(count)));
  } else if (order == ORDER_HOME) {
    say(stsprintf(msg, "%d %s%s homed.", count,
                  GUnitDescriptions[CLASS_NOUN + cls], ovc41_pluralSuffix(count)));
  }
  inputUpdate(MessageDelay * 2 + 0x24);
  goto restore;

aborted:
  miceRestoreArea(&BlitRects[1]);
  say("Region selection aborted.");
restore:
  rect.seg = bufSeg;
  blitLoadRleGfx(bg, SEG_OFS(bufSeg, WIN_OFS));
  miceBlitRect(&rect);
  blitRect(&rect);
  miceUpdate();
  stshFree(bg);
  stshFree(buf);
  miceRestoreArea(&BlitRects[1]);
}


/* 6616:10d5 */

/* Store party slot `slot`'s triangle (the cursor in CurSquareRec) in the square record of
   map square (x, y), creating the record or dropping it when it ends up all default.  The
   oldest record is dropped when the table is full. */
void unit_setSquareTriangle(unsigned char slot, register int x, int y)
{
  squarerec_t rec;
  register unsigned i;

  x = alignUp4(x);              /* the square's column */
  for (i = 0; i < SquareRecCount; i++) {
    if (alignUp4(SquareRecs[i].x) == x && SquareRecs[i].y == y) {
      memcpy(&rec, &SquareRecs[i], sizeof(rec));
      break;
    }
  }
  if (SquareRecCount <= i) {
    memcpy(&rec, &DefaultSquareRec, sizeof(rec));
  }
  rec.x = GfxRndSeed;
  rec.y = GfxRndSeed2;
  rec.cursorX[slot] = CurSquareRec.cursorX[slot];
  rec.cursorY[slot] = CurSquareRec.cursorY[slot];
  if (SquareRecCount <= i) {
    if (memcmp(&DefaultSquareRec, &rec, sizeof(rec)) == 0) {
      return;
    }
    if (SquareRecCount >= MAX_SQUARE_RECS) {
      _fmemmove(&SquareRecs[0], &SquareRecs[1], (MAX_SQUARE_RECS - 1) * sizeof(squarerec_t));
      SquareRecCount = MAX_SQUARE_RECS - 1;
    }
  } else {
    if (i + 1 < SquareRecCount) {
      _fmemmove(&SquareRecs[i], &SquareRecs[i] + 1,
                (SquareRecCount - i - 1) * sizeof(squarerec_t));
    }
    SquareRecCount--;
    if (memcmp(&DefaultSquareRec, &rec, sizeof(rec)) == 0) {
      return;
    }
  }
  rec.x = x;
  rec.y = y;
  memcpy(&SquareRecs[SquareRecCount], &rec, sizeof(rec));
  SquareRecCount++;
}


/* 6616:12ce */

/* Give entity `index` the region order `order` (ORDER_UNASSIGN / READY / HOME); readied and
   homed entities are re-planned by attact_initEntity, which marks their menu rows in
   dirtyRows. */
void unit_setEntityOrders(unsigned char order, int index, unsigned char far *dirtyRows)
{
  int x;
  int y;

  ENT_ORDERS(&Entities[index].base) &= ~ORDERS_MASK;
  if (order == ORDER_UNASSIGN) {
  } else if (order == ORDER_READY) {
    ENT_ORDERS(&Entities[index].base) |= ORDERS_READY;
    attact_initEntity(index, 0, 0, dirtyRows);
  } else if (order == ORDER_HOME) {
    ENT_ORDERS(&Entities[index].base) |= ORDERS_HOME;
    x = Entities[index].base.x;
    y = Entities[index].base.y;
    Entities[index].base.targetX = x;
    Entities[index].base.targetY = y;
    ENT_ORDERS(&Entities[index].base) &= ~(ORDERS_READY | 0x04);
    attact_initEntity(index, 0, 0, dirtyRows);
  }
}
