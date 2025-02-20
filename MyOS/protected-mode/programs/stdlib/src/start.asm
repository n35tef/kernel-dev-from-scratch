[BITS 32]

section .asm

global _start
extern c_start
extern myos_exit

_start:
    call c_start
    call myos_exit
    ret
; _loop:

;     call getkey
;     push eax
;     mov eax, 3 ; command putchar
;     int 0x80
;     add esp, 4
;     jmp _loop

; getkey:
;     mov eax, 2 ; command getkey
;     int 0x80
;     cmp eax, 0
;     je getkey
;     ret

; section .data
; message: db 'talking to kernel', 0