/* Prototypes of ovc31_config. */
#ifndef P31_H
#define P31_H
int creat_wait_unlock(char far *filename);
int file_open_rdonly(char far *filename);
char file_exists(char far *filename);
unsigned char write_game_cfg(char sfx, char mus, char irq);
char read_cfg(int handle);
char is_printable(char far *name, int key);
void input_folder_name(char far *result);
char init_strong_sav(void);
void init_base(void);
void init_check_mem(void);
#endif
