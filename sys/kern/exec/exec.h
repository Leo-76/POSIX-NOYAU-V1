/* chargement d'un executable : ce que sys/bsd/kern/kern_exec.c en utilise */
#ifndef EXEC_H
#define EXEC_H
#include "k.h"

/* les chaines des arguments sont d'abord rassemblees dans le noyau */
struct exec_args { char buf[ARG_MAX]; int n, argc, envc; };
extern struct exec_args exec_args;          /* noyau non preemptible et aucune attente pendant execve */
int exec_ajoute_user(u64 uptr, int *nb);
long exec_execute(const char *chemin, struct inode *donne);
#endif
