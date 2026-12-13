/* Prototypes of ovc32_heap. */
#ifndef P32_H
#define P32_H
char heapIsBadPtr(void far *block);
void heapMemmove(char far *dst, char far *src, unsigned long count);
void heapInit(void);
unsigned heapValidate(unsigned entry);
void heapFreeSub(unsigned entry);
void far *heapAlloc(long nbytes);
void far *heapRealloc(void far *block, long nbytes);
void far *heapMalloc(long nbytes);
void heapValidateAll(void);
void heapFree(void far *block);
#endif
