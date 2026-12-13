/* Strings the original DGROUP carries and the rebuilt image was missing
   (diff_dgroup --why reported them as absent).  Recovered from
   audit/dgroup_2410.bin.  Packed into one blob with an offset table, like
   s_txtFileNames, so the section-5 "char X[] = ..." class is not inflated and
   DGROUP stays below 64 KB. */
#include "recovered.h"

/* The blob that used to sit here was a duplicate: every string it held is declared at its own
   offset (diff_dgroup matches them at delta 0), and the array itself lived at DGROUP:0xb0c0, past
   the end of the original's initialised image.  Removed; the declarations below stay. */

/* s_absentOfs removed: unreferenced, and its indices shift as entries migrate. */

