/* Ghidra intrinsic implementations (generated). */
#include "recovered.h"
/* far_from_u32 packs {offset,segment}: segment is the high word, the
   same layout MK_FP(seg,ofs) produces. */
far_t far_from_u32(uint32_t v)
{
  far_t r;
  r.ofs = (uint16_t)v;
  r.seg = (uint16_t)(v >> 16);
  return r;
}

unsigned long far_to_u32(far_t v)
{
  return ((unsigned long)v.seg << 16) | v.ofs;
}
