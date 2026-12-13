/* Prototypes of ovc11_audio. */
#ifndef P11_H
#define P11_H
void __cdecl16far audio_scheduleAmbient(void);
char fmFreeAudio(char force);
void __cdecl16far stop_audio(void);
uint __cdecl16far audio_isPlaying(void);
uint __cdecl16far ovr_midGetSequenceStatus_entry(void);
void __cdecl16far play_sfxU(byte fid,int type,uint16_t unk,uint16_t arg4,uint16_t arg5);
void __cdecl16far play_sfx(int16_t track,int16_t type,uint16_t arg3);
void __cdecl16far audio_textMidiError(byte track,int status);
uint16_t __cdecl16far audio_alignBufferSeg(uint8_t *ofs,uint16_t seg,int size);
void __cdecl16far audio_parseHexDigit(char *driverData,char ch);
void __cdecl16far sfxInit(void);
void __cdecl16far musInit(void);
int __cdecl16far audio_panFromX(agnt_t far *agnt,uint16_t arg2);
#endif
