/* Prototypes of mouse (implemented in assembly: mouseasm.asm). */
#ifndef PMOUSE_H
#define PMOUSE_H
void far miceHandler(void);             /* INT 33h event handler, not callable from C */
int16_t far miceInitDriver(void);           /* 0 = mouse ready, 1 = no driver */
void far blitTillAlpha(unsigned char far *dst, unsigned char far *src, uint16_t size);
#endif
