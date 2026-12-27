#ifndef PDP11_H
#define PDP11_H
#include <setjmp.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;

enum { V7_SIGINT = 2, V7_SIGQUIT = 3, V7_SIGILL = 4, V7_SIGTRAP = 5, V7_SIGIOT = 6, V7_SIGEMT = 7,
       V7_SIGBUS = 10, V7_SIGSEGV = 11 };

extern u16 r[8], pc_instruction;
extern int N, Z, V, C, separes;
extern u8 mem_i[65536], mem_d[65536];
extern u32 brk_haut, pile_bas;
extern jmp_buf faute;

void cpu_pas(void);
u16 lit_d(u16 a);
void ecrit_d(u16 a, u16 v);
void appel_systeme(int num);
#endif
