/* Prototypes of mouse. */
#ifndef PMOUSE_H
#define PMOUSE_H
void __cdecl16far miceHandler(uint16_t mask,uint16_t buttons,uint16_t x,uint16_t y,uint16_t dx,uint16_t dy);
bool __cdecl16far miceInitDriver(void);
void __cdecl16far blitTillAlpha(far_t dst,far_t src,uint16_t size);
#endif
