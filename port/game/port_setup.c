/*
 * port_setup.c - the ports' set-up: no sound-card questions.
 *
 * The original asks for the sound hardware at the first start (config.c init_base) and at every
 * later one offers to keep it.  The ports always have the same sound, whatever card GAME.CFG
 * names: DIGPAK's sampled effects and MIDPAK's music on an emulated AdLib (port_audio.c).  So
 * they configure a Sound Blaster, music on its OPL, and go straight to the game.
 *
 * Compiled as game code.  The builds compile config.c with its init_base renamed game_init_base
 * (RENAME in port/build.py and port/build_web.py); the state harness runs that original, since
 * its scenarios answer the DOS prompts as on the DOS machine.
 */
#include "recovered.h"

#define CFG_SOUND_BLASTER '2'           /* GAME.CFG sound effects / music: Sound Blaster (original) */
#define CFG_IRQ_7         '7'           /* its IRQ, as the original's set-up chooses for it */
#define EXIT_CFG_WRITE    0x83          /* the original's exit code when GAME.CFG cannot be written */

extern int port_harness_on;             /* port/src/port.h: the state harness drives this run */

void game_init_base(void);              /* config.c's init_base */


/* Whether GAME.CFG already names the Sound Blaster for both sound effects and music (its later
   lines, the IRQ and the mouse, are left as they are). */
static char cfg_is_sound_blaster(void)
{
  char sfx;
  char mus;
  int16_t fd;

  fd = file_open_rdonly("strong.sav\\game.cfg");
  if (fd < 0) {
    return 0;
  }
  sfx = read_cfg(fd);
  mus = read_cfg(fd);
  close(fd);
  return sfx == CFG_SOUND_BLASTER && mus == CFG_SOUND_BLASTER;
}


/* init_base without the prompts: the memory check, the STRONG.SAV directory, and a GAME.CFG
   naming the Sound Blaster. */
void init_base(void)
{
  if (port_harness_on) {
    game_init_base();
    return;
  }
  init_check_mem();
  getcwd(cfgStartDir, sizeof(cfgStartDir));
  if (init_strong_sav() && cfg_is_sound_blaster()) {
    clrscr();
    return;
  }
  if (!write_game_cfg(CFG_SOUND_BLASTER, CFG_SOUND_BLASTER, CFG_IRQ_7)) {
    exit(EXIT_CFG_WRITE);
  }
}
