/* Prototypes of heap. */
#ifndef HEAP_H
#define HEAP_H
char heapIsBadPtr(void far *block);
void heapMemmove(char far *dst, char far *src, uint32_t count);
void heapInit(void);
uint16_t heapValidate(uint16_t entry);
void heapFreeSub(uint16_t entry);
void far *heapAlloc(int32_t nbytes);
void far *heapRealloc(void far *block, int32_t nbytes);
void far *heapMalloc(int32_t nbytes);
void heapValidateAll(void);
void heapFree(void far *block);
#endif
