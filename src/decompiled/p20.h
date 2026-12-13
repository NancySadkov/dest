/* Prototypes of ovc20_stash. */
#ifndef P20_H
#define P20_H
void __cdecl16far stshUniqueColorsRemap(stg_tmp_t *gfx,uint16_t arg2);
void __cdecl16far ovc20_textLenLoc(void);
stg_tmp_t * __cdecl16far grabLbmTR(int16_t file_id);
void __cdecl16far stgFreeTmp(stg_tmp_t *tg,uint16_t arg2);
void __cdecl16far stubyBufSrcToDst(int src,int dst,uint16_t arg3);
void __cdecl16far stshStubifyFromSrc(int src,int dst,uint16_t arg3);
void __cdecl16far StubifyCopy1to0_alt(int index);
void __cdecl16far stshStubifyCopy1to0(int index);
void __cdecl16far stshWriteFile(int fhandle,far_t buf,DW sz,uint16_t arg4,uint16_t arg5);
void __cdecl16far stshReadFile(int handle,far_t dst,DW nbytes,uint16_t arg4);
spr_t * __cdecl16far stshSpriteStub(anm_t *anms,uint16_t nanims);
undefined1 * __cdecl16far ovc20_allocBlock(far_t buf,DW sz);
cte_t * __cdecl16far stshStoreFile(uint8_t *data,uint16_t arg2);
uint16_t __cdecl16far stshDecVocSampleRate(uint8_t encfreq);
void __cdecl16far stshInitAudioAssets(char grab);
long * __cdecl16far stshAlloc_2(long *__return_storage_ptr__,DW sz);
uint32_t * __cdecl16far stshWrite(uint32_t *__return_storage_ptr__,uint8_t *data,long sz,uint16_t arg4);
far_t * __cdecl16far stshStoreFile_2(far_t *__return_storage_ptr__,char *filename,uint16_t flag);
void __cdecl16far init_special_graphics(char *gfxBlock);
void __cdecl16far ovc20_compute1(char *gfxBlock,uint16_t arg2);
void __cdecl16far init_ui_gfxes(void);
void __cdecl16far stshLoadAudioDrivers(bool grab);
void __cdecl16far grabBldLbm(int16_t file_normal,int16_t file_ruin,uint16_t index,uint16_t arg4,uint16_t arg5);
#endif
