; ---------------------------------------------------------------------------
; INT 24h critical-error handler, recovered from 1000:07a7.
;
; This has to be a *naked* procedure: an INT 24h handler returns with IRET and hands DOS the
; action code in AL, so the saved AX is deliberately popped before AL is set (the compiler's
; normal prologue/epilogue - and its `interrupt` attribute, which restores AX - cannot express
; that).  All state lives in this code segment, exactly like the original's cs:[0x76e] /
; [0x770] / [0x772], because the handler runs with DOS's DS.
;
;   1000:07a7  push ax,bx,cx,dx,si,di,bp,ds,es
;   1000:07b0  mov ah,59h / xor bx,bx / int 21h      ; DOS: get extended error
;   1000:0796  mov word cs:[0x770],0    ; clear the recorded error code
;   1000:079d  mov byte cs:[0x76e],5    ; retry counter
;   1000:07b6  pop es,ds,bp,di,si,dx,cx,bx
;   1000:07be  mov cs:[0x770],ax                     ; error code
;   1000:07c2  cmp ax,20h / je fail
;   1000:07c7  cmp byte cs:[0x76e],0 / je chain      ; retry counter
;   1000:07cf  cmp ax,37h / jne chain
;   1000:07d4  dec byte cs:[0x76e] / pop ax / mov al,1 / iret
;   1000:07dd  fail: pop ax / mov al,3 / iret
;   1000:07e1  chain: pop ax / ljmp cs:[0x772]
; ---------------------------------------------------------------------------

IOERR_TEXT segment byte public 'CODE'
    assume cs:IOERR_TEXT

; Install: save the current INT 24h vector, point INT 24h at _ioErrorHndlr, retry := 5.
    public _ioErrInstall
_ioErrInstall proc far
    push bp
    mov  bp, sp
    push ds
    mov  ax, 3524h
    int  21h
    mov  word ptr cs:[ioerr_saved], bx
    mov  word ptr cs:[ioerr_saved+2], es
    push cs
    pop  ds
    mov  dx, offset _ioErrorHndlr
    mov  ax, 2524h
    int  21h
    pop  ds
    mov  word ptr cs:[ioerr_word], 0    ; 1000:0796 - clear the recorded error code
    mov  byte ptr cs:[ioerr_retry], 5   ; 1000:079d - retry counter
    pop  bp
    retf
_ioErrInstall endp

; Uninstall: restore the saved vector, return the error code the handler recorded.
    public _ioErrUninstall
_ioErrUninstall proc far
    push bp
    mov  bp, sp
    push ds
    mov  dx, word ptr cs:[ioerr_saved]
    mov  ax, word ptr cs:[ioerr_saved+2]
    mov  ds, ax
    mov  ax, 2524h
    int  21h
    pop  ds
    mov  ax, word ptr cs:[ioerr_word]
    pop  bp
    retf
_ioErrUninstall endp

; The handler itself.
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
    mov  word ptr cs:[ioerr_word], ax
    cmp  ax, 20h
    je   iof_fail
    cmp  byte ptr cs:[ioerr_retry], 0
    je   iof_chain
    cmp  ax, 37h
    jne  iof_chain
    dec  byte ptr cs:[ioerr_retry]
    pop  ax
    mov  al, 1
    iret
iof_fail:
    pop  ax
    mov  al, 3
    iret
iof_chain:
    pop  ax
    jmp  dword ptr cs:[ioerr_saved]
_ioErrorHndlr endp

ioerr_word  dw 0
ioerr_retry db 5
ioerr_saved dd 0

IOERR_TEXT ends
    end
