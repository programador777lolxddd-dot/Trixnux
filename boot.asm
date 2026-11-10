[bits 32]
section .multiboot progbits alloc align=4
align 4
    dd 0x1BADB002
    dd 0x00000007
    dd -(0x1BADB002 + 0x07)
    dd 0,0,0,0,0
    dd 0
    dd 800
    dd 600
    dd 32

section .bss
align 16
stack_bottom: resb 16384
stack_top:

section .text
global _start
extern kernel_main
_start:
    mov esp, stack_top
    push ebx
    push eax
    call kernel_main
    cli
.hang: hlt
    jmp .hang
