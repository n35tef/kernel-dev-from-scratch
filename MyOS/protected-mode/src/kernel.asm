[BITS 32]
global _start
global divzero_problem
global call_int
;global clear_int
extern kernel_main

CODE_SEG equ 0x08
DATA_SEG equ 0x10

_start:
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
  
  call kernel_main

  jmp $

divzero_problem:
  mov eax,0
  div eax

call_int:
  int 32

;clear_int:
;  iret

times 512-($ - $$) db 0
