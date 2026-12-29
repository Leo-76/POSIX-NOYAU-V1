.section .text.start,"ax"
.global _start
_start:
    call __init_fil
    mov (%rsp), %rdi              /* argc */
    lea 8(%rsp), %rsi             /* argv */
    lea 16(%rsp,%rdi,8), %rdx     /* envp */
    mov %rdx, environ(%rip)
    mov (%rsi), %rax              /* argv[0], nul si argc vaut 0 */
    mov %rax, __nom_prog(%rip)
    and $-16, %rsp
    call main
    mov %eax, %edi
    call exit
.global __retour_signal
__retour_signal:
    mov $15, %rax                 /* sigreturn */
    int $0x80
.section .bss
.balign 8
.global __nom_prog
__nom_prog: .quad 0
