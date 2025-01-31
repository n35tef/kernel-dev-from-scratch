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
  mov ax, DATA_SEG
  mov ds, ax
  mov es, ax
  mov fs, ax
  mov gs, ax
  mov ss, ax
  mov ebp, 0x00200000
  mov esp, ebp

  ; enable A20 line
  in al, 0x92
  or al, 2
  out 0x92, al

  jmp $

times 510-($ - $$) db 0 ;fill at least 510bytes of data
dw 0xAA55

buffer:
