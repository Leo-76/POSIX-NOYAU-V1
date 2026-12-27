int dbm_delete(DBM *b, datum c)
{
    int i = b->ecriture ? cherche(b, c) : -1;
    if (i < 0) return -1;
    free(b->p[i].c.dptr); free(b->p[i].v.dptr);
    memmove(b->p + i, b->p + i + 1, (--b->n - i) * sizeof *b->p);
    return sauve(b);
}
