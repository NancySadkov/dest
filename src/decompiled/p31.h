/* Prototypes of ovc31_config. */
#ifndef P31_H
#define P31_H
int __cdecl16far creat_wait_unlock(char *filename);
int __cdecl16far file_open_rdonly(char *filename);
bool __cdecl16far ovc31_fileExists(char *filename);
bool __cdecl16far write_game_cfg(char sfx,char mus,char irq);
char __cdecl16far read_cfg(int handle);
byte __cdecl16far is_printable(char *buf,char c);
void __cdecl16far input_folder_name(char *result);
byte __cdecl16far init_strong_sav(void);
void __cdecl16far init_base(void);
void __cdecl16far init_check_mem(void);
#endif
