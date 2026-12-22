/* Named values of the game's domain that several modules share.  Values one module alone uses
 * stay in that module.  Stash ids and building types are named after the game's own tables
 * (StshNames, BuildingTypes[].name); a name that occurs in several rows gets the row's ordinal. */
#ifndef ST_CONSTS_H
#define ST_CONSTS_H

/* Leader and agent classes: char_sheet_t.cls and agntG_t.cls (also the saving-throw table and
 * the animation set); the order of GUnitDescriptions */
#define CLASS_FIGHTER            0
#define CLASS_MAGE               1
#define CLASS_CLERIC             2
#define CLASS_THIEF              3
#define CLASS_DWARF              4
#define CLASS_ELF                5
#define CLASS_HALFLING           6
#define NUM_CLASSES              7
#define NO_CLASS                 0xFF          /* agntG_t.cls is a signed char: compare it with (char)NO_CLASS */

/* Alignments: char_sheet_t.alignment, agntG_t.alignment (GAlignmentsNames, AlignmentGoals) */
#define ALIGN_LAWFUL             0
#define ALIGN_NEUTRAL            1
#define ALIGN_CHAOTIC            2

/* Titles: char_sheet_t.titleIndex, GPlayerTitles[titleIndex - 1][gender]; 0 = no title */
#define TITLE_NONE               0
#define TITLE_BARON              1
#define TITLE_VISCOUNT           2
#define TITLE_COUNT              3             /* the rank, not a number of titles */
#define TITLE_MARQUIS            4
#define TITLE_DUKE               5
#define TITLE_ARCHDUKE           6
#define TITLE_PRINCE             7
#define TITLE_KING               8
#define TITLE_EMPEROR            9

/* Difficulty: the "Hostility level" menu (ovc16_saveui) */
#define DIFF_PEACEFUL            1
#define DIFF_AGGRESSIVE          2
#define DIFF_HOSTILE             3
#define DIFF_CUSTOM              4

/* Seasons: GSeason (spring turns into summer half way) */
#define SEASON_SPRING            0
#define SEASON_FALL              1
#define SEASON_WINTER            2

/* Sides: agntG_t.ai, char_sheet_t.faction */
#define SIDE_PLAYER              0
#define SIDE_COMPUTER            1

/* "None" values */
#define NO_PARTY                 0xFF          /* entity_t.party, unit owner: nobody */
#define NO_LEADER                0xFF          /* leader index: none */

/* BIOS keyboard words (scan code << 8 | ASCII), as INT 16h returns them */
#define KEY_ESC                  0x011B
#define KEY_1                    0x0231
#define KEY_2                    0x0332
#define KEY_3                    0x0433
#define KEY_4                    0x0534
#define KEY_5                    0x0635
#define KEY_MINUS                0x0C2D
#define KEY_EQUALS               0x0D3D
#define KEY_PLUS                 0x0D2B
#define KEY_BACKSPACE            0x0E08
#define KEY_TAB                  0x0F09
#define KEY_SHIFT_TAB            0x0F00
#define KEY_O                    0x184F
#define KEY_P                    0x1950
#define KEY_R                    0x1352
#define KEY_T                    0x1454
#define KEY_U                    0x1655
#define KEY_ENTER                0x1C0D
#define KEY_A                    0x1E41
#define KEY_G                    0x2247
#define KEY_H                    0x2348
#define KEY_C                    0x2E43
#define KEY_V                    0x2F56
#define KEY_B                    0x3042
#define KEY_COMMA                0x332C
#define KEY_LESS                 0x333C
#define KEY_PERIOD               0x342E
#define KEY_GREATER              0x343E
#define KEY_SPACE                0x3920
#define KEY_F1                   0x3B00
#define KEY_F5                   0x3F00
#define KEY_F6                   0x4000
#define KEY_F7                   0x4100
#define KEY_F8                   0x4200
#define KEY_HOME                 0x4700
#define KEY_UP                   0x4800
#define KEY_PGUP                 0x4900
#define KEY_LEFT                 0x4B00
#define KEY_RIGHT                0x4D00
#define KEY_END                  0x4F00
#define KEY_DOWN                 0x5000
#define KEY_PGDN                 0x5100
#define KEY_PAD1                 0x4F31
#define KEY_PAD2                 0x5032
#define KEY_PAD3                 0x5133
#define KEY_PAD4                 0x4B34
#define KEY_PAD5                 0x4C35
#define KEY_PAD6                 0x4D36
#define KEY_PAD7                 0x4737
#define KEY_PAD8                 0x4838
#define KEY_PAD9                 0x4939
#define KEY_PAD_MINUS            0x4A2D
#define KEY_PAD_PLUS             0x4E2B
#define KEY_CTRL_M               0x320D    /* Ctrl-M (music toggle) */
#define KEY_CTRL_S               0x1F13    /* Ctrl-S (sound toggle) */
#define KEY_ALT_Q                0x1000
#define KEY_ALT_R                0x1300
#define KEY_ALT_Y                0x1500
#define KEY_ALT_P                0x1900
#define KEY_ALT_S                0x1F00
#define KEY_ALT_D                0x2000
#define KEY_ALT_F                0x2100
#define KEY_ALT_G                0x2200
#define KEY_ALT_H                0x2300
#define KEY_ALT_J                0x2400
#define KEY_ALT_K                0x2500
#define KEY_ALT_L                0x2600
#define KEY_ALT_Z                0x2C00
#define KEY_ALT_C                0x2E00
#define KEY_ALT_B                0x3000
#define KEY_ALT_M                0x3200

/* Map directions (scrolling, path steps): */
#define DIR_NORTH            0
#define DIR_EAST             1
#define DIR_SOUTH            2
#define DIR_WEST             3
#define DIR_NONE             0xFF

/* bigcompFrame: the toolbar compass picture, two frames per direction */
#define BIGCOMP_NORTH        0
#define BIGCOMP_EAST         2
#define BIGCOMP_SOUTH        4
#define BIGCOMP_WEST         6

/* MenuMode: what the right-hand panel shows */
#define MENU_MODE_BROWSE     0
#define MENU_MODE_STATUS     1
#define MENU_MODE_ORDERS     2

/* uiMenu() results shared by every menu: 0 = Esc / cancelled; yes/no menus return 1 for yes */
#define UIMENU_CANCEL        0
#define ANSWER_YES           1

/* Agent kinds: the AgntGs[] row (agnt_t.gindex, entity gindex), named by the row's name */
#define GKIND_FIGHTER            0x00
#define GKIND_MAGE               0x01
#define GKIND_CLERIC             0x02
#define GKIND_THIEF              0x03
#define GKIND_RED_DRAGON         0x04
#define GKIND_ARCHER             0x05
#define GKIND_SKELETON           0x06
#define GKIND_ORC                0x07
#define GKIND_ELF                0x08
#define GKIND_EVIL_FIGHTER       0x09
#define GKIND_DWARF              0x0A
#define GKIND_HALFLING           0x0B
#define GKIND_CARRION_CRAWLER    0x0C
#define GKIND_GIANT_ANT          0x0D
#define GKIND_HARPY              0x0E
#define GKIND_DIRE_WOLF          0x0F
#define GKIND_GIANT_BAT          0x10
#define GKIND_BLAST_SPORE        0x11
#define GKIND_KOBOLD             0x12
#define GKIND_OBSIDIAN_STATUE    0x13
#define GKIND_GIANT_TOAD         0x14
#define GKIND_HOBGOBLIN          0x15
#define GKIND_GOBLIN             0x16
#define GKIND_MANSCORPION        0x17
#define GKIND_GIANT_SCORPION     0x18
#define GKIND_WOOD_GOLEM         0x19
#define GKIND_EVIL_MAGE          0x1A
#define GKIND_MEDUSA             0x1B
#define GKIND_EVIL_CLERIC        0x1C
#define GKIND_EVIL_THIEF         0x1D
#define GKIND_WIGHT              0x1E
#define GKIND_BLUE_DRAGON        0x1F
#define GKIND_PURPLE_WORM        0x20
#define GKIND_GRIFFON            0x21
#define GKIND_STONE_GIANT        0x22
#define GKIND_TROLL              0x23
#define GKIND_FIRE_GIANT         0x24
#define GKIND_LESSER_PHOENIX     0x25
#define GKIND_MINOTAUR           0x26
#define GKIND_COCKATRICE         0x27
#define GKIND_VAMPIRE            0x28
#define GKIND_MINDARK            0x29
#define NUM_GKINDS               42

/* Agent state flags: agnt_t.flags */
#define AF_TURN_UNDEAD       0x0002  /* a turn-undead attempt is pending */
#define AF_TURNED            0x0004  /* turned (fleeing) undead */
#define AF_HEALER            0x0008  /* the next strike casts a cure spell */
#define AF_CHARMED           0x0020
#define AF_HELD              0x0040  /* hold person */
#define AF_ASLEEP            0x0080  /* sleep: any hit takes all of its strength */
#define AF_WEBBED            0x0100
#define AF_PARALYZED         0x0200  /* recovers with a 1 in 12 chance a tick */
#define AF_CHARM_FAILED      0x0400
#define AF_STONED            0x0800  /* turned to stone */
#define AF_NO_HEAL           (AF_CHARMED | AF_STONED)        /* does not regain strength */
#define AF_IMMOBILE          (AF_STONED | AF_PARALYZED | AF_WEBBED | AF_ASLEEP | AF_HELD)
#define AF_INACTIVE          (AF_STONED | AF_PARALYZED | AF_ASLEEP | AF_HELD | AF_CHARMED | AF_TURNED)
                                     /* out of the fight; its fall costs the entity no unit */

/* Audio ids: the index into AudioFileIds[] (the STRONG.DAT file the id plays).  Sound effects
   (SFX_, .voc samples) and music (MUS_, .xmi cues, which play_sfx hands to the music driver)
   share the id space; each is named after its file.  Ambient loops pick a random member of a
   run of ids (randBelow(3) + SFX_RIV1 ...). */
#define AUDIO_NONE           0xFF    /* nothing playing / queued */
#define MUS_PING             0x00    /* ping.xmi, menu click */
#define SFX_ZOUND007         0x01    /* zound007.voc */
#define SFX_ZOUND011         0x02    /* zound011.voc */
#define SFX_ZOUND006         0x03    /* zound006.voc */
#define SFX_ZOUND001         0x04    /* zound001.voc */
#define SFX_ZOUND005         0x05    /* zound005.voc */
#define SFX_THUD2            0x06    /* thud2.voc */
#define MUS_MAGE             0x07    /* mage.xmi */
#define MUS_FALLEN           0x08    /* fallen.xmi */
#define MUS_FALLOOP          0x09    /* falloop.xmi */
#define MUS_FALOP2           0x0A    /* falop2.xmi */
#define MUS_ANTKILL          0x0B    /* antkill.xmi */
#define MUS_ADD              0x0C    /* add.xmi */
#define MUS_MARCH            0x0D    /* march.xmi */
#define MUS_ANTS2            0x0E    /* ants2.xmi */
#define MUS_ANT2LOOP         0x0F    /* ant2loop.xmi */
#define MUS_MAGELOOP         0x10    /* mageloop.xmi */
#define MUS_MAGELOP2         0x11    /* magelop2.xmi */
#define SFX_BAT              0x12    /* bat.voc */
#define SFX_DRAGON           0x13    /* dragon.voc */
#define SFX_CLANK            0x14    /* clank.voc */
#define SFX_SWORD4           0x15    /* sword4.voc */
#define SFX_FOOTS            0x16    /* foots.voc */
#define SFX_CLINK            0x17    /* clink.voc */
#define SFX_CRASH1           0x18    /* crash1.voc */
#define SFX_FOOTS2           0x19    /* foots2.voc */
#define SFX_WALK2            0x1A    /* walk2.voc */
#define SFX_MAGIC            0x1B    /* magic.voc */
#define SFX_DIES             0x1C    /* dies.voc */
#define SFX_HARPY            0x1D    /* harpy.voc */
#define SFX_FROG             0x1E    /* frog.voc */
#define SFX_RATTLER          0x1F    /* rattler.voc */
#define MUS_CUE13            0x20    /* cue13.xmi */
#define MUS_CUE2             0x21    /* cue2.xmi */
#define MUS_CUE3             0x22    /* cue3.xmi */
#define MUS_CUE4             0x23    /* cue4.xmi */
#define MUS_CUE5A            0x24    /* cue5a.xmi */
#define MUS_CUE6             0x25    /* cue6.xmi */
#define MUS_CUE7             0x26    /* cue7.xmi */
#define MUS_CUE8             0x27    /* cue8.xmi */
#define MUS_CUE10            0x28    /* cue10.xmi */
#define MUS_CUE12            0x29    /* cue12.xmi */
#define MUS_CUE15A           0x2A    /* cue15a.xmi */
#define MUS_CUE15B           0x2B    /* cue15b.xmi */
#define MUS_CUEX1            0x2C    /* cuex1.xmi */
#define MUS_CUEX2B           0x2D    /* cuex2b.xmi */
#define MUS_THEME2           0x2E    /* theme2.xmi, title theme */
#define SFX_2                0x2F    /* 2.voc */
#define SFX_8                0x30    /* 8.voc */
#define SFX_35A              0x31    /* 35a.voc */
#define SFX_WOLF             0x32    /* wolf.voc */
#define SFX_MISS             0x33    /* miss.voc */
#define SFX_18               0x34    /* 18.voc */
#define SFX_ZERO_1           0x35    /* zero.voc */
#define SFX_ZERO_2           0x36    /* zero.voc */
#define SFX_ZERO_3           0x37    /* zero.voc */
#define SFX_ZERO_4           0x38    /* zero.voc */
#define SFX_MAGECAST         0x39    /* magecast.voc */
#define SFX_MAGECST2         0x3A    /* magecst2.voc */
#define SFX_CLERIC           0x3B    /* cleric.voc */
#define SFX_MURM1            0x3C    /* murm1.voc */
#define SFX_HIT1             0x3D    /* hit1.voc */
#define SFX_HIT2             0x3E    /* hit2.voc */
#define SFX_45A              0x3F    /* 45a.voc */
#define SFX_45B              0x40    /* 45b.voc */
#define SFX_29               0x41    /* 29.voc */
#define MUS_CUE11            0x42    /* cue11.xmi */
#define MUS_CUE9B            0x43    /* cue9b.xmi */
#define MUS_CUE16            0x44    /* cue16.xmi, defeat */
#define SFX_ZERO_5           0x45    /* zero.voc */
#define SFX_ZERO_6           0x46    /* zero.voc */
#define SFX_SWORD5           0x47    /* sword5.voc */
#define SFX_SPORE2           0x48    /* spore2.voc */
#define SFX_SPORE3           0x49    /* spore3.voc */
#define SFX_PHOENIX          0x4A    /* phoenix.voc */
#define SFX_TROLL            0x4B    /* troll.voc */
#define SFX_FIRE4            0x4C    /* fire4.voc */
#define MUS_PLACEB1          0x4D    /* placeb1.xmi */
#define MUS_PLACEB2          0x4E    /* placeb2.xmi */
#define MUS_PLACEB3          0x4F    /* placeb3.xmi */
#define MUS_PLACEB5          0x50    /* placeb5.xmi */
#define MUS_MINE4            0x51    /* mine4.xmi */
#define MUS_ATTACK1          0x52    /* attack1.xmi */
#define MUS_VOLUME_1         0x53    /* volume.xmi, played at start-up */
#define MUS_CUE9A            0x54    /* cue9a.xmi, victory */
#define SFX_POISON           0x55    /* poison.voc */
#define MUS_PLACE            0x56    /* place.xmi */
#define MUS_VOLUME_2         0x57    /* volume.xmi */
#define MUS_VOLUME_3         0x58    /* volume.xmi */
#define MUS_14A              0x59    /* 14a.xmi */
#define MUS_CUE5B            0x5A    /* cue5b.xmi */
#define SFX_BOOS             0x5B    /* boos.voc */
#define SFX_ZERO_7           0x5C    /* zero.voc */
#define SFX_LIGHTNGN         0x5D    /* lightngn.voc */
#define SFX_OUTDOOR1         0x5E    /* outdoor1.voc */
#define SFX_OUTDOOR2         0x5F    /* outdoor2.voc */
#define SFX_OUTDOOR3         0x60    /* outdoor3.voc */
#define SFX_UNHAPPY1         0x61    /* unhappy1.voc */
#define SFX_UNHAPPY2         0x62    /* unhappy2.voc */
#define SFX_UNHAPPY3         0x63    /* unhappy3.voc */
#define SFX_TRN1OUT          0x64    /* trn1out.voc */
#define SFX_TRN2OUT          0x65    /* trn2out.voc */
#define SFX_TRN3OUT          0x66    /* trn3out.voc */
#define SFX_MINE1OUT         0x67    /* mine1out.voc */
#define SFX_MINE2OUT         0x68    /* mine2out.voc */
#define SFX_MINE3OUT         0x69    /* mine3out.voc */
#define SFX_MARK1            0x6A    /* mark1.voc */
#define SFX_MARK2            0x6B    /* mark2.voc */
#define SFX_MARK3            0x6C    /* mark3.voc */
#define SFX_FORG3OUT         0x6D    /* forg3out.voc */
#define SFX_FORG2OUT         0x6E    /* forg2out.voc */
#define SFX_FORG1OUT         0x6F    /* forg1out.voc */
#define SFX_SAW1OUT          0x70    /* saw1out.voc */
#define SFX_SAW2OUT          0x71    /* saw2out.voc */
#define SFX_SAW3OUT          0x72    /* saw3out.voc */
#define SFX_CRICK1           0x73    /* crick1.voc */
#define SFX_CRICK2           0x74    /* crick2.voc */
#define SFX_CRICK3           0x75    /* crick3.voc */
#define SFX_BIRDSSP          0x76    /* birdssp.voc */
#define SFX_BIRDS1           0x77    /* birds1.voc */
#define SFX_BIRDS2           0x78    /* birds2.voc */
#define SFX_BIRDS3           0x79    /* birds3.voc */
#define SFX_HOWL1            0x7A    /* howl1.voc */
#define SFX_HOWL2            0x7B    /* howl2.voc */
#define SFX_HOWL3            0x7C    /* howl3.voc */
#define SFX_BREEZE1          0x7D    /* breeze1.voc */
#define SFX_BREEZE2          0x7E    /* breeze2.voc */
#define SFX_BREEZE3          0x7F    /* breeze3.voc */
#define SFX_RIV1             0x80    /* riv1.voc */
#define SFX_RIV2             0x81    /* riv2.voc */
#define SFX_RIV3             0x82    /* riv3.voc */
#define SFX_BROOK1           0x83    /* brook1.voc */
#define SFX_BROOK2           0x84    /* brook2.voc */
#define SFX_BROOK3           0x85    /* brook3.voc */
#define SFX_FARM1            0x86    /* farm1.voc */
#define SFX_FARM2            0x87    /* farm2.voc */
#define SFX_FARM3            0x88    /* farm3.voc */
#define SFX_THUNSHRT         0x89    /* thunshrt.voc */

/* Building categories: bldtp_t.unitType (every BuildingTypes[] row of a category shares its
   function; the rows of each are named in the comment) */
#define BCAT_HOUSE           0x00    /* house, hut, guild residences of each class */
#define BCAT_FORGE           0x01    /* forge, metalworks, swordmaker */
#define BCAT_TOWER           0x02    /* tower */
#define BCAT_FARM            0x03    /* plot, farm, plantation */
#define BCAT_MARKETPLACE     0x04    /* marketplace */
#define BCAT_STORAGE         0x05    /* storage shed, storehouse, granary */
#define BCAT_GUILD           0x06    /* class halls: church, mage school, thieves' guild, drill hall ... */
#define BCAT_INN             0x07    /* guest house, tavern, inn */
#define BCAT_KEEP            0x08    /* keeps, castles, lairs, tombs */
#define BCAT_TREE            0x09    /* trees, groves, forests */
#define BCAT_IRON_MINE       0x0A    /* iron mine */
#define BCAT_GOLD_MINE       0x0B    /* gold mine */
#define BCAT_GEM_MINE        0x0C    /* gem mine */
#define BCAT_ARROWSMITH      0x0D    /* arrowsmith, fletcher, arrowmaker */
#define BCAT_BATH_HOUSE      0x0E    /* bath house, public baths, steam bath */
#define BCAT_MASONRY         0x0F    /* brick kiln, stonemasonry, mason's hall */
#define BCAT_JEWELER         0x10    /* jeweler, ringmaker */
#define BCAT_GLASSWORKS      0x11    /* glassworks */
#define BCAT_OUTPOST         0x12    /* class outposts */
#define BCAT_BANK            0x13    /* money dealer, bank, vault */
#define BCAT_FORESTER        0x14    /* forester's camp */
#define BCAT_BUILDERS_HALL   0x15    /* builder's hall */
#define BCAT_TRADING_POST    0x16    /* trading post, bazaar, trade faire */
#define BCAT_ARENA           0x17    /* arena */
#define BCAT_TOYMAKER        0x18    /* woodcarver, toymaker, puppetmaker */
#define BCAT_BAKERY          0x19    /* bread shop, bakery, bakehouse */
#define BCAT_GAMING_HALL     0x1A    /* dice den, card parlor, gaming hall */
#define BCAT_SCRIBERY        0x1B    /* scribery, clerk, transcriber */
#define BCAT_ALCHEMIST       0x1C    /* apothecary, alchemist, magic mill */
#define BCAT_ARMORY          0x1D    /* leatherworks, shieldsmith, armory */
#define BCAT_NONE            0xFF    /* land, walls, gates, bridges, rocks, ruins */

/* Building flags: bldtp_t.flags (the rows carrying each bit are in the comment) */
#define BLDF_WALL_EW         0x01    /* e/w walls and gates; corner walls have both wall bits */
#define BLDF_WALL_NS         0x02    /* n/s walls and gates */
#define BLDF_WALL            (BLDF_WALL_EW | BLDF_WALL_NS)
#define BLDF_BRIDGE_EW       0x04    /* e/w bridge */
#define BLDF_BRIDGE_NS       0x08    /* n/s bridge */
#define BLDF_BRIDGE          (BLDF_BRIDGE_EW | BLDF_BRIDGE_NS)
#define BLDF_FARM            0x10    /* plot, farm, plantation */
#define BLDF_GATE            0x20    /* gates */

/* bldtp_t.flags2 */
#define BLDF2_GUILD          0x0001  /* class halls (BCAT_GUILD) */
#define BLDF2_ROCK           0x0002  /* rocks */
#define BLDF2_KEEP           0x0004  /* keeps, castles, lairs: a leader's stronghold */
#define BLDF2_BRIDGE_EW      0x0008  /* e/w bridge (spans x - 1 .. x + 1) */
#define BLDF2_BRIDGE_NS      0x0010  /* n/s bridge (spans y - 1 .. y + 1) */
#define BLDF2_TREE           0x0020  /* trees, groves, forests */
#define BLDF2_MINE           0x0040  /* iron, gold and gem mines */
#define BLDF2_FARM           0x0080  /* plot, farm, plantation */
#define BLDF2_TEMPLE         0x0100  /* shrine, church, temple: cure diseased units nearby */
#define BLDF2_MARKET         0x0200  /* marketplace */
#define BLDF2_SWAMP          0x0400  /* swamp */
#define BLDF2_GROUND         0x0800  /* farmland and swamp: drawn flat in the ground pass */

/* bldtp_t.kind */
#define BKIND_NATURAL        0       /* land, trees, rocks, swamp, ruins */
#define BKIND_BUILDING       1
#define BKIND_BRIDGE         2

/* Building types: BuildingTypes[] rows ("name" in the comment) */
#define BT_PLOT                    0x01  /* plot */
#define BT_FARM                    0x02  /* farm */
#define BT_PLANTATION              0x03  /* plantation */
#define BT_GUEST_HOUSE             0x04  /* guest house */
#define BT_MAGICIANS_ROOM          0x07  /* magicians' room */
#define BT_SHRINE                  0x0A  /* shrine */
#define BT_THIEVES_DEN             0x0D  /* thieves' den */
#define BT_GUARD_HOUSE_1           0x10  /* guard house */
#define BT_ELF_HOUSE               0x13  /* elf house */
#define BT_MAGE_SCHOOL             0x19  /* mage school */
#define BT_SMALL_TOWER_1           0x1C  /* small tower */
#define BT_STORAGE_SHED            0x1F  /* storage shed */
#define BT_THIEVES_HUT             0x22  /* thieves' hut */
#define BT_CLERICS_CHAMBER         0x25  /* clerics' chamber */
#define BT_HALFLING_LODGE          0x28  /* halfling lodge */
#define BT_GUARD_HOUSE_2           0x2B  /* guard house */
#define BT_MARKETPLACE_1           0x2E  /* marketplace */
#define BT_DWARVEN_HOME            0x34  /* dwarven home */
#define BT_SOCIAL_CLUB             0x3A  /* social club */
#define BT_TREE_1                  0x3D  /* tree */
#define BT_TREE_2                  0x3E  /* tree */
#define BT_TREE_3                  0x3F  /* tree */
#define BT_TREE_4                  0x40  /* tree */
#define BT_TREE_5                  0x41  /* tree */
#define BT_TREE_6                  0x42  /* tree */
#define BT_TREE_7                  0x43  /* tree */
#define BT_ELF_TREE_1              0x55  /* elf tree */
#define BT_ROCK_1                  0x67  /* rock */
#define BT_IRON_MINE               0x70  /* iron mine */
#define BT_GOLD_MINE               0x71  /* gold mine */
#define BT_GEM_MINE                0x72  /* gem mine */
#define BT_FIGHTER_KEEP            0x73  /* fighter keep */
#define BT_THIEF_KEEP              0x76  /* thief keep */
#define BT_MAGE_KEEP               0x79  /* mage keep */
#define BT_CLERIC_KEEP             0x7C  /* cleric keep */
#define BT_ELF_KEEP                0x7F  /* elf keep */
#define BT_MINDARKS_KEEP           0x82  /* Mindark's keep */
#define BT_KEEP_1                  0x83  /* keep */
#define BT_KEEP_2                  0x84  /* keep */
#define BT_KEEP_3                  0x85  /* keep */
#define BT_TOMB                    0x86  /* tomb */
#define BT_GIANT_MOUND             0x87  /* giant mound */
#define BT_DRAGONS_LAIR            0x88  /* dragon's lair */
#define BT_MAIN_CASTLE             0x89  /* main castle */
#define BT_DWARF_KEEP              0x8C  /* dwarf keep */
#define BT_HALFLING_KEEP           0x8F  /* halfling keep */
#define BT_SWAMP_1                 0x92  /* swamp */
#define BT_E_W_WALL                0x97  /* e/w wall */
#define BT_E_W_BRIDGE              0xA0  /* e/w bridge */
#define BT_E_W_GATE                0xA2  /* e/w gate */
#define BT_ARROWMAKERS_SHOP        0xAB  /* Arrowmaker's shop */
#define BT_STEAM_BATH              0xAE  /* steam bath */
#define BT_BRICK_KILN              0xB1  /* brick kiln */
#define BT_JEWELER                 0xB4  /* jeweler */
#define BT_GLASSWORKS              0xB7  /* glassworks */
#define BT_FIGHTER_OUTPOST         0xB8  /* fighter outpost */
#define BT_MAGE_OUTPOST            0xB9  /* mage outpost */
#define BT_CLERIC_OUTPOST          0xBA  /* cleric outpost */
#define BT_THIEF_OUTPOST           0xBB  /* thief outpost */
#define BT_DWARF_OUTPOST           0xBC  /* dwarf outpost */
#define BT_ELF_OUTPOST             0xBD  /* elf outpost */
#define BT_HALFLING_OUTPOST        0xBE  /* halfling outpost */
#define BT_MONEY_DEALERS_SHOP      0xBF  /* money dealer's shop */
#define BT_FORESTERS_CAMP          0xC2  /* forester's camp */
#define BT_BUILDERS_HALL           0xC3  /* builder's hall */
#define BT_TRADING_POST            0xC4  /* trading post */
#define BT_ARENA                   0xC7  /* arena */
#define BT_WOODCARVER              0xC8  /* woodcarver */
#define BT_BREAD_SHOP              0xCB  /* bread shop */
#define BT_DICE_DEN                0xCE  /* dice den */
#define BT_CLERKS_OFFICE           0xD1  /* clerk's office */
#define BT_APOTHECARY              0xD4  /* apothecary */
#define BT_LEATHERWORKS            0xD7  /* leatherworks */
#define BT_HUT_1                   0xDA  /* hut */
#define BT_HUT_4                   0xE3  /* hut */
#define BT_SMALL_TOWER_2           0xEC  /* small tower */
#define BT_RUIN_1                  0xEF  /* ruin */

/* Stash ids: StshNames[] rows (the file in STRONG.DAT or on disk) */
#define STASH_STRONG_DAT             0    /* strong.dat */
#define STASH_BIGCOMP_LBM            1    /* bigcomp.lbm */
#define STASH_DAVFONT_LBM            6    /* davfont.lbm */
#define STASH_GAMFONT1_LBM           8    /* gamfont1.lbm */
#define STASH_NWPANEL2_LBM           10   /* nwpanel2.lbm */
#define STASH_ROCK01_LBM             11   /* build\rock01.lbm */
#define STASH_STAR_LBM               12   /* star.lbm */
#define STASH_TRIANGLS_LBM           14   /* triangls.lbm */
#define STASH_NWPANEL1_LBM           15   /* nwpanel1.lbm */
#define STASH_WATER1_LBM             17   /* water1.lbm */
#define STASH_WALL2_LBM              31   /* wall2.lbm */
#define STASH_BOLT_LBM               35   /* bolt.lbm */
#define STASH_FIRE_LBM               37   /* fire.lbm */
#define STASH_BRIDGE_LBM             51   /* bridge.lbm */
#define STASH_MINE01_LBM             52   /* build\mine01.lbm */
#define STASH_CLETEM01_LBM           56   /* build\cletem01.lbm */
#define STASH_TALKWIN9_LBM           78   /* talkwin9.lbm */
#define STASH_FRMLND_LBM             80   /* frmlnd.lbm */
#define STASH_CSITE1_LBM_2           93   /* csite1.lbm */
#define STASH_CSITE2_LBM             94   /* csite2.lbm */
#define STASH_CSITE3_LBM             95   /* csite3.lbm */
#define STASH_CSITE4_LBM             96   /* csite4.lbm */
#define STASH_ARCH1_LBM              115  /* arch1.lbm */
#define STASH_ARCH2_LBM              116  /* arch2.lbm */
#define STASH_PANEL01_LBM            127  /* panel01.lbm */
#define STASH_MOUSE03_LBM            129  /* mouse03.lbm */
#define STASH_BUTT01_LBM             139  /* butt01.lbm */
#define STASH_DAVFONT2_LBM           140  /* davfont2.lbm */
#define STASH_GENCAS01_LBM           156  /* build\gencas01.lbm */
#define STASH_GENCAS03_LBM           157  /* build\gencas03.lbm */
#define STASH_BACK03_LBM             158  /* back03.lbm */
#define STASH_MIDGRND5_LBM           159  /* midgrnd5.lbm */
#define STASH_STRONG4_LBM            160  /* strong4.lbm */
#define STASH_MARBLE_LBM             161  /* marble.lbm */
#define STASH_GENTOW01_LBM           172  /* build\gentow01.lbm */
#define STASH_GENMKT01_LBM           173  /* build\genmkt01.lbm */
#define STASH_GENGRA01_LBM           174  /* build\gengra01.lbm */
#define STASH_GENTOW02_LBM           175  /* build\gentow02.lbm */
#define STASH_GENGRA02_LBM           176  /* build\gengra02.lbm */
#define STASH_BUTTON1_LBM            179  /* button1.lbm */
#define STASH_GATE_LBM               288  /* gate.lbm */
#define STASH_L1_LBM                 305  /* l1.lbm */
#define STASH_L3_LBM                 306  /* l3.lbm */
#define STASH_L2_LBM                 307  /* l2.lbm */
#define STASH_BUILD_FIGCAS01_LBM     308  /* build\figcas01.lbm */
#define STASH_BUILD_FIGCAS02_LBM     309  /* build\figcas02.lbm */
#define STASH_FIGRES01_LBM           312  /* build\figres01.lbm */
#define STASH_FIGRES02_LBM           313  /* build\figres02.lbm */
#define STASH_DWFRES01_LBM           314  /* build\dwfres01.lbm */
#define STASH_DWFRES02_LBM           315  /* build\dwfres02.lbm */
#define STASH_DWFFRG01_LBM           316  /* dwffrg01.lbm */
#define STASH_DWFFRG02_LBM           317  /* dwffrg02.lbm */
#define STASH_HAFCAS01_LBM           318  /* build\hafcas01.lbm */
#define STASH_HAFCAS02_LBM           319  /* build\hafcas02.lbm */
#define STASH_HAFHAL01_LBM           320  /* build\hafhal01.lbm */
#define STASH_HAFHAL02_LBM           321  /* build\hafhal02.lbm */
#define STASH_L4_LBM                 328  /* l4.lbm */
#define STASH_L5_LBM                 329  /* l5.lbm */
#define STASH_L6_LBM                 330  /* l6.lbm */
#define STASH_L7_LBM                 331  /* l7.lbm */
#define STASH_L8_LBM                 332  /* l8.lbm */
#define STASH_L9_LBM                 333  /* l9.lbm */
#define STASH_GENINN01_LBM           387  /* build\geninn01.lbm */
#define STASH_HAFRES01_LBM           389  /* build\hafres01.lbm */
#define STASH_CLERES01_LBM           390  /* build\cleres01.lbm */
#define STASH_CLERES02_LBM           391  /* build\cleres02.lbm */
#define STASH_MAGRES01_LBM           392  /* build\magres01.lbm */
#define STASH_MAGRES02_LBM           393  /* build\magres02.lbm */
#define STASH_FIGHAL01_LBM           394  /* fighal01.lbm */
#define STASH_DEMFONT1_LBM           411  /* demfont1.lbm */
#define STASH_BACK2_LBM              412  /* back2.lbm */
#define STASH_FRNT3_LBM              413  /* frnt3.lbm */
#define STASH_MIDL3_LBM              414  /* midl3.lbm */
#define STASH_SKY06_FLI              415  /* sky06.fli */
#define STASH_SSILOGO_LBM            417  /* ssilogo.lbm */
#define STASH_WINREFG1_LBM           420  /* winrefg1.lbm */
#define STASH_WINREMG2_LBM           421  /* winremg2.lbm */
#define STASH_WINREBG1_LBM           422  /* winrebg1.lbm */
#define STASH_ELFRES01_LBM           423  /* build\elfres01.lbm */
#define STASH_CAPTBG2_LBM            437  /* captbg2.lbm */
#define STASH_CAPTMG3_LBM            438  /* captmg3.lbm */
#define STASH_CAPTFG1_LBM            439  /* captfg1.lbm */
#define STASH_GENCAS04_LBM           440  /* build\gencas04.lbm */
#define STASH_GENCAS02_LBM           441  /* build\gencas02.lbm */
#define STASH_HAFRES02_LBM           442  /* build\hafres02.lbm */
#define STASH_FIGHAL02_LBM           443  /* fighal02.lbm */
#define STASH_CLETEM02_LBM           444  /* build\cletem02.lbm */
#define STASH_ELFRES02_LBM           446  /* build\elfres02.lbm */
#define STASH_THFGLD01_LBM           447  /* build\thfgld01.lbm */
#define STASH_THFGLD02_LBM           448  /* build\thfgld02.lbm */
#define STASH_THFRES01_LBM           449  /* build\thfres01.lbm */
#define STASH_THFRES02_LBM           450  /* build\thfres02.lbm */
#define STASH_MAGUNV01_LBM           459  /* build\magunv01.lbm */
#define STASH_MAGUNV02_LBM           460  /* build\magunv02.lbm */
#define STASH_ELFGAR01_LBM           462  /* build\elfgar01.lbm */
#define STASH_ELFGAR02_LBM           463  /* build\elfgar02.lbm */
#define STASH_MAGCAS01_LBM           467  /* magcas01.lbm */
#define STASH_MAGCAS02_LBM           468  /* magcas02.lbm */
#define STASH_ELFWOOD1_LBM           469  /* build\elfwood1.lbm */
#define STASH_ELFWOOD2_LBM           470  /* build\elfwood2.lbm */
#define STASH_GENBNK01_LBM           471  /* build\genbnk01.lbm */
#define STASH_GENBNK02_LBM           472  /* build\genbnk02.lbm */
#define STASH_MAGJWL01_LBM           473  /* build\magjwl01.lbm */
#define STASH_MAGJWL02_LBM           474  /* build\magjwl02.lbm */
#define STASH_THFGLS01_LBM           475  /* build\thfgls01.lbm */
#define STASH_THFGLS02_LBM           476  /* build\thfgls02.lbm */
#define STASH_GENCMP01_LBM           477  /* build\gencmp01.lbm */
#define STASH_GENCMP02_LBM           478  /* build\gencmp02.lbm */
#define STASH_HAFBAK01_LBM           479  /* build\hafbak01.lbm */
#define STASH_HAFBAK02_LBM           480  /* build\hafbak02.lbm */
#define STASH_CLESCR01_LBM           481  /* build\clescr01.lbm */
#define STASH_CLESCR02_LBM           482  /* build\clescr02.lbm */
#define STASH_MAGMIL01_LBM           483  /* build\magmil01.lbm */
#define STASH_MAGMIL02_LBM           484  /* build\magmil02.lbm */
#define STASH_GENINN02_LBM           485  /* build\geninn02.lbm */
#define STASH_THFGAM01_LBM           486  /* build\thfgam01.lbm */
#define STASH_GENTRAD1_LBM           487  /* build\gentrad1.lbm */
#define STASH_GENTRAD2_LBM           488  /* build\gentrad2.lbm */
#define STASH_ELFARRO1_LBM           489  /* build\elfarro1.lbm */
#define STASH_ELFARRO2_LBM           490  /* build\elfarro2.lbm */
#define STASH_CLEBATH1_LBM           491  /* build\clebath1.lbm */
#define STASH_CLEBATH2_LBM           492  /* build\clebath2.lbm */
#define STASH_DWFMAS01_LBM           493  /* build\dwfmas01.lbm */
#define STASH_DWFMAS02_LBM           494  /* build\dwfmas02.lbm */
#define STASH_GENAREN1_LBM           495  /* build\genaren1.lbm */
#define STASH_GENAREN2_LBM           496  /* build\genaren2.lbm */
#define STASH_THFGAM02_LBM           497  /* build\thfgam02.lbm */
#define STASH_GENOUTP1_LBM           498  /* build\genoutp1.lbm */
#define STASH_GENOUTP2_LBM           499  /* build\genoutp2.lbm */
#define STASH_TREE01_LBM             500  /* build\tree01.lbm */
#define STASH_TREE02_LBM             501  /* build\tree02.lbm */
#define STASH_TREE03_LBM             502  /* build\tree03.lbm */
#define STASH_TREE04_LBM             503  /* build\tree04.lbm */
#define STASH_TREE05_LBM             504  /* build\tree05.lbm */
#define STASH_TREE06_LBM             505  /* build\tree06.lbm */
#define STASH_FIGFRG01_LBM           506  /* build\figfrg01.lbm */
#define STASH_FIGFRG02_LBM           507  /* build\figfrg02.lbm */
#define STASH_HOURGLS4_LBM           508  /* hourgls4.lbm */
#define STASH_EVLRES01_LBM           509  /* build\evlres01.lbm */
#define STASH_EVLRES02_LBM           510  /* build\evlres02.lbm */
#define STASH_EVLRES03_LBM           511  /* build\evlres03.lbm */
#define STASH_EVLRES04_LBM           512  /* build\evlres04.lbm */
#define STASH_EVLCAS01_LBM           513  /* build\evlcas01.lbm */
#define STASH_EVLCAS02_LBM           514  /* build\evlcas02.lbm */
#define STASH_EVLCAS03_LBM           515  /* build\evlcas03.lbm */
#define STASH_EVLCAS04_LBM           516  /* build\evlcas04.lbm */
#define STASH_EVLCAS05_LBM           517  /* build\evlcas05.lbm */
#define STASH_EVLCAS06_LBM           518  /* build\evlcas06.lbm */
#define STASH_EVLCAS07_LBM           519  /* build\evlcas07.lbm */
#define STASH_EVLCAS08_LBM           520  /* build\evlcas08.lbm */
#define STASH_EVLCAS09_LBM           521  /* build\evlcas09.lbm */
#define STASH_EVLCAS10_LBM           522  /* build\evlcas10.lbm */
#define STASH_EVLCAS11_LBM           523  /* build\evlcas11.lbm */
#define STASH_EVLCAS12_LBM           524  /* build\evlcas12.lbm */
#define STASH_EVLCAS13_LBM           525  /* build\evlcas13.lbm */
#define STASH_EVLCAS14_LBM           526  /* build\evlcas14.lbm */
#define STASH_EVLTOW01_LBM           527  /* build\evltow01.lbm */
#define STASH_EVLTOW02_LBM           528  /* build\evltow02.lbm */
#define STASH_EVLRUIN1_LBM           529  /* build\evlruin1.lbm */
#define STASH_CSITE5_LBM             531  /* csite5.lbm */
#define STASH_CSITE6_LBM             532  /* csite6.lbm */
#define STASH_CSITE7_LBM             533  /* csite7.lbm */
#define STASH_CSITE8_LBM             534  /* csite8.lbm */
#define STASH_TMSTRS_LBM             535  /* anim\tmstrs.lbm */
#define STASH_GENBAZR1_LBM           536  /* build\genbazr1.lbm */
#define STASH_GENBAZR2_LBM           537  /* build\genbazr2.lbm */
#define STASH_CRED01_LBM             539  /* cred01.lbm */
#define STASH_CRED02_LBM             540  /* cred02.lbm */
#define STASH_CRED03_LBM             541  /* cred03.lbm */
#define STASH_YOULOSE1_LBM           542  /* youlose1.lbm */
#define STASH_BUTTON2_LBM            543  /* button2.lbm */

#endif
