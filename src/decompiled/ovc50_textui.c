/*
 * ovc50_textui.c - recovered from STRONG.EXE
 * memory block: OVC50_textui.c
 * range: 8adb:0000 - 8adb:017f
 * functions: 3
 */
#include "recovered.h"


/* 8adb:0000 */

/* [R4] calls ovr_blitText */

void __cdecl16far ovc50_blitWrappedText(char *text,uint16_t widths)

{
  uint blitRes;             /* ovr_blitText's byte count */
  size_t textLen;           /* strlen of the remaining text */
  char *textPtr;            /* the text, advanced by each blit */
  
  TextBlitY = 0xc;
  while( true ) {
    TextBlitX = 0x13;
    if (199 < TextBlitY + 9) {
      TextBlitX = 0x13;
      return;
    }
    blitRes = blitText(textPtr,(byte *)CONCAT22(Font03.ofs,(char *)text),Font03.seg,0xd7
                        );
    textLen = strlen((char *)CONCAT22((char *)text,textPtr));
    if (textLen <= blitRes) break;
    textPtr = textPtr + blitRes;
    TextBlitY = TextBlitY + 0xb;
  }
  return;
}



/* 8adb:0083 */

/* [R4] calls ovr_stshLoadGfx */

void __cdecl16far ovc50_loadTextGfx(byte gfxIndex)

{
  int gfxField;
  uint32_t gfxPtr;
  far_t handle;
  stg_tmp_t *widths;
  char *textPtr;            /* the text handed to the blit */
  uint16_t siArg;           /* the value the image leaves in SI */
  
  textPtr = (char *)0x26510;
  handle.seg = *(uint16_t *)((uint)gfxIndex * 4 + -0x6c6e);
  handle.ofs = *(uint16_t *)((uint)gfxIndex * 4 + -0x6c70);
  widths = stshLoadGfx(handle);
  gfxPtr = *(uint32_t *)((uint)gfxIndex * 4 + -0x6c70);
  gfxField = *(int *)((int)gfxPtr + 5);
  if (gfxField != 0) {
    widths->cmap[gfxField + -1] = 0x0;
    ovc50_blitWrappedText((char *)CONCAT22(siArg,textPtr),(uint16_t)widths);
  }
  return;
}



/* 8adb:00f1 */

/* [R4] calls ovr_uiInputText */

void __cdecl16far ovc50_runTextUi(void)

{
  far_t dst;
  char *inputResult;
  far_t entries;
  uint8_t tabPtrs;
  byte pageIdx;
  char done;
  char keyChar;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)&tabPtrs;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)(_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241084a8))).ofs, (36));
  pageIdx = 0;
  do {
    manage_openTalkWindow();
    ovc50_loadTextGfx(pageIdx);
    entries.seg = _SS;
    entries.ofs = (uint16_t)&tabPtrs;
    inputResult = uiInputText(entries,9,far_from_u32((uint32_t)(0x0)),0x0,0);
    keyChar = (char)inputResult;
    if ((keyChar == '\t') || (keyChar == '\0')) {
      done = '\x01';
    }
    else {
      done = '\0';
      pageIdx = keyChar - 1;
    }
  } while (done == '\0');
  return;
}


