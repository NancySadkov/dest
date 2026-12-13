/* Prototypes of video. */
#ifndef PVIDEO_H
#define PVIDEO_H
unsigned char video_pointInButton(int x, int y);
int video_findAgentAt(int x, int y);
unsigned char video_toolbarHit(void);
void video_copyScreenTile(unsigned seg, int x, int y);
void miceBlitAtSeg(unsigned seg, unsigned char far *image, int x, int y);
void videoMiceEvent(int x, int y, unsigned char mask);
#endif
