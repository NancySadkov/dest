/*
 * ovc29_anim.c - looping building animations.
 * original: 6190:0000 - 6190:00bf (2 functions)
 *
 * There are three animation sequences (1-based ids 1..3).  Sequence s has AnimSeqCounts[s-1]
 * frames whose graphics pointers live in the table AnimSeqPtr[s-1].  Each of the four play
 * slots (-2..1, see ovc23) keeps its own current frame in AnimPlaySteps.
 */
#include "recovered.h"

#define ANIM_SEQS       3
#define ANIM_FIRST_SLOT (-2)            /* lowest play slot; AnimPlaySteps[0] belongs to it */
#define BLIT_TYPE_ANIM  0x10

/* The frame table of sequence index `i` (0-based). */
#define ANIM_FRAMES(i) FAR_T_AS(cte_t far *, AnimSeqPtr[i])


/* 6190:0000 */

/* Allocate the frame-pointer table of every animation sequence. */
void animInitSeqs(void)
{
  int i;

  for (i = 0; i < ANIM_SEQS; i++) {
    ANIM_FRAMES(i) = stshAlloc(AnimSeqCounts[i] * sizeof(cte_t far *));
  }
}


/* 6190:0039 */

/* Draw the next frame of sequence `seq` for play slot `slot` at (x, y) into `dst`, wrapping
   to the first frame after the last one, and flag that an animation is playing. */
void animAdvance(int slot, unsigned char seq, int x, int y, brect_t far *dst)
{
  unsigned char step;

  step = AnimPlaySteps[slot - ANIM_FIRST_SLOT];
  if (step >= AnimSeqCounts[seq - 1]) {
    step = 0;
  }
  blitGfxRect(ANIM_FRAMES(seq - 1)[step], x, y, dst, BLIT_TYPE_ANIM, 0);
  step++;
  AnimPlaySteps[slot - ANIM_FIRST_SLOT] = step;
  GAnimPlaying = 1;
}
