/* Prototypes of ovc04_lbm. */
#ifndef P04_H
#define P04_H
void far *alignToSeg(void far *p);
void lbm_decode_body(unsigned char isIlbm, unsigned char compression, unsigned char nplanes,
                     unsigned char masking, char huge *body, stg_tmp_t far *dst, int16_t x, int16_t y,
                     uint16_t w, uint16_t h);
stg_tmp_t far *grabLbm(int16_t file_id, int16_t x, int16_t y);
#endif
