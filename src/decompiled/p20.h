/* Prototypes of ovc20_stash. */
#ifndef P20_H
#define P20_H
void stshUniqueColorsRemap(stg_tmp_t far *gfx);
void stshDumpCacheLists(void);
stg_tmp_t far *grabLbmTR(int file_id);
void stgFreeTmp(stg_tmp_t far *tg);
void bldGfxCopy3Rows(int src, int dst);
void bldGfxCopyRow(int src, int dst);
void bldGfxSpreadRow(int index);
void bldGfxSpread3Rows(int index);
void stshWriteFile(int fd, char far *buf, long sz);
void stshReadFile(int fd, char far *buf, long sz);
spr_t far *stshSpriteStub(anm_t far *anms, unsigned nanims);
cte_t far *stshStoreBlock(void far *buf, long sz);
void far *stshStoreFile(void far *data);
unsigned stshDecVocSampleRate(unsigned char encfreq);
void stshInitAudioAssets(char grab);
cte_t far *stshNewRecord(long sz);
void far *stshWrite(void far *data, long sz);
cte_t far *stshStoreDosFile(char far *filename, char pad);
void stshFreeCached(cte_t far *rec);
void stshForgetCached(cte_t far *rec);
void init_ui_gfxes(void);
void stshLoadAudioDrivers(char grab);
void grabBldLbm(int file_normal, int file_ruin, int index);
#endif
