/*
 * ovc05_error.c - fatal-error / normal exit path.
 * original: 3168:0000 - 3168:015f (1 function)
 */
#include "recovered.h"

#define ERR_FIRST_NAMED 0x80    /* codes from here on have a message in GErrorStrings */

/* A far_t driver handle viewed as the far pointer it holds: nonzero once loaded. */
#define HANDLE_LOADED(h) (FAR_T_AS(void, h) != 0)


/* 3168:0000 */

/* Leave the game with exit code `n` (0 = normal exit).  Codes 1..0x7f are reported by number
   and wait for a key; codes >= 0x80 print their message.  Shuts down the mouse, music, audio
   drivers, the stash and XMS/EMS, and returns to the start-up directory. */
void stExit(int n)
{
  if (n != 0 && n < ERR_FIRST_NAMED) {
    printf("\n\rError %d\n", n);
    biosReadKey();
  }
  biosVideoCall(3);                     /* back to 80x25 text mode */
  if (n >= ERR_FIRST_NAMED) {
    printf("%s\n", GErrorStrings[n - ERR_FIRST_NAMED]);
  } else if (n != 0) {
    printf("Error %d %d.  (Give Cathryn BOTH numbers.)\n", GGameState, n);
  }
  if (CFG_Mice != 0) {
    miceDisableHandler();
  }
  if (MusRunning != 0) {
    midMidiStop();
  }
  if (HANDLE_LOADED(MIDHandle)) {
    audio_done(MIDHandle.seg);
  }
  if (HANDLE_LOADED(DigDrvHandle)) {
    audio_done(DigDrvHandle.seg);
  }
  if (StshStrongDatHnd >= 0) {
    stshClose(StshStrongDatHnd);
  }
  xmsFree();
  emsFree();
  chpath(GOriginalDir);
  if (n != 0) {
    exit(0x80);
  }
  exit(0);
}
