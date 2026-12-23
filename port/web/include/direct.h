/* The browser build (port/build_web.py): MSVC's <direct.h> is the POSIX directory API. */
#ifndef PORT_WEB_DIRECT_H
#define PORT_WEB_DIRECT_H
#include <unistd.h>
#include <sys/stat.h>
#ifndef PORT_GAME
#define _mkdir(p) mkdir((p), 0777)
#define _stat stat
#define _S_IFDIR S_IFDIR
#include <stdlib.h>
#define _fullpath(out, path, n) realpath((path), (out))
#endif
#endif
