[bits 32]
org 0x40000000
start:
    mov eax, 0
    mov ebx, msg1
    int 0x80

    mov eax, 0
    mov ebx, msg2
    int 0x80

    mov dword [0], 0xDEADBEEF

    mov eax, 1
    int 0x80

msg1: db "Hola desde ring 3!", 10, 0
msg2: db "Provocando page fault...", 10, 0
