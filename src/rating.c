/*
 * rating.c, overlay 36 - a leader's prosperity rating.
 * original: 67d1:0000 - 67d1:015f (1 function)
 */
#include "recovered.h"

#define RATING_TERM_MAX 200


/* 67d1:0000 */

/* Average of three per-capita ratios of leader `party`, each clamped to 0..200 percent: food
   production, housing and (signed) income per head of population.  0 when nobody lives there. */
unsigned char rating_weightedRating(unsigned char party)
{
  uint16_t food;
  uint16_t housing;
  int16_t income;

  if (GLeaderSheets[party]->population == 0) {
    return 0;
  }
  food = 100L * (uint16_t)GLeaderSheets[party]->foodProd
         / (uint16_t)GLeaderSheets[party]->population;
  if (food > RATING_TERM_MAX) {
    food = RATING_TERM_MAX;
  }
  housing = 100L * (uint16_t)GLeaderSheets[party]->housing
            / (uint16_t)GLeaderSheets[party]->population;
  if (housing > RATING_TERM_MAX) {
    housing = RATING_TERM_MAX;
  }
  income = 100L * GLeaderSheets[party]->income / (uint16_t)GLeaderSheets[party]->population;
  if (income < 0) {
    income = 0;
  }
  if (income > RATING_TERM_MAX) {
    income = RATING_TERM_MAX;
  }
  return (uint16_t)(food + housing + income) / 6;
}
