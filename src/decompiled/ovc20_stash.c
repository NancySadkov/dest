/*
 * ovc20_stash.c - building the stash: storing resources into the stash file, audio and driver
 * resources, building graphics and the UI fonts and cursors.
 * original: 4b0a:0000 - 4b0a:1d80 (23 functions)
 *
 * While the stash is built (the "grab" pass) every resource is appended to the stash file
 * StshFile and gets a cte_t record in the record table StshCtPtr: its offset in the file
 * (StshCtOfs, the running end of the file) and size.  On a normal start the same calls only
 * hand out record stubs (stshAllocStub) that the stash index read from disk fills in.
 */
#include "recovered.h"

#define STSH_MAX_RECORDS    0xd93
#define STSH_CHUNK          0xc000u     /* largest single read()/write() */

/* The record table and the running end of the stash file. */
#define STSH_TABLE          (*(cte_t huge * far *)&StshCtPtr)
#define STSH_CT_OFS         (*(long far *)&StshCtOfs)

/* The stash record stored as an ofs word followed by its seg word. */
#define REC(ofsWord)        (*(cte_t far * far *)&(ofsWord))

/* The building graphics: per building type a row of three cuts (left, middle, right);
   a building takes three consecutive rows. */
#define BLD_NORMAL          ((void far * (far *)[3])BldGfxNormal)
#define BLD_RUIN            ((void far * (far *)[3])BldGfxRuin)

/* The four mouse cursor images (MicePtrs is really a 4-entry array of far pointers). */
#define MICE_IMAGE(i)       FAR_T_AS(unsigned char, (&MicePtrs)[i])

/* The audio driver records (the same views as ovc11_audio.c). */
#define MusDrivers          ((cte_t far * far *)&musDriver0Ofs)
#define SfxDrivers          ((cte_t far * far *)&ibmsndComOfs)

/* AudioSeg[id] (218e:0114): nonzero for a digitised sound, 0 for music. */
#define AudioIsSample       AudioSeg
#define AUDIO_FILES         0x8a

/* A sound or music buffer: a 13-byte header in front of the data (see ovc11_audio.c). */
typedef struct digsnd {
  unsigned char type;           /* +0 STG_SOUND */
  unsigned char far *sound;     /* +1 */
  unsigned sndlen;              /* +5 the data length */
  int far *isPlaying;           /* +7 */
  unsigned frequency;           /* +B */
  unsigned char data[1];        /* +D */
} digsnd_t;

/* Type 4 resource: a 0x14-byte header whose long at +0xc is the data size. */
typedef struct stgx {
  unsigned char type;           /* +0 4 */
  unsigned char hdr[11];
  long sz;                      /* +C */
  unsigned char hdr2[4];
  unsigned char data[1];        /* +14 */
} stgx_t;

#define STG_SOUND           3
#define DIGSND_HEADER       13


/* 4b0a:0000 */

/* Move the colours 0x50..0xcf of a portrait or skyline LBM to the range the game reserves for
   them: pixels 0x50..0x7f become 0xa0..0xcf and 0x80..0xcf become 0x50..0x9f, and the palette
   is permuted to match. */
void stshUniqueColorsRemap(stg_tmp_t far *gfx)
{
  unsigned char c;
  unsigned char cmap[768];
  unsigned i;
  unsigned src;

  for (i = 0; i < 64000u; i++) {
    c = FAR_T_AS(unsigned char, gfx->aptr)[i];
    if (c >= 0x50 && c <= 0x7f) {
      c += 0x50;
    } else if (c >= 0x80 && c <= 0xcf) {
      c -= 0x30;
    }
    FAR_T_AS(unsigned char, gfx->aptr)[i] = c;
  }
  _fmemmove(cmap, gfx, 0x300);
  for (i = 0; i < 0x100; i++) {
    src = i;
    if (i >= 0x50 && i <= 0x9f) {
      src = i + 0x30;
    } else if (i >= 0xa0 && i <= 0xcf) {
      src = i - 0x50;
    }
    gfx->cmap[i * 3] = cmap[src * 3];
    gfx->cmap[i * 3 + 1] = cmap[src * 3 + 1];
    gfx->cmap[i * 3 + 2] = cmap[src * 3 + 2];
  }
}


/* 4b0a:010c */

/* Debug: print the resource cache LRU list from both ends, waiting for a key after each. */
void stshDumpCacheLists(void)
{
  cte_t far *rec;
  int count;

  count = 0;
  for (rec = StshCacheTail; rec != 0; rec = rec->prev) {
    printf("uc%lx %d len %ld loc %ld \r", rec, count, rec->sz, rec->u.ofs, rec->data);
    count++;
  }
  printf("N UP = %d \r", count);
  gameProcessKey();
  count = 0;
  for (rec = StshCacheHead; rec != 0; rec = rec->next) {
    printf("dc%lx %d ln %ld lc %ld @%lx \r", rec, count, rec->sz, rec->u.ofs, rec->data);
    count++;
  }
  printf("N DOWN = %d \r", count);
  gameProcessKey();
}


/* 4b0a:01f8 */

/* Load LBM `file_id` with colours 0x14 and 0xff remapped to 0 (transparent). */
stg_tmp_t far *grabLbmTR(int file_id)
{
  stg_tmp_t far *lbm;

  lbm = grabLbm(file_id, 0, 0);
  grabRemap(lbm->aptr, 0x14, 0);
  grabRemap(lbm->aptr, 0xff, 0);
  return lbm;
}


/* 4b0a:024e */

void stgFreeTmp(stg_tmp_t far *tg)
{
  stshFree(FAR_T_AS(void, tg->bptr));
  stshFree(tg);
}


/* 4b0a:0276 */

/* Copy the three building graphics rows from `src` to `dst`. */
void bldGfxCopy3Rows(int src, int dst)
{
  int row;
  int col;

  for (row = 0; row < 3; row++) {
    for (col = 0; col < 3; col++) {
      BLD_NORMAL[dst + row][col] = BLD_NORMAL[src + row][col];
      BLD_RUIN[dst + row][col] = BLD_RUIN[src + row][col];
    }
  }
}


/* 4b0a:032c */

/* Copy building graphics row `src` to row `dst`. */
void bldGfxCopyRow(int src, int dst)
{
  int col;

  for (col = 0; col < 3; col++) {
    BLD_NORMAL[dst][col] = BLD_NORMAL[src][col];
    BLD_RUIN[dst][col] = BLD_RUIN[src][col];
  }
}


/* 4b0a:03cd */

/* Use the middle cut of building graphics row `index` for its left and right cuts too. */
void bldGfxSpreadRow(int index)
{
  BLD_NORMAL[index][0] = BLD_NORMAL[index][1];
  BLD_NORMAL[index][2] = BLD_NORMAL[index][1];
  BLD_RUIN[index][0] = BLD_RUIN[index][1];
  BLD_RUIN[index][2] = BLD_RUIN[index][1];
}


/* 4b0a:04a7 */

/* bldGfxSpreadRow for the three rows from `index`. */
void bldGfxSpread3Rows(int index)
{
  BLD_NORMAL[index][0] = BLD_NORMAL[index][1];
  BLD_NORMAL[index][2] = BLD_NORMAL[index][1];
  BLD_NORMAL[index + 1][0] = BLD_NORMAL[index + 1][1];
  BLD_NORMAL[index + 1][2] = BLD_NORMAL[index + 1][1];
  BLD_NORMAL[index + 2][0] = BLD_NORMAL[index + 2][1];
  BLD_NORMAL[index + 2][2] = BLD_NORMAL[index + 2][1];
  BLD_RUIN[index][0] = BLD_RUIN[index][1];
  BLD_RUIN[index][2] = BLD_RUIN[index][1];
  BLD_RUIN[index + 1][0] = BLD_RUIN[index + 1][1];
  BLD_RUIN[index + 1][2] = BLD_RUIN[index + 1][1];
  BLD_RUIN[index + 2][0] = BLD_RUIN[index + 2][1];
  BLD_RUIN[index + 2][2] = BLD_RUIN[index + 2][1];
}


/* 4b0a:0721 */

/* write() `sz` bytes from `buf` in chunks of at most STSH_CHUNK. */
void stshWriteFile(int fd, char far *buf, long sz)
{
  unsigned n;

  do {
    if (sz < STSH_CHUNK) {
      n = sz;
    } else {
      n = STSH_CHUNK;
    }
    buf = mkp(buf);
    write(fd, buf, n);
    buf += n;
    sz -= n;
  } while (sz != 0);
}


/* 4b0a:077a */

/* read() `sz` bytes into `buf` in chunks of at most STSH_CHUNK. */
void stshReadFile(int fd, char far *buf, long sz)
{
  unsigned n;

  do {
    if (sz < STSH_CHUNK) {
      n = sz;
    } else {
      n = STSH_CHUNK;
    }
    buf = mkp(buf);
    read(fd, buf, n);
    buf += n;
    sz -= n;
  } while (sz != 0);
}


/* 4b0a:07d3 */

/* Take the next sprite set and fill it from the animation definitions `anms` (at most
   `nanims`, ended by one with no frames): each animation id gets its definition and a
   record stub for its first frame; the other frames take record stubs that are not kept. */
spr_t far *stshSpriteStub(anm_t far *anms, unsigned nanims)
{
  unsigned i;
  unsigned frame;
  int id;
  spr_t far *spr;

  if (StshSprIndex < 0x4f) {
    spr = mkp(StshSprites + StshSprIndex++);
  } else {
    stExit(0x36);
  }
  _fsetmem(spr, sizeof(spr_t), 0);
  for (i = 0; i < nanims; i++) {
    if (!anms[i].nframes) {
      break;
    }
    id = anms[i].frmid;
    spr->anms[id] = &anms[i];
    for (frame = 0; frame < anms[i].nframes; frame++) {
      if (frame == 0) {
        *(far_t far *)&spr->frames[id] = stshAllocStub();
      } else {
        stshAllocStub();
      }
    }
  }
  return spr;
}


/* 4b0a:08ee */

/* Append `sz` bytes at `buf` to the stash file as a new record, and free `buf`. */
cte_t far *stshStoreBlock(void far *buf, long sz)
{
  cte_t far *rec;

  if (StshCount < STSH_MAX_RECORDS) {
    rec = mkp(STSH_TABLE + StshCount++);
  } else {
    stExit(0x24);
  }
  rec->sz = sz;
  rec->inlined = 0;
  rec->u.ofs = STSH_CT_OFS;
  rec->data = 0;
  STSH_CT_OFS += sz;
  rec->prev = 0;
  rec->next = 0;
  stshWriteFile(StshFile, buf, sz);
  stshFree(buf);
  return rec;
}


/* 4b0a:09ce */

/* Append the resource `data` (a graphic or a sound; its size comes from its header) to the
   stash file as a new record, free it and return the record.  An unloaded resource is
   returned as it is. */
void far *stshStoreFile(void far *data)
{
  cte_t far *rec;
  long sz;

  switch (*(unsigned char far *)data) {
  default:
    stExit(0x18);
  case STG_UNLOADED:
    return data;
  case STG_RLE:
    sz = ((stg_t far *)data)->sz + 9;
    break;
  case STG_RLE_ORIGIN:
    sz = ((stgo_t far *)data)->img.sz + 0xe;
    break;
  case STG_SOUND:
    sz = ((digsnd_t far *)data)->sndlen + DIGSND_HEADER;
    break;
  case 4:
    sz = ((stgx_t far *)data)->sz + 0x14;
    break;
  case 5:
    break;
  }
  if (StshCount < STSH_MAX_RECORDS) {
    rec = mkp(STSH_TABLE + StshCount++);
  } else {
    stExit(0x24);
  }
  rec->sz = sz;
  rec->inlined = 0;
  rec->u.ofs = STSH_CT_OFS;
  rec->data = 0;
  STSH_CT_OFS = STSH_CT_OFS + sz;
  rec->prev = 0;
  rec->next = 0;
  if (DebugVerbose) {
    printf("type %d len %ld \r", *(unsigned char far *)data, sz);
    biosReadKey();
  }
  stshWriteFile(StshFile, data, sz);
  stshFree(data);
  return rec;
}


/* 4b0a:0b75 */

/* Sample rate in Hz of a VOC file's time constant. */
unsigned stshDecVocSampleRate(unsigned char encfreq)
{
  unsigned rate;

  rate = 1000000L / (0x100 - encfreq);
  return rate;
}


/* 4b0a:0b9c */

/* Build the record of every audio file (AudioFileIds): when `grab` is set, load it into a
   digsnd_t buffer (a VOC sample's data block, or the whole .XMI music file) and store it in
   the stash; otherwise take a record stub. */
void stshInitAudioAssets(char grab)
{
  long len;
  unsigned long maxLen;
  voc_t voc;
  int i;
  int fd;

  AudioAssetsReady1 = 1;
  AudioAssetsReady2 = 1;
  maxLen = 0;
  for (i = 0; i < AUDIO_FILES; i++) {
    if (_fstrstr(StshNames[AudioFileIds[i]], ".xmi")) {
      AudioIsSample[i] = 0;
    } else {
      AudioIsSample[i] = 1;
    }
    if (grab) {
      if (AudioIsSample[i]) {
        fd = stshOpen(AudioFileIds[i]);
        if (stshRead(fd, &voc, 0x20)) {
          stExit(0x20);
        }
        len = (unsigned long)voc.blksz[0] + ((unsigned long)voc.blksz[1] << 8) +
              ((unsigned long)voc.blksz[2] << 16) - 2;
        AudioHandles[i] = stshAlloc(len + DIGSND_HEADER);
        ((digsnd_t far *)AudioHandles[i])->type = STG_SOUND;
        ((digsnd_t far *)AudioHandles[i])->sound = 0;
        ((digsnd_t far *)AudioHandles[i])->sndlen = len;
        if ((unsigned long)len >= maxLen) {
          maxLen = len + DIGSND_HEADER;
        }
        if (stshRead(fd, ((digsnd_t far *)AudioHandles[i])->data, len)) {
          stExit(0x20);
        }
        ((digsnd_t far *)AudioHandles[i])->frequency = stshDecVocSampleRate(voc.freq);
      } else {
        len = stshFilesize(AudioFileIds[i]);
        AudioHandles[i] = stshAlloc(len + DIGSND_HEADER);
        ((digsnd_t far *)AudioHandles[i])->type = STG_SOUND;
        ((digsnd_t far *)AudioHandles[i])->sound = 0;
        ((digsnd_t far *)AudioHandles[i])->sndlen = len;
        fd = stshOpen(AudioFileIds[i]);
        if (stshRead(fd, ((digsnd_t far *)AudioHandles[i])->data, len)) {
          stExit(0x20);
        }
        ((digsnd_t far *)AudioHandles[i])->frequency = 0;
      }
      stshClose(fd);
      AudioHandles[i] = stshStoreFile(AudioHandles[i]);
    } else {
      *(far_t far *)&AudioHandles[i] = stshAllocStub();
    }
  }
}


/* 4b0a:0eda */

/* A new record for the next `sz` bytes of the stash file. */
cte_t far *stshNewRecord(long sz)
{
  cte_t far *rec;

  if (StshCount < STSH_MAX_RECORDS) {
    rec = mkp(STSH_TABLE + StshCount++);
  } else {
    stExit(0x24);
  }
  rec->sz = sz;
  rec->inlined = 0;
  rec->u.ofs = STSH_CT_OFS;
  rec->data = 0;
  STSH_CT_OFS += sz;
  rec->prev = 0;
  rec->next = 0;
  return rec;
}


/* 4b0a:0f95 */

/* Append `sz` bytes at `data` to the stash file as a new record (`data` is kept). */
void far *stshWrite(void far *data, long sz)
{
  if (sz == 0) {
    stExit(0x58);
  }
  stshWriteFile(StshFile, data, sz);
  return stshNewRecord(sz);
}


/* 4b0a:0fd0 */

/* Append DOS file `filename` to the stash file as a new record, followed by 0xf zero bytes
   when `pad` is set. */
cte_t far *stshStoreDosFile(char far *filename, char pad)
{
  long size;
  long remaining;
  void far *buf;
  cte_t far *rec;
  unsigned n;
  int fd;

  fd = open_wait_unlock_and_disk(filename);
  if (fd < 0) {
    stExit(0x23);
  }
  size = filelength(fd);
  remaining = size;
  if (pad) {
    remaining += 0xf;
  }
  rec = stshNewRecord(remaining);
  if (remaining >= STSH_CHUNK) {
    buf = stshAlloc(STSH_CHUNK);
  } else {
    buf = stshAlloc(remaining);
  }
  while (remaining != 0) {
    if (remaining >= STSH_CHUNK) {
      n = STSH_CHUNK;
    } else {
      n = remaining;
    }
    _fmemset(buf, 0, n);
    read(fd, buf, n);
    stshWriteFile(StshFile, buf, (long)n);
    remaining -= n;
  }
  close(fd);
  stshFree(buf);
  return rec;
}


/* 4b0a:10ea */

/* Release the cached bytes of resource record `rec`. */
void stshFreeCached(cte_t far *rec)
{
  cte_t far *r;

  r = rec;
  if (r->data != 0) {
    stshFree(r->data);
    r->data = 0;
  }
}


/* 4b0a:112d */

/* Forget the cached bytes of resource record `rec` without releasing them. */
void stshForgetCached(cte_t far *rec)
{
  cte_t far *r;

  r = rec;
  r->data = 0;
}


/* 4b0a:1150 */

/* Set the season palette, load the special colours, build the three fonts from their LBM
   sheets and the four mouse cursor images. */
void init_ui_gfxes(void)
{
  void far *block;
  void far *panel;
  void far *colors;
  unsigned char palette[768];
  int i;
  unsigned seg;

  panel = stshLoadGfx(FAR_T_AS(cte_t, Lbm_nwpanel1));
  stshFreeCached(calcSeasonPalette(panel, palette));
  vgaSetPalette8bit(palette);
  stshFreeCached(FAR_T_AS(cte_t, Lbm_nwpanel1));
  colors = stshLoadGfx(REC(specialColorsOfs));
  memcpy(SpecialColors, colors, 8);
  stshFreeCached(REC(specialColorsOfs));
  block = stshAlloc(0xfa0f);
  seg = FP_SEG(alignToSeg(block));

  driver_fillRect(0, 0, 319, 199, 0, seg);
  blitLoadRleGfx((stg_t far *)REC(gamfont1Cut1Ofs), MK_FP(seg, 0));
  stshFreeCached(REC(gamfont1Cut1Ofs));
  FAR_T_AS(font_t, Font03) = stshProcessFontSub(MK_FP(seg, 0));

  driver_fillRect(0, 0, 319, 199, 0, seg);
  blitLoadRleGfx((stg_t far *)REC(davfontCut1Ofs), MK_FP(seg, 0));
  stshFreeCached(REC(davfontCut1Ofs));
  FAR_T_AS(font_t, Font02) = stshProcessFontSub(MK_FP(seg, 0));

  driver_fillRect(0, 0, 319, 199, 0, seg);
  blitLoadRleGfx((stg_t far *)REC(davfont2Cut1Ofs), MK_FP(seg, 0));
  stshFreeCached(REC(davfont2Cut1Ofs));
  FAR_T_AS(font_t, Font01) = stshProcessFontSub(MK_FP(seg, 0));
  FAR_T_AS(font_t, FontMain) = FAR_T_AS(font_t, Font01);

  for (i = 0; i < 4; i++) {
    driver_fillRect(0, 0, 17, 17, 0, seg);
    blitLoadRleGfx(FAR_T_AS(stg_t, MiceCursors[i]), MK_FP(seg, 0));
    stshFreeCached(FAR_T_AS(cte_t, MiceCursors[i]));
    video_copyScreenTile(seg, 0, 0);
    MICE_IMAGE(i) = stshAlloc(sizeof(MiceSaveAreaVar));
    memcpy(MICE_IMAGE(i), MiceSaveAreaVar, sizeof(MiceSaveAreaVar));
  }
  stshFree(block);
}


/* 4b0a:13d3 */

/* Store the MIDPAK and DIGPAK driver files in the stash (or take record stubs).  The empty
   slots of the driver tables are cleared; two DIGPAK slots reuse another driver. */
void stshLoadAudioDrivers(char grab)
{
  if (grab) {
    REC(midpakAd) = stshStoreDosFile("midpak.ad", 0);
    REC(cmidpakComOfs) = stshStoreDosFile("cmidpak.com", 1);
    SfxDrivers[0] = stshStoreDosFile("ibmsnd.com", 1);
    SfxDrivers[1] = stshStoreDosFile("sblaster.com", 1);
    SfxDrivers[2] = 0;
    SfxDrivers[3] = stshStoreDosFile("fibmbak.com", 1);
    SfxDrivers[4] = stshStoreDosFile("sbpro.com", 1);
    SfxDrivers[5] = SfxDrivers[4];
    SfxDrivers[6] = stshStoreDosFile("paudio.com", 1);
    SfxDrivers[7] = SfxDrivers[1];
    SfxDrivers[8] = stshStoreDosFile("adlib.com", 1);
    SfxDrivers[9] = stshStoreDosFile("adlibg.com", 1);
    SfxDrivers[10] = 0;
    MusDrivers[0] = 0;
    MusDrivers[1] = stshStoreDosFile("sbfm.adv", 1);
    MusDrivers[2] = 0;
    MusDrivers[3] = 0;
    MusDrivers[4] = stshStoreDosFile("sbp2fm.adv", 1);
    MusDrivers[5] = stshStoreDosFile("sbp1fm.adv", 1);
    MusDrivers[6] = stshStoreDosFile("pasfm.adv", 1);
    MusDrivers[7] = stshStoreDosFile("pasopl.adv", 1);
    MusDrivers[8] = stshStoreDosFile("adlib.adv", 1);
    MusDrivers[9] = stshStoreDosFile("adlibg.adv", 1);
    MusDrivers[10] = stshStoreDosFile("mt32mpu.adv", 1);
  } else {
    midpakAd = stshAllocStub();
    *(far_t far *)&cmidpakComOfs = stshAllocStub();
    *(far_t far *)&SfxDrivers[0] = stshAllocStub();
    *(far_t far *)&SfxDrivers[1] = stshAllocStub();
    SfxDrivers[2] = 0;
    *(far_t far *)&SfxDrivers[3] = stshAllocStub();
    *(far_t far *)&SfxDrivers[4] = stshAllocStub();
    SfxDrivers[5] = SfxDrivers[4];
    *(far_t far *)&SfxDrivers[6] = stshAllocStub();
    SfxDrivers[7] = SfxDrivers[1];
    *(far_t far *)&SfxDrivers[8] = stshAllocStub();
    *(far_t far *)&SfxDrivers[9] = stshAllocStub();
    SfxDrivers[10] = 0;
    MusDrivers[0] = 0;
    *(far_t far *)&MusDrivers[1] = stshAllocStub();
    MusDrivers[2] = 0;
    MusDrivers[3] = 0;
    *(far_t far *)&MusDrivers[4] = stshAllocStub();
    *(far_t far *)&MusDrivers[5] = stshAllocStub();
    *(far_t far *)&MusDrivers[6] = stshAllocStub();
    *(far_t far *)&MusDrivers[7] = stshAllocStub();
    *(far_t far *)&MusDrivers[8] = stshAllocStub();
    *(far_t far *)&MusDrivers[9] = stshAllocStub();
    *(far_t far *)&MusDrivers[10] = stshAllocStub();
  }
}


/* 4b0a:1820 */

/* Cut the building graphics of type `index` (three rows of three 100x65 cells, bottom row
   first) from LBM `file_normal`, and those of its ruin from LBM `file_ruin` (if not 0), and
   store them. */
#define BLD_CELL(table, row, col, x, y) \
  table[index + (row)][col] = stshStoreFile(stshRleType2(FAR_T_AS(unsigned char, lbm->aptr), \
                                                         x, y, (x) + 99, (y) + 64, 0x1a, -1))

void grabBldLbm(int file_normal, int file_ruin, int index)
{
  stg_tmp_t far *lbm;

  lbm = grabLbmTR(file_normal);
  BLD_CELL(BLD_NORMAL, 0, 0, 0, 0x82);
  BLD_CELL(BLD_NORMAL, 0, 1, 0x64, 0x82);
  BLD_CELL(BLD_NORMAL, 0, 2, 0xc8, 0x82);
  BLD_CELL(BLD_NORMAL, 1, 0, 0, 0x41);
  BLD_CELL(BLD_NORMAL, 1, 1, 0x64, 0x41);
  BLD_CELL(BLD_NORMAL, 1, 2, 0xc8, 0x41);
  BLD_CELL(BLD_NORMAL, 2, 0, 0, 0);
  BLD_CELL(BLD_NORMAL, 2, 1, 0x64, 0);
  BLD_CELL(BLD_NORMAL, 2, 2, 0xc8, 0);
  stgFreeTmp(lbm);
  if (!file_ruin) {
    return;
  }
  lbm = grabLbmTR(file_ruin);
  BLD_CELL(BLD_RUIN, 0, 0, 0, 0x82);
  BLD_CELL(BLD_RUIN, 0, 1, 0x64, 0x82);
  BLD_CELL(BLD_RUIN, 0, 2, 0xc8, 0x82);
  BLD_CELL(BLD_RUIN, 1, 0, 0, 0x41);
  BLD_CELL(BLD_RUIN, 1, 1, 0x64, 0x41);
  BLD_CELL(BLD_RUIN, 1, 2, 0xc8, 0x41);
  BLD_CELL(BLD_RUIN, 2, 0, 0, 0);
  BLD_CELL(BLD_RUIN, 2, 1, 0x64, 0);
  BLD_CELL(BLD_RUIN, 2, 2, 0xc8, 0);
  stgFreeTmp(lbm);
}
