/* Prototypes of video. */
#ifndef PVIDEO_H
#define PVIDEO_H
uint16_t __cdecl16far video_pointInButton(int x,int y);
int __cdecl16far video_findAgentAt(int x,int y);
uint8_t __cdecl16far video_toolbarHit(void);
void __cdecl16far video_copyScreenTile(uint16_t srcSeg,int x,int y);
void __cdecl16far miceBlitAtSeg(uint16_t dst_seg,far_t src,int16_t dst_x,int16_t dst_y);
void __cdecl16far videoMiceEvent(uint16_t x,uint16_t y,uint16_t mask);
#endif
