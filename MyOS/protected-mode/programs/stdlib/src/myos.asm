[BITS 32]

section .asm


global myos_exit:function
global print:function
global myos_getkey:function
global myos_putchar:function
global myos_malloc:function
global myos_free:function
global myos_process_load_start:function
global myos_system:function
global myos_process_get_args:function


; void myos_exit();
myos_exit:
    push ebp
    mov ebp, esp
    mov eax, 0 ; getkey command
    int 0x80
    pop ebp
    ret

; void print(const char *msg)
print:
    push ebp
    mov ebp, esp
    push dword[ebp+8]
    mov eax, 1 ; print command
    int 0x80
    add esp, 4
    pop ebp
    ret

; int getkey()
myos_getkey:
    push ebp
    mov ebp, esp
    mov eax, 2 ; getkey command
    int 0x80
    pop ebp
    ret

myos_putchar:
    push ebp
    mov ebp, esp
    mov eax, 3 ; putchar command
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret

; void *myos_malloc(size_t size)
myos_malloc:
    push ebp
    mov ebp, esp
    mov eax, 4 ; command malloc
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret

myos_free:
    push ebp
    mov ebp, esp
    mov eax, 5; command free
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret
; void myos_process_load_start(const char *filename)
myos_process_load_start:
    push ebp
    mov ebp, esp
    mov eax, 6; command process load start
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret

; int myos_system(command_arg_t *args)
myos_system:
    push ebp
    mov ebp, esp
    mov eax, 7; command get args
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret

; void myos_process_get_args(process_args_t *args)
myos_process_get_args:
    push ebp
    mov ebp, esp
    mov eax, 8; command get args
    push dword[ebp+8]
    int 0x80
    add esp, 4
    pop ebp
    ret