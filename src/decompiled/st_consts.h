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
