void __pousse_nettoyage(struct __nettoyage *n) { n->suiv = MOI->nettoyage; MOI->nettoyage = n; }
