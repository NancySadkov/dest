/* Prototypes of ovc19_save. */
#ifndef P19_H
#define P19_H
int __cdecl16far save_readBlock(int handle,void *buf,uint16_t bufSeg,uint count);
void __cdecl16far save_rebuildAfterLoad(void);
uint __cdecl16far stLoad(int handle);
undefined1 __cdecl16far save_loadGameFile(void);
undefined1 __cdecl16far save_loadArchiveGame(void);
int __cdecl16far save_writeBlock(int handle,void *buf,uint16_t bufSeg,uint16_t count);
int __cdecl16far stSave(byte slot);
void __cdecl16far save_deleteGameFile(void);
#endif
