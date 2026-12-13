/*
 * ovc31_config.c - recovered from STRONG.EXE
 * memory block: OVC31_config.c
 * range: 6257:0000 - 6257:0bef
 * functions: 10
 */
#include "recovered.h"


/* 6257:0000 */

int __cdecl16far creat_wait_unlock(char *filename)

{
  /* Recovered, 6257:0000: ioErrorHndlrInstall(); _creat(path, 0); retry while the
     deferred error is 0x20 (sharing violation); returns the handle or -1.  The
     decompiled form passed an uninitialised word as the attribute. */
  uint16_t handle;
  uint16_t ioerr;

  do {
    ioErrorHndlrInstall();
    handle = _creat(filename,0);
    ioerr = ioErrorHndlrUninstall();
    if (handle != 0xffff) {
      return handle;
    }
  } while (ioerr == 0x20);
  return -1;
}



/* 6257:003b */

int __cdecl16far file_open_rdonly(char *filename)

{
  /* Recovered, 6257:003B: ioErrorHndlrInstall(); _open(path, 0x41); retry while the
     deferred error is 0x20.  The decompiled form built the path with CONCAT22(). */
  uint16_t handle;
  uint16_t hwerr;

  do {
    ioErrorHndlrInstall();
                    /* O_RDONLY|O_DENYNONE */
    handle = _open(filename,0x41);
    hwerr = ioErrorHndlrUninstall();
    if (handle != 0xffff) {
      return handle;
    }
                    /* while sharing violation error */
  } while (hwerr == 0x20);
  return -1;
}



/* 6257:0077 */

/* Opens a file read-only and closes it, returning whether it exists. */

bool __cdecl16far ovc31_fileExists(char *filename)

{
  int handle;

  handle = file_open_rdonly(filename);
  if (-1 < handle) {
    close(handle);
  }
  return -1 < handle;
}



/* 6257:009f */

bool __cdecl16far write_game_cfg(char sfx,char mus,char irq)

{
  /* Recovered, 6257:009F (file 0x5440F): the original keeps a one-line scratch
     buffer at DGROUP:0x5E2C holding "0\r\n\0"; it stores each value in byte 0,
     calls strlen (3 bytes: value + CRLF) and write()s that many bytes, three times
     (sfx, mus, irq at [bp+6], [bp+8], [bp+0xA]).

     The decompiled form used the absolute address 0x5e2c, which in this rebuild is
     unrelated memory - and write() now takes a near buffer, so the scratch line has
     to be DGROUP-resident. */
  int h;
  size_t n;
  char fail;
  static char line[4] = { '0', '\r', '\n', '\0' };

  mkdir("strong.sav");
  h = creat_wait_unlock("strong.sav\\game.cfg");
  if (h < 0) {
    return false;
  }
  /* The image measures each line *after* the write as well: per value it is
     `strlen`, `write`, `strlen`, compare (0x00d9/0x00ef/0x00fd).  The second strlen is what the
     return value is checked against, so the three comparisons below repeat the call rather than
     reuse `n`. */
  line[0] = sfx;
  n = strlen(line);
  fail = (write(h,line,n) != strlen(line)) ? 1 : 0;
  if (fail) {
    return false;
  }
  line[0] = mus;
  n = strlen(line);
  fail = (write(h,line,n) != strlen(line)) ? 1 : 0;
  if (fail) {
    return false;
  }
  line[0] = irq;
  n = strlen(line);
  fail = (write(h,line,n) != strlen(line)) ? 1 : 0;
  fail = (char)(fail | ((close(h) != 0) ? 1 : 0));
  if (fail) {
    return false;
  }
  clrscr();
  return true;
}




/* 6257:01cc */

char __cdecl16far read_cfg(int handle)

{
  /* Recovered, 6257:01CC: read one byte, then one byte at a time until the newline,
     returning the first byte (0 on a short read).

     The original read into its stack frame through a far pointer.  In this link the
     library's read() takes a NEAR buffer (BC30 io.h: _FAR is empty for the medium
     model), so the two bytes live in DGROUP to make the near pointer correct. */
  static char b;
  static char tmp;

  if (read(handle,&b,1) != 1) {
    return '\0';
  }
  tmp = '\0';
  while (read(handle,&tmp,1) == 1) {
    if (tmp == '\n') break;
  }
  if (tmp != '\n') {
    return '\0';
  }
  return b;
}




/* 6257:021e */

byte __cdecl16far is_printable(char *buf,char c)

{
  uint8_t r;
  char arg08;
  
  if ((((((((((byte *)_ctype + 1)[arg08] & 0xe) == 0) && (arg08 != ':')) &&
         (arg08 != '.')) && ((arg08 != '\\' && (arg08 != '}'))))
       && (((arg08 != '!' && ((arg08 != '@' && (arg08 != '#'))))
           && (arg08 != '$')))) &&
      ((((arg08 != '%' && (arg08 != '^')) && (arg08 != '&')) &&
       (((arg08 != '(' && (arg08 != ')')) &&
        ((arg08 != '-' && ((arg08 != '_' && (arg08 != '{')))))))
       ))) && ((arg08 != '}' &&
               ((arg08 != '~' && (arg08 != '`')))))) {
    r = 0;
  }
  else {
    r = 0x1;
  }
  return r;
}





/* 6257:029f */

void __cdecl16far input_folder_name(char *result)

{
  byte printable;           /* is_printable's verdict */
  uint16_t key;
  uint16_t len;
  uint8_t ascii;
  
  len = 0;
  *result = '\0';
  while( true ) {
    key = biosReadKey();
    if (key == 0x11b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if (key == 0x1c0d) break;
    if ((key == 0xe08) && (0 < (int)len)) {
      printf("\b \b");
      ((char *)result)[len - 1] = '\0';
      return;
    }
    if (((int)len < 0x41) &&
       (printable = is_printable((char *)result,(char)((ulong)result >> 0x10)), printable != 0)) {
      printf("%c",(uint8_t)key);
      ascii = (uint8_t)key;
      ((char *)result)[len] = ascii;
      len = len + 1;
      ((char *)result)[len] = '\0';
    }
  }
  return;
}



/* 6257:0345 */

byte __cdecl16far init_strong_sav(void)

{
  char cfgChar;
  uint16_t file;
  int handle;
  uint16_t result;
  char *path;
  uint16_t dxVal;         /* the value the image carries in DX */
  char path_buffer [81];
  
  do {
    file = file_open_rdonly("strong.sav\\game.cfg");
    if (-1 < (int)file) {
      cfgChar = read_cfg(file);
      if ((((cfgChar == '\0') ||
           ((((cfgChar < '1' || ('9' < cfgChar)) && ((cfgChar < 'A' || ('B' < cfgChar)))) ||
            (cfgChar = read_cfg(file), cfgChar == '\0')))) ||
          (((cfgChar < '1' || ('9' < cfgChar)) && ((cfgChar < 'A' || ('B' < cfgChar)))))) ||
         ((cfgChar = read_cfg(file), cfgChar == '\0' ||
          (((cfgChar < '0' || ('9' < cfgChar)) && ((cfgChar < 'A' || ('F' < cfgChar)))))))) {
        close(file);
l_made_new_strong_sav:
                    /* Needs new game.cfg */
        (*(uint8_t *)((uint8_t *)&(result))) = 0;
      }
      else {
        close(file);
                    /* Found previous game_cfg */
        (*(uint8_t *)((uint8_t *)&(result))) = 1;
      }
      return (byte)result;
    }
                    /* create new folder */
    mkdir("strong.sav");
    handle = creat_wait_unlock("strong.sav\\strong.$$$");
    if (-1 < handle) {
      close(handle);
      unlink("strong.sav\\strong.$$$");
      goto l_made_new_strong_sav;
    }
    clrscr();
    printf("Path to write game data:\n");
    input_folder_name((char *)CONCAT22(_SS,path_buffer));
    path = path_strip_tail_slash(path_buffer,0);
    chpath(path,dxVal);
  } while( true );
}



/* 6257:046a */

void __cdecl16far init_base(void)

{
  byte haveConfig;
  uint8_t vdaMode;
  bool cfgWritten;
  uint16_t key;
  size_t siArg;
  uint8_t sfx;
  uint8_t mus;
  uint8_t irq;
  
  init_check_mem();
  getcwd((char *)MK_FP(0x2410, 0x50),siArg);
  haveConfig = init_strong_sav();
  if (haveConfig != 0) {
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    while( true ) {
      clrscr();
      printf((char *)(dgroupStrings_5EA3 + 0x1A));
      key = biosReadKey();
                    /* Is ESC key? */
      if ((key & 0xff) == 0x1b) {
        printf("\n");
                    /* WARNING: Subroutine does not return */
        exit(0);
      }
                    /* Space */
      if ((key & 0xff) == 0x20) break;
                    /* carriage return */
      if ((key & 0xff) == 0xd) {
        clrscr();
        return;
      }
    }
  }
  clrscr();
  printf((char *)s_Sound__1__PC_Spe_2410_5f00);
  printf((char *)s_4__Adlib_5__Rola_2410_5f3f);
  irq = 0x30;
  do {
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      vdaMode = vda_query();
      if ((vdaMode == 0x0) || (vdaMode == 0x80)) {
        sfx = 0x31;
      }
      else {
        sfx = 0x34;
      }
      goto setup_pc_speaker;
    }
    if ((key & 0xff) == 0x32) {
      clrscr();
      printf((char *)s_Sound_Blaster__1_2410_5f72);
      goto setup_soundblaster;
    }
                    /* 3 = Pro Audio Spectrum */
    if ((key & 0xff) == 0x33) {
      clrscr();
      printf((char *)s_Pro_Audio_Spectr_2410_5fb0);
      goto setup_pro_audio_spectrum;
    }
                    /* 4 = Adlib */
    if ((key & 0xff) == 0x34) {
      clrscr();
      printf((char *)s_Adlib__1__Origin_2410_5fe0);
      goto setup_adlib;
    }
                    /* Roland */
    if ((key & 0xff) == 0x35) {
      mus = 0x42;
      clrscr();
      printf((char *)s_Sound_Effects__1_2410_6000);
      printf((char *)s_4__Adlib_5__None_2410_6047);
      goto pick_sfx_card;
    }
  } while ((key & 0xff) != 0x36);
  sfx = 0x33;
setup_pc_speaker:
  mus = 0x33;
  goto pick_irq;
  while( true ) {
    if ((key & 0xff) == 0x32) {
      sfx = 0x35;
      mus = 0x35;
      goto pick_irq;
    }
    if ((key & 0xff) == 0x33) break;
setup_soundblaster:
    irq = 0x37;
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x32;
      mus = 0x32;
      goto pick_irq;
    }
  }
  sfx = 0x36;
  mus = 0x36;
  goto pick_irq;
  while ((key & 0xff) != 0x32) {
setup_pro_audio_spectrum:
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x37;
      mus = 0x37;
      goto pick_irq;
    }
  }
  sfx = 0x38;
  mus = 0x38;
  irq = 0x35;
  goto pick_irq;
  while ((key & 0xff) != 0x32) {
setup_adlib:
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x39;
      mus = 0x39;
      goto pick_irq;
    }
  }
  sfx = 0x41;
  mus = 0x41;
  goto pick_irq;
  while( true ) {
    if ((key & 0xff) == 0x32) {
      clrscr();
      printf((char *)s_Sound_Blaster__1_2410_6071);
      goto pick_sb_type;
    }
    if ((key & 0xff) == 0x33) {
      clrscr();
      printf((char *)s_Pro_Audio_Spectr_2410_5fb0);
      goto pick_spectrum_type;
    }
    if ((key & 0xff) == 0x34) {
      clrscr();
      printf((char *)s_Adlib__1__Origin_2410_5fe0);
      goto pick_adlib_type;
    }
    if ((key & 0xff) == 0x35) break;
pick_sfx_card:
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      vdaMode = vda_query();
      if ((vdaMode == 0x0) || (vdaMode == 0x80)) {
        sfx = 0x31;
      }
      else {
        sfx = 0x34;
      }
      goto pick_irq;
    }
  }
  sfx = 0x33;
  goto pick_irq;
  while ((key & 0xff) != 0x32) {
pick_sb_type:
    irq = 0x37;
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x32;
      goto pick_irq;
    }
  }
  sfx = 0x35;
  goto pick_irq;
  while ((key & 0xff) != 0x32) {
pick_spectrum_type:
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x37;
      goto pick_irq;
    }
  }
  sfx = 0x38;
  irq = 0x35;
  goto pick_irq;
  while ((key & 0xff) != 0x32) {
pick_adlib_type:
    while (key = biosKeyAvail(), (char)key != '\0') {
      biosReadKey();
    }
    key = biosReadKey();
    if ((key & 0xff) == 0x1b) {
      printf("\n");
                    /* WARNING: Subroutine does not return */
      exit(0);
    }
    if ((key & 0xff) == 0x31) {
      sfx = 0x39;
      goto pick_irq;
    }
  }
  sfx = 0x41;
pick_irq:
  if (irq != 0x30) {
    clrscr();
    printf("Sound IRQ is %c (1. Don\'t change  2. IRQ 2  3. IRQ 5\n");
    printf("                                 ");
    do {
      while (key = biosKeyAvail(), (char)key != '\0') {
        biosReadKey();
      }
      key = biosReadKey();
      if ((key & 0xff) == 0x1b) {
        printf("\n");
                    /* WARNING: Subroutine does not return */
        exit(0);
      }
      if ((key & 0xff) == 0x31) goto done;
      if ((key & 0xff) == 0x32) {
        irq = 0x32;
        goto done;
      }
      if ((key & 0xff) == 0x33) {
        irq = 0x35;
        goto done;
      }
      if ((key & 0xff) == 0x34) {
        irq = 0x37;
        goto done;
      }
    } while ((key & 0xff) != 0x35);
    irq = 0x41;
  }
done:
  clrscr();
  cfgWritten = write_game_cfg(sfx,mus,irq);
  if (cfgWritten) {
    return;
  }
                    /* WARNING: Subroutine does not return */
  exit(0x83);
}



/* 6257:0a81 */

/* WARNING: Variable defined which should be unmapped: buf */

void __cdecl16far init_check_mem(void)

{
  /* Recovered from the original, 6257:0A81 / file offset 0x54DF1 (123 bytes):

         mov es, [0x7b]          ; ES = PSP segment (DGROUP:0x007b)
         mov ax, es:[2]          ; top-of-memory paragraph
         sub ax, [0x7b]          ; paragraphs from the PSP to the top
         inc ax
         xor dx, dx
         mov cl, 4
         lcall 0:0x0a72          ; (paragraphs << 4) = bytes
         add ax, 0x0100
         adc dx, 0
         cmp dx, 8 ; jl fail ; jne ok ; cmp ax, 0xED28 ; jb fail

     i.e. the machine must offer 0x8ED28 = 585,000 bytes from the PSP to the top of
     memory.  The decompiled form instead fed an uninitialised local to LXLSH_at_, so
     the test compared garbage and the program took the abort path below. */
  char buf [0x56];
  uint16_t topSeg;
  uint16_t paras;
  uint32_t avail;

  topSeg = *(uint16_t far *)MK_FP(_psp, 2);
  paras = (uint16_t)(topSeg - _psp) + 1;
  avail = ((uint32_t)paras << 4) + 0x100;
  if (avail < 0x8ED28UL) {
    /* litoa10's first argument is a far pointer here: the original pushes ss and the
       buffer offset separately. */
    litoa10((char *)(char far *)buf,(long)avail);
    printf("Largest executable program size is only %s bytes.\n");
    printf("Stronghold requires 585,000 bytes.\n");
                    /* WARNING: Subroutine does not return */
    exit(0x84);
  }
}


