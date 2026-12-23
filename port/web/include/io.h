/* The browser build (port/build_web.py): MSVC's <io.h> is the POSIX file API.  The platform layer
   (port/src) calls it by its MSVC names; the game's own calls are routed by port_pre.h. */
#ifndef PORT_WEB_IO_H
#define PORT_WEB_IO_H
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifndef PORT_GAME
#define _open open
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _unlink unlink
#define _set_fmode(m) ((void)0)
#define _O_BINARY 0
#define _O_TEXT 0
#define _O_CREAT O_CREAT
#define _O_TRUNC O_TRUNC
#define _O_RDWR O_RDWR
#define _S_IREAD S_IRUSR
#define _S_IWRITE S_IWUSR
#endif
#endif
