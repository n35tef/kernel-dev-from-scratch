org 0  ;origin address
bits 16

  ;output character A to the screen
  ;Ralph Brown's interrupt list ctyme.com/intr/int.htm
  ;ctyme.com/intr/rb-0106.htm for more info
  ; osdev.org - amazing source for kernel dev

_start: ; bios parameter block - needed for usb boot (?)
  jmp short start
  nop

times 33 db 0

start:
  jmp 0x7c0:step2

step2:
  cli ; clear interrupts
  mov ax, 0x7c0
  mov ds, ax
  mov es, ax
  mov ax, 0x00
  mov ss, ax
  mov sp, 0x7c00
  sti ; enable interrupts

  ; read disk stuff
  mov ah, 2 ; read sector command
  mov al, 1 ; one sector to read
  mov ch, 0 ; cylinder low eight bits
  mov cl, 2 ; read sector two
  mov dh, 0 ; head number
  mov bx, buffer
  int 0x13  ; read disk interrupt
  jc error ; jump-carry if err set on read
  mov si, buffer
  call print
  jmp $

error:
  mov si, error_message
  call print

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

error_message: db 'Failed to load sector', 0

times 510-($ - $$) db 0 ;fill at least 510bytes of data
dw 0xAA55

buffer:
