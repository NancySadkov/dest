/* Prototypes of ovc49_agents. */
#ifndef P49_H
#define P49_H
undefined1 __cdecl16far ovc49_agentAtCell(agnt_t far *agnt,byte *out);
undefined1 __cdecl16far ovc49_agentAtCell2(agnt_t far *agnt,byte *out);
char __cdecl16far ovc49_findFreeCell(agnt_t far *agnt);
char __cdecl16far ovc49_compute1(int x);
void __cdecl16far ovc49_textLongerParalyzed(agnt_t far *agnt,byte param);
uint16_t __cdecl16far ovc49_agentIsActive(agnt_t far *agnt);
void * __cdecl16far ovc49_fillGridCells(byte count,agnt_t far *agnt);
uint __cdecl16far ovc49_body1(agnt_t far *agnt);
void __cdecl16far ovc49_drawAgents(void);
#endif
