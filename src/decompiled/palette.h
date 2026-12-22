/* Prototypes of palette. */
#ifndef PALETTE_H
#define PALETTE_H
void palette_drawLabelRow(char far *text, char far *altText, unsigned char row, unsigned char colour);
void palette_fadePaletteToBlack(unsigned char far *palette);
void setSeasonPalette(unsigned char far *palette);
unsigned char far *palette_loadBackdropPalette(unsigned char backdrop);
void palette_loadSeasonPalette(char fadeIn);
void palette_drawBackdrop(unsigned char backdrop, int16_t scroll, brect_t far *rect);
void palette_flushInput(void);
unsigned char palette_showBackdropScreen(char backdrop, char far *name, char far *detail, unsigned char format);
#endif
