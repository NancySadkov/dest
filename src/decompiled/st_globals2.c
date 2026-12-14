/* Global data with original initialisers (recovered image). */
#define DGFAR
#include "recovered.h"

/* ---- 16b3: map columns ---- */
/* 16b3:0000, 16b3:01a6: per battle-view column (agent x), filled with columnScreenY by
   constr_drawMapView: 1 where the ground is dry land, 0 over water; and the ground slope
   there (negated height step), which picks the uphill/downhill walking frames. */
uint16_t far columnIsLand[211] = { 0 };
int16_t far columnSlope[211] = { 0 };
uint16_t far columnScreenY[211] = { 0 };
uint8_t far segPad_16b3[14] = { 0 };    /* the next data segment starts on a paragraph */

/* ---- 1703: audio records ---- */
/* 1703:0000: the STRONG.DAT record of each audio file (sound effects and music), indexed by
   the audio id; built by stshInitAudioAssets. */
cte_t far * far AudioHandles[140] = { 0 };

/* ---- 1726: agents ---- */
agnt_t far Agnts[24] = { 0 };
uint8_t far AgntArrayB[10][0x69] = { 0 };
uint8_t far AgntArrayA[10][0x69] = { 0 };
uint8_t far segPad_1726[12] = { 0 };    /* the next data segment starts on a paragraph */

/* ---- 17f8: square records ---- */
squarerec_t far SquareRecs[300] = { 0 };
