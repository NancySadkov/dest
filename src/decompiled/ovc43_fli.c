/*
 * ovc43_fli.c - Autodesk FLI animation player (intro and cut scenes).
 * original: 6fbe:0000 - 6fbe:03ff (5 functions)
 *
 * Frames are decoded straight into the segment TextBlitDstSeg (the VGA screen); the 256-colour
 * palette of the animation is kept in the caller's buffer.
 */
#include "recovered.h"

#define FLI_MAGIC       0xaf11
#define FLI_FRAME_MAGIC 0xf1fa

/* chunk types */
#define FLI_COLOR       11      /* palette changes */
#define FLI_LC          12      /* line-compressed delta frame */
#define FLI_BLACK       13      /* clear the screen */
#define FLI_BRUN        15      /* byte-run compressed full frame */
#define FLI_COPY        16      /* uncompressed full frame */

#define SCREEN_SEG      0xa000
#define SCREEN_LINES    200
#define SCREEN_WORDS    0x7d00  /* 320 x 200 bytes */
#define PALETTE_BYTES   0x300
#define FRAME_BUF_SIZE  0xfa0fL

#define KEY_ESC         0x11b
#define KEY_ENTER       0x1c0d

#define FLI_PLAYING     0
#define FLI_CONFIRMED   1       /* Enter or the left button */
#define FLI_ESCAPED     2       /* Escape or the right button */

#define ERR_BAD_FLI     0x47
#define ERR_BAD_FRAME   0x46

typedef struct {                /* file header */
  long size;
  unsigned magic;
  unsigned frames;
  unsigned char reserved[120];
} fli_header_t;

typedef struct fli_frame_t {    /* frame header */
  long size;
  unsigned magic;
  int chunks;
  unsigned char reserved[8];
} fli_frame_t;

typedef struct {                /* chunk header, followed by the chunk data */
  long size;
  unsigned type;
} fli_chunk_t;

/* The frame buffer allocated by fli_play: tempScreenOfs/tempScreenSeg form one far pointer. */
#define FRAME_BUF (*(void far * far *)&tempScreenOfs)

/* The BIOS tick counter at 0040:006C. */
#define BIOS_TICKS (*FAR_T_AS(unsigned long, BDA_DailyTimeCounter))


/* 6fbe:0000 */

/* Apply the chunks of frame `frame`, read into `data`, to the screen and to `palette`. */
void fli_decodeFrame(fli_frame_t far *frame, unsigned char far *data,
                     unsigned char far *palette)
{
  unsigned char colors[PALETTE_BYTES];
  fli_chunk_t far *chunk;
  unsigned char far *payload;
  int i;

  TextBlitDstSeg = SCREEN_SEG;
  for (i = 0; i < frame->chunks; i++) {
    chunk = (fli_chunk_t far *)data;
    payload = (unsigned char far *)chunk + sizeof(fli_chunk_t);
    switch (chunk->type) {
    case FLI_COLOR:
      driver_loop3(payload, colors);
      vgaWaitVerticalRetrace();
      _fmemmove(palette, colors, PALETTE_BYTES);
      vgaSetPalette(palette, 0, 0x100);
      break;
    case FLI_LC:
      driver_unrleSprite(payload, MK_FP(TextBlitDstSeg, 0));
      break;
    case FLI_BLACK:
      driver_zeroWords(MK_FP(TextBlitDstSeg, 0), SCREEN_WORDS);
      break;
    case FLI_BRUN:
      driver_unrleScreen(payload, MK_FP(TextBlitDstSeg, 0), SCREEN_LINES);
      break;
    case FLI_COPY:
      driver_copyWords(payload, MK_FP(TextBlitDstSeg, 0), SCREEN_WORDS);
      break;
    }
    data = lowNibble(data + (unsigned)chunk->size);
  }
}


/* 6fbe:013a */

/* Read the next frame of the open FLI file `fd` into `buf` and show it. */
void fli_readFrame(unsigned char far *palette, int fd, unsigned char far *buf)
{
  fli_frame_t frame;

  stshRead(fd, &frame, sizeof(frame));
  if (frame.magic != FLI_FRAME_MAGIC) {
    stExit(ERR_BAD_FRAME);
  }
  if ((frame.size -= sizeof(frame)) != 0) {
    stshRead(fd, buf, frame.size);
    fli_decodeFrame(&frame, buf, palette);
  }
}


/* 6fbe:01a9 */

/* Play the FLI file open as `fd` from its current position, `delay` ticks per frame.  Returns
   FLI_CONFIRMED / FLI_ESCAPED when the player interrupted it, FLI_PLAYING when it ran out. */
unsigned char fli_play(int fd, unsigned char far *palette, unsigned char delay)
{
  fli_header_t header;
  unsigned long start;
  unsigned char result;
  unsigned key;
  unsigned frame;

  stshRead(fd, &header, sizeof(header));
  if (header.magic != FLI_MAGIC) {
    stExit(ERR_BAD_FLI);
  }
  FRAME_BUF = stshAlloc(FRAME_BUF_SIZE);
  fli_readFrame(palette, fd, FRAME_BUF);
  ovr_miceButton0PressStates_entry();
  start = BIOS_TICKS;
  result = FLI_PLAYING;
  for (frame = 0; frame < header.frames - 1; frame++) {
    for (;;) {
      if (biosKeyAvail()) {
        key = gameProcessKey();
        if (key == KEY_ESC) {
          result = FLI_ESCAPED;
        }
        if (key == KEY_ENTER) {
          result = FLI_CONFIRMED;
        }
      }
      if (init2_updateMouseButtons() || rightButtonLatch) {
        result = FLI_CONFIRMED;
        if (rightButtonLatch) {
          result = FLI_ESCAPED;
        }
      }
      if (result >= FLI_CONFIRMED) {
        break;
      }
      if (attact_tickDelta(start) >= delay) {
        start = BIOS_TICKS;
        break;
      }
    }
    if (result >= FLI_CONFIRMED) {
      break;
    }
    fli_readFrame(palette, fd, FRAME_BUF);
  }
  TextBlitDstSeg = SCREEN_SEG;
  stshFree(FRAME_BUF);
  return result;
}


/* 6fbe:0322 */

/* Play the FLI stored in STRONG.DAT at the offset of stash record `rec`. */
void ovc43_playArchiveFli(cte_t far *rec, unsigned char far *palette, unsigned char delay)
{
  stshSeek(StshStrongDatHnd, rec->u.ofs);
  fli_play(StshStrongDatHnd, palette, delay);
}


/* 6fbe:035f */

/* Play stash file `fileId` as an FLI at 4 ticks per frame; FLI_CONFIRMED if it cannot be
   opened. */
unsigned char ovc43_playFli(int fileId, unsigned char far *palette)
{
  unsigned char result;
  int fd;

  fd = stshOpen(fileId);
  if (StshHandles[fd] < 0) {
    return FLI_CONFIRMED;
  }
  result = fli_play(fd, palette, 4);
  stshClose(fd);
  return result;
}
