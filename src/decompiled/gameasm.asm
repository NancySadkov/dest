; ---------------------------------------------------------------------------
; gameasm.asm - the game's hand-written assembly helpers, original 1000:0264..1000:0802.
;
; The original linked these into its first code segment next to the C runtime.  They keep all
; of their state in the code segment (the audio driver entry points, the XMS driver entry and
; block, the EMS handle and move structure, the 8-bit random generator and the INT 24h handler
; state), so they are transcribed instruction for instruction.
;
;   audio_init / audio_done      call the loaded audio driver's entry points (seg-10h:0200/0203)
;   xms_init / xmsFree           XMS: allocate the largest free block / release it
;   xms_copyFromBlock/ToBlock    XMS move (function 0Bh) between the block and conventional memory
;   stshInit_scan                XMS: resize the block (function 0Fh)
;   ems_init / ems_init2         EMS: allocate every free page ("EMMXXXX0" check first)
;   ems_memmove1 / ems_memmove2  EMS move (function 5700h) between the block and conventional memory
;   emsFree / ems_realloc        EMS: release / reallocate (function 51h) the block
;   rand8 / srand8               the game's 8-bit lagged-carry random generator
;   ioErrorHndlrInstall / ioErrorHndlr / ioErrorHndlrUninstall
;                                INT 24h critical-error handler that retries network errors
; ---------------------------------------------------------------------------

GAMEASM_TEXT segment byte public 'CODE'
        assume cs:GAMEASM_TEXT, ds:nothing, es:nothing

; ---- audio driver ---------------------------------------------------------
audio_init_vec  dw 0200h, 0             ; 1000:0264 far entry of the driver's init
audio_done_vec  dw 0203h, 0             ; 1000:0268 far entry of the driver's shutdown

; int audio_init(unsigned driverSeg) - 1 when the driver initialised
        public _audio_init
_audio_init proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, [bp+6]
        mov  es, ax
        sub  ax, 10h
        mov  word ptr cs:[audio_init_vec+2], ax
        call dword ptr cs:[audio_init_vec]
        or   ax, ax
        jz   ai_ok
        xor  ax, ax
        jmp  short ai_ret
ai_ok:  mov  ax, 1
ai_ret: pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_audio_init endp

; void audio_done(unsigned driverSeg)
        public _audio_done
_audio_done proc far
        push bp
        mov  bp, sp
        push es
        push ds
        push si
        push di
        mov  ax, [bp+6]
        sub  ax, 10h
        mov  word ptr cs:[audio_done_vec+2], ax
        call dword ptr cs:[audio_done_vec]
        pop  di
        pop  si
        pop  ds
        pop  es
        pop  bp
        retf
_audio_done endp

; ---- XMS ------------------------------------------------------------------
xms_entry       dw 0, 0                 ; 1000:02b1 XMS driver entry
xms_kb          dw 0                    ; 1000:02b5 size of the block in KB (0 = none)
xms_hnd         dw 0                    ; 1000:02b7 block handle
xms_move        label word              ; 1000:02b9 XMS move structure
xms_len         dw 0, 0                 ;   length
xms_srch        dw 0                    ;   source handle
xms_srco        dw 0, 0                 ;   source offset (or seg:ofs when the handle is 0)
xms_dsth        dw 0                    ;   destination handle
xms_dsto        dw 0, 0                 ;   destination offset

; unsigned long xms_init(void) - bytes in the allocated block (0 = no XMS)
        public _xms_init
_xms_init proc far
        push bp
        mov  bp, sp
        push ds
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  ax, 4300h
        int  2Fh
        cmp  al, 80h
        jnz  xi_fail
        mov  ax, 4310h
        int  2Fh
        mov  word ptr cs:[xms_entry], bx
        mov  word ptr cs:[xms_entry+2], es
        mov  ah, 8
        call dword ptr cs:[xms_entry]
        mov  word ptr cs:[xms_kb], ax
        or   ax, ax
        jz   xi_fail
        mov  dx, ax
        mov  ah, 9
        call dword ptr cs:[xms_entry]
        or   ax, ax
        jz   xi_fail
        mov  word ptr cs:[xms_hnd], dx
        mov  ax, word ptr cs:[xms_kb]
        mov  cl, 10
        shl  ax, cl
        mov  dx, word ptr cs:[xms_kb]
        mov  cl, 6
        shr  dx, cl
        pop  di
        pop  es
        pop  ds
        pop  bp
        retf
xi_fail:
        xor  ax, ax
        xor  dx, dx
        mov  word ptr cs:[xms_kb], ax
        pop  di
        pop  es
        pop  ds
        pop  bp
        retf
_xms_init endp

; void xms_copyFromBlock(void far *dst, long src, unsigned long count)
        public _xms_copyFromBlock
_xms_copyFromBlock proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  ax, word ptr cs:[xms_hnd]
        mov  word ptr cs:[xms_srch], ax
        mov  ax, [bp+0Ah]
        mov  dx, [bp+0Ch]
        mov  word ptr cs:[xms_srco], ax
        mov  word ptr cs:[xms_srco+2], dx
        mov  word ptr cs:[xms_dsth], 0
        mov  ax, [bp+6]
        mov  dx, [bp+8]
        mov  word ptr cs:[xms_dsto], ax
        mov  word ptr cs:[xms_dsto+2], dx
        mov  si, offset xms_move
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        test al, 1
        jz   xf_even
        ; odd length: move two bytes first, then the remaining (now even) length
        mov  word ptr cs:[xms_len], 2
        mov  word ptr cs:[xms_len+2], 0
        mov  ah, 0Bh
        call dword ptr cs:[xms_entry]
        add  word ptr cs:[xms_srco], 1
        adc  word ptr cs:[xms_srco+2], 0
        inc  word ptr cs:[xms_dsto]
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        sub  ax, 1
        sbb  dx, 0
        jnz  xf_even
        or   ax, ax
        jz   xf_done
xf_even:
        mov  word ptr cs:[xms_len], ax
        mov  word ptr cs:[xms_len+2], dx
        mov  ah, 0Bh
        call dword ptr cs:[xms_entry]
xf_done:
        pop  di
        pop  es
        pop  si
        pop  ds
        pop  bp
        retf
_xms_copyFromBlock endp

; void xms_copyToBlock(long dst, void far *src, unsigned long count)
        public _xms_copyToBlock
_xms_copyToBlock proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  word ptr cs:[xms_srch], 0
        mov  ax, [bp+0Ah]
        mov  dx, [bp+0Ch]
        mov  word ptr cs:[xms_srco], ax
        mov  word ptr cs:[xms_srco+2], dx
        mov  ax, word ptr cs:[xms_hnd]
        mov  word ptr cs:[xms_dsth], ax
        mov  ax, [bp+6]
        mov  dx, [bp+8]
        mov  word ptr cs:[xms_dsto], ax
        mov  word ptr cs:[xms_dsto+2], dx
        mov  si, offset xms_move
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        test al, 1
        jz   xt_even
        mov  word ptr cs:[xms_len], 2
        mov  word ptr cs:[xms_len+2], 0
        mov  ah, 0Bh
        call dword ptr cs:[xms_entry]
        inc  word ptr cs:[xms_srco]
        add  word ptr cs:[xms_dsto], 1
        adc  word ptr cs:[xms_dsto+2], 0
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        sub  ax, 1
        sbb  dx, 0
xt_even:
        mov  word ptr cs:[xms_len], ax
        mov  word ptr cs:[xms_len+2], dx
        mov  ah, 0Bh
        call dword ptr cs:[xms_entry]
        pop  di
        pop  es
        pop  si
        pop  ds
        pop  bp
        retf
_xms_copyToBlock endp

; void xmsFree(void)
        public _xmsFree
_xmsFree proc far
        push bp
        mov  bp, sp
        push ds
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  ax, word ptr cs:[xms_kb]
        or   ax, ax
        jz   xr_ret
        mov  ah, 0Ah
        mov  dx, word ptr cs:[xms_hnd]
        call dword ptr cs:[xms_entry]
xr_ret: pop  di
        pop  es
        pop  ds
        pop  bp
        retf
_xmsFree endp

; void stshInit_scan(unsigned long size) - shrink the XMS block to `size` bytes (KB rounded up)
        public _stshInit_scan
_stshInit_scan proc far
        push bp
        mov  bp, sp
        push ds
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  bx, [bp+6]
        add  bx, 3FFh
        mov  dx, [bp+8]
        adc  dx, 0
        mov  cx, 10
xs_shr: shr  dx, 1
        rcr  bx, 1
        loop xs_shr
        mov  word ptr cs:[xms_kb], bx
        mov  ah, 0Fh
        mov  dx, word ptr cs:[xms_hnd]
        call dword ptr cs:[xms_entry]
        pop  di
        pop  es
        pop  ds
        pop  bp
        retf
_stshInit_scan endp

; ---- EMS ------------------------------------------------------------------
ems_name        db 'EMMXXXX0', 0        ; 1000:04a8
ems_hnd         dw 0                    ; 1000:04b1 EMS handle (0 = none)

; unsigned long ems_init(void) - bytes in the allocated EMS block (0 = no EMS)
        public _ems_init
_ems_init proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        mov  dx, cs
        mov  ds, dx
        mov  dx, offset ems_name
        mov  ax, 3D00h
        int  21h
        jc   ei_fail
        mov  bx, ax
        mov  ax, 4400h
        int  21h
        jc   ei_close
        and  dx, 80h
        jz   ei_close
        mov  ax, 4407h
        int  21h
        jc   ei_close
        or   al, al
        jz   ei_close
        mov  ah, 3Eh
        int  21h
        jc   ei_fail
        mov  ah, 40h
        int  67h
        or   ah, ah
        jnz  ei_fail
        mov  ah, 46h
        int  67h
        or   ah, ah
        jnz  ei_fail
        cmp  al, 40h
        jb   ei_fail
        mov  ah, 42h
        int  67h
        or   ah, ah
        jnz  ei_fail
        or   bx, bx
        jz   ei_fail
        mov  ah, 43h
        int  67h
        or   ah, ah
        jnz  ei_fail
        mov  word ptr cs:[ems_hnd], dx
        mov  ax, bx
        xor  dx, dx
        mov  cx, 14
ei_shl: shl  ax, 1
        rcl  dx, 1
        loop ei_shl
        jmp  short ei_ret
ei_close:
        mov  ah, 3Eh
        int  21h
ei_fail:
        xor  ax, ax
        xor  dx, dx
ei_ret: pop  ds
        pop  di
        pop  si
        mov  sp, bp
        pop  bp
        retf
_ems_init endp

; unsigned long ems_init2(void) - as ems_init, preserving BX across the allocation call
        public _ems_init2
_ems_init2 proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        mov  dx, cs
        mov  ds, dx
        mov  dx, offset ems_name
        mov  ax, 3D00h
        int  21h
        jc   e2_fail
        mov  bx, ax
        mov  ax, 4400h
        int  21h
        jc   e2_close
        and  dx, 80h
        jz   e2_close
        mov  ax, 4407h
        int  21h
        jc   e2_close
        or   al, al
        jz   e2_close
        mov  ah, 3Eh
        int  21h
        jc   e2_fail
        mov  ah, 40h
        int  67h
        or   ah, ah
        jnz  e2_fail
        mov  ah, 46h
        int  67h
        or   ah, ah
        jnz  e2_fail
        cmp  al, 40h
        jb   e2_fail
        mov  ah, 42h
        int  67h
        or   ah, ah
        jnz  e2_fail
        or   bx, bx
        jz   e2_fail
        mov  ah, 43h
        push bx
        int  67h
        pop  bx
        or   ah, ah
        jnz  e2_fail
        mov  word ptr cs:[ems_hnd], dx
        mov  ax, bx
        xor  dx, dx
        mov  cx, 14
e2_shl: shl  ax, 1
        rcl  dx, 1
        loop e2_shl
        jmp  short e2_ret
e2_close:
        mov  ah, 3Eh
        int  21h
e2_fail:
        xor  ax, ax
        xor  dx, dx
e2_ret: pop  ds
        pop  di
        pop  si
        mov  sp, bp
        pop  bp
        retf
_ems_init2 endp

ems_move        label byte              ; 1000:05b3 EMS move-memory-region structure
ems_len         dw 0, 0                 ;   region length
ems_srct        db 0                    ;   source type (0 conventional, 1 expanded)
ems_srch        dw 0                    ;   source handle
ems_srco        dw 0                    ;   source offset (in the page for EMS)
ems_srcs        dw 0                    ;   source segment (or logical page)
ems_dstt        db 0                    ;   destination type
ems_dsth        dw 0                    ;   destination handle
ems_dsto        dw 0                    ;   destination offset
ems_dsts        dw 0                    ;   destination segment (or logical page)

; void ems_memmove1(void far *dst, long src, unsigned long count) - EMS block -> memory
        public _ems_memmove1
_ems_memmove1 proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  byte ptr cs:[ems_srct], 1
        mov  ax, word ptr cs:[ems_hnd]
        mov  word ptr cs:[ems_srch], ax
        mov  ax, [bp+0Ah]
        mov  dx, [bp+0Ch]
        shl  ax, 1                      ; DX = logical page (src / 16 KB),
        rcl  dx, 1                      ; AX = offset in the page
        shl  ax, 1
        rcl  dx, 1
        mov  cl, 2
        shr  ax, cl
        mov  word ptr cs:[ems_srco], ax
        mov  word ptr cs:[ems_srcs], dx
        mov  byte ptr cs:[ems_dstt], 0
        mov  word ptr cs:[ems_dsth], 0
        mov  ax, [bp+6]
        mov  dx, [bp+8]
        mov  word ptr cs:[ems_dsto], ax
        mov  word ptr cs:[ems_dsts], dx
        mov  si, offset ems_move
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        mov  word ptr cs:[ems_len], ax
        mov  word ptr cs:[ems_len+2], dx
        mov  ax, 5700h
        int  67h
        pop  di
        pop  es
        pop  si
        pop  ds
        pop  bp
        retf
_ems_memmove1 endp

; void ems_memmove2(long dst, void far *src, unsigned long count) - memory -> EMS block
        public _ems_memmove2
_ems_memmove2 proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  byte ptr cs:[ems_srct], 0
        mov  word ptr cs:[ems_srch], 0
        mov  ax, [bp+0Ah]
        mov  dx, [bp+0Ch]
        mov  word ptr cs:[ems_srco], ax
        mov  word ptr cs:[ems_srcs], dx
        mov  byte ptr cs:[ems_dstt], 1
        mov  ax, word ptr cs:[ems_hnd]
        mov  word ptr cs:[ems_dsth], ax
        mov  ax, [bp+6]
        mov  dx, [bp+8]
        shl  ax, 1
        rcl  dx, 1
        shl  ax, 1
        rcl  dx, 1
        mov  cl, 2
        shr  ax, cl
        mov  word ptr cs:[ems_dsto], ax
        mov  word ptr cs:[ems_dsts], dx
        mov  si, offset ems_move
        mov  ax, [bp+0Eh]
        mov  dx, [bp+10h]
        mov  word ptr cs:[ems_len], ax
        mov  word ptr cs:[ems_len+2], dx
        mov  ax, 5700h
        int  67h
        pop  di
        pop  es
        pop  si
        pop  ds
        pop  bp
        retf
_ems_memmove2 endp

; void emsFree(void)
        public _emsFree
_emsFree proc far
        push bp
        mov  bp, sp
        push ds
        push si
        push es
        push di
        mov  dx, cs
        mov  ds, dx
        mov  dx, word ptr cs:[ems_hnd]
        or   dx, dx
        jz   ef_ret
        mov  ah, 45h
        int  67h
        mov  word ptr cs:[ems_hnd], 0
ef_ret: pop  di
        pop  es
        pop  si
        pop  ds
        pop  bp
        retf
_emsFree endp

; void ems_realloc(unsigned long size) - resize the EMS block to `size` bytes (pages rounded up)
        public _ems_realloc
_ems_realloc proc far
        push bp
        mov  bp, sp
        push ds
        push es
        push di
        mov  ax, cs
        mov  ds, ax
        mov  ax, [bp+6]
        mov  dx, [bp+8]
        add  ax, 3FFFh
        adc  dx, 0
        shl  ax, 1
        rcl  dx, 1
        shl  ax, 1
        rcl  dx, 1
        mov  bx, dx
        mov  ah, 51h
        mov  dx, word ptr cs:[ems_hnd]
        int  67h
        pop  di
        pop  es
        pop  ds
        pop  bp
        retf
_ems_realloc endp

; ---- random numbers -------------------------------------------------------
rnd_out         db 0                    ; 1000:06f2 last result
rnd_state       db 5 dup (0)            ; 1000:06f3..06f7 shift register (06f7 is the feedback tap)

; unsigned char rand8(void)
        public _rand8
_rand8 proc far
        push bp
        mov  bp, sp
        push si
        push di
        push es
        push ds
        push cx
        stc
        mov  al, byte ptr cs:[rnd_state]
        adc  al, byte ptr cs:[rnd_state+3]
        adc  al, byte ptr cs:[rnd_state+4]
        mov  byte ptr cs:[rnd_out], al
        std
        mov  cx, 5
        mov  ax, cs
        mov  es, ax
        mov  ds, ax
        mov  si, offset rnd_state+3
        mov  di, si
        inc  di
        rep  movsb
        mov  al, byte ptr cs:[rnd_out]
        pop  cx
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  bp
        retf
_rand8 endp

; void srand8(unsigned long seed)
        public _srand8
_srand8 proc far
        push bp
        mov  bp, sp
        mov  al, [bp+6]
        xor  al, 55h
        mov  byte ptr cs:[rnd_state], al
        xor  al, 55h
        mov  al, [bp+7]
        xor  al, 55h
        mov  byte ptr cs:[rnd_state+1], al
        mov  al, [bp+8]
        xor  al, 55h
        mov  byte ptr cs:[rnd_state+2], al
        mov  al, [bp+9]
        xor  al, 55h
        mov  byte ptr cs:[rnd_state+3], al
        xor  al, al
        mov  byte ptr cs:[rnd_out], al
        mov  byte ptr cs:[rnd_state+4], al
        mov  cx, 200
sr_mix: push cs
        call near ptr _rand8
        loop sr_mix
        pop  bp
        retf
_srand8 endp

; ---- INT 24h critical-error handler ----------------------------------------
ioerr_retry     db 0                    ; 1000:076e network-busy retries left
                db 0
ioerr_code      dw 0                    ; 1000:0770 extended error code of the last failure
ioerr_saved     dw 0, 0                 ; 1000:0772 the previous INT 24h vector

; void ioErrorHndlrInstall(void)
        public _ioErrorHndlrInstall
_ioErrorHndlrInstall proc far
        push bp
        mov  bp, sp
        push ds
        push es
        mov  ax, 3524h
        int  21h
        mov  word ptr cs:[ioerr_saved], bx
        mov  word ptr cs:[ioerr_saved+2], es
        mov  ax, cs
        mov  ds, ax
        mov  dx, offset _ioErrorHndlr
        mov  ax, 2524h
        int  21h
        mov  word ptr cs:[ioerr_code], 0
        mov  byte ptr cs:[ioerr_retry], 5
        pop  es
        pop  ds
        pop  bp
        retf
_ioErrorHndlrInstall endp

; INT 24h: fail sharing violations (20h), retry network busy (37h) up to five times, chain the
; rest to the previous handler.
        public _ioErrorHndlr
_ioErrorHndlr proc far
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        push bp
        push ds
        push es
        mov  ah, 59h
        xor  bx, bx
        int  21h
        pop  es
        pop  ds
        pop  bp
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        mov  word ptr cs:[ioerr_code], ax
        cmp  ax, 20h
        je   ie_fail
        cmp  byte ptr cs:[ioerr_retry], 0
        je   ie_chain
        cmp  ax, 37h
        jne  ie_chain
        dec  byte ptr cs:[ioerr_retry]
        pop  ax
        mov  al, 1                      ; retry
        iret
ie_fail:
        pop  ax
        mov  al, 3                      ; fail the call
        iret
ie_chain:
        pop  ax
        jmp  dword ptr cs:[ioerr_saved]
_ioErrorHndlr endp

; unsigned ioErrorHndlrUninstall(void) - restore the vector, return the recorded error code
        public _ioErrorHndlrUninstall
_ioErrorHndlrUninstall proc far
        push bp
        mov  bp, sp
        push ds
        push es
        mov  ds, word ptr cs:[ioerr_saved+2]
        mov  dx, word ptr cs:[ioerr_saved]
        mov  ax, 2524h
        int  21h
        mov  ax, word ptr cs:[ioerr_code]
        pop  es
        pop  ds
        pop  bp
        retf
_ioErrorHndlrUninstall endp

GAMEASM_TEXT ends
        end
