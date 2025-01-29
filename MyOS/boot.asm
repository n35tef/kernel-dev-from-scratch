ORG 0X7c00  ;origin address
BITS 16 ;we are using 16bits asm code

  ;output character A to the screen
  ;Ralph Brown's interrupt list ctyme.com/intr/int.htm
  ;ctyme.com/intr/rb-0106.htm for more info
start:
  mov si, message
  call print
  jmp $

print:
  mov bx, 0
.loop:
  lodsb
  cmp al, 0
  je .done
  call print_char
  jmp .loop

.done:       ;sub-label
  ret

print_char:
  mov ah, 0eh
  int 0x10 ;calling BIOS routine
  ret

message: db 'Hello worlds!', 0

times 510-($ - $$) db 0 ;fill at least 510bytes of data
dw 0xAA55 ;intel machine is little-endian - will be 55aa in memory
