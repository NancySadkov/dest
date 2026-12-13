/* Prototypes of ovc47_constrct. */
#ifndef P47_H
#define P47_H
void __cdecl16far constrct_spawnUnits(void);
void __cdecl16far land_info(byte tileOffset);
int __cdecl16far constrct_compute1(void);
void __cdecl16far constrct_payTrainCost(byte partyIndex,int entityIndex);
byte __cdecl16far constrct_unitFlagsClear(int unitIndex);
#endif
