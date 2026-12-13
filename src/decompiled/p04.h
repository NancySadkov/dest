/* Prototypes of ovc04_lbm. */
#ifndef P04_H
#define P04_H
void far *alignToSeg(void far *p);
void lbm_decode_body(unsigned char isIlbm, unsigned char compression, unsigned char nplanes,
                     unsigned char masking, char huge *body, stg_tmp_t far *dst, int x, int y,
                     unsigned w, unsigned h);
stg_tmp_t far *grabLbm(int file_id, int x, int y);
#endif
