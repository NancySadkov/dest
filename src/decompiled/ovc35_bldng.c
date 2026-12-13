/*
 * ovc35_bldng.c - building-type selection for a leader.
 * original: 676c:0000 - 676c:064f (7 functions)
 *
 * GStrangeTable holds far pointers.  Entries 0..48 are building-type lists, selected by a
 * leader's class or a menu "selector": byte 0 is the number of candidates, bytes 1.. the
 * BuildingTypes indices.  Entries 49..97 are the menu labels of the selectors; their first
 * character is overwritten with MENU_ENABLED / MENU_DISABLED before the menu is shown.
 */
#include "recovered.h"

#define CLASS_NONE      0xff    /* char_sheet_t.cls of an empty sheet */
#define NO_LEADER       0xff

#define REQ_ALWAYS      1       /* bldtp_t.flags3: always buildable */
#define REQ_BY_TITLE    0x80    /* flags3: requirement is the leader's title, not a unit level */
#define REQ_LEVEL_MASK  0x7f

#define UNIT_HOSPITAL   0x12    /* bldtp_t.unitType */
#define UNIT_LEADER     0x17
#define HOSPITALS_MAX   5
#define HOSPITAL_TITLE  4       /* each hospital needs a title this much above the count */

#define SELECTOR_FIRST  7       /* building selectors offered by the menu */
#define SELECTOR_END    0x31
#define LABELS_FIRST    49      /* GStrangeTable index of selector 0's menu label */
#define MENU_MAX        49

#define MENU_ENABLED    '@'
#define MENU_DISABLED   '%'

/* Type list / menu label `i` of GStrangeTable. */
#define STRANGE_LIST(i)  FAR_T_AS(unsigned char, GStrangeTable[i])
#define STRANGE_LABEL(i) FAR_T_AS(char, GStrangeTable[LABELS_FIRST + (i)])

/* An entity's owning leader (+0x1a). */
#define ENT_PARTY(e) AGNT_FIELD(&(e)->base, entity, 3)

/* The byte at bldtp_t+0x1f, the high half of halfWidth: nonzero keeps the type out of the
   build menu. */
#define BLD_MENU_HIDDEN(t) AGNT_FIELD(&BuildingTypes[t], halfWidth, 1)

/* bldtp_t.type is a mask of the sides that may build the type; a class's side number is
   kept in agntG_t.shortName[3]. */
#define CLASS_SIDE(g) (AgntGs[g].shortName[3])


/* 676c:0000 */

/* The class of leader `party`, 0 when the sheet is unused. */
unsigned char bldng_getClass(unsigned char party)
{
  if (GLeaderSheets[party]->cls == CLASS_NONE) {
    return 0;
  }
  return GLeaderSheets[party]->cls;
}


/* 676c:003d */

/* May leader `party` build type `type`?  Either always, or once one of its units has reached
   the required level, or (REQ_BY_TITLE) once the player's leader holds the required title;
   hospitals are further limited in number and need a title above their count. */
unsigned char bldng_textArena(unsigned char type, unsigned char party)
{
  unsigned char required;
  unsigned char leader;
  unsigned char recType;
  unsigned char hospitals;
  unsigned i;

  required = BuildingTypes[type].flags3;
  if (required == REQ_ALWAYS) {
    return 1;
  }
  required &= REQ_LEVEL_MASK;
  if (BuildingTypes[type].flags3 & REQ_BY_TITLE) {
    leader = manage_findFirstLeader();
    if (leader == NO_LEADER) {
      return 0;
    }
    if (GLeaderSheets[leader]->titleIndex < required) {
      return 0;
    }
    if (BuildingTypes[type].unitType != UNIT_HOSPITAL) {
      return 1;
    }
    hospitals = ListCount;
    for (i = 0; i < GRecordCount; i++) {
      recType = GRecords[i].reserved08;
      if (BuildingTypes[recType].unitType == UNIT_HOSPITAL) {
        hospitals++;
      }
    }
    if (hospitals >= HOSPITALS_MAX) {
      return 0;
    }
    if (GLeaderSheets[leader]->titleIndex >= hospitals + HOSPITAL_TITLE) {
      return 1;
    }
    return 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i]) == party && Entities[i].base.level >= required) {
      return 1;
    }
  }
  return 0;
}


/* 676c:01b0 */

/* Sort the `count` menu selectors in `selectors` (and their labels in `labels`) by the cost
   of their first building type, cheapest first, then mark each label enabled when leader
   `party` can afford and may build it. */
void bldng_buildMenuEntries(int far *selectors, char far * far *labels, int count,
                            unsigned char party)
{
  int swapSelector;
  char far *swapLabel;
  char far *label;
  unsigned cost;
  int i;
  int j;

  for (i = 0; i < count - 1; i++) {
    cost = BuildingTypes[bldng_strangeChar(selectors[i])].cost;
    for (j = i + 1; j < count; j++) {
      if (BuildingTypes[bldng_strangeChar(selectors[j])].cost < cost) {
        swapSelector = selectors[j];
        selectors[j] = selectors[i];
        selectors[i] = swapSelector;
        swapLabel = labels[j];
        labels[j] = labels[i];
        labels[i] = swapLabel;
        cost = BuildingTypes[bldng_strangeChar(selectors[i])].cost;
      }
    }
  }
  for (i = 0; i < count; i++) {
    cost = BuildingTypes[bldng_strangeChar(selectors[i])].cost;
    label = labels[i];
    if ((long)cost <= ovc45_compute3(party)
        && bldng_textArena(bldng_strangeChar(selectors[i]), party)) {
      *label = MENU_ENABLED;
    } else {
      *label = MENU_DISABLED;
    }
  }
}


/* 676c:0393 */

/* Leader-unit buildings may only be built by the player's own leader. */
unsigned char bldng_typeAllowedFor(int selector, unsigned char party)
{
  unsigned char type;
  unsigned char leader;

  type = bldng_strangeChar(selector);
  if (BuildingTypes[type].unitType == UNIT_LEADER) {
    leader = manage_findFirstLeader();
    if (leader == party) {
      return 1;
    }
    return 0;
  }
  return 1;
}


/* 676c:03dd */

/* Let the player pick the kind of building leader `party` constructs next: the class's own
   list plus every selector of the leader's side, sorted by cost. */
void bldng_selectBuildingType(unsigned char party)
{
  unsigned char sideMask;
  unsigned char choice;
  int selector;
  char prompt[200];
  char far *labels[MENU_MAX];
  int selectors[MENU_MAX];
  int count;

  sideMask = 1 << CLASS_SIDE(GLeaderSheets[party]->classStr);
  count = 0;
  selectors[count] = bldng_getClass(party);
  labels[count] = STRANGE_LABEL(selectors[count]);
  count++;
  for (selector = SELECTOR_FIRST; selector < SELECTOR_END; selector++) {
    if ((BuildingTypes[bldng_strangeChar(selector)].type & sideMask)
        && !BLD_MENU_HIDDEN(bldng_strangeChar(selector))
        && bldng_typeAllowedFor(selector, party)) {
      selectors[count] = selector;
      labels[count] = STRANGE_LABEL(selector);
      count++;
    }
  }
  bldng_buildMenuEntries(selectors, labels, count, party);
  choice = ovc28_compute2(labels, count,
             stsprintf(prompt, "Building is now %s.  Select type of building.",
                       BuildingTypes[bldng_strangeChar(GLeaderSheets[party]->buildType[0])].name));
  if (choice != 0) {
    GLeaderSheets[party]->buildType[0] = selectors[choice - 1];
  }
}


/* 676c:05ac */

/* The first building type of list `list`. */
unsigned char bldng_strangeChar(unsigned char list)
{
  return STRANGE_LIST(list)[1];
}


/* 676c:05c3 */

/* A random building type of list `list`. */
unsigned char bldng_randomStrangeChar(unsigned char list)
{
  return STRANGE_LIST(list)[(unsigned char)randBelow(STRANGE_LIST(list)[0]) + 1];
}
