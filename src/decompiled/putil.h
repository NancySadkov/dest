/* Prototypes of the game helpers in the original 1000_TEXT (gameasm.asm, rtc.c). */
#ifndef PUTIL_H
#define PUTIL_H
int32_t *LXMUL_at_(int32_t *retStorage, int32_t a, int32_t b);
int32_t *LXLSH_at_(int32_t *retStorage, int32_t i, byte s);
int32_t *LXRSH_at_(int32_t *retStorage, int32_t n, uint8_t cx);
far_t PADD_at_(far_t padBase, far_t padOfs);
/* gameasm.asm - the original's hand-written helpers at 1000:0264..1000:0802 */
int16_t  audio_init(uint16_t driverSeg);
void audio_done(uint16_t driverSeg);
uint32_t xms_init(void);
void xms_copyFromBlock(void far *dst, int32_t src, uint32_t count);
void xms_copyToBlock(int32_t dst, void far *src, uint32_t count);
void xmsFree(void);
void stshInit_scan(uint32_t size);
uint32_t ems_init(void);
uint32_t ems_initKeepBx(void);
void ems_read(void far *dst, int32_t src, uint32_t count);
void ems_write(int32_t dst, void far *src, uint32_t count);
void emsFree(void);
void ems_realloc(uint32_t size);
unsigned char rand8(void);
void srand8(uint32_t seed);
void ioErrorHndlrInstall(void);
uint16_t ioErrorHndlrUninstall(void);
#endif
