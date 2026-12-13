/* Prototypes of ovc32_heap. */
#ifndef P32_H
#define P32_H
bool __cdecl16far heapIsBadPtr(far_t ptr);
void __cdecl16far heapMemmove(uint8_t *dstOfs,uint16_t dstSeg,uint8_t *srcOfs,uint16_t srcSeg,uint countLo,int countHi);
void __cdecl16far heapInit(void);
uint16_t __cdecl16far heapValidate(int entry);
void __cdecl16far heapFreeSub(uint16_t entry);
void far *heapAlloc(unsigned long nbytes);
void far *heapRealloc(void far *block, unsigned long nbytes);
void far *heapMalloc(unsigned long nbytes);
void __cdecl16far heapValidateAll(void);
void heapFree(void far *block);
#endif
