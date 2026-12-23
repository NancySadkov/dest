/* Prototypes of loadgfx. */
#ifndef LOADGFX_H
#define LOADGFX_H
void far *stshAllocStub(void);
void stshStubBuildingCells(int16_t index);
void stshStubifyBld(int16_t index);
void init_assets(char updateFile);
void stshInitPtrs(void);
#endif
