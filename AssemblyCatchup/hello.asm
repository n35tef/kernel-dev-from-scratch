jmp main

message: 
  db 'Hellou', 0 ; 0 to terminate string db=data-bytes

print:
  mov ah, 0eh ; 0x0e - print *something* routine ?

.loop:
  lodsb
  cmp al, 0
  je .done
  int 10h ; bios interrupt to print to screen ?
  jmp .loop
.done:
  ret
main:
  mov si, message
  call print
  
ret
