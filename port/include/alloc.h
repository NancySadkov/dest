/* <alloc.h> for the SDL3 port: the far heap is carved out of the DOS memory arena (dos.h), so
   its blocks have segments like the original's. */
#ifndef PORT_ALLOC_H
#define PORT_ALLOC_H
#include <stdlib.h>
void *farmalloc(unsigned long n);
void *farcalloc(unsigned long n, unsigned long size);
void *farrealloc(void *p, unsigned long n);
void farfree(void *p);
unsigned long farcoreleft(void);
unsigned long coreleft(void);
#endif
