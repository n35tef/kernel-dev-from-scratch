org 0x00
bits 16

; adjust segment registers
cli
mov ax, 0x07c0
mov ds, ax
mov es, ax
mov fs, ax
mov gs, ax

; create stack
mov ax, 0x0000
mov ss, ax
mov sp, 0xffff
sti

mov si, msgHello
call displayMsg
mov si, msgEnd
call displayMsg
hlt

displayMsg:
  lodsb
  or al, al ; test for NULL char
  jz .done
  mov ah, 0x0e ; bios teletype xD
  mov bh, 0x00 ; display page 0
  mov bl, 0x07 ; text attribute
  int 0x10 ; invoke bios
  jmp displayMsg
.done:
  ret

; data section
msgHello db 0x0d, 0x0a, "Hello worlds", 0x0d, 0x0a, 0x00
msgEnd db 0x0d, 0x0a, "Thats all folks", 0x0d, 0x0a, 0x00

; asm signature
times 510-($-$$) db 0
dw 0xaa55
  

