/*
 * ovc31_config.c - first-run set-up: the STRONG.SAV directory and GAME.CFG.
 * original: 6257:0000 - 6257:0bef (10 functions)
 *
 * GAME.CFG holds one character per line: the sound-effects driver, the music driver and the
 * sound IRQ (init_cfg in ovc09 reads it back).  init_base checks the memory, finds or creates
 * the STRONG.SAV directory and, unless the user keeps the previous configuration, asks for the
 * sound hardware and writes a new GAME.CFG.
 *
 * This module was compiled optimised for size (stack cleanup with pop cx).
 */
#include "recovered.h"

/* The original compiled this module for size, for an 8086, with only explicitly declared
   register variables. */
#pragma option -1- -rd -G- -O- -d-

#define DOS_ERR_SHARING 0x20            /* DOS error: sharing violation */

#define KEY_ESC         0x1B
#define KEY_ENTER       0x0D
#define KEY_SPACE       0x20

#define SCAN_ESC        0x011B          /* biosReadKey: scan code and ASCII */
#define SCAN_ENTER      0x1C0D
#define SCAN_BACKSPACE  0x0E08

#define NO_IRQ          '0'             /* the chosen card has no IRQ setting */
#define MAX_PATH_INPUT  64              /* longest directory name input_folder_name accepts */
#define MIN_MEMORY      0x8ED28L        /* 585,000 bytes */


/* 6257:0000 */

/* Create (truncate) `filename`, retrying while DOS reports a sharing violation. */
int creat_wait_unlock(char far *filename)
{
  register int fd;
  unsigned err;

  do {
    ioErrorHndlrInstall();
    fd = _creat(filename, 0);
    err = ioErrorHndlrUninstall();
  } while (fd == -1 && err == DOS_ERR_SHARING);
  return fd;
}


/* 6257:003b */

/* Open `filename` read-only (deny none), retrying while DOS reports a sharing violation. */
int file_open_rdonly(char far *filename)
{
  register int fd;
  unsigned err;

  do {
    ioErrorHndlrInstall();
    fd = _open(filename, O_RDONLY | O_DENYNONE);
    err = ioErrorHndlrUninstall();
  } while (fd == -1 && err == DOS_ERR_SHARING);
  return fd;
}


/* 6257:0077 */

char file_exists(char far *filename)
{
  register int fd;

  fd = file_open_rdonly(filename);
  if (fd < 0) {
    return 0;
  }
  close(fd);
  return 1;
}


/* 6257:009f */

/* Write GAME.CFG: one line each for the sound-effects driver, the music driver and the IRQ.
   Returns 0 on failure. */
unsigned char write_game_cfg(char sfx, char mus, char irq)
{
  char failed;
  char *line = "0\r\n";
  register int fd;

  mkdir("strong.sav");
  fd = creat_wait_unlock("strong.sav\\game.cfg");
  if (fd < 0) {
    return 0;
  }
  line[0] = sfx;
  failed = write(fd, line, strlen(line)) != strlen(line);
  if (failed) {
    return 0;
  }
  line[0] = mus;
  failed = write(fd, line, strlen(line)) != strlen(line);
  if (failed) {
    return 0;
  }
  line[0] = irq;
  failed = write(fd, line, strlen(line)) != strlen(line);
  failed |= close(fd);
  if (failed) {
    return 0;
  }
  clrscr();
  return 1;
}


/* 6257:01cc */

/* Read one line of GAME.CFG and return its first character (0 at the end of the file). */
char read_cfg(int handle)
{
  char value;
  char c;
  register int fd = handle;

  if (read(fd, &value, 1) != 1) {
    return 0;
  }
  for (;;) {
    if (read(fd, &c, 1) != 1) {
      return 0;
    }
    if (c == '\n') {
      break;
    }
  }
  return value;
}


/* 6257:021e */

/* Whether `key` may be typed into a directory name (`name` is not used). */
char is_printable(char far *name, int key)
{
  register char c;

  c = key & 0xFF;
  if (isalnum(c)) {
    return 1;
  }
  if (c == ':' || c == '.' || c == '\\' || c == '}' || c == '!' || c == '@' || c == '#' ||
      c == '$' || c == '%' || c == '^' || c == '&' || c == '(' || c == ')' || c == '-' ||
      c == '_' || c == '{' || c == '}' || c == '~' || c == '`') {
    return 1;
  }
  return 0;
}


/* 6257:029f */

/* Let the user type a directory name into `result`.  ENTER accepts it, ESC quits the program.
   Note that BACKSPACE also ends the input, after removing the last character. */
void input_folder_name(char far *result)
{
  int key;
  register int len;

  len = 0;
  *result = '\0';
  for (;;) {
    key = biosReadKey();
    if (key == SCAN_ESC) {
      printf("\n");
      exit(0);
    }
    if (key == SCAN_ENTER) {
      return;
    }
    if (key == SCAN_BACKSPACE && len > 0) {
      printf("\b \b");
      len--;
      result[len] = '\0';
      return;
    }
    if (len <= MAX_PATH_INPUT && is_printable(result, key)) {
      printf("%c", key & 0xFF);
      result[len] = key & 0xFF;
      len++;
      result[len] = '\0';
    }
  }
}


/* 6257:0345 */

/* Find the STRONG.SAV directory, asking the user for a writable directory until one is found.
   Returns 1 when it holds a valid GAME.CFG, 0 when the configuration must be made. */
char init_strong_sav(void)
{
  char c;
  char path[80];
  register int fd;

  for (;;) {
    fd = file_open_rdonly("strong.sav\\game.cfg");
    if (fd >= 0) {
      break;
    }
    mkdir("strong.sav");
    fd = creat_wait_unlock("strong.sav\\strong.$$$");
    if (fd >= 0) {
      close(fd);
      unlink("strong.sav\\strong.$$$");
      return 0;
    }
    clrscr();
    printf("Path to write game data:\n");
    input_folder_name(path);
    chpath(path_strip_tail_slash(path));
  }

  c = read_cfg(fd);
  if (!c) {
    goto invalid;
  }
  if (!((c >= '1' && c <= '9') || (c >= 'A' && c <= 'B'))) {
    goto invalid;
  }
  c = read_cfg(fd);
  if (!c) {
    goto invalid;
  }
  if (!((c >= '1' && c <= '9') || (c >= 'A' && c <= 'B'))) {
    goto invalid;
  }
  c = read_cfg(fd);
  if (!c) {
    goto invalid;
  }
  if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) {
    goto invalid;
  }
  close(fd);
  return 1;

invalid:
  close(fd);
  return 0;
}


/* 6257:046a */

/* Set up the save directory and GAME.CFG: offer to keep the previous configuration, otherwise
   ask for the sound card (or the effects and music cards separately) and the IRQ. */
void init_base(void)
{
  char irq;
  char mus;
  unsigned char vda;
  int sfx;
  register int key;

  init_check_mem();
  getcwd(GWorkDir, sizeof(GWorkDir));
  if (init_strong_sav()) {
    while (biosKeyAvail()) {
      biosReadKey();
    }
    /* (the original reads this answer into sfx as well) */
    for (;;) {
      clrscr();
      printf("ENTER: use previous configuration, SPACE: reconfigure, ESC: quit");
      sfx = biosReadKey();
      if ((sfx & 0xFF) == KEY_ESC) {
        printf("\n");
        exit(0);
      }
      if ((sfx & 0xFF) == KEY_SPACE) {
        break;
      }
      if ((sfx & 0xFF) == KEY_ENTER) {
        clrscr();
        return;
      }
    }
  }

  clrscr();
  printf("Sound (1. PC Speaker  2. Sound Blaster  3. Pro Audio Spectrum\n");
  printf("       4. Adlib       5. Roland         6. Off):");
  sfx = '3';
  irq = NO_IRQ;
  mus = '3';
  for (;;) {
    while (biosKeyAvail()) {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xFF) == KEY_ESC) {
      printf("\n");
      exit(0);
    } else if ((key & 0xFF) == '1') {
      /* PC speaker */
      vda = vda_query();
      if (!vda || vda == 0x80) {
        sfx = '1';
      } else {
        sfx = '4';
      }
      mus = '3';
      break;
    } else if ((key & 0xFF) == '2') {
      clrscr();
      printf("Sound Blaster (1. Original  2.  Pro Type 2  3. Pro Type 1):");
      for (;;) {
        irq = '7';
        while (biosKeyAvail()) {
          biosReadKey();
        }
        key = biosReadKey();
        if ((key & 0xFF) == KEY_ESC) {
          printf("\n");
          exit(0);
        } else if ((key & 0xFF) == '1') {
          sfx = '2';
          mus = '2';
          break;
        } else if ((key & 0xFF) == '2') {
          sfx = '5';
          mus = '5';
          break;
        } else if ((key & 0xFF) == '3') {
          sfx = '6';
          mus = '6';
          break;
        }
      }
      break;
    } else if ((key & 0xFF) == '3') {
      clrscr();
      printf("Pro Audio Spectrum (1. Plus  2. Spectrum 16):");
      for (;;) {
        while (biosKeyAvail()) {
          biosReadKey();
        }
        key = biosReadKey();
        if ((key & 0xFF) == KEY_ESC) {
          printf("\n");
          exit(0);
        } else if ((key & 0xFF) == '1') {
          sfx = '7';
          mus = '7';
          break;
        } else if ((key & 0xFF) == '2') {
          sfx = '8';
          mus = '8';
          irq = '5';
          break;
        }
      }
      break;
    } else if ((key & 0xFF) == '4') {
      clrscr();
      printf("Adlib (1. Original  2. Gold):");
      for (;;) {
        while (biosKeyAvail()) {
          biosReadKey();
        }
        key = biosReadKey();
        if ((key & 0xFF) == KEY_ESC) {
          printf("\n");
          exit(0);
        } else if ((key & 0xFF) == '1') {
          sfx = '9';
          mus = '9';
          break;
        } else if ((key & 0xFF) == '2') {
          sfx = 'A';
          mus = 'A';
          break;
        }
      }
      break;
    } else if ((key & 0xFF) == '5') {
      /* Roland music: pick the sound-effects card separately */
      mus = 'B';
      clrscr();
      printf("Sound Effects (1. PC Speaker  2. Sound Blaster  3. Pro Audio Spectrum\n");
      printf("               4. Adlib       5. None):");
      for (;;) {
        while (biosKeyAvail()) {
          biosReadKey();
        }
        key = biosReadKey();
        if ((key & 0xFF) == KEY_ESC) {
          printf("\n");
          exit(0);
        } else if ((key & 0xFF) == '1') {
          vda = vda_query();
      if (!vda || vda == 0x80) {
            sfx = '1';
          } else {
            sfx = '4';
          }
          break;
        } else if ((key & 0xFF) == '2') {
          clrscr();
          printf("Sound Blaster (1. Original  2.  Pro):");
          for (;;) {
            irq = '7';
            while (biosKeyAvail()) {
              biosReadKey();
            }
            key = biosReadKey();
            if ((key & 0xFF) == KEY_ESC) {
              printf("\n");
              exit(0);
            } else if ((key & 0xFF) == '1') {
              sfx = '2';
              break;
            } else if ((key & 0xFF) == '2') {
              sfx = '5';
              break;
            }
          }
          break;
        } else if ((key & 0xFF) == '3') {
          clrscr();
          printf("Pro Audio Spectrum (1. Plus  2. Spectrum 16):");
          for (;;) {
            while (biosKeyAvail()) {
              biosReadKey();
            }
            key = biosReadKey();
            if ((key & 0xFF) == KEY_ESC) {
              printf("\n");
              exit(0);
            } else if ((key & 0xFF) == '1') {
              sfx = '7';
              break;
            } else if ((key & 0xFF) == '2') {
              sfx = '8';
              irq = '5';
              break;
            }
          }
          break;
        } else if ((key & 0xFF) == '4') {
          clrscr();
          printf("Adlib (1. Original  2. Gold):");
          for (;;) {
            while (biosKeyAvail()) {
              biosReadKey();
            }
            key = biosReadKey();
            if ((key & 0xFF) == KEY_ESC) {
              printf("\n");
              exit(0);
            } else if ((key & 0xFF) == '1') {
              sfx = '9';
              break;
            } else if ((key & 0xFF) == '2') {
              sfx = 'A';
              break;
            }
          }
          break;
        } else if ((key & 0xFF) == '5') {
          sfx = '3';
          break;
        }
      }
      break;
    } else if ((key & 0xFF) == '6') {
      /* sound off */
      sfx = '3';
      mus = '3';
      break;
    }
  }

  if (irq != NO_IRQ) {
    clrscr();
    printf("Sound IRQ is %c (1. Don't change  2. IRQ 2  3. IRQ 5\n", irq);
    printf("                                 4. IRQ 7  5. IRQ 10):");
    for (;;) {
      while (biosKeyAvail()) {
        biosReadKey();
      }
      key = biosReadKey();
      if ((key & 0xFF) == KEY_ESC) {
        printf("\n");
        exit(0);
      } else if ((key & 0xFF) == '1') {
        break;
      } else if ((key & 0xFF) == '2') {
        irq = '2';
        break;
      } else if ((key & 0xFF) == '3') {
        irq = '5';
        break;
      } else if ((key & 0xFF) == '4') {
        irq = '7';
        break;
      } else if ((key & 0xFF) == '5') {
        irq = 'A';
        break;
      }
    }
  }
  clrscr();
  if (!write_game_cfg(sfx, mus, irq)) {
    exit(0x83);
  }
}


/* 6257:0a81 */

/* Abort unless the program can use at least 585,000 bytes of conventional memory (from the PSP
   to the top of memory). */
void init_check_mem(void)
{
  char buf[80];
  unsigned topSeg;
  long avail;

  topSeg = *(unsigned far *)((char _seg *)_psp + (char near *)2);     /* PSP: top of memory */
  avail = ((long)(topSeg - _psp + 1) << 4) + 0x100;
  if (avail >= MIN_MEMORY) {
    return;
  }
  printf("Largest executable program size is only %s bytes.\n", litoa10(buf, avail));
  printf("Stronghold requires 585,000 bytes.\n");
  exit(0x84);
}
