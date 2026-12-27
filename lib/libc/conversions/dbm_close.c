void dbm_close(DBM *b)
{
    for (int i = 0; i < b->n; i++) free(b->p[i].c.dptr), free(b->p[i].v.dptr);
    free(b->p); free(b->fichier); free(b);
}
