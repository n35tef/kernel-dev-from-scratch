org 0x7c00
bits 16
jmp short start
nop
OEMLabel db "Example "
BytesPerSector dw 512
SectorsPerCluster db 1
ReservedForBoot dw 1
NumberOfFats db 2
RootDirEntries dw 224

start:
  cli
  mov si, msg
  mov ah, 0x0e
.loop:
  lodsb
  or al, al
  jz .halt
  int 0x10
  jmp .loop

.halt:
  hlt
msg: db "Hello worlds", 0

times 510 - ($ - $$) db 0
db 0x55
db 0xaa
