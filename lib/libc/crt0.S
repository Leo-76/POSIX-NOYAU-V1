.section .text.start,"ax"
.global _start
_start:
    call __init_fil
    mov (%rsp), %rdi              /* argc */
    lea 8(%rsp), %rsi             /* argv */
    lea 16(%rsp,%rdi,8), %rdx     /* envp */
    mov %rdx, environ(%rip)
    and $-16, %rsp
    call main
    mov %eax, %edi
    call exit
.global __retour_signal
__retour_signal:
    mov $15, %rax                 /* sigreturn */
    int $0x80
