void __tire_nettoyage(struct __nettoyage *n, int executer) { MOI->nettoyage = n->suiv; if (executer) n->f(n->arg); }
