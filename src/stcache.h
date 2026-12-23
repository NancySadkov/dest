/* Prototypes of stcache. */
#ifndef STCACHE_H
#define STCACHE_H
void stshUniqueColorsRemap(stg_tmp_t far *gfx);
void stshDumpCacheLists(void);
stg_tmp_t far *grabLbmTR(int16_t file_id);
void stgFreeTmp(stg_tmp_t far *tg);
void bldGfxCopy3Rows(int16_t src, int16_t dst);
void bldGfxCopyRow(int16_t src, int16_t dst);
void bldGfxSpreadRow(int16_t index);
void bldGfxSpread3Rows(int16_t index);
void stshWriteFile(int16_t fd, char far *buf, int32_t sz);
void stshReadFile(int16_t fd, char far *buf, int32_t sz);
spr_t far *stshSpriteStub(anm_t far *anms, uint16_t nanims);
cte_t far *stshStoreBlock(void far *buf, int32_t sz);
void far *stshStoreFile(void far *data);
uint16_t stshDecVocSampleRate(unsigned char encfreq);
void stshInitAudioAssets(char grab);
cte_t far *stshNewRecord(int32_t sz);
void far *stshWrite(void far *data, int32_t sz);
cte_t far *stshStoreDosFile(char far *filename, char pad);
void stshFreeCached(cte_t far *rec);
void stshForgetCached(cte_t far *rec);
void init_ui_gfxes(void);
void stshLoadAudioDrivers(char grab);
void grabBldLbm(int16_t file_normal, int16_t file_ruin, int16_t index);
#endif
