/* Prototypes of ovc11_audio. */
#ifndef P11_H
#define P11_H
void audio_scheduleAmbient(void);
char fmFreeAudio(char force);
void stop_audio(void);
unsigned char audio_isPlaying(void);
unsigned char audio_isMusicPlaying(void);
void play_sfxU(unsigned char id, int16_t mode, uint16_t pan);
void play_sfx(unsigned char id, int16_t mode);
void audio_playMusic(unsigned char track, int16_t mode);
void far *audio_alignBufferSeg(void far *image, int32_t size);
void audio_parseHexDigit(void far *driver, char ch);
void sfxInit(void);
void musInit(void);
int16_t audio_panFromX(int16_t far *x);
#endif
