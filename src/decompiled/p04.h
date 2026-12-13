/* Prototypes of ovc04_lbm. */
#ifndef P04_H
#define P04_H
uint16_t __cdecl16far alignToSeg(far_t ptr);
uint16_t __cdecl16far sub_OVC04_0001();
void __cdecl16far lbm_decode_body(lbm_type_t format,int8_t encoding,uint8_t nplanes,uint8_t mask,far_t src,stg_tmp_t *dst,int16_t sx,int16_t sy,int16_t w,int16_t h);
stg_tmp_t far * __cdecl16far grabLbm(int16_t file_id,int16_t x,int16_t y);
#endif
