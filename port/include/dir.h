/* <dir.h> for the SDL3 port. */
#ifndef PORT_DIR_H
#define PORT_DIR_H
#include <direct.h>
#define MAXPATH 80
#define MAXDRIVE 3
#define MAXDIR 66
#define MAXFILE 9
#define MAXEXT 5
#define FA_RDONLY 0x01
#define FA_HIDDEN 0x02
#define FA_SYSTEM 0x04
#define FA_LABEL 0x08
#define FA_DIREC 0x10
#define FA_ARCH 0x20
#pragma pack(push, 1)
struct ffblk {
  char ff_reserved[21];
  char ff_attrib;
  unsigned short ff_ftime;
  unsigned short ff_fdate;
  long ff_fsize;
  char ff_name[13];
};
#pragma pack(pop)
int findfirst(const char *path, struct ffblk *f, int attrib);
int findnext(struct ffblk *f);
int getdisk(void);
int setdisk(int drive);
int getcurdir(int drive, char *dir);
#endif
