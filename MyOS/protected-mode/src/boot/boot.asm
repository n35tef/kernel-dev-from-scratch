ORG 0x7c00  ;origin address
BITS 16

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start


_start:
  jmp short start
  nop

times 33 db 0

start:
  jmp 0:step2

step2:
  cli ; clear interrupts
  mov ax, 0x0
  mov ds, ax
  mov es, ax
  mov ss, ax
  mov sp, 0x7c00
  sti ; enable interrupts

.load_protected:
  cli
  lgdt[gdt_descriptor]
  mov eax, cr0
  or  eax, 0x1
  mov cr0, eax
  jmp CODE_SEG:load32

; global descriptor table - see osdev.org/global_descriptor_table
gdt_start:
gdt_null:
  dd 0x0
  dd 0x0

; default values
gdt_code: ; CS should point to this
  dw 0xffff
  dw 0
  db 0
  db 0x9a
  db 11001111b
  db 0

gdt_data: ; DS, SS, ES, FS, GS should point to this
  dw 0xffff
  dw 0
  db 0
  db 0x92
  db 11001111b
  db 0

gdt_end:

gdt_descriptor:
  dw gdt_end - gdt_start-1 ; size
  dd gdt_start

[BITS 32]
load32:
  mov eax, 1
  mov ecx, 100
  mov edi, 0x0100000
  call ata_lba_read
  jmp CODE_SEG:0x0100000

ata_lba_read:
  mov ebx, eax ; Backup the LBA
  ; send the highest 8 bits of the lba to hard disk controller
  shr eax, 24
  or eax, 0xe0 ; Select the master drive
  mov dx, 0x1f6
  out dx, al
  ; finished sending the highest 8 bits of the lba

  ; send the total sectors to read
  mov eax, ecx
  mov dx, 0x1f2
  out dx, al
  ; Finished the total sectors to read

  ; Send more bits of the LBA
  mov eax, ebx ; restore the backup LBA
  mov dx, 0x1f3
  out dx, al
  ; Finished sending more bits


  ; Send more bits of the LBA
  mov dx, 0x1f4
  mov eax, ebx ; Restore the backup lBA
  shr eax, 8
  out dx, al
  ; Finished sending more bits

  ; Send upper 16 bits of the LBA
  mov dx, 0x1f5
  mov eax, ebx
  shr eax, 16
  out dx, al
  ; Finished sending upper 16 bits of the LBA

  mov dx, 0x1f7
  mov al, 0x20
  out dx, al

; read all sectors into memory
.next_sector:
  push ecx

; check if we need to read
.try_again:
  mov dx, 0x1f7
  in al, dx
  test al, 8
  jz .try_again

  ; we need to read 256 words at a time
  mov ecx, 256
  mov dx, 0x1f0
  rep insw
  pop ecx
  loop .next_sector
  ; End of reading sectors into memory
  ret


times 510-($ - $$) db 0 ;fill at least 510bytes of data
dw 0xAA55

buffer:
