/* Prototypes of ovc35_bldng. */
#ifndef P35_H
#define P35_H
unsigned char bldng_getClass(unsigned char party);
unsigned char bldng_requirementMet(unsigned char type, unsigned char party);
void bldng_buildMenuEntries(int far *selectors, char far * far *labels, int count,
                            unsigned char party);
unsigned char bldng_typeAllowedFor(int selector, unsigned char party);
void bldng_selectBuildingType(unsigned char party);
unsigned char bldng_firstTypeOfList(unsigned char list);
unsigned char bldng_randomTypeOfList(unsigned char list);
#endif
