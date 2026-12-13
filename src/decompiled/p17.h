/* Prototypes of ovc17_stash. */
#ifndef P17_H
#define P17_H
int stshOpen(int file_id);
void stshClose(int file_id);
unsigned long stshRead(int file_id, void far *buf, unsigned long count);
void stshInit(void);
void stshSeek(int file_id, long ofs);
long stshTell(int file_id);
void stshFree(void far *block);
void far *stshAlloc(unsigned long nbytes);
void far *stshRealloc(void far *block, unsigned long nbytes);
void far *fmMalloc(unsigned long nbytes);
char far *fmVsprintf(char *fmt, ...);
char *stsprintf(char *dst, char *fmt, ...);
void clean_ring_buffer(void);
void initStshTables(void);
long stshFilesize(int file_id);
unsigned char randBelow(int n);
int creat_wait_unlock_and_disk(char *filename);
int open_wait_unlock_and_disk(char *filename);
void fmReadIntoHimem(char *filename, long skip, char useEms, unsigned long limit);
void far *stshLoadGfx(cte_t far *rec);
void far *stash_loadFromStrongDat(cte_t far *rec);
void far *stash_copyPalette(cte_t far *rec, unsigned char index);
void fmRewindHeapPtr(void);
unsigned char fmMallocRecover(void);
void fmFree(void);
unsigned char fmOutOfMemory(long nbytes);
#endif
