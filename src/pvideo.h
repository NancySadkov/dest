/* Prototypes of video. */
#ifndef PVIDEO_H
#define PVIDEO_H
unsigned char video_pointInButton(int16_t x, int16_t y);
int16_t video_findAgentAt(int16_t x, int16_t y);
unsigned char video_toolbarHit(void);
void video_copyScreenTile(uint16_t seg, int16_t x, int16_t y);
void miceBlitAtSeg(uint16_t seg, unsigned char far *image, int16_t x, int16_t y);
void videoMiceEvent(int16_t x, int16_t y, unsigned char mask);
#endif
