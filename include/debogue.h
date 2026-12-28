/* ptrace et profil : partages entre le noyau, adb et prof */
#ifndef DEBOGUE_H
#define DEBOGUE_H

#define PT_TRACEME 0
#define PT_PEEK 2               /* lit 8 octets a adr, les rend dans *(unsigned long *)donnee */
#define PT_POKE 5               /* ecrit les 8 octets de donnee a adr */
#define PT_CONT 7               /* donnee : signal a livrer, 0 aucun */
#define PT_KILL 8
#define PT_STEP 9
#define PT_GETREGS 12
#define PT_SETREGS 13

struct regs {                   /* dans l'ordre du cadre du noyau */
    unsigned long r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    unsigned long vec, err, rip, cs, rflags, rsp, ss;
};
/* un releve de profil : "OSPPROF1" puis des couples (adresse, nombre de tics), 32 octets par case */
#define PROF_MAGIE "OSPPROF1"
#define PROF_CASE 32
struct prof_case { unsigned adresse, nombre; };
#endif
