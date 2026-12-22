; ---------------------------------------------------------------------------
; drvasm.asm, overlay 01 - the low-level driver overlay, original 2d63:0000..2d63:0c15 (driver).
;
; Hand-written assembly (no compiler frames: registers saved ad hoc, BP reused as a counter,
; two near helpers called with the caller's frame), so it is transcribed instruction for
; instruction.  All routines are far cdecl except the two near helpers.  It keeps no data.
;
;   BIOS / mouse         mkp, biosVideoCall, biosReadKey, biosKeyAvail, mice*, vda_query,
;                        lowNibble
;   VGA DAC              vgaSetPalette, vgaSetPalette8bit, vgaDoSomethingWithPalette,
;                        vgaWaitVerticalRetrace, fli_readColorChunk
;   PackBits (ILBM/sprites)  unrle, rle_blit_decode, unrle_mirror, unrle_mirrorTransparent, rle_line,
;                        countRunLength, lbm_combine_bitplanes, swapBytes32, swapBytes16
;   320x200 buffers      blitRaw, grabRemap, masked_memcpy, driver_ditherRun, driver_drawLine,
;                        driver_hLine, driver_fillRect, driver_fillSpan, driver_cornerPattern/4/5,
;                        driver_unrleScreen, driver_unrleSprite, driver_copyWords/zeroWords
;   terrain shading      driver_terrainShadeSloped, driver_terrainShadeFlat
;   map flags            driver_setMapFlagsRect, driver_clearMapFlagsRect
;   AIL (INT 66h)        dig*, mid*
;
; Encoding notes: TASM is run without /m.  A plain `jmp` to a forward label assembles as a
; short jump plus NOP, as in the original (`jmp short` where the original has no NOP).  For a
; register-register XCHG the operands are written in the order that reproduces the original
; opcode bytes.
; ---------------------------------------------------------------------------

SCREEN_W        equ 320
SCREEN_H        equ 200
MAP_ROW_BYTES   equ 296                 ; 148 words per map-flag row
DAC_WRITE_INDEX equ 3C8h
VGA_INPUT_STATUS equ 3DAh

OVC01ASM_TEXT segment byte public 'CODE'
        assume cs:OVC01ASM_TEXT, ds:nothing, es:nothing

; 2d63:0000  void far *mkp(void far *p) - normalise a far pointer (offset 0..15)
        public _mkp
_mkp proc far
        push bp
        mov  bp, sp
        mov  dx, word ptr [bp+8]
        mov  ax, word ptr [bp+6]
        mov  bx, ax
        mov  cl, 4
        shr  bx, cl
        add  dx, bx
        and  ax, 0Fh
        pop  bp
        retf
_mkp endp

; 2d63:0016  void biosVideoCall(unsigned ax) - INT 10h with AX, every register preserved
        public _biosVideoCall
_biosVideoCall proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        mov  ax, word ptr [bp+6]
        int  10h
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        pop  ds
        pop  es
        pop  bp
        retf
_biosVideoCall endp

; 2d63:0030  unsigned biosReadKey(void) - INT 16h/00h: wait for a key, scan:ascii
        public _biosReadKey
_biosReadKey proc far
        push bp
        mov  bp, sp
        xor  ah, ah
        int  16h
        pop  bp
        retf
_biosReadKey endp

; 2d63:0039  int biosKeyAvail(void) - INT 16h/01h: 1 when a key is waiting
        public _biosKeyAvail
_biosKeyAvail proc far
        push bp
        mov  bp, sp
        mov  ah, 1
        int  16h
        mov  ax, 0
        je   bka_done
        mov  ax, 1
bka_done:
        pop  bp
        retf
_biosKeyAvail endp

; 2d63:004a  unsigned miceButtonsStates(void) - INT 33h/03h: button bits
        public _miceButtonsStates
_miceButtonsStates proc far
        push bp
        mov  bp, sp
        push es
        push di
        mov  ax, 3
        int  33h
        mov  ax, bx
        and  ax, 7
        pop  di
        pop  es
        pop  bp
        retf
_miceButtonsStates endp

; 2d63:005d  void blitRaw(x1, y1, x2, y2, srcSeg, dstSeg)
;   copy the inclusive rectangle between two 320x200 screen buffers
        public _blitRaw
_blitRaw proc far
        push bp
        mov  bp, sp
        push si
        push di
        push es
        push ds
        mov  ax, word ptr [bp+8]
        xchg ah, al
        mov  si, ax
        shr  ax, 1
        shr  ax, 1
        add  si, ax
        add  si, word ptr [bp+6]
        mov  di, si
        mov  cx, word ptr [bp+0Ch]
        sub  cx, word ptr [bp+8]
        add  cx, 1
        mov  bx, word ptr [bp+0Ah]
        sub  bx, word ptr [bp+6]
        add  bx, 1
        mov  dx, SCREEN_W
        sub  dx, bx
        mov  ax, word ptr [bp+0Eh]
        mov  ds, ax
        mov  ax, word ptr [bp+10h]
        mov  es, ax
        cld
br_row:
        push cx
        mov  cx, bx
        rep  movsb
        add  si, dx
        add  di, dx
        pop  cx
        loop br_row
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  bp
        retf
_blitRaw endp

; 2d63:00aa  void lbm_combine_bitplanes(src, dst, npixels, nplanes, plane_sz)
;   ILBM: gather bit n of every plane (plane_sz bytes apart) into one chunky pixel
        public _lbm_combine_bitplanes
_lbm_combine_bitplanes proc far
        push bp
        mov  bp, sp
        push si
        push di
        push es
        push ds
        cld
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        mov  ah, 1
        mov  cl, byte ptr [bp+10h]
        rol  ah, cl
        mov  cx, word ptr [bp+0Eh]
        mov  dh, 80h
        mov  bx, word ptr [bp+12h]
        mov  bp, si
cbp_pixel:
        mov  si, bp
        xor  al, al
        mov  dl, 1
cbp_plane:
        test byte ptr [si], dh
        je   cbp_bit_clear
        or   al, dl
cbp_bit_clear:
        rol  dl, 1
        add  si, bx
        cmp  dl, ah
        jne  cbp_plane
        stosb
        ror  dh, 1
        jae  cbp_next
        inc  bp
cbp_next:
        loop cbp_pixel
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  bp
        retf
_lbm_combine_bitplanes endp

; 2d63:00eb  unsigned long swapBytes32(unsigned long v) - byte-swap a big-endian long
        public _swapBytes32
_swapBytes32 proc far
        push bp
        mov  bp, sp
        mov  al, byte ptr [bp+9]
        mov  ah, byte ptr [bp+8]
        mov  dl, byte ptr [bp+6]
        mov  dh, byte ptr [bp+7]
        pop  bp
        retf
_swapBytes32 endp

; 2d63:00fc  unsigned swapBytes16(unsigned v) - byte-swap a big-endian word
        public _swapBytes16
_swapBytes16 proc far
        push bp
        mov  bp, sp
        mov  al, byte ptr [bp+7]
        mov  ah, byte ptr [bp+6]
        pop  bp
        retf
_swapBytes16 endp

; 2d63:0107  char driver_terrainShadeSloped(char a, char b, char c)
;   terrain shade: 0F4h + 5 * min((a+b+c) >> 7, 2) - clamp(((b-a) >> 2) + 2, 0, 4)
        public _driver_terrainShadeSloped
_driver_terrainShadeSloped proc far
        push bp
        mov  bp, sp
        mov  bl, byte ptr [bp+8]
        mov  bh, byte ptr [bp+6]
        mov  dl, byte ptr [bp+0Ah]
        xor  dh, dh
        add  dl, bh
        add  dl, bl
        adc  dh, 0
        mov  cl, 7
        shr  dx, cl
        cmp  dl, 2
        jbe  dc1_shade
        mov  dl, 2
dc1_shade:
        mov  dh, dl
        mov  cl, 2
        shl  dl, cl
        add  dl, dh
        add  dl, 0F4h
        sub  bl, bh
        sar  bl, cl
        add  bl, cl
        jns  dc1_clamp_hi
        xor  bl, bl
        jmp  short dc1_done
dc1_clamp_hi:
        cmp  bl, 4
        jbe  dc1_done
        mov  bl, 4
dc1_done:
        sub  dl, bl
        mov  al, dl
        pop  bp
        retf
_driver_terrainShadeSloped endp

; 2d63:014b  char driver_terrainShadeFlat(char a, char b, char c)
;   terrain shade: 0F2h + 5 * min((a+b+c) >> 7, 2)
        public _driver_terrainShadeFlat
_driver_terrainShadeFlat proc far
        push bp
        mov  bp, sp
        mov  bl, byte ptr [bp+8]
        mov  bh, byte ptr [bp+6]
        mov  dl, byte ptr [bp+0Ah]
        xor  dh, dh
        add  dl, bh
        add  dl, bl
        adc  dh, 0
        mov  cl, 7
        shr  dx, cl
        cmp  dl, 2
        jbe  dc2_shade
        mov  dl, 2
dc2_shade:
        mov  dh, dl
        mov  cl, 2
        shl  dl, cl
        add  dl, dh
        add  dl, 0F2h
        mov  al, dl
        pop  bp
        retf
_driver_terrainShadeFlat endp

; 2d63:017a  void miceDisableHandler(void) - INT 33h/0Ch: remove the user event handler
        public _miceDisableHandler
_miceDisableHandler proc far
        push bp
        mov  bp, sp
        push si
        push di
        push es
        push ds
        push cs
        pop  es
        mov  ax, 0Ch
        xor  cx, cx
        int  33h
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  bp
        retf
_miceDisableHandler endp

; 2d63:0190  unsigned miceButton0PressStates(void) - INT 33h/05h for the left button
        public _miceButton0PressStates
_miceButton0PressStates proc far
        push bp
        mov  bp, sp
        push es
        push di
        push ds
        push si
        mov  ax, 5
        xor  bx, bx
        int  33h
        and  ax, 7
        pop  si
        pop  ds
        pop  di
        pop  es
        pop  bp
        retf
_miceButton0PressStates endp

; 2d63:01a7  void miceSetPosition(unsigned x, unsigned y) - INT 33h/04h
        public _miceSetPosition
_miceSetPosition proc far
        push bp
        mov  bp, sp
        push es
        push di
        push ds
        push si
        mov  ax, 4
        mov  cx, word ptr [bp+6]
        mov  dx, word ptr [bp+8]
        int  33h
        pop  si
        pop  ds
        pop  di
        pop  es
        pop  bp
        retf
_miceSetPosition endp

; 2d63:01bf  void vgaSetPalette(unsigned char far *pal, unsigned char first, unsigned count)
;   load `count` DAC entries (6-bit RGB triplets) starting at `first`
        public _vgaSetPalette
_vgaSetPalette proc far
        push bp
        mov  bp, sp
        push si
        push ds
        mov  dx, DAC_WRITE_INDEX
        mov  al, byte ptr [bp+0Ah]
        out  dx, al
        inc  dx
        mov  cx, word ptr [bp+0Ch]
        lds  si, dword ptr [bp+6]
        cld
sp_colour:
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        loop sp_colour
        pop  ds
        pop  si
        pop  bp
        retf
_vgaSetPalette endp

; 2d63:01df  void vgaSetPalette8bit(unsigned char far *pal) - load all 256 DAC entries
        public _vgaSetPalette8bit
_vgaSetPalette8bit proc far
        push bp
        mov  bp, sp
        push cx
        push dx
        push si
        push ds
        mov  dx, DAC_WRITE_INDEX
        mov  ax, 0
        out  dx, al
        inc  dx
        mov  cx, 100h
        lds  si, dword ptr [bp+6]
        cld
p8_colour:
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        loop p8_colour
        pop  ds
        pop  si
        pop  dx
        pop  cx
        pop  bp
        retf
_vgaSetPalette8bit endp

; 2d63:0203  unsigned unrle(src, dst, len)
;   PackBits decode until `len` bytes are written; returns the source bytes consumed
        public _unrle
_unrle proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        cld
        xor  ch, ch
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        mov  dx, word ptr [bp+0Eh]
        add  dx, di
ur_packet:
        lodsb
        cmp  al, 80h
        je   ur_packet
        jae  ur_run
        mov  cl, al
        add  cl, 1
        rep  movsb
        jmp  short ur_next
ur_run:
        xor  al, 0FFh
        mov  cl, al
        add  cl, 2
        lodsb
        rep  stosb
ur_next:
        cmp  di, dx
        jb   ur_packet
        sub  si, word ptr [bp+6]
        mov  ax, si
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_unrle endp

; 2d63:0241  int rle_blit_decode(src, dst, len)
;   PackBits decode where colour 0 is transparent; returns the source bytes consumed
        public _rle_blit_decode
_rle_blit_decode proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        cld
        xor  ch, ch
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        mov  dx, word ptr [bp+0Eh]
        add  dx, di
rbd_packet:
        lodsb
        cmp  al, 80h
        je   rbd_packet
        jae  rbd_run
        mov  cl, al
        add  cl, 1
rbd_lit:
        lodsb
        or   al, al
        je   rbd_lit_next
        mov  byte ptr es:[di], al
rbd_lit_next:
        add  di, 1
        loop rbd_lit
        jmp  short rbd_next
rbd_run:
        xor  al, 0FFh
        mov  cl, al
        add  cl, 2
        lodsb
        or   al, al
        je   rbd_run_skip
        rep  stosb
        jmp  short rbd_next
rbd_run_skip:
        add  di, cx
rbd_next:
        cmp  di, dx
        jb   rbd_packet
        sub  si, word ptr [bp+6]
        mov  ax, si
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_rle_blit_decode endp

; 2d63:0292  void grabRemap(pixels, from, to) - replace every `from` pixel of a 64000-byte screen
        public _grabRemap
_grabRemap proc far
        push bp
        mov  bp, sp
        push si
        push ds
        cld
        lds  si, dword ptr [bp+6]
        mov  dl, byte ptr [bp+0Ah]
        mov  dh, byte ptr [bp+0Ch]
        mov  cx, SCREEN_W * SCREEN_H
gr_pixel:
        mov  al, byte ptr [si]
        cmp  al, dl
        jne  gr_next
        mov  byte ptr [si], dh
gr_next:
        add  si, 1
        loop gr_pixel
        pop  ds
        pop  si
        pop  bp
        retf
_grabRemap endp

; 2d63:02b5  void masked_memcpy(dst, src, skip, src_len, dst_len, mask)
;   take source byte n only when bit n (rotating) of `mask` is set; the first `skip` taken
;   bytes are dropped, colour 0 is transparent
        public _masked_memcpy
_masked_memcpy proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        lds  si, dword ptr [bp+0Ah]
        mov  bx, word ptr [bp+10h]
        add  bx, si
        les  di, dword ptr [bp+6]
        mov  dx, word ptr [bp+12h]
        add  dx, di
        mov  cx, word ptr [bp+14h]
        mov  bp, word ptr [bp+0Eh]
mm_byte:
        cmp  di, dx
        jae  mm_done
        cmp  si, bx
        jae  mm_done
        test cx, 1
        je   mm_src_next
        or   bp, bp
        je   mm_copy
        sub  bp, 1
        jmp  short mm_src_next
mm_copy:
        mov  al, byte ptr [si]
        or   al, al
        je   mm_dst_next
        mov  byte ptr es:[di], al
mm_dst_next:
        inc  di
mm_src_next:
        inc  si
        ror  cx, 1
        jmp  mm_byte
mm_done:
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_masked_memcpy endp

; 2d63:02fe  int countRunLength(src, avail, maxRun) - length of the run of equal bytes at src
        public _countRunLength
_countRunLength proc far
        push bp
        mov  bp, sp
        push si
        push ds
        cld
        mov  dx, word ptr [bp+0Ah]
        cmp  dx, word ptr [bp+0Ch]
        jbe  crl_start
        mov  dx, word ptr [bp+0Ch]
crl_start:
        lds  si, dword ptr [bp+6]
        mov  bx, si
        add  dx, si
        lodsb
        mov  ah, al
crl_next:
        cmp  si, dx
        jae  crl_done
        lodsb
        cmp  ah, al
        je   crl_next
        sub  si, 1
crl_done:
        sub  si, bx
        mov  ax, si
        pop  ds
        pop  si
        pop  bp
        retf
_countRunLength endp

; 2d63:032d  int rle_line(src, dst, npixels) - PackBits-encode one line; returns the bytes written
        public _rle_line
_rle_line proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        push bp
        cld
        lds  si, dword ptr [bp+6]
        mov  bx, si
        mov  dx, word ptr [bp+0Eh]
        add  dx, si
        les  di, dword ptr [bp+0Ah]
rl_scan:
        mov  bp, si
        mov  cx, dx
        sub  cx, si
        cmp  cx, 80h
        jb   rl_limit
        mov  cx, 80h
rl_limit:
        add  cx, si
        mov  al, byte ptr [si]
rl_same:
        inc  si
        cmp  si, cx
        jae  rl_measured
        cmp  al, byte ptr [si]
        je   rl_same
rl_measured:
        sub  si, bp
        xchg si, bp
        cmp  bp, 3
        jb   rl_literal
        cmp  bx, si
        je   rl_put_run
        mov  cx, si
        sub  cx, bx
        mov  al, cl
        dec  al
        stosb
        mov  si, bx
        rep  movsb
        mov  bx, si
rl_put_run:
        mov  al, 1
        sub  ax, bp
        stosb
        mov  al, byte ptr [si]
        stosb
        add  si, bp
        mov  bx, si
        cmp  si, dx
        jb   rl_scan
        jmp  short rl_done
rl_literal:
        inc  si
        mov  cx, si
        sub  cx, bx
        cmp  cl, 80h
        jae  rl_flush_lit
        cmp  si, dx
        jb   rl_scan
rl_flush_lit:
        mov  al, cl
        dec  al
        stosb
        mov  si, bx
        rep  movsb
        mov  bx, si
        cmp  si, dx
        jb   rl_scan
rl_done:
        mov  ax, di
        pop  bp
        sub  ax, word ptr [bp+0Ah]
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_rle_line endp

; 2d63:03b6  unsigned unrle_mirror(src, dst, len)
;   PackBits decode right to left (horizontally mirrored); returns the source bytes consumed
        public _unrle_mirror
_unrle_mirror proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        std
        xor  ch, ch
        lds  si, dword ptr [bp+6]
        les  dx, dword ptr [bp+0Ah]
        mov  di, word ptr [bp+0Eh]
        add  di, dx
        dec  di
um_packet:
        cld
        lodsb
        cmp  al, 80h
        je   um_packet
        jae  um_run
        mov  cl, al
        add  cl, 1
um_lit:
        cld
        lodsb
        std
        stosb
        loop um_lit
        jmp  short um_next
um_run:
        xor  al, 0FFh
        mov  cl, al
        add  cl, 2
        cld
        lodsb
        std
        rep  stosb
um_next:
        cmp  di, dx
        jae  um_packet
        sub  si, word ptr [bp+6]
        mov  ax, si
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_unrle_mirror endp

; 2d63:03fc  int unrle_mirrorTransparent(src, dst, len)
;   mirrored PackBits decode with colour 0 transparent; returns the source bytes consumed
        public _unrle_mirrorTransparent
_unrle_mirrorTransparent proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        xor  ch, ch
        lds  si, dword ptr [bp+6]
        les  dx, dword ptr [bp+0Ah]
        mov  di, word ptr [bp+0Eh]
        add  di, dx
        dec  di
        cld
dl2_packet:
        lodsb
        cmp  al, 80h
        je   dl2_packet
        jae  dl2_run
        mov  cl, al
        add  cl, 1
dl2_lit:
        lodsb
        or   al, al
        je   dl2_lit_next
        mov  byte ptr es:[di], al
dl2_lit_next:
        dec  di
        loop dl2_lit
        jmp  short dl2_next
dl2_run:
        xor  al, 0FFh
        mov  cl, al
        add  cl, 2
        lodsb
        or   al, al
        je   dl2_run_skip
        std
        rep  stosb
        cld
        jmp  short dl2_next
dl2_run_skip:
        sub  di, cx
dl2_next:
        cmp  di, dx
        jae  dl2_packet
        sub  si, word ptr [bp+6]
        mov  ax, si
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_unrle_mirrorTransparent endp

; 2d63:044e  void driver_ditherRun(buf, count, shadeColour, threshold, pattern, index)
;   dither a run of pixels against the 256-byte pattern starting after `index`:
;   with a shade colour, opaque pixels whose pattern byte is below threshold take it;
;   without one (0), opaque pixels whose pattern byte is at or above threshold are cleared
        public _driver_ditherRun
_driver_ditherRun proc far
        cld
        push bp
        mov  bp, sp
        push di
        push si
        push ds
        push es
        mov  cx, word ptr [bp+0Ah]
        les  di, dword ptr [bp+6]
        mov  dh, byte ptr [bp+0Eh]
        lds  si, dword ptr [bp+10h]
        xor  al, al
        mov  bl, byte ptr [bp+0Ch]
        mov  bp, word ptr [bp+14h]
        or   bl, bl
        je   sc1_clear
sc1_shade:
        mov  ah, byte ptr es:[di]
        or   ah, ah
        je   sc1_shade_skip
        inc  bp
        and  bp, 0FFh
        mov  dl, byte ptr ds:[bp+si]
        cmp  dl, dh
        jae  sc1_keep
        xchg bl, al
        stosb
        xchg bl, al
        loop sc1_shade
        jmp  short sc1_done
sc1_keep:
        stosb
        loop sc1_shade
        jmp  short sc1_done
sc1_shade_skip:
        inc  di
        loop sc1_shade
        jmp  short sc1_done
sc1_clear:
        mov  al, byte ptr es:[di]
        or   al, al
        je   sc1_clear_skip
        mov  dl, byte ptr ds:[bp+si]
        inc  bp
        and  bp, 0FFh
        cmp  dl, dh
        jb   sc1_clear_store
        xor  al, al
sc1_clear_store:
        stosb
        loop sc1_clear
        jmp  short sc1_done
sc1_clear_skip:
        inc  di
        loop sc1_clear
sc1_done:
        pop  es
        pop  ds
        pop  si
        pop  di
        pop  bp
        retf
_driver_ditherRun endp

; 2d63:04b7  void driver_drawLine(x1, y1, x2, y2, colour, dstSeg) - Bresenham line
        public _driver_drawLine
_driver_drawLine proc far
        push bp
        mov  bp, sp
        sub  sp, 6
        push es
        push si
        push di
        push cx
        push dx
        push bx
        cld
        mov  si, SCREEN_W
        mov  cx, word ptr [bp+0Ah]
        sub  cx, word ptr [bp+6]
        je   dl_vertical
        jns  dl_dy
        neg  cx
        mov  bx, word ptr [bp+0Ah]
        xchg word ptr [bp+6], bx
        mov  word ptr [bp+0Ah], bx
        mov  bx, word ptr [bp+0Ch]
        xchg word ptr [bp+8], bx
        mov  word ptr [bp+0Ch], bx
dl_dy:
        mov  bx, word ptr [bp+0Ch]
        sub  bx, word ptr [bp+8]
        je   dl_horizontal
        jns  dl_slope
        neg  bx
        neg  si
dl_slope:
        push si
        mov  word ptr [bp-6], offset dl_xmajor
        cmp  bx, cx
        jle  dl_setup
        mov  word ptr [bp-6], offset dl_ymajor
        xchg bx, cx
dl_setup:
        shl  bx, 1
        mov  word ptr [bp-2], bx
        sub  bx, cx
        mov  si, bx
        sub  bx, cx
        mov  word ptr [bp-4], bx
        push cx
        mov  ax, word ptr [bp+8]
        mov  bx, word ptr [bp+6]
        call _driver_pixelOffset
        mov  di, bx
        pop  cx
        inc  cx
        pop  bx
        jmp  word ptr [bp-6]
dl_vertical:
        mov  ax, word ptr [bp+8]
        mov  bx, word ptr [bp+0Ch]
        mov  cx, bx
        sub  cx, ax
        jge  dl_vert_top
        neg  cx
        mov  ax, bx
dl_vert_top:
        inc  cx
        mov  bx, word ptr [bp+6]
        push cx
        call _driver_pixelOffset
        pop  cx
        mov  di, bx
        dec  si
        mov  al, byte ptr [bp+0Eh]
dl_vert_pixel:
        stosb
        add  di, si
        loop dl_vert_pixel
        jmp  dl_done
dl_horizontal:
        push cx
        mov  ax, word ptr [bp+8]
        mov  bx, word ptr [bp+6]
        call _driver_pixelOffset
        mov  di, bx
        pop  cx
        inc  cx
        mov  al, byte ptr [bp+0Eh]
        rep  stosb
        jmp  short dl_done
dl_xmajor:                              ; |dx| >= |dy|: step x every pixel
        mov  al, byte ptr [bp+0Eh]
dl_xmajor_pixel:
        stosb
        or   si, si
        jns  dl_xmajor_step
        add  si, word ptr [bp-2]
        loop dl_xmajor_pixel
        jmp  short dl_done
dl_xmajor_step:
        add  si, word ptr [bp-4]
        add  di, bx
        loop dl_xmajor_pixel
        jmp  short dl_done
dl_ymajor:                              ; |dy| > |dx|: step y every pixel
        mov  al, byte ptr [bp+0Eh]
dl_ymajor_pixel:
        stosb
        add  di, bx
        or   si, si
        jns  dl_ymajor_step
        add  si, word ptr [bp-2]
        dec  di
        loop dl_ymajor_pixel
        jmp  short dl_done
dl_ymajor_step:
        add  si, word ptr [bp-4]
        loop dl_ymajor_pixel
dl_done:
        pop  bx
        pop  dx
        pop  cx
        pop  di
        pop  si
        pop  es
        mov  sp, bp
        pop  bp
        retf
_driver_drawLine endp

; 2d63:0599  near helper: BX = x, AX = y -> BX = y * 320 + x, ES = dstSeg of the caller's frame
        public _driver_pixelOffset
_driver_pixelOffset proc near
        xchg ah, al
        add  bx, ax
        shr  ax, 1
        shr  ax, 1
        add  bx, ax
        mov  ax, word ptr [bp+10h]
        mov  es, ax
        ret
_driver_pixelOffset endp

; 2d63:05a9  void driver_hLine(x1, x2, y, colour, dstSeg) - horizontal line
        public _driver_hLine
_driver_hLine proc far
        push bp
        mov  bp, sp
        push es
        push di
        mov  ax, word ptr [bp+0Eh]
        mov  es, ax
        mov  ax, word ptr [bp+6]
        cmp  ax, word ptr [bp+8]
        jbe  hl_ordered
        mov  di, word ptr [bp+8]
        mov  word ptr [bp+8], ax
        mov  word ptr [bp+6], di
hl_ordered:
        mov  di, word ptr [bp+6]
        mov  ax, word ptr [bp+0Ah]
        xchg al, ah
        add  di, ax
        shr  ax, 1
        shr  ax, 1
        add  di, ax
        mov  cx, word ptr [bp+8]
        sub  cx, word ptr [bp+6]
        inc  cx
        mov  al, byte ptr [bp+0Ch]
        cld
        rep  stosb
        pop  di
        pop  es
        pop  bp
        retf
_driver_hLine endp

; 2d63:05e5  void driver_fillRect(x1, y1, x2, y2, colour, dstSeg) - filled inclusive rectangle
        public _driver_fillRect
_driver_fillRect proc far
        push bp
        mov  bp, sp
        push es
        push di
        push ax
        push cx
        push bx
        push dx
        mov  ax, word ptr [bp+10h]
        mov  es, ax
        mov  ax, word ptr [bp+6]
        cmp  ax, word ptr [bp+0Ah]
        jbe  fr_order_y
        mov  di, word ptr [bp+0Ah]
        mov  word ptr [bp+0Ah], ax
        mov  word ptr [bp+6], di
fr_order_y:
        mov  ax, word ptr [bp+8]
        cmp  ax, word ptr [bp+0Ch]
        jbe  fr_ordered
        mov  di, word ptr [bp+0Ch]
        mov  word ptr [bp+0Ch], ax
        mov  word ptr [bp+8], di
fr_ordered:
        mov  di, word ptr [bp+6]
        mov  ax, word ptr [bp+8]
        xchg al, ah
        add  di, ax
        shr  ax, 1
        shr  ax, 1
        add  di, ax
        mov  cx, word ptr [bp+0Ch]
        sub  cx, word ptr [bp+8]
        add  cx, 1
        mov  bx, word ptr [bp+0Ah]
        sub  bx, word ptr [bp+6]
        add  bx, 1
        mov  dx, SCREEN_W
        sub  dx, bx
        cld
fr_row:
        push cx
        mov  cx, bx
        mov  al, byte ptr [bp+0Eh]
        rep  stosb
        add  di, dx
        pop  cx
        loop fr_row
        pop  dx
        pop  bx
        pop  cx
        pop  ax
        pop  di
        pop  es
        pop  bp
        retf
_driver_fillRect endp

; 2d63:0652  void driver_cornerPattern(x, y, colour1, colour2, dstSeg)
;   3-row corner pattern: 2 x colour1, colour1 + colour2 one row down-right, 2 x colour2
        public _driver_cornerPattern
_driver_cornerPattern proc far
        push bp
        cld
        mov  bp, sp
        push es
        push di
        mov  ax, word ptr [bp+0Eh]
        mov  es, ax
        mov  di, word ptr [bp+6]
        mov  ah, byte ptr [bp+8]
        xor  al, al
        add  di, ax
        shr  ax, 1
        shr  ax, 1
        add  di, ax
        mov  al, byte ptr [bp+0Ah]
        mov  ah, al
        stosw
        add  di, SCREEN_W - 2
        stosb
        mov  al, byte ptr [bp+0Ch]
        mov  ah, al
        stosb
        add  di, SCREEN_W - 2
        stosw
        pop  di
        pop  es
        pop  bp
        retf
_driver_cornerPattern endp

; 2d63:0687  void driver_cornerPatternMirrored(x, y, colour1, colour2, dstSeg) - mirrored driver_cornerPattern
        public _driver_cornerPatternMirrored
_driver_cornerPatternMirrored proc far
        push bp
        cld
        mov  bp, sp
        push es
        push di
        mov  ax, word ptr [bp+0Eh]
        mov  es, ax
        mov  di, word ptr [bp+6]
        mov  ah, byte ptr [bp+8]
        xor  al, al
        add  di, ax
        shr  ax, 1
        shr  ax, 1
        add  di, ax
        mov  al, byte ptr [bp+0Ah]
        mov  ah, al
        stosw
        add  di, SCREEN_W - 1
        stosb
        sub  di, 2
        mov  al, byte ptr [bp+0Ch]
        mov  ah, al
        stosb
        add  di, SCREEN_W - 1
        stosw
        pop  di
        pop  es
        pop  bp
        retf
_driver_cornerPatternMirrored endp

; 2d63:06bf  char digSoundPlaying(void) - AIL 0689h
        public _digSoundPlaying
_digSoundPlaying proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 689h
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_digSoundPlaying endp

; 2d63:06d1  int digPlayPreformatedSound(void far *sound) - AIL 068Bh
        public _digPlayPreformatedSound
_digPlayPreformatedSound proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 68Bh
        lds  si, dword ptr [bp+6]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_digPlayPreformatedSound endp

; 2d63:06e6  int digPlayPreformatedData(void far *sound) - AIL 0694h
        public _digPlayPreformatedData
_digPlayPreformatedData proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 694h
        lds  si, dword ptr [bp+6]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_digPlayPreformatedData endp

; 2d63:06fb  void digStopCurrentSound(void) - AIL 068Fh
        public _digStopCurrentSound
_digStopCurrentSound proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 68Fh
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_digStopCurrentSound endp

; 2d63:070d  int digPreformatSound(void far *sound) - AIL 068Ah
        public _digPreformatSound
_digPreformatSound proc far
        push bp
        mov  bp, sp
        push ds
        push si
        mov  ax, 68Ah
        lds  si, dword ptr [bp+6]
        int  66h
        pop  si
        pop  ds
        pop  bp
        retf
_digPreformatSound endp

; 2d63:071e  char digIsInstalled(void)
;   1 when the INT 66h handler carries the "MIDI" signature and reports a digital
;   driver (AIL 0701h), or carries the "KERN" signature
        public _digIsInstalled
_digIsInstalled proc far
        push ds
        push si
        mov  si, 66h * 4                 ; INT 66h vector
        xor  ax, ax
        mov  ds, ax
        lds  si, dword ptr [si]
        or   si, si
        je   dii_no
        sub  si, 6
        cmp  word ptr [si], 'IM'    ; "MI" in memory
        jne  dii_kern
        cmp  word ptr [si+2], 'ID'    ; "DI" in memory
        jne  dii_kern
        mov  ax, 701h
        int  66h
        or   ax, ax
        jne  dii_yes
        je   dii_no
dii_kern:
        cmp  word ptr [si], 'EK'    ; "KE" in memory
        jne  dii_no
        cmp  word ptr [si+2], 'NR'    ; "RN" in memory
        jne  dii_no
dii_yes:
        mov  ax, 1
dii_ret:
        pop  si
        pop  ds
        retf
dii_no:
        xor  ax, ax
        jmp  dii_ret
_digIsInstalled endp

; 2d63:075f  int midPlaySequence(int sequence) - AIL 0702h
        public _midPlaySequence
_midPlaySequence proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 702h
        mov  bx, word ptr [bp+6]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midPlaySequence endp

; 2d63:0774  int midSegueSequence(int sequence, int marker) - AIL 0703h
        public _midSegueSequence
_midSegueSequence proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 703h
        mov  bx, word ptr [bp+6]
        mov  cx, word ptr [bp+8]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midSegueSequence endp

; 2d63:078c  int midRegisterXMIDI(void far *xmidi, unsigned size, int sequence) - AIL 0704h
        public _midRegisterXMIDI
_midRegisterXMIDI proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 704h
        mov  bx, word ptr [bp+6]
        mov  cx, word ptr [bp+8]
        mov  si, word ptr [bp+0Ah]
        mov  di, word ptr [bp+0Ch]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midRegisterXMIDI endp

; 2d63:07aa  void midMidiStop(void) - AIL 0705h
        public _midMidiStop
_midMidiStop proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 705h
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midMidiStop endp

; 2d63:07bc  int midGetSequenceStatus(void) - AIL 070Ch
        public _midGetSequenceStatus
_midGetSequenceStatus proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 70Ch
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midGetSequenceStatus endp

; 2d63:07ce  int midIsLoaded(void) - 1 when the INT 66h handler carries the "MIDI" signature
        public _midIsLoaded
_midIsLoaded proc far
        push bp
        mov  bp, sp
        push ds
        push si
        mov  si, 66h * 4                 ; INT 66h vector
        xor  ax, ax
        mov  ds, ax
        lds  si, dword ptr [si]
        or   si, si
        je   mil_no
        sub  si, 6
        cmp  word ptr [si], 'IM'    ; "MI" in memory
        jne  mil_no
        cmp  word ptr [si+2], 'ID'    ; "DI" in memory
        jne  mil_no
        mov  ax, 1
mil_ret:
        pop  si
        pop  ds
        pop  bp
        retf
mil_no:
        xor  ax, ax
        jmp  mil_ret
_midIsLoaded endp

; 2d63:07fb  int midLoadDriver(void far *state, void far *driver) - AIL 0710h
        public _midLoadDriver
_midLoadDriver proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  bx, word ptr [bp+8]
        mov  cx, word ptr [bp+6]
        mov  dx, word ptr [bp+0Ch]
        mov  si, word ptr [bp+0Ah]
        mov  ax, 710h
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midLoadDriver endp

; 2d63:0819  int digSetSterioPanning(int pan) - AIL 0697h
        public _digSetSterioPanning
_digSetSterioPanning proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  dx, word ptr [bp+6]
        mov  ax, 697h
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_digSetSterioPanning endp

; 2d63:082e  int midSetRelativeValue(int value, int time) - AIL 070Fh
        public _midSetRelativeValue
_midSetRelativeValue proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, 70Fh
        mov  bx, word ptr [bp+6]
        mov  cx, word ptr [bp+8]
        int  66h
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_midSetRelativeValue endp

; 2d63:0846  void driver_fillTriangle(x1, y1, x2, y2, x3, y3, colour, dstSeg)
;   unclipped filled triangle: sort the vertices by y, then fill the spans between the
;   long edge and the two short edges with driver_fillTriangleSpans
        public _driver_fillTriangle
_driver_fillTriangle proc far
        push bp
        mov  bp, sp
        sub  sp, 16h
        push si
        push di
        push es
        push ds
        mov  ax, word ptr [bp+14h]
        mov  es, ax
        mov  al, byte ptr [bp+8]
        cmp  al, byte ptr [bp+0Ch]
        jbe  dc5_sort2
        mov  bl, byte ptr [bp+0Ch]
        mov  byte ptr [bp+0Ch], al
        mov  byte ptr [bp+8], bl
        mov  ax, word ptr [bp+6]
        mov  bx, word ptr [bp+0Ah]
        mov  word ptr [bp+6], bx
        mov  word ptr [bp+0Ah], ax
dc5_sort2:
        mov  al, byte ptr [bp+8]
        cmp  al, byte ptr [bp+10h]
        jbe  dc5_sort3
        mov  bl, byte ptr [bp+10h]
        mov  byte ptr [bp+10h], al
        mov  byte ptr [bp+8], bl
        mov  ax, word ptr [bp+6]
        mov  bx, word ptr [bp+0Eh]
        mov  word ptr [bp+6], bx
        mov  word ptr [bp+0Eh], ax
dc5_sort3:
        mov  al, byte ptr [bp+0Ch]
        cmp  al, byte ptr [bp+10h]
        jbe  dc5_sorted
        mov  bl, byte ptr [bp+10h]
        mov  byte ptr [bp+10h], al
        mov  byte ptr [bp+0Ch], bl
        mov  ax, word ptr [bp+0Ah]
        mov  bx, word ptr [bp+0Eh]
        mov  word ptr [bp+0Ah], bx
        mov  word ptr [bp+0Eh], ax
dc5_sorted:
        mov  ax, word ptr [bp+0Eh]
        sub  ax, word ptr [bp+6]
        cwd
        shl  dx, 1
        inc  dx
        mov  word ptr [bp-12h], dx
        xor  ch, ch
        mov  cl, byte ptr [bp+10h]
        sub  cl, byte ptr [bp+8]
        mov  byte ptr [bp-14h], cl
        mov  byte ptr [bp-0Ch], cl
        jne  dc5_long_div
        xor  ax, ax
        xor  dx, dx
        jmp  short dc5_long_set
dc5_long_div:
        cwd
        idiv cx
        or   dx, dx
        jns  dc5_long_set
        neg  dx
dc5_long_set:
        mov  byte ptr [bp-10h], dl
        add  ax, SCREEN_W
        mov  word ptr [bp-0Eh], ax
        shr  byte ptr [bp-0Ch], 1
        mov  ax, word ptr [bp+0Ah]
        sub  ax, word ptr [bp+6]
        cwd
        shl  dx, 1
        inc  dx
        mov  word ptr [bp-8], dx
        xor  ch, ch
        mov  cl, byte ptr [bp+0Ch]
        sub  cl, byte ptr [bp+8]
        mov  byte ptr [bp-2], cl
        mov  byte ptr [bp-0Ah], cl
        jne  dc5_upper_div
        xor  ax, ax
        xor  dx, dx
        jmp  short dc5_upper_set
dc5_upper_div:
        cwd
        idiv cx
        or   dx, dx
        jns  dc5_upper_set
        neg  dx
dc5_upper_set:
        mov  byte ptr [bp-6], dl
        add  ax, SCREEN_W
        mov  word ptr [bp-4], ax
        shr  byte ptr [bp-2], 1
        mov  si, word ptr [bp+6]
        mov  ah, byte ptr [bp+8]
        xor  al, al
        add  si, ax
        shr  ax, 1
        shr  ax, 1
        add  si, ax
        mov  di, si
        or   cl, cl
        je   dc5_lower
        call _driver_fillTriangleSpans
dc5_lower:
        mov  ax, word ptr [bp+0Eh]
        sub  ax, word ptr [bp+0Ah]
        cwd
        shl  dx, 1
        inc  dx
        mov  word ptr [bp-8], dx
        xor  ch, ch
        mov  cl, byte ptr [bp+10h]
        sub  cl, byte ptr [bp+0Ch]
        mov  byte ptr [bp-0Ah], cl
        mov  byte ptr [bp-2], cl
        jne  dc5_lower_div
        xor  ax, ax
        xor  dx, dx
        jmp  short dc5_lower_set
dc5_lower_div:
        cwd
        idiv cx
        or   dx, dx
        jns  dc5_lower_set
        neg  dx
dc5_lower_set:
        mov  byte ptr [bp-6], dl
        add  ax, SCREEN_W
        mov  word ptr [bp-4], ax
        shr  byte ptr [bp-2], 1
        mov  si, word ptr [bp+0Ah]
        mov  ah, byte ptr [bp+0Ch]
        xor  al, al
        add  si, ax
        shr  ax, 1
        shr  ax, 1
        add  si, ax
        inc  cl
        call _driver_fillTriangleSpans
        pop  ds
        pop  es
        pop  di
        pop  si
        mov  sp, bp
        pop  bp
        retf
_driver_fillTriangle endp

; 2d63:098a  near helper of driver_fillTriangle: fill CX spans from SI (left edge) to DI (long edge),
;   stepping both edges with the DDA state in the caller's frame
        public _driver_fillTriangleSpans
_driver_fillTriangleSpans proc near
        mov  bl, byte ptr [bp-6]
        mov  bh, byte ptr [bp-10h]
        mov  dl, byte ptr [bp-2]
        mov  dh, byte ptr [bp-0Ch]
        mov  al, byte ptr [bp+12h]
sc2_row:
        push cx
        cld
        push di
        mov  cx, di
        sub  cx, si
        jns  sc2_fill
        neg  cx
        std
sc2_fill:
        inc  cx
        mov  di, si
        rep  stosb
        pop  di
        add  si, word ptr [bp-4]
        sub  dl, bl
        jae  sc2_right
        add  si, word ptr [bp-8]
        add  dl, byte ptr [bp-0Ah]
sc2_right:
        add  di, word ptr [bp-0Eh]
        sub  dh, bh
        jae  sc2_next
        add  di, word ptr [bp-12h]
        add  dh, byte ptr [bp-14h]
sc2_next:
        pop  cx
        loop sc2_row
        ret
_driver_fillTriangleSpans endp

; 2d63:09c9  void driver_fillSpan(x1, x2, y, colour, brect_t far *clip) - clipped horizontal line
        public _driver_fillSpan
_driver_fillSpan proc far
        push bp
        mov  bp, sp
        push di
        push es
        push ds
        mov  di, word ptr [bp+6]
        mov  cx, word ptr [bp+8]
        cmp  di, cx
        jle  fs_ordered
        xchg cx, di
fs_ordered:
        lds  bx, dword ptr [bp+0Eh]
        cmp  di, word ptr [bx]
        jge  fs_clip_right
        mov  di, word ptr [bx]
fs_clip_right:
        cmp  cx, word ptr [bx+4]
        jle  fs_clipped
        mov  cx, word ptr [bx+4]
fs_clipped:
        sub  cx, di
        jl   fs_done
        mov  dh, byte ptr [bp+0Ah]
        cmp  dh, byte ptr [bx+2]
        jb   fs_done
        cmp  dh, byte ptr [bx+6]
        ja   fs_done
        inc  cx
        xor  dl, dl
        add  di, dx
        shr  dx, 1
        shr  dx, 1
        add  di, dx
        mov  dx, word ptr [bx+8]
        mov  es, dx
        mov  al, byte ptr [bp+0Ch]
        cld
        rep  stosb
fs_done:
        pop  ds
        pop  es
        pop  di
        pop  bp
        retf
_driver_fillSpan endp

; 2d63:0a18  unsigned char vda_query(void) - INT 2Fh/1600h: Windows enhanced-mode version (AL)
        public _vda_query
_vda_query proc far
        push bp
        mov  bp, sp
        mov  ax, 1600h
        int  2Fh
        xor  ah, ah
        pop  bp
        retf
_vda_query endp

; 2d63:0a24  void driver_setMapFlagsRect(buf, x1, y1, x2, y2, mask)
;   OR `mask` into the words of an inclusive rectangle of the 148x60 map-flag grid
        public _driver_setMapFlagsRect
_driver_setMapFlagsRect proc far
        push bp
        mov  bp, sp
        push es
        push di
        les  di, dword ptr [bp+6]
        add  di, word ptr [bp+0Ah]
        add  di, word ptr [bp+0Ah]
        mov  ax, word ptr [bp+0Ch]
        mov  bx, MAP_ROW_BYTES
        mul  bx
        add  di, ax
        mov  cx, word ptr [bp+10h]
        sub  cx, word ptr [bp+0Ch]
        inc  cx
        mov  dx, word ptr [bp+0Eh]
        sub  dx, word ptr [bp+0Ah]
        inc  dx
        mov  si, di
        mov  ax, word ptr [bp+12h]
smf_row:
        push cx
        mov  cx, dx
smf_col:
        or   word ptr es:[di], ax
        add  di, 2
        loop smf_col
        pop  cx
        add  si, MAP_ROW_BYTES
        mov  di, si
        loop smf_row
        pop  di
        pop  es
        pop  bp
        retf
_driver_setMapFlagsRect endp

; 2d63:0a67  void driver_clearMapFlagsRect(buf, x1, y1, x2, y2, mask)
;   AND `mask` into the words of an inclusive rectangle of the 148x60 map-flag grid
        public _driver_clearMapFlagsRect
_driver_clearMapFlagsRect proc far
        push bp
        mov  bp, sp
        push es
        push di
        push si
        les  di, dword ptr [bp+6]
        add  di, word ptr [bp+0Ah]
        add  di, word ptr [bp+0Ah]
        mov  ax, word ptr [bp+0Ch]
        mov  bx, MAP_ROW_BYTES
        mul  bx
        add  di, ax
        mov  cx, word ptr [bp+10h]
        sub  cx, word ptr [bp+0Ch]
        inc  cx
        mov  dx, word ptr [bp+0Eh]
        sub  dx, word ptr [bp+0Ah]
        inc  dx
        mov  si, di
        mov  ax, word ptr [bp+12h]
cmf_row:
        push cx
        mov  cx, dx
cmf_col:
        and  word ptr es:[di], ax
        add  di, 2
        loop cmf_col
        pop  cx
        add  si, MAP_ROW_BYTES
        mov  di, si
        loop cmf_row
        pop  si
        pop  di
        pop  es
        pop  bp
        retf
_driver_clearMapFlagsRect endp

; 2d63:0aac  void driver_unrleScreen(src, dst) - FLI BRUN chunk: 200 byte-run lines
        public _driver_unrleScreen
_driver_unrleScreen proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        push bx
        push cx
        cld
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        mov  dx, di
        xor  ah, ah
        mov  bp, SCREEN_H
urs_row:
        mov  di, dx
        lodsb
        mov  bl, al
        test bl, bl
        jmp  urs_more
urs_packet:
        lodsb
        test al, al
        js   urs_literal
        mov  cx, ax
        lodsb
        rep  stosb
        dec  bl
        jne  urs_packet
        jmp  urs_next_row
urs_literal:
        neg  al
        mov  cx, ax
        rep  movsb
        dec  bl
urs_more:
        jne  urs_packet
urs_next_row:
        add  dx, SCREEN_W
        dec  bp
        jne  urs_row
        pop  cx
        pop  bx
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_driver_unrleScreen endp

; 2d63:0af7  void driver_unrleSprite(src, dst) - FLI LC chunk: first line, line count, delta lines
        public _driver_unrleSprite
_driver_unrleSprite proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        push bx
        push cx
        cld
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        lodsw
        mov  dx, SCREEN_W
        mul  dx
        add  di, ax
        lodsw
        mov  bp, ax
        mov  dx, di
        xor  ah, ah
usp_row:
        mov  di, dx
        lodsb
        mov  bl, al
        test bl, bl
        jmp  usp_more
usp_packet:
        lodsb
        add  di, ax
        lodsb
        test al, al
        js   usp_run
        mov  cx, ax
        rep  movsb
        dec  bl
        jne  usp_packet
        jmp  usp_next_row
usp_run:
        neg  al
        mov  cx, ax
        lodsb
        rep  stosb
        dec  bl
usp_more:
        jne  usp_packet
usp_next_row:
        add  dx, SCREEN_W
        dec  bp
        jne  usp_row
        pop  cx
        pop  bx
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_driver_unrleSprite endp

; 2d63:0b4d  void vgaDoSomethingWithPalette(int far *chunk) - FLI COLOR chunk straight to the DAC
        public _vgaDoSomethingWithPalette
_vgaDoSomethingWithPalette proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push di
        push cx
        push bx
        cld
        lds  si, dword ptr [bp+6]
        mov  di, 0
        lodsw
        mov  bx, ax
        test bx, bx
        jmp  pal_more
pal_packet:
        lodsb
        add  di, ax
        lodsb
        mov  cx, ax
        or   cx, cx
        jne  pal_colour
        mov  cx, 100h
pal_colour:
        mov  dx, DAC_WRITE_INDEX
        mov  ax, di
        out  dx, al
        inc  di
        inc  dx
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        lodsb
        out  dx, al
        loop pal_colour
        dec  bx
pal_more:
        jne  pal_packet
        pop  bx
        pop  cx
        pop  di
        pop  si
        pop  ds
        pop  bp
        retf
_vgaDoSomethingWithPalette endp

; 2d63:0b8b  void vgaWaitVerticalRetrace(void) - wait until vertical retrace is active
        public _vgaWaitVerticalRetrace
_vgaWaitVerticalRetrace proc far
        mov  dx, VGA_INPUT_STATUS
vr_wait:
        in   al, dx
        test al, 8
        je   vr_wait
        retf
_vgaWaitVerticalRetrace endp

; 2d63:0b94  void far *lowNibble(void far *p) - normalise a far pointer (offset 0..15)
        public _lowNibble
_lowNibble proc far
        push bp
        mov  bp, sp
        push cx
        mov  ax, word ptr [bp+6]
        mov  dx, word ptr [bp+8]
        mov  cl, 4
        shr  ax, cl
        add  dx, ax
        mov  ax, word ptr [bp+6]
        and  ax, 0Fh
        pop  cx
        pop  bp
        retf
_lowNibble endp

; 2d63:0bad  void driver_copyWords(src, dst, count) - copy `count` words
        public _driver_copyWords
_driver_copyWords proc far
        push bp
        mov  bp, sp
        push es
        push di
        push ds
        push si
        push cx
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        mov  cx, word ptr [bp+0Eh]
        cld
        rep  movsw
        pop  cx
        pop  si
        pop  ds
        pop  di
        pop  es
        pop  bp
        retf
_driver_copyWords endp

; 2d63:0bc8  void driver_zeroWords(dst, count) - clear `count` words
        public _driver_zeroWords
_driver_zeroWords proc far
        push bp
        mov  bp, sp
        push es
        push di
        push cx
        les  di, dword ptr [bp+6]
        mov  cx, word ptr [bp+0Ah]
        xor  ax, ax
        cld
        rep  stosw
        pop  cx
        pop  di
        pop  es
        pop  bp
        retf
_driver_zeroWords endp

; 2d63:0bde  void fli_readColorChunk(src, palette) - FLI COLOR chunk into a 768-byte palette buffer
        public _fli_readColorChunk
_fli_readColorChunk proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push di
        push cx
        push bx
        cld
        lds  si, dword ptr [bp+6]
        les  di, dword ptr [bp+0Ah]
        lodsw
        mov  bx, ax
        test bx, bx
        jmp  lp3_next
lp3_packet:
        lodsb
        add  di, ax
        add  di, ax
        add  di, ax
        lodsb
        or   al, al
        jne  lp3_count
        mov  ax, 100h
lp3_count:
        mov  cx, ax
        add  cx, ax
        add  cx, ax
        rep  movsb
        dec  bx
lp3_next:
        jne  lp3_packet
        pop  bx
        pop  cx
        pop  di
        pop  si
        pop  ds
        pop  bp
        retf
_fli_readColorChunk endp

OVC01ASM_TEXT ends
        end
