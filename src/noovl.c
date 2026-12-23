/*
 * noovl.c - build glue for the ordinary (non-overlay) link.
 *
 * init_game starts the VROOMM overlay manager's EMS and extended-memory swap areas. Those
 * routines live in OVERLAY.LIB, which only the overlay link (WITH_OVERLAY) uses. In the
 * ordinary link there are no overlays to swap, so both are no-ops that report success.
 * link_standalone.py leaves this object out of the overlay link.
 */
#include <dos.h>

int cdecl far _OvrInitEms(unsigned emsHandle, unsigned emsFirst, unsigned emsPages)
{
  return 0;
}

int cdecl far _OvrInitExt(unsigned long extStart, unsigned long extLength)
{
  return 0;
}
