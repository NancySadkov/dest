; ---------------------------------------------------------------------------
; mouseasm.asm - the mouse driver glue, original 138e:0002..138e:01ca (module "mouse").
;
; Hand-written assembly that keeps its state in the code segment: the INT 33h event handler
; switches to a private 256-byte stack in this segment and reloads DS from a slot that
; miceInitDriver patches, so the routines are transcribed instruction for instruction.
;
;   miceHandler      INT 33h user event handler (button press/release, mask 3)
;   miceInitDriver   reset the driver, set the ranges and the mickey ratio, install the handler
;   blitTillAlpha    copy a row, skipping colour-0 (transparent) bytes
;
; The three data words replace the placeholders GMiceDS / GMiceSS / GMiceSP (stmiss.c), which
; the original kept here at 138e:0102 / 0104 / 0106.
; ---------------------------------------------------------------------------

MICE_EVENT_MASK equ 3                   ; call the handler on left/right button presses
MICE_X_MAX      equ 27Fh                ; horizontal range 0..639 (2 units per pixel)
MICE_Y_MAX      equ 0C7h                ; vertical range 0..199
MICE_MICKEY_X   equ 0Ch                 ; mickeys per 8 pixels
MICE_MICKEY_Y   equ 16h

        extrn _videoMiceEvent:far

MOUSE_TEXT segment byte public 'CODE'
        assume cs:MOUSE_TEXT, ds:nothing, es:nothing

mice_stack      db 256 dup (0)          ; 138e:0002 the handler's private stack
mice_ds         dw 0                    ; 138e:0102 the game's DGROUP, set by miceInitDriver
mice_ss         dw 0                    ; 138e:0104 the interrupted stack, saved by the handler
mice_sp         dw 0                    ; 138e:0106

; INT 33h event handler: AX = condition mask, BX = buttons, CX = x, DX = y.
; Calls videoMiceEvent(x, y, mask) on the private stack with the game's DS.
        public _miceHandler
_miceHandler proc far
        cli
        push ax
        push bx
        push cx
        push dx
        push di
        push si
        push ds
        push es
        test al, MICE_EVENT_MASK
        je   mh_done
        mov  word ptr cs:[mice_ss], ss
        mov  word ptr cs:[mice_sp], sp
        mov  bx, offset mice_stack
        add  bx, 0FEh
        push cs
        pop  ss
        mov  sp, bx
        mov  ds, word ptr cs:[mice_ds]
        push ax
        push dx
        push cx
        call _videoMiceEvent
        mov  ss, word ptr cs:[mice_ss]
        mov  sp, word ptr cs:[mice_sp]
mh_done:
        pop  es
        pop  ds
        pop  si
        pop  di
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        sti
        retf
_miceHandler endp

; int miceInitDriver(void) - 0 when a mouse driver is present and set up, 1 otherwise
        public _miceInitDriver
_miceInitDriver proc far
        push bp
        mov  bp, sp
        push bx
        push cx
        push dx
        push si
        push di
        push es
        push ds
        mov  word ptr cs:[mice_ds], ds
        xor  ax, ax                     ; reset driver
        int  33h
        cmp  ax, 0FFFFh
        jne  mi_fail
        mov  ax, 7                      ; horizontal range
        xor  cx, cx
        mov  dx, MICE_X_MAX
        int  33h
        mov  ax, 8                      ; vertical range
        xor  cx, cx
        mov  dx, MICE_Y_MAX
        int  33h
        mov  ax, 0Fh                    ; mickey/pixel ratio
        mov  cx, MICE_MICKEY_X
        mov  dx, MICE_MICKEY_Y
        int  33h
        push cs                         ; user event handler ES:DX
        pop  es
        mov  dx, offset _miceHandler
        mov  ax, 0Ch
        mov  cx, MICE_EVENT_MASK
        int  33h
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        xor  ax, ax
        pop  bp
        retf
mi_fail:
        pop  ds
        pop  es
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        mov  ax, 1
        pop  bp
        retf
_miceInitDriver endp

; void blitTillAlpha(unsigned char far *dst, unsigned char far *src, unsigned size)
; Copies `size` bytes, leaving the destination byte alone where the source byte is 0.
        public _blitTillAlpha
_blitTillAlpha proc far
        push bp
        mov  bp, sp
        push si
        push di
        push ds
        push es
        cld
        lds  si, [bp+0Ah]
        les  di, [bp+6]
        mov  cx, [bp+0Eh]
bta_next:
        lodsb
        or   al, al
        je   bta_skip
        stosb
        loop bta_next
        jmp  bta_done
bta_skip:
        inc  di
        loop bta_next
bta_done:
        pop  es
        pop  ds
        pop  di
        pop  si
        pop  bp
        retf
_blitTillAlpha endp

MOUSE_TEXT ends
        end
