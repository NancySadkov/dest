/* Global data recovered from the original image. */
#ifndef ST_GLOBALS_H
#define ST_GLOBALS_H

/* DGROUP globals the original reached through ES (`extern T far X`).  st_globals*.c
   define them in DGROUP and so see them near. */
#ifndef DGFAR
#define DGFAR far
#endif

extern dos_psp_t _pspseg;
extern uint8_t far GfxRndBytes[256];   /* 1529:0000, own far segment */
extern uint16_t far mapSquareSide[432];
extern uint16_t far mapSquareColumn[432];
extern uint16_t far mapSquareFarRightX[432];
extern uint16_t far mapSquareFarLeftX[432];
extern uint16_t far mapSquareNearRightX[432];
extern uint16_t far mapSquareNearLeftX[432];
extern uint16_t far columnIsLand[211];
extern int16_t far columnSlope[211];
extern uint16_t far columnScreenY[211];
extern cte_t far * far AudioHandles[140];
extern agnt_t far Agnts[24];
extern uint8_t far AgntArrayB[10][0x69];
extern uint8_t far AgntArrayA[10][0x69];
extern squarerec_t far SquareRecs[300];
extern anm_t far ProjectileAnms[9];
extern bldtp_t far BuildingTypes[248];
extern agntG_t far AgntGs[42];
extern uint8_t far BldFlags[744];
extern far_t far BldGfxRuin[744];
extern far_t far BldGfxNormal[744];
extern char * far StshNames[544];
extern uint8_t far StshBytes[544];
extern uint32_t far StshSizes[544];
extern int32_t far StshPtrs[544];
extern int32_t far StshUnused[544];   /* 1ef4:1ba0, never used */
extern int16_t far StshHandles[544];
extern char_sheet_t far * far GLeaderSheets[80];
/* The sheet of party p.  For NO_PARTY (an unowned unit, square or record) the original reads
   GLeaderSheets[0xFF], past the array: the number 0x003519C0 there (expThresholds[0][35]),
   taken as a far pointer, is DOS memory 0035:19C0, a table of the DOS the game runs under,
   the same in every run; its faction byte (+3Fh) is 0xDB, so an unowned thing is nobody's and
   never the player's.  The port has a copy of that table at the same place (port_bios.c). */
#define PARTY_SHEET(p) \
  ((unsigned char)(p) == NO_PARTY ? (char_sheet_t far *)MK_FP(0x0035, 0x19C0) \
                                  : GLeaderSheets[(unsigned char)(p)])
#define PARTY_FACTION(p)    (PARTY_SHEET(p)->faction)
extern uint16_t far AudioFileIds[138];   /* 218e:0000, the audio index list */
extern int16_t far AudioIsSample[142];   /* 218e:0114, 1 = digitised sound, 0 = music */
extern uint32_t far expThresholds[7][37];   /* 21b1:0000, [class][level - 1] */
extern grec_t far GRecords[0x32];
extern spell_t far Spells[15];   /* 222b:0000, the battle spells */
extern uint8_t far MiceSaveAreaVar[289];
extern uint8_t far miceTileTail[15];
extern uint8_t DGFAR bigcompFrame;
extern uint8_t DGFAR TextBlitFlag;
extern int16_t MenuRowY[5];
extern uint16_t DGFAR MouseX;
extern uint16_t DGFAR MouseY;
extern uint16_t DGFAR MouseMoved;
extern uint8_t DGFAR MouseBkgPixel;
/* four 7-entry tables of class names, indexed by table + class */
#define CLASS_TITLE      0       /* "Fighter", "Mage", ... */
#define CLASS_PLURAL     7       /* "fighters", "mages", ... */
#define CLASS_SINGULAR   14      /* "fighter", "mage", ... */
#define CLASS_NOUN       21      /* "fighter unit", "mage unit", "clerical unit", ... */
extern char far * DGFAR GUnitDescriptions[28];
extern far_t DGFAR BDA_DailyTimeCounter;
extern uint8_t DGFAR CrossBlitCount;
extern uint8_t DrawBusy;
extern uint8_t DGFAR timePassing;
extern uint8_t DGFAR GCharLevelsInc;
extern uint8_t DGFAR destroyLatchSide1;
extern uint8_t DGFAR destroyLatchSide0;
extern uint8_t DGFAR GTimeHi;
extern uint16_t DGFAR VideoFlag_2410_0167;

extern uint8_t DGFAR BlitLetterType;
extern uint8_t DGFAR MessageDelay;
extern uint8_t DGFAR messageDelayTicks;
extern uint32_t IdFORM;
extern uint32_t IdILBM;
extern uint32_t IdBMHD;
extern uint32_t IdBODY;
extern uint32_t IdCMAP;
extern uint32_t IdPBM_;
extern char far *GErrorStrings[5];

extern uint16_t DGFAR TextBlitX;
extern uint16_t DGFAR TextBlitY;
extern uint16_t DGFAR TextBlitDstSeg;
extern uint16_t DGFAR CFG_Mice;
extern far_t DGFAR CrossBlitPtr;
extern bool DGFAR DebugVerbose;
extern uint8_t DGFAR GPaused;
extern bool DGFAR GDebug;
extern uint8_t pad_043f;
extern uint16_t lineMaskTable[16];

extern brect_t DGFAR BlitRects[5];
extern uint16_t DGFAR MiceFlag;
extern uint16_t miceUnk_04ba[2];
extern int16_t MiceCursorW[4];
extern int16_t MiceCursorH[4];
extern int16_t DGFAR MiceOfsX[4];
extern int16_t DGFAR MiceOfsY[4];
extern uint16_t DGFAR MiceIndex;
extern uint8_t DGFAR MiceUnkState;
extern int16_t DGFAR StshStrongDatHnd;
extern uint16_t GCrLf;
extern uint8_t scaleTable[10];
extern uint8_t edgeMaskTable[16];
extern uint8_t neighbourOfsTable[8];
extern far_t GrayscalePalette;
extern uint8_t GrayscaleIndices[11];
extern uint8_t CopyProtectionDone;
extern uint8_t CpPages[25];
extern uint8_t CpLines[25];
extern char far * CPKeys[25];
extern uint8_t GSaveFileName[12];
extern uint8_t GCfgFileName[11];

extern uint8_t DGFAR bandOrigin[10];
extern uint8_t bandShadeTable[10];
extern uint8_t DGFAR cornerShadeBias[6];
extern int16_t ViewBaseHeight;
extern uint8_t DGFAR seasonGroupBase;
extern uint8_t shadeTable[6];
extern uint8_t DGFAR rowBandOrigin[10];
extern far_t DGFAR MUSHandle;
extern far_t DGFAR DigDrvHandle;   /* 2410:07ba, digital-audio driver */
extern far_t DGFAR DIGHandle;
extern far_t DGFAR MUSHandle;
extern uint8_t DGFAR CurMusicType;
extern uint8_t DGFAR CurSfxType3;
extern unsigned char DigLoading;
extern unsigned char MusLoading;
extern uint8_t DGFAR AudioAssetsReady1;
extern uint8_t DGFAR AudioAssetsReady2;
extern uint8_t DGFAR MusRunning;
extern uint8_t SfxRunning;
extern uint32_t SfxTick;
extern uint16_t SfxDeadline;
extern uint8_t CurrentlyPlayingSfx;
extern uint8_t CurrentTrack;
extern void far *SfxDrvImage;
extern void far *MidpakImage;
extern far_t DGFAR MIDHandle;
extern void far *MusAdvImage;
extern void far *MusAdvDriver;
extern void far *MidpakAdImage;
extern uint8_t musDrvExtra[4];
extern uint8_t DGFAR animBranchCode;
extern uint16_t DGFAR audioSaveCut1Ofs;
extern uint16_t DGFAR audioSaveCut1Seg;
extern uint16_t DGFAR audioSaveCut2Ofs;
extern uint16_t DGFAR audioSaveCut2Seg;
extern bool DGFAR AgntFlag2;
extern brect_t mouseSaveRect4;
extern int16_t BattleDelay;
extern uint8_t DGFAR GMenuFlag;
extern uint8_t noAnimBlit;
extern uint8_t flashPaletteEf[18];
extern brect_t mouseSaveRect1;
extern uint8_t DGFAR Highlight1;
extern uint8_t highlight1Extra;
extern brect_t mouseSaveRect3;

extern squarerec_t DefaultSquareRec;
extern uint16_t DGFAR SquareRecCount;
extern uint16_t SquareRecIndex;
extern sbyte DGFAR DirStepX[4];
extern sbyte DGFAR DirStepY[4];
extern brect_t mouseSaveRect3;
extern brect_t mouseSaveRect2;
extern anm_t AgntAnms[139];
extern byte * DGFAR upperTextOfs;
/* the segment half of upperTextOfs (0x1d07); the original's symbol table lists it separately */
#define upperTextSeg (*(uint16_t *)((uint8_t *)&upperTextOfs + 2))
extern int16_t arenaEntryX[4]; /* arena x at which an agent enters, by its entity's column offset (sprite_tryRandomMove) */
extern uint8_t DGFAR ScreenMode;
extern uint8_t dgroupStrings_272B[];
extern char far *GSPEmpty;   /* "<Empty>": the placeholder name of a free save slot */
extern brect_t promptRect;
extern char far *GMenuStrings[8];
extern char far *GYesNo[2];
extern uint32_t DGFAR GSeed;
extern uint32_t worldSeedsInit[5];
extern char far * worldMenuLabels[13];
extern char DGFAR audioBusy;
extern uint32_t FMXmsHandle;
extern uint32_t FMEmsHandle;
extern void far *StshBuf;
extern char far *FMRingBuf[8];
extern uint8_t FMRingIndex;
extern uint8_t s_build_clebath2_lbm_2410_4228[12];
extern char stshNamePool[];
/* The original has no such table: the bytes the export labelled BldInstances are the
   tail of the filename pool.  Alias them instead of storing a second copy. */
#define BldInstances ((bld_inst_t *)(stshNamePool + 0x17B8))
extern uint8_t MsgShown;
extern char far *PlaceErrPtrs[3];
extern uint8_t DGFAR SaveAuto;
extern uint8_t DGFAR suppressLoadError;
extern char far *SaveHeader;   /* the 40-byte version banner at the head and tail of a save file */
extern cte_t far * DGFAR StshCacheHead;
extern cte_t far * DGFAR StshCacheTail;
extern DW DGFAR StshCtOfs;

extern uint8_t DGFAR Cancelled;
extern char far * DGFAR GAlignmentsNames[3];
extern char far *GGenderNames[2];
extern brect_t panelClipRect;
extern char far * DGFAR GStatsLabels[6];
extern char far * GPlayerTitles[32];
extern uint8_t classStatTable1[7];
extern uint8_t classStatTable2[3];
extern far_t GAlignmentString;
extern char far *AlignmentGoals[3];
extern char far * AlignmentVictories[5];
extern uint8_t s_has_destroyed_all_enemies_and_ha_2410_4f1d[69];  /* AlignmentVictories[1] */
extern uint8_t s_has_destroyed_all_enemies__congr_2410_4f62[45];  /* AlignmentVictories[2] */
extern uint8_t classLimitTable[7];
extern uint32_t DGFAR TimerSeed;
extern char far *GKeepDiscardStrings[4];
extern unk01_t GStructures[30];
extern char far * ManageResultPtrs[5];
extern uint8_t DGFAR LevelRangeMin[12];
extern uint8_t DGFAR LevelRangeMax[12];
extern char far * LevelBandLabels[20];
extern char far * LevelRangeLabels[4];
extern uint8_t levelRangeTails[7];
extern uint8_t DGFAR unitTypeFilter;
extern uint8_t DGFAR partyFilter;
extern char s_has_destroyed_all_e_2410_4f1d[];
extern uint16_t EntityScanPos;
extern bool DGFAR AgntClearFlag;
extern uint8_t s_intelligence_rep_2410_5906[68];
extern uint8_t ditherPlane0[32];
extern uint8_t ditherPlane1[32];
extern uint8_t ditherPlane2[32];
extern uint8_t reqLevelRow1[10];
extern uint8_t reqLevelRow2[11];
extern uint8_t rampRow0[78];
extern uint8_t rampRow1[48];
extern uint8_t rampRow2[54];
extern uint8_t rampRow3[54];
extern uint8_t rampRow4[24];
extern uint8_t rampRow5[24];
extern uint8_t rampRow6[18];
extern uint8_t far * SaveTables[7];   /* saving throws per class: rows {max level, 5 saves} */
extern uint8_t DGFAR menuBarShown;
extern uint8_t DGFAR goldPartyIndex;
extern uint8_t DGFAR keyboardInputMode;
extern uint8_t DGFAR SfxPending;
extern uint8_t GfxFrameCounts;
extern uint8_t AnimSeqCounts[3];
extern uint8_t enemyBaseLow[4];
extern uint8_t DGFAR lowIntelEnemies[4];
extern uint8_t enemyBaseMed[4];
extern uint8_t DGFAR medIntelEnemies[4];
extern uint8_t enemyBaseHigh[4];
extern uint8_t DGFAR highIntelEnemies[4];
extern uint8_t enemyBaseWave[4];
extern uint8_t DGFAR secondWaveSize[4];
extern uint8_t secondWaveExtra;
extern byte LevelBandMin[4];
extern byte LevelBandMax[4];
extern uint16_t DGFAR demoCenterX;
extern uint16_t DGFAR demoCenterY;
extern char DGFAR HeapReady;
extern char far * GDoneStrPtr;
extern char s__2410_62db[2];
extern uint8_t DGFAR mapDirty;
extern uint8_t s_Define_region_to_command__s_loya_2410_648f[41];
extern uint8_t s__d__s_s_loyal_to__s_found__Left_c_2410_64b8[106];
extern uint8_t s_Priorities_adjusted_for__d__s_s__2410_6522[33];
extern uint8_t s__d__s_s_unassigned__2410_6543[20];
extern uint8_t s__d__s_s_readied__2410_6557[17];
extern uint8_t s__d__s_s_homed__2410_6568[15];
extern uint8_t s_Region_selection_aborted__2410_6577[27];
extern uint8_t strangeTableData[111];
extern char far * GStrangeTable[98];
extern char s_my_s_we_in_this_neigh_2410_6ac8[];
extern char s_empty_2410_611f[];
extern uint8_t DGFAR GSeason;
extern uint8_t SeasonPalettes[135];
extern uint8_t paletteColorA[3];
extern uint8_t paletteColorB[3];
extern uint8_t paletteColorC[3];
extern char far * GSeasonNames[3];
extern byte PromoteThreshold[4];
extern uint16_t DGFAR strongholdsDestroyed;
extern uint8_t DGFAR GHighScoreSaved;
extern char far * AdvisorAllWellMsg;
extern char far * RankMsgPtrs[19];
extern brect_t fullWidthRect;
extern uint8_t DGFAR xOfsTable[56];
extern char far * DGFAR CureSpellPtrs[4];
extern uint8_t DGFAR growthTable[47];
extern bool DGFAR GameRunning;
extern uint8_t unitTypeTable[14];
extern uint8_t spawnGindexTable[8];
extern brect_t lowerScreenRect;
extern uint32_t StshFileSizeVar;
extern uint8_t selectedPartyIndex;
extern char far * DGFAR PersonWordPtrs[2];
extern uint8_t DGFAR MiceProcessed;
extern uint8_t DGFAR MiceNeedsUpdate;
extern unsigned char DGFAR MiceClick;
extern char far * far_t_2410_78e4;


extern char far * GTxtFiles[34];

extern brect_t agentClipRect;
extern char far * StatsTabPtrs[9];
extern uint32_t recordUpdateTick;
extern uint16_t DGFAR panel01Cut1Ofs;
extern uint16_t DGFAR panel01Cut1Seg;
extern uint8_t DGFAR IndexPermA[12];
extern uint8_t DGFAR IndexPermB[12];
extern uint8_t DGFAR IndexPermC[12];
extern uint8_t DGFAR IndexPermD[12];
extern uint8_t DGFAR CrossBlitFlag;
extern uint8_t crossAgentIndex;
extern uint8_t DGFAR SelectedAgent;
extern uint8_t DGFAR MenuMode;
extern uint8_t DGFAR MenuModeSaved;
extern uint8_t DGFAR savedMenuItem;
extern far_t DGFAR GExeArg;
extern far_t DGFAR GGameExe;
extern uint8_t DGFAR menuEnteredFlag;
extern uint8_t DGFAR CrossBlitCount2;
extern uint16_t DGFAR CrossBlitY;
extern uint16_t DGFAR CrossBlitX;
extern uint8_t DGFAR GMenuItem;
extern uint32_t DGFAR FontSize;
extern DW DGFAR InputEventTime;
extern uint32_t DGFAR TextBlitCycle;
extern uint16_t DGFAR GGameState;
extern uint8_t DGFAR GGameInProgress;
extern int32_t DGFAR GCommonFund;
extern unit_t far * DGFAR GUnits;
extern uint16_t DGFAR GUnitCount;
extern uint8_t DGFAR GBattleMode;
extern uint8_t DGFAR GOngoingBattle;
extern uint16_t DGFAR GViewMapY;
extern uint16_t DGFAR GViewMapX;
extern uint8_t DGFAR SpecialColors[8];
extern uint16_t DGFAR nwpanel1Cut3Ofs;
extern uint16_t DGFAR nwpanel1Cut3Seg;
extern uint16_t DGFAR button1Cut3Ofs;
extern uint16_t DGFAR button1Cut3Seg;
extern uint16_t DGFAR button1Cut2Ofs;
extern uint16_t DGFAR button1Cut2Seg;
extern uint16_t DGFAR button1Cut1Ofs;
extern uint16_t DGFAR button1Cut1Seg;
extern uint16_t DGFAR nwpanel1Cut2Ofs;
extern uint16_t DGFAR nwpanel1Cut2Seg;
extern uint16_t DGFAR trianglsCut6Ofs;
extern uint16_t DGFAR trianglsCut6Seg;
extern uint16_t DGFAR trianglsCut5Ofs;
extern uint16_t DGFAR trianglsCut5Seg;
extern uint16_t DGFAR trianglsCut4Ofs;
extern uint16_t DGFAR trianglsCut4Seg;
extern uint16_t DGFAR trianglsCut3Ofs;
extern uint16_t DGFAR trianglsCut3Seg;
extern uint16_t DGFAR fullScreenGfxOfs;
extern uint16_t DGFAR fullScreenGfxSeg;
extern far_t LbmBigcomp50x42[8];
extern uint16_t DGFAR panel01Cut3Ofs;
extern uint16_t DGFAR panel01Cut3Seg;
extern uint16_t DGFAR panel01Cut2Ofs;
extern uint16_t DGFAR panel01Cut2Seg;
extern uint16_t DGFAR trianglsCut1Ofs;
extern uint16_t DGFAR trianglsCut1Seg;
extern uint16_t DGFAR nwpanel1Cut1Ofs;
extern uint16_t DGFAR nwpanel1Cut1Seg;
extern far_t DGFAR FontHandle;
extern char (far * DGFAR GMapCells)[148];
extern int16_t (far * DGFAR GMapFlags)[148];
extern int16_t (far * DGFAR GUnitGrid)[60];
extern uint16_t DGFAR trianglsCut2Ofs;
extern uint16_t DGFAR trianglsCut2Seg;
extern far_t DGFAR FontMain;
extern far_t DGFAR Font01;
extern far_t DGFAR Font02;
extern far_t DGFAR Font03;
extern uint16_t DGFAR GTileRecords[4];   /* 2410:91d7: record index under each cursor column, -1 = none */
extern uint8_t CursorColTail[4];        /* 2410:90ea */
extern char cfgStartDir[80];            /* 2410:9212 */
/* Far-pointer tables addressed as (offset, segment) word pairs; FARTAB_OFS/FARTAB_SEG name the
   two words of entry i.  The original's element labels below are kept as macros for the
   code that still uses them (ovc48 loader, ovc23). */
#define FARTAB_OFS(t, i)    (((uint16_t *)(t))[(i) * 2])
#define FARTAB_SEG(t, i)    (((uint16_t *)(t))[(i) * 2 + 1])
extern void far *csite5[32];
#define csite5Ofs            FARTAB_OFS(csite5, 0)
#define csite5Seg            FARTAB_SEG(csite5, 0)
#define csite5_3Ofs          FARTAB_OFS(csite5, 3)
#define csite5_3Seg          FARTAB_SEG(csite5, 3)
#define csite5_6Ofs          FARTAB_OFS(csite5, 6)
#define csite5_6Seg          FARTAB_SEG(csite5, 6)
#define csite6Ofs            FARTAB_OFS(csite5, 9)
#define csite6Seg            FARTAB_SEG(csite5, 9)
#define csite6_3Ofs          FARTAB_OFS(csite5, 12)
#define csite6_3Seg          FARTAB_SEG(csite5, 12)
#define csite6_6Ofs          FARTAB_OFS(csite5, 15)
#define csite6_6Seg          FARTAB_SEG(csite5, 15)
#define csite7Ofs            FARTAB_OFS(csite5, 18)
#define csite7Seg            FARTAB_SEG(csite5, 18)
#define csite7_3Ofs          FARTAB_OFS(csite5, 21)
#define csite7_3Seg          FARTAB_SEG(csite5, 21)
#define csite7_6Ofs          FARTAB_OFS(csite5, 24)
#define csite7_6Seg          FARTAB_SEG(csite5, 24)
#define csite8Ofs            FARTAB_OFS(csite5, 27)
#define csite8Seg            FARTAB_SEG(csite5, 27)
#define csite8_3Ofs          FARTAB_OFS(csite5, 30)
#define csite8_3Seg          FARTAB_SEG(csite5, 30)
extern void far *csite2[24];
#define csite2Ofs            FARTAB_OFS(csite2, 0)
#define csite2Seg            FARTAB_SEG(csite2, 0)
#define csite2_3Ofs          FARTAB_OFS(csite2, 3)
#define csite2_3Seg          FARTAB_SEG(csite2, 3)
#define csite2_6Ofs          FARTAB_OFS(csite2, 6)
#define csite2_6Seg          FARTAB_SEG(csite2, 6)
#define csite3Ofs            FARTAB_OFS(csite2, 9)
#define csite3Seg            FARTAB_SEG(csite2, 9)
#define csite3_3Ofs          FARTAB_OFS(csite2, 12)
#define csite3_3Seg          FARTAB_SEG(csite2, 12)
#define csite3_5Ofs          FARTAB_OFS(csite2, 14)
#define csite3_5Seg          FARTAB_SEG(csite2, 14)
#define csite4Ofs            FARTAB_OFS(csite2, 15)
#define csite4Seg            FARTAB_SEG(csite2, 15)
#define csite4_3Ofs          FARTAB_OFS(csite2, 18)
#define csite4_3Seg          FARTAB_SEG(csite2, 18)
#define csite4_6Ofs          FARTAB_OFS(csite2, 21)
#define csite4_6Seg          FARTAB_SEG(csite2, 21)
#define csite4_8Ofs          FARTAB_OFS(csite2, 23)
#define csite4_8Seg          FARTAB_SEG(csite2, 23)
extern void far *csite1[23];
#define csite1Ofs            FARTAB_OFS(csite1, 0)
#define csite1Seg            FARTAB_SEG(csite1, 0)
#define csite1_6Ofs          FARTAB_OFS(csite1, 6)
#define csite1_6Seg          FARTAB_SEG(csite1, 6)
#define csite1_12Ofs         FARTAB_OFS(csite1, 12)
#define csite1_12Seg         FARTAB_SEG(csite1, 12)
#define csite1_18Ofs         FARTAB_OFS(csite1, 18)
#define csite1_18Seg         FARTAB_SEG(csite1, 18)
#define csite1_22Ofs         FARTAB_OFS(csite1, 22)
#define csite1_22Seg         FARTAB_SEG(csite1, 22)
extern void far *crossBlitType2[4];
#define crossBlitType2Ofs    FARTAB_OFS(crossBlitType2, 0)
#define crossBlitType2Seg    FARTAB_SEG(crossBlitType2, 0)
extern far_t DGFAR CrossBlitGfx[4];
extern uint16_t DGFAR talkwin9Cut1Ofs;
extern uint16_t DGFAR talkwin9Cut1Seg;
extern int16_t DGFAR MiceY;
extern int16_t DGFAR MiceX;
extern unsigned char far *MicePtrs[4];
extern far_t DGFAR MiceCursors[4];
extern uint8_t DGFAR middleButtonLatch;
extern uint8_t DGFAR rightButtonLatch;
extern uint8_t randomFeatureCount;
extern char DGFAR GStaticBuffer[80];
extern int16_t DGFAR RowColumnMax[9];
extern int16_t DGFAR RowColumnMin[9];
extern char DGFAR CFG_Irq;
extern char DGFAR CFG_Mus;
extern char DGFAR CFG_Sfx;
extern char DGFAR GOriginalDir[68];
extern char DGFAR GWorkDir[80];
extern uint16_t DGFAR rowBandSquareEnd[3];
extern uint16_t DGFAR rowBandSquareFirst[3];
extern uint16_t DGFAR bandRowFarY[3];
extern uint16_t DGFAR bandRowNearY[3];
extern uint16_t DGFAR squareSide[36];
extern uint16_t DGFAR squareColumn[36];
extern uint16_t DGFAR bandSquareFarRightX[36];
extern uint16_t DGFAR bandSquareFarLeftX[36];
extern uint16_t DGFAR bandSquareNearRightX[36];
extern uint16_t DGFAR bandSquareNearLeftX[36];
extern int16_t GSMaxSquare;
extern uint16_t DGFAR rowMapSquareEnd[9];
extern uint16_t DGFAR rowMapSquareFirst[9];
extern uint16_t DGFAR mapRowFarY[9];
extern uint16_t DGFAR mapRowNearY[9];
extern int16_t GMaxSquare;
extern uint16_t CellBuildingLevel;
extern uint16_t DGFAR l1Cut2Ofs;
extern uint16_t DGFAR l1Cut2Seg;
extern uint16_t DGFAR l4Cut2Ofs;
extern uint16_t DGFAR l4Cut2Seg;
extern uint16_t DGFAR l7Cut2Ofs;
extern uint16_t DGFAR l7Cut2Seg;
extern uint16_t DGFAR l2Cut2Ofs;
extern uint16_t DGFAR l2Cut2Seg;
extern uint16_t DGFAR l5Cut2Ofs;
extern uint16_t DGFAR l5Cut2Seg;
extern uint16_t DGFAR l8Cut2Ofs;
extern uint16_t DGFAR l8Cut2Seg;
extern uint16_t DGFAR l3Cut2Ofs;
extern uint16_t DGFAR l3Cut2Seg;
extern uint16_t DGFAR l6Cut2Ofs;
extern uint16_t DGFAR l6Cut2Seg;
extern uint16_t DGFAR l9Cut2Ofs;
extern uint16_t DGFAR l9Cut2Seg;
extern uint16_t DGFAR l1Cut1Ofs;
extern uint16_t DGFAR l1Cut1Seg;
extern uint16_t DGFAR l1Cut3Ofs;
extern uint16_t DGFAR l1Cut3Seg;
extern uint16_t DGFAR l4Cut1Ofs;
extern uint16_t DGFAR l4Cut1Seg;
extern uint16_t DGFAR l4Cut3Ofs;
extern uint16_t DGFAR l4Cut3Seg;
extern uint16_t DGFAR l7Cut1Ofs;
extern uint16_t DGFAR l7Cut1Seg;
extern uint16_t DGFAR l7Cut3Ofs;
extern uint16_t DGFAR l7Cut3Seg;
extern uint16_t DGFAR l2Cut1Ofs;
extern uint16_t DGFAR l2Cut1Seg;
extern uint16_t DGFAR l2Cut3Ofs;
extern uint16_t DGFAR l2Cut3Seg;
extern uint16_t DGFAR l5Cut1Ofs;
extern uint16_t DGFAR l5Cut1Seg;
extern uint16_t DGFAR l5Cut3Ofs;
extern uint16_t DGFAR l5Cut3Seg;
extern uint16_t DGFAR l8Cut1Ofs;
extern uint16_t DGFAR l8Cut1Seg;
extern uint16_t DGFAR l8Cut3Ofs;
extern uint16_t DGFAR l8Cut3Seg;
extern uint16_t DGFAR l3Cut1Ofs;
extern uint16_t DGFAR l3Cut1Seg;
extern uint16_t DGFAR l3Cut3Ofs;
extern uint16_t DGFAR l3Cut3Seg;
extern uint16_t DGFAR l6Cut1Ofs;
extern uint16_t DGFAR l6Cut1Seg;
extern uint16_t DGFAR l6Cut3Ofs;
extern uint16_t DGFAR l6Cut3Seg;
extern uint16_t DGFAR l9Cut1Ofs;
extern uint16_t DGFAR l9Cut1Seg;
extern uint16_t DGFAR l9Cut3Ofs;
extern uint16_t DGFAR l9Cut3Seg;
extern uint8_t DGFAR placementStatus;
extern int16_t DigIsPlaying;
extern uint16_t DGFAR cmidpakComOfs;
extern uint16_t DGFAR cmidpakComSeg;
extern far_t DGFAR midpakAd;
extern uint16_t DGFAR musDriver0Ofs;
extern uint16_t DGFAR musDriver0Seg;
extern uint16_t DGFAR sbfmAdvOfs;
extern uint16_t DGFAR sbfmAdvSeg;
extern far_t DGFAR audioPlaceholder0;
extern far_t DGFAR audioPlaceholder1;
extern uint16_t DGFAR sbp2fmAdvOfs;
extern uint16_t DGFAR sbp2fmAdvSeg;
extern uint16_t DGFAR sbp1fmAdvOfs;
extern uint16_t DGFAR sbp1fmAdvSeg;
extern uint16_t DGFAR pasfmAdvOfs;
extern uint16_t DGFAR pasfmAdvSeg;
extern uint16_t DGFAR pasoplAdvOfs;
extern uint16_t DGFAR pasoplAdvSeg;
extern uint16_t DGFAR adlibAdvOfs;
extern uint16_t DGFAR adlibAdvSeg;
extern uint16_t DGFAR adlibgAdvOfs;
extern uint16_t DGFAR adlibgAdvSeg;
extern uint16_t DGFAR mt32mpuAdvOfs;
extern uint16_t DGFAR mt32mpuAdvSeg;
extern uint16_t DGFAR ibmsndComOfs;
extern uint16_t DGFAR ibmsndComSeg;
extern uint16_t DGFAR sblasterComOfs;
extern uint16_t DGFAR sblasterComSeg;
extern far_t DGFAR audioPlaceholder2;
extern uint16_t DGFAR fibmbakComOfs;
extern uint16_t DGFAR fibmbakComSeg;
extern uint16_t DGFAR sbproComOfs;
extern uint16_t DGFAR sbproComSeg;
extern uint16_t DGFAR sbproComCopyOfs;
extern uint16_t DGFAR sbproComCopySeg;
extern uint16_t DGFAR paudioComOfs;
extern uint16_t DGFAR paudioComSeg;
extern uint16_t DGFAR sblasterComCopyOfs;
extern uint16_t DGFAR sblasterComCopySeg;
extern uint16_t DGFAR adlibComOfs;
extern uint16_t DGFAR adlibComSeg;
extern uint16_t DGFAR adlibgComOfs;
extern uint16_t DGFAR adlibgComSeg;
extern far_t DGFAR audioPlaceholder3;
extern uint8_t DGFAR BothFactions;
extern uint8_t DGFAR AgentsChanged;
extern uint8_t AnimActive;
extern uint16_t DGFAR GSavedBlitSeg;
extern uint16_t DGFAR tempScreenOfs;
extern uint16_t DGFAR tempScreenSeg;
extern uint8_t DGFAR constructionDirty;
extern uint8_t DGFAR AgntCount;
extern uint8_t blitFrameIndex;
extern uint32_t flashTick;          /* BIOS tick of the last panel colour flash */
extern uint8_t FlashToggle;
extern uint32_t blitFrameTick;      /* BIOS tick of the last animation frame */
extern int16_t PanelGridY;
extern int16_t PanelGridX;
extern int16_t DGFAR MapOriginY;          /* first map row shown in the map window */
extern int16_t DGFAR MapOriginX;          /* first map column shown in the map window */
extern uint16_t PrevMenuValue;
extern uint16_t callResultTemp;
extern uint8_t DGFAR mapViewActive;
extern uint16_t DGFAR nwpanel1Cut5Ofs;
extern uint16_t DGFAR nwpanel1Cut5Seg;
extern void far *blitFrame[6];
#define blitFrameOfs         FARTAB_OFS(blitFrame, 0)
#define blitFrameSeg         FARTAB_SEG(blitFrame, 0)
extern far_t timeOfDayGfx[12];
extern uint16_t DGFAR debugEmptyCellCount;
extern uint16_t DGFAR debugStaleTickCount;
extern uint16_t DGFAR GameTick;
extern uint16_t DGFAR tickCountLo;
extern uint16_t DGFAR tickCountHi;
extern uint8_t DGFAR unitUpdateTimer;
extern uint8_t DGFAR seasonTimer;
extern uint8_t DGFAR spyReportTimer;
extern uint32_t DGFAR GDailyTimeCounter;
extern squarerec_t DGFAR CurSquareRec;
extern uint8_t curSquareRecTail;
extern uint16_t DGFAR StshSprIndex;
extern spr_t far * DGFAR StshSprites;
extern entity_t far * DGFAR Entities;
extern far_t DGFAR SprProjectiles;
extern bool DGFAR AgntFlag1;
extern uint16_t DGFAR EntityCount;
extern uint8_t DGFAR GWantsExit2;
extern uint8_t DGFAR inputCancelled;
extern uint8_t DGFAR Difficulty;
extern uint8_t DGFAR worldIndex;
extern uint16_t DGFAR GMenuGfxOfs;
extern uint16_t DGFAR GMenuGfxSeg;
extern uint16_t DGFAR nwpanel2Cut1Ofs;
extern uint16_t DGFAR nwpanel2Cut1Seg;
extern uint16_t DGFAR nwpanel1Cut4Ofs;
extern uint16_t DGFAR nwpanel1Cut4Seg;
extern uint8_t DGFAR trianglesShown;
extern uint16_t DGFAR cred03Cut3Ofs;
extern uint16_t DGFAR cred03Cut3Seg;
extern uint16_t DGFAR StshFile;
extern uint16_t DGFAR StshCount;
extern far_t DGFAR StshCtPtrCopy;
extern far_t DGFAR StshCtPtr;
extern uint16_t DGFAR davfont2Cut1Ofs;
extern uint16_t DGFAR davfont2Cut1Seg;
extern uint16_t DGFAR davfontCut1Ofs;
extern uint16_t DGFAR davfontCut1Seg;
extern uint16_t DGFAR gamfont1Cut1Ofs;
extern uint16_t DGFAR gamfont1Cut1Seg;
extern uint16_t DGFAR specialColorsOfs;
extern uint16_t DGFAR specialColorsSeg;
extern far_t DGFAR Lbm_nwpanel1;
extern uint16_t Seed_2000_d1d8;
extern uint16_t Seed_2000_d1da;
extern uint8_t DGFAR MenuItemEnabled[5];
extern uint8_t DGFAR PartySize;
extern uint8_t DGFAR PartyCount;
extern uint8_t DGFAR CurPartySlot;
extern uint8_t DGFAR GLeaderCount;
extern uint8_t GCanPromote;
/* The worker sprite tables (90ee..91d6) and the original's element labels. */
extern void far *tmstrsSprites1[5];
#define tmstrsSprites1Ofs    FARTAB_OFS(tmstrsSprites1, 0)
#define tmstrsSprites1Seg    FARTAB_SEG(tmstrsSprites1, 0)
extern void far *tmstrsSprites2[8];
#define tmstrsSprites2Ofs    FARTAB_OFS(tmstrsSprites2, 0)
#define tmstrsSprites2Seg    FARTAB_SEG(tmstrsSprites2, 0)
#define anim_tmstrsCut1Ofs   FARTAB_OFS(tmstrsSprites2, 7)
#define anim_tmstrsCut1Seg   FARTAB_SEG(tmstrsSprites2, 7)
extern void far *tmstrsSprites3[7];
#define tmstrsSprites3Ofs    FARTAB_OFS(tmstrsSprites3, 0)
#define tmstrsSprites3Seg    FARTAB_SEG(tmstrsSprites3, 0)
extern void far *tmstrsSprites4[7];
#define tmstrsSprites4Ofs    FARTAB_OFS(tmstrsSprites4, 0)
#define tmstrsSprites4Seg    FARTAB_SEG(tmstrsSprites4, 0)
extern void far *tmstrsSprites5[17];
#define tmstrsSprites5Ofs    FARTAB_OFS(tmstrsSprites5, 0)
#define tmstrsSprites5Seg    FARTAB_SEG(tmstrsSprites5, 0)
#define tmstrsSprites6Ofs    FARTAB_OFS(tmstrsSprites5, 7)
#define tmstrsSprites6Seg    FARTAB_SEG(tmstrsSprites5, 7)
#define tmstrsSprites7Ofs    FARTAB_OFS(tmstrsSprites5, 14)
#define tmstrsSprites7Seg    FARTAB_SEG(tmstrsSprites5, 14)
extern void far *tmstrsSprites8[14];
#define tmstrsSprites8Ofs    FARTAB_OFS(tmstrsSprites8, 0)
#define tmstrsSprites8Seg    FARTAB_SEG(tmstrsSprites8, 0)
#define tmstrsSprites9Ofs    FARTAB_OFS(tmstrsSprites8, 7)
#define tmstrsSprites9Seg    FARTAB_SEG(tmstrsSprites8, 7)
extern uint8_t DGFAR cursorRecordFound;
extern uint16_t DGFAR GRecordCount;
extern uint16_t stshSegTmp;
extern uint8_t DGFAR strongholdCheckPending;
extern uint16_t DGFAR GYear;
extern uint8_t DGFAR PlayerCount;
extern unsigned char far *FillGrid;   /* 161x161 BFS distance grid, see path_floodFill */
extern stgo_t far * DGFAR BoltSprites[4];   /* 2410:91ec, the lightning bolt hit frames */
extern uint8_t DGFAR UserWantsExit;
extern uint8_t AnimPlaySteps[4];   /* 2410:91fe, indexed by play slot + 2 */
extern uint8_t DGFAR GAnimPlaying;
extern far_t DGFAR AnimSeqPtr[3];   /* frame-pointer tables (cte_t far * far *) of the 3 animations */
extern uint8_t DGFAR PlayerIndex;
extern uint16_t HeapMax;
extern uint16_t HeapMin;
extern uint16_t DGFAR HeapPtr;
extern far_t DGFAR LbxButton2;
extern uint16_t DGFAR butt01Cut1Ofs;
extern uint16_t DGFAR butt01Cut1Seg;
extern uint16_t DGFAR butt01Cut2Ofs;
extern uint16_t DGFAR butt01Cut2Seg;
extern uint16_t DGFAR butt01Cut3Ofs;
extern uint16_t DGFAR butt01Cut3Seg;
extern uint16_t DGFAR butt01Cut4Ofs;
extern uint16_t DGFAR butt01Cut4Seg;
extern uint16_t DGFAR butt01Cut5Ofs;
extern uint16_t DGFAR butt01Cut5Seg;
extern uint16_t DGFAR butt01Cut6Ofs;
extern uint16_t DGFAR butt01Cut6Seg;
extern uint16_t DGFAR talkwin9Cut5Ofs;
extern uint16_t DGFAR talkwin9Cut5Seg;
extern uint16_t DGFAR talkwin9Cut4Ofs;
extern uint16_t DGFAR talkwin9Cut4Seg;
extern uint16_t DGFAR talkwin9Cut3Ofs;
extern uint16_t DGFAR talkwin9Cut3Seg;
extern uint16_t DGFAR talkwin9Cut2Ofs;
extern uint16_t DGFAR talkwin9Cut2Seg;
extern uint16_t DGFAR LeaderSpawnUnits[5];
extern uint8_t DGFAR ListCount;
extern uint16_t DGFAR GTimeLo;
extern uint16_t DGFAR GPromotableCount;
extern uint8_t DGFAR promotionCount;
extern byte promotionBandUsed[2];
extern uint16_t DGFAR marbleCut1Ofs;
extern uint16_t DGFAR marbleCut1Seg;
extern uint16_t DGFAR back03Cut1Ofs;
extern uint16_t DGFAR back03Cut1Seg;
extern uint16_t DGFAR back2Cut1Ofs;
extern uint16_t DGFAR back2Cut1Seg;
extern uint16_t DGFAR winrebg1Cut1Ofs;
extern uint16_t DGFAR winrebg1Cut1Seg;
extern uint16_t DGFAR captbg2Cut1Ofs;
extern uint16_t DGFAR captbg2Cut1Seg;
extern far_t DGFAR far_t_2000_d3e4;
extern uint16_t DGFAR marbleCut2Ofs;
extern uint16_t DGFAR marbleCut2Seg;
extern uint16_t DGFAR back03Cut2Ofs;
extern uint16_t DGFAR back03Cut2Seg;
extern uint16_t DGFAR back2Cut2Ofs;
extern uint16_t DGFAR back2Cut2Seg;
extern uint16_t DGFAR winrebg1Cut2Ofs;
extern uint16_t DGFAR winrebg1Cut2Seg;
extern uint16_t DGFAR captbg2Cut2Ofs;
extern uint16_t DGFAR captbg2Cut2Seg;
extern uint16_t DGFAR midgrnd5Cut1Ofs;
extern uint16_t DGFAR midgrnd5Cut1Seg;
extern uint16_t DGFAR midl3Cut1Ofs;
extern uint16_t DGFAR midl3Cut1Seg;
extern uint16_t DGFAR winremg2Cut1Ofs;
extern uint16_t DGFAR winremg2Cut1Seg;
extern uint16_t DGFAR captmg3Cut1Ofs;
extern uint16_t DGFAR captmg3Cut1Seg;
extern uint16_t DGFAR midgrnd5Cut2Ofs;
extern uint16_t DGFAR midgrnd5Cut2Seg;
extern uint16_t DGFAR midl3Cut2Ofs;
extern uint16_t DGFAR midl3Cut2Seg;
extern uint16_t DGFAR winremg2Cut2Ofs;
extern uint16_t DGFAR winremg2Cut2Seg;
extern uint16_t DGFAR captmg3Cut2Ofs;
extern uint16_t DGFAR captmg3Cut2Seg;
extern uint16_t DGFAR strong4Cut1Ofs;
extern uint16_t DGFAR strong4Cut1Seg;
extern uint16_t DGFAR frnt3Cut1Ofs;
extern uint16_t DGFAR frnt3Cut1Seg;
extern uint16_t DGFAR winrefg1Cut1Ofs;
extern uint16_t DGFAR winrefg1Cut1Seg;
extern uint16_t DGFAR captfg1Cut1Ofs;
extern uint16_t DGFAR captfg1Cut1Seg;
extern uint16_t DGFAR strong4Cut2Ofs;
extern uint16_t DGFAR strong4Cut2Seg;
extern uint16_t DGFAR frnt3Cut2Ofs;
extern uint16_t DGFAR frnt3Cut2Seg;
extern uint16_t DGFAR winrefg1Cut2Ofs;
extern uint16_t DGFAR winrefg1Cut2Seg;
extern uint16_t DGFAR captfg1Cut2Ofs;
extern uint16_t DGFAR captfg1Cut2Seg;
extern uint16_t DGFAR youlose1Cut1Ofs;
extern uint16_t DGFAR youlose1Cut1Seg;
extern uint16_t DGFAR cred01Cut1Ofs;
extern uint16_t DGFAR cred01Cut1Seg;
extern uint16_t DGFAR cred02Cut1Ofs;
extern uint16_t DGFAR cred02Cut1Seg;
extern uint16_t DGFAR cred03Cut1Ofs;
extern uint16_t DGFAR cred03Cut1Seg;
extern uint16_t DGFAR ssilogoCut1Ofs;
extern uint16_t DGFAR ssilogoCut1Seg;
extern uint16_t DGFAR youlose1Cut2Ofs;
extern uint16_t DGFAR youlose1Cut2Seg;
extern uint16_t DGFAR cred01Cut2Ofs;
extern uint16_t DGFAR cred01Cut2Seg;
extern uint16_t DGFAR cred02Cut2Ofs;
extern uint16_t DGFAR cred02Cut2Seg;
extern uint16_t DGFAR cred03Cut2Ofs;
extern uint16_t DGFAR cred03Cut2Seg;
extern uint16_t DGFAR ssilogoCut2Ofs;
extern uint16_t DGFAR ssilogoCut2Seg;
extern uint16_t DGFAR demfont1FontOfs;
extern uint16_t DGFAR demfont1FontSeg;
extern uint16_t DGFAR l9Cut4Ofs;
extern uint16_t DGFAR l9Cut4Seg;
extern uint16_t DGFAR sky06FliOfs;
extern uint16_t DGFAR sky06FliSeg;
extern uint16_t DGFAR MiceClickY;
extern uint16_t DGFAR MiceClickX;
extern cte_t far * DGFAR GTxtHandles[34];   /* 2410:9390, stash records of the GTxtFiles */
extern bofh_t FBOV_header;
extern uint16_t init_textFilenameJumpTable[4];
extern uint16_t audioCommandSwitch[6];
extern uint16_t ui_codeOffsetTable[59];
#endif

/* Migrated DGROUP strings */
extern uint8_t s_Sound__1__PC_Spe_2410_5f00[];
extern uint8_t s_4__Adlib_5__Rola_2410_5f3f[];
extern uint8_t s_Sound_Blaster__1_2410_5f72[];
extern uint8_t s_Pro_Audio_Spectr_2410_5fb0[];
extern uint8_t s_Adlib__1__Origin_2410_5fe0[];
extern uint8_t s_Sound_Effects__1_2410_6000[];
extern uint8_t s_4__Adlib_5__None_2410_6047[];

/* Migrated DGROUP strings */
extern uint8_t s_Sound_Blaster__1_2410_6071[];

/* restored from audit/dgroup_2410.bin */

/* help-text filenames, real lengths */

/* repair/upgrade cost lines */

/* 0x7dca/0x7df8/0x7e30 - moved out of the blob */

/* 0x769b / 0x76a8 */

/* 0x7a79 */

/* 0x8072 */

/* 0x8417 / 0x8422 */

/* 0x84a3 / 0x8512 */

/* 0x6d41 / 0x6d97 / 0x6dce / 0x6de7 */

/* 0x690b / 0x6a50 */

/* 0x74b5 / 0x7a02 */
extern unsigned char DGFAR TrainingLevelCap[3];   /* 2410:74b5: highest level a training building of resource level 1..3 teaches */

/* 0x5ce5 / 0x6f33 / 0x6f3d */
extern brect_t menuBarRect;

/* 0x4e3a / 0x7489 */
extern uint8_t s_stshFileSizeTail[1];

/* 0x2798 */

/* 0x56f8 */

/* The restored DGROUP string blocks; code references them directly so the compiler does not emit a
   second pooled copy (see the GErrorStrings/gErrorText pattern). */
extern uint8_t dgroupStrings_0169[];
extern uint8_t dgroupStrings_031A[];
extern uint8_t dgroupStrings_05C7[];
extern uint8_t dgroupStrings_0755[];
extern uint8_t dgroupStrings_07F8[];
extern uint8_t dgroupStrings_08A1[];
extern uint8_t dgroupStrings_19A2[];
extern uint8_t dgroupStrings_1D11[];
extern uint8_t dgroupStrings_45C5[];
extern uint8_t dgroupStrings_475C[];
extern uint8_t dgroupStrings_4802[];
extern uint8_t dgroupStrings_4B6F[];
extern uint8_t dgroupStrings_4EBE[];
extern uint8_t dgroupStrings_4F8F[];
extern uint8_t dgroupStrings_4FB1[];
extern uint8_t dgroupStrings_502A[];
extern uint8_t dgroupStrings_5063[];
extern uint8_t dgroupStrings_55D8[];
extern uint8_t dgroupStrings_564D[];
extern uint8_t dgroupStrings_5B07[];
extern uint8_t dgroupStrings_5CF2[];
extern uint8_t dgroupStrings_5DF8[];
extern char cfgLine[4];             /* the line write_game_cfg writes, one setting at a time */
extern uint8_t dgroupStrings_5EA3[];
extern uint8_t dgroupStrings_6140[];
extern uint8_t dgroupStrings_61B1[];
extern uint8_t dgroupStrings_6204[];
extern uint8_t dgroupStrings_6313[];
extern uint8_t dgroupStrings_6789[];
extern uint8_t dgroupStrings_69DB[];
extern uint8_t dgroupStrings_6A89[];
extern uint8_t dgroupStrings_6AC8[];
extern uint8_t dgroupStrings_6B90[];
extern uint8_t dgroupStrings_6E77[];
extern uint8_t dgroupStrings_7175[];
extern uint8_t dgroupStrings_74B8[];
extern uint8_t dgroupStrings_78E8[];
extern uint8_t dgroupStrings_7DCA[];
extern uint8_t dgroupStrings_806A[];
extern uint8_t dgroupStrings_82B4[];
extern uint8_t dgroupStrings_8436[];
extern uint8_t dgroupStrings_84CC[];
extern uint8_t dgroupStrings_88BD[];
extern uint8_t dgroupStrings_747E[];
extern uint8_t dgroupStrings_2749[];
