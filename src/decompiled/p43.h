/* Prototypes of ovc43_fli. */
#ifndef P43_H
#define P43_H
struct fli_frame_t;
void fli_decodeFrame(struct fli_frame_t far *frame, unsigned char far *data,
                     unsigned char far *palette);
void fli_readFrame(unsigned char far *palette, int16_t fd, unsigned char far *buf);
unsigned char fli_play(int16_t fd, unsigned char far *palette, unsigned char delay);
unsigned char ovc43_playArchiveFli(cte_t far *rec, unsigned char far *palette, unsigned char delay);
unsigned char ovc43_playFli(int16_t fileId, unsigned char far *palette);
#endif
