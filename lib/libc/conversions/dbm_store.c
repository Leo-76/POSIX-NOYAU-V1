int dbm_store(DBM *b, datum c, datum v, int mode)
{
    if (!b->ecriture) { errno = EPERM; b->erreur = 1; return -1; }
    int i = cherche(b, c);
    if (i < 0) { if (ajoute_paire(b, c, v)) { b->erreur = 1; return -1; } }
    else {
        if (mode == DBM_INSERT) return 1;
        void *n = copie_d(v);
        if (!n) { b->erreur = 1; return -1; }
        free(b->p[i].v.dptr);
        b->p[i].v = (datum){ n, v.dsize };
    }
    return sauve(b);
}
