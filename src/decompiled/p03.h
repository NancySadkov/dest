/* Prototypes of ovc03_font. */
#ifndef P03_H
#define P03_H
void stshCopyFontChar(char far *src, char far *dst, unsigned width, int height);
font_t far *stshProcessFontSub(unsigned char far *sheet);
font_t far *stshProcessFont(int file_id);
void blitLetter(unsigned char ch, font_t far *font, unsigned char colour);
unsigned char fontChWidth(font_t far *font, unsigned char ch);
unsigned blitText(unsigned char far *text, font_t far *font, unsigned right, unsigned char colour);
unsigned blitLabel(unsigned char far *text, font_t far *font, unsigned right, unsigned char colour);
unsigned font_textWidth(unsigned char far *text, font_t far *font);
unsigned char inputUpdate(unsigned long delay);
char font_waitMessage(unsigned char delay);
void drawTextAt(char far *text, unsigned dstSeg);
void drawAnimTextAt(char far *text, unsigned dstSeg);
void say(char far *msg);
void resetTextBlitCycle(void);
void uiNotify(char far *msg, unsigned dstSeg);
#endif
