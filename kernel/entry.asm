; MyOS x86_64 kernel entry stub.
; The future bootloader integration must enter this symbol in 64-bit mode.

BITS 64
DEFAULT REL

SECTION .text
GLOBAL _start
EXTERN kernel_main

_start:
    cli
    cld

    ; Provide a small, aligned stack owned by the kernel.
    lea rsp, [rel stack_top]
    and rsp, -16

    call kernel_main

.halt:
    hlt
    jmp .halt

SECTION .bss
ALIGN 16
stack_bottom:
    resb 16384
stack_top:
