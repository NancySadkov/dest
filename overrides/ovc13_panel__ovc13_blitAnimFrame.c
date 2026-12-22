void __cdecl16far minimap_blitAnimFrame(void)

{
  far_t gfx;
  
  if (GMenuFlag == '\0') {
    blitFrameTickHi = *(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
    blitFrameTickLo = *(uint16_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs)   /* hand fix: the offset half is the address, not the far_t far */;
    if (5 < BlitFrame) {
      BlitFrame = 0;
    }
    gfx.seg = ((uint16_t *)&blitFrameSeg)[(uint)BlitFrame * 2];
    gfx.ofs = ((uint16_t *)&blitFrameOfs)[(uint)BlitFrame * 2];
    ovr_blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000db93)));
    BlitFrame = BlitFrame + 1;
  }
  return;
}
