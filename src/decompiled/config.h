/* Prototypes of config. */
#ifndef CONFIG_H
#define CONFIG_H
int16_t creat_wait_unlock(char far *filename);
int16_t file_open_rdonly(char far *filename);
char file_exists(char far *filename);
unsigned char write_game_cfg(char sfx, char mus, char irq);
char read_cfg(int16_t handle);
char is_printable(char far *name, int16_t key);
void input_folder_name(char far *result);
char init_strong_sav(void);
void init_base(void);
void init_check_mem(void);
#endif
