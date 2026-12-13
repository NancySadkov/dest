/* Recovered function prototypes. */
#ifndef ST_FUNCTIONS_H
#define ST_FUNCTIONS_H
/* Ghidra's spelling of the compiler's long-arithmetic helpers (rtc.c).  Every call site still
   using these is unrewritten decompiler output and must become a plain C operator. */

void __cdecl16far ovc07_fillTriangle(int x1,int y1,int x2,int y2,int x3,int y3,uint16_t rectSeg,brect_t *rect,uint16_t arg9,uint16_t arg10,uint16_t arg11,uint16_t arg12,uint16_t arg13,uint16_t arg14);
int __cdecl16far constr_sampleCorner(uint16_t dx,int dy,int *cell,uint16_t arg4,uint16_t arg5);
uint __cdecl16far constr_checkPlacement(int x,int y);
void __cdecl16far attact_refreshAgentState(void);
ulong * __cdecl16far attact_tickDelta(ulong *__return_storage_ptr__,ulong prevTick,uint16_t arg3);
entity_t * __cdecl16far ovc15_spawnEntity(uint16_t x,uint16_t y,uint16_t destX,uint16_t destY,byte gindex,uint8_t animFrame,byte partyIndex,uint16_t arg8,uint16_t arg9,uint16_t arg10,uint16_t arg11);
uint8_t * __cdecl16far ovc15_copyTextCapitalized(char *text,uint16_t arg2,uint16_t arg3,uint16_t arg4,uint16_t arg5,uint16_t arg6,uint16_t arg7,uint16_t arg8);
uint __cdecl16far ovc18_placeRandomUnit(int x,int y,byte bldType,byte unitType,uint16_t arg5,uint16_t arg6);

void switchD_6000_3cd8__caseD_0_3(void);
void __cdecl16far ovc40_drawLabelRow(far_t text1,far_t text2,byte row,byte term);
void __cdecl16far ovc40_fadePaletteToBlack(far_t palette);
void __cdecl16far ovc41_closeMenu(void);
uint16_t __cdecl16far ovc42_waitForInput(byte timeoutTicks);
void __cdecl16far getcache(bool updateFile);
int __cdecl16far ovc45_compute9(char far *dest,char far *src,char far *font,uint maxWidth,
                               char mode);
void __cdecl16far constrct_buildInfoText(int x,byte far *flag,int entityIdx,int arg4,int arg5,
                                         int arg6);
uint32_t __cdecl16far func_0x0007ffe0();
/* helper for Ghidra's (far_t) scalar casts */
far_t far_from_u32(uint32_t v);
#include "putil.h"
#include "pmain.h"
#include "pmouse.h"
#include "pvideo.h"
#include "p01.h"
#include "p02.h"
#include "p03.h"
#include "p04.h"
#include "p05.h"
#include "p06.h"
#include "p07.h"
#include "p08.h"
#include "p09.h"
#include "p10.h"
#include "p11.h"
#include "p12.h"
#include "p13.h"
#include "p14.h"
#include "p15.h"
#include "p16.h"
#include "p17.h"
#include "p18.h"
#include "p19.h"
#include "p20.h"
#include "p21.h"
#include "p22.h"
#include "p23.h"
#include "p24.h"
#include "p25.h"
#include "p26.h"
#include "p27.h"
#include "p28.h"
#include "p29.h"
#include "p30.h"
#include "p31.h"
#include "p32.h"
#include "p33.h"
#include "p34.h"
#include "p35.h"
#include "p36.h"
#include "p37.h"
#include "p38.h"
#include "p39.h"
#include "p40.h"
#include "p41.h"
#include "p42.h"
#include "p43.h"
#include "p44.h"
#include "p45.h"
#include "p46.h"
#include "p47.h"
#include "p48.h"
#include "p49.h"
#include "p50.h"
#endif
