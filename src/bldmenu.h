/* Prototypes of bldmenu. */
#ifndef BLDMENU_H
#define BLDMENU_H
unsigned char bldng_getClass(unsigned char party);
unsigned char bldng_requirementMet(unsigned char type, unsigned char party);
void bldng_buildMenuEntries(int16_t far *selectors, char far * far *labels, int16_t count,
                            unsigned char party);
unsigned char bldng_typeAllowedFor(int16_t selector, unsigned char party);
void bldng_selectBuildingType(unsigned char party);
unsigned char bldng_firstTypeOfList(unsigned char list);
unsigned char bldng_randomTypeOfList(unsigned char list);
#endif
