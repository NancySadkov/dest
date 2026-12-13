/* Prototypes of ovc39_archive. */
#ifndef P39_H
#define P39_H
int __cdecl16far ovc39_loadArchiveEntry(byte fileId);
char * __cdecl16far ovc39_lordOrLady(void);
uint16_t __cdecl16far ovc39_findBuildingAt(int x,uint16_t y);
void __cdecl16far ovc39_textHalflingCastle(byte partyIndex);
#endif
