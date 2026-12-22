/* Prototypes of palette. */
#ifndef PALETTE_H
#define PALETTE_H
void ovc40_drawLabelRow(char far *text, char far *altText, unsigned char row, unsigned char colour);
void ovc40_fadePaletteToBlack(unsigned char far *palette);
void setSeasonPalette(unsigned char far *palette);
unsigned char far *ovc40_loadBackdropPalette(unsigned char backdrop);
void ovc40_loadSeasonPalette(char fadeIn);
void ovc40_drawBackdrop(unsigned char backdrop, int16_t scroll, brect_t far *rect);
void ovc40_flushInput(void);
unsigned char ovc40_showBackdropScreen(char backdrop, char far *name, char far *detail, unsigned char format);
#endif
