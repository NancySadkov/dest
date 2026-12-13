/* Prototypes of ovc11_audio. */
#ifndef P11_H
#define P11_H
void audio_scheduleAmbient(void);
char fmFreeAudio(char force);
void stop_audio(void);
unsigned char audio_isPlaying(void);
unsigned char audio_isMusicPlaying(void);
void play_sfxU(unsigned char id, int mode, unsigned pan);
void play_sfx(unsigned char id, int mode);
void audio_playMusic(unsigned char track, int mode);
void far *audio_alignBufferSeg(void far *image, long size);
void audio_parseHexDigit(void far *driver, char ch);
void sfxInit(void);
void musInit(void);
int audio_panFromX(int far *x);
#endif
