/* <mem.h> for the SDL3 port: the far forms are the plain ones. */
#ifndef PORT_MEM_H
#define PORT_MEM_H
#include <string.h>
#include <memory.h>
#define _fmemcpy memcpy
#define _fmemmove memmove
#define _fmemset memset
#define _fmemcmp memcmp
#define _fmemchr memchr
#define _fstrcpy strcpy
#define _fstrncpy strncpy
#define _fstrcat strcat
#define _fstrcmp strcmp
#define _fstrlen strlen
#define _fstrchr strchr
#define _fstricmp _stricmp
#define movmem(src, dst, n) memmove((dst), (src), (n))
#define setmem(dst, n, v) memset((dst), (v), (n))
void movedata(unsigned srcseg, unsigned srcoff, unsigned dstseg, unsigned dstoff, unsigned n);
#endif
