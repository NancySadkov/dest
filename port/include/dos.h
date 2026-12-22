/* <dos.h> for the SDL3 port.  DOS conventional memory is an arena (port_mem, 1 MiB + 64 KiB, so
   every real-mode seg:off address is inside it): a segment is a paragraph number in it, so
   MK_FP(seg, ofs) is port_mem + seg*16 + ofs, and FP_SEG / FP_OFF give back the paragraph and
   the offset of a pointer into it (normalized: the offset is below 16, like a DOS allocation's
   segment + 0..15).  The game's heap, its stash buffers, the VGA frame buffer (A000:0) and the
   BIOS data area (0040:0) all live there. */
#ifndef PORT_DOS_H
#define PORT_DOS_H
#include <stdint.h>
#include <stddef.h>

extern uint8_t *port_mem;
#define PORT_MEM_SIZE 0x110000u

#define MK_FP(seg, ofs) ((void *)(port_mem + ((uint32_t)(uint16_t)(seg) << 4) + (uint32_t)(uint16_t)(ofs)))
uint16_t port_fp_seg(const void *p);
uint16_t port_fp_off(const void *p);
#define FP_SEG(p) port_fp_seg((const void *)(p))
#define FP_OFF(p) port_fp_off((const void *)(p))

/* the program segment prefix (in the arena: its word at +2 is the top of memory) */
extern uint16_t _psp;

/* DOS memory: paragraphs from the arena */
int allocmem(unsigned paras, unsigned *seg);
int freemem(unsigned seg);
int setblock(unsigned seg, unsigned paras);

void delay(unsigned ms);
void sound(unsigned hz);
void nosound(void);

struct date { int da_year; char da_day; char da_mon; };
struct time { unsigned char ti_min, ti_hour, ti_hund, ti_sec; };
void getdate(struct date *d);
void gettime(struct time *t);

unsigned char peekb(unsigned seg, unsigned ofs);
void pokeb(unsigned seg, unsigned ofs, unsigned char v);
int peek(unsigned seg, unsigned ofs);
void poke(unsigned seg, unsigned ofs, int v);

#define enable()
#define disable()
#endif
