/* The browser build's stand-ins for port/src/port_harness.c: the state harness drives the Windows
   build (a monitor on stdin/stdout, routine-entry hooks through MSVC's /Gh, Win32 debugging), so
   in the browser it is never on and its hooks do nothing. */
#include <stdint.h>
#include "port.h"

int port_harness_on;

void port_harness_init(const char *scenario, const char *outdir)
{
  (void)scenario; (void)outdir;
}

void port_harness_poll(void)
{
}

void port_harness_on_srand8(uint32_t *seed)
{
  (void)seed;
}

void port_harness_io(const char *op, int al, int bx, uint32_t cxdx, const char *name)
{
  (void)op; (void)al; (void)bx; (void)cxdx; (void)name;
}

void port_harness_finish(const char *status)
{
  (void)status;
}
