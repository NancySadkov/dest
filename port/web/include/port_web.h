/* Forced ahead of every source of the browser build (port/build_web.py): the MSVC library
   names the sources use that Emscripten's library spells the POSIX way. */
#ifndef PORT_WEB_H
#define PORT_WEB_H
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif
