/* Prototypes of ovc03_font. */
#ifndef P03_H
#define P03_H
void stshCopyFontChar(char far *src, char far *dst, uint16_t width, int16_t height);
font_t far *stshProcessFontSub(unsigned char far *sheet);
font_t far *stshProcessFont(int16_t file_id);
void blitLetter(unsigned char ch, font_t far *font, unsigned char colour);
unsigned char fontChWidth(font_t far *font, unsigned char ch);
uint16_t blitText(unsigned char far *text, font_t far *font, uint16_t right, unsigned char colour);
uint16_t blitLabel(unsigned char far *text, font_t far *font, uint16_t right, unsigned char colour);
uint16_t font_textWidth(unsigned char far *text, font_t far *font);
unsigned char inputUpdate(uint32_t delay);
char font_waitMessage(unsigned char delay);
void drawTextAt(char far *text, uint16_t dstSeg);
void drawAnimTextAt(char far *text, uint16_t dstSeg);
void say(char far *msg);
void resetTextBlitCycle(void);
void uiNotify(char far *msg, uint16_t dstSeg);
#endif
