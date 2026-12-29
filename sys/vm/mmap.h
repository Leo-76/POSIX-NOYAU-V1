/* les regions d'un processus : ce que sys/bsd/kern/kern_mman.c en utilise */
#ifndef MMAP_H
#define MMAP_H
#include "k.h"

#define HAUT(x) (((x) + PAGE - 1) & ~(PAGE - 1))
/* sys/vm/mmap/protege_suid.c */
struct region *region_libre(void), *region_de(u64 va);
int region_couverte(u64 a, u64 b), region_coupe(u64 va), region_libre_entre(u64 a, u64 b);
void region_retire(u64 a, u64 b);
u64 region_cherche_place(u64 n);
int region_pose_partagee(struct region *r, u64 va), region_prot_partagee(struct region *r);
#endif
