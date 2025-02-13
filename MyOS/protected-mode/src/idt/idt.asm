section .asm
extern int21h_handler
extern no_interrupt_handler
extern isr80h_handler

global idt_load
global int21h
global no_interrupt
global enable_interrupts
global disable_interrupts
global isr80h_wrapper


enable_interrupts:
    sti
    ret

disable_interrupts:
    cli
    ret
idt_load:
    push ebp
    mov ebp, esp

    mov ebx, [ebp+8] ; point to first arg passed
    lidt [ebx]

    pop ebp
    ret

int21h:
    pushad
    call int21h_handler
    popad
    iret

no_interrupt:
    pushad
    call no_interrupt_handler
    popad
    iret

isr80h_wrapper:
    ; interrupt frame start
    ; already pushed by the cpu upon entry to interrupt
    ; uint32_t ip, uint32_cs, uint32_t flags, uint32_t sp, uint32_t ss
    
    ; push general purpose registers to the stack
    pushad

    ;interrupt frame end

    ; push stack pointer to that we are pointing to the interrupt frame
    push esp

    ; eax holds command
    push eax
    call isr80h_handler
    mov dword[tmp_res], eax
    add esp, 8

    ; restore general purpose
    popad
    mov eax, [tmp_res]
    iretd


section .data
; Stores the return result from isr80h_handler
tmp_res:
    dd 0