/* Prototypes of the game helpers in the original 1000_TEXT (gameasm.asm, rtc.c). */
#ifndef PUTIL_H
#define PUTIL_H
long *LXMUL_at_(long *retStorage, long a, long b);
long *LXLSH_at_(long *retStorage, long i, byte s);
long *LXRSH_at_(long *retStorage, long n, uint8_t cx);
far_t PADD_at_(far_t padBase, far_t padOfs);
/* gameasm.asm - the original's hand-written helpers at 1000:0264..1000:0802 */
int  audio_init(unsigned driverSeg);
void audio_done(unsigned driverSeg);
unsigned long xms_init(void);
void xms_copyFromBlock(void far *dst, long src, unsigned long count);
void xms_copyToBlock(long dst, void far *src, unsigned long count);
void xmsFree(void);
void stshInit_scan(unsigned long size);
unsigned long ems_init(void);
unsigned long ems_init2(void);
void ems_memmove1(void far *dst, long src, unsigned long count);
void ems_memmove2(long dst, void far *src, unsigned long count);
void emsFree(void);
void ems_realloc(unsigned long size);
unsigned char rand8(void);
void srand8(unsigned long seed);
void ioErrorHndlrInstall(void);
unsigned ioErrorHndlrUninstall(void);
#endif
