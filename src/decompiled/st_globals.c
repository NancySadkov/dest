/* Global data with original initialisers (recovered image). */
#define DGFAR
#include "recovered.h"

/* ---- 1529: random byte table ---- */
uint8_t far GfxRndBytes[256] = { 0 };

/* ---- 1539: map squares ---- */
uint16_t far mapSquareSide[432] = { 0 };
uint16_t far mapSquareColumn[432] = { 0 };
uint16_t far mapSquareFarRightX[432] = { 0 };
uint16_t far mapSquareFarLeftX[432] = { 0 };
uint16_t far mapSquareNearRightX[432] = { 0 };
/* 1539:10e0: 432 words between the two tables that nothing reads or writes. */
uint16_t far mapSquareUnused[432] = { 0 };
uint16_t far mapSquareNearLeftX[432] = { 0 };
