/* Prototypes of ovc19_save. */
#ifndef P19_H
#define P19_H
unsigned char save_readBlock(int16_t handle, void far *buf, uint16_t count);
void save_rebuildAfterLoad(void);
unsigned char stLoad(int16_t handle);
unsigned char save_loadGameFile(unsigned char slot);
unsigned char save_loadArchiveGame(void);
unsigned char save_writeBlock(int16_t handle, void far *buf, uint16_t count);
unsigned char stSave(unsigned char slot);
void save_deleteGameFile(unsigned char slot);
#endif
