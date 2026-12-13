/* Prototypes of ovc35_bldng. */
#ifndef P35_H
#define P35_H
int __cdecl16far bldng_getClass(byte partyIndex);
bool __cdecl16far bldng_textArena(byte bldType,char partyIndex);
void __cdecl16far bldng_buildMenuEntries(uint32_t bldTypes,far_t entries,int count,uint8_t partyIndex);
int __cdecl16far bldng_compute2(uint8_t buildType,char leader);
void bldng_selectBuildingType(byte partyIndex);
uint16_t __cdecl16far bldng_strangeChar(byte typeIndex);
uint16_t __cdecl16far bldng_randomStrangeChar(byte typeIndex);
#endif
