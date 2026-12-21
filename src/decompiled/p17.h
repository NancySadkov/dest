/* Prototypes of ovc17_stash. */
#ifndef P17_H
#define P17_H
int16_t stshOpen(int16_t file_id);
void stshClose(int16_t file_id);
uint32_t stshRead(int16_t file_id, void far *buf, uint32_t count);
void stshInit(void);
void stshSeek(int16_t file_id, int32_t ofs);
int32_t stshTell(int16_t file_id);
void stshFree(void far *block);
void far *stshAlloc(uint32_t nbytes);
void far *stshRealloc(void far *block, uint32_t nbytes);
void far *fmMalloc(uint32_t nbytes);
char far *fmVsprintf(char *fmt, ...);
char *stsprintf(char *dst, char *fmt, ...);
void clean_ring_buffer(void);
void initStshTables(void);
int32_t stshFilesize(int16_t file_id);
unsigned char randBelow(int16_t n);
int16_t creat_wait_unlock_and_disk(char *filename);
int16_t open_wait_unlock_and_disk(char *filename);
void fmReadIntoHimem(char *filename, int32_t skip, char useEms, uint32_t limit);
void far *stshLoadGfx(cte_t far *rec);
void far *stash_loadFromStrongDat(cte_t far *rec);
void far *stash_copyPalette(cte_t far *rec, unsigned char index);
void fmRewindHeapPtr(void);
unsigned char fmMallocRecover(void);
void fmFree(void);
unsigned char fmOutOfMemory(int32_t nbytes);
#endif
